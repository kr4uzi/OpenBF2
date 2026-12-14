"""Bounded i386 COFF objects for independent function comparison.

Function extents require an auxiliary TotalSize or one function occupying an
entire independent code COMDAT. Never strip trailing bytes or use the next
label as a size. Malformed container records raise Unusable. Unsupported
function evidence stays visible with a nonempty error.
"""
from bisect import bisect_left
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path
import struct

from .elf import MAX_FILE, MAX_RELOCATIONS, MAX_SYMBOLS, Unusable


@dataclass
class Relocation:
    offset: int
    kind: int
    target: str
    addend: int
    symbol_index: int
    target_external: bool
    target_procedure: bool = False


@dataclass
class Function:
    name: str
    section: int
    offset: int
    external: bool
    code: bytes = b''
    relocations: list[Relocation] = field(default_factory=list)
    basis: str = ''
    error: str = ''


@dataclass
class _Symbol:
    name: str
    value: int
    section: int
    type: int
    storage: int
    aux: bytes
    index: int

    @property
    def function(self):
        return self.type >> 4 == 2 and self.section > 0

    @property
    def external(self):
        return self.storage == 2 and (self.section > 0 or
                                     self.section == 0 and self.value == 0 and not self.aux)


def _require(ok, message):
    if not ok:
        raise Unusable('COFF: '+message)


def _line_function(data, entries, pointer, count):
    """Recognize one complete function and its MSVC line-number records.

    The first line record identifies a symbol. Subsequent records carry
    section offsets. The debug markers corroborate the auxiliary size only.
    """
    _require(len(entries) == 4, 'unsupported line-number group')
    fn, begin, lines, end = entries
    _require(fn.function and fn.external and len(fn.aux) == 18 and
             [(s.name, s.index-fn.index, len(s.aux)) for s in entries[1:]] ==
             [('.bf', 2, 18), ('.lf', 4, 0), ('.ef', 5, 18)] and
             all(s.storage == 101 and s.type == 0 for s in entries[1:]),
             'unsupported line-number symbols')
    tag, length, table, following, reserved = struct.unpack('<IIIIH', fn.aux)
    _require((tag, table, following, reserved) == (begin.index, pointer, 0, 0)
             and begin.value == fn.value and lines.value == count and end.value == fn.value+length
             and all(s.aux[:4]+s.aux[6:] == bytes(16) for s in (begin, end)),
             'inconsistent function debug records')
    _require(struct.unpack_from('<IH', data, pointer) == (fn.index, 0), 'wrong line-number owner')
    for i in range(1, count):
        address, line = struct.unpack_from('<IH', data, pointer+6*i)
        _require(line and fn.value <= address < end.value, 'line record outside function')
    return fn


class COFF:
    @classmethod
    def read(cls, path):
        with Path(path).open('rb') as stream:
            return cls(stream.read(MAX_FILE+1))

    def __init__(self, data):
        _require(isinstance(data, bytes) and 20 <= len(data) <= MAX_FILE, 'invalid object size')
        self.data = data
        machine, count, _, symoff, nsym, optional, flags = struct.unpack_from('<HHIIIHH', data)
        _require(machine == 0x14c and not optional and not flags & ~0x104,
                 'expected a standard i386 relocatable object')
        header = 20+40*count
        strings = symoff+18*nsym
        _require(0 < count <= 32767 and 0 < nsym <= MAX_SYMBOLS and
                 header <= symoff and strings+4 <= len(data), 'invalid section or symbol table')
        length, = struct.unpack_from('<I', data, strings)
        _require(length >= 4 and strings+length == len(data), 'invalid string table extent')
        names, pool = {}, 0

        def name(raw, section=False):
            nonlocal pool
            if section and raw.startswith(b'/'):
                digits = raw[1:].rstrip(b'\0')
                _require(digits.isdigit(), 'invalid long section name')
                offset = int(digits)
            elif not section and raw[:4] == bytes(4):
                offset, = struct.unpack_from('<I', raw, 4)
            else:
                return raw.split(b'\0', 1)[0].decode('latin1')
            if offset not in names:
                _require(4 <= offset < length, 'invalid name offset')
                start = strings+offset
                end = data.find(b'\0', start, start+65537)
                _require(end > start, 'empty or unterminated name')
                pool += end-start
                _require(pool <= 16*1024*1024, 'name pool exceeds bound')
                names[offset] = data[start:end].decode('latin1')
            return names[offset]

        sections, ranges = {}, [(0, header), (symoff, len(data))]
        total = total_lines = 0
        for number in range(1, count+1):
            raw, virtual, address, size, start, rel, lines, nrel, nline, attr = struct.unpack_from(
                '<8s6I2HI', data, 20+(number-1)*40)
            _require(not (virtual or address or attr & 0x01000000),
                     'unsupported section address or relocation overflow')
            _require(bool(lines) == bool(nline) and not (nline and flags & 4), 'invalid line-number table')
            if nline:
                total_lines += nline
                _require(total_lines <= MAX_SYMBOLS, 'too many line numbers')
                ranges.append((lines, lines+6*nline))
            if size and start:
                ranges.append((start, start+size))
            elif size:
                _require(attr & 0x80 and not attr & 0x20000020 and not nrel, 'missing section bytes')
            if nrel:
                total += nrel
                _require(total <= MAX_RELOCATIONS, 'too many relocations')
                ranges.append((rel, rel+10*nrel))
            sections[number] = (name(raw, True), size, start, rel, nrel, lines, nline, attr)
        end = 0
        for left, right in sorted(ranges):
            _require(end <= left and right <= len(data), 'overlapping or truncated object records')
            end = right

        symbols, groups = {}, defaultdict(list)
        index = 0
        while index < nsym:
            pos = symoff+18*index
            raw, value, number, typ, storage, naux = struct.unpack_from('<8sIhHBB', data, pos)
            _require(-2 <= number <= count and index+naux < nsym, 'invalid symbol or auxiliary extent')
            sym = _Symbol(name(raw), value, number, typ, storage, data[pos+18:pos+18*(naux+1)], index)
            symbols[index] = sym
            if number > 0:
                _require(value <= sections[number][1] or (storage == 101 and sym.name == '.lf'),
                         'symbol outside section')
                groups[number].append(sym)
            index += naux+1
        counts = Counter(s.name for s in symbols.values())
        self.functions = {}
        for number, (label, size, start, rel, nrel, lineptr, nline, attr) in sections.items():
            fields, problem = [], ''
            for i in range(nrel):
                offset, index, kind = struct.unpack_from('<IIH', data, rel+10*i)
                _require(index in symbols and offset < size, 'invalid relocation target or offset')
                if kind not in (6, 7, 20):  # DIR32, DIR32NB, REL32
                    problem = 'unsupported relocation kind'
                    continue
                _require(offset+4 <= size, 'relocation outside section')
                fields.append((offset, index, kind))
            fields.sort()
            if any(b[0] < a[0]+4 for a, b in zip(fields, fields[1:])):
                problem = 'overlapping relocation fields'
            records, entries = [], []
            for s in groups[number]:
                if s.storage == 3 and s.type == 0 and s.value == 0 and s.name == label and len(s.aux) == 18:
                    records.append(s)
                else:
                    entries.append(s)
            if nline:
                entries = [_line_function(data, entries, lineptr, nline)]
            entries.sort(key=lambda s: s.value)
            functions = [s for s in entries if s.function]
            if not functions:
                continue
            if attr & 0x20000020 != 0x20000020 or attr & 0x8c0 or not size:
                problem = 'expected executable code section'
            if len(records) > 1:
                problem = 'ambiguous section definition'
            if records:
                length, relocations, lines, _, parent, selection, reserved, high = struct.unpack(
                    '<IHHIhBBH', records[0].aux)
                if ((length, relocations, lines) != (size, nrel, nline) or reserved or high
                        or parent not in (0, number) or selection not in ((1, 2) if attr & 0x1000 else (0,))):
                    problem = 'unsupported or inconsistent section definition'
            elif attr & 0x1000:
                problem = 'missing COMDAT section definition'
            # Without individual extents one more definition (even a local
            # label) makes whole-section ownership unsafe.
            isolated = bool(attr & 0x1000 and len(entries) == 1 and entries[0].value == 0)
            previous, sizes = 0, {}
            for sym in entries:
                if not sym.function or sym.storage not in (2, 3) or not sym.name:
                    problem = 'ambiguous code section member'
                    break
                if sym.aux:
                    if (len(sym.aux) != 18 or not sym.external or
                            not nline and sym.aux[:4]+sym.aux[8:] != bytes(14)):
                        problem = 'unsupported function auxiliary record'
                        break
                    length, = struct.unpack_from('<I', sym.aux, 4)
                elif isolated:
                    length = size
                else:
                    problem = 'no unambiguous function size'
                    break
                if not length or sym.value < previous or sym.value+length > size:
                    problem = 'empty, aliased, overlapping or invalid function extent'
                    break
                previous = sym.value+length
                sizes[sym.value] = length
            for sym in functions:
                fn = Function(sym.name, number, sym.value, sym.external)
                self.functions.setdefault(fn.name, []).append(fn)
                if problem or counts[sym.name] != 1:
                    fn.error = problem or 'ambiguous function name'
                    continue
                fn.basis = 'auxiliary TotalSize' if sym.aux else 'isolated COMDAT'
                lo, hi = sym.value, sym.value+sizes[sym.value]
                fn.code = data[start+lo:start+hi]
                first = bisect_left(fields, (lo,))
                last = bisect_left(fields, (hi,))
                if ((first and fields[first-1][0]+4 > lo) or
                        (last and fields[last-1][0]+4 > hi)):
                    fn.error = 'relocation crosses function boundary'
                    continue
                for offset, target, kind in fields[first:last]:
                    dest = symbols[target]
                    external = dest.external
                    if not dest.name or counts[dest.name] != 1 or dest.storage not in (2, 3):
                        fn.error = 'ambiguous or unsupported relocation target'
                        external = False
                    if external and dest.section > 0:
                        _, extent, _, _, _, _, _, flags = sections[dest.section]
                        if (dest.value >= extent or flags & 0x800 or
                                dest.function and flags & 0x20000020 != 0x20000020 or
                                dest.aux and (not dest.function or len(dest.aux) != 18)):
                            fn.error = 'invalid external relocation target'
                            external = False
                    addend, = struct.unpack_from('<I', data, start+offset)
                    fn.relocations.append(Relocation(offset-lo, kind, dest.name, addend, target, external))

        # A public data definition cannot stand in for a procedure of the
        # same name. Check defined targets after parsing every section so an
        # alias, unsupported extent or duplicate cannot depend on file order.
        # An undefined external can be untyped. Its actual identity still
        # requires independent evidence from the linked image.
        procedures = {name for name, defs in self.functions.items()
                      if len(defs) == 1 and defs[0].external and not defs[0].error}
        for definitions in self.functions.values():
            for fn in definitions:
                for relocation in fn.relocations:
                    dest = symbols[relocation.symbol_index]
                    relocation.target_procedure = relocation.target_external and (
                        dest.type in (0, 0x20) if dest.section == 0 else dest.name in procedures)
