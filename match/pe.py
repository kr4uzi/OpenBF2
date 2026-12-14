"""Read linked i386 PE32 metadata and file-backed ranges without loading the image."""
from bisect import bisect_right
from pathlib import Path
import struct

from .elf import MAX_FILE, Unusable


MAX_ENTRIES = 65536
MAX_NAME = 65536
CODE = 0x20000020  # IMAGE_SCN_MEM_EXECUTE and IMAGE_SCN_CNT_CODE


def require(test, reason):
    if not test:
        raise Unusable('PE: '+reason)


def disjoint(intervals):
    end = 0
    for start, stop in sorted(intervals):
        require(end <= start < stop, 'overlapping or empty ranges')
        end = stop


class PE:
    @classmethod
    def read(cls, path):
        with Path(path).open('rb') as stream:
            return cls(stream.read(MAX_FILE+1))

    def _unpack(self, fmt, offset):
        require(0 <= offset <= len(self.data)-struct.calcsize('<'+fmt), 'truncated structure')
        return struct.unpack_from('<'+fmt, self.data, offset)

    def __init__(self, data):
        require(len(data) <= MAX_FILE and data[:2] == b'MZ', 'expected a bounded DOS header')
        self.data = bytes(data)
        pe, = self._unpack('I', 60)
        require(pe >= 64 and data[pe:pe+4] == b'PE\0\0', 'invalid signature')
        machine, count, _, _, _, length, flags = self._unpack('HHIIIHH', pe+4)
        opt = pe+24
        require(machine == 0x14c and flags & 2 and 1 <= count <= 96 and
                length >= 96 and self._unpack('H', opt)[0] == 0x10b, 'expected an i386 PE32 image')
        self.entry, = self._unpack('I', opt+16)
        self.base, = self._unpack('I', opt+28)
        image_size, headers = self._unpack('II', opt+56)
        require(self.base+image_size <= 1 << 32, 'image address overflow')
        directories, = self._unpack('I', opt+92)
        require(opt+length+40*count <= headers <= len(data), 'invalid header size')
        require(directories <= min(16, (length-96)//8), 'directory table exceeds optional header')
        self._directories = [self._unpack('II', opt+96+i*8) for i in range(directories)]

        memory, raw, backed = [], [], []
        for index in range(count):
            size, rva, n, offset, attrs = self._unpack('8xIIII12xI', opt+length+40*index)
            end = rva+max(n, size)
            if n or size:
                require(headers <= rva and end+self.base <= 1 << 32 and
                        (not image_size or end <= image_size), 'invalid section extent')
                memory.append((rva, end))
            if n:
                require(headers <= offset and offset+n <= len(data), 'invalid raw section extent')
                raw.append((offset, offset+n))
            # Neither virtual zero fill nor raw file alignment supplies code.
            backed.append((rva, min(size, n), offset, attrs & CODE == CODE))
        disjoint(memory)
        disjoint(raw)
        self.section_rvas = tuple(rva for rva, *_ in backed)
        self.section_sizes = tuple(size for _, size, *_ in backed)
        self._sections = sorted(s for s in backed if s[1])
        self._starts = [s[0] for s in self._sections]
        self.code = [(rva, self.data[offset:offset+size])
                     for rva, size, offset, code in self._sections if code]
        if self.entry:
            self.read_range(self.entry, 1, executable=True)
        self._name_bytes = 0
        self._tables, self._strings = [], []
        self.imports, self.exports = {}, {}
        self._imports()
        self._exports()
        self.codeview = self._codeview()
        disjoint(self._tables)
        # Shared strings and suffixes are permitted, but metadata bytes may
        # never double as an import or export name.
        tables = sorted(self._tables)
        starts = [start for start, end in tables]
        for start, end in self._strings:
            i = bisect_right(starts, end-1)-1
            require(i < 0 or tables[i][1] <= start, 'name overlaps a table')

    def _location(self, rva, size, executable=False):
        require(type(rva) is int and type(size) is int and size > 0, 'invalid range')
        i = bisect_right(self._starts, rva)-1
        require(i >= 0, 'unmapped range')
        start, extent, offset, code = self._sections[i]
        require(rva+size <= start+extent, 'range outside a single file-backed section')
        require(not executable or code, 'range outside executable code')
        return offset+rva-start, offset+extent

    def read_range(self, rva, size, *, executable=False):
        offset, _ = self._location(rva, size, executable)
        return self.data[offset:offset+size]

    def _table(self, rva, size):
        offset, _ = self._location(rva, size)
        self._tables.append((rva, rva+size))
        return offset

    def _directory(self, index):
        if index >= len(self._directories):
            return 0, 0
        rva, size = self._directories[index]
        if rva or size:
            self._location(rva, size)
        return rva, size

    def _name(self, rva, *, hint=0, limit=None):
        offset, end = self._location(rva, hint+1)
        offset += hint
        if limit is not None:
            end = min(end, offset+limit)
        stop = self.data.find(b'\0', offset, min(offset+MAX_NAME+1, end))
        require(stop > offset, 'empty or unterminated name')
        self._strings.append((rva, rva+hint+stop-offset+1))
        self._name_bytes += stop-offset
        require(self._name_bytes <= 16*1024*1024, 'excessive name data')
        name = self.data[offset:stop]
        require(name.isascii() and all(32 <= ch <= 126 for ch in name), 'invalid name')
        return name.decode('ascii')

    def _imports(self):
        start, size = self._directory(1)
        if not start:
            return
        iat, span = self._directory(12)
        require(size <= 4096*20, 'import directory too large')
        offset = self._table(start, size)
        remaining = MAX_ENTRIES
        for pos in range(0, size-19, 20):
            fields = self._unpack('5I', offset+pos)
            if not any(fields):
                return
            lookup, stamp, _, dll, slots = fields
            require(slots and not ((lookup | slots) & 3), 'invalid import tables')
            require(not stamp or lookup and lookup != slots, 'bound imports without lookup table')
            library = self._name(dll)
            lookup = lookup or slots
            step = 0
            while True:
                remaining -= 1
                require(remaining >= 0, 'too many import records')
                cell = slots+step
                if iat:
                    require(iat <= cell and cell+4 <= iat+span, 'import outside IAT directory')
                target = int.from_bytes(self.read_range(lookup+step, 4), 'little')
                value = int.from_bytes(self.read_range(cell, 4), 'little')
                require(value == target or (stamp and value and target), 'inconsistent import slot')
                step += 4
                if not target:
                    break
                if target & 0x80000000:
                    require(not target & 0x7fff0000, 'invalid ordinal import')
                    continue
                self.imports[cell] = (library, self._name(target, hint=2))
            for table in {lookup, slots}:
                self._table(table, step)
        raise Unusable('PE: unterminated import directory')

    def _exports(self):
        start, size = self._directory(0)
        if not start:
            return
        require(size >= 40, 'short export directory')
        functions, names, addresses, pointers, ordinals = self._unpack('20x5I', self._table(start, 40))
        require(max(functions, names) <= MAX_ENTRIES, 'too many exports')
        if not names:
            return
        targets = self._table(addresses, functions*4)
        labels = self._table(pointers, names*4)
        indices = self._table(ordinals, names*2)
        seen = set()
        for i in range(names):
            index, = self._unpack('H', indices+2*i)
            require(index < functions, 'invalid export ordinal')
            symbol = self._name(self._unpack('I', labels+4*i)[0])
            require(symbol not in seen, 'duplicate export name')
            seen.add(symbol)
            target, = self._unpack('I', targets+4*index)
            if start <= target < start+size:
                self._name(target, limit=start+size-target)  # Forwarder, no local target.
            elif target:
                self._location(target, 1)
                self.exports[symbol] = target

    def _codeview(self):
        start, size = self._directory(6)
        if not start:
            return None
        require(size % 28 == 0 and size <= 28*4096, 'invalid debug directory')
        offset = self._table(start, size)
        identity = None
        for pos in range(0, size, 28):
            kind, length, rva, pointer = self._unpack('12x4I', offset+pos)
            if kind != 2:
                continue
            require(4 <= length <= MAX_NAME+25 and self._table(rva, length) == pointer,
                    'invalid CodeView extent')
            if self.data[pointer:pointer+4] != b'RSDS':
                continue
            require(identity is None and length >= 26 and
                    self.data.find(b'\0', pointer+24, pointer+length) == pointer+length-1,
                    'ambiguous or malformed RSDS record')
            identity = self._unpack('16sI', pointer+4)
            require(identity[1] > 0, 'invalid RSDS age')
        return identity
