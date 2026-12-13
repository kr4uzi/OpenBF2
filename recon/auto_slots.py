"""Map scoped ELF prototypes to ordinary C++98 definitions for comparison.

The caller establishes file ownership. A slot only locates a proposed body;
the compiler and matcher must still establish the generated symbol and bytes.
"""
from collections import defaultdict
import re

from . import comparison, source, type_reconcile
from .config import ReconError


_ID = r'[A-Za-z_]\w*'
_TYPE = rf'(?:::)?{_ID}(?:::{_ID})*'
_NAME = rf'(?:{_ID}::)*(?:{_ID}|operator(?:\[\]|[+*/%=<>-]=?|!=))'
_PROTOTYPE = re.compile(rf'({_NAME})\(([^()]*)\)\s*(const)?')
_DEFINITION = re.compile(
    rf'(?:(?:inline|static|extern)\s+)*(?:const\s+)?(?:(?:unsigned|signed)\s+)?{_TYPE}'
    rf'(?:<{_TYPE}>)?(?:\s+const)?(?:\s*[*&]+\s*|\s+)({_NAME})\s*\(([^()]*)\)\s*(const)?')
_ALIAS = re.compile(rf'namespace\s+({_ID})\s*=\s*({_TYPE})')
_NAMESPACE = re.compile(rf'namespace\s+({_ID})')
_DIRECTIVE = re.compile(r'^[ \t]*#([^\n]*)', re.M)


def _expand(text, aliases):
    return re.sub(rf'(?<![\w:])({_ID})(?=::)', lambda m: aliases.get(m[1], m[1]), text)


def _definitions(text):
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
                params = _expand(match[2], aliases[-1])
                found[name, bool(match[3])].append((params, token.start(), start))
    return found


def map_slots(text, symbols):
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


def declarations(text, marker, header):
    """Return just the marked signature and partial, unverified owner field hints."""
    from .type_declarations import analyze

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
    if not _DEFINITION.fullmatch(signature):
        raise ValueError('ambiguous source signature')
    result = '// Target '+names[0]+'\n'+signature+';\n'
    if len(result.encode()) > 4096:
        raise ValueError('oversized source signature')
    if not header or not owner:
        return result
    classes = [c for c in analyze(header)['declarations'] if c['name'] == owner]
    if len(classes) != 1 or 'unresolved file context' in classes[0]['issues']:
        return result
    row = classes[0]
    hints = ['// Partial header hints for '+owner+'. Field offsets are unverified.']
    if row['bases']:
        hints.append('// Inherits '+', '.join(base['name'] for base in row['bases']))
    for field in row['fields']:
        kind, bracket, extent = field['type'].partition('[')
        line = kind.rstrip()+' '+field['name']+bracket+extent+';'
        if field['offset'] is not None:
            line += ' // +'+hex(field['offset'])
        hints.append(line)
    for hint in hints:
        if len((result+hint+'\n').encode()) > 4096:
            break
        result += hint+'\n'
    return result


def used_fields(body, headers):
    """Describe directly accessed fields such as a nested record's vector element type."""
    keys = set(re.findall(r'(?:->|\.)\s*([A-Za-z_]\w*)', source.masked(body)))
    if not keys:
        return ''
    result = []
    for name, text in headers:
        for line in source.masked(text).splitlines():
            found = re.fullmatch(r'\s*([\w:<>,*& \t]+?)\s+([a-zA-Z_]\w*)\s*(\[[^];]*\])?\s*;\s*', line)
            if found and found[2] in keys and found[1].strip() not in ('return', 'delete'):
                hint = '// '+name+' declares '+' '.join(line.split())
                if hint not in result and len(hint.encode()) < 256:
                    result.append(hint)
                    if len(result) == 12:
                        break
        if len(result) == 12:
            break
    return ''.join(h+'\n' for h in result)
