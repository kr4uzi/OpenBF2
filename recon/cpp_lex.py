"""Split C++98 source text into tokens without losing a character.

Preprocessing is not modelled. A caller that meets an 'other' token should treat the text as unsupported.
"""
import re
from typing import NamedTuple


class LexError(ValueError):
    """An unterminated comment or literal, or brackets that do not nest."""


class Token(NamedTuple):
    kind: str      # 'id', 'number', 'string', 'char', 'punct', 'comment', 'space', 'newline' or 'other'
    text: str
    start: int     # offset of the first character

    @property
    def end(self):
        return self.start+len(self.text)


KEYWORDS = frozenset('''
and and_eq asm auto bitand bitor bool break case catch char class compl const const_cast continue default
delete do double dynamic_cast else enum explicit export extern false float for friend goto if inline int long
mutable namespace new not not_eq operator or or_eq private protected public register reinterpret_cast return
short signed sizeof static static_cast struct switch template this throw true try typedef typeid typename
union unsigned using virtual void volatile wchar_t while xor xor_eq
'''.split())

_PUNCTUATORS = ('>>=', '<<=', '->*', '...', '::', '->', '.*', '++', '--', '<<', '>>', '<=', '>=', '==', '!=',
                '&&', '||', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '##',
                '{', '}', '[', ']', '(', ')', '#', ';', ':', '?', '.', '+', '-', '*', '/', '%', '^', '&', '|',
                '~', '!', '=', '<', '>', ',')
_TOKEN = re.compile('|'.join((
    r'(?P<newline>\n)',
    r'(?P<space>[ \t]+)',
    r'(?P<comment>//(?:\\[ \t\r]*\n|[^\n])*|/\*.*?\*/)',     # a backslash at its end joins the next line
    r'(?P<string>L?"(?:\\.|[^"\\\n])*")',
    r'(?P<char>L?\'(?:\\.|[^\'\\\n])*\')',
    r'(?P<number>\.?[0-9](?:[eEpP][+-]|[A-Za-z0-9_.])*)',
    r'(?P<id>[A-Za-z_][A-Za-z0-9_]*)',
    r'(?P<punct>'+'|'.join(re.escape(p) for p in _PUNCTUATORS)+')',
)), re.S)
_OPEN = re.compile(r'/\*|L?["\']')


def lex(text):
    """Split text into tokens without losing a character."""
    tokens, pos = [], 0
    while pos < len(text):
        match = _TOKEN.match(text, pos)
        opener = _OPEN.match(text, pos)
        if opener and (match is None or match.lastgroup not in ('comment', 'string', 'char')):
            raise LexError('unterminated comment or literal')
        kind, value = (match.lastgroup, match.group()) if match else ('other', text[pos])
        tokens.append(Token(kind, value, pos))
        pos += len(value)
    return tokens


def pairs(tokens):
    """Map the index of every bracket in `tokens` to the index of its partner."""
    closing = {')': '(', ']': '[', '}': '{'}
    stack, result = [], {}
    for index, token in enumerate(tokens):
        if token.kind != 'punct':
            continue
        if token.text in ('(', '[', '{'):
            stack.append(index)
        elif token.text in closing:
            if not stack or tokens[stack[-1]].text != closing[token.text]:
                raise LexError('unbalanced brackets')
            partner = stack.pop()
            result[partner] = index
            result[index] = partner
    if stack:
        raise LexError('unbalanced brackets')
    return result
