"""Offline corroboration for the three Vote clock calls, never matching evidence.

Recognize narrow instruction sequences in the supplied ia32 images. The two
ABIs select slots independently. No recovered address is passed to a judge.
"""
from contextlib import closing
from hashlib import sha256
import re
import sqlite3
import struct

from . import disasm
from .config import ReconError
from .type_evidence import TypeEvidence, key, unique


def _require(ok, reason):
    if not ok:
        raise ValueError(reason)


def highlow(pe):
    """File-backed RVA fields with unambiguous IMAGE_REL_BASED_HIGHLOW fixups."""
    start, size = pe._directory(5)
    _require(0 < size <= 2*1024*1024, 'missing or oversized PE base relocation directory')
    data = pe.read_range(start, size)
    fields = set()
    position = 0
    while position < size:
        _require(position+8 <= size, 'short PE relocation block')
        page, length = struct.unpack_from('<II', data, position)
        _require(page % 4096 == 0 and length >= 8 and length % 4 == 0
                 and position+length <= size, 'invalid PE relocation block')
        for (entry,) in struct.iter_unpack('<H', data[position+8:position+length]):
            kind, offset = divmod(entry, 4096)
            if not kind:  # IMAGE_REL_BASED_ABSOLUTE padding
                continue
            _require(kind == 3, 'unsupported PE base relocation kind')
            address = page+offset
            _require(address not in fields, 'duplicate PE base relocation')
            pe.read_range(address, 4)
            fields.add(address)
        position += length
    _require(fields, 'no PE HIGHLOW fixups')
    previous = -4
    for address in sorted(fields):
        _require(address >= previous+4, 'overlapping PE base relocations')
        previous = address
    return fields


# These are naming hypotheses. Neither slot number nor any image address is
# an input. RVAs in an optional call graph are cross-checks, not scan seeds.
METHODS = {
    'voteInProgress': ('14voteInProgressEv', 'QAE_NXZ', 'compare deadline'),
    'timeRemaining': ('13timeRemainingEv', 'QAEMXZ', 'deadline minus clock'),
    'issueVote': ('9issueVoteEfiSsiiiij',
                  'QAEXMHV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@HHHHI@Z',
                  'store clock plus duration'),
}


def _pattern(text):
    """A question mark occupies one byte, all other tokens are literal hex."""
    return re.compile(b''.join(b'.' if op == '?' else re.escape(bytes.fromhex(op))
                               for op in text.split()), re.S)


def _scan(pe, pattern, description):
    _require(sum(len(data) for _, data in pe.code) <= 16*1024*1024, 'PE code exceeds scan limit')
    expression = _pattern(pattern)
    found = None
    for start, data in pe.code:
        for match in expression.finditer(data):
            _require(found is None, 'ambiguous '+description)
            found = (start+match.start(), match.group())
    _require(found, 'missing '+description)
    return found


def _storage(pe, rva, size, writable):
    # The global may be in zero-fill storage, but no instruction or pointer
    # value can be read there. PE already checked section extents and disjointness.
    offset, = pe._unpack('I', 60)
    length, = pe._unpack('H', offset+20)
    for index in range(len(pe.section_rvas)):
        extent, start, attrs = pe._unpack('8xII20xI', offset+24+length+40*index)
        if start <= rva and rva+size <= start+extent:
            if attrs >> 29 == (6 if writable else 2):  # RW or R, never X
                return
    raise ValueError('unexpected PE data storage or permissions')


def _pointer(pe, fixups, field):
    _require(field in fixups, 'missing HIGHLOW at PE pointer field')
    return struct.unpack('<I', pe.read_range(field, 4))[0]-pe.base


def _operands(fixups, start, size, *offsets):
    fields = {rva-start for rva in range(start-3, start+size) if rva in fixups}
    _require(fields == set(offsets), 'unexpected HIGHLOW fields in instruction sequence')


def _slot(displacement):
    _require(0 <= displacement < 128 and displacement % 4 == 0,
             'invalid virtual call displacement')
    return displacement//4


def _sites(pe, fixups):
    # Each wrapper preserves this in ESI, dispatches through a global in
    # ECX, and consumes the x87 result at [esi+4]. Require padding on both
    # sides. The writing site uses EDX for the vptr and the duration at ebp+8.
    prefix = 'cc 56 8bf1 8b0d ? ? ? ? 8b01 ff50 ? '
    patterns = {
        'voteInProgress': (prefix+'d85e04 5e dfe0 f6c405 7a06 b801000000 c3 33c0 c3 cc', 6, 12),
        'timeRemaining': (prefix+'d86e04 5e c3 cc', 6, 12),
        'issueVote': ('8b0d ? ? ? ? 8b11 ff52 ? d84508 8b453c 8d4d10 d95e04', 2, 8),
    }
    sites = {}
    receivers = set()
    for name, (pattern, field, call) in patterns.items():
        start, body = _scan(pe, pattern, 'PE '+name+' clock site')
        _operands(fixups, start, len(body), field)
        receiver = _pointer(pe, fixups, start+field)
        receivers.add((receiver, _slot(body[call+2])))
        padding = int(name != 'issueVote')
        sites[name] = dict(site_rva=start+padding, site_size=len(body)-2*padding,
                           call_rva=start+call)
    receiver, slot = unique(list(receivers), 'shared PE receiver and slot')
    _require(receiver % 4 == 0, 'unaligned PE global')
    _storage(pe, receiver, 4, True)
    return receiver, slot, sites


def _conditional_cleanup(pe, fixups, targets, table):
    """Look for a conditional cleanup using this same vptr, without naming it."""
    cleanup = _pattern('55 8bec f6450801 56 8bf1 c706 ? ? ? ? 7409 56 e8 ? ? ? ? '
                       '83c404 8bc6 5e 5d c20400')
    found = []
    for index, rva in enumerate(targets):
        if rva+12 in fixups and _pointer(pe, fixups, rva+12) == table:
            if cleanup.fullmatch(pe.read_range(rva, 34, executable=True)):
                _operands(fixups, rva, 34, 12)
                found.append(dict(slot=index, target_rva=rva))
    return found


def _windows(pe, fixups):
    receiver, slot, sites = _sites(pe, fixups)
    # Allocation, null branch, thiscall constructor, store returned object,
    # or clear the same global on failure. Both absolute stores need fixups.
    operand = struct.pack('<I', pe.base+receiver).hex()
    start, init = _scan(pe, '55 8bec 6a ? e8 ? ? ? ? 83c404 85c0 740e 8bc8 e8 ? ? ? ? '
                        f'a3 {operand} eb0a c705 {operand} 00000000', 'PE global initialization')
    _operands(fixups, start, len(init), 25, 33)
    ctor = start+24+struct.unpack_from('<i', init, 20)[0]
    # Load a double zero, return this, install a vptr, initialize refcount,
    # clock and simulation rate, then clear the trailing state.
    layout = _pattern('dd05 ? ? ? ? 8bc1 33c9 c700 ? ? ? ? c74004 01000000 '
                      'dd58 ? c74008 64000000 8948 ? 8948 ? 8848 ? 8948 ? 8948 ? c3')
    code = pe.read_range(ctor, 49, executable=True)
    _require(layout.fullmatch(code), 'unexpected PE constructor')
    _operands(fixups, ctor, len(code), 2, 12)
    field = code[25]
    _require(field >= 12 and field+28 <= init[4] < 128 and
             list(code[35:48:3]) == list(range(field+8, field+28, 4)),
             'inconsistent PE clock field layout')
    zero = _pointer(pe, fixups, ctor+2)
    _storage(pe, zero, 8, False)
    _require(pe.read_range(zero, 8) == bytes(8), 'unexpected PE clock initializer')
    table = _pointer(pe, fixups, ctor+12)
    _require(table % 4 == 0, 'unaligned PE table')
    _storage(pe, table, 4*(slot+1), False)
    targets = []
    for index in range(slot+1):
        target = _pointer(pe, fixups, table+4*index)
        pe.read_range(target, 1, executable=True)
        targets.append(target)
    getter = pe.read_range(target, 4, executable=True)
    _operands(fixups, target, len(getter))
    _require(getter == bytes((0xdd, 0x41, field, 0xc3)), 'PE slot does not return the clock field')
    return dict(global_rva=receiver, initializer_rva=start, constructor_rva=ctor,
                table_rva=table, slot=slot, target_rva=target, field_offset=field,
                conditional_cleanup=_conditional_cleanup(pe, fixups, targets[:-1], table),
                sites=sites, discovery='unique executable-section patterns and HIGHLOW fixups')


def _indexed(elf, connection, name):
    """Anchor recognized instruction starts to a complete, byte-checked listing."""
    symbol = elf.function(name)
    row = disasm.read_function(connection, name)
    _require(row and row['coverage'] and row['address'] == symbol.value and row['size'] == symbol.size and
             (row['symbol_table'], row['symbol_index']) == (symbol.table, symbol.index)
             and symbol.size <= 8192, 'missing or inconsistent ELF index for '+name)
    data = elf.bytes(*elf.at(symbol.value, symbol.size), symbol.size)
    starts = set()
    offset = 0
    for ins in row['listing']['instructions']:
        raw = bytes.fromhex(ins['bytes'])
        _require(ins['offset'] == offset and 0 < len(raw) <= 15 and data.startswith(raw, offset),
                 'ELF instruction listing disagrees with image')
        starts.add(offset)
        offset += len(raw)
    _require(offset == symbol.size, 'incomplete ELF instruction listing')
    return symbol, data, starts


def _linux(elf, connection):
    evidence = TypeEvidence(elf)
    table = evidence.describe('_ZTVN4dice3hfe6SystemE')
    group = table['groups'][0]
    receiver = unique(evidence.objects['_ZN4dice3hfe8g_systemE'], 'ELF g_system')
    _require(receiver.size == 4 and elf.section(receiver.section).flags & 3 == 3
             and elf.at(receiver.value, 4)[0] == receiver.section, 'invalid ELF global')
    pointer = struct.pack('<I', receiver.value).hex()

    # Establish the link from g_system to this table independently of the
    # dispatches. main passes and preserves the allocated object in EBX.
    ctor, init, _ = _indexed(elf, connection, '_ZN4dice3hfe6SystemC1Ev')
    main, code, starts = _indexed(elf, connection, 'main')
    pattern = _pattern(f'890424 89c3 e8 ? ? ? ? 891d {pointer}')
    store = unique([m.start() for m in pattern.finditer(code) if m.start() in starts
                    and m.start()+5 in starts and m.start()+10 in starts], 'ELF g_system store')
    _require(main.value+store+10+struct.unpack_from('<i', code, store+6)[0] == ctor.value,
             'ELF global not initialized by System constructor')
    address = struct.pack('<I', group['address_point']).hex()
    _require(_pattern(f'55 d9ee 89e5 8b4508 c700 {address} c74004 01000000 '
                      'c74008 64000000 dd58 ?').match(init), 'ELF System initialization disagrees')
    field = init[30]
    _require(12 <= field < 128, 'invalid ELF clock field')

    sites = {}
    slots = set()
    # The wrappers convert the double to float before comparing/subtracting.
    # The setter adds duration to the converted result and stores at +4.
    tails = {
        'voteInProgress': '8b4508 d95dfc d945fc d94004 31c0 dfe9 ddd8 0f97c0',
        'timeRemaining': '8b4508 d95dfc d945fc d86804',
        'issueVote': 'd99d ? ? ? ? d985 ? ? ? ? d8450c d95e04',
    }
    for name, (suffix, _, _) in METHODS.items():
        caller, data, starts = _indexed(elf, connection, '_ZN4dice3hfe4Vote'+suffix)
        call = _pattern(f'a1 {pointer} 8b10 890424 ff52 ? '+tails[name])
        position = unique([m.start() for m in call.finditer(data) if m.start() in starts
                           and m.start()+10 in starts], 'ELF clock use in '+name)
        if name == 'issueVote':
            _require(data[position+15:position+19] == data[position+21:position+25],
                     'ELF deadline calculation reloads a different field')
        slots.add(_slot(data[position+12]))
        sites[name] = dict(symbol=key(caller), name=caller.name, call_offset=position+10)

    slot = unique(list(slots), 'shared ELF slot')
    _require(slot < len(group['slots']), 'ELF slot outside primary table')
    target = unique(group['slots'][slot]['targets'], 'ELF slot target')
    getter, body, _ = _indexed(elf, connection, '_ZN4dice3hfe6System12getExactTimeEv')
    _require(target['symbol'] == key(getter) and
             _pattern(f'55 89e5 8b4508 5d dd40 {field:02x} c3').fullmatch(body),
             'ELF slot or getter does not agree with System clock')
    destructors = [dict(slot=s['index'], symbol=t['symbol'], name=t['name'])
                   for s in group['slots'][:slot] for t in s['targets']
                   if t['name'] in ('_ZN4dice3hfe6SystemD1Ev', '_ZN4dice3hfe6SystemD0Ev')]
    return dict(global_symbol=key(receiver), initializer_symbol=key(main), destructors=destructors,
                constructor_symbol=key(ctor), table_symbol=table['table'], slot=slot,
                target_symbol=key(getter), field_offset=field, sites=sites)


def _callers(linux, windows, hints):
    functions = hints.get('functions', {})
    _require(isinstance(functions, dict), 'invalid graph function map')
    callers = []
    for name, (_, suffix, operation) in METHODS.items():
        windows_name = '?'+name+'@Vote@hfe@dice@@'+suffix
        site = windows['sites'][name]
        start, size = site['site_rva'], site['site_size']
        assumed = name == 'issueVote'
        if windows_name in functions:
            graph = functions[windows_name]
            _require(isinstance(graph, dict) and type(graph.get('rva')) is int and
                     type(graph.get('size')) is int, 'invalid graph range for '+name)
            address, length = graph['rva'], graph['size']
            if assumed:
                _require(0 < length <= 1024 and address <= start and
                         start+size <= address+length, 'clock site outside graph range for '+name)
                start, size = address, length
            else:
                _require((start, size) == (address, length), 'conflicting graph range for '+name)
        elif assumed:
            continue  # Only the inner write site was discovered independently.
        source = linux['sites'][name]
        callers.append(dict(name=name, state='corroborated', operation=operation,
                            linux_symbol=source['symbol'], linux_name=source['name'],
                            linux_call_offset=source['call_offset'], windows_name=windows_name,
                            windows_rva=start, windows_size=size, windows_call_rva=site['call_rva'],
                            graph_range_supplied=windows_name in functions,
                            range_source='graph assumption' if assumed else 'independent scan'))
    return callers


def inspect(config, elf, pe, hints):
    """Return a diagnostic only. Inferred PE identities cannot establish extent or ownership."""
    report = dict(owner='dice::hfe::System', method='getExactTime', state='unresolved', callers=[])
    try:
        db = disasm.open_index(config, 'bf2-linux-ia32', expected_sha=sha256(elf.data).hexdigest())
        _require(db is not None, 'missing Linux ia32 disassembly index')
        with closing(db):
            report['linux'] = _linux(elf, db)
        report['windows'] = _windows(pe, highlow(pe))
        _require(isinstance(hints, dict), 'invalid graph hints')
        if 'program_sha256' in hints:
            _require(hints['program_sha256'] == sha256(pe.data).hexdigest(),
                     'graph image digest disagrees')
        callers = _callers(report['linux'], report['windows'], hints)
        end = 0
        for caller in sorted(callers, key=lambda c: c['windows_rva']):
            _require(end <= caller['windows_rva'], 'overlapping graph and wrapper ranges')
            pe.read_range(caller['windows_rva'], caller['windows_size'], executable=True)
            end = caller['windows_rva']+caller['windows_size']
        report.update(state='corroborated', callers=callers,
                      reason='Shared receiver, constructor, clock field and three deadline uses agree. '
                             'Windows class, method and boundaries remain hypotheses.')
    except (ValueError, ReconError, sqlite3.Error, KeyError, TypeError, IndexError, struct.error) as exc:
        report['reason'] = str(exc)
    return report
