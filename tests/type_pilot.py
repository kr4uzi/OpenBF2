"""Compare helper and direct synthetic streamLength lookups with their named rewrites."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import sys
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from match import ELF
from recon import build, calibration, disasm, type_calls, types
from recon.config import Config, ReconError
from recon.util import atomic_bytes, atomic_json, dumps
from test_type_calls import DIRECT, RAW, review


def caller(obj, listing):
    """Measure just the synthetic caller, even if headers also emitted definitions."""
    name = '_Z12streamLengthPN4dice3hfe2io9MemStreamE'
    matches = [s for s in obj.symtab if s.kind == 2 and s.section and s.name == name]
    if obj.kind != 1 or len(matches) != 1 or not matches[0].size:
        raise ValueError('expected one nonempty streamLength definition in a relocatable object')
    fn = matches[0]
    start, end = fn.value, fn.value+fn.size
    if any(start <= r.offset < end for r in obj.relocations.get(fn.section, [])):
        raise ValueError('synthetic streamLength has relocation fields')
    code = obj.bytes(fn.section, start, fn.size)
    section = obj.section(fn.section).name
    rows = [row for row in disasm.parse(listing)
            if row['section'] == section and start <= row['address'] < end]
    if b''.join(row['bytes'] for row in rows) != code:
        raise ValueError('disassembly does not cover the synthetic caller')
    calls = [r for r in rows if re.match(r'calll?\s', r['text'])]
    if len(calls) != 1 or not re.match(r'calll?\s+\*', calls[0]['text']):
        raise ValueError('expected one indirect call in streamLength')
    return dict(name=name, size=fn.size, code=code.hex(), relocations=0,
                call=calls[0]['text'], call_offset=calls[0]['address']-start,
                object_sha256=sha256(obj.data).hexdigest())


def compile_caller(item, search, spec, text):
    with calibration.workspace(item.config) as temp:
        tree, work = Path(temp)/'tree', Path(temp)/'obj'
        calibration.snapshot(search, tree)
        for path, content in item.proposed.items():
            if content != item.sources[path]:
                build.tree_path(tree, item.prefix+path).write_bytes(content.encode())
        with (tree/'caller.cpp').open('xb') as source:
            source.write(text.encode())
        work.mkdir()
        includes = [arg for folder in spec['includes'] for arg in ('-I', '/checkout/'+folder)]
        compiler = [spec['compiler'], *spec['options'], *includes, '-MD', '-MF', 'unit.d',
                    '-MT', 'unit.o', '-c', '/checkout/caller.cpp', '-o', 'unit.o']
        # Run objdump in the same temporary kit workspace. Pass all compiler
        # arguments positionally so no source path or option is shell text.
        command = ['sh', '-c', '"$@" && objdump -d -z -w unit.o > objdump.txt', 'caller', *compiler]
        isolated = SimpleNamespace(root=tree, kit_config=item.config)
        result = build.compile_step(isolated, spec['kit'], command, work)
        if result.returncode:
            raise ValueError('synthetic caller build failed '+str(result.stdout or result.stderr)[:4096])
        deps = build.dependency_hashes(tree, build.dependencies((work/'unit.d').read_text()))
        header = item.plan['header']
        expected = sha256(item.proposed[header].encode()).hexdigest()
        if deps.get('/checkout/'+item.prefix+header, {}).get('sha256') != expected:
            raise ValueError('synthetic caller did not consume the generated header')
        obj = ELF.read(work/'unit.o')
        if not calibration.stamped(obj, search.inputs['comment']):
            raise ValueError('synthetic caller lacks the expected compiler stamp')
        with (work/'objdump.txt').open() as listing:
            return caller(obj, listing)


def pair(item, search, spec, text, site):
    if site['path'] in item.proposed:
        raise ValueError('synthetic path collides with snapshot source')
    sources = {**item.proposed, site['path']: text}
    revised, change = type_calls.migrate(sources, item.interface, site)
    named = revised[site['path']]
    raw = compile_caller(item, search, spec, text)
    typed = compile_caller(item, search, spec, named)
    return dict(change=change, raw=raw, named=typed, same_caller=raw['code'] == typed['code']), named


def run(config, plan):
    item = types.proposal(config, plan)
    search = calibration.prepare(config, item.doc, [])
    spec = calibration.spec(search, item.doc)
    site = review(RAW)
    direct_site = dict(review(DIRECT), helper=None)
    helper, named = pair(item, search, spec, RAW, site)
    direct, direct_named = pair(item, search, spec, DIRECT, direct_site)
    folder = item.folder/'example'
    if folder.resolve() != folder:
        raise ValueError('linked example output')
    # Keep the original helper measurement and its comparison at the top level.
    report = dict(helper, direct=direct, scope='synthetic caller only', proposal=item.folder.name,
                  baseline=search.fingerprint, compiler_sha256=search.inputs['compiler_sha256'], spec=spec,
                  header_sha256=sha256(item.proposed[item.plan['header']].encode()).hexdigest(),
                  folder=str(folder.relative_to(config.root)))
    atomic_bytes(folder/'raw.cpp', RAW.encode())
    atomic_bytes(folder/'named.cpp', named.encode())
    atomic_json(folder/'review.json', site)
    atomic_bytes(folder/'direct.cpp', DIRECT.encode())
    atomic_bytes(folder/'direct-named.cpp', direct_named.encode())
    atomic_json(folder/'direct-review.json', direct_site)
    atomic_json(folder/'report.json', report)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('plan', nargs='?', default='targets/bf2-linux-ia32/memstream-type.json')
    args = parser.parse_args()
    try:
        result = run(Config(ROOT), args.plan)
    except (OSError, ReconError, ValueError) as error:
        parser.exit(1, f'type pilot failed: {error}\n')
    print(dumps(result), end='')
    return 0 if result['same_caller'] and result['direct']['same_caller'] else 1


if __name__ == '__main__':
    sys.exit(main())
