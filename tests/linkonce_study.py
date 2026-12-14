"""Link isolated duplicate-section controls and optionally two rebuilt metadata objects.

All outputs are inspected as data. No output is executed or used for scoring.
"""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import sys
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from match import ELF, Unusable
from recon import auto, auto_coverage, auto_serialization, build, calibration, headers
from recon.config import Config, ReconError
from recon.util import atomic_bytes, digest, dumps


KIT = 'gcc336-i386'
PROGRAM = 'bf2-linux-ia32'
MARKER = b'GLIBCPP_FORCE_NEW\0'
HELPER = '_ZNSt6vectorIhSaIhEE14_M_fill_insertEN9__gnu_cxx17__normal_iteratorIPhS1_EEjRKh'
NAMES = {'client': '_ZN4dice3hfe10ClientInfo', 'demo': '_ZN4dice3hfe17DemoAvailableInfo'}
READ = '16setFromDataBlockEPKvj'
WRITE = '15updateNetBufferEv'


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def invoke(config, inputs, command):
    with calibration.workspace(config) as name:
        work = Path(name)
        tree = work/'tree'
        for path, data in inputs.items():
            atomic_bytes(build.tree_path(tree, path), data)
        view = SimpleNamespace(root=tree, kit_config=config)
        result = build.compile_step(view, KIT, command, work)
        require(result.returncode == 0, 'kit command failed '+str(result.returncode)+' '+result.stdout[:512])
        link_map = work/'objdump.txt'
        return (work/'unit.o').read_bytes(), link_map.read_text() if link_map.exists() else ''


def map_entry(text, section, source):
    """Map position distinguishes a discarded section from a pooled zero-address entry."""
    discarded, active = text.split('Linker script and memory map')
    require('Discarded input sections' in discarded, 'missing discarded-section list')
    pattern = (r'(?m)^ '+re.escape(section)+r'\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+'
               +re.escape('/checkout/'+source+'.o')+r'$')
    entries = [dict(discarded=removed, address=int(a, 16), size=int(b, 16))
               for removed, block in [(True, discarded), (False, active)]
               for a, b in re.findall(pattern, block)]
    require(len(entries) == 1, 'expected one map entry for '+source+'.o '+section)
    return entries[0]


def link(config, objects, roots, helper, gc, *, isolated=False):
    first, second = objects
    args = ['ld', '-m', 'elf_i386', '--gc-sections' if gc else '--no-gc-sections',
            '-e', roots[0], '-u', roots[1], '-Map', 'objdump.txt', '-o', 'unit.o']
    if isolated:
        # These two real objects lack the rest of the program and its runtime.
        args.append('--unresolved-symbols=ignore-all')
    inputs = {key+'.o': data for key, data in objects.items()}
    data, text = invoke(config, inputs, args+['/checkout/'+name for name in inputs])
    image = ELF(data)
    require(image.kind == 2 and all(image.function(root) for root in roots), 'lost an ordinary code section')
    symbol = image.function(helper)
    section = '.gnu.linkonce.t.'+helper
    kept = map_entry(text, section, first)
    removed = map_entry(text, section, second)
    require(symbol.binding == 2 and removed['discarded'] and not kept['discarded']
            and (kept['address'], kept['size']) == (symbol.value, symbol.size)
            and symbol.size == ELF(objects[first]).function(helper).size, 'unexpected weak selection')
    return image, text, dict(first=first, gc=gc, kept_size=symbol.size, discarded=second,
                             image_sha256=sha256(data).hexdigest())


def control(config, entry, value):
    # Intentionally vary the second weak definition in separate compiler inputs.
    # Only section selection is under test. Taking its address forces a copy.
    text = ('typedef const char* (*Getter)();\n'
            'inline const char* probe() { return '+value+'; }\n'
            'extern "C" Getter '+entry+'() { return &probe; }\n')
    if entry == 'first':
        text += 'extern "C" const char* live() { return "control-common"; }\n'
    path = entry+'.cpp'
    data, _ = invoke(config, {path: text.encode()}, ['g++-3.3', '-O2', '-fno-pic', '-fno-exceptions',
                                                     '-c', '/checkout/'+path, '-o', 'unit.o'])
    return data


def controls(config):
    first = control(config, 'first', '0')
    seconds = {name: control(config, 'second', value) for name, value in
               [('absent', '0'), ('duplicate', '"control-common"'), ('unique', '"control-unique"')]}
    require(len(set(seconds.values())) == 3, 'control objects must differ')
    for variant, data in seconds.items():
        obj = ELF(data)
        copy = obj.function('_Z5probev')
        refs = obj.relocations.get(copy.section, [])
        if variant == 'absent':
            require(not refs, 'unexpected reference from the empty control')
        else:
            rel, = refs
            expected = b'control-common\0' if variant == 'duplicate' else b'control-unique\0'
            require(obj.bytes(rel.symbol.section, 0, len(expected)) == expected
                    and auto_coverage._references(obj, rel.symbol.section, 0, len(expected))
                    == [(copy.section, rel.offset)], 'unexpected control reference')
    rows = []
    for gc in (False, True):
        reference = None
        for variant, second in seconds.items():
            image, text, row = link(config, dict(first=first, second=second), ('first', 'second'), '_Z5probev', gc)
            if variant == 'absent':
                reference = image.data
            else:
                entry = map_entry(text, '.rodata.str1.1', 'second')
                require(entry['discarded'] == gc, 'unexpected control string section')
            unique = variant == 'unique' and not gc
            require(image.data.count(b'control-common\0') == 1 and image.data.count(b'control-unique\0') == int(unique)
                    and (image.data != reference) == unique, 'unexpected linked control bytes')
            rows.append(dict(row, variant=variant, identical_to_absent=image.data == reference))
    return rows


def pointer(image, function, offset, *, relative=False):
    fn = image.function(function)
    require(0 <= offset <= fn.size-4, 'field outside linked function')
    pos = fn.value+offset
    field = pos-image.section(fn.section).address
    if relative:
        require(offset and image.bytes(fn.section, field-1, 1) == b'\xe8', 'expected a direct call')
    value = int.from_bytes(image.bytes(fn.section, field, 4), 'little')
    return (pos+4+value) & 0xffffffff if relative else value


def inspect_pair(image):
    helper = image.function(HELPER)
    require(helper.binding == 2, 'expected weak helper')
    for name, places in [('client', (959, 1175)), ('demo', (547, 630))]:
        require(all(pointer(image, NAMES[name]+WRITE, n, relative=True) == helper.value for n in places),
                'writers do not call the same helper')
    address = pointer(image, NAMES['client']+READ, 1544)
    require(image.data.count(MARKER) == 1 and image.bytes(*image.at(address, len(MARKER)), len(MARKER)) == MARKER,
            'unexpected allocator string')
    if helper.size == 659:
        require(pointer(image, HELPER, 620) == address, 'unmerged helper reference')
    else:
        require(helper.size == 486, 'unexpected helper size')
    return dict(helper_size=helper.size, marker_address=address, writer_calls=4)


def string_use(obj, name):
    """Find the only use of the allocator marker in an input, including discarded code."""
    section, = [i for i, s in enumerate(obj.sections) if s.name == '.rodata.str1.1']
    data = obj.bytes(section, 0, obj.section(section).size)
    require(data.count(MARKER) == 1, 'ambiguous input marker')
    pos = data.index(MARKER)
    fn = obj.function(name)
    uses = auto_coverage._references(obj, section, pos, pos+len(MARKER))
    require(uses and len(uses) == 1 and uses[0][0] == fn.section, 'unexpected string uses')
    field = uses[0][1]-fn.value
    require(0 <= field <= fn.size-4, 'string use outside expected function')
    return dict(function=name, offset=field, size=fn.size)


def getenv_sites(image, address):
    """Count only the immediate argument followed by a direct call through the PLT."""
    i, = [n for n, s in enumerate(image.sections) if s.name == '.text']
    section = image.section(i)
    text = image.bytes(i, 0, section.size)
    marker = address.to_bytes(4, 'little')
    pattern = b'\xc7\x04\x24'+marker+b'\xe8'
    count = 0
    for match in re.finditer(re.escape(pattern), text):
        pos = match.end()
        require(pos+4 <= len(text), 'truncated call')
        target = (section.address+pos+4+int.from_bytes(text[pos:pos+4], 'little')) & 0xffffffff
        if image.plt.get(target) == 'getenv':
            count += 1
    require(count == text.count(marker), 'unaccounted marker address in code')
    return count


def objects(config, trial_id):
    require(re.fullmatch('[0-9a-f]{64}', trial_id), 'expected the retained trial directory name')
    folder = 'state/owners/trials/'+trial_id+'/'
    trial = auto.read(headers._path(config.root, folder+'trial.json'))
    require(digest([trial['checkpoint'], trial['files'], trial['comparison']]) == trial_id, 'changed trial')
    client = next(row for _, row in headers.accepted_units(config.root)
                  if row['program'] == PROGRAM and row['unit'] == '33:85')
    spec = client['options']
    require(client['program_sha256'] == auto_serialization.PROGRAM_SHA and spec['kit'] == KIT
            and spec['compiler'] == 'g++-3.3' and spec['includes'] == ['src', 'include'], 'unexpected settings')
    files = {item['path'].removeprefix('/checkout/'): item['sha256']
             for item in client['after']['dependencies'].values() if item != 'kit'}
    result = {}
    for key, path, base, pins, expected in [
            ('client', auto_serialization.CLIENT, '', files, client['after']['object_sha256']),
            ('demo', auto_serialization.DEMO, folder, trial['files'], trial['comparison']['object_sha256'])]:
        require(path in pins and all(p.startswith('src/') and (p == path or p.endswith('.h')) for p in pins),
                'unexpected source closure')
        sources = {p: headers._path(config.root, base+p).read_bytes() for p in pins}
        require({p: sha256(data).hexdigest() for p, data in sources.items()} == pins, 'changed source input')
        command = [spec['compiler'], *spec['options'], '-I', '/checkout/src', '-I', '/checkout/include',
                   '-c', '/checkout/'+path, '-o', 'unit.o']
        data, _ = invoke(config, sources, command)
        require(sha256(data).hexdigest() == expected, 'object does not reproduce '+key)
        result[key] = data
    return result


def study(config, trial_id):
    image = ELF.read(config.original(PROGRAM))
    require(sha256(image.data).hexdigest() == auto_serialization.PROGRAM_SHA, 'changed original')
    inputs = objects(config, trial_id)
    original = inspect_pair(image)
    require(original['helper_size'] == 486, 'unexpected original helper')
    original['getenv_sites'] = getenv_sites(image, original['marker_address'])
    uses = dict(client=string_use(ELF(inputs['client']), NAMES['client']+READ),
                demo=string_use(ELF(inputs['demo']), HELPER))
    require(uses['client']['offset'] == 1544 and uses['demo']['offset'] == 620
            and uses['demo']['size'] == 659
            and uses['demo']['offset'] >= original['helper_size'], 'changed marker use')
    rows = []
    for order in (inputs, dict(reversed(inputs.items()))):
        for gc in (False, True):
            roots = [name+READ for name in NAMES.values()]
            result, text, row = link(config, order, roots, HELPER, gc, isolated=True)
            marker = map_entry(text, '.rodata.str1.1', 'demo')
            pair = inspect_pair(result)
            selected = row['first'] == 'demo'
            discarded = gc and not selected
            require(pair['helper_size'] == (uses['demo']['size'] if selected else original['helper_size'])
                    and marker == dict(discarded=discarded, address=pair['marker_address'] if selected else 0,
                                       size=0 if discarded else len(MARKER)), 'unexpected demo string section')
            rows.append(dict(row, **pair, demo_string=marker))
    return dict(original=original, uses=uses, objects={k: sha256(v).hexdigest() for k, v in inputs.items()},
                links=rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--demo-trial', help='64-character directory name under state/owners/trials')
    args = parser.parse_args()
    try:
        config = Config(Path(__file__).resolve().parents[1])
        report = dict(scope='Offline link observations only. No production verdict.', controls=controls(config))
        if args.demo_trial:
            report['pair'] = study(config, args.demo_trial)
        print(dumps(report), end='')
    except (OSError, ValueError, Unusable, ReconError, KeyError, StopIteration) as error:
        parser.error(str(error) or 'missing ClientInfo receipt')
