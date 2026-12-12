"""Identity proofs for tool images and COFF compiler kits."""
import os
import hashlib
import ntpath
from pathlib import Path
import struct
import subprocess
import tempfile

from .config import ReconError
from .identify import pe, Reader, MAX_SYMBOLS
from .journal import generated
from . import kits, media, coffproof
from .util import digest, file_hash
from .output import status as print


def comp_id(data):
    """Read the unique absolute @comp.id symbol, including long COFF names."""
    def take(offset, length):
        if offset < 0 or length < 0 or offset+length > len(data):
            raise ReconError('COFF: truncated symbol table')
        return data[offset:offset+length]
    header = struct.unpack('<HHIIIHH', take(0, 20))
    machine, sections, stamp, start, count, optional, flags = header
    if count > MAX_SYMBOLS:
        raise ReconError(f'COFF: symbol count exceeds {MAX_SYMBOLS}')
    if machine != 0x14c or optional or not start or not count:
        raise ReconError('COFF: expected i386 object with symbols')
    take(20, sections*40)
    take(start, count*18)
    string_start = start+count*18
    size, = struct.unpack('<I', take(string_start, 4))
    if size < 4:
        raise ReconError('COFF: invalid string table')
    strings = Reader(take(string_start, size))
    values = []
    index = 0
    while index < count:
        raw, value, section, typ, storage, aux = struct.unpack('<8sIhHBB', take(start+index*18, 18))
        if raw[:4] == bytes(4):
            offset, = struct.unpack('<I', raw[4:])
            if not 4 <= offset < size:
                raise ReconError('COFF: invalid symbol name')
            name = strings.string(offset)
        else:
            name = raw.split(b'\0', 1)[0].decode('utf-8', 'backslashreplace')
        if name == '@comp.id':
            if section != -1:
                raise ReconError('COFF: @comp.id must be absolute')
            values.append((value >> 16, value & 0xffff))
        index += 1+aux
        if index > count:
            raise ReconError('COFF: truncated auxiliary symbols')
    if len(values) != 1:
        raise ReconError('COFF: expected one @comp.id symbol')
    return values[0]


def validate_keys(spec, label, allowed):
    if not isinstance(spec, dict):
        raise ReconError(f'proof: {label} must be a table')
    unknown = set(spec)-allowed
    if unknown:
        raise ReconError(f'proof: {label}: unknown keys: {", ".join(sorted(unknown))}')
    if 'exits' in spec and (not isinstance(spec['exits'], list) or not spec['exits'] or
                            any(type(n) is not int for n in spec['exits'])):
        raise ReconError(f'proof: {label}: exits must be a nonempty list of integers')
    for key in ('prefix', 'first_nonempty'):
        if key in spec and type(spec[key]) is not bool:
            raise ReconError(f'proof: {label}: {key} must be boolean')


def filename(value, key):
    try:
        kits.relative(value)
        if '/' in value or ':' in value:
            raise ReconError('must be a filename')
    except ReconError as error:
        raise ReconError(f'proof: link_check.{key}: {error}') from error


def validate(expected, tools):
    versions = expected.get('version')
    if not isinstance(versions, list) or not versions:
        raise ReconError('proof: expected [[version]] tables')
    for spec in versions:
        validate_keys(spec, 'version', {'name', 'command', 'expected', 'stream', 'exits', 'prefix', 'first_nonempty'})
        if 'exits' not in spec:
            raise ReconError('proof: version requires exits')
        if (not isinstance(spec, dict) or not isinstance(spec.get('name'), str) or
                not isinstance(spec.get('command'), list) or not spec['command'] or
                any(not isinstance(s, str) for s in spec['command']) or
                not isinstance(spec.get('expected'), str) or not spec['expected']):
            raise ReconError('proof: version requires name, command and expected line')
        if 'stream' in spec and spec['stream'] not in ('stdout', 'stderr'):
            raise ReconError(f'proof: {spec["name"]}: stream must be stdout or stderr')
    probes = expected.get('probe', []) if tools else expected.get('probe')
    if not isinstance(probes, list) or not tools and not probes:
        raise ReconError('proof: expected [[probe]] tables')
    for spec in probes:
        validate_keys(spec, 'probe', {'language', 'command', 'tool_id', 'build'})
        if (not isinstance(spec, dict) or spec.get('language') not in ('c', 'c++', 'asm') or
                not isinstance(spec.get('command'), list) or not spec['command'] or
                any(not isinstance(s, str) for s in spec['command']) or
                type(spec.get('tool_id')) is not int or type(spec.get('build')) is not int):
            raise ReconError('proof: probe requires language, command, tool_id and build')
    if 'link_check' in expected:
        spec = expected['link_check']
        keys = {'compile', 'link', 'output', 'pdb', 'pdb_folder', 'linker_version', 'records', 'object', 'tool_id', 'build'}
        validate_keys(spec, 'link_check', keys)
        if (set(spec) != keys or type(spec['tool_id']) is not int or type(spec['build']) is not int or
                not 0 <= spec['tool_id'] <= 65535 or not 0 <= spec['build'] <= 65535 or
                not kits.command(spec['compile']) or not kits.command(spec['link']) or
                not isinstance(spec['linker_version'], str) or not spec['linker_version'] or
                not isinstance(spec['records'], list) or not spec['records'] or
                any(not isinstance(r, dict) or set(r) != {'tool_id', 'build'} or
                    type(r['tool_id']) is not int or type(r['build']) is not int for r in spec['records'])):
            raise ReconError('proof: invalid link_check declaration')
        for key in ('output', 'pdb', 'object'):
            filename(spec[key], key)
        prefix = spec['pdb_folder']
        if (not isinstance(prefix, str) or not ntpath.isabs(prefix) or
                not prefix.endswith('\\') or '\0' in prefix or
                any(p in ('.', '..') for p in prefix.replace('\\', '/').split('/'))):
            raise ReconError('proof: link_check pdb_folder must be an absolute folder ending in a backslash')
    if tools:
        return
    originals = expected.get('original')
    if not isinstance(originals, list) or not originals:
        raise ReconError('proof: expected nonempty [[original]] tables with a name')
    for spec in originals:
        if (not isinstance(spec, dict) or not isinstance(spec.get('name'), str) or not spec['name'] or
                not isinstance(spec.get('records'), list) or not spec['records'] or
                any(not isinstance(r, dict) or type(r.get('tool_id')) is not int or type(r.get('build')) is not int for r in spec['records'])):
            raise ReconError('proof: original requires name and build-tool records')
        coffproof.validate(spec)


def load_library(root, path, locked):
    """Read only a regular kit file whose exact bytes are pinned by media.lock."""
    if path not in locked:
        raise ReconError(f'proof: library is not verified by media.lock: {path}')
    with media.open_regular(root, path) as stream:
        data = stream.read()
    if (hashlib.sha256(data).hexdigest(), str(len(data))) != locked[path][:2]:
        raise ReconError(f'proof: library differs from media.lock: {path}')
    return coffproof.archive(data)


def prove(config, name, entries, kit, expected, recorded, owner):
    from . import toolchains as tc
    tools = kit['kind'] == 'tools'
    validate(expected, tools)
    source = tc.folder(config, name)
    locked = media.read_lock(source/'media.lock') if kit.get('sources') else {}
    checks = []
    originals = []
    work_cache = config.root/'cache/work'; work_cache.mkdir(parents=True, exist_ok=True)
    temporary = tempfile.TemporaryDirectory(prefix='proof-'+digest(owner.id)+'-', dir=work_cache)
    try:
        work = Path(temporary.name)
        directory = os.open(work, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
        try:
            # Create every source before exposing the work folder to the runner.
            codes = {'c': ('probe.c', b'#include <stddef.h>\nint recon_c(int x) { return x+1; }\n'),
                     'c++': ('probe.cpp', b'#include <stddef.h>\nclass Probe { public: int f(int x) { return x+1; } };\nint recon_cpp(int x) { Probe p; return p.f(x); }\n'),
                     'asm': ('probe.asm', b'.386\n.model flat\n.code\nrecon_asm PROC\n ret\nrecon_asm ENDP\nEND\n')}
            if not tools:
                for filename, code in codes.values():
                    tc.write_work_file(directory, filename, code)
            if 'link_check' in expected:
                tc.write_work_file(directory, 'link-check.c', b'int main(void) { return 0; }\n')
            link_checks = []
            probe_results = []
            with tc.proof_runner(config, name, kit, work=work) as execute:
                def run_command(argv, **kw):
                    try:
                        return execute(argv, **kw)
                    except ReconError as error:
                        checks.append(('runner', False, str(error), 'command completes within limit'))
                        return subprocess.CompletedProcess(argv, 124, str(error), str(error))
                for spec in expected['version']:
                    stream = spec.get('stream')
                    result = run_command(spec['command'], capture=True, merged=stream is None)
                    output = result.stderr if stream == 'stderr' else result.stdout
                    lines = (output or '').replace('\r', '').split('\n')
                    actual = next((s for s in lines if s.strip()), '') if spec.get('first_nonempty') else (lines[0] if lines else '')
                    want = spec['expected']
                    ok = actual.startswith(want) if spec.get('prefix') else actual == want
                    ok = ok and result.returncode in spec['exits']
                    label = spec['name']+(f' ({stream})' if stream else '')
                    checks.append((label, ok, actual, want))
                if not tools:
                    for index, spec in enumerate(expected['probe']):
                        filename = codes[spec['language']][0]
                        output = 'probe-'+str(index)+'.obj'
                        command = [s.replace('{source}', filename).replace('{object}', output) for s in spec['command']]
                        result = run_command(command, capture=True, merged=True)
                        probe_results.append((spec, output, result.returncode))
                if 'link_check' in expected:
                    for key in ('compile', 'link'):
                        result = run_command(expected['link_check'][key], capture=True, merged=True)
                        link_checks.append(('link check '+key+' exit', result.returncode == 0, str(result.returncode), '0'))
            # The runner has shut down and removed its container before any
            # output file is opened. Keep the held-directory/no-follow guards.
            for spec, output, returncode in probe_results:
                want = (spec['tool_id'], spec['build'])
                try:
                    actual = comp_id(tc.read_work_file(directory, output)) if returncode == 0 else 'compile exit '+str(returncode)
                except ReconError as error:
                    actual = str(error)
                checks.append((spec['language']+' @comp.id', actual == want, str(actual), str(want)))
            if 'link_check' in expected:
                link_checks.extend(check_link(expected['link_check'], directory))
        finally:
            os.close(directory)
        owned_reports = []
        declared = not tools and any(spec.get('pieces') for spec in expected['original'])
        owned_ok = bool(declared)
        libraries = {}
        if not tools:
            for spec in expected['original']:
                program = spec['name']
                paths = ([spec['library']] if spec.get('pieces') else [])+spec.get('import_libraries', [])
                for path in paths:
                    if path not in libraries:
                        root = tc.cache_root(config, name)/'rootfs'/kit['install']
                        libraries[path] = load_library(root, path, locked)
                try:
                    path = config.original(program)
                    data = path.read_bytes()
                except (ReconError, OSError):
                    checks.append((program+' original', False, 'missing or unreadable original', 'readable original'))
                    owned_reports.append((program, 'FAIL: missing or unreadable original.\n'))
                    owned_ok = False
                    continue
                metadata = pe(data)
                present = {(r['tool_id'], r['build']) for r in metadata['rich'] if r['count'] > 0}
                want = {(r['tool_id'], r['build']) for r in spec['records']}
                checks.append((program+' build-tool records', want <= present, str(sorted(present)), str(sorted(want))))
                originals.append((program, file_hash(path)))
                if declared:
                    if not spec.get('pieces'):
                        owned_reports.append((program, 'FAIL: no pieces declared.\n'))
                        owned_ok = False
                        continue
                    library = spec['library']
                    report = coffproof.compare(libraries[library], spec, data, libraries)
                    owned_ok = owned_ok and report['passed']
                    owned_reports.append((program, coffproof.report_text(report)))
        identity = all(ok for _,ok,_,_ in checks)
        if tools:
            owned = 'NOT APPLICABLE (tool image)'
        elif declared:
            owned = 'PASS' if owned_ok else 'FAIL'
        else:
            owned = 'PENDING'
        text = f'# Toolchain proof: {name}\n\nLock SHA-256: `{file_hash(source/"lock")}`.\n\n'
        text += f'Image: `{tc.image_tag(config, name)}`. Rootfs SHA-256: `{recorded["rootfs"]}`.\n\n'
        text += f'Identity: {"PASS" if identity else "FAIL"}. Every lock entry verified ({len(entries)} downloads)'
        if kit.get('sources'):
            text += f'; every media-lock line verified ({len(locked)} files)'
        text += '.\n\n'
        for filename, sha in kits.inputs(source).items():
            if filename != 'lock':
                text += f'{filename} SHA-256: `{sha}`.\n\n'
        for label, ok, actual, want in checks:
            text += f'- {label}: {"PASS" if ok else "FAIL"}; observed `{actual}`, expected `{want}`.\n'
        for program, sha in originals:
            text += f'\nOriginal {program} SHA-256: `{sha}`.\n'
        text += f'\nCompiler-owned code: {owned}.\n'
        if not tools:
            for program, detail in owned_reports:
                text += f'\n## {program}\n\n'+detail
            text += '\nThis proof shows that these pieces of this installation\'s library are present in the originals; identical pieces in other releases are not excluded. The build-tool records carry the release. It does not identify the compiler code generator. Known-source calibration checks the code generator.\n'
            outstanding = '' if declared else 'Compiler-owned-code proof, '
            text += '\n'+outstanding+'Calibration and DICE code probes remain outstanding.\n'
        link_ok = all(ok for _, ok, _, _ in link_checks)
        if 'link_check' in expected:
            text += '\nLink check: '+('PASS' if link_ok else 'FAIL')+'.\n\n'
            for label, ok, actual, want in link_checks:
                text += f'- {label}: {"PASS" if ok else "FAIL"}; observed `{actual}`, expected `{want}`.\n'
            text += '\nThe link check shows a complete compile, debug-information and link chain. It does not show that an original can be linked identically.\n'
        generated(config.root, f'toolchains/{name}/proof.md', text.encode())
        suffix = '; link check '+('PASS' if link_ok else 'FAIL') if 'link_check' in expected else ''
        print(f'{name}: identity {"PASS" if identity else "FAIL"}; compiler-owned code {owned if tools or declared else "pending"}{suffix}')
        return 0 if identity and (tools or owned_ok) and link_ok else 1
    finally:
        try:
            temporary.cleanup()
        except Exception as error:
            tc.cleanup_note(config, error, required=True)


def debug_pdb(data):
    """Read a CodeView record from the bounded PE debug directory."""
    image = coffproof.Executable(data)
    r = image.reader
    peoff, = r.unpack('I', 0x3c)
    opt = peoff+24
    size, = r.unpack('H', peoff+20)
    ndir, = r.unpack('I', opt+92)
    if size < 96+7*8 or ndir <= 6:
        raise ReconError('PE: missing debug directory')
    start, length = r.unpack('II', opt+96+6*8)
    if not start or not length or length % 28:
        raise ReconError('PE: missing or invalid debug directory')
    directory = coffproof.Reader(image.at(start, length))
    for pos in range(0, length, 28):
        _, _, _, _, kind, count, address, pointer = directory.unpack('IIHHIIII', pos)
        if kind != 2:
            continue
        record = coffproof.Reader(r.take(pointer, count))
        if record.take(0, 4) != b'RSDS':
            raise ReconError('PE: CodeView record must be RSDS')
        guid = record.take(4, 16)
        age, = record.unpack('I', 20)
        path = record.string(24)
        if count != 24 + len(record.data[24:].split(b'\0', 1)[0]) + 1:
            raise ReconError('PE: RSDS length must end at the path terminator')
        return path, guid, age
    raise ReconError('PE: missing PDB CodeView record')


PDB_SIGNATURE = b'Microsoft C/C++ MSF 7.00\r\n\x1aDS\0\0\0'


def pdb_identity(data):
    """Read stream 1's GUID and age from a bounded MSF 7.00 block map."""
    r = coffproof.Reader(data)
    if r.take(0, 32) != PDB_SIGNATURE:
        raise ReconError('PDB: expected MSF 7.00 signature')
    block_size, _, blocks, directory_size, reserved, block_map = r.unpack('6I', 32)
    if not 512 <= block_size <= 65536:
        raise ReconError('PDB: block size outside 512..65536')
    if block_size & (block_size-1):
        raise ReconError('PDB: block size must be a power of two')
    if blocks * block_size != len(data):
        raise ReconError('PDB: file size must equal block count times block size')
    if reserved:
        raise ReconError('PDB: reserved header field must be zero')
    if directory_size > len(data):
        raise ReconError('PDB: directory size exceeds file')

    def block(index):
        if index >= blocks:
            raise ReconError('PDB: block index out of range')
        return r.take(index*block_size, block_size)

    count = (directory_size+block_size-1)//block_size
    if count*4 > block_size:
        raise ReconError('PDB: directory block map exceeds one block')
    mapping = coffproof.Reader(block(block_map))
    directory = coffproof.Reader(b''.join(block(mapping.unpack('I', i*4)[0])
                                         for i in range(count))[:directory_size])
    streams, = directory.unpack('I', 0)
    if streams < 2:
        raise ReconError('PDB: at least two streams required')
    if streams > directory_size//4-1:
        raise ReconError('PDB: stream count exceeds directory')
    sizes = directory.unpack(str(streams)+'I', 4)
    cursor = 4+streams*4
    info = None
    for index, size in enumerate(sizes):
        if size == 0xffffffff:
            continue
        if size > len(data):
            raise ReconError('PDB: stream exceeds file size')
        count = (size+block_size-1)//block_size
        if cursor + count*4 > directory_size:
            raise ReconError('PDB: stream page list exceeds directory')
        indices = directory.unpack(str(count)+'I', cursor) if count else ()
        cursor += count*4
        for page in indices:
            if page >= blocks:
                raise ReconError('PDB: block index out of range')
        if index == 1:
            info = b''.join(block(page) for page in indices)[:size]
    if info is None:
        raise ReconError('PDB: missing information stream')
    if len(info) < 28:
        raise ReconError('PDB: information stream requires at least 28 bytes')
    reader = coffproof.Reader(info)
    version, _, age = reader.unpack('III', 0)
    if version < 20000404:
        raise ReconError('PDB: information stream version must be at least 20000404')
    return reader.take(12, 16), age


def check_link(spec, directory):
    """Inspect outputs only after all runner commands and removal have ended."""
    from .toolchains import read_work_file
    checks = []
    try:
        actual = comp_id(read_work_file(directory, spec['object']))
    except ReconError as error:
        actual = str(error)
    want = (spec['tool_id'], spec['build'])
    checks.append(('link check object @comp.id', actual == want, str(actual), str(want)))
    try:
        data = read_work_file(directory, spec['output'])
        # Both readers are used: the same metadata reader as the originals,
        # plus bounded PE32 mapping for the debug directory.
        coffproof.Executable(data)
        metadata = pe(data)
        checks.append(('link check PE', True, 'PE', 'PE'))
    except ReconError as error:
        data = b''
        metadata = {'linker_version': '', 'rich': []}
        checks.append(('link check PE', False, str(error), 'PE'))
    actual = metadata['linker_version']
    checks.append(('link check linker version', actual == spec['linker_version'], actual, spec['linker_version']))
    present = {(r['tool_id'], r['build']) for r in metadata['rich'] if r['count'] > 0}
    for record in spec['records']:
        want = (record['tool_id'], record['build'])
        checks.append((f'link check build-tool {want[0]}', want in present, str(sorted(present)), str(want)))
    try:
        path, guid, age = debug_pdb(data)
        wanted_path = spec['pdb_folder']+spec['pdb']
        checks.append(('link check debug PDB name', path.casefold() == wanted_path.casefold(), path, wanted_path))
    except ReconError as error:
        guid, age = None, None
        checks.append(('link check debug PDB name', False, str(error), 'PDB named by debug directory'))
    try:
        content = read_work_file(directory, spec['pdb'])
        checks.append(('link check PDB exists', True, spec['pdb'], 'regular file'))
    except ReconError as error:
        content = b''
        checks.append(('link check PDB exists', False, str(error), 'regular file'))
    checks.append(('link check PDB 7 signature', content.startswith(PDB_SIGNATURE),
                   repr(content[:32]), repr(PDB_SIGNATURE)))
    try:
        actual_guid, actual_age = pdb_identity(content)
        checks.append(('link check PDB GUID', actual_guid == guid, actual_guid.hex(), guid.hex() if guid is not None else 'RSDS GUID'))
        checks.append(('link check PDB age', actual_age == age, str(actual_age), str(age)))
    except ReconError as error:
        checks.append(('link check PDB information', False, str(error), 'MSF stream 1 GUID and age'))
    return checks
