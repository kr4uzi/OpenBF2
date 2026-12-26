"""Bounded ELF32 reader for the independent match judge. Inputs are never executed."""
from bisect import bisect_left, bisect_right
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
import struct

MAX_FILE = 256 * 1024 * 1024
MAX_SYMBOLS = 1000000
MAX_RELOCATIONS = 1000000


class Unusable(ValueError):
    pass


@dataclass
class Section:
    name: str
    kind: int
    flags: int
    address: int
    offset: int
    size: int
    link: int
    info: int
    alignment: int
    entry: int


class _Tracked:
    """Counts every field of a symbol or relocation which is assigned again after the object was made. The tables
    of every image (ELF.lookup, ELF.relocations_at) are built again after such a change."""
    changes = 0

    def __setattr__(self, name, value):
        if name in self.__dict__:
            _Tracked.changes += 1
        object.__setattr__(self, name, value)


@dataclass
class Symbol(_Tracked):
    name: str
    value: int
    size: int
    binding: int
    kind: int
    section: int
    table: int
    index: int
    file: str = ''
    scope: tuple[int, int] | None = None
    visibility: int = 0


@dataclass
class Relocation(_Tracked):
    offset: int
    kind: int
    symbol: Symbol


def version_hash(name):
    """The SysV hash stored in Elf32_Vernaux.vna_hash."""
    value = 0
    for byte in name.encode('ascii'):
        value = (value << 4) + byte
        value = (value ^ ((value & 0xf0000000) >> 24)) & 0xfffffff
    return value


class ELF:
    def take(self, offset, size):
        if offset < 0 or size < 0 or offset > len(self.data) or size > len(self.data)-offset:
            raise Unusable('ELF: truncated or overflowing range')
        return self.data[offset:offset+size]

    def unpack(self, fmt, offset):
        return struct.unpack('<'+fmt, self.take(offset, struct.calcsize('<'+fmt)))

    def string(self, blob, offset):
        if not 0 <= offset < len(blob):
            raise Unusable('ELF: string offset outside table')
        end = blob.find(b'\0', offset, offset+65537)
        if end < 0:
            raise Unusable('ELF: unterminated or oversized name')
        key = (blob, offset)
        if key not in self.names:
            self.name_bytes += end-offset
            if self.name_bytes > 16*1024*1024:
                raise Unusable('ELF: name pool exceeds bound')
            self.names[key] = blob[offset:end].decode('utf-8', 'backslashreplace')
        return self.names[key]

    def __init__(self, data):
        if len(data) > MAX_FILE:
            raise Unusable('ELF: file exceeds size bound')
        self.data = data
        self.names, self.name_bytes = {}, 0
        ident = self.take(0, 16)
        if ident[:7] != b'\x7fELF\x01\x01\x01':
            raise Unusable('ELF: requires little-endian ELF32 version 1')
        h = self.unpack('HHIIIIIHHHHHH', 16)
        self.kind = h[0]
        if h[1] != 3 or h[2] != 1 or h[7] != 52:
            raise Unusable('ELF: requires ia-32 with a valid header')
        if h[4] or h[9]:
            if h[8] < 32:
                raise Unusable('ELF: invalid program-header stride')
            self.take(h[4], h[8]*h[9])
        self.tls_address = None
        for n in range(h[9]):
            segment = self.unpack('8I', h[4]+n*h[8])
            if segment[0] == 7:  # PT_TLS: STT_TLS values are offsets from p_vaddr.
                if self.tls_address is not None:
                    raise Unusable('ELF: multiple thread-local segments')
                self.tls_address = segment[2]
        if not h[5] or h[10] != 40:
            raise Unusable('ELF: missing or invalid section table')
        zero = self.unpack('10I', h[5])
        count = h[11] or zero[5]
        names = zero[6] if h[12] == 0xffff else h[12]
        if not 1 <= count <= 65536 or not 0 < names < count:
            raise Unusable('ELF: section count or names index outside bound')
        self.take(h[5], count*40)
        raw = [self.unpack('10I', h[5]+i*40) for i in range(count)]
        strings = self.take(raw[names][4], raw[names][5])
        if raw[names][1] != 3:
            raise Unusable('ELF: section names require string table')
        self.sections = [Section(self.string(strings, r[0]), *r[1:]) for r in raw]
        for s in self.sections:
            if s.address+s.size > 0x100000000 or s.alignment and s.alignment & (s.alignment-1):
                raise Unusable('ELF: overflowing section or invalid alignment')
            if s.kind != 8:
                self.take(s.offset, s.size)
            if s.flags & 16 and (not s.entry or s.size % s.entry):
                raise Unusable('ELF: invalid mergeable entry size')
        self.tables, self.symbols = {}, []
        for ti, s in enumerate(self.sections):
            if s.kind not in (2, 11):
                continue
            if s.entry != 16 or s.size % 16 or s.size//16+len(self.symbols) > MAX_SYMBOLS:
                raise Unusable('ELF: invalid or excessive symbol table')
            st = self.section(s.link)
            if st.kind != 3:
                raise Unusable('ELF: symbol names require string table')
            strings = self.take(st.offset, st.size)
            table, file, scope = [], '', None
            for n in range(s.size//16):
                name, value, size, info, other, sec = self.unpack('IIIBBH', s.offset+n*16)
                if sec == 0xffff or sec < 0xff00 and sec >= count:
                    raise Unusable('ELF: invalid symbol section')
                if value+size > 0x100000000:
                    raise Unusable('ELF: overflowing symbol range')
                name = self.string(strings, name)
                if info & 15 == 4:
                    file = name
                    scope = (ti, n)
                if info >> 4:
                    file = ''
                    scope = None
                sym = Symbol(name, value, size, info >> 4, info & 15, sec, ti, n, file, scope, other & 3)
                table.append(sym)
            if s.info > len(table):
                raise Unusable('ELF: symbol local count outside table')
            self.tables[ti] = table
            self.symbols.extend(table)
        self.symtab = [sym for sym in self.symbols if self.sections[sym.table].kind == 2]
        self.relocations, self.plt = {}, {}
        copies = []
        write_starts, write_ends = [], []
        total = 0
        for s in self.sections:
            if s.kind == 4:
                raise Unusable('ELF: RELA relocations unsupported for ia-32')
            if s.kind != 9:
                continue
            if s.entry != 8 or s.size % 8 or s.link not in self.tables:
                raise Unusable('ELF: invalid relocation table')
            total += s.size//8
            if total > MAX_RELOCATIONS:
                raise Unusable('ELF: relocation count exceeds bound')
            if self.kind == 1:
                target = self.section(s.info)
                if not s.info:
                    raise Unusable('ELF: relocation target section missing')
            table = self.tables[s.link]
            for n in range(s.size//8):
                offset, info = self.unpack('II', s.offset+n*8)
                if info >> 8 >= len(table):
                    raise Unusable('ELF: relocation symbol outside table')
                rel = Relocation(offset, info & 255, table[info >> 8])
                if self.kind == 2:
                    width = (rel.symbol.size or 4) if rel.kind == 5 else 4
                    write_starts.append(offset)
                    write_ends.append(offset+width)
                    if rel.kind == 5:
                        copies.append((s, n, rel))
                if self.kind == 1:
                    if offset+4 > target.size:
                        raise Unusable('ELF: relocation field outside section')
                    self.relocations.setdefault(s.info, []).append(rel)
                elif s.name == '.rel.plt':
                    plt = [p for p in self.sections if p.name == '.plt']
                    # SysV i386 PLT: one 16-byte resolver entry then 16-byte slots.
                    if (self.sections[s.link].kind != 11 or len(plt) != 1 or
                            rel.kind != 7 or (n+2)*16 > plt[0].size):
                        raise Unusable('ELF: unsupported PLT layout')
                    if rel.symbol.binding not in (1, 2):
                        raise Unusable('ELF: PLT symbol binding must be global or weak')
                    self.plt[plt[0].address+(n+1)*16] = rel.symbol.name
        for rels in self.relocations.values():
            rels.sort(key=lambda r: r.offset)
            if any(a.offset+4 > b.offset for a, b in zip(rels, rels[1:])):
                raise Unusable('ELF: overlapping relocation fields')
        write_starts.sort()
        write_ends.sort()
        self._write_starts, self._write_ends = write_starts, write_ends
        self.copy_objects = {}
        if 0 < len(copies) <= 4096:
            # Invalid or unfamiliar dynamic metadata cannot establish a copy.
            # Other functions can still be judged using ordinary symbol rules.
            try:
                self.copy_objects = self._copy_objects(copies, write_starts, write_ends)
            except Unusable:
                pass
        self.functions = {}
        for sym in self.symtab:
            if sym.kind == 2 and sym.section:
                self.functions.setdefault(sym.name, []).append(sym)
        for sym in self.symbols:
            if sym.kind in (1, 2, 3) and 0 < sym.section < len(self.sections):
                sec = self.section(sym.section)
                offset = sym.value-(sec.address if self.kind != 1 else 0)
                if offset < 0 or offset+sym.size > sec.size:
                    raise Unusable('ELF: symbol range outside section')
        for s in self.sections:
            if s.kind == 17:
                if s.entry != 4 or s.size < 4 or s.size % 4 or s.link not in self.tables or s.info >= len(self.tables[s.link]):
                    raise Unusable('ELF: invalid COMDAT group')
                words = self.unpack(str(s.size//4)+'I', s.offset)
                if any(not 0 < idx < count for idx in words[1:]):
                    raise Unusable('ELF: COMDAT member outside section table')

    def relocated(self, address, size):
        """Does any executable relocation write into this linked range?"""
        return bisect_left(self._write_starts, address+size) > bisect_right(self._write_ends, address)

    def _copy_objects(self, copies, write_starts, write_ends):
        """Only the classic i386 ET_EXEC, REL and GNU version-need layout."""
        def unique(starts, ends, address, size):
            # Count all intervals intersecting [address, address+size), including
            # earlier copies that extend into this range and partial overlaps.
            return bisect_left(starts, address+size)-bisect_right(ends, address) == 1

        def one(name, kind):
            found = [s for s in self.sections if s.name == name or s.kind == kind]
            if len(found) != 1 or found[0].name != name or found[0].kind != kind or not found[0].flags & 2:
                raise Unusable('ELF: missing or ambiguous '+name)
            return found[0]

        dyn = one('.dynsym', 11)
        vers = one('.gnu.version', 0x6fffffff)
        need = one('.gnu.version_r', 0x6ffffffe)
        dynamic = one('.dynamic', 6)
        strings = self.section(dyn.link)
        rels = [s for s in self.sections if s.name == '.rel.dyn']
        if (strings.name != '.dynstr' or not strings.flags & 2 or len(rels) != 1 or
                rels[0].kind != 9 or not rels[0].flags & 2 or self.section(rels[0].link) is not dyn or
                self.section(vers.link) is not dyn or vers.entry != 2 or vers.size != dyn.size//8 or
                need.link != dyn.link or dynamic.link != dyn.link or dynamic.entry != 8 or
                dynamic.size % 8 or dynamic.size > 65536 or
                sum(s.kind == 2 for s in self.sections) != 1):
            return {}
        allocated = [s for s in self.sections if s.flags & 2 and s.size]
        starts = sorted(s.address for s in allocated)
        ends = sorted(s.address+s.size for s in allocated)
        for table in (dyn, strings, vers, need, rels[0], dynamic):
            if not table.address or not table.size or not unique(starts, ends, table.address, table.size):
                return {}
        pool = self.take(strings.offset, strings.size)
        # DT_STRTAB, SYMTAB, STRSZ, SYMENT, REL, RELSZ, RELENT, VERSYM, VERNEED, VERNEEDNUM.
        required = {5: strings.address, 6: dyn.address, 10: strings.size, 11: 16,
                    17: rels[0].address, 18: rels[0].size, 19: 8,
                    0x6ffffff0: vers.address, 0x6ffffffe: need.address, 0x6fffffff: need.info}
        tags, libraries = {}, set()
        for off in range(0, dynamic.size, 8):
            tag, value = self.unpack('II', dynamic.offset+off)
            if tag == 0:
                break
            if tag == 1:
                libraries.add(self.string(pool, value))
            if tag in required:
                if tag in tags:
                    return {}
                tags[tag] = value
        else:
            return {}
        if tags != required or not 0 < need.info < 0x8000:
            return {}
        # Accept packed, forward-only Elf32_Verneed/Vernaux chains.
        versions = {}
        pos = need.offset
        end = pos+need.size
        for i in range(need.info):
            if pos+16 > end:
                return {}
            revision, count, file, aux, following = self.unpack('HHIII', pos)
            library = self.string(pool, file)
            stride = 16*(count+1)
            if (revision != 1 or not count or not library or library not in libraries or
                    aux != 16 or pos+stride > end or following != (stride if i+1 < need.info else 0)):
                return {}
            for j in range(count):
                hashed, flags, index, text, step = self.unpack('IHHII', pos+16*(j+1))
                version = self.string(pool, text)
                if (not 1 < index < 0x8000 or index in versions or flags or not version or
                        not version.isascii() or '@' in version or hashed != version_hash(version) or
                        step != (16 if j+1 < count else 0)):
                    return {}
                versions[index] = (library, version)
            pos += stride
        if pos != end:
            return {}
        names = Counter(s.name for s in self.tables[vers.link])
        count = Counter(r.symbol.name for _, _, r in copies)
        static = {}
        for s in self.symtab:
            if s.name and s.binding in (1, 2):
                static[s.name] = s if s.name not in static else None
        objects = {}
        for section, number, rel in copies:
            sym = rel.symbol
            if (section is not rels[0] or not sym.name or '@' in sym.name or
                    sym.name in static or names[sym.name] != 1 or count[sym.name] != 1 or
                    sym.kind != 1 or sym.binding not in (1, 2) or sym.visibility or not sym.size or
                    sym.value != rel.offset or
                    not 0 < sym.section < len(self.sections)):
                continue
            target = self.section(sym.section)
            index, = self.unpack('H', vers.offset+2*sym.index)
            if (index not in versions or target.kind != 8 or target.flags != 3 or
                    not unique(starts, ends, sym.value, sym.size) or
                    not unique(write_starts, write_ends, sym.value, sym.size)):
                continue
            library, version = versions[index]
            original = static.get(sym.name+'@@'+version)
            if (not original or original.kind != 1 or original.visibility or
                    original.binding != sym.binding or original.section != sym.section or
                    original.value != sym.value or original.size != sym.size):
                continue
            objects[sym.name] = dict(kind='R_386_COPY', address=rel.offset, size=sym.size,
                section=sym.section, binding=sym.binding, relocation=number,
                dynsym=[sym.table, sym.index], symtab=[original.table, original.index],
                library=library, version=version, version_index=index, name=original.name)
        return objects

    @classmethod
    def read(cls, path):
        with Path(path).open('rb') as stream:
            data = stream.read(MAX_FILE+1)
        return cls(data)

    def lookup(self, build, *key):
        """build(self, *key), computed on first use and kept with this image.

        A table describes the symbol list as it was when the table was built. A copy of the image with
        another list (linker.symbol_basis), a list of another length, another number of sections or a symbol
        field assigned again gets tables of its own.
        """
        tables = self.__dict__.get('_tables')
        if (tables is None or tables[0] is not self.symtab or tables[1] != len(self.symtab)
                or tables[2] != len(self.sections) or tables[3] != _Tracked.changes):
            tables = self._tables = (self.symtab, len(self.symtab), len(self.sections), _Tracked.changes, {})
        found = tables[4]
        if (build, *key) not in found:
            found[(build, *key)] = build(self, *key)
        return found[(build, *key)]

    def section_symbols(self, section):
        """The symbols of .symtab whose section index is section, in table order."""
        return keyed(self.lookup(_section_symbols), section)

    def section_range(self, section, start, end):
        """Symbols of section_symbols(section) among which is every one that starts in start..end-1 or
        reaches into it from before, in value order (table order among equal values). A section with a
        thread-local symbol, whose value is an offset into its segment, comes whole in table order."""
        symbols = self.section_symbols(section)
        if not symbols:
            return symbols
        order = self.lookup(_by_value, section)
        if order is None:
            return symbols
        # A symbol which reaches into the range starts less than the largest size before it.
        ordered, values, widest = order
        return ordered[bisect_left(values, start-widest):bisect_left(values, end)]

    def relocations_at(self, section, start, end):
        """The relocations of section whose offset lies in start..end-1, in list order.

        The offsets are sorted once per relocation list; a replaced or longer list, or a list after a field was
        assigned again, is sorted again.
        """
        rels = self.relocations.get(section)
        if not rels:
            return []
        tables = self.__dict__.setdefault('_relocation_tables', {})
        table = tables.get(section)
        if table is None or table[0] is not rels or table[1] != len(rels) or table[2] != _Tracked.changes:
            order = sorted(range(len(rels)), key=lambda n: rels[n].offset)
            table = tables[section] = (rels, len(rels), _Tracked.changes, [rels[n].offset for n in order], order)
        _, _, _, offsets, order = table
        return [rels[n] for n in sorted(order[bisect_left(offsets, start):bisect_left(offsets, end)])]

    def section(self, index):
        if not 0 <= index < len(self.sections):
            raise Unusable('ELF: section index outside table')
        return self.sections[index]

    def bytes(self, section, offset, size):
        s = self.section(section)
        if offset < 0 or size < 0 or offset+size > s.size or s.kind == 8:
            raise Unusable('ELF: range outside file-backed section')
        return self.take(s.offset+offset, size)

    def at(self, address, size=1):
        found = [(i, address-s.address) for i, s in enumerate(self.sections)
                 if s.flags & 2 and s.address <= address and address+size <= s.address+s.size]
        if len(found) != 1:
            raise Unusable('ELF: target address has no unique allocated section')
        return found[0]

    def file_record(self, index):
        records = keyed(self.lookup(_file_records), index)
        if len(records) != 1:
            raise Unusable('file record index must identify one STT_FILE symbol in .symtab')
        return records[0]

    def function(self, name, *, file=None, binding=None, scope=None):
        found = self.functions.get(name, [])
        if not found:
            raise Unusable('function missing from .symtab')
        if binding is not None:
            found = [s for s in found if (s.binding == 0 if binding == 0 else s.binding in (1, 2))]
            if not found:
                raise Unusable('function symbol binding does not fit candidate')
        if scope is not None and (binding == 0 or len(found) > 1):
            found = [s for s in found if s.scope == scope]
            if not found:
                raise Unusable('function missing from candidate file scope')
        elif len(found) > 1 or binding == 0 and self.kind != 1:
            records = [s for s in self.symtab if s.kind == 4 and s.name == file]
            if not file or len(records) != 1:
                raise Unusable('function name requires a unique candidate file record in program')
            found = [s for s in found if s.file == file]
            if not found:
                raise Unusable('function missing from candidate file scope')
        if len({(s.section, s.value, s.size) for s in found}) != 1:
            raise Unusable('function name has multiple addresses or sizes in candidate file scope')
        f = found[0]
        s = self.section(f.section)
        if not f.size:
            raise Unusable('zero-size function')
        if not s.flags & 4 or s.kind == 8:
            raise Unusable('function outside code section')
        self.bytes(f.section, f.value if self.kind == 1 else f.value-s.address, f.size)
        return f


def keyed(table, key):
    """table.get(key, ()). A key which cannot be hashed, such as a list read from a report, equals no
    field of a symbol."""
    try:
        return table.get(key, ())
    except TypeError:
        return ()


def _group(symbols, key):
    groups = {}
    for s in symbols:
        groups.setdefault(key(s), []).append(s)
    return {k: tuple(v) for k, v in groups.items()}


def _file_records(image):
    return _group((s for s in image.symtab if s.kind == 4), lambda s: s.index)


def _section_symbols(image):
    return _group(image.symtab, lambda s: s.section)


def _by_value(image, section):
    """The symbols of a section sorted by value, their values and the largest size; None where a
    thread-local symbol is among them."""
    symbols = image.section_symbols(section)
    if any(s.kind == 6 for s in symbols):
        return None
    ordered = tuple(sorted(symbols, key=lambda s: s.value))
    return ordered, [s.value for s in ordered], max((s.size for s in ordered), default=0)
