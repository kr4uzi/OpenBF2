"""Bounded, standard-library ELF and PE metadata readers. Never executes inputs."""
from collections import Counter
from pathlib import Path
import hashlib
import struct
from .config import ReconError
from .util import atomic_json


class Reader:
    def __init__(self, data, endian='<'):
        self.data = data
        self.endian = endian

    def take(self, offset, size):
        if offset < 0 or size < 0 or offset + size > len(self.data):
            raise ReconError(f'binary: truncated or invalid range at {offset:#x}, size {size}')
        return self.data[offset:offset + size]

    def unpack(self, fmt, offset):
        return struct.unpack(self.endian + fmt, self.take(offset, struct.calcsize(self.endian + fmt)))

    def string(self, offset, end=None):
        if end is None:
            end = len(self.data)
        if offset < 0 or end < offset or end > len(self.data):
            raise ReconError(f'binary: invalid string offset {offset:#x}')
        stop = self.data.find(b'\0', offset, end)
        if stop < 0:
            raise ReconError(f'binary: unterminated string at {offset:#x}')
        return self.data[offset:stop].decode('utf-8', errors='backslashreplace')


def elf(data, units=False):
    r = Reader(data)
    bits = {1: 32, 2: 64}.get(data[4])
    if bits is None or data[5] not in (1, 2):
        raise ReconError('ELF: unsupported class or byte order')
    r.endian = '<' if data[5] == 1 else '>'
    header = r.unpack('HHIIIIIHHHHHH' if bits == 32 else 'HHIQQQIHHHHHH', 16)
    kind, machine = header[:2]
    shoff, shsize, shnum, names = header[5], header[10], header[11], header[12]
    fmt = 'IIIIIIIIII' if bits == 32 else 'IIQQQQIIQQ'
    size = struct.calcsize(r.endian + fmt)
    sections = []
    if shoff:
        if shsize < size:
            raise ReconError('ELF: section header entry too small')
        first = r.unpack(fmt, shoff)
        shnum = shnum or first[5]
        names = first[6] if names == 0xffff else names
        r.take(shoff, shsize * shnum)
        sections = [r.unpack(fmt, shoff + i * shsize) for i in range(shnum)]
    elif shnum:
        raise ReconError('ELF: missing section table')
    strings = b''
    if names:
        if names >= len(sections):
            raise ReconError('ELF: invalid section-name index')
        s = sections[names]
        strings = r.take(s[4], s[5])
    def text_at(blob, offset):
        return Reader(blob).string(offset)
    comments = []
    debug = {}
    needed = []
    for s in sections:
        name = text_at(strings, s[0]) if strings else ''
        if name in ('.debug_info', '.debug_abbrev', '.debug_str'):
            debug[name] = r.take(s[4], s[5])
        if name == '.comment':
            blob = r.take(s[4], s[5])
            if blob and not blob.endswith(b'\0'):
                raise ReconError('ELF: unterminated .comment string')
            offset = 0
            for item in blob.split(b'\0'):
                if item:
                    comments.append({'offset': offset, 'string': item.decode('utf-8', 'backslashreplace')})
                offset += len(item) + 1
        if s[1] == 6:  # SHT_DYNAMIC
            if s[6] >= len(sections):
                raise ReconError('ELF: invalid dynamic string table')
            st = sections[s[6]]
            blob = r.take(st[4], st[5])
            entry_size = 8 if bits == 32 else 16
            if s[5] % entry_size:
                raise ReconError('ELF: partial dynamic entry')
            for pos in range(s[4], s[4] + s[5], entry_size):
                tag, value = r.unpack('II' if bits == 32 else 'QQ', pos)
                if tag == 1:
                    needed.append(text_at(blob, value))
    if not any(s[1] == 6 for s in sections) and header[4]:
        phoff, phsize, phnum = header[4], header[8], header[9]
        phfmt = 'IIIIIIII' if bits == 32 else 'IIQQQQQQ'
        if phsize < struct.calcsize(r.endian + phfmt):
            raise ReconError('ELF: program header entry too small')
        if phnum == 0xffff:
            if not sections:
                raise ReconError('ELF: extended program count requires section zero')
            phnum = sections[0][7]
        r.take(phoff, phsize * phnum)
        segments = []
        dynamics = []
        for i in range(phnum):
            p = r.unpack(phfmt, phoff + i * phsize)
            typ = p[0]
            offset, address, length = (p[1], p[2], p[4]) if bits == 32 else (p[2], p[3], p[5])
            if typ == 1:
                segments.append((offset, address, length))
            if typ == 2:
                stride = 8 if bits == 32 else 16
                if length % stride:
                    raise ReconError('ELF: partial dynamic segment entry')
                r.take(offset, length)
                for pos in range(offset, offset + length, stride):
                    tag, value = r.unpack('II' if bits == 32 else 'QQ', pos)
                    if not tag:
                        break
                    dynamics.append((tag, value))
        needed_offsets = [value for tag, value in dynamics if tag == 1]
        if needed_offsets:
            values = dict(dynamics)
            if 5 not in values or 10 not in values:
                raise ReconError('ELF: dynamic segment missing string table or size')
            address = values[5]
            candidates = [offset + address - start for offset, start, length in segments
                          if start <= address and address + values[10] <= start + length]
            if len(candidates) != 1:
                raise ReconError('ELF: dynamic string table is not uniquely mapped')
            blob = r.take(candidates[0], values[10])
            needed.extend(text_at(blob, value) for value in needed_offsets)
    tables = [s for s in sections if s[1] == 2]
    symbol_source = 'symtab'
    if not tables:
        tables = [s for s in sections if s[1] == 11]
        symbol_source = 'dynsym' if tables else 'absent'
    counts = Counter()
    extensions = Counter()
    code_bytes = 0
    ranges = []
    files = []
    unowned = []
    function_addresses = set()
    sized_addresses = set()
    zero_size = 0
    for s in tables:
        if s[6] >= len(sections):
            raise ReconError('ELF: invalid symbol string table')
        st = sections[s[6]]
        blob = r.take(st[4], st[5])
        symfmt = 'IIIBBH' if bits == 32 else 'IBBHQQ'
        symsize = struct.calcsize(r.endian + symfmt)
        if s[9] < symsize or s[5] % s[9]:
            raise ReconError('ELF: invalid symbol entry size')
        r.take(s[4], s[5])
        current = None
        for index, pos in enumerate(range(s[4], s[4] + s[5], s[9])):
            fields = r.unpack(symfmt, pos)
            if bits == 32:
                name, value, length, info, other, section = fields
            else:
                name, info, other, section, value, length = fields
            typ, binding = info & 15, info >> 4
            symbol = text_at(blob, name)
            if typ == 4:
                extensions[Path(symbol).suffix.lower() or '(none)'] += 1
                current = {'file': symbol, 'symbol_index': index, 'local_functions': [], 'compiler': None}
                files.append(current)
            if binding != 0:
                current = None  # STT_FILE scopes only local symbols, never later globals.
            if typ == 2 and section != 0:
                counts[{0: 'local', 1: 'global', 2: 'weak'}.get(binding, f'other_{binding}')] += 1
                function_addresses.add(value)
                if length:
                    sized_addresses.add(value)
                else:
                    zero_size += 1
                code_bytes += length
                if length:
                    ranges.append((value, value + length))
                if binding == 0:
                    function = {'symbol': symbol, 'address': value, 'size': length, 'section': section}
                    (current['local_functions'] if current else unowned).append(function)
    covered = 0
    end = -1
    for start, stop in sorted(ranges):
        covered += max(0, stop - max(start, end))
        end = max(end, stop)
    result = {
        'format': 'ELF', 'bits': bits, 'machine': machine, 'elf_type': kind,
        'position_independent': kind == 3,
        'position_independence_basis': 'ELF type (ET_DYN vs ET_EXEC); does not prove compiler flags for individual objects',
        'comments': dict(sorted(Counter(c['string'] for c in comments).items())),
        'file_records_by_extension': dict(sorted(extensions.items())),
        'function_symbols': {key: counts[key] for key in ('local', 'global', 'weak')},
        'function_symbols_total': sum(counts.values()), 'zero_size_function_symbols': zero_size,
        'unique_function_addresses': len(function_addresses),
        'unique_sized_function_addresses': len(sized_addresses), 'code_bytes': code_bytes,
        'unique_code_bytes': covered, 'symbol_source': symbol_source,
        'needed_libraries': sorted(set(needed)),
    }
    if units:
        from .dwarf import compilation_units
        debug_units = []
        debug_error = None
        if debug.get('.debug_info'):
            try:
                debug_units = compilation_units(debug['.debug_info'], debug.get('.debug_abbrev', b''),
                                                debug.get('.debug_str', b''), r.endian)
            except ReconError as error:
                debug_error = str(error)
        result['unit_evidence'] = {
            'reliable_compiler_assignment': False,
            'ambiguity': '.comment has no links or relocations to STT_FILE records. '
                         'Its string order cannot prove a correspondence with symbol-table order. '
                         'STT_FILE scopes the following local symbols only; global and weak functions '
                         'are not assigned to files. Missing records and compiler contributions '
                         'cannot be paired by count or order.',
            'comment_order': comments, 'file_order': files, 'unscoped_local_functions': unowned,
            'debug_compilation_units': debug_units, 'debug_unit_error': debug_error,
            'file_scopes_without_local_functions': sum(not f['local_functions'] for f in files),
        }
    return result


RICH_TOOLS = {
    0x5f: 'C compiler', 0x60: 'C++ compiler', 0x0f: 'assembler', 0x5a: 'linker',
    0x5c: 'export', 0x5d: 'import library', 0x5e: 'resource converter', 0x69: 'alias object',
}


def pe(data):
    r = Reader(data)
    peoff, = r.unpack('I', 0x3c)
    if r.take(peoff, 4) != b'PE\0\0':
        raise ReconError('PE: invalid signature')
    machine, nsections, stamp, _, _, optional_size, _ = r.unpack('HHIIIHH', peoff + 4)
    opt = peoff + 24
    r.take(opt, optional_size)
    magic, major, minor = r.unpack('HBB', opt)
    if magic not in (0x10b, 0x20b):
        raise ReconError('PE: unsupported optional header')
    bits = 32 if magic == 0x10b else 64
    countoff, diroff = (92, 96) if bits == 32 else (108, 112)
    if optional_size < diroff:
        raise ReconError('PE: optional header too small')
    directory_count, = r.unpack('I', opt + countoff)
    header_size, = r.unpack('I', opt + 60)
    sections = []
    for index in range(nsections):
        s = r.unpack('8sIIIIIIHHI', opt + optional_size + 40 * index)
        sections.append(s)
    def offset(rva):
        if rva < header_size:
            r.take(rva, 1)
            return rva
        for s in sections:
            if s[2] <= rva < s[2] + s[3]:
                return s[4] + rva - s[2]
        raise ReconError(f'PE: unmapped RVA {rva:#x}')
    dlls = []
    if directory_count > 1:
        if optional_size < diroff + 16:
            raise ReconError('PE: missing import directory')
        imports, import_size = r.unpack('II', opt + diroff + 8)
        if imports:
            cursor = 0
            while cursor + 20 <= import_size:
                entry = r.unpack('IIIII', offset(imports + cursor))
                if not any(entry):
                    break
                dlls.append(r.string(offset(entry[3])))
                cursor += 20
            else:
                raise ReconError('PE: unterminated import table')
    rich = []
    rich_pos = data.rfind(b'Rich', 0x40, peoff)
    if rich_pos >= 0:
        key, = r.unpack('I', rich_pos + 4)
        start = None
        for pos in range(rich_pos - 4, 0x3f, -4):
            value, = r.unpack('I', pos)
            if value ^ key == 0x536e6144:
                start = pos
                break
        if start is None or (rich_pos - start - 16) % 8:
            raise ReconError('PE: malformed Rich record')
        if any(value ^ key for value in r.unpack('III', start + 4)):
            raise ReconError('PE: invalid Rich padding')
        for pos in range(start + 16, rich_pos, 8):
            ident, count = (value ^ key for value in r.unpack('II', pos))
            tool, build = ident >> 16, ident & 0xffff
            rich.append({'tool_id': tool, 'tool': RICH_TOOLS.get(tool, 'unknown'),
                         'build': build, 'count': count})
    return {'format': 'PE', 'bits': bits, 'machine': machine,
            'linker_version': f'{major}.{minor:02d}', 'timestamp': stamp,
            'rich': sorted(rich, key=lambda v: (v['tool_id'], v['build'], v['count'])),
            'imported_dlls': sorted(set(dlls), key=str.lower),
            'cpp_type_names_present': b'.?AV' in data}


def identify(path, units=False):
    path = Path(path)
    try:
        data = path.read_bytes()
    except OSError as error:
        raise ReconError(f'original {path}: {error}') from error
    try:
        if data.startswith(b'\x7fELF'):
            if len(data) < 16:
                raise ReconError('ELF: truncated identification')
            result = elf(data, units)
        elif data.startswith(b'MZ'):
            if units:
                raise ReconError('--units: ELF symbol-table evidence only')
            result = pe(data)
        else:
            raise ReconError('unknown binary format (expected ELF or PE)')
    except (struct.error, IndexError, OverflowError) as error:
        raise ReconError(f'binary {path}: invalid metadata: {error}') from error
    result.update({'sha256': hashlib.sha256(data).hexdigest(), 'size': len(data)})
    return result


def identify_program(config, name, units=False):
    result = identify(config.original(name), units)
    result['program'] = name
    atomic_json(config.root / 'targets' / name / 'identify.json', result)
    return result
