"""Inventory declaration hints and suggest small, auditable C++98 source edits.

The reader does not expand macros, resolve names or infer an object's layout.
Offsets are annotations on fields, never measurements of the program.
"""
from bisect import bisect_right
import re

from .source import masked


_ID = r'[A-Za-z_][A-Za-z_0-9]*'
_NAME = rf'(?:::)?{_ID}(?:::{_ID})*'
_ACCESS = r'public|protected|private'
_CLASS = re.compile(rf'(?:template\s*<[^<>]+>\s*)?(class|struct)\s+({_ID}(?:::{_ID})*)'
                    r'(?:\s+(final))?\s*(?::(?!:)\s*(.+))?', re.S)
_BASE = re.compile(rf'((?:(?:{_ACCESS}|virtual)\s+)*)({_NAME})')
_FIELD = re.compile(rf'([\w:<>*& \t\r\n,]+?)(?<!\w)({_ID})((?:\s*\[\s*\w+\s*\])*)')
_OFFSET = re.compile(r'(?:(?:ELF|offset:?)\s+)?\+?(0[xX][0-9a-fA-F]{1,8})\b')
_NEXT = re.compile(r'\S')
_DELIMITER = re.compile(r'[(;{]')


def _blank(match):
    return re.sub(r'[^\r\n]', ' ', match[0])


def _bases(text, default):
    rows = []
    for part in text.split(',') if text else []:
        match = _BASE.fullmatch(part.strip())
        if not match:
            return None
        qualifiers = match[1].split()
        access = [q for q in qualifiers if q != 'virtual']
        if len(access) > 1 or qualifiers.count('virtual') > 1:
            return None
        rows.append(dict(name=match[2], public=(access or [default])[0] == 'public',
                         virtual='virtual' in qualifiers))
    return rows


def _enum_values(body):
    """Only remove the explicit int width for simple in-range enumerators."""
    value = -1
    for entry in body.rstrip().removesuffix(',').split(','):
        match = re.fullmatch(rf'\s*{_ID}\s*(?:=\s*(-?(?:0[xX][\da-fA-F]+|0|[1-9][0-9]*)))?\s*', entry)
        if not match or match[1] and len(match[1]) > 11:
            return False
        value = int(match[1], 0) if match[1] else value+1
        if not -(1 << 31) <= value < 1 << 31:
            return False
    return True


class _Reader:
    def __init__(self, text):
        self.text = text
        self.lines = [i for i, c in enumerate(text) if c == '\n']
        self.issues, self.rows, self.edits = [], [], []
        self.code = self.directives(masked(text))
        self.pairs = {}
        stack = []
        for match in re.finditer(r'[{}()]', self.code):
            if match[0] in '({':
                stack.append(match)
            elif stack and stack[-1][0]+match[0] in ('()', '{}'):
                self.pairs[stack.pop().start()] = match.start()
            else:
                self.issue(match.start(), 'unbalanced delimiters')
        if stack:
            self.issue(stack[0].start(), 'unclosed declaration or body')
        self.blocked = bool(self.issues)

    def line(self, pos):
        return bisect_right(self.lines, pos)+1

    def issue(self, pos, message, row=None):
        message = f'line {self.line(pos)} {message}'
        self.issues.append(message)
        if row is not None:
            row['issues'].append(message)

    def directives(self, code):
        guards = []
        for m in re.finditer(r'(?m)^[ \t]*#[ \t]*([a-zA-Z]*)(.*)$', code):
            op, arg = m[1], m[2].strip()
            if op == 'include' and (not arg or re.fullmatch(r'<[^>]+>', arg)):
                continue
            if op == 'ifndef' and re.fullmatch(_ID, arg) and re.match(
                    rf'\s*#\s*define\s+{arg}[ \t\r]*(?:\n|$)', code[m.end():]):
                guards.append(arg)
            elif op == 'define' and guards and arg == guards[-1]:
                continue
            elif op == 'endif' and guards:
                guards.pop()
            else:
                self.issue(m.start(), 'unresolved preprocessor directive #'+op)
        if guards:
            self.issue(0, 'unclosed header guard')
        for m in re.finditer(r'\\[ \t]*\r?\n|/\*|["\x27]|\?\?[=/(\x27)<!>\-]', code):
            self.issue(m.start(), 'unsupported lexical construct')
        return re.sub(r'(?m)^[ \t]*#.*$', _blank, code)

    def edit(self, start, end, kind, after=''):
        if not self.blocked:
            self.edits.append((start, end, dict(kind=kind, line=self.line(start),
                                                before=self.text[start:end], after=after)))

    def scope(self, start, end, names=(), row=None, access=None):
        if len(names) > 64:
            self.issue(start, 'unsupported nesting depth', row)
            return
        while (first := _NEXT.search(self.code, start, end)):
            pos = first.start()
            if row and (label := re.match(rf'({_ACCESS})\s*:(?!:)', self.code[pos:pos+32])):
                access = label[1]
                start = pos+label.end()
                continue
            # Skip nested parameter lists before looking for a semicolon
            # or a complete body. Never scan locals as class members.
            cursor = pos
            while (sep := _DELIMITER.search(self.code, cursor, end)) and sep[0] == '(':
                cursor = self.pairs.get(sep.start(), end)+1
            if not sep or sep[0] == '{' and sep.start() not in self.pairs:
                self.issue(pos, 'incomplete declaration', row)
                return
            stop = sep.start()
            body = sep[0] == '{'
            start = self.pairs[stop]+1 if body else stop+1
            head = self.code[pos:stop].rstrip()
            if not head:
                continue
            if body and head.startswith('namespace'):
                ns = re.fullmatch(rf'namespace\s+({_NAME})', head)
                if not ns or '::' in ns[1]:
                    self.issue(pos, 'unsupported namespace syntax')
                if ns:
                    self.scope(stop+1, start-1, (*names, ns[1]))
            elif re.match(r'enum\b', head):
                match = re.fullmatch(rf'enum\s+{_ID}\s*(:[ \t]*int)', head)
                if (body and match and self.text[pos:stop] == self.code[pos:stop] and
                        _enum_values(self.code[stop+1:start-1])):
                    self.edit(pos+match.start(1), pos+match.end(1), 'enum-int')
                elif not body or ':' in head or re.match(r'enum\s+(class|struct)\b', head):
                    self.issue(pos, 'unsupported scoped, fixed-width or opaque enum', row)
            elif (cls := _CLASS.fullmatch(head)):
                if not body:
                    continue
                default = 'private' if cls[1] == 'class' else 'public'
                bases = _bases(cls[4], default)
                scope = (*names, cls[2])
                child = dict(name='::'.join(scope), line=self.line(pos), bases=bases or [],
                             virtuals=[], fields=[], issues=[])
                self.rows.append(child)
                if self.blocked:
                    child['issues'].append('unresolved file context')
                if bases is None:
                    self.issue(pos, 'unsupported base declaration', child)
                elif cls[3]:
                    self.edit(pos+cls.start(3), pos+cls.end(3), 'class-final')
                self.scope(stop+1, start-1, scope, child, default)
            elif body and re.match(r'(?:template\b.*)?(?:class|struct|union)\b', head, re.S):
                self.issue(pos, 'unsupported class, struct or union', row)
            elif re.match(r'static_assert\b', head):
                assertion = self.text[pos:start]
                # Preserve both sides of the width guard, including offset checks.
                measure = rf'(?:sizeof\({_NAME}\)|offsetof\({_NAME}, *{_ID}\))'
                guard = r'(?:sizeof\(void\*\) *!= *4 *\|\| *)?'
                width = r'(?:[1-9]\d*|0[xX][0-9a-fA-F]+)'
                match = re.fullmatch(rf'static_assert\(({guard}{measure} *== *{width}),\s*"[^"\n]*"\);', assertion)
                if match:
                    check = 'check_'+re.sub(r'\W', '_', match[1])
                    breaks = ''.join(re.findall(r'\r?\n', assertion))
                    self.edit(pos, start, 'size-check', f'typedef char {check}[({match[1]}) ? 1 : -1];'+breaks)
                else:
                    self.issue(pos, 'unsupported static assertion', row)
            elif row:
                self.member(pos, stop, head, row, access, body)

    def member(self, pos, stop, head, row, access, body):
        if re.match(r'(?:friend|typedef|static)\b', head):
            return
        if '(' in head:
            opening = pos+head.index('(')
            close = self.pairs.get(opening, stop)
            prefix = self.code[pos:opening].strip()
            tail = self.code[close+1:stop]
            virtual = re.search(r'\bvirtual\b', prefix)
            if not virtual and not re.search(r'\b(?:override|final)\b', tail):
                if ((re.fullmatch(r'[A-Z_][A-Z_0-9]*', prefix) and prefix != row['name'].split('::')[-1])
                        or re.match(r'\s*[*&]', self.code[opening+1:close])):
                    self.issue(pos, 'unsupported macro or function pointer member', row)
                return
            match = re.search(rf'(?<!\w)(~?{_ID})$', prefix)
            suffix = re.fullmatch(r'\s*(const\b\s*)?(?:(?:override|final)\b\s*){0,2}(=\s*0)?\s*', tail)
            if (not match or not suffix or re.search(r'\boperator\b', prefix) or
                    tail.count('override') > 1 or tail.count('final') > 1):
                self.issue(pos, 'unsupported virtual signature', row)
                return
            ret = re.sub(r'\b(?:virtual|inline)\b', '', prefix[:match.start()])
            left = self.code.rfind('\n', 0, pos)+1
            right = self.code.find('\n', stop)
            trailing = self.text[stop+1:right if right >= 0 else None]
            single = (not self.blocked and not body and self.line(pos) == self.line(stop)
                      and not self.text[left:pos].strip() and not masked(trailing).strip())
            row['virtuals'].append(dict(name=match[1], line=self.line(pos), access=access,
                                        standalone=single, return_type=' '.join(ret.split()),
                                        parameters=self.text[opening+1:close],
                                        const=bool(suffix[1]), pure=bool(suffix[2])))
            for m in re.finditer(r'\b(?:override|final)\b', tail):
                self.edit(close+1+m.start(), close+1+m.end(), 'method-'+m[0])
            return
        match = _FIELD.fullmatch(head)
        if not match or ',' in re.sub(r'<[^<>]*>', '', head) or body:
            self.issue(pos, 'unsupported field or macro member', row)
            return
        prefix = self.text[self.text.rfind('\n', 0, pos)+1:pos]
        end = self.text.find('\n', stop)
        suffix = self.text[stop+1:end if end >= 0 else None]
        before = re.search(r'/\*\s*([^*/]*)(?:/[^*]*)?\*/\s*$', prefix)
        after = re.match(r'\s*(?://|/\*)\s*(.*)', suffix)
        hint = _OFFSET.match((before or after)[1]) if before or after else None
        typ = ' '.join(match[1].split())+re.sub(r'\s+', '', match[3])
        row['fields'].append(dict(name=match[2], type=typ, line=self.line(pos), access=access,
                                  offset=int(hint[1], 16) if hint else None))


def analyze(text):
    """Return JSON-ready source observations, proposed edits and remaining issues."""
    reader = _Reader(text)
    reader.scope(0, len(text))
    for m in re.finditer(r'\b(?:constexpr|nullptr|decltype|noexcept|alignas|alignof|auto|thread_local)\b'
                         r'|\busing\s+\w+\s*=|\)\s*=\s*(?:default|delete)\b', reader.code):
        reader.issue(m.start(), 'unsupported C++98 conversion '+m[0])
    parts, changes, cursor = [], [], 0
    for start, end, edit in sorted(reader.edits):
        parts.extend((text[cursor:start], edit['after']))
        cursor = end
        changes.append(edit)
    parts.append(text[cursor:])
    return dict(declarations=reader.rows, changes=changes, issues=reader.issues, converted=''.join(parts))
