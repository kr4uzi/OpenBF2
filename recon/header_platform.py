"""Narrow, declaration-only reductions for the private IA32 Linux discovery profile."""
from hashlib import sha256
import re

from . import auto_headers


_ID = r'[a-zA-Z_]\w*'
_TYPE = rf'{_ID}(?:::{_ID})*'
_ALIAS = re.compile(
    r'#pragma once\n#if DEDICATED && !defined\(_MSC_VER\)\n'
    r'(?P<include>#include "[\w./-]+\.h"\n)'
    rf'(?P<scope>(?:namespace +{_ID} *\{{ *){{1,8}})using +(?P<name>{_ID}) *= *(?P<type>{_TYPE});'
    r'(?P<end>(?: *\}){1,8})\n#else\n'
    rf'(?P=scope)using +(?P=name) *= *{_TYPE};(?P=end)\n#endif\n')
_CONDITIONS = {
    'defined(_WIN64)', 'defined(_WIN64) || defined(__LP64__)',
    'defined(__LP64__)', 'defined(__LP64__) && defined(_LIBCPP_VERSION)',
}
_MEASURE = r'(?:sizeof|offsetof)\([a-zA-Z_][\w:, <>*]*\) *== *(?:[1-9]\d*|0x[\da-fA-F]+)'
_ASSERT = re.compile(rf'static_assert\({_MEASURE}(?:\s*&&\s*{_MEASURE})*,'
                     r'\s*"[^"\\\n]*"(?:\s*"[^"\\\n]*")*\);')


def _assertions(block):
    """No directives, declarations or executable expressions may disappear here."""
    return bool(block.strip()) and not _ASSERT.sub('', block).strip()


def reduce(path, text, *, dedicated):
    clean = auto_headers._clean(text.encode())
    edits = []
    if dedicated is True and (alias := _ALIAS.fullmatch(clean)):
        if alias['scope'].count('{') != alias['end'].count('}'):
            return text, []
        guard = 'BF2_HEADER_'+sha256(path.encode()).hexdigest().upper()
        body = alias['include']+alias['scope']+'typedef '+alias['type']+' '+alias['name']+';'+alias['end']
        return f'#ifndef {guard}\n#define {guard}\n{body}\n#endif\n', [dict(kind='dedicated-alias', line=1)]

    def widths(m):
        first, _, rest = m[1].partition('\n')
        branches = [first.removeprefix('#if ')]+re.split(r'^#elif (.*)\n', rest, flags=re.M)
        if (any(test not in _CONDITIONS for test in branches[::2])
                or not all(_assertions(body) for body in branches[1::2]) or not _assertions(m[2])):
            return m[0]
        edits.append(dict(kind='ia32-assertions', line=clean.count('\n', 0, m.start())+1))
        # Fold adjacent unescaped diagnostic strings only. The ordinary converter
        # must independently understand every retained assertion and its width.
        return re.sub(r'"\s+"', '', m[2])

    clean = re.sub(r'^(#if defined\(_WIN64\).*?)^#else\n([^#]*)^#endif\n', widths, clean, flags=re.M | re.S)
    if dedicated is True and '!DEDICATED' in clean:
        # Blank lines between declarations are insignificant to the existing
        # inactive-client validator. Leave the actual validation to that gate.
        compact = re.sub(r'^#if !DEDICATED\n[^#]*^#endif\n', lambda m: m[0].replace('\n\n', '\n'),
                         clean, flags=re.M)
        if compact != clean:
            edits.append(dict(kind='compact-declarations', line=1))
            clean = compact
    return clean, edits
