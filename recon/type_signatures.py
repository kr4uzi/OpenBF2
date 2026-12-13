"""Observations about ia32 vtable methods from the ELF and indexed c++filt output."""
from collections import defaultdict
from contextlib import closing, nullcontext
from hashlib import sha256
import json
import re

from . import disasm
from .type_evidence import key


def _names(encoded):
    """Read only simple length-prefixed identifiers. Leave the ABI suffix intact."""
    parts = []
    while length := re.match(r'[1-9][0-9]{0,4}', encoded):
        count = int(length[0])
        start = length.end()
        name = encoded[start:start+count]
        if len(name) != count or not re.fullmatch(r'[a-zA-Z_]\w*', name, re.ASCII) or len(parts) >= 64:
            raise ValueError('unsupported C++ identifier')
        parts.append(name)
        encoded = encoded[start+count:]
    return parts, encoded


def qualified(name):
    """Recover a simple, possibly nested class name from an Itanium RTTI or vtable symbol."""
    if not name.startswith(('_ZTI', '_ZTV')):
        raise ValueError('expected type information or vtable symbol')
    nested = name.startswith('N', 4)
    names, suffix = _names(name[5:] if nested else name[4:])
    if (nested and (len(names) < 2 or suffix != 'E')) or (not nested and (len(names) != 1 or suffix)):
        raise ValueError('unsupported class name '+name)
    return '::'.join(names)


def _parse(name, prototype):
    # Ordinary non-template method names do not encode a return type.
    # The demangler expands substitutions and types in the parameter list.
    if not name.startswith('_ZN'):
        raise ValueError('unsupported member encoding')
    const = name.startswith('_ZNK')
    parts, suffix = _names(name[4:] if const else name[3:])
    destructor = None
    if parts and re.fullmatch(r'D[012]Ev', suffix):
        destructor = suffix[:2]
        method = '~'+parts[-1]
        suffix = suffix[2:]
    elif len(parts) >= 2 and suffix.startswith('E'):
        method = parts.pop()
    else:
        raise ValueError('unsupported member encoding')
    owner = '::'.join(parts)
    prefix = owner+'::'+method+'('
    ending = ') const' if const else ')'
    if not prototype.startswith(prefix) or not prototype.endswith(ending):
        raise ValueError('demangled owner, member or qualifier differs')
    parameters = prototype[len(prefix):-len(ending)]
    if (suffix == 'Ev') != (not parameters) or not re.fullmatch(r'[a-zA-Z0-9_: ,*&<>.()\[\]]*', parameters):
        raise ValueError('unsupported parameter list')
    # Keep nested template arguments and function pointers intact. A split
    # on commas or the last opening parenthesis would lose their structure.
    pairs = {'(': ')', '[': ']', '<': '>'}
    stack = []
    for char in parameters:
        if char in pairs:
            stack.append(pairs[char])
        elif char in ')]>' and (not stack or stack.pop() != char):
            raise ValueError('unbalanced parameter list')
    if stack:
        raise ValueError('unbalanced parameter list')
    return dict(owner=owner, method=method, const=const, parameters=parameters, destructor=destructor)


def _prototype(db, symbol):
    if db is None:
        raise ValueError('missing disassembly index')
    rows = db.execute('SELECT metadata FROM functions WHERE name=? AND address=?',
                      (symbol.name, symbol.value))
    found = []
    for row in rows:
        entry = json.loads(row[0])
        if (entry.get('symbol_table'), entry.get('symbol_index'), entry.get('name'),
            entry.get('address'), entry.get('size')) == (
                symbol.table, symbol.index, symbol.name, symbol.value, symbol.size):
            found.append(entry.get('prototype'))
    if len(found) != 1 or not isinstance(found[0], str) or found[0] == symbol.name:
        raise ValueError('missing or ambiguous indexed signature')
    return found[0]


def signatures(config, program_name, program, table):
    """Index observations by normal mangled name. Never collapse equal display names.

    A thunk records its own symbol separately from its named target. Slots
    with no symbols remain unnamed in the input table. A resolved signature
    says nothing about the matching state of a function or of the table.
    """
    requested = defaultdict(dict)
    for group in table['groups']:
        for slot in group['slots']:
            for target in slot['targets']:
                name = target.get('target_name', target['name'])
                requested[name][target['symbol']] = dict(target, address=slot['address'])
    definitions = defaultdict(list)
    by_id = {}
    for symbol in program.symtab:
        if symbol.kind == 2 and 0 < symbol.section < len(program.sections):
            by_id[key(symbol)] = symbol
            if symbol.name in requested:
                definitions[symbol.name].append(symbol)
    addresses = {s.value for choices in definitions.values() for s in choices}
    aliases = defaultdict(list)
    for symbol in by_id.values():
        if symbol.value in addresses:
            aliases[symbol.value].append(dict(name=symbol.name, symbol=key(symbol)))

    db = disasm.open_index(config, program_name, expected_sha=sha256(program.data).hexdigest())
    result = {}
    with closing(db) if db is not None else nullcontext():
        for name, targets in requested.items():
            choices = definitions[name]
            row = dict(state='unresolved', symbol=None, owner=None, method=None, const=None,
                       parameters=None, return_type=None, destructor=None, prototype=None,
                       thunks=[t for t in targets.values() if 'target_name' in t], aliases=[])
            result[name] = row
            if len(choices) != 1:
                row.update(reason='missing or ambiguous definition', candidates=[key(s) for s in choices])
                continue
            symbol = choices[0]
            row.update(symbol=key(symbol), address=symbol.value, weak=symbol.binding == 2,
                       aliases=[a for a in aliases[symbol.value] if a['symbol'] != key(symbol)])
            try:
                for sid, target in targets.items():
                    source = by_id.get(sid)
                    if not source or (source.name, source.value) != (target['name'], target['address']):
                        raise ValueError('slot target identity differs')
                    if 'target_name' in target:
                        thunk = re.fullmatch(r'_ZTh(n?)([0-9]+)_(.+)', source.name)
                        if (not thunk or '_Z'+thunk[3] != name or
                                (-1 if thunk[1] else 1)*int(thunk[2]) != target.get('this_adjustment')):
                            raise ValueError('thunk target or adjustment differs')
                row['prototype'] = _prototype(db, symbol)
                row.update(_parse(name, row['prototype']), state='resolved')
            except ValueError as error:
                row['reason'] = str(error)
    return result
