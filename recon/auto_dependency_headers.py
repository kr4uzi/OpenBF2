"""Private C++98 providers for complete class declarations named by the compiler."""
import re

from . import auto_dedicated, auto_fragments, auto_headers, comparison, source, type_declarations


_ID = auto_headers._ID
_LIST = re.compile(r'(?m)^#define +('+_ID+r')\(('+_ID+r')\) +\\\n((?:[^\n]*\\\n)+[^\n]+)\n')
_METHOD = re.compile(r'virtual +(?:'+_ID+r' +)*'+_ID+r' *\*? +'+_ID+r'\([\w: *&,]*\)(?: +const)?')
LOCATION = re.compile(r'\b(?:__LINE__|__FILE__|\w*assert\w*|Debug)\b', re.I)
_LAYOUT = re.compile(r'\b(?:sizeof|offsetof|check_\w+)\b', re.I)


def _declarations(raw):
    """Expand only a single literal list of virtual declarations with an unused argument."""
    text = raw.decode('utf-8-sig').replace('\r\n', '\n')
    matches = list(_LIST.finditer(text))
    if len(matches) != 1:
        raise ValueError('expected one declaration list')
    define, = matches
    name, arg, body = define.groups()
    if (re.search(r"\\[ \t]*\n|\?\?[=/(')<!>\-]|%:", text[:define.start()])
            or source.masked(text)[define.start():define.end()] != define[0]
            or re.search(r'\b'+arg+r'\b', body)):
        raise ValueError('nonliteral declaration list')
    declarations = ' '.join(body.replace('\\\n', ' ').split())
    methods = declarations.split('; ')
    if not 1 <= len(methods) <= 64 or not all(_METHOD.fullmatch(line) for line in methods):
        raise ValueError('unsupported virtual declarations')
    before, after = text[:define.start()], text[define.end():]
    sites = list(re.finditer(r'\b'+name+r'\(('+_ID+r')\)(?=;)', source.masked(after)))
    if (not sites or len(sites) > 64 or len(re.findall(r'\b'+name+r'\b', source.masked(text))) != len(sites)+1):
        raise ValueError('unexpected declaration list use')
    for site in reversed(sites):
        after = after[:site.start()]+declarations+after[site.end():]
    return auto_headers._clean((before+after).encode())


def _siblings(text):
    """Keep classes whole. Do not invent representations for unrelated opaque enum fields."""
    guard = auto_headers._GUARD.fullmatch(text)
    if not guard:
        raise ValueError('unsupported aggregate header')
    body = guard[2]
    masked = source.masked(body)
    directives = re.findall(r'(?m)^\s*(#.*)$', masked)
    if any(not (d.startswith('#include ') or d in auto_dedicated._LINUX_SERVER or d in ('#endif', '#else'))
           for d in directives):
        raise ValueError('unsupported aggregate directive')
    code, blocked = auto_fragments._context(body)
    reader = type_declarations._Reader(code)
    if reader.blocked:
        raise ValueError('unbalanced aggregate header')
    opaque = set(re.findall(r'(?m)^enum +('+_ID+r') *: *int *;', code))
    ranges = []
    # Remove only full, independent sibling definitions at namespace scope.
    # An enclosing conditional, inner class, alias or trailing declarator is unsupported.
    pos, depth = 0, 0
    for hit in re.finditer(r'[{};]', code):
        if hit.start() < pos:
            continue
        head = code[pos:hit.start()]
        first = pos+len(head)-len(head.lstrip())
        pos = hit.end()
        if hit[0] == ';':
            continue
        if hit[0] == '}':
            depth -= 1
            if depth < 0:
                raise ValueError('unexpected namespace end')
            continue
        if re.fullmatch(r'namespace +'+_ID, head.strip()):
            depth += 1
            continue
        pos = reader.pairs[hit.start()]+1
        if not type_declarations._CLASS.fullmatch(head.strip()):
            continue
        if (code[pos:pos+1] != ';' or any(a <= first < b or a < pos <= b for a, b in blocked)
                or re.search(r'\b(?:class|struct) +\w+ *[:{]', code[hit.end():pos])):
            raise ValueError('unsupported aggregate class')
        if '#' in masked[first:pos] or opaque.intersection(re.findall(_ID, code[first:pos])):
            if re.search(r'(?m)^\s*#include\b', masked[first:pos]):
                raise ValueError('conditional aggregate dependency')
            ranges.append((first, pos+1))
    if depth:
        raise ValueError('unbalanced namespace')
    for start, end in reversed(ranges):
        body = body[:start]+body[end:]
    # Omit only the unused opaque declarations and their matching stream
    # prototypes. No selected class may use one, even if another header in
    # the closure happens to contain an enum with the same spelling.
    for name in sorted(opaque):
        unused = (r'(?m)^(?:enum +'+name+r' *: *int|std::ostream& +operator<<\(std::ostream&, *'+name+
                  r'\)|std::istream& +operator>>\(std::istream&, *'+name+r'&\));$')
        body = re.sub(unused, '', body)
        if re.search(r'\b'+name+r'\b', source.masked(body)):
            raise ValueError('opaque declaration still in use')
    return (text[:guard.start(2)]+body+text[guard.end(2):]).encode()


def project(data, context):
    """Use only on a failed new provider. Never edit a header already in the owner."""
    if len(data) > 256*1024:
        raise ValueError('oversized dependency header')
    code = source.masked(data.decode('utf-8-sig'))
    if LOCATION.search(code) or _LAYOUT.search(code):
        raise ValueError('location or layout sensitive header')
    if b'\\\n' in data or b'\\\r\n' in data:
        return _siblings(_declarations(data))
    # A nested single-definition guard may be redundant in this closure.
    # Only its two directives may mention the guard, including in dependencies.
    clean = auto_headers._clean(data)
    guard = auto_headers._GUARD.fullmatch(clean)
    if guard and (keys := re.findall(r'(?m)^#ifndef +('+_ID+r')$', guard[2])):
        for name in keys:
            if (not name.isupper() or name.startswith('_') or name == 'DEDICATED'
                    or len(re.findall(r'\b'+name+r'\b', source.masked(clean))) != 2
                    or any(name.encode() in other for other in context)):
                raise ValueError('shared nested guard')
        reduced = auto_headers._reduce(clean, False, True)
        if reduced != clean:
            comparison.style(reduced, header=True)
            return reduced.encode()
    raise ValueError('unsupported dependency header')
