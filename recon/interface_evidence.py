"""Read-only observations for a partial geometry interface, independent of matching.

The dedicated image names the pointer type via its vector insertion calls.
The renderer images supply table prefixes, with no assumed entry addresses.
"""
from collections import Counter, defaultdict
from functools import lru_cache
from hashlib import sha256
import sqlite3

from match.pe import PE
from . import auto_serialization, disasm, rea_types, retail_calls, retail_streams, retail_tables, windows_exports
from .config import ReconError
from .retail_dispatch import _operands, _pattern, highlow
from .retail_event import Cursor, require
from .type_evidence import key, unique


CAMERA = '_ZN4dice3hfe5world6Camera17changeSubGeometryEji'
INSERT = ('_ZNSt6vectorIPN4dice3hfe4geom9IGeometryESaIS4_EE13_M_insert_aux'
          'EN9__gnu_cxx17__normal_iteratorIPS4_S6_EERKS4_')
RENDERERS = {
    'renddx9': 'eba84194e6871109024a747831b7c4d8007787dd4c5257a1ba4bf88b83ea485c',
    'editor-renddx9': '52ac666b44ba21360dbc3b0b2dfb1df82a3184b45a216f249cf4f99fe1625b8f',
}


def _iid(reader, name):
    word = unique(reader.objects[name], 'interface identifier')
    require(word.binding == 1 and word.size == 4 and word.value % 4 == 0
            and reader.program.section(word.section).flags & 7 == 2, 'unsupported interface identifier')
    value, = reader.words(word)
    require(value, 'zero interface ID')
    return value


def _dispatch(instructions):
    """Only simple vptr loads and indirect calls in the supported ia32 caller."""
    sites = defaultdict(list)
    raw = [bytes.fromhex(i['bytes']) for i in instructions]
    for i, data in enumerate(raw):
        if len(data) != 3 or data[:2] not in (b'\xff\x50', b'\xff\x52'):
            continue
        slot = data[2] // 4
        if data[2] % 4 or slot not in (28, 30, 31):
            continue
        if slot == 30:
            # EDX is passed as this. The return is decremented and compared as signed.
            require(raw[i-2:i] == [b'\x8b\x02', b'\x89\x14\x24'] and data[1] == 0x50
                    and raw[i+1] == b'\x48' and raw[i+2].startswith(b'\x7e'), 'unexpected geometry count')
        else:
            # Same EBX receiver, one stack argument at +4. The return is unused.
            prefix = b''.join(raw[i-4:i])
            if data[1] == 0x50:
                require(_pattern('8b03 b9 01000000 894c2404 891c24').fullmatch(prefix)
                        or raw[i-3:i] == [b'\x8b\x03', b'\x89\x54\x24\x04', b'\x89\x1c\x24'],
                        'unexpected selector')
            else:
                require(raw[i-3:i] == [b'\x8b\x13', b'\x89\x1c\x24', b'\x89\x44\x24\x04'],
                        'unexpected selector')
        sites[slot].append(instructions[i]['offset'])
    require({slot: len(v) for slot, v in sites.items()} == {28: 3, 30: 2, 31: 2},
            'unexpected geometry dispatch counts')
    return dict(sites)


def _linux(config, profile, index):
    elf = index.reader.program
    caller, insert = elf.function(CAMERA), elf.function(INSERT)
    require(key(caller) == '33:22232' and key(insert) == '33:19286', 'different geometry symbols')
    direct = retail_calls.linux_calls(elf, index.db, caller)
    listing = disasm.read_function(index.db, CAMERA)
    require((listing['unit_table'], listing['unit_index']) == ('33', '1738'), 'unexpected Camera owner')
    pushes = [site-caller.value for site, target in direct if target == insert.value]
    require(len(pushes) == 2, 'expected two typed insertion calls')
    instructions = listing['listing']['instructions']
    sites = _dispatch(instructions)
    code = {i['offset']: bytes.fromhex(i['bytes']) for i in instructions}
    # Following insertion, query the interface again before reading the template.
    require(code[pushes[0]+14] == b'\xff\x50\x0c' and code[pushes[0]+17] == b'\x8b\x40\x14',
            'missing repeated interface query')
    item = dict(symbol=key(caller), unit='33:1738', address=caller.value, size=caller.size,
                prototype=listing['prototype'])
    observation = rea_types.inspect(config, profile, item, context=index)
    pseudo = {d['slot']: d['sites'] for d in observation['dispatch']}
    return dict(symbol=key(caller), insert=key(insert), insert_sites=pushes, sites=sites,
                cached_procedure=observation.get('evidence_id'),
                corroborated_slots=sorted(i for i in sites if pseudo.get(i) == sites[i]))


def _release(pe, fixups, address, field):
    # release decrements the same field as getRef and passes 1 on the last release.
    code = pe.read_range(address, 23, executable=True)
    _operands(fixups, address, 23)
    require(_pattern('8341 ? ff 56 8b71 ? 85f6 7507 8b01 6a01 ff50 ? 8bc6 5e c3').fullmatch(code)
            and code[2] == code[7] == field and 0 < code[18] < 124 and not code[18] % 4,
            'unsupported renderer release')
    return code[18] // 4


def _deleting(pe, fixups, address):
    """Two supported destructor prefixes, each with a flag-controlled delete."""
    data = pe.read_range(address, 43, executable=True)
    if not data.startswith(bytes.fromhex('558bec 56 8bf1')):
        return False
    if data[6] == 0xe8:
        pos = 11
        pe.read_range(retail_calls._target(address+6, data[6:11]), 1, executable=True)
        _operands(fixups, address, pos+22)
    elif data[6:11] == bytes.fromhex('8d4e04 c706') and data[15:17] == b'\xff\x15':
        pos = 21
        _operands(fixups, address, pos+22, 11, 17)
        call = int.from_bytes(data[17:21], 'little')-pe.base
        if not pe.imports.get(call, ('', ''))[1].startswith('??1?$basic_string@'):
            return False
    else:
        return False
    if not _pattern('f6450801 7409 56 e8 ? ? ? ? 83c404 8bc6 5e 5d c20400').match(data[pos:]):
        return False
    pe.read_range(retail_calls._target(address+pos+7, data[pos+7:pos+12]), 1, executable=True)
    return True


def _selectors(pe, fixups, targets):
    # One supported implementation counts fixed-size records, handles -1 in
    # the level setter and dispatches back to the selection slot on that path.
    count, level = targets[29:31]
    code = pe.read_range(count, 33, executable=True)
    if not _pattern('8b81 ? ? ? ? 8b88 ? ? ? ? 05 ? ? ? ? 85c9 7503 33c0 c3 '
                    '8b4008 2bc1 c1f805 c3').fullmatch(code):
        return False
    _operands(fixups, count, len(code))
    code = pe.read_range(level, 41, executable=True)
    if not _pattern('558bec 8b4508 83f8ff 8b91 ? ? ? ? 52 7517 33c0 8881 ? ? ? ? '
                    '8981 ? ? ? ? 8b01 ff506c 5d c20400').fullmatch(code):
        return False
    _operands(fixups, level, len(code))
    return True


@lru_cache(maxsize=2)
def _renderer(data, base, geometry):
    pe = PE(data)
    fixups = highlow(pe)
    candidates, _ = retail_streams.identify(pe, fixups, retail_streams.prefixes(pe, fixups), geometry, review=True)
    cursor = Cursor(pe, fixups)
    slots, deleting, selectors = Counter(), set(), set()
    for row in candidates:
        require(base in row['ids'], 'missing base ID')
        targets = retail_tables._targets(cursor, row['table_rva'], 31)
        slot = _release(pe, fixups, targets[2], row['ref_offset'])
        slots[slot] += 1
        if _deleting(pe, fixups, targets[slot]):
            deleting.add(targets[slot])
        if _selectors(pe, fixups, targets):
            selectors.add(row['table_rva'])
    require(len(slots) == 1 and len(candidates) >= 2 and deleting, 'inconsistent geometry lifetime slots')
    return next(iter(slots)), len(candidates), len(deleting), len(selectors)


def inspect(config):
    """Recheck supplied original images. Decompiler corroboration is optional."""
    profile = dict(program='bf2-linux-ia32', program_sha256=auto_serialization.PROGRAM_SHA)
    try:
        with rea_types.context(config, profile) as index:
            linux = _linux(config, profile, index)
            base = _iid(index.reader, '_ZN4dice3hfe9IID_IBaseE')
            geometry = _iid(index.reader, '_ZN4dice3hfe4geom13IID_IGeometryE')
        renderers = {}
        for name, pin in RENDERERS.items():
            data = windows_exports.original(config, name).data
            require(sha256(data).hexdigest() == pin, 'changed renderer')
            slot, tables, deleting, pairs = _renderer(data, base, geometry)
            require(slot == 13 and (name != 'renddx9' or pairs), 'missing renderer support')
            renderers[name] = dict(sha256=pin, tables=tables, deletion_targets=deleting,
                                   selector_prefixes=pairs, destructor_slot=slot)
        return dict(state='partial', linux=linux, renderers=renderers, program_sha256=profile['program_sha256'])
    except (KeyError, IndexError, OSError, ValueError, sqlite3.Error) as error:
        raise ReconError('geometry evidence: '+str(error)) from error
