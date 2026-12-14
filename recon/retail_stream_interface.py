"""Named Linux primary IStream prefix and interface-ID comparisons on ia32.

Only the common prefix is projected. No conclusion about secondary tables,
Windows implementations or the order of class-specific methods follows.
"""
import re

from .retail_dispatch import _indexed
from .type_evidence import key, unique
from .type_signatures import _names, qualified


_PREFIX = ('6addRefEv', '6getRefEv', '7releaseEv', '14queryInterfaceEj',
           '4readEPvj', '5writeEPKvj', '4skipEj', '17getAvailableBytesEv',
           '5cloneEv', '7canReadEv', '8canWriteEv', '10flushWriteEv')


def interface(evidence, name):
    """Follow only the unique public primary path, retaining inherited methods."""
    if not isinstance(name, str) or not re.fullmatch(r'[A-Za-z_]\w*', name, re.ASCII):
        raise ValueError('expected a simple stream class name')
    table = evidence.describe('_ZTVN4dice3hfe2io'+str(len(name))+name+'E')
    group = unique([g for g in table['groups'] if g['subobject_offset'] == 0], 'primary stream table')
    node = table['hierarchy'][table['type']]
    owners = set()
    while True:
        owner = qualified(node['name'])
        if owner in owners:
            raise ValueError('ambiguous primary stream hierarchy')
        owners.add(owner)
        if owner == 'dice::hfe::io::IStream':
            break
        base = unique([b for b in node['bases'] if b['offset'] == 0], 'primary stream base')
        if not base['public']:
            raise ValueError('non-public stream base')
        node = table['hierarchy'][base['type']]

    elf = evidence.program
    slots = []
    if len(group['slots']) < len(_PREFIX):
        raise ValueError('incomplete IStream prefix')
    for i, suffix in enumerate(_PREFIX):
        slot = group['slots'][i]
        target = unique(slot['targets'], 'primary stream slot')
        symbol = unique(elf.functions.get(target['name'], ()), 'named stream method')
        prefix = '_ZNK' if i == 3 else '_ZN'
        if (slot['index'] != i or 'target_name' in target or not symbol.name.startswith(prefix)
                or symbol.value != slot['address'] or key(symbol) != target['symbol']
                or not symbol.size or symbol.binding not in (1, 2)
                or elf.section(symbol.section).kind != 1 or elf.section(symbol.section).flags & 6 != 6
                or elf.at(symbol.value, symbol.size)[0] != symbol.section):
            raise ValueError('invalid primary stream slot')
        parts, tail = _names(symbol.name[len(prefix):])
        if ('::'.join(parts[:-1]) not in owners or str(len(parts[-1]))+parts[-1]+tail != suffix):
            raise ValueError('unexpected stream role or owner')
        slots.append(dict(name=symbol.name, linux_slot=i, windows_slot=i))
    return dict(table=table['table'], slots=slots, groups=len(table['groups']))


def _word(evidence, address):
    elf = evidence.program
    obj = unique([s for s in elf.symtab if s.kind == 1 and s.value == address
                  and 0 < s.section < len(elf.sections)], 'IID data address')
    names, tail = _names(obj.name[3:])
    if (not obj.name.startswith('_ZN') or tail != 'E'
            or names[:-1] not in (['dice', 'hfe'], ['dice', 'hfe', 'io'])
            or not re.fullmatch(r'IID_\w+', names[-1]) or obj.binding not in (1, 2)
            or address % 4 or obj.size != 4 or elf.at(address, 4)[0] != obj.section
            or elf.section(obj.section).flags & 7 != 2
            or unique(evidence.objects[obj.name], 'IID data object') != obj):
        raise ValueError('expected a named read-only IID word')
    value = unique(evidence.words(obj), 'IID word')
    if not value:
        raise ValueError('zero IID')
    return value


def _comparisons(code, starts, *, review=False):
    """Track the second argument through register moves to equality decisions.

    Registers contain 'iid', an absolute word address, or None. Follow both
    arms of each test. Never collect incidental constants or textual operands.
    """
    if not code.startswith(b'\x55\x89\xe5') or not {0, 1, 3} <= starts or len(code) > 512:
        raise ValueError('unsupported queryInterface frame')
    points = sorted(starts)+[len(code)]
    instructions = {a: code[a:b] for a, b in zip(points, points[1:])}
    return decisions(instructions, review=review)


def decisions(instructions, *, windows=False, review=False):
    """Trace the argument in a framed function, with thiscall or a stack receiver."""
    argument = 8 if windows else 12
    cleanup = b'\xc2\x04\x00' if windows else b'\xc3'
    registers = [None]*8
    if windows and review:
        registers[1] = 'this'
    pending = [((3, tuple(registers), None), frozenset())]
    seen, addresses = set(), set()
    returned = False
    while pending:
        state, path = pending.pop()
        pc, registers, flag = state
        if pc in path:
            raise ValueError('cyclic queryInterface flow')
        if state in seen:
            continue
        seen.add(state)
        path = path | {pc}
        if len(seen) > 512 or pc not in instructions:
            raise ValueError('unbounded or misaligned queryInterface flow')
        raw = instructions[pc]
        op, size = raw[0], len(raw)
        pc += size
        regs = list(registers)

        def write(dst, value=None):
            if dst in (4, 5):
                raise ValueError('queryInterface frame overwritten')
            regs[dst] = value

        mod = raw[1] if size >= 2 else 0
        reg, rm = mod >> 3 & 7, mod & 7
        if raw == b'\x5d' and instructions.get(pc) == cleanup:
            returned = True
            continue
        if (review and not windows and raw == b'\x5d' and instructions.get(pc) == b'\x89\xd0'
                and instructions.get(pc+2) == cleanup):
            returned = True  # move EDX to EAX after restoring the frame
            continue
        if (review and windows and op == 0x85 and size == 2 and mod >= 0xc0 and reg == rm
                and regs[reg] == 'this'):
            # The receiver's null test guards a subobject adjustment. Its
            # branch is real control flow, but contributes no interface ID.
            flag = 'receiver'
        elif review and not windows and raw == b'\x8d\x74\x26\x00':
            pass  # lea esi,[esi+0] alignment
        elif op == 0x8b and size == 3 and mod & 0xc7 == 0x45 and raw[2] in (8, 12):
            write(reg, 'iid' if raw[2] == argument else None)
        elif op in (0x89, 0x8b) and size == 2 and mod >= 0xc0:
            dst, src = (rm, reg) if op == 0x89 else (reg, rm)
            write(dst, regs[src])
        elif op == 0xa1 and size == 5 or op == 0x8b and size == 6 and mod & 0xc7 == 5:
            write(0 if op == 0xa1 else reg, int.from_bytes(raw[-4:], 'little'))
        elif op in (0x39, 0x3b):
            left = regs[reg]
            if size == 6 and mod & 0xc7 == 5:
                right = int.from_bytes(raw[2:], 'little')
            elif size == 2 and mod >= 0xc0:
                right = regs[rm]
            elif size == 3 and mod & 0xc7 == 0x45 and raw[2] == argument:
                right = 'iid'
            else:
                raise ValueError('unsupported queryInterface comparison')
            if right == 'iid':
                left, right = right, left
            if left != 'iid' or not isinstance(right, int):
                raise ValueError('comparison does not test the IID parameter')
            flag = right
        elif (op in (0x74, 0x75) and size == 2 or raw[:2] in (b'\x0f\x84', b'\x0f\x85') and size == 6
              or raw[:2] in (b'\x0f\x44', b'\x0f\x45') and size == 3 and raw[2] >= 0xc0):
            if flag is None:
                raise ValueError('unknown queryInterface condition')
            if flag != 'receiver':
                addresses.add(flag)
            if size == 3:  # cmove or cmovne
                write(raw[2] >> 3 & 7)
            else:
                jump = pc+int.from_bytes(raw[1 if size == 2 else 2:], 'little', signed=True)
                pending.append(((jump, registers, flag), path))
        elif raw[:2] in (b'\x0f\x94', b'\x0f\x95') and size == 3 and 0xc0 <= raw[2] <= 0xc7:
            if not isinstance(flag, int):
                raise ValueError('unknown queryInterface comparison result')
            addresses.add(flag)
            write(raw[2] & 3)  # writing AL or AH invalidates EAX
        elif op in (0x31, 0x29, 0x33) and size == 2 and mod >= 0xc0 and reg == rm:
            write(reg)
            flag = None
        elif op in (0x23, 0x1b, 0x2b, 0x0b) and size == 2 and mod >= 0xc0:
            write(reg)
            flag = None
        elif op == 0x8d and size == 3 and mod >> 6 == 1 and rm != 4:
            write(reg)
        elif op == 0x83 and size == 3 and mod & 0xf8 in (0xc0, 0xe0, 0xe8):
            write(rm)
            flag = None
        elif 0xb8 <= op <= 0xbf and size == 5:
            write(op-0xb8)
        elif op == 0xeb and size == 2 or op == 0xe9 and size == 5:
            pc += int.from_bytes(raw[1:], 'little', signed=True)
        elif raw != b'\x90':
            raise ValueError('unsupported queryInterface instruction')
        pending.append(((pc, tuple(regs), flag), path))
    if not returned or not addresses:
        raise ValueError('no supported queryInterface decisions')
    return addresses


def identifiers(evidence, db, shape, *, review=False):
    """Return distinct named IID values compared by the linked primary queryInterface."""
    table = unique([s for s in evidence.program.symtab if s.kind == 1 and key(s) == shape['table']],
                   'linked stream table')
    original = interface(evidence, qualified(table.name).split('::')[-1])
    if db is None or any(shape.get(k) != v for k, v in original.items()):
        raise ValueError('missing index or inconsistent primary stream interface')
    name = original['slots'][3]['name']
    _, data, starts = _indexed(evidence.program, db, name)
    return sorted({_word(evidence, address) for address in _comparisons(data, starts, review=review)})
