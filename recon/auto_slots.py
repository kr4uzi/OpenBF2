"""Map scoped ELF prototypes to ordinary C++98 definitions for comparison.

The caller establishes file ownership. A slot only locates a proposed body;
the compiler and matcher must still establish the generated symbol and bytes.
"""
from collections import defaultdict
from functools import lru_cache
import re

from . import comparison, source, type_declarations, type_reconcile
from .config import ReconError


_ID = r'[A-Za-z_]\w*'
_TYPE = rf'(?:::)?{_ID}(?:::{_ID})*'
_NAME = rf'(?:{_ID}::)*(?:{_ID}|operator(?:\[\]|[+*/%=<>-]=?|!=))'
_PROTOTYPE = re.compile(rf'({_NAME})\(([^()]*)\)\s*(const)?')
_DEFINITION = re.compile(
    rf'(?:(?:inline|static|extern)\s+)*(?:const\s+)?(?:(?:unsigned|signed)\s+)?{_TYPE}'
    rf'(?:<{_TYPE}>)?(?:\s+const)?(?:\s*[*&]+\s*|\s+)({_NAME})\s*\(([^()]*)\)\s*(const)?')
_DESTRUCTOR = re.compile(rf'({_TYPE}::~{_ID})\s*\(\s*\)')
_ALIAS = re.compile(rf'namespace\s+({_ID})\s*=\s*({_TYPE})')
_NAMESPACE = re.compile(rf'namespace\s+({_ID})')
_DIRECTIVE = re.compile(r'^[ \t]*#([^\n]*)', re.M)


def _expand(text, aliases):
    return re.sub(rf'(?<![\w:])({_ID})(?=::)', lambda m: aliases.get(m[1], m[1]), text)


def _definitions(text, *, ranges=None):
    """Visit declarations at namespace scope only. Skip complete nested blocks."""
    if ('/* recon:' in text or '/* end:' in text or re.search(r"\\[ \t]*\r?\n|\?\?[=/(')<!>-]", text)):
        raise ValueError('existing markers, line splicing or trigraphs')
    code = source.masked(text)
    if re.search(r'''["']|/\*|<%|%>|%:''', code):
        raise ValueError('unsupported or incomplete source tokens')
    # Includes and empty compatibility defines do not change our brace map.
    macros = set()
    for match in _DIRECTIVE.finditer(code):
        if not re.fullmatch(rf'\s*(?:include(?:\s*<[^>]+>)?|define\s+{_ID})\s*', match[1]):
            raise ValueError('unsupported preprocessor context')
        if match[1].strip().startswith('define'):
            macros.add(match[1].split()[1])
    code = _DIRECTIVE.sub(lambda m: ' '*len(m[0]), code)
    stack, pairs = [], {}
    for brace in re.finditer(r'[{}]', code):
        if brace[0] == '{':
            stack.append(brace.start())
        elif stack:
            pairs[stack.pop()] = brace.end()
        else:
            raise ValueError('unbalanced source braces')
    if stack:
        raise ValueError('unbalanced source braces')

    scopes, aliases = [], [{}]
    found = defaultdict(list)
    start = 0
    for token in re.finditer(r'[{};]', code):
        if token.start() < start:
            continue
        head = code[start:token.start()].strip()
        signature = start + len(code[start:token.start()]) - len(code[start:token.start()].lstrip())
        start = token.end()
        if token[0] == ';':
            alias = _ALIAS.fullmatch(head)
            if alias:
                target = _expand(alias[2], aliases[-1])
                aliases[-1][alias[1]] = aliases[-1].get(target, target)
        elif token[0] == '}':
            scopes.pop()
            aliases.pop()
        elif ns := _NAMESPACE.fullmatch(head):
            scopes.append(ns[1])
            aliases.append(aliases[-1].copy())
        else:
            start = pairs[token.start()]
            match = _DEFINITION.fullmatch(head)
            if match and macros.isdisjoint(re.findall(_ID, head)):
                name = _expand(match[1], aliases[-1])
                name = name[2:] if name.startswith('::') else '::'.join([*scopes, name])
                if ranges is not None and '::' in match[1] and not aliases[-1]:
                    ranges[token.start()] = (signature, start, tuple(scopes))
                params = _expand(match[2], aliases[-1])
                found[name, bool(match[3])].append((params, token.start(), start))
            elif (dtor := _DESTRUCTOR.fullmatch(head)) and macros.isdisjoint(re.findall(_ID, head)):
                name = _expand(dtor[1], aliases[-1])
                name = name[2:] if name.startswith('::') else '::'.join([*scopes, name])
                if name.split('::')[-1] == '~'+name.split('::')[-2]:
                    found[name, False].append(('', token.start(), start))
    return found


def map_slots(text, symbols, *, destructor=None):
    """Return marked text, build.json bodies and a reason per omitted symbol."""
    try:
        definitions = _definitions(text)
    except ValueError as error:
        return text, {}, {sid: str(error) for sid in symbols}

    missing, claims = {}, defaultdict(list)
    for sid, prototype in sorted(symbols.items()):
        if not re.fullmatch(r'[1-9]\d{0,9}:[1-9]\d{0,9}', sid, re.ASCII):
            missing[sid] = 'invalid symbol identity'
            continue
        # Only a separately identified complete-object entry can represent
        # this body. Do not infer a variant from demangled text or ordering.
        if (sid == destructor and len(symbols) == 1 and isinstance(prototype, str)
                and (dtor := _DESTRUCTOR.fullmatch(prototype.strip()))):
            choices = definitions.get((dtor[1], False), [])
            if len(choices) == 1:
                _, lo, hi = choices[0]
                claims[lo, hi].append(sid)
            else:
                missing[sid] = 'missing or ambiguous destructor definition'
            continue
        match = _PROTOTYPE.fullmatch(prototype.strip()) if isinstance(prototype, str) else None
        if not match:
            missing[sid] = 'unsupported prototype or compiler-generated variant'
            continue
        name, params, const = match.groups()
        owner, _, method = name.rpartition('::')
        if method == owner.split('::')[-1] or method.startswith('__'):
            missing[sid] = 'constructor or compiler-generated variant'
            continue
        choices = definitions.get((name, bool(const)), [])
        if not choices:
            missing[sid] = 'no ordinary definition with matching scope and qualifiers'
            continue
        known = set(re.findall(r'\w+(?:::\w+)+', params))
        expected = type_reconcile._params(params, name, known)
        if expected is None:
            missing[sid] = 'unsupported parameter types'
            continue
        matches = [(lo, hi) for args, lo, hi in choices
                   if type_reconcile._params(args, name, known) == expected]
        if len(matches) != 1:
            missing[sid] = 'ambiguous definition' if matches else 'parameter mismatch'
            continue
        claims[matches[0]].append(sid)

    slots, chunks, cursor = {}, [], 0
    for (lo, hi), ids in sorted(claims.items()):
        if len(ids) != 1:
            missing.update((sid, 'multiple symbols claim the same body') for sid in ids)
            continue
        sid, = ids
        body = text[lo:hi]
        try:
            comparison.body_bytes(body.encode())
        except ReconError as error:
            missing[sid] = str(error)
            continue
        marker = 'slot_'+sid.replace(':', '_')
        slots[sid] = marker
        chunks.extend((text[cursor:lo], '/* recon:'+marker+' */ ', body, ' /* end:'+marker+' */'))
        cursor = hi
    return ''.join(chunks)+text[cursor:], slots, missing


@lru_cache(maxsize=128)
def _classes(header, *, grouped=False):
    """Share the same scoped field reader across functions of a translation unit."""
    if grouped:
        # The layout reader deliberately skips comma declarations. Expand just
        # simple scalar groups (e.g. float x, y, z) in this private hint view.
        scalars = (rf'(?m)(?:^|(?<=[;{{}}]))[ \t]*((?:(?:unsigned|signed)\s+)?'
                   rf'(?:bool|char|short|int|long|float|double))\s+({_ID}(?:\s*,\s*{_ID})+)\s*;')
        header = re.sub(scalars, lambda m: ''.join(m[1]+' '+n.strip()+';' for n in m[2].split(',')),
                        source.masked(header))
    return type_declarations.analyze(header)['declarations']


def _field(field):
    kind, bracket, extent = field['type'].partition('[')
    return kind.rstrip()+' '+field['name']+bracket+extent+';'


def declarations(text, marker, header):
    """Return just the marked signature and partial, unverified owner field hints."""
    if not re.fullmatch(r'[A-Za-z_]\w{0,127}', marker, re.ASCII):
        raise ValueError('invalid body marker')
    left, right = '/* recon:'+marker+' */', '/* end:'+marker+' */'
    comments = {m[0] for m in source.MASK.finditer(text) if m[0].startswith('/*')}
    if any(text.count(tag) != 1 or tag not in comments for tag in (left, right)):
        raise ValueError('missing or repeated body markers')
    start = text.index(left)+len(left)
    end = text.index(right, start)
    body = text[start:end]
    comparison.body_bytes(body.encode())
    opening = start+len(body)-len(body.lstrip())
    closing = start+len(body.rstrip())
    code = source.masked(text)
    names = [name for (name, _), ranges in _definitions(code).items()
             for _, lo, hi in ranges if (lo, hi) == (opening, closing)]
    if len(names) != 1:
        raise ValueError('markers do not enclose one ordinary definition')
    owner, _, _ = names[0].rpartition('::')
    pos = max(code.rfind(c, 0, opening) for c in ';{}')+1
    signature = ' '.join(_DIRECTIVE.sub('', code[pos:opening]).split())
    if not (_DEFINITION.fullmatch(signature) or _DESTRUCTOR.fullmatch(signature)):
        raise ValueError('ambiguous source signature')
    result = '// Target '+names[0]+'\n'+signature+';\n'
    if len(result.encode()) > 4096:
        raise ValueError('oversized source signature')
    if not header or not owner:
        return result
    classes = [c for c in _classes(header) if c['name'] == owner]
    if len(classes) != 1 or 'unresolved file context' in classes[0]['issues']:
        return result
    row = classes[0]
    hints = ['// Partial header hints for '+owner+'. Field offsets are unverified.']
    if row['bases']:
        hints.append('// Inherits '+', '.join(base['name'] for base in row['bases']))
    for field in row['fields']:
        line = _field(field)
        if field['offset'] is not None:
            line += ' // +'+hex(field['offset'])
        hints.append(line)
    for hint in hints:
        if len((result+hint+'\n').encode()) > 4096:
            break
        result += hint+'\n'
    return result


def _members(code):
    return set(re.findall(rf'(?:->|\.)\s*({_ID})\b(?!\s*\()', code))


def _records(headers):
    records = defaultdict(list)
    for path, text in headers:
        if (not re.fullmatch(r'[A-Za-z0-9_./-]{1,192}', path) or path.startswith('/')
                or '..' in path.split('/') or len(text) > 128*1024):
            continue
        for row in _classes(text, grouped=True):
            records[row['name']].append((path, row))
    # An unresolved inner declaration also prevents lookup in a wider scope.
    return {key: entries[0] if len(entries) == 1 and 'unresolved file context' not in entries[0][1]['issues']
            else None for key, entries in records.items()}


def _direct(keys, records):
    """Fallback for a direct access with one possible field declaration."""
    matches = defaultdict(list)
    for path, row in filter(None, records.values()):
        for field in row['fields']:
            if field['name'] in keys:
                matches[field['name']].append('// '+path+' declares '+_field(field)+'\n')
    return ''.join(h[0] for h in list(matches.values())[:12] if len(h) == 1 and len(h[0].encode()) <= 256)


def used_fields(body, headers):
    """Only fields, never locals from inline implementations or method calls."""
    keys = _members(source.masked(body))
    return _direct(keys, _records(headers)) if keys else ''


def dependency_hints(body: str, headers, declaration: str) -> str:
    """Partial C++98 field hints from the actual include closure, within 4 KiB.

    Follow named types and one level of owner fields, including template arguments.
    A field list is neither a complete layout nor evidence of a virtual slot.
    """
    records = _records(headers)
    code = source.masked(body)
    keys = _members(code)
    target, _, rest = declaration.partition('\n')
    owner = target.removeprefix('// Target ').rpartition('::')[0] if target.startswith('// Target ') else ''
    signature = rest.split('\n', 1)[0] if target.startswith('// Target ') else target
    words = set(re.findall(_ID, code))
    types = []
    if records.get(owner):
        types.extend(f['type'] for f in records[owner][1]['fields'] if f['name'] in words)
    types.extend((code, source.masked(signature)))
    related = {}
    for name in re.findall(_TYPE, ' '.join(types)):
        scope = '' if name.startswith('::') else owner
        while True:
            key = scope+'::'+name if scope else name.removeprefix('::')
            if key in records:
                if key != owner and records[key]:
                    related[key] = records[key]
                break
            if not scope:
                break
            scope = scope.rpartition('::')[0]

    result = ''
    shown = set()
    for key, (path, row) in related.items():
        fields = row['fields']
        # Small value types help with aggregate initialization. For larger
        # records expose just the directly accessed members.
        if len(fields) > 12:
            fields = [f for f in fields if f['name'] in keys]
        if not fields:
            continue
        block = '// Partial field hints for '+key+' ('+path+'), unverified.\n'
        block += ''.join(_field(f)+'\n' for f in fields)
        if len(block.encode()) <= 1024 and len((result+block).encode()) <= 4096:
            result += block
            shown.update(f['name'] for f in fields)
    for line in _direct(keys-shown, records).splitlines(keepends=True):
        if len((result+line).encode()) <= 4096:
            result += line
    return result
