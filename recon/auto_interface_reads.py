"""Recognize complete ID dispatches on a primary and optional secondary receiver."""
import json
import re

from . import auto_headers, auto_id_linkage, auto_partial, auto_startup, build, source, type_declarations


# Each early equality must return the original receiver at the common exit.
# Only the last comparison can return a nonzero base adjustment.
_PRIMARY = re.compile(
    rb'\x55\x89\xe5\x8b\x55\x0c\x3b\x15....\x8b\x4d\x08\x89\xc8\x74.'
    rb'(?:\x3b\x15....\x74.){0,6}\x31\xc0\x3b\x15....\x0f\x44\xc1\x5d\xc3', re.S)
_SECONDARY = re.compile(
    rb'\x55\x89\xe5\x8b\x4d\x0c\x3b\x0d....\x8b\x45\x08\x89\xc2\x74.'
    rb'(?:\x3b\x0d....\x74.){0,6}\x83\xc0([\x01-\x7f])\x31\xd2\x3b\x0d....'
    rb'\x0f\x44\xd0\x5d\x89\xd0\xc3', re.S)


def _reads(code):
    if match := _SECONDARY.fullmatch(code):
        if match[1][0] % 4:
            return
        exit_at, last = len(code)-4, len(code)-11
    elif _PRIMARY.fullmatch(code):
        exit_at, last = len(code)-2, len(code)-9
    else:
        return
    branches = range(17, last-2, 8)
    if any(pos+2+code[pos+1] != exit_at for pos in branches):
        return
    loads = [8, *(pos-4 for pos in branches[1:]), last]
    return bool(match), [int.from_bytes(code[pos:pos+4], 'little') for pos in loads]


def _branches(cls, body, adjusted):
    """Match the whole source before splitting any branch or eliminating a receiver alias."""
    name = cls.rsplit('::', 1)[1]
    direct = 'const_cast<'+name+'*>(this)'
    cast = r'const_cast\s*<\s*'+re.escape(name)+r'\s*\*\s*>\s*\(\s*this\s*\)'
    alias = re.match(r'\{\s*'+re.escape(name)+r'\s*\*\s*(?:const\s+)?(\w+)\s*=\s*'+cast+r'\s*;', body)
    receiver = re.escape(alias[1]) if alias else cast
    tail = body[alias.end() if alias else 1:]
    argument, checks, base = None, [], None
    for secondary in range(1+adjusted):
        result = receiver
        if secondary:
            result = r'static_cast\s*<\s*((?:\w+::)*\w+)\s*\*\s*>\s*\(\s*'+result+r'\s*\)'
        branch = re.match(r'\s*if\s*\(([^(){};]+)\)\s*(\{)?\s*return\s+'+result+r'\s*;\s*(?(2)\})', tail)
        if not branch:
            return
        tests = branch[1].split('||')
        if secondary:
            base = branch[3]
            if len(tests) != 1 or base in ('void', name):
                return
        for test in tests:
            condition = re.fullmatch(r'\s*(\w+)\s*==\s*((?:\w+::)*IID_\w+)\s*', test)
            if (not condition or argument not in (None, condition[1])
                    or alias and alias[1] in (condition[1], 'this')):
                return
            argument = condition[1]
            checks.append(condition[2])
        tail = tail[branch.end():]
    if not re.fullmatch(r'\s*return\s+0\s*;\s*\}', tail) or len(checks) != len(set(checks)):
        return
    lines = ['{']
    for i, identifier in enumerate(checks):
        value = direct
        if base and i == len(checks)-1:
            value = '&static_cast<'+base+'&>(*'+direct+')'
        lines.append('    if ('+argument+' == '+identifier+') return '+value+';')
    return argument, checks, base, '\n'.join([*lines, '    return 0;', '}'])


def _nested(key):
    scope, name = key
    return '_ZN'+''.join(str(len(s))+s for s in (*scope, name))+'E'


def _object(image, key, address):
    """Bind the spelling and the read to one aligned, immutable, namespace-qualified object."""
    name = _nested(key)
    objects = [s for s in image.symtab if s.name == name]
    if len(objects) != 1 or address % 4:
        return False
    sym, = objects
    if ((sym.value, sym.kind, sym.binding, sym.visibility, sym.size) != (address, 1, 1, 0, 4)
            or not 0 < sym.section < len(image.sections)):
        return False
    section = image.section(sym.section)
    return (section.kind == 1 and section.flags == 2 and not image.relocated(address, 4)
            and image.at(address, 4)[0] == sym.section)


def _getters(image, cls, owner, declaration, facts, keys):
    """Drop redundant block declarations only for already matched loads of the same object."""
    getters = {}
    lines = declaration.splitlines(True)
    scope = tuple(cls.split('::')[:-1])
    for getter, prefix in [('getInterfaceID', 'IID_'), ('getClassID', 'CID_')]:
        methods = [m for m in owner['virtuals'] if m['name'] == getter]
        if len(methods) != 1:
            continue
        method, = methods
        start = method['line']-1
        block = ''.join(lines[start:start+4])
        local = re.fullmatch(
            r'\s*virtual\s+unsigned\s+int\s+'+getter+r'\s*\(\s*\)\s*(const\s*)?\{\s*'
            r'extern\s+unsigned\s+int\s+('+prefix+r'\w+)\s*;\s*return\s+\2\s*;\s*\}\s*', block)
        if not local or not re.fullmatch(r'\s*extern unsigned int '+local[2]+r';\s*', lines[start+1]):
            continue
        key = scope, local[2]
        if key not in keys:
            continue
        name = ('_ZNK' if local[1] else '_ZN')+''.join(str(len(s))+s for s in (*cls.split('::'), getter))+'Ev'
        symbols = image.functions.get(name, ())
        if len(symbols) != 1:
            return
        symbol, = symbols
        read = re.fullmatch(rb'\x55\xa1(.{4})\x89\xe5\x5d\xc3', auto_startup._code(image, symbol), re.S)
        if (symbol.binding != 2 or symbol.visibility or build.record_key(symbol) not in auto_partial.bound(facts, None)
                or not read or not _object(image, key, int.from_bytes(read[1], 'little'))):
            return
        getters[key] = (int.from_bytes(read[1], 'little'), getter, bool(local[1]), name)
        lines[start+1] = '\n'
    return ''.join(lines), getters


def dispatch(image, obj, cls, method, files, text, declaration, facts, data):
    """A linked dispatch can reuse IDs already externalized by an earlier getter trial."""
    _, name, body = method
    if not name.startswith('_ZNK') or not name.endswith('14queryInterfaceEj'):
        return
    reads = _reads(auto_startup._code(image, image.functions[name][0]))
    if not reads or not (parsed := _branches(cls, body, reads[0])):
        return
    arg, names, base, replacement = parsed
    definitions = source.definitions(text).get(cls+'::queryInterface', ())
    if (len(names) != len(reads[1]) or len(definitions) != 1 or definitions[0][2] != 'unsignedint'+arg
            or len(set(reads[1])) != len(names)):
        return
    owners = [d for d in type_declarations.analyze(declaration)['declarations'] if d['name'] == cls]
    if len(owners) != 1 or owners[0]['issues']:
        return
    if base and (not any(b['name'] == base and b['public'] and not b['virtual'] for b in owners[0]['bases'][1:])
                 or any(re.search(r'\boperator\s*(?:&|\bbitand\b)', source.masked(data.decode()))
                        for data in files.values() if b'operator' in data)):
        return
    registry = auto_headers._constants(auto_headers._clean(data))
    if not registry:
        return
    scope = tuple(cls.split('::')[:-1])
    keys = {}
    for identifier, address in zip(names, reads[1]):
        *prefix, word = identifier.split('::')
        matches = [key for key in registry if key[1] == word]
        if len(matches) != 1:
            return
        key, = matches
        if (key[0] not in [scope[:i]+tuple(prefix) for i in range(2, len(scope)+1)]
                or not _object(image, key, address)):
            return
        keys[key] = address
    # A direct registry include can expose both getters, including a class
    # ID that the dispatch does not use. Verify each affected load separately.
    checked = _getters(image, cls, owners[0], declaration, facts, registry)
    if not checked:
        return
    header, getters = checked
    literals = {k: registry[k] for k in getters if registry[k][1] is not None}
    stored = {_nested(k) for k in literals}
    if stored and any(s.name in stored and s.section for s in obj.symtab):
        # A local read by a verified getter can carry its own section
        # comparison. Keep this storage and the exact access together.
        # Qualifying the call prevents a derived override from changing
        # the value tested by the original dispatch.
        pair = [k for k in keys.keys() & literals.keys() if getters[k][1] == 'getInterfaceID']
        if len(pair) != 1 or not _storage(image, obj, facts, literals, getters):
            return
        key, = pair
        addr, getter, const, _ = getters[key]
        word = key[1]
        if word not in names or keys[key] != addr:
            return
        receiver = cls.rsplit('::', 1)[1]
        call = ('' if const else 'const_cast<'+receiver+'*>(this)->')+receiver+'::'+getter+'()'
        replacement = replacement.replace(' == '+word+')', ' == '+call+')')
        header = declaration
        del keys[key]
    else:
        keys.update((k, v[0]) for k, v in getters.items())
    linked = auto_id_linkage.externalize(image, data, {word for _, word in keys})
    checked = auto_headers._constants(auto_headers._clean(linked))
    if checked and all(checked[key][:2] == ('unsigned int', None) for key in keys):
        return replacement, header, linked


def _storage(image, obj, facts, entries, getters):
    """Keep only whole, already verified read-only contributions in their measured order."""
    names = {_nested(key): key for key in entries}
    sections = [i for i, section in enumerate(obj.sections) if section.name == '.rodata']
    if len(sections) != 1 or 'checks order {"name": ".rodata"}' not in facts:
        return
    index, = sections
    section = obj.section(index)
    if ((section.kind, section.flags, section.alignment, section.size) != (1, 2, 4, len(names)*4)
            or obj.relocations.get(index)):
        return
    symbols = [s for s in obj.symtab if s.section == index and s.kind != 3]
    if len(symbols) != len(names) or {s.name for s in symbols} != names.keys():
        return
    originals = [s for s in image.symtab if s.name in names]
    if len(originals) != len(names) or {s.name for s in originals} != names.keys():
        return
    linked = {s.name: s for s in originals}
    base = min(s.value for s in originals)
    origin = originals[0].section
    span = [[origin, '.rodata', 4, ''], base, base+section.size]
    if 'span '+json.dumps(span) not in facts or auto_id_linkage._declarations(image, entries).keys() != entries.keys():
        return
    for i, symbol in enumerate(sorted(symbols, key=lambda s: s.value)):
        key = names[symbol.name]
        original = linked[symbol.name]
        offset = 4*i
        if ((symbol.value, symbol.kind, symbol.visibility, symbol.size) != (offset, 1, 0, 4)
                or symbol.binding != 0 or (original.section, original.value) != (origin, base+offset)
                or 'checks data '+json.dumps(dict(alignment=4, name=symbol.name, size=4)) not in facts
                or 'checks rodata '+json.dumps(dict(name='.rodata+'+hex(offset), size=4)) not in facts
                or int.from_bytes(obj.bytes(index, offset, 4), 'little') != int(entries[key][1].rstrip('uU'), 0)):
            return
        functions = obj.functions.get(getters[key][3], ())
        if len(functions) != 1:
            return
        getter, = functions
        rels = [r for r in obj.relocations.get(getter.section, ())
                if getter.value <= r.offset < getter.value+getter.size]
        if (getter.binding != 2 or getter.visibility or len(rels) != 1 or rels[0].kind != 1
                or rels[0].offset != getter.value+2 or rels[0].symbol.kind != 3
                or rels[0].symbol.section != index or rels[0].symbol.value
                or auto_startup._code(obj, getter) != b'\x55\xa1'+offset.to_bytes(4, 'little')+b'\x89\xe5\x5d\xc3'):
            return
    return True
