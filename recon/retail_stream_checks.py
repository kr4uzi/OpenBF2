"""Check two capability slots after prediction, independently of table discovery.

Agreement describes a return expression only. It cannot establish which field
or delegated object a displacement denotes, a function boundary or a match.
"""
import re

from .type_signatures import _names


# Each expression covers a complete straight-line path including the return
# or tail jump. Only the named displacement and boolean operands may vary.
_CONSTANT = r'(?:(?:31|33|32|30) c0|b0 (0[01])|b8 (0[01]) 00 00 00)'
_LINUX = (
    ('constant', rf'55 89 e5 {_CONSTANT} 5d c3'),
    ('constant', rf'55 {_CONSTANT} 89 e5 5d c3'),
    ('constant', rf'55 89 e5 5d {_CONSTANT} c3'),
    # EAX = this, load a 32-bit field into EDX or ECX, test the same register.
    ('field_nonzero', r'55 89 e5 8b 45 08 5d 8b 50 (..) 85 d2 0f 95 c0 0f b6 c0 c3'),
    ('field_nonzero', r'55 89 e5 8b 45 08 5d 8b 48 (..) 85 c9 0f 95 c0 0f b6 c0 c3'),
    # Replace the caller's this argument with this->stream, load its vptr,
    # restore EBP and tail-jump through the delegated slot.
    ('delegate', r'55 89 e5 8b 45 08 8b 40 (..) 89 45 08 8b 10 5d ff 62 (..)'),
)
_WINDOWS = (
    ('constant', _CONSTANT+' c3'),
    ('field_nonzero', r'33 c0 39 41 (..) 0f 95 c0 c3'),
    ('field_nonzero', r'83 79 (..) 00 0f 95 c0 c3'),
    ('field_nonzero', r'8b 41 (..) 85 c0 0f 95 c0 c3'),
    ('delegate', r'8b 49 (..) 8b 01 ff 60 (..)'),
    ('delegate', r'8b 49 (..) 8b 11 ff 62 (..)'),
)


def _classify(raw, *, linux, review=False):
    text = raw.hex(' ')
    forms = _LINUX if linux else _WINDOWS
    if linux and review and raw.startswith(b'\x55\x89\xe5\x81\xec'):
        # Allocate the outgoing argument area, pass the member as this,
        # dispatch through its table and zero-extend the returned byte.
        size = int.from_bytes(raw[5:9], 'little')
        if 4 <= size <= 65536 and size % 4 == 0:
            forms += (('delegate', r'55 89 e5 81 ec .. .. .. .. 8b 45 08 8b 40 (..) 8b 10 '
                                   r'89 04 24 ff 52 (..) 89 ec 5d 0f b6 c0 c3'),)
    for kind, pattern in forms:
        match = re.fullmatch(pattern, text) if linux else re.match(pattern, text)
        if not match:
            continue
        result = dict(kind=kind)
        if kind == 'constant':
            result['value'] = '01' in match.groups()
        else:
            offset = int(match[1], 16)
            if not 0 < offset < 128 or offset % 4:
                raise ValueError('unsupported stream member offset')
            result['offset'] = offset
            if kind == 'delegate':
                disp = int(match[2], 16)
                if disp not in (9*4, 10*4):
                    raise ValueError('unsupported delegated capability slot')
                result['slot'] = disp//4
        return result, (match.end()+1)//3
    raise ValueError('unsupported capability return sequence')


def classify_linux(elf, symbol, *, review=False):
    """Read the full sized ELF definition, never a prefix of its body."""
    if (elf.kind != 2 or not 0 < symbol.size <= 32 or elf.function(symbol.name) != symbol
            or elf.section(symbol.section).kind != 1):
        raise ValueError('expected one short ELF capability definition')
    section, offset = elf.at(symbol.value, symbol.size)
    if section != symbol.section:
        raise ValueError('ELF capability outside declared section')
    return _classify(elf.bytes(section, offset, symbol.size), linux=True, review=review)[0]


def _windows(pe, fixups, rva):
    if type(rva) is not int:
        raise ValueError('invalid capability entry')
    raw = next((data[rva-base:rva-base+32] for base, data in pe.code
                if base <= rva < base+len(data)), b'')
    result, size = _classify(raw, linux=False)
    if any(field in fixups for field in range(rva-3, rva+size)):
        raise ValueError('unexpected relocation in capability method')
    return result


def check(elf, pe, fixups, methods, *, review=False):
    """Inspect only the two proposed canRead and canWrite entries."""
    rows = []
    for slot, method in ((9, 'canRead'), (10, 'canWrite')):
        row = dict(name='', windows_slot=slot, state='unresolved')
        rows.append(row)
        try:
            choices = [m for m in methods if m.get('windows_slot') == slot or m.get('linux_slot') == slot]
            if len(choices) != 1 or not all(type(choices[0].get(k)) is int and choices[0][k] == slot
                                            for k in ('linux_slot', 'windows_slot')):
                raise ValueError('missing or inconsistent capability slot')
            name = choices[0].get('name')
            if not isinstance(name, str) or not name.startswith('_ZN'):
                raise ValueError('missing capability name')
            row['name'] = name
            parts, suffix = _names(name[4:] if name.startswith('_ZNK') else name[3:])
            if len(parts) < 2 or parts[-1] != method or suffix != 'Ev':
                raise ValueError('unexpected capability name')
            linux = row['linux'] = classify_linux(elf, elf.function(name), review=review)
            windows = row['windows'] = _windows(pe, fixups, choices[0].get('windows_rva'))
            if linux == windows:
                row.update(state='agree', reason='same capability return expression')
            elif linux['kind'] == windows['kind'] == 'constant':
                row.update(state='different', reason='opposite constant returns')
            elif (review and linux['kind'] == windows['kind'] == 'delegate'
                  and linux['offset'] == windows['offset'] and linux['slot'] != windows['slot']):
                row.update(state='different', reason='different delegated slot at the same member offset')
            else:
                row['reason'] = 'cannot establish equivalent member layout or delegation'
        except ValueError as error:
            row['reason'] = str(error)
    return rows
