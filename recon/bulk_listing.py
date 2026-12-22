"""Instruction listings of one original function and its current candidate, for worker packets."""
from bisect import bisect_right
from difflib import unified_diff
from functools import lru_cache
import os
import re
import subprocess

_LINE = re.compile(r'^\s*([0-9a-f]+):\s+(.*?)\s*$')
_LOCAL = re.compile(r'0x[0-9a-f]+ <[^>]*?([+-]0x[0-9a-f]+)?>')
_HEX = re.compile(r'(?<![\w.])(-?0x[0-9a-f]+)')


def qualified(name):
    """Nested name components of an Itanium symbol, without arguments."""
    if not name.startswith('_Z'):
        return [name]
    n = 2
    parts = []
    if name[n:n+1] == 'N':
        n += 1
        while name[n:n+1] in ('K', 'V'):
            n += 1
    while n < len(name) and name[n].isdigit():
        end = n
        while end < len(name) and name[end].isdigit():
            end += 1
        size = int(name[n:end])
        parts.append(name[end:end+size])
        n = end+size
    special = name[n:n+2]
    if parts and special in ('C1', 'C2'):
        parts.append(parts[-1])
    elif parts and special in ('D0', 'D1', 'D2'):
        parts.append('~'+parts[-1])
    return parts or [name]


def _dump(path, start, stop, section=None):
    command = ['objdump', '-d', '--no-show-raw-insn', f'--start-address={start}', f'--stop-address={stop}']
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
