"""Instruction listings of one original function and its current candidate, for worker packets."""
from bisect import bisect_right
from difflib import unified_diff
from functools import lru_cache
import os
import re
import subprocess

from . import programs

_LINE = re.compile(r'^\s*([0-9a-f]+):\s+(.*?)\s*$')
_LOCAL = re.compile(r'0x[0-9a-f]+ <[^>]*?([+-]0x[0-9a-f]+)?>')
_HEX = re.compile(r'(?<![\w.])(-?0x[0-9a-f]+)')
# The operator codes of the Itanium ABI and what follows the word operator in source.
_OPERATORS = {'nw': ' new', 'na': ' new[]', 'dl': ' delete', 'da': ' delete[]', 'ps': '+', 'ng': '-', 'ad': '&',
              'de': '*', 'co': '~', 'pl': '+', 'mi': '-', 'ml': '*', 'dv': '/', 'rm': '%', 'an': '&', 'or': '|',
              'eo': '^', 'aS': '=', 'pL': '+=', 'mI': '-=', 'mL': '*=', 'dV': '/=', 'rM': '%=', 'aN': '&=',
              'oR': '|=', 'eO': '^=', 'ls': '<<', 'rs': '>>', 'lS': '<<=', 'rS': '>>=', 'eq': '==', 'ne': '!=',
              'lt': '<', 'gt': '>', 'le': '<=', 'ge': '>=', 'nt': '!', 'aa': '&&', 'oo': '||', 'pp': '++',
              'mm': '--', 'cm': ',', 'pm': '->*', 'pt': '->', 'cl': '()', 'ix': '[]', 'qu': '?'}
# Abbreviations of the standard library which stand for leading components.
_STANDARD = dict(St=['std'], Sa=['std', 'allocator'], Sb=['std', 'basic_string'], Ss=['std', 'basic_string'],
                 Si=['std', 'basic_istream'], So=['std', 'basic_ostream'], Sd=['std', 'basic_iostream'])
_BUILTIN = dict(v='void', w='wchar_t', b='bool', c='char', a='signed char', h='unsigned char', s='short',
                t='unsigned short', i='int', j='unsigned int', l='long', m='unsigned long', x='long long',
                y='unsigned long long', f='float', d='double', e='long double')
# Inside template arguments: substitutions, template parameters, standard abbreviations, array bounds and
# literals of built-in types. Each is skipped whole, so that no part of it reads as the length of a name.
_SKIPPED = re.compile(r'[ST][0-9A-Z]*_|S[a-z]|A\d*_|L[a-z]n?[0-9a-f]*E')


def qualified(name):
    """Nested name components of an Itanium symbol, without arguments.

    Template arguments belong to the name before them and are left out. An operator is the word operator
    with its sign, such as `operator>>` or `operator new[]`, and a conversion the word with its type, such as
    `operator bool` or `operator Matrix`. Special names such as thunks and local names stay whole.
    """
    if not name.startswith('_Z'):
        return [name]
    nested = name[2:3] == 'N'
    n = 3 if nested else 2
    while nested and name[n:n+1] in ('r', 'V', 'K'):
        n += 1
    parts = []
    while n < len(name):
        code = name[n:n+2]
        if name[n].isdigit():
            size, n = _length(name, n)
            parts.append(name[n:n+size])
            n += size
        elif code in _STANDARD:
            parts += _STANDARD[code]
            n += 2
            if code == 'St':
                # The prefix of the name which follows.
                continue
        elif parts and code in ('C1', 'C2', 'C3'):
            parts.append(parts[-1])
            n += 2
        elif parts and code in ('D0', 'D1', 'D2'):
            parts.append('~'+parts[-1])
            n += 2
        elif code in _OPERATORS:
            parts.append('operator'+_OPERATORS[code])
            n += 2
        elif code == 'cv':
            spelled, n = _conversion(name, n+2)
            parts.append('operator '+spelled)
        else:
            break
        if name[n:n+1] == 'I':
            n = _arguments(name, n)
        if not nested:
            # An unscoped name has one component. The parameters follow.
            break
    return parts or [name]


def _length(name, n):
    """(length, start of the name) of a source name at n."""
    end = n
    while end < len(name) and name[end].isdigit():
        end += 1
    return int(name[n:end]), end


def _arguments(name, n):
    """The end of the template arguments which start at n."""
    depth = 0
    while n < len(name):
        if name[n].isdigit():
            size, n = _length(name, n)
            n += size
            continue
        if m := _SKIPPED.match(name, n):
            n = m.end()
            continue
        if name[n] in 'INXFJL':
            depth += 1
        elif name[n] == 'E':
            depth -= 1
            if not depth:
                return n+1
        n += 1
    return n


def _conversion(name, n):
    """(spelling, end) of the type of a conversion operator: a built-in type or the last name of a class, with
    its qualifiers in the order of the demangler."""
    suffix = ''
    while name[n:n+1] in ('P', 'R', 'K'):
        suffix = dict(P='*', R='&', K=' const')[name[n]]+suffix
        n += 1
    if name[n:n+1] in _BUILTIN:
        return _BUILTIN[name[n]]+suffix, n+1
    last = ''
    nested = name[n:n+1] == 'N'
    n += nested
    while n < len(name):
        if name[n].isdigit():
            size, n = _length(name, n)
            last, n = name[n:n+size], n+size
        elif m := _SKIPPED.match(name, n):
            n = m.end()
        elif name[n] == 'I':
            n = _arguments(name, n)
        else:
            break
        if not nested and name[n:n+1] != 'I':
            break
    n += nested and name[n:n+1] == 'E'
    return last+suffix, n


def spelling(component):
    """A pattern of a name component as source writes it: an operator with any spacing around its sign, a
    conversion by the main word of its type, a destructor with or without space after the tilde."""
    m = re.fullmatch(r'operator(?: (new|delete)(\[\])?| (.+)|([^\w\s].*))', component)
    if not m:
        return r'~\s*'+re.escape(component[1:]) if component.startswith('~') else re.escape(component)
    if m[1]:
        return r'\boperator\s+'+m[1]+(r'\s*\[\s*\]' if m[2] else r'\b(?!\s*\[)')
    if m[4]:
        sign = {'()': r'\(\s*\)', '[]': r'\[\s*\]'}.get(m[4], re.escape(m[4]))
        return r'\boperator\s*'+sign
    words = [w for w in re.findall(r'\w+', m[3]) if w not in ('const', 'volatile')]
    return (r'\boperator\s+[\w\s:<>,*&]*?\b'+re.escape(words[-1])+r'\b[\w\s*&]*?' if words else
            r'\boperator\s+[\w\s:<>,*&]+?')


def _dump(path, start, stop, section=None):
    command = [programs.path('objdump'), '-d', '--no-show-raw-insn', f'--start-address={start}', f'--stop-address={stop}']
    if section:
        command.append('--section='+section)
    done = subprocess.run([*command, str(path)], stdin=subprocess.DEVNULL, capture_output=True, text=True,
                          errors='replace', timeout=60, env=dict(os.environ, LC_ALL='C'))
    rows = []
    for line in done.stdout.splitlines():
        m = _LINE.match(line)
        if m and start <= int(m[1], 16) < stop:
            rows.append((int(m[1], 16), re.sub(r'\s+', ' ', m[2].split(' # ')[0].split('\t#')[0]).strip()))
    return rows


class Original:
    def __init__(self, image, path):
        self.image, self.path = image, path
        self.symbols, self.objects = {}, []
        for s in image.symtab:
            if s.kind in (1, 2) and s.section and s.name:
                # A copied library object carries its version in the linked name only.
                name = _plain(s.name)
                self.symbols.setdefault(s.value, name)
                if s.kind == 1 and s.size:
                    self.objects.append((s.value, s.size, name))
        self.objects.sort()
        self.object_starts = [o[0] for o in self.objects]
        # Library calls go through named stubs outside the symbol table.
        self.symbols.update(image.plt)
        self.starts = sorted(self.symbols)
        self.sections = [s for s in image.sections if s.flags & 2 and s.kind != 8 and s.size]

    def name(self, value):
        if value in self.symbols:
            return self.symbols[value]
        n = bisect_right(self.object_starts, value)-1
        inside = self.objects[n] if n >= 0 and value < self.objects[n][0]+self.objects[n][1] else None
        for section in self.sections:
            if section.address <= value < section.address+section.size:
                if section.flags & 4:
                    return None
                if inside:
                    return f'{inside[2]}+{value-inside[0]:#x}'
                index = section.index if hasattr(section, 'index') else self.image.sections.index(section)
                size = min(120, section.address+section.size-value)
                text = self.image.bytes(index, value-section.address, size).split(b'\0')[0]
                if _printable(text):
                    return 'string '+repr(text.decode())
                if not text:
                    return EMPTY
                n = bisect_right(self.starts, value)-1
                if n >= 0 and 0 < value-self.starts[n] < 4096:
                    return f'data near {self.symbols[self.starts[n]]}'
        return f'{inside[2]}+{value-inside[0]:#x}' if inside else None

    @lru_cache(maxsize=4096)
    def listing(self, address, size):
        def local(m):
            target = int(m[0].split()[0], 16)
            return f'L{target-address:x}' if address <= target < address+size else f'<{self.name(target) or "?"}>'

        def constant(m):
            value = int(m[1], 16)
            name = self.name(value) if value > 0x8000000 else None
            return f'{{{name}}}' if name else m[1]
        rows = [_HEX.sub(constant, _LOCAL.sub(local, text)) for _, text in _dump(self.path, address, address+size)]
        return _trim(rows)


def _plain(name):
    """Local statics carry a compiler-chosen number, copied library objects a version."""
    return re.sub(r'\.\d+$', '', name.split('@@')[0])


EMPTY = "string '' or zero"


def _printable(raw):
    return len(raw) > 0 and all(32 <= c < 127 or c in (9, 10) for c in raw)


def _trim(rows):
    while rows and re.match(r'(nop|leal? 0x0\(%esi\)|leal \(%esi\), %esi|movl %esi, %esi)', rows[-1]):
        rows = rows[:-1]
    return rows


def candidate(image, path, symbol):
    """The same notation for a function in a relocatable object."""
    section = image.section(symbol.section)
    start, size = symbol.value, symbol.size
    data = image.bytes(symbol.section, 0, section.size)
    by_place = {}
    for r in image.relocations.get(symbol.section, ()):
        if start <= r.offset < start+size and r.kind:
            by_place[r.offset] = r
    dumped = _dump(path, start, start+size, section.name)
    functions = {s.value: s.name for s in image.symtab if s.kind == 2 and s.section == symbol.section and s.name}
    rows = []
    for n, (address, text) in enumerate(dumped):
        stop = dumped[n+1][0] if n+1 < len(dumped) else start+size
        fields = [by_place[p] for p in range(address, stop) if p in by_place]
        for r in fields:
            value = int.from_bytes(data[r.offset:r.offset+4], 'little', signed=True)
            name = _plain(r.symbol.name)
            if r.symbol.kind == 3 or not name:
                target = image.section(r.symbol.section)
                inside = next((s for s in image.symtab if s.section == r.symbol.section and s.kind in (1, 2) and s.name
                               and s.value <= value < s.value+max(1, s.size)), None)
                raw = image.bytes(r.symbol.section, value, min(120, max(0, target.size-value))) if (
                    target.kind != 8 and not target.flags & 4 and 0 <= value < target.size) else b''
                loaded, raw = bool(raw), raw.split(b'\0')[0]
                if inside:
                    name = _plain(inside.name)+(f'+{value-inside.value:#x}' if value != inside.value else '')
                else:
                    name = ('string '+repr(raw.decode()) if _printable(raw) else EMPTY if loaded and not raw
                            else f'{target.name}+{value:#x}')
                value = 0
            if r.kind == 2:
                text = re.sub(r'0x[0-9a-f]+ <[^>]*>|0x[0-9a-f]+$', f'<{name}>', text)
            else:
                shown = f'{{{name}{f"+{value:#x}" if value else ""}}}'
                raw_value = int.from_bytes(data[r.offset:r.offset+4], 'little', signed=True)
                raw_text = f'{raw_value:#x}' if raw_value >= 0 else f'-{-raw_value:#x}'
                if re.search(r'(?<![\w.])'+re.escape(raw_text)+r'(?!\w)', text):
                    text = re.sub(r'(?<![\w.])'+re.escape(raw_text)+r'(?!\w)', lambda m: shown, text, count=1)
                elif re.search(r'(?<![\w)}])\(%', text):
                    # A zero displacement is not printed.
                    text = re.sub(r'(?<![\w)}])\(%', lambda m: shown+'(%', text, count=1)
                else:
                    text += ' '+shown
        def local(m):
            target = int(m[0].split()[0], 16)
            return f'L{target-start:x}' if start <= target < start+size else f'<{functions.get(target, "?")}>'
        text = text if any(r.kind == 2 for r in fields) else _LOCAL.sub(local, text)
        rows.append(text)
    return _trim(rows)


def _unlabelled(rows):
    # Labels move when lengths differ, so compare with their numbers hidden.
    return [re.sub(r'\bL[0-9a-f]+\b', 'L', x) for x in rows]


def agree(original, current):
    return _unlabelled(original) == _unlabelled(current)


def same_but_registers(original, current):
    """True if only the choice of registers differs. It can follow from earlier functions of the file."""
    plain = [[re.sub(r'%(?:e?[abcd]x|[abcd][lh]|e?[sd]i)\b', '%R', r) for r in _unlabelled(rows)]
             for rows in (original, current)]
    return plain[0] == plain[1]


def difference(original, current, limit=16000):
    """Whole original with the current instructions interleaved where they differ."""
    plain = [_unlabelled(rows) for rows in (original, current)]
    # A long, nearly equal function needs only the surroundings of its differences.
    around = 10**6 if len(original) <= 220 else 14
    rows = list(unified_diff(plain[0], plain[1], n=around, lineterm=''))[2:]
    rows = ['[...]' if r.startswith('@@') else r for r in rows]
    if rows and around > 220:
        rows = rows[1:]
    text = '\n'.join(rows) if rows else '\n'.join(' '+x for x in original)
    return text if len(text) <= limit else text[:limit]+'\n... (shortened)'
