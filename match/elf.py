"""Bounded ELF32 reader for the independent match judge. Inputs are never executed."""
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


@dataclass
class Symbol:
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
class Relocation:
    offset: int
    kind: int
    symbol: Symbol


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

    @classmethod
    def read(cls, path):
        with Path(path).open('rb') as stream:
            data = stream.read(MAX_FILE+1)
        return cls(data)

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
        records = [s for s in self.symtab if s.kind == 4 and s.index == index]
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
