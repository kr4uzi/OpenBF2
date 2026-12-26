"""Private interface proposals from the receiver's measured sibling methods."""
import posixpath
import re

from . import (auto_headers, auto_id_linkage, auto_interface_reads, auto_owner_slice, auto_partial,
               auto_startup, build, source, type_declarations)


def same_counter(image, name, facts, cls, declaration, field, displacement, *, local=False):
    """Tie the decrement to an independently matched inline getter on this class."""
    if not name.endswith('7releaseEv') or len(displacement) != 1 or displacement[0] % 4:
        return False
    getter = name[:-len('7releaseEv')]+'6getRefEv'
    entries = image.functions.get(getter, ())
    if len(entries) != 1:
        return False
    symbol, = entries
    if (symbol.binding != 2 or symbol.visibility or build.record_key(symbol) not in auto_partial.bound(facts, None)
            or auto_startup._code(image, symbol) != bytes.fromhex('5589e58b45085d8b40')+displacement+b'\xc3'):
        return False
    classes = [d for d in type_declarations.analyze(declaration)['declarations'] if d['name'] == cls]
    if len(classes) != 1:
        return False
    getters = [v for v in classes[0]['virtuals'] if v['name'] == 'getRef']
    if len(getters) != 1:
        return False
    if local:
        body = _local_method(declaration, cls, 'getRef')
        return bool(body and re.fullmatch(r'\{\s*return\s+'+re.escape(field)+r';\s*\}', body))
    body = '\n'.join(source.masked(declaration).splitlines()[getters[0]['line']-1:][:5])
    return bool(re.match(r'\s*virtual\s+int\s+getRef\s*\(\s*\)\s*\{\s*return\s+'
                         +re.escape(field)+r'\s*;\s*}\s*(?:\n|$)', body))


REGISTRY = 'src/Core/Ids.h'
IDENTIFIERS = {'queryInterface', 'queryImplementation', 'getClassID', 'getInterfaceID'}


def _read_names(image, code, identifiers, data):
    """Locate possible absolute loads. The declaration and stored value still need verification."""
    if not identifiers or not code:
        return
    # Match the complete namespace. A second constant with the same short
    # name, or the same numeric value, is not a reason to change linkage.
    constants = auto_headers._constants(auto_headers._clean(data))
    if not constants:
        return
    names = {'_ZN'+''.join(str(len(s))+s for s in (*scope, name))+'E': name
             for (scope, name), (_, value, _) in constants.items() if name in identifiers and value is not None}
    if not names:
        return
    requested = set()
    for symbol in image.symtab:
        if symbol.name not in names:
            continue
        address = symbol.value.to_bytes(4, 'little')
        if any(prefix+address in code for prefix in (b'\xa1', b'\x3b\x0d', b'\x3b\x15', b'\x3b\x05', b'\x8b\x15')):
            requested.add(names[symbol.name])
    return requested


def _linked_reads(image, code, identifiers, data):
    """Externalize only identifiers loaded directly from the original's read-only objects."""
    requested = _read_names(image, code, identifiers, data)
    if requested:
        linked = auto_id_linkage.externalize(image, data, requested)
        if linked != data:
            return linked


def _include_registry(path, header, cpp, declaration):
    """Carry the source's direct dependency into the recipient's class header."""
    relative = posixpath.relpath(REGISTRY, posixpath.dirname(header))
    directive = '#include "'+relative+'"'
    if directive in declaration.splitlines():
        return declaration
    original = posixpath.relpath(REGISTRY, posixpath.dirname(path))
    if '#include "'+original+'"' in cpp.splitlines():
        updated, count = re.subn(r'(?m)^#include ', directive+'\n#include ', declaration, count=1)
        if count:
            return updated


def project_registry(image, files, proposed, live):
    """Project before changing linkage, while the full registry still matches its pin.

    Production will independently repeat the ordinary merge. It must see at most
    the usual 32 additions, and none of the installed declarations may change.
    """
    from . import auto_reconcile
    staged = files.copy()
    auto_reconcile._ids(staged, {})
    original = files[REGISTRY]
    header = staged[REGISTRY]
    before = auto_headers._constants(auto_headers._clean(original))
    after = auto_headers._constants(auto_headers._clean(proposed))
    if not before or not after or before.keys() != after.keys():
        return
    current = auto_headers._constants(auto_headers._clean(live))
    if not current:
        return
    # Other classes may already use verified external declarations that
    # older drafts still define as literals. Require the same original
    # symbol and stored value before reusing such a declaration.
    after = auto_id_linkage.align(image, after, current)
    used = {name for scope, name in before if before[scope, name] != after[scope, name]}
    header = auto_id_linkage.externalize(image, header, used)
    wanted = auto_headers._constants(auto_headers._clean(header))
    if not wanted or len(wanted.keys()-current.keys()) > 32:
        return
    if not wanted.items() <= after.items():
        return
    return auto_headers._reconcile(live, auto_headers._clean(header)) or live


def _increment(image, cls, declaration, method, field, displacement):
    """Recognize the load, increment and store pattern on the getter's own counter."""
    _, name, original = method
    if not name.endswith('6addRefEv') or re.sub(r'\s+', '', original) != '{++'+field+';}':
        return
    code = auto_startup._code(image, image.functions[name][0])
    if code != bytes.fromhex('5589e58b55088b42')+displacement+b'\x40\x89\x42'+displacement+b'\x5d\xc3':
        return
    classes = [d for d in type_declarations.analyze(declaration)['declarations'] if d['name'] == cls]
    if len(classes) != 1:
        return
    fields = [v for v in classes[0]['fields'] if v['name'] == field]
    if (len(fields) != 1 or fields[0]['type'] != 'int'
            or fields[0].get('offset') not in (None, displacement[0])):
        return
    index = fields[0]['line']-1
    lines = declaration.splitlines(True)
    pattern = r'\bint\s+'+re.escape(field)+r'\s*;'
    if not re.fullmatch(r'\s*'+pattern+r'\s*', source.masked(lines[index])):
        return
    pos = re.search(pattern, source.masked(lines[index])).start()
    lines[index] = lines[index][:pos]+'volatile '+lines[index][pos:]
    return ''.join(lines)


def _pair(image, cls, text, declaration, methods, counter):
    if not counter or 'addRef' not in methods:
        return
    field, displacement = counter
    sid, name, _ = methods['addRef']
    release, other, body = methods['release']
    header = _increment(image, cls, declaration, methods['addRef'], field, displacement)
    if header and text.count(body) == 1:
        updated = ('{\n    int remaining = '+field+';\n    --remaining;\n    '+field+
                   ' = remaining;\n    if (!remaining)\n        delete this;\n    return remaining;\n}')
        # Keep the source's physical line count stable even before moving
        # the two bodies into the class definition.
        if body.count('\n') == updated.count('\n'):
            return text.replace(body, updated), header, [(sid, name), (release, other)]


# The zero branch passes the receiver unchanged to unsized operator delete,
# then jumps back to return the saved count. Check the linked call separately.
_DIRECT_RELEASE = re.compile(
    rb'\x55\x89\xe5\x83\xec\x08\x89\x5d\xfc\x8b\x45\x08'
    rb'\x8b\x58([\x01-\x7f])\x4b\x85\xdb\x89\x58\1\x74\x09'
    rb'\x89\xd8\x8b\x5d\xfc\x89\xec\x5d\xc3\x89\x04\x24\xe8(.{4})\xeb\xed', re.S)

# The same virtual call with a four-byte displacement leaves three fewer
# bytes for alignment before the common exit.
_WIDE_RELEASE = re.compile(
    rb'\x55\x89\xe5\x83\xec\x08\x89\x5d\xfc\x8b\x55\x08'
    rb'\x8b\x5a([\x01-\x7f])\x4b\x85\xdb\x89\x5a\1\x75\x19'
    rb'\x85\xd2\x74\x15\x8b\x02\x89\x14\x24\xff\x90([\x80-\xff])\0\0\0'
    rb'\x8d\x76\0\x8d\xbc\x27\0\0\0\0\x89\xd8\x8b\x5d\xfc\x89\xec\x5d\xc3')


def _decrement(image, symbol, release_pattern):
    code = auto_startup._code(image, symbol)
    shape = release_pattern.fullmatch(code) or _WIDE_RELEASE.fullmatch(code)
    if shape and not shape[2][0] % 4:
        return shape[1], r'delete\s+this'
    direct = _DIRECT_RELEASE.fullmatch(code)
    if direct:
        target = (symbol.value + direct.end(2) + int.from_bytes(direct[2], 'little', signed=True)) & 0xffffffff
        if image.plt.get(target) == '_ZdlPv':
            return direct[1], r'operator\s+delete\s*\(\s*this\s*\)'


def _local_method(text, cls, member):
    """Require one unmarked, already inline definition of this receiver's counter method."""
    definitions = source.definitions(text).get(cls+'::'+member, ())
    if len(definitions) != 1 or definitions[0][2]:
        return
    lo, hi, _ = definitions[0]
    block = ''.join(text.splitlines(True)[lo-1:hi])
    found = re.fullmatch(r'\s*inline\s+int\s+'+re.escape(cls.rsplit('::', 1)[1]+'::'+member)
                         +r'\s*\(\s*\)\s*(\{[^{}]*\})\s*', block)
    if found:
        return found[1]


def _inline_release(image, facts, cls, declaration, method, release_pattern, *, local=False):
    """Reuse a measured inline decrement even after its original definition has moved."""
    _, name, body = method
    increment = re.fullmatch(r'\{\s*\+\+\s*(m_\w+)\s*;\s*}', body)
    if not increment or not name.endswith('6addRefEv'):
        return
    field = increment[1]
    release = name[:-len('6addRefEv')]+'7releaseEv'
    entries = image.functions.get(release, ())
    if len(entries) != 1:
        return
    symbol, = entries
    if (symbol.binding != 2 or symbol.visibility
            or build.record_key(symbol) not in auto_partial.bound(facts, None)):
        return
    decrement = _decrement(image, symbol, release_pattern)
    if not decrement:
        return
    displacement, deletion = decrement
    if not same_counter(image, release, facts, cls, declaration, field, displacement, local=local):
        return
    header = _increment(image, cls, declaration, method, field, displacement)
    if not header:
        return
    owner, = [d for d in type_declarations.analyze(declaration)['declarations'] if d['name'] == cls]
    functions = [v for v in owner['virtuals'] if v['name'] == 'release']
    if len(functions) != 1:
        return
    if local:
        original = _local_method(header, cls, 'release')
        if not original or header.count(original) != 1:
            return
        match = re.fullmatch(
            r'\{\s*(?:const\s+)?int\s+(\w+)\s*=\s*--'+re.escape(field)+r';'
            r'\s*if\s*\(\s*!\s*\1\s*\)\s*('+deletion+r');\s*return\s+\1\s*;\s*}', original)
        if not match or match[1] == field:
            return
        count = match[1]
        replacement = ('{\n    int '+count+' = '+field+';\n    --'+count+';\n    '+field+' = '+count+';\n'
                       '    if (!'+count+') '+match[2]+';\n    return '+count+';\n}')
        # Use the signature line for the opening brace when expanding the decrement.
        if header.count('\n'+original) == 1 and replacement.count('\n') == original.count('\n')+1:
            return header.replace('\n'+original, ' '+replacement)
        if replacement.count('\n') == original.count('\n'):
            return header.replace(original, replacement)
        return
    lines = header.splitlines(True)
    start = functions[0]['line']-1
    # Keep the existing deletion condition and return value. Split the decrement
    # so the saved count does not require a second read of the qualified field.
    code = source.masked(''.join(lines[start:start+16]))
    match = re.match(
        r'\s*virtual\s+int\s+release\s*\(\s*\)\s*\{[ \t]*\n\s*?'
        r'(?m:^([ \t]*))(?:const[ \t]+)?int[ \t]+(\w+)[ \t]*=[ \t]*--'+re.escape(field)+r';'
        r'\s*if\s*\(\s*(?:!\s*\2|\2\s*==\s*0(?:\s*&&\s*this(?:\s*!=\s*0)?)?)\s*\)'
        r'\s*'+deletion+r'\s*;\s*return\s+\2\s*;\s*}', code)
    if not match or match[2] == field:
        return
    original = ''.join(lines[start:start+16])
    indent, count = match.groups()
    lo = match.end(1)
    hi = code.index(';', lo)+1
    if original[lo:hi] != code[lo:hi]:
        return
    update = 'int '+count+' = '+field+';\n'+indent+'--'+count+';\n'+indent+field+' = '+count+';'
    lines[start:start+16] = [original[:lo]+update+original[hi:]]
    return ''.join(lines)


def _split_returns(body):
    """Expand a list of simple ID checks into one early return per identifier."""
    match = re.match(r'\{\s*if\s*\(([^()\n]+)\)\s*(return [^;\n]+;)', body)
    if not match:
        # A chain of simple class ID tests may be written as a conditional expression.
        ternary = re.fullmatch(r'\{\s*return\s+([^()?:;\n]+)\?\s*this\s*:\s*0\s*;\s*}', body)
        if not ternary:
            return body
        expanded = '{\n    if ('+ternary[1].strip()+')\n        return this;\n    return 0;\n}'
        split = _split_returns(expanded)
        return split if split != expanded else body
    comparisons = [c.strip() for c in match[1].split('||')]
    if (not 2 <= len(comparisons) <= 8 or not all(
            re.fullmatch(r'\w+\s*==\s*(?:\w+::)*(?:IID|CID)_\w+', c) for c in comparisons)):
        return body
    checks = ('    if ('+c+')\n        '+match[2] for c in comparisons)
    return '{\n'+'\n'.join(checks)+body[match.end():]


def _interface_returns(body, cls, files, code):
    """Split tests on a const receiver alias without introducing a nullable pointer adjustment."""
    # Keep the primary base's unadjusted receiver and the final nonzero
    # adjustment distinct. All successful early branches must share the return.
    reads = auto_interface_reads._reads(code)
    if not reads or not reads[0]:
        return
    name = re.escape(cls.rsplit('::', 1)[-1])
    alias = re.match(r'\{\s*'+name+r'\s*\*\s*const\s+(\w+)\s*=\s*'
                     r'const_cast\s*<\s*'+name+r'\s*\*\s*>\s*\(\s*this\s*\)\s*;', body)
    if not alias:
        return
    # Match the entire dispatch, including each return and the null fallback.
    # A pointer derived only from this can also be projected as a reference.
    receiver = alias[1]
    if receiver == 'this':
        return
    branch = re.compile(r'\s*if\s*\(([^(){};]+)\)\s*return\s+static_cast\s*<\s*'
                        r'((?:\w+::)*\w+)\s*\*\s*>\s*\(\s*'+re.escape(receiver)+r'\s*\)\s*;')
    cursor = alias.end()
    checks = []
    argument = None
    while match := branch.match(body, cursor):
        for test in match[1].split('||'):
            condition = test.strip()
            check = re.fullmatch(r'(\w+)\s*==\s*(?:\w+::)*(?:IID|CID)_\w+', condition)
            if (not check or argument not in (None, check[1]) or check[1] == receiver
                    or match[2] == 'void' or len(checks) >= 8):
                return
            argument = check[1]
            checks.append((condition, match[2]))
        cursor = match.end()
    if (len(checks) != len(reads[1]) or len({base for _, base in checks[:-1]}) != 1
            or checks[-1][1] == checks[0][1] or not re.fullmatch(r'\s*return\s+0\s*;\s*}', body[cursor:])
            or any(re.search(r'\boperator\s*(?:&|\bbitand\b)', source.masked(data.decode()))
                   for data in files.values() if b'operator' in data)):
        return
    direct = 'const_cast<'+cls.rsplit('::', 1)[-1]+'*>(this)'
    lines = ['{']
    for condition, base in checks[:-1]:
        lines.append('    if ('+condition+')\n        return static_cast<'+base+'*>('+direct+');')
    condition, base = checks[-1]
    lines.append('    if ('+condition+')\n        return &static_cast<'+base+'&>(*'+direct+');')
    return '\n'.join(lines)+body[cursor:]


def _move(path, header, text, declaration, names, facts, family, *, body=None, registry=None, replacement=None):
    moved = auto_owner_slice._edit(text, declaration, names, facts, preserve=True)
    if not moved or moved[2] or moved[0].count('\n') != text.count('\n'):
        return
    cpp, updated, _ = moved
    edits = {path: cpp.encode()}
    if registry:
        edits[REGISTRY] = registry
        old = body.replace('\n', '\n    ')
        new = (replacement or _split_returns(body)).replace('\n', '\n    ')
        if new != old and updated.count(old) == 1:
            updated = updated.replace(old, new)
        elif replacement:
            return
    edits[header] = updated.encode()
    yield family, sorted(k for k, _ in names), edits


def increments(image, path, header, files, facts, additions, release_pattern):
    """Try compatible classes in a file together, then separately under the usual replay limit."""
    text, declaration = files[path].decode(), files[header].decode()
    compatible = []
    for cls, method in additions.items():
        updated = _inline_release(image, facts, cls, declaration, method, release_pattern)
        if updated:
            compatible.append((cls, method, updated))
    if 1 < len(compatible) <= 8:
        _, first, combined = compatible[0]
        names = [first[:2]]
        for cls, method, _ in compatible[1:]:
            combined = _inline_release(image, facts, cls, combined, method, release_pattern)
            if not combined:
                break
            names.append(method[:2])
        else:
            yield from _move(path, header, text, combined, names, facts, 'counter increment')
    for _, method, updated in compatible:
        yield from _move(path, header, text, updated, [method[:2]], facts, 'counter increment')


def _id_moves(image, methods, data):
    """Offer a getter and a dispatch reading that same object before trying each alone."""
    linked = {}
    for member in sorted(IDENTIFIERS & methods.keys()):
        _, name, body = methods[member]
        ids = set(re.findall(r'\b(?:IID|CID)_\w+', source.masked(body)))
        reads = _read_names(image, auto_startup._code(image, image.functions[name][0]), ids, data)
        if reads and (proposed := auto_id_linkage.externalize(image, data, reads)) != data:
            linked[member] = reads, proposed

    for getter, dispatch in [('getClassID', 'queryImplementation'), ('getInterfaceID', 'queryInterface')]:
        if getter not in linked or dispatch not in linked:
            continue
        get, query = methods[getter], methods[dispatch]
        # The dispatch alone must justify every declaration the getter needs.
        # Its declaration set is already verified against the original image.
        if (linked[getter][0] <= linked[dispatch][0]
                and re.fullmatch(r'\{\s*return\s+(?:\w+::)*(?:IID|CID)_\w+\s*;\s*}', get[2])):
            yield 'linked ID pair', [get[:2], query[:2]], query[2], linked[dispatch][1]
    for member, (_, proposed) in linked.items():
        sid, name, body = methods[member]
        yield 'linked '+member, [(sid, name)], body, proposed


def proposals(image, obj, path, header, files, facts, cls, methods, counter):
    """Try one class at a time, then isolate the counter and identifier edits."""
    text, declaration = files[path].decode(), files[header].decode()
    pair = _pair(image, cls, text, declaration, methods, counter)
    if REGISTRY in files:
        if method := methods.get('queryInterface'):
            dispatch = auto_interface_reads.dispatch(
                image, obj, cls, method, files, text, declaration, facts, files[REGISTRY])
            if dispatch:
                body, staged, linked = dispatch
                included = _include_registry(path, header, text, staged)
                if included:
                    yield from _move(path, header, text, included, [method[:2]], facts, 'linked interface dispatch',
                                     body=method[2], registry=linked, replacement=body)
        for family, names, body, linked in _id_moves(image, methods, files[REGISTRY]):
            updated = None
            name = names[-1][1]
            if name.startswith('_ZNK') and name.endswith('14queryInterfaceEj'):
                code = auto_startup._code(image, image.functions[name][0])
                updated = _interface_returns(body, cls, files, code)
            for current, h, extra in ([pair] if pair else []) + [(text, declaration, [])]:
                included = _include_registry(path, header, current, h)
                if included:
                    if updated:
                        yield from _move(path, header, current, included, [*names, *extra], facts,
                                         'linked interface casts', body=body, registry=linked, replacement=updated)
                    yield from _move(path, header, current, included, [*names, *extra], facts,
                                     family, body=body, registry=linked)
    if pair:
        yield from _move(path, header, *pair, facts, 'reference count')
