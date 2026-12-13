"""Project one named ia32 event interface. Windows slot order remains a hypothesis.

Only a single primary chain and the ordinary two-entry Itanium destructor
are supported. Event numbers are independent observations from getter bodies.
"""
import re

from .type_evidence import key, unique
from .type_signatures import _names, qualified


def _stem(class_name):
    if not isinstance(class_name, str) or not re.fullmatch(r'[A-Za-z_]\w*', class_name, re.ASCII):
        raise ValueError('expected a simple event class name')
    return '4dice3hfe'+str(len(class_name))+class_name


def _method(evidence, name):
    elf = evidence.program
    symbol = unique(elf.functions.get(name, ()), 'event function '+name)
    if (symbol.binding not in (1, 2) or not symbol.size
            or elf.section(symbol.section).flags & 6 != 6 or elf.section(symbol.section).kind != 1
            or elf.at(symbol.value, symbol.size)[0] != symbol.section
            or unique(evidence.methods[symbol.value], 'event method address') != symbol):
        raise ValueError('unsupported event method '+name)
    return symbol


def interface(evidence, class_name):
    """Read the named table without consulting event numbers or registration."""
    stem = _stem(class_name)
    table = evidence.describe('_ZTVN'+stem+'E')
    group = unique(table['groups'], 'primary event group')
    graph, root = table['hierarchy'], table['type']
    owners = {qualified(node['name']) for node in graph.values()}
    if (group['subobject_offset'] or len(owners) != len(graph)
            or any(len(node['bases']) > 1 or any(b['offset'] or not b['public'] for b in node['bases'])
                   for node in graph.values())):
        raise ValueError('unsupported event inheritance')
    bases = graph[root]['bases']
    base = graph[bases[0]['type']]['name'] if bases else None
    names = []
    for slot in group['slots']:
        target = unique(slot['targets'], 'event table slot')
        symbol = _method(evidence, target['name'])
        if (symbol.value != slot['address'] or target['symbol'] != key(symbol)
                or 'target_name' in target or symbol.name in names):
            raise ValueError('unsupported or repeated event target')
        names.append(symbol.name)

    pair = ['_ZN'+stem+code+'Ev' for code in ('D1', 'D0')]
    getter = '_ZNK'+stem+'7getTypeEv'
    if getter not in names or pair[0] not in names:
        raise ValueError('missing event getter or destructor')
    first = names.index(pair[0])
    if names[first:first+2] != pair:
        raise ValueError('expected an adjacent D1/D0 destructor pair')
    slots, inherited, members = [], [], set()
    for i, name in enumerate(names):
        if i in (first, first+1):
            continue
        if not name.startswith('_ZN'):
            raise ValueError('unsupported event target encoding')
        parts, suffix = _names(name[4:] if name.startswith('_ZNK') else name[3:])
        owner = '::'.join(parts[:-1])
        if owner not in owners or not re.fullmatch(r'E[A-Za-z0-9_]+', suffix):
            raise ValueError('unexpected event method owner or encoding')
        # The ABIs can place a class's overloads in different orders.
        if (owner, parts[-1]) in members:
            raise ValueError('unsupported overloaded event method')
        members.add((owner, parts[-1]))
        output = slots if owner == 'dice::hfe::'+class_name else inherited
        output.append(dict(name=name, linux_slot=i, windows_slot=i-int(i > first)))
    getter_slot = unique([s['windows_slot'] for s in slots if s['name'] == getter], 'event getter')
    return dict(table=table['table'], base=base, windows_slots=len(names)-1, getter_slot=getter_slot,
                getter=getter, slots=slots, inherited=inherited)


def number(evidence, class_name):
    """Read a unique initialized dice::hfe::GE* word addressed by getType()."""
    elf = evidence.program
    getter = _method(evidence, '_ZNK'+_stem(class_name)+'7getTypeEv')
    code = elf.bytes(*elf.at(getter.value, getter.size), getter.size)
    # push ebp, mov eax,[absolute], mov ebp,esp, pop ebp, ret
    if code[:2] != b'\x55\xa1' or code[6:] != b'\x89\xe5\x5d\xc3':
        raise ValueError('unsupported event getter load')
    address = int.from_bytes(code[2:6], 'little')
    word = unique([s for s in elf.symtab if s.kind == 1 and s.value == address
                   and 0 < s.section < len(elf.sections)], 'event data address')
    if (not word.name.startswith('_ZN4dice3hfe') or address % 4 or word.size != 4
            or word.binding not in (1, 2) or elf.at(address, 4)[0] != word.section
            or elf.section(word.section).flags & 7 != 2
            or unique(evidence.objects[word.name], 'event data symbol') != word):
        raise ValueError('unsupported event data word')
    names, suffix = _names(word.name[3:])
    if len(names) != 3 or suffix != 'E' or not re.fullmatch(r'GE\w+', names[-1]):
        raise ValueError('expected a named event data word')
    return unique(evidence.words(word), 'event number')
