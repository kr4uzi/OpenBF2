"""Direct call observations in the linked ia32 originals, separate from byte matching."""

from . import disasm


def _target(site, instruction, width=4):
    return (site+len(instruction)+int.from_bytes(instruction[-width:], 'little', signed=True)) & 0xffffffff


def linux_calls(elf, connection, symbol):
    """Return (site VA, target VA) pairs only for complete indexed function listings."""
    if not connection or symbol.kind != 2 or not 0 < symbol.size <= 65536:
        raise ValueError('expected a sized, indexed Linux function')
    fn = disasm.read_function(connection, symbol.name)
    if (not fn or not fn['coverage'] or fn['listing']['inside_instruction_jumps']
            or (int(fn['symbol_table']), int(fn['symbol_index']), fn['address'], fn['size'])
            != (symbol.table, symbol.index, symbol.value, symbol.size)):
        raise ValueError('missing or inconsistent Linux function identity')
    original = elf.bytes(symbol.section, symbol.value-elf.section(symbol.section).address, symbol.size)
    calls = []
    offset = 0
    for ins in fn['listing']['instructions']:
        raw = bytes.fromhex(ins['bytes'])
        if not 0 < len(raw) <= 15 or ins['offset'] != offset or raw != original[offset:offset+len(raw)]:
            raise ValueError('indexed instruction differs from original')
        if len(raw) == 5 and raw[0] in (0xe8, 0xe9):
            site = symbol.value+offset
            target = _target(site, raw)
            if raw[0] == 0xe8 or not symbol.value <= target < symbol.value+symbol.size:
                calls.append((site, target))
        offset += len(raw)
    if offset != symbol.size:
        raise ValueError('incomplete Linux listing')
    return calls


# Supported unprefixed instructions in the bounded PE call study. Only the
# encodings needed for instruction lengths and flow are interpreted. Reject
# all other families instead of searching for call bytes in operands.
_FIXED = {0x05: 5, 0x68: 5, 0x6a: 2, 0x90: 1, 0xa1: 5, 0xa3: 5,
          0xc2: 3, 0xc3: 1, 0xe8: 5, 0xe9: 5, 0xeb: 2}
_MODRM = {0x03, 0x2a, 0x2b, 0x32, 0x33, 0x38, 0x39, 0x3a, 0x3b, 0x80, 0x81, 0x83, 0x84,
          0x85, 0x88, 0x89, 0x8a, 0x8b, 0x8d, 0xc6, 0xc7, 0xf6, 0xff}
_EXTRA = {0x80: 1, 0x81: 4, 0x83: 1, 0xc6: 1, 0xc7: 4, 0xf6: 1}


def _length(data):
    op = data[0]
    if op in _FIXED:
        return _FIXED[op]
    if 0x50 <= op <= 0x5f:
        return 1
    if data[:2] == b'\xd3\xe2':  # shl edx,cl in the event type width loop
        return 2
    if 0x70 <= op <= 0x7f or 0xb0 <= op <= 0xb7 or op == 0xf3 and data[1] in (0xa5, 0xab):
        return 2
    if 0xb8 <= op <= 0xbf:
        return 5
    pos = 1
    if op == 0x0f:
        if 0x80 <= data[1] <= 0x8f:
            return 6
        if data[1] not in (0x94, 0x95, 0xb6, 0xb7):
            raise ValueError('unsupported two-byte opcode')
        pos += 1
    elif op not in _MODRM and not 0xd8 <= op <= 0xdf:
        raise ValueError('unsupported instruction')
    mode, reg, rm = data[pos] >> 6, data[pos] >> 3 & 7, data[pos] & 7
    if ((op in (0xc6, 0xc7, 0xf6) and reg) or (op == 0xff and reg not in (2, 4))
            or (op == 0x8d and mode == 3)):
        raise ValueError('unsupported operand')
    if mode != 3 and rm == 4:
        pos += 1
        rm = data[pos] & 7
    displacement = 4 if not mode and rm == 5 else (0, 1, 4, 0)[mode]
    return pos+1+displacement+_EXTRA.get(op, 0)


def _switch(pe, site, ins, relocations):
    # Only the unsigned, four-case dispatch of the vote event is supported.
    prior = pe.read_range(site-5, 5, executable=True)
    if (prior[:4] != b'\x83\xf8\x03\x77' or ins[:3] != b'\xff\x24\x85'
            or site+3 not in relocations):
        raise ValueError('unsupported indirect jump')
    table = int.from_bytes(ins[3:], 'little')-pe.base
    if table % 4 or any(table+i not in relocations for i in range(0, 16, 4)):
        raise ValueError('unrelocated switch table')
    words = pe.read_range(table, 16)
    cases = [int.from_bytes(words[i:i+4], 'little')-pe.base for i in range(0, 16, 4)]
    if len(set(cases)) != 4:
        raise ValueError('ambiguous switch')
    return dict(site=site, table=table, cases=cases)


def trace(pe, entry, relocations=()):
    """Walk reachable instructions only, with a 1536-byte limit per candidate."""
    window = next((data[entry-base:entry-base+1536] for base, data in pe.code
                   if base <= entry < base+len(data)), b'')
    stack, decoded, occupied, branches = [entry], {}, set(), set()
    calls, returns, switches = [], [], []
    while stack:
        site = stack.pop()
        if site in decoded:
            continue
        if not entry <= site < entry+len(window):
            raise ValueError('flow leaves bounded window')
        raw = window[site-entry:site-entry+15]
        try:
            size = _length(raw)
        except IndexError:
            raise ValueError('truncated operand') from None
        ins = raw[:size]
        after = site+size
        if len(ins) != size or not occupied.isdisjoint(range(site, after)):
            raise ValueError('truncated or overlapping instructions')
        occupied.update(range(site, after))
        decoded[site] = ins
        op = ins[0]
        if op in (0xc2, 0xc3):
            returns.append((site, int.from_bytes(ins[1:], 'little')))
            continue
        if op == 0xff and ins[1] >> 3 & 7 == 4:
            switch = _switch(pe, site, ins, relocations)
            switches.append(switch)
            branches.update(switch['cases'])
            stack.extend(switch['cases'])
            continue
        if op == 0xe8:
            target = _target(site, ins)
            pe.read_range(target, 1, executable=True)
            calls.append((site, target))
        if (op in (0xe9, 0xeb) or 0x70 <= op <= 0x7f
                or op == 0x0f and 0x80 <= ins[1] <= 0x8f):
            target = _target(site, ins, 1 if size == 2 else 4)
            stack.append(target)
            branches.add(target)
            if op in (0xe9, 0xeb):
                continue
        stack.append(after)
    if not returns or len({n for _, n in returns}) != 1:
        raise ValueError('missing or inconsistent return cleanup')
    end = max(occupied)+1
    for switch in switches:
        site = switch['site']
        if (not {site-5, site-2} <= decoded.keys() or branches.intersection({site-2, site})
                or switch['table'] < end and switch['table']+16 > entry):
            raise ValueError('unproven switch bounds')
    gaps = []
    for site in sorted(decoded):
        if site > entry and site-1 not in occupied:
            left = site-1
            while left-1 not in occupied:
                left -= 1
            pad = window[left-entry:site-entry]
            # Only observed identity LEAs and NOPs at a branch target.
            if site % 16 or pad not in (b'\x8d\x49\x00', b'\x8d\xa4\x24'+bytes(4)+b'\x90'):
                raise ValueError('unaccounted gap in proposed body')
            gaps.append((left, site-left))
    return dict(rva=entry, size=end-entry, covered=len(occupied), instructions=len(decoded), padding=gaps,
                calls=sorted(calls), returns=sorted(returns), stack_bytes=returns[0][1], switches=switches)
