"""Bounded, advisory virtual slot observations for Linux ia32 worker packets."""
from collections import Counter
import re

from .type_evidence import TypeEvidence, key, unique
from .type_signatures import _names, qualified


def _member(name):
    if not name.startswith('_ZN') or len(name) > 1024:
        raise ValueError('unsupported member')
    parts, tail = _names(name[4:] if name.startswith('_ZNK') else name[3:])
    if len(parts) < 2 or not re.fullmatch(r'E[A-Za-z0-9_]+', tail):
        raise ValueError('not an ordinary member')
    owner = parts[:-1]
    encoded = ''.join(str(len(part))+part for part in owner)
    return '::'.join(owner), parts[-1], '_ZTV'+('N'+encoded+'E' if len(owner) > 1 else encoded)


def _instructions(elf, target, function):
    listing = function['listing']
    if (function['coverage'] is not True or function.get('failure') or listing['inside_instruction_jumps'] != []
            or (function['name'], function['symbol_table'], function['symbol_index'],
                function['address'], function['size'], listing['origin']) !=
               (target.name, target.table, target.index, target.value, target.size, target.value)
            or not 0 < target.size <= 65536):
        raise ValueError('unsupported listing')
    data = elf.bytes(*elf.at(target.value, target.size), target.size)
    offset, ins = 0, []
    for entry in listing['instructions']:
        text = entry['bytes']
        if type(entry['offset']) is not int or entry['offset'] != offset or len(text) > 45:
            raise ValueError('invalid instruction offset or length')
        raw = bytes.fromhex(text)
        if not 0 < len(raw) <= 15 or not data.startswith(raw, offset):
            raise ValueError('instruction bytes differ')
        ins.append(raw)
        offset += len(raw)
    if offset != target.size:
        raise ValueError('incomplete listing')
    return ins


def _ordinary_return(tail):
    """A small forward-only integer tail with a plain return.

    Reject an unknown epilogue, including callee cleanup of a hidden result
    pointer that could move the receiver away from the first stack argument.
    """
    if not tail or tail[-1] != b'\xc3':
        return False
    starts, offset = set(), 0
    for raw in reversed(tail[:-1]):
        starts.add(offset)
        offset -= len(raw)
        op = raw[0]
        if ((op in (0x5d, 0x90, 0xc9) and len(raw) == 1)
                or (0xb8 <= op <= 0xbf and len(raw) == 5)):
            continue
        if 0x70 <= op <= 0x7f and len(raw) == 2 and offset+2+raw[1] in starts and raw[1] < 128:
            continue
        if op not in (0x01, 0x29, 0x31, 0x39, 0x3b, 0x85, 0x89, 0x8b) or len(raw) < 2:
            return False
        mode, rm = raw[1] >> 6, raw[1] & 7
        if not (mode == 3 and len(raw) == 2 or mode == 1 and rm != 4 and len(raw) == 3):
            return False
    return True


def _dispatch(ins):
    """Recognize only a first call, anchored at the actual function entry."""
    if len(ins) < 8 or ins[:2] != [b'\x55', b'\x89\xe5']:
        return
    if (ins[2][:2], len(ins[2])) not in ((b'\x83\xec', 3), (b'\x81\xec', 6)):
        return
    frame = int.from_bytes(ins[2][2:], 'little', signed=True)
    if not 4 <= frame <= 65536 or frame % 4:
        return
    i = 3
    # Optional callee-save spills must be within the frame and above the
    # outgoing argument. No branches, calls or arbitrary writes are skipped.
    while i < len(ins) and len(ins[i]) == 3 and ins[i][0] == 0x89 and ins[i][1] in (0x5d, 0x75, 0x7d):
        disp = int.from_bytes(ins[i][2:], 'little', signed=True)
        if not -frame < disp < 0 or disp % 4:
            return
        i += 1
    if len(ins) < i+5:
        return
    load, vptr, argument, call = ins[i:i+4]
    if len(load) != 3 or load[0] != 0x8b or load[1] & 0xc7 != 0x45 or load[2] != 8:
        return
    receiver = load[1] >> 3 & 7
    if receiver in (4, 5) or len(vptr) != 2 or vptr[0] != 0x8b or vptr[1] & 0xc7 != receiver:
        return
    base = vptr[1] >> 3 & 7
    if base in (4, 5, receiver) or argument != bytes((0x89, receiver*8+4, 0x24)):
        return
    if (len(call) < 2 or call[0] != 0xff or call[1] & 0x3f != 0x10+base
            or (call[1] >> 6, len(call)) not in ((0, 2), (1, 3), (2, 6))):
        return
    disp = int.from_bytes(call[2:], 'little', signed=True)
    if disp >= 0 and disp % 4 == 0 and _ordinary_return(ins[i+4:]):
        return sum(map(len, ins[:i+3])), disp


def _observe(elf, target, function):
    owner, _, name = _member(target.name)
    ins = _instructions(elf, target, function)
    evidence = TypeEvidence(elf)
    table = evidence.describe(name)
    primary = unique([g for g in table['groups'] if not g['subobject_offset']], 'primary table')
    ancestors = {qualified(table['hierarchy'][t]['name']) for t in primary['types']}
    if len(ancestors) != len(primary['types']) or owner not in ancestors:
        raise ValueError('ambiguous primary owners')
    entries = primary['slots']
    index = unique([s['index'] for s in entries if s['address'] == target.value], 'target slot')
    if unique(elf.functions[target.name], 'target function') != target:
        raise ValueError('target differs from original')
    addresses = Counter(s['address'] for s in entries)

    def resolve(i):
        if not 0 <= i < len(entries):
            return
        slot = entries[i]
        if len(slot['targets']) != 1 or addresses[slot['address']] != 1:
            return
        item = slot['targets'][0]
        try:
            cls, method, _ = _member(item['name'])
            symbol = unique(elf.functions[item['name']], 'slot target')
            section = elf.section(symbol.section)
            if (cls in ancestors and key(symbol) == item['symbol'] and symbol.value == slot['address']
                    and symbol.size and symbol.binding in (1, 2) and section.flags & 6 == 6 and section.kind == 1
                    and elf.at(symbol.value, symbol.size)[0] == symbol.section):
                return dict(index=i, owner=cls, method=method, symbol=item['symbol'])
        except ValueError:
            return

    current = resolve(index)
    if not current or current['symbol'] != key(target):
        raise ValueError('ambiguous target')
    first = max(0, min(index-6, len(entries)-12))
    slots = [row for i in range(first, first+12) if (row := resolve(i))]
    calls = []
    if site := _dispatch(ins):
        offset, disp = site
        if row := resolve(disp//4):
            calls.append(dict(row, offset=offset, displacement=disp))
    return dict(owner=owner, table=table['table'], target_slot=index, slots=slots, calls=calls)


def observe(elf, target, function):
    """Return linked observations or an empty dict when the target is uncertain."""
    try:
        return _observe(elf, target, function)
    except (ValueError, KeyError, IndexError, TypeError, AttributeError):
        return {}


def render(elf, target, function):
    """A standalone packet section. Never copy indexed assembly or inferred names."""
    row = observe(elf, target, function)
    if not row:
        return ''
    lines = ['## Linked Linux ia32 virtual slots',
             f"{row['owner']} primary table {row['table']}, target slot {row['target_slot']}. "
             "Slots are zero-based. Runtime overrides are possible."]
    for call in row['calls']:
        lines.append(f"At +0x{call['offset']:x}, the indirect call passes `this` and uses its vptr +0x{call['displacement']:x} "
                     f"(slot {call['index']}, {call['owner']}::{call['method']}).")
    for slot in row['slots']:
        label = '' if slot['owner'] == row['owner'] else slot['owner']+'::'
        lines.append(f"- Slot {slot['index']} (+0x{4*slot['index']:x}) {label}{slot['method']}")
    text = '\n'.join(lines)+'\n'
    return text if len(text.encode('utf-8')) <= 1536 else ''
