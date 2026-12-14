"""Narrow GCC ia32 observations for polymorphic classes, independent of scoring.

Recognize a default constructor's complete sequence of immediate word stores,
the entry block of a destructor, and whole no-argument getters. A word shared
by a constructor and getter is a proposed storage range. It can still be a
base member, packed values, a subobject or part of a wider member.
"""
from collections import Counter, defaultdict
import re

from .type_evidence import TypeEvidence, key


def _operand(code, start, base):
    """Decode only /0 [base + nonnegative displacement], base eax or ebx."""
    if start >= len(code):
        return None
    modrm = code[start]
    if modrm & 63 != base or modrm >= 192:
        return None
    end = start+1+(0, 1, 4)[modrm >> 6]
    offset = int.from_bytes(code[start+1:end], 'little', signed=True)
    if end <= len(code) and 0 <= offset <= 65532:
        return offset, end


def _lifetime(code, variant):
    # push ebp, establish frame, load this from 8(%ebp). The deleting
    # destructor can save ebx and keep this there across a load into eax.
    if variant.startswith('C'):
        entry = re.match(rb'\x55\x89\xe5\x8b(\x45)\x08', code)
    else:
        entry = re.match(rb'\x55\x89\xe5(?:\x83\xec.)?(?:\x89\x5d\xfc)?\x8b([\x45\x5d])\x08', code, re.S)
    if not entry:
        return []
    pos = entry.end()
    base = (entry[1][0] >> 3) & 7
    accesses = []
    while pos < len(code):
        opcode = code[pos]
        if opcode != 0xc7 and not (variant.startswith('D') and opcode == 0x8b):
            break
        operand = _operand(code, pos+1, base)
        if not operand:
            return []
        offset, end = operand
        row = dict(instruction_offset=pos, offset=offset, size=4, variant=variant)
        if opcode == 0xc7:
            if end+4 > len(code):
                return []
            accesses.append(dict(row, access='write', value=int.from_bytes(code[end:end+4], 'little')))
            pos = end+4
        else:
            accesses.append(dict(row, access='read'))
            pos = end
            if base == 0:  # The load into eax has overwritten this.
                break
    if variant.startswith('C') and code[pos:] != b'\x5d\xc3':
        return []
    return accesses


def _getter(code):
    # Load this, read a word into eax, and return it unchanged. GCC may
    # restore the frame before the final load.
    if not code.startswith(b'\x55\x89\xe5\x8b\x45\x08'):
        return None
    early_pop = code[6:7] == b'\x5d'
    pos = 7 if early_pop else 6
    if code[pos:pos+1] != b'\x8b':
        return None
    operand = _operand(code, pos+1, 0)
    if operand and code[operand[1]:] == (b'\xc3' if early_pop else b'\x5d\xc3'):
        return dict(instruction_offset=pos, offset=operand[0], size=4, access='read')


def infer(program, table):
    """Return JSON-ready observations, unresolved evidence and proposed words."""
    if TypeEvidence(program).describe(table['name']) != table:
        raise ValueError('type table differs from original')
    owner = table['name'][4:]
    if owner.startswith('N') and owner.endswith('E'):
        owner = owner[1:-1]
    member = re.compile(r'_ZN(K?)'+re.escape(owner)+r'(?:([CD][12]|D0)|([1-9][0-9]{0,3})(get\w+))Ev')
    points = {g['subobject_offset']: g['address_point'] for g in table['groups']}
    functions = [s for s in program.symtab if s.kind == 2 and 0 < s.section < len(program.sections)]
    names = Counter(s.name for s in functions)
    entries = Counter(s.value for s in functions)
    writes, problems = [], []
    words = defaultdict(list)
    for sym in functions:
        match = member.fullmatch(sym.name)
        if not match:
            continue
        const, variant, length, getter = match.groups()
        if (variant and const) or (getter and len(getter) != int(length)):
            continue
        identity = dict(symbol=key(sym), name=sym.name)
        section = program.section(sym.section)
        if (names[sym.name] != 1 or entries[sym.value] != 1 or not 0 < sym.size <= 4096
                or section.kind != 1 or section.flags & 6 != 6):
            problems.append(dict(identity, reason='ambiguous or unsupported function extent'))
            continue
        code = program.bytes(sym.section, sym.value-section.address, sym.size)
        if getter:
            read = _getter(code)
            if read:
                words[read['offset']].append(dict(identity, getter=getter, **read))
            else:
                problems.append(dict(identity, reason='not a simple word getter'))
            continue

        rows = _lifetime(code, variant)
        # Require the complete set of address points at the expected offsets
        # before using any of the other accesses from this entry sequence.
        pointers = [r for r in rows if r['access'] == 'write' and
                    (r['offset'] in points or r['value'] in points.values())]
        if len(pointers) != len(points) or {r['offset']: r['value'] for r in pointers} != points:
            problems.append(dict(identity, variant=variant, reason='unsupported sequence or vptr placements'))
            continue
        for row in rows:
            offset = row['offset']
            if row in pointers:
                writes.append(dict(identity, address_point=row['value'], **row))
            else:
                words[offset].append(dict(identity, **row))

    fields = []
    for offset, evidence in sorted(words.items()):
        getters = sorted({r['getter'] for r in evidence if 'getter' in r})
        values = sorted({r['value'] for r in evidence if r.get('variant', '').startswith('C')})
        word = dict(offset=offset, size=4, getters=getters, initial_values=values, evidence=evidence)
        if offset % 4 or any(p in points or (p != offset and p in words)
                             for p in range(offset-3, offset+4)):
            problems.append(dict(word, reason='unaligned or overlapping word'))
        elif len(values) != 1 or not getters:
            problems.append(dict(word, reason='requires consistent initialization and an independent getter'))
        else:
            fields.append(word)
    minimum = max([p+4 for p in points]+[f['offset']+4 for f in fields])
    return dict(table=table['table'], vptr_writes=writes, fields=fields, minimum_size=minimum,
                ambiguities=problems)
