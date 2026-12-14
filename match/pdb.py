"""Resolve decorated i386 names to unique, bounded procedures in a linked MSF 7 PDB."""
from bisect import bisect_right
from collections import Counter
import struct

from .elf import MAX_FILE, MAX_SYMBOLS, Unusable

MAGIC = b'Microsoft C/C++ MSF 7.00\r\n\x1aDS\0\0\0'
NIL = 0xffff


def _check(ok, message):
    if not ok:
        raise Unusable('PDB: '+message)


def _streams(data):
    _check(isinstance(data, bytes) and 56 <= len(data) <= MAX_FILE and data.startswith(MAGIC),
           'expected a bounded MSF 7 database')
    page, free, count, length, reserved, index = struct.unpack_from('<6I', data, 32)
    _check(512 <= page <= 65536 and not page & (page-1) and count*page == len(data)
           and not reserved and free in (1, 2) and 3 <= index < count
           and index % page not in (1, 2), 'invalid superblock')
    used = {0, index}
    for first in (1, 2):
        used.update(range(first, count, page))

    def collect(table, pos, limit, size):
        blocks = (size+page-1)//page
        _check(pos+4*blocks <= limit and size <= len(data), 'invalid block list')
        indices = struct.unpack_from(f'<{blocks}I', table, pos)
        for block in indices:
            _check(block < count and block not in used, 'overlapping or invalid blocks')
            used.add(block)
        return b''.join(data[i*page:(i+1)*page] for i in indices)[:size], pos+4*blocks

    directory, _ = collect(data, index*page, (index+1)*page, length)
    _check(length >= 4, 'missing directory')
    n, = struct.unpack_from('<I', directory)
    pos = 4+4*n
    _check(4 <= n <= 65536 and pos <= length, 'bad stream count')
    streams = {}
    for number, size in enumerate(struct.unpack_from(f'<{n}I', directory, 4)):
        if size != 0xffffffff:
            streams[number], pos = collect(directory, pos, length, size)
    _check(pos == length, 'trailing directory entries')
    return streams


def _records(data, pos, end):
    while pos < end:
        _check(pos+4 <= end, 'truncated symbol header')
        length, kind = struct.unpack_from('<HH', data, pos)
        stop = pos+2+length
        _check(length >= 2 and stop <= end, 'truncated symbol')
        yield kind, data[pos+4:stop], stop
        pos = stop


def _name_end(data, pos):
    last = data.find(b'\0', pos, pos+65537)
    _check(last >= pos, 'unterminated name')
    return last


def procedures(pe, data):
    """Join public symbols to global procedures by section and offset, never by spelling alone."""
    _check(pe.codeview is not None, 'image has no RSDS identity')
    streams = _streams(data)
    info, dbi = streams.get(1, b''), streams.get(3, b'')
    _check(len(info) >= 28 and len(dbi) >= 64, 'missing identity or DBI header')
    version, _, age = struct.unpack_from('<3I', info)
    _check(version in (20000404, 20030901, 20091201, 20140508) and age and any(info[12:28])
           and (info[12:28], age) == pe.codeview, 'GUID or age does not match the image')
    _check(struct.unpack_from('<iII', dbi) == (-1, 19990903, age), 'unsupported DBI header or age')
    flags, machine = struct.unpack_from('<HH', dbi, 56)
    _check(machine == 0x14c and not flags & 3, 'expected non-incremental i386 debug information')
    symbols, = struct.unpack_from('<H', dbi, 20)
    modules, contrib, sections, files, types, _, debug, ec = struct.unpack_from('<8I', dbi, 24)
    _check(64+modules+contrib+sections+files+types+ec+debug == len(dbi) and debug % 2 == 0
           and debug <= 22, 'invalid DBI substreams')
    optional = struct.unpack_from(f'<{debug//2}H', dbi, len(dbi)-debug)
    _check(all(i == NIL for i in optional[3:5]), 'OMAP is unsupported')
    if len(optional) > 5 and optional[5] != NIL:
        headers = streams.get(optional[5], b'')
        _check(len(headers) == 40*len(pe.section_rvas), 'section count does not match image')
        for i, rva in enumerate(pe.section_rvas):
            size, start, raw = struct.unpack_from('<III', headers, i*40+8)
            _check(start == rva and min(size, raw) == pe.section_sizes[i],
                   'section mapping does not match image')

    def address(section, offset, size):
        _check(1 <= section <= len(pe.section_rvas) and size > 0
               and offset+size <= pe.section_sizes[section-1], 'invalid procedure range')
        rva = pe.section_rvas[section-1]+offset
        pe.read_range(rva, 1, executable=True)
        return rva

    _check(4 <= symbols < NIL and symbols in streams, 'missing public symbol records')
    public, names, addresses = {}, Counter(), Counter()
    records = streams[symbols]
    for kind, body, _ in _records(records, 0, len(records)):
        if kind != 0x110e:  # S_PUB32
            continue
        _check(len(body) >= 12, 'short public record')
        attr, offset, section = struct.unpack_from('<IIH', body)
        name = body[10:_name_end(body, 10)].decode('latin1')
        _check(name and len(names) < MAX_SYMBOLS, 'invalid public name or count')
        names[name] += 1
        if attr & 3:
            rva = address(section, offset, 1)
            addresses[rva] += 1
            if attr & 2:
                public[rva] = name
        elif 1 <= section <= len(pe.section_rvas) and offset < pe.section_sizes[section-1]:
            # An untyped public at the same location is still an alias.
            addresses[pe.section_rvas[section-1]+offset] += 1

    procs, seen = [], {symbols}
    module_data = dbi[64:64+modules]
    pos = 0
    while pos < modules:
        _check(pos+64 <= modules, 'truncated module')
        index, size = struct.unpack_from('<HI', module_data, pos+34)
        first = _name_end(module_data, pos+64)
        pos = (_name_end(module_data, first+1)+4) & ~3
        _check(pos <= modules, 'invalid module alignment')
        if not size:
            continue
        _check(4 <= index < NIL and index in streams and index not in seen, 'invalid module stream')
        seen.add(index)
        module = streams[index]
        _check(4 <= size <= len(module) and module[:4] == b'\x04\0\0\0', 'unsupported module symbols')
        ends = set()
        for kind, body, stop in _records(module, 4, size):
            if kind == 6:  # S_END
                ends.discard(stop-4)
            if kind not in (0x110f, 0x1110):  # S_LPROC32, S_GPROC32
                continue
            _check(len(body) >= 36 and len(procs) < MAX_SYMBOLS, 'invalid procedure record or count')
            last, length, offset, section = struct.unpack_from('<4xI4xI12xIH', body)
            _check(stop <= last < size and last not in ends, 'invalid procedure end')
            ends.add(last)
            _name_end(body, 35)
            rva = address(section, offset, length)
            procs.append((rva, rva+length, kind))
        _check(not ends, 'missing procedure end')

    # Exclude every member of an overlap, including nested ranges, aliases
    # and local procedures. An additional public entry inside a body also
    # invalidates its extent.
    result = {}
    procs.sort()
    starts = sorted(addresses)
    high = 0
    for i, (rva, end, kind) in enumerate(procs):
        name = public.get(rva)
        next_public = bisect_right(starts, rva)
        if (kind == 0x1110 and name and names[name] == addresses[rva] == 1 and high <= rva
                and (i+1 == len(procs) or procs[i+1][0] >= end)
                and (next_public == len(starts) or starts[next_public] >= end)):
            result[name] = (rva, end-rva)
        high = max(high, end)
    return result
