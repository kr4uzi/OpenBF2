"""Keep calls to complete functions in a leading unnamed namespace usable."""
import re

from . import auto_slots, auto_source_quality, comparison, source, type_declarations


def _definitions(reader, scopes):
    """Accept just one block of ordinary free functions, without data or overloads."""
    code = reader.code
    pattern = ''.join(r'\s*namespace\s+'+re.escape(name)+r'\s*\{' for name in scopes)
    block = re.match(pattern+r'\s*namespace\s*\{', code)
    if not block or reader.blocked or len(re.findall(r'\bnamespace\s*\{', code)) != 1:
        return {}
    pos = block.end()
    end = reader.pairs[pos-1]
    definitions = {}
    while token := type_declarations._NEXT.search(code, pos, end):
        begin = token.start()
        opening = code.find('{', begin, end)
        if opening < 0:
            return {}
        header = code[begin:opening].rstrip()
        signature = auto_slots._DEFINITION.fullmatch(header)
        if (not signature or signature[3] or re.search(r'\bextern\b', header)
                or not re.fullmatch(auto_slots._ID, signature[1])
                or signature[1] in definitions):
            return {}
        pos = reader.pairs[opening]+1
        definitions[signature[1]] = begin, opening, pos
    return definitions


def retain(raw, owner, fragments, selected, keep):
    """Copy only directly called helpers, without adding any method or symbol claims."""
    marked, bodies, rejected, spans = fragments
    lines = marked.split('\n')
    methods = '\n'.join('\n'.join(lines[start-1:end-1]) for sid, (start, end) in spans.items() if sid in keep)
    code = source.masked(methods)
    calls = {m[1] for m in re.finditer(r'\b([A-Za-z_]\w*)\s*\(', code)
             if not code[:m.start()].rstrip().endswith(('.', '->', '::'))}
    scopes = owner.split('::')[:-1]
    reader = type_declarations._Reader(raw.decode('utf-8-sig').replace('\r\n', '\n'))
    definitions = _definitions(reader, scopes)
    wanted = definitions.keys() & calls
    if not wanted:
        return fragments
    first = min(start for start, _ in spans.values())
    prefix = ''.join('namespace '+name+' { ' for name in scopes)+'namespace { '
    for name in sorted(wanted):
        begin, opening, end = definitions[name]
        start, stop = reader.line(begin)-1, reader.line(end-1)
        if not start or stop >= first or any(lines[start:stop]):
            raise ValueError('helper would displace a source line')
        if re.search(r'\b(?:static|extern|class|struct|auto|decltype|constexpr|nullptr)\b',
                     reader.code[opening:end]):
            raise ValueError('unsupported local helper')
        body = reader.text[opening:end]
        comparison.body_bytes(body.encode())
        auto_source_quality.check(body)
        block = prefix+reader.text[begin:end]+' }'*(len(scopes)+1)
        comparison.style(block)
        lines[start:stop] = block.split('\n')
    candidate = '\n'.join(lines)
    plain = candidate
    for marker in bodies.values():
        plain = plain.replace('/* recon:'+marker+' */ ', '').replace(' /* end:'+marker+' */', '')
    if auto_slots.map_slots(plain, selected) != (candidate, bodies, rejected):
        raise ValueError('local helpers changed method identity')
    return candidate, bodies, rejected, spans
