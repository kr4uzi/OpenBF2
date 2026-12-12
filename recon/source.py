"""Best-effort C++ definition locations; ambiguous overloads are deliberately omitted."""
from collections import defaultdict
from bisect import bisect_right
import re


MASK = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
TAIL = re.compile(r'\s*(?:(?:const|volatile|override|final)\s*)*(?:throw\s*\([^)]*\)\s*)?\{')
NAME = re.compile(r'(?<![\w:])((?:[A-Za-z_]\w*::)*~?[A-Za-z_]\w*)\s*\(')


def masked(text):
    return MASK.sub(lambda m: ''.join('\n' if c == '\n' else ' ' for c in m.group()), text)


def definitions(text):
    code = masked(text)
    pairs = {}
    stack = []
    for pos, char in enumerate(code):
        if char in '({':
            stack.append((char, pos))
        elif char in ')}':
            if stack and stack[-1][0] == ( '(' if char == ')' else '{'):
                _, start = stack.pop()
                pairs[start] = pos
    namespaces = []
    for match in re.finditer(r'\bnamespace\s+([A-Za-z_]\w*(?:::\w+)*)\s*\{', code):
        start = match.end() - 1
        if start in pairs:
            namespaces.append((start, pairs[start], match.group(1)))
    lines = [i for i, c in enumerate(text) if c == '\n']
    result = defaultdict(list)
    for match in NAME.finditer(code):
        name = match.group(1)
        if name in ('if', 'while', 'for', 'switch', 'catch', 'sizeof', 'return', 'throw'):
            continue
        paren = match.end() - 1
        if paren not in pairs:
            continue
        close = pairs[paren]
        # Accept only declarations immediately followed by ordinary qualifiers,
        # an optional exception specification and a body. Constructor initializers
        # and exotic syntax remain unlocated instead of matching a later body.
        tail = TAIL.match(code, close + 1)
        if not tail:
            continue
        body = tail.end() - 1
        if body not in pairs:
            continue
        # A call expression followed by a block is not a function declaration.
        line_start = max(code.rfind(';', 0, match.start()), code.rfind('{', 0, match.start()), code.rfind('}', 0, match.start())) + 1
        prefix = code[line_start:match.start()].strip()
        if any(op in prefix for op in ('=', 'return ', '->', '.')):
            continue
        scopes = [n for a, b, n in namespaces if a < match.start() < b]
        qualified = '::'.join(scopes + [name])
        start_line = bisect_right(lines, match.start()) + 1
        end_line = bisect_right(lines, pairs[body]) + 1
        params = re.sub(r'\s+', '', code[paren + 1:close])
        result[qualified].append((start_line, end_line, params))
    return result


def locate(index, symbol):
    name, sep, parameters = symbol.partition('(')
    name = name.strip()
    candidates = index.get(name, [])
    if len(candidates) == 1:
        return candidates[0][:2]
    if sep:
        parameters = parameters.rsplit(')', 1)[0]
        parameters = re.sub(r'\s+', '', parameters)
        candidates = [c for c in candidates if c[2] == parameters]
    if len(candidates) == 1:
        return candidates[0][:2]
    return None, None
