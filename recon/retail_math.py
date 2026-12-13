"""Provisional Mat3 locations by linked x87 arithmetic and access patterns.

The search population is limited to short, straight-line frame functions with
callee cleanup. A frame prefix alone does not identify an instruction boundary.
Require a unique complete family, contiguous modulo alignment, in any order.
"""
import re
import sqlite3

from .config import ReconError
from .retail_calls import _length, trace
from .retail_dispatch import _indexed
from .type_evidence import key, unique


def _signature(instructions):
    multiply = add = negate = local = 0
    offsets = set()
    for raw in instructions:
        op = raw[0]
        if not 0xd8 <= op <= 0xdf:
            continue
        mode, group, base = raw[1] >> 6, raw[1] >> 3 & 7, raw[1] & 7
        if mode == 3:
            if 0xc1 <= raw[1] <= 0xc7 and op == 0xde:
                add += 1  # faddp
            elif op == 0xd8 and group == 1:
                multiply += 1
            elif raw == b'\xd9\xe0':
                negate += 1
            elif op != 0xd9 or group not in (0, 1):  # fld or fxch
                raise ValueError('unsupported x87 register operation')
            continue
        if (mode > 1 or base == 4 or not mode and base == 5
                or (op, group) not in {(0xd8, 0), (0xd8, 1), (0xd9, 0), (0xd9, 2), (0xd9, 3)}):
            raise ValueError('unsupported x87 operand')
        disp = int.from_bytes(raw[2:], 'little', signed=True)
        if base == 5:
            if disp >= 0 or disp % 4:
                raise ValueError('unexpected x87 frame access')
            local += op == 0xd9 and group in (2, 3)
        else:
            offsets.add(disp)
        multiply += op == 0xd8 and group == 1
        add += op == 0xd8 and group == 0
    return multiply, add, negate, tuple(sorted(offsets)), local


def _linux(elf, db, methods):
    family = {}
    for name, method in methods.items():
        if method['owner'] != 'dice::hfe::Mat3':
            continue
        if method['state'] != 'unique' or db is None:
            raise ValueError('missing unique indexed Mat3 declaration')
        ref = unique(method['candidates'], 'Mat3 definition')
        symbol, data, starts = _indexed(elf, db, ref['name'])
        if (key(symbol), symbol.value, symbol.size) != (ref['symbol'], ref['address'], ref['size']):
            raise ValueError('Mat3 symbol disagrees with Linux original')
        points = sorted(starts)+[len(data)]
        instructions = [data[a:b] for a, b in zip(points, points[1:])]
        for raw in instructions:
            # The Linux compiler also emits dec ecx and a scalar SSE load/spill.
            if (raw == b'\x49' or len(raw) == 8 and raw.startswith(b'\xf3\x0f\x10\x05')
                    or len(raw) == 5 and raw.startswith(b'\xf3\x0f\x11\x45')):
                continue
            if _length(raw) != len(raw):
                raise ValueError('unexpected Linux instruction boundary')
        signature = _signature(instructions)
        if (signature in family or not signature[0] or not signature[3]
                or not set(signature[3]) <= set(range(0, 36, 4))):
            raise ValueError('missing, ambiguous or unsupported Linux Mat3 signature')
        family[signature] = name
    if len(family) != 5:
        raise ValueError('expected five distinct Mat3 methods')
    return family


def _frame(window):
    instructions = []
    pos = 0
    while pos < len(window):
        raw = window[pos:pos+15]
        op = raw[0]
        if op in (0xc3, 0xe9, 0xeb, 0xff, 0x0f) or 0x70 <= op <= 0x7f:
            break
        size = _length(raw)
        if size > len(raw):
            break
        instructions.append(raw[:size])
        pos += size
        if op == 0xc2:
            if raw[1:3] in (b'\x04\x00', b'\x08\x00') and instructions[-2] == b'\x5d':
                return instructions
            break
    raise ValueError('unsupported window')


def discover(elf, db, pe, methods):
    """Return observations only. Never use prior ranges, rebuilt objects or scores."""
    choices, bodies = {}, {}
    counts = dict(frames=0, straight=0, arithmetic=0)
    result = dict(state='unresolved', counts=counts, associations=choices)
    try:
        family = _linux(elf, db, methods)
        for (mul, add, neg, offsets, local), name in family.items():
            choices[name] = dict(state='unresolved', candidates=[], via='x87 arithmetic, matrix offsets and local stores',
                                 linux_symbol=methods[name]['candidates'][0]['symbol'],
                                 signature=dict(multiply=mul, add=add, negate=neg,
                                                offsets=list(offsets), local_stores=local))
        if sum(len(data) for _, data in pe.code) > 16 << 20:
            raise ValueError('PE code exceeds Mat3 search limit')
        arithmetic = {s[:3] for s in family}
        for base, data in pe.code:
            for frame in re.finditer(b'\x55\x8b\xec', data):
                counts['frames'] += 1
                if counts['frames'] > 65536:
                    raise ValueError('too many PE frame candidates')
                start = frame.start()
                try:
                    instructions = _frame(data[start:start+512])
                    counts['straight'] += 1
                    signature = _signature(instructions)
                except (IndexError, ValueError):
                    continue
                counts['arithmetic'] += signature[:3] in arithmetic
                if signature not in family:
                    continue
                rva = base+start
                choices[family[signature]]['candidates'].append(rva)

        for row in choices.values():
            if len(row['candidates']) > 1:
                row['state'] = 'ambiguous'
        if any(len(row['candidates']) != 1 for row in choices.values()):
            raise ValueError('missing or ambiguous Mat3 signature in PE')
        for name, row in choices.items():
            rva = row['candidates'][0]
            body = bodies[rva] = trace(pe, rva)
            # operator* has an extra return buffer before the right operand.
            by_value = methods[name]['method'] == 'operator*'
            cleanup = 8 if by_value else methods[name]['stack_bytes']
            if body['stack_bytes'] != cleanup or len(body['calls']) != int(by_value):
                raise ValueError('unexpected Mat3 call count or cleanup')
        end = None
        for start, body in sorted(bodies.items()):
            if start % 16 or end is not None and start != end:
                raise ValueError('not one contiguous aligned Mat3 family')
            stop = start+body['size']
            end = (stop+15) & ~15
            if end > stop and pe.read_range(stop, end-stop, executable=True) != b'\xcc'*(end-stop):
                raise ValueError('unexpected Mat3 alignment padding')
        for row in choices.values():
            row.update(state='corroborated', body=bodies[row['candidates'][0]])
        result.update(state='corroborated', reason='Five distinct linked arithmetic and access patterns in one family')
    except (ValueError, IndexError, KeyError, TypeError, ReconError, sqlite3.Error) as error:
        result['reason'] = str(error)
    return result
