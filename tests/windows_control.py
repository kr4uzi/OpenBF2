"""Build or check a linked PE, symbol database and COFF object for the function judge."""
import argparse
from pathlib import Path
import struct
import tempfile

from match.coff import COFF
from match.elf import Unusable
from match.pe import PE
from match.windows import compare
from recon import toolchains
from recon.config import Config, ReconError
from recon.util import atomic_bytes

SOURCE = b"""extern "C" int plusSeven(int value) { return value + 7; }
extern "C" int plusNine(int value) { return value + 9; }
int scale(int value) { return value * 11; }
extern "C" int control() { return scale(plusSeven(3)) + plusNine(4); }
"""
FILES = ('control.exe', 'control.pdb', 'control.obj')


def generate(config):
    name = 'msvc1310'
    _, kit, _, _ = toolchains.check_install(config, name)
    parent = config.root/'cache/work'
    parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=parent) as tmp:
        work = Path(tmp)
        (work/'control.cpp').write_bytes(SOURCE)
        commands = [
            ['wine', '/opt/msvc1310/bin/cl.exe', '/nologo', '/c', '/Od', '/Gy', '/Z7', '/GS-', '/MD',
             '/Focontrol.obj', 'control.cpp'],
            ['wine', '/opt/msvc1310/bin/link.exe', '/nologo', '/out:control.exe', '/debug',
             '/pdb:control.pdb', '/opt:noref', '/opt:noicf', '/incremental:no', '/nodefaultlib',
             '/subsystem:console', '/entry:control', 'control.obj']]
        with toolchains.proof_runner(config, name, kit, work=work, checkout=False) as execute:
            for command in commands:
                result = execute(command, capture=True, merged=True)
                if result.returncode:
                    raise ReconError('control build failed: '+str(result.stdout)[:1000])
        return {file: (work/file).read_bytes() for file in FILES}


def check(files):
    pe = PE(files['control.exe'])
    obj, pdb = COFF(files['control.obj']), files['control.pdb']
    rows, status = compare(pe, obj, all_functions=True, pdb=pdb)
    by_name = {r['name']: r for r in rows}
    if status or set(by_name) != {'_control', '_plusSeven', '_plusNine', '?scale@@YAHH@Z'}:
        raise ValueError('control functions failed comparison')
    calls = by_name['_control']['relocation_fields']
    if len(calls) != 3 or any(f['state'] != 'equal' or f['kind'] != 'REL32' for f in calls):
        raise ValueError('expected three verified calls')
    print(f"{len(rows)} exact functions, {sum(r['equal_bytes'] for r in rows)} bytes, {len(calls)} verified calls")

    # Change copies in memory. The linked program and its debug data stay fixed.
    fn, = obj.functions['_plusSeven']
    base, = struct.unpack_from('<I', obj.data, 20+40*(fn.section-1)+20)
    changed = bytearray(obj.data)
    offset = fn.code.index(b'\x83\xc0\x07')+2
    changed[base+fn.offset+offset] ^= 1
    (row,), status = compare(pe, COFF(bytes(changed)), name=fn.name, pdb=pdb)
    if status != 1 or row['state'] != 'different' or row['first_differing_offset'] != offset:
        raise ValueError('changed constant went undetected')
    print(f"changed constant detected at +{offset}")

    caller, = obj.functions['_control']
    table, = struct.unpack_from('<I', obj.data, 20+40*(caller.section-1)+24)
    changed = bytearray(obj.data)
    target = next(r for r in caller.relocations if r.target == '_plusNine')
    for i in range(3):
        if struct.unpack_from('<I', changed, table+10*i)[0] == caller.relocations[0].offset:
            struct.pack_into('<I', changed, table+10*i+4, target.symbol_index)
    (row,), status = compare(pe, COFF(bytes(changed)), name=caller.name, pdb=pdb)
    if (status != 1 or row['state'] != 'different' or row['differing_plain_bytes']
            or row['relocation_fields'][0]['state'] != 'different'):
        raise ValueError('changed call target went undetected')
    print(f"changed callee detected at +{row['first_differing_offset']} with identical plain bytes")

    # MSF can retain obsolete copies of the info stream on unused pages.
    guid = pe.codeview[0]
    changed = pdb.replace(guid, bytes([guid[0] ^ 1])+guid[1:])
    try:
        compare(pe, obj, all_functions=True, pdb=changed)
    except Unusable as error:
        if 'GUID' not in str(error):
            raise
        print('mismatched PDB rejected')
    else:
        raise ValueError('accepted a different PDB identity')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='verify saved files locally without compiling')
    args = parser.parse_args()
    config = Config(Path.cwd())
    folder = config.root/'state/windows-control'
    if args.check:
        check({name: (folder/name).read_bytes() for name in FILES})
    else:
        for name, data in generate(config).items():
            atomic_bytes(folder/name, data)
