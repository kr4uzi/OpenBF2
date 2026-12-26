"""Generate bounded repairs for the content and binding of measured weak copies."""
from collections import Counter, defaultdict
import re

from . import auto_id_linkage, auto_interface_variants as variants, auto_startup, auto_weak_inline, build, source


def requested(image, obj, owner, facts, wanted):
    """The cached object and the original must each contain one visible native definition."""
    if image.kind != 2 or obj.kind != 1:
        return
    for sid, name in sorted(wanted.items()):
        qualified = auto_weak_inline.method(name)
        if (not qualified or not qualified.startswith('dice::hfe::') or sid in owner.rows
                or len(image.functions.get(name, ())) != 1 or len(obj.functions.get(name, ())) != 1):
            continue
        target, actual = image.functions[name][0], obj.functions[name][0]
        if (build.record_key(target) != sid or target.binding != 2 or actual.binding not in (1, 2)
                or any(s.kind != 2 or not s.section or s.visibility or not 0 < s.size <= 1024
                       for s in (target, actual))):
            continue
        measured = 'checks function '+sid in facts or 'header_copies function '+sid in facts
        if not (measured and 'binding '+sid in facts):
            yield sid, name, qualified, target, actual, measured


def bound_ids(image, rows, unit, program):
    """Find bound ID methods missing content on one object without consulting old rejections."""
    if not program or not rows or image.kind != 2:
        return {}
    facts = next(iter(rows.values()))['facts']
    if any(row['facts'] != facts for row in rows.values()):
        return {}
    counts = Counter(facts)
    if counts['unit '+unit+' '+program] != 1:
        return {}
    wanted = {}
    for fact, count in counts.items():
        match = re.fullmatch(r'binding ([0-9]{1,6}):([0-9]{1,9})', fact)
        if not match or count != 1:
            continue
        sid = fact[8:]
        if sid in rows or counts['checks function '+sid] or counts['header_copies function '+sid]:
            continue
        try:
            symbol = image.tables[int(match[1])][int(match[2])]
        except LookupError:
            continue
        if (build.record_key(symbol) == sid and symbol.binding == 2 and symbol.kind == 2
                and (auto_weak_inline.method(symbol.name) or '').rpartition('::')[2] in variants.IDENTIFIERS):
            wanted[sid] = symbol.name
    return wanted


def embedded_ids(image, obj, owner, wanted):
    """Require the literal in the private object to equal the original's absolute read."""
    facts = set(next(iter(owner.rows.values()))['facts'])
    result = {}
    for sid, name, qualified, target, actual, measured in requested(image, obj, owner, facts, wanted):
        if measured or actual.binding != 2:
            continue
        member = qualified.rsplit('::', 1)[1]
        original, candidate = auto_startup._code(image, target), auto_startup._code(obj, actual)
        if member in ('getClassID', 'getInterfaceID') and name.endswith('Ev'):
            load = re.fullmatch(rb'\x55\xa1(.{4})\x89\xe5\x5d\xc3', original, re.S)
            literal = re.fullmatch(rb'\x55\xb8(.{4})\x89\xe5\x5d\xc3', candidate, re.S)
        elif member in ('queryImplementation', 'queryInterface') and name.endswith('Ej'):
            # Both compare the ID argument, then return the receiver or null.
            tail = rb'\x0f\x44\x45\x08\x5d\xc3'
            load = re.fullmatch(rb'\x55\x8b\x15(.{4})\x31\xc0\x89\xe5\x39\x55\x0c'+tail, original, re.S)
            literal = re.fullmatch(rb'\x55\x31\xc0\x89\xe5\x81\x7d\x0c(.{4})'+tail, candidate, re.S)
        else:
            continue
        if load and literal:
            address = int.from_bytes(load[1], 'little')
            section, offset = image.at(address, 4)
            if (not address % 4 and image.section(section).flags == 2 and not image.relocated(address, 4)
                    and image.bytes(section, offset, 4) == literal[1]):
                result[sid] = name
    return result


def linked(image, owner, files, jobs, bodies):
    """An already weak method can still embed an ID instead of reading the original external object."""
    if variants.REGISTRY not in files:
        return
    registry = files[variants.REGISTRY]
    groups = defaultdict(list)
    requested = set()
    for sid, name, qualified, target, actual, measured in jobs:
        member = qualified.rsplit('::', 1)[1]
        if measured or actual.binding != 2 or member not in variants.IDENTIFIERS:
            continue
        key = qualified, name.startswith('_ZNK')
        if key not in bodies:
            continue
        body = bodies[key][1]
        ids = set(re.findall(r'\b(?:IID|CID)_\w+', source.masked(body)))
        reads = variants._read_names(image, auto_startup._code(image, target), ids, registry)
        if not reads:
            continue
        proposed = auto_id_linkage.externalize(image, registry, reads)
        if proposed != registry:
            groups[proposed].append(sid)
            requested.update(reads)
    # A shared registry can serve several weak methods in this exact
    # object. Require one replay to prove all of them, retaining the
    # individual alternatives if a member fails.
    if len(groups) > 1 and sum(map(len, groups.values())) <= 8:
        combined = auto_id_linkage.externalize(image, registry, requested)
        if combined != registry and combined not in groups:
            members = sorted(sid for group in groups.values() for sid in group)
            yield 'linked weak IDs', members, {owner.path: files[owner.path], variants.REGISTRY: combined}
    for proposed, members in groups.items():
        if len(members) <= 8:
            yield 'linked weak IDs', members, {owner.path: files[owner.path], variants.REGISTRY: proposed}


def _accessor(text, declaration, qualified, const):
    """The ordinary slot parser excludes templated return types. Accept one measured field read."""
    cls, function = qualified.rsplit('::', 1)
    definitions = source.definitions(text).get(qualified, ())
    if len(definitions) != 1 or definitions[0][2]:
        return
    lo, hi, _ = definitions[0]
    lines = text.splitlines(True)
    block = ''.join(lines[lo-1:hi])
    suffix = r'\s*\(\s*\)'+(r'\s*const' if const else '')
    impl = re.fullmatch(r'\s*(std::\w+<\w+\*?>\s*&)\s*'+re.escape(cls.split('::')[-1]+'::'+function)
                        +suffix+r'\s*\{\s*return\s+(m_\w+);\s*\}\s*', block)
    if not impl:
        return
    from . import type_declarations
    types = [t for t in type_declarations.analyze(declaration)['declarations'] if t['name'] == cls]
    if len(types) != 1:
        return
    methods = [m for m in types[0]['virtuals'] if m['name'] == function]
    if len(methods) != 1 or not methods[0]['standalone'] or methods[0]['pure']:
        return
    header = declaration.splitlines(True)
    i = methods[0]['line']-1
    match = re.match(r'^\s*virtual\s+'+re.escape(impl[1])+r'\s+'+re.escape(function)+suffix+r'\s*;',
                     header[i])
    if not match:
        return
    header[i] = header[i][:match.end()-1]+' { return '+impl[2]+'; }'+header[i][match.end():]
    lines[lo-1:hi] = ['\n'*block.count('\n')]
    return ''.join(lines), ''.join(header)


def local(owner, files, header, jobs, reference):
    """Do not split an ABI pair over two independent trials."""
    path = owner.path
    text, declaration = files[path].decode(), files[header].decode()
    variants_by_class = defaultdict(dict)
    for sid, name, qualified, target, actual, measured in jobs:
        if actual.binding != 1:
            continue
        if dtor := re.fullmatch(r'(_ZN.+)D([01])Ev', name):
            variants_by_class[dtor[1]][dtor[2]] = sid
        elif measured and name.endswith('Ev') and '::get' in qualified:
            moved = _accessor(text, declaration, qualified, name.startswith('_ZNK'))
            if moved and _accessor(reference, declaration, qualified, name.startswith('_ZNK')):
                yield 'container accessor', [sid], {path: moved[0].encode(), header: moved[1].encode()}
    for prefix, members in variants_by_class.items():
        if members.keys() != {'0', '1'}:
            continue
        name = prefix+'D1Ev'
        if not auto_weak_inline.move(reference, declaration, name):
            continue
        if moved := auto_weak_inline.move(text, declaration, name):
            yield 'destructor pair', sorted(members.values()), {path: moved[0].encode(), header: moved[1].encode()}


def annotated_event(image, scoped, checks, cls, text, header):
    """Retry the original getter check with source annotations excluded from the identifier count."""
    masked, decl = source.masked(text), source.masked(header)
    checked = auto_startup._event_id(image, scoped, checks, cls, masked, decl)
    if not checked:
        return
    constant = re.search(r'(?m)^namespace \{\s*const int (GE\w+) = [0-9]+;', masked)
    if not constant:
        return
    name = constant[1]
    definition = re.compile(r'(?m)^int +'+cls+r'::getType\(\) const\s*\{\s*return '+name+r';\s*\}')
    match = definition.search(masked)
    blank = re.search(r'(?m)^\n(?=class '+cls+r' : public )', header)
    virtual = re.search(r'(?m)^    virtual int +getType\(\) const;', header)
    if (not match or not blank or not virtual or match.start() < constant.end()
            or text[match.start():match.end()] != match[0]):
        return
    # Leave the constant outside the anonymous namespace. Keep any other
    # helper definitions private and all remaining line positions intact.
    cpp = text[:match.start()]+'\n'*match[0].count('\n')+text[match.end():]
    tail = masked[constant.end():]
    if end := re.match(r'\s*}', tail):
        pos = constant.end()+end.end()
        cpp = cpp[:pos-1]+cpp[pos:]
    elif cpp.startswith('\n\n', constant.end()):
        pos = constant.end()+1
        cpp = cpp[:pos]+'namespace {'+cpp[pos:]
    else:
        return
    cpp = cpp[:constant.start()]+cpp[constant.start()+len('namespace {'):]
    h = header[:virtual.end()-1]+' { return '+name+'; }'+header[virtual.end():]
    h = h[:blank.start()]+'extern const int '+name+';'+h[blank.start():]
    if all(source.masked(actual).split() == expected.split() for actual, expected in zip((cpp, h), checked)):
        return cpp, h
