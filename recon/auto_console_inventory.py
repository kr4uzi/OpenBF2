"""Read the linked console binding family as private source hypotheses only.

An emission site is useful for a compiler experiment. It does not establish
source ownership, a matching definition or a valid registration on its own.
"""
from collections import Counter, defaultdict
from contextlib import closing
from hashlib import sha256
import json
import re

from match import ELF
from match.layout import derive
from . import auto_plan, disasm
from .config import ReconError


_INIT = '_Z41__static_initialization_and_destruction_0ii'
_METHODS = {
    'D0Ev': 'D0', 'D1Ev': 'D1',
    '14isObjectActiveEv': 'isObjectActive',
    '19executeObjectMethodEv': 'executeObjectMethod',
    '22getReturnValueAsStringEv': 'getReturnValueAsString',
    '16setArgFromStringEiRKSs': 'setArgFromString',
    '14objectHasRangeEv': 'objectHasRange',
    '14getObjectRangeEv': 'getObjectRange',
    '22getObjectRangeAsStringEv': 'getObjectRangeAsString',
    '16checkObjectRangeEb': 'checkObjectRange',
    '22getObjectDeltaAsStringEv': 'getObjectDeltaAsString',
}
_REQUIRED = set(_METHODS.values()) - {'getObjectDeltaAsString'}
_CONST = {s for s in _METHODS.values() if s.startswith(('get', 'is', 'object'))}
_TYPE = re.compile(r'(?:unsigned int|[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*\*?)', re.ASCII)


def _key(symbol):
    return f'{symbol.table}:{symbol.index}'


def _parse(name, instance=False):
    """Use component lengths. The anonymous namespace itself can contain a mangled name."""
    const = name.startswith('_ZNK')
    if not name.startswith('_ZN') or (instance and const):
        return
    rest = name[4 if const else 3:]
    parts = []
    while len(parts) < 10 and (length := re.match('[1-9][0-9]{0,3}', rest)):
        stop = length.end()+int(length[0])
        part, rest = rest[length.end():stop], rest[stop:]
        if len(part) != int(length[0]):
            return
        if part.startswith('_GLOBAL__N_'):
            break
        if not re.fullmatch('[a-zA-Z_][a-zA-Z0-9_]*', part):
            return
        parts.append(part)
    else:
        return
    if parts[:2] != ['dice', 'hfe']:
        return
    if not re.match('[1-9][0-9]', rest):
        return
    end = 2+int(rest[:2])
    match = re.fullmatch(('consoleObject' if instance else 'ConsoleClass')+r'([1-9][0-9]{0,4})', rest[2:end])
    if not match or end >= len(rest):
        return
    if instance:
        if rest[end:] != 'E':
            return
        method = None
    else:
        method = _METHODS.get(rest[end:])
        if not method or (method in _CONST) != const:
            return
    return '::'.join(parts), part, int(match[1]), method


def _decoded(instructions):
    """Keep offsets and branch targets with the verified bytes of each instruction."""
    targets, decoded = set(), []
    for ins in instructions:
        code = bytes.fromhex(ins['bytes'])
        decoded.append((ins['offset'], code))
        if code[0] in (0xe9, 0xeb) or 0x70 <= code[0] <= 0x7f or (
                code[0] == 15 and len(code) == 6 and 0x80 <= code[1] <= 0x8f):
            displacement = code[1:] if code[0] != 15 else code[2:]
            targets.add(ins['offset']+len(code)+int.from_bytes(displacement, 'little', signed=True))
    return targets, decoded


def _stores(instructions):
    """Track only immediate values through straight-line initializer instructions.

    Unknown effects discard constants. Calls, branch targets and control flow
    delimit blocks. A second conflicting or unresolved store removes the field.
    """
    targets, decoded = _decoded(instructions)
    values, writes = {}, defaultdict(set)
    for offset, code in decoded:
        if offset in targets:
            values.clear()
        op = code[0]
        if 0xb8 <= op <= 0xbf and len(code) == 5:
            values[op-0xb8] = int.from_bytes(code[1:], 'little')
        elif op == 0x31 and len(code) == 2 and code[1] >= 0xc0 and code[1] & 7 == (code[1] >> 3) & 7:
            values[code[1] & 7] = 0
        elif op == 0xa3 and len(code) == 5:
            writes[int.from_bytes(code[1:], 'little')].add(values.get(0))
        elif op == 0x89 and len(code) == 6 and code[1] & 0xc7 == 5:
            writes[int.from_bytes(code[2:], 'little')].add(values.get((code[1] >> 3) & 7))
        elif code[:2] == b'\xc7\x05' and len(code) == 10:
            writes[int.from_bytes(code[2:6], 'little')].add(int.from_bytes(code[6:], 'little'))
        elif op in (0x89, 0xc7, 0xc6) and len(code) > 1 and code[1] < 0xc0:
            continue  # Memory destination, no register change.
        elif op == 0xa1:
            values.pop(0, None)
        elif op in (0x8b, 0x8d) and len(code) > 1:
            values.pop((code[1] >> 3) & 7, None)
        elif op == 0x83 and len(code) == 3 and code[1] == 0xec:
            values.pop(4, None)
        else:
            values.clear()
    return {a: next(iter(v)) for a, v in writes.items() if len(v) == 1 and None not in v}


def _instructions(db, image, row):
    record = dict(row, unit_table=str(row['unit_table']), unit_index=str(row['unit_index']))
    data = disasm.read_function(db, disasm.function_id(auto_plan.PROGRAM, record))
    if (not data or not data['coverage'] or data['failure'] or data['alias'] != 'false'
            or any(data.get(k) != v for k, v in record.items())):
        return []
    listing = data['listing']
    if listing['origin'] != row['address'] or listing['inside_instruction_jumps']:
        return []
    sym = image.symtab[row['symbol_index']]
    section = image.section(sym.section)
    raw = image.bytes(sym.section, sym.value-section.address, sym.size)
    pos = 0
    for ins in listing['instructions']:
        try:
            code = bytes.fromhex(ins['bytes'])
        except (ValueError, TypeError):
            return []
        if not code or pos != ins['offset'] or raw[pos:pos+len(code)] != code:
            return []
        pos += len(code)
    return listing['instructions'] if pos == len(raw) else []


def _metadata(db, image, row):
    return _stores(_instructions(db, image, row))


def _literal(image, address):
    if type(address) is not int:
        return
    for sec in image.sections:
        if (sec.name.startswith('.rodata') and sec.kind == 1 and sec.flags & 7 == 2
                and sec.address <= address < sec.address+sec.size):
            start = sec.offset+address-sec.address
            text, sep, _ = image.data[start:min(start+256, sec.offset+sec.size)].partition(b'\0')
            if sep and re.fullmatch(rb'[ -~]+', text):
                return text.decode('ascii')


def _fields(image, writes, obj):
    """The base layout is a hint. Preserve unknowns rather than guessing types from code sizes."""
    def value(offset):
        return writes.get(obj.value+offset)

    def type_name(offset):
        name = _literal(image, value(offset))
        return name if name and _TYPE.fullmatch(name) else None

    low, high, kind = value(24), value(28), value(4)
    if high is not None and high > 10:
        high = None
    if low is not None and low > 10:
        low = None
    if high is not None and low is not None and high < low:
        high = low = None
    name = _literal(image, value(12))
    args = [type_name(80+4*i) for i in range(high)] if high is not None else None
    return dict(name=name if name and re.fullmatch('[a-zA-Z0-9_.]+', name) else None, result=type_name(76),
                arguments=args, min_args=low, max_args=high, kind=kind if kind in range(4) else None)


def inventory(config, image=None, *, units=None):
    """Return bounded weak families by emitting unit. Class numbers are integers."""
    image = image or ELF.read(config.original(auto_plan.PROGRAM))
    if image.kind != 2:
        raise ReconError('console inventory requires an executable')
    db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=sha256(image.data).hexdigest())
    if db is None:
        raise ReconError('console inventory requires indexed disassembly')
    with closing(db):
        return _collect(image, db, derive(image)[0], units=units)


def _emitted(row, anonymous, named):
    """The file record which emitted a weak hook, or None.

    The layout places most hooks between functions of one file. A hook between several candidate files
    belongs to the candidate whose static constructor carries the name of the hook's anonymous namespace:
    the compiler names both after the first global definition of the file.
    """
    if row['unit_basis'] in ('anchored', 'bounded') and row['emitted_index'] and not row['unit_candidates']:
        return row['symbol_table'], row['emitted_index']
    scope = named.get(anonymous)
    if scope and row['unit_candidates'] and scope in {
            (c['table'], c['index']) for c in json.loads(row['unit_candidates'])}:
        return scope


def _collect(image, db, layout, *, units=None):
    names = Counter(s.name for s in image.symtab if 0 < s.section < len(image.sections))
    starts = Counter(r['address'] for r in layout)
    addresses = Counter((s.section, s.value) for s in image.symtab if s.kind == 1 and s.size)
    globals_ = {s.name for s in image.symtab if s.binding == 1 and s.kind in (1, 2)
                and 0 < s.section < len(image.sections) and names[s.name] == 1}
    initializers, objects, hooks = defaultdict(list), defaultdict(list), defaultdict(lambda: defaultdict(list))
    constructors = set()
    for symbol in image.symtab:
        if symbol.scope and symbol.kind == 2 and symbol.name.startswith('_GLOBAL__I_'):
            constructors.add((symbol.scope, symbol.name[len('_GLOBAL__I_'):]))
        if (symbol.scope and symbol.kind == 1 and symbol.binding == 0 and symbol.size >= 164
                and 'consoleObject' in symbol.name and 0 < symbol.section < len(image.sections)
                and addresses[symbol.section, symbol.value] == 1 and names[symbol.name] == 1):
            sec = image.section(symbol.section)
            if (sec.kind != 8 or sec.flags & 7 != 3 or symbol.value < sec.address
                    or symbol.value+symbol.size > sec.address+sec.size):
                continue
            if parsed := _parse(symbol.name, instance=True):
                objects[symbol.scope, *parsed[:3]].append(symbol)
    # Anonymous namespaces named by a global whose constructor exists in exactly one file record.
    files = Counter(name for _, name in constructors)
    named = {'_GLOBAL__N_'+name: scope for scope, name in constructors
             if files[name] == 1 and name in globals_ and re.fullmatch('_Z[a-zA-Z0-9_]+', name)}
    for row in layout:
        if row['name'] == _INIT and row['binding'] == 'local' and row['unit_basis'] == 'record':
            initializers[row['unit_table'], row['unit_index']].append(row)
        if ('ConsoleClass' not in row['name'] or row['binding'] != 'weak'
                or starts[row['address']] != 1 or names[row['name']] != 1):
            continue
        parsed = _parse(row['name'])
        if parsed and (scope := _emitted(row, parsed[1], named)):
            symbol = image.symtab[row['symbol_index']]
            section = image.section(symbol.section)
            if (symbol.size and section.kind == 1 and section.flags & 6 == 6
                    and section.address <= symbol.value
                    and symbol.value+symbol.size <= section.address+section.size):
                hooks[scope, *parsed[:3]][parsed[3]].append(symbol)
    owners = {}
    for key, entries in hooks.items():
        scope, namespace, anonymous, number = key
        if (not _REQUIRED.issubset(entries) or any(len(v) != 1 for v in entries.values())
                or len(objects[key]) != 1 or len(initializers[scope]) != 1):
            continue
        unit = '%d:%d' % scope
        if units is not None and unit not in units:
            continue
        if unit not in owners:
            anchor = anonymous.removeprefix('_GLOBAL__N_')
            if not (re.fullmatch('_Z[a-zA-Z0-9_]+', anchor) and anchor in globals_ and (scope, anchor) in constructors):
                anchor = None
            owners[unit] = dict(unit=unit, file=initializers[scope][0]['unit'], namespace=namespace,
                                anchor=anchor, anonymous=anonymous, deterministic=anchor is not None,
                                classes={}, writes=_metadata(db, image, initializers[scope][0]))
        owner = owners[unit]
        if (namespace, anonymous) != (owner['namespace'], owner['anonymous']):
            continue
        obj, = objects[key]
        owner['classes'][number] = dict(number=number, object=_key(obj), size=obj.size,
                                        hooks={k: _key(v[0]) for k, v in entries.items()},
                                        sizes={k: v[0].size for k, v in entries.items()},
                                        **_fields(image, owner['writes'], obj))
    for owner in owners.values():
        del owner['writes']
    return owners
