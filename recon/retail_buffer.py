"""Provisional ActionBuffer entries from the Player interface and its direct calls.

The two destructor slots before the Linux accessors correspond to one on
Windows. A shared virtual slot alone does not identify the receiver. Require
paired getters, the setter's use of their fields and matching lifetime calls.
"""
import re
import sqlite3
import struct

from .config import ReconError
from .retail_calls import linux_calls, trace
from .retail_dispatch import highlow
from .type_evidence import TypeEvidence, unique, key


PLAYER = '_ZN4dice3hfe6Player'
BUFFER = '_ZN4dice3hfe12ActionBuffer'
SET = '_ZN4dice3hfe12PlayerAction3setERKNS0_2io11PlayerInputE'
NAMES = dict(ctor=BUFFER+'C1Ev', dtor=BUFFER+'D1Ev', clear=BUFFER+'5clearEi',
             size='_ZNK4dice3hfe12ActionBuffer4sizeEv', pushBack=BUFFER+'8pushBackERNS0_12PlayerActionE')


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def _linux(elf, db):
    table = TypeEvidence(elf).describe('_ZTVN4dice3hfe6PlayerE')
    require([g['subobject_offset'] for g in table['groups']] == [0, 8, 12], 'unexpected Player subobjects')
    slots = table['groups'][0]['slots']
    expected = {5: PLAYER+'D1Ev', 6: PLAYER+'D0Ev', 24: PLAYER+'13setIsAIPlayerEb',
                25: '_ZNK4dice3hfe6Player13getIsAIPlayerEv', 38: PLAYER+'15getActionBufferEv',
                39: '_ZNK4dice3hfe6Player16getAIPlayerInputEv'}
    require(len(slots) >= 40 and all(unique(slots[i]['targets'], 'Player slot')['name'] == name
                                     for i, name in expected.items()), 'unsupported Linux Player interface')
    setter = elf.function(expected[24])
    called = [target for _, target in linux_calls(elf, db, setter)]
    ctor, dtor, clear = (elf.function(NAMES[k]) for k in ('ctor', 'dtor', 'clear'))
    require(len(called) == 6 and called[1::3] == [dtor.value, ctor.value]
            and elf.plt.get(called[0]) == '_Znwj' and called[0] == called[3]
            and elf.plt.get(called[2]) == '_ZdlPv' and called[2] == called[5], 'Linux Player lifetime calls')
    start, end, reset = ([t for _, t in linux_calls(elf, db, s)] for s in (ctor, dtor, clear))
    require(len(start) == 3 and len(end) == 3 and len(reset) == 2 and start[1] == end[0] == clear.value
            and start[-1] == reset[-1] == elf.function(SET).value, 'Linux buffer lifecycle differs')
    return dict(table=table['table'], setter=key(setter), action_slot=38)


def _tables(pe, fixups):
    """Collect all candidates before using any of their callees."""
    found = []
    for base in fixups:
        if base % 4 or any(base+4*i not in fixups for i in (37, 38, 24, 23)):
            continue
        try:
            def target(i):
                return int.from_bytes(pe.read_range(base+4*i, 4), 'little')-pe.base

            fields = []
            for i in (37, 38, 24):
                getter = pe.read_range(target(i), 7, executable=True)
                if getter[:2] != (b'\x8a\x81' if i == 24 else b'\x8b\x81') or getter[-1] != 0xc3:
                    break
                fields.append(int.from_bytes(getter[2:6], 'little'))
            if (len(fields) == 3 and 0 < fields[2] < fields[0] and fields[0]+4 == fields[1] < 65536
                    and all(base+4*i in fixups for i in range(39))):
                pe.read_range(base, 39*4)
                if any(start <= base < start+len(data) for start, data in pe.code):
                    continue
                for i in range(39):
                    pe.read_range(target(i), 1, executable=True)
                found.append(dict(table_rva=base, setter_rva=target(23), action_slot=37,
                                  buffer=fields[0], input=fields[1], flag=fields[2]))
        except ValueError:
            continue  # relocation runs can also reference data
    return sorted(found, key=lambda item: item['table_rva'])


def _installations(pe, fixups, table):
    # Two stores to [receiver] and [receiver+8], with the same pair of
    # relocated vptrs at separate sites. Reject competing secondary tables.
    found = []
    for base, code in pe.code:
        for match in re.finditer(re.escape(struct.pack('<I', pe.base+table)), code):
            pos = match.start()
            if pos >= 2 and code[pos-2:pos] in (b'\xc7\x06', b'\xc7\x07'):
                if code[pos+4:pos+7] == bytes((0xc7, code[pos-1]+64, 8)):
                    require({base+pos, base+pos+7} <= fixups, 'unrelocated Player vptr store')
                    found.append((base+pos, int.from_bytes(code[pos+7:pos+11], 'little')-pe.base))
    require(len(found) >= 2 and len({t for _, t in found}) == 1 and found[0][1] != table
            and found[0][1] in fixups, 'inconsistent Player subobject tables')
    return found


def _lifetimes(pe, player):
    setter = trace(pe, player['setter_rva'])
    calls = setter['calls']
    require(len(calls) == 6 and setter['stack_bytes'] == 4 and calls[1][1] == calls[5][1]
            and calls[2][1] == calls[3][1] and len({t for _, t in calls}) == 4, 'PE Player lifetime calls')
    dtor_site, dtor = calls[0]
    ctor_site, ctor = calls[4]
    buffer, other, flag = (struct.pack('<I', player[k]) for k in ('buffer', 'input', 'flag'))
    code = pe.read_range(setter['rva'], setter['size'], executable=True)
    require(code[5:13] == b'\x8b\xf1\x8a\x86'+flag and code[27:33] == b'\x8b\xbe'+buffer
            and pe.read_range(dtor_site-2, 2) == b'\x8b\xcf' and pe.read_range(ctor_site-2, 2) == b'\x8b\xc8'
            and pe.read_range(calls[5][0]-13, 13) == b'\x8b\x8e'+other+b'\x51\x89\x86'+buffer,
            'PE Player fields disagree with getters')

    # The destructor is a straight-line clear(0) and a tail transfer to
    # shared list cleanup. The ordinary trace walker requires a return.
    raw = pe.read_range(dtor, 18, executable=True)
    require(raw[:6] == b'\x56\x6a\0\x8b\xf1\xe8' and raw[10:14] == b'\x8b\xce\x5e\xe9',
            'unsupported destructor tail')
    reset = dtor+10+int.from_bytes(raw[6:10], 'little', signed=True)
    tail = dtor+18+int.from_bytes(raw[14:], 'little', signed=True)
    cleanup = trace(pe, tail)
    require(cleanup['stack_bytes'] == 0 and [t for _, t in cleanup['calls']] == [calls[1][1]]*2,
            'inconsistent list cleanup')
    finish = dict(rva=dtor, size=18, calls=[(dtor+5, reset)], tail=tail, stack_bytes=0)
    start, clear = trace(pe, ctor), trace(pe, reset)
    a, b = [r['calls'] for r in (start, clear)]
    require(start['stack_bytes'] == 0 and clear['stack_bytes'] == 4 and len(a) == 3
            and len(b) == 2 and a[1][1] == reset and b[0][1] == calls[1][1]
            and a[-1][1] == b[-1][1] and len({ctor, dtor, reset, tail, a[-1][1]}) == 5,
            'inconsistent reset or action setup')
    return dict(ctor=start, dtor=finish, clear=clear), a[-1][1]


def _uses(elf, db, pe, setup):
    """Test virtual getter -> direct call sites, not generic accessor bodies."""
    server = '_ZN4dice3hfe10GameServer'
    clear = elf.function(server+'18clearPlayerActionsEv')
    local = elf.function(server+'25processLocalPlayersInputsEi')
    tests, inputs = linux_calls(elf, db, clear)[:2], linux_calls(elf, db, local)
    require([t for _, t in tests] == [elf.function(NAMES['size']).value]*2 and
            [t for _, t in inputs] == [elf.function(name).value for name in
                                        (SET, '_ZN4dice3hfe9WorldPref12getTickCountEv', NAMES['pushBack'])],
            'different Linux player input calls')
    slot = b'\xff\x90'+struct.pack('<I', 38*4)
    for symbol, site, delta in [(clear, t, 9) for t, _ in tests]+[(local, inputs[-1][0], 19)]:
        off = site-elf.section(symbol.section).address
        require(elf.bytes(symbol.section, off-delta, 6) == slot, 'different Linux getter slot')
        if symbol is clear:
            require(elf.bytes(symbol.section, off+5, 3) == b'\x83\xf8\x04', 'different Linux threshold')
    groups = {}
    pattern = re.compile(rb'\xff[\x90\x92]\x94\0\0\0\x8b\xc8\xe8')  # slot 37, ECX from result
    for base, code in pe.code:
        for match in pattern.finditer(code):
            pos = match.start()
            begin = code.rfind(b'\xcc\x55\x8b\xec', max(0, pos-1024), pos)
            require(begin >= 0 and len(groups) <= 2, 'ambiguous getter users')
            entry = base+begin+1
            if entry not in groups:
                groups[entry] = trace(pe, entry), []
            body, sites = groups[entry]
            site = base+pos+8
            target = unique([t for s, t in body['calls'] if s == site], 'reachable getter user')
            sites.append((site, target))
    require(len(groups) == 2, 'unexpected getter users')
    owner, sizes = unique([pair for pair in groups.values() if len(pair[1]) == 3], 'size checks')
    caller, pushes = unique([pair for pair in groups.values() if len(pair[1]) == 1], 'local action')
    size = unique(list({t for _, t in sizes}), 'shared size target')
    require(owner['stack_bytes'] == 0 and all(pe.read_range(s+5, 3) == b'\x83\xf8\x04' for s, _ in sizes)
            and caller['stack_bytes'] == 4 and len(caller['calls']) == 4
            and caller['calls'][0][1] == setup and caller['calls'][2] == pushes[0],
            'inconsistent size threshold or action setup')
    require(pe.read_range(size, 4, executable=True) == b'\x8b\x41\x08\xc3', 'different list count getter')
    return dict(size=trace(pe, size), pushBack=trace(pe, pushes[0][1])), dict(size=sizes, pushBack=pushes)


def discover(elf, db, pe, methods):
    result = dict(state='unresolved', reason='', associations={}, gaps={})
    try:
        result['linux'] = _linux(elf, db)
        fixups = highlow(pe)
        tables = _tables(pe, fixups)
        result['candidate_tables'] = [t['table_rva'] for t in tables]
        player = result['windows'] = unique(tables, 'Player getter table')
        player['installations'] = _installations(pe, fixups, player['table_rva'])
        bodies, setup = _lifetimes(pe, player)
        try:
            uses, result['users'] = _uses(elf, db, pe, setup)
            bodies.update(uses)
        except ValueError as error:
            result['gaps']['users'] = str(error)
        spans = sorted((b['rva'], b['rva']+b['size']) for b in bodies.values())
        require(all(end <= start for (_, end), (start, _) in zip(spans, spans[1:])), 'overlapping bodies')
        for name, method in methods.items():
            if method['owner'] != 'dice::hfe::ActionBuffer':
                continue
            role = {'constructor': 'ctor', 'destructor': 'dtor'}.get(method['kind'], method['method'])
            if role not in bodies:
                result['gaps'][name] = 'no supported direct call correspondence'
                continue
            body = bodies[role]
            linux = elf.function(NAMES[role])
            expected = 'unique' if method['kind'] == 'method' else 'variants'
            if (method['state'] != expected or method['stack_bytes'] != body['stack_bytes']
                    or key(linux) not in {s['symbol'] for s in method['candidates']}):
                result['gaps'][name] = 'declaration or return cleanup disagrees'
                continue
            via = 'Player buffer getter callers' if role in ('size', 'pushBack') else 'Player buffer lifetime calls'
            result['associations'][name] = dict(state='corroborated', body=body, linux_symbol=key(linux),
                                                candidates=[body['rva']], via=via)
        if result['associations']:
            result['state'] = 'corroborated'
        else:
            result['reason'] = 'no supported buffer declarations'
    except (ValueError, ReconError, sqlite3.Error) as error:
        result.update(reason=str(error), associations={})
    return result
