"""Bounded, standard-library ELF and PE metadata readers. Never executes inputs."""
from collections import Counter
from bisect import bisect_left
from pathlib import Path
import hashlib
import struct
from .config import ReconError

LOGIC_VERSION = 1
MAX_NAME_BYTES = 65536
MAX_SYMBOLS = 1000000
MAX_NAME_POOL_BYTES = 16 * 1024 * 1024


class Reader:
    def __init__(self, data, endian='<', *, errors='backslashreplace'):
        self.data = data
        self.endian = endian
        self.errors = errors
        self.strings = {}
        self.string_bytes = 0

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
        key = (offset, end)
        if key in self.strings:
            return self.strings[key]
        stop = self.data.find(b'\0', offset, min(end, offset + MAX_NAME_BYTES + 1))
        if stop < 0:
            if end > offset + MAX_NAME_BYTES:
                raise ReconError(f'binary: name exceeds {MAX_NAME_BYTES} bytes at {offset:#x}')
            raise ReconError(f'binary: unterminated string at {offset:#x}')
        value = self.data[offset:stop].decode('utf-8', errors=self.errors)
        self.string_bytes += len(value.encode('utf-8'))
        if self.string_bytes > MAX_NAME_POOL_BYTES:
            raise ReconError('binary: decoded name pool exceeds 16 MiB')
        self.strings[key] = value
        return value


class ELFFile:
    """Shared section reader for metadata and relocation-masked code proofs."""
    def __init__(self, data):
        if len(data) < 16 or not data.startswith(b'\x7fELF'):
            raise ReconError('ELF: invalid or truncated identification')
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
        self.reader, self.bits, self.header = r, bits, header
        self.sections, self.names = sections, strings
        self.name_reader = Reader(strings)

    def program_headers(self):
        phoff, phsize, phnum = self.header[4], self.header[8], self.header[9]
        if not phoff:
            if phnum:
                raise ReconError('ELF: missing program table')
            return []
        fmt = 'IIIIIIII' if self.bits == 32 else 'IIQQQQQQ'
        if phsize < struct.calcsize(self.reader.endian + fmt):
            raise ReconError('ELF: program header entry too small')
        if phnum == 0xffff:
            if not self.sections:
                raise ReconError('ELF: extended program count requires section zero')
            phnum = self.sections[0][7]
        self.reader.take(phoff, phsize * phnum)
        return [self.reader.unpack(fmt, phoff + i * phsize) for i in range(phnum)]

    def is_shared_library(self):
        # ET_DYN also describes position-independent executables.
        return self.header[0] == 3 and not (self.header[3] and
                                           any(p[0] == 3 for p in self.program_headers()))

    def section_name(self, section):
        return self.name_reader.string(section[0]) if self.names else ''

    def symbols(self, *, dynamic=False):
        r, bits, sections = self.reader, self.bits, self.sections
        tables = [(i,s) for i,s in enumerate(sections) if s[1] == (11 if dynamic else 2)]
        if not tables and not dynamic:
            tables = [(i,s) for i,s in enumerate(sections) if s[1] == 11]
        symbols = []
        string_tables = {}
        for table_index,s in tables:
            if s[6] >= len(sections):
                raise ReconError('ELF: invalid symbol string table')
            st = sections[s[6]]
            if s[6] not in string_tables:
                string_tables[s[6]] = Reader(r.take(st[4], st[5]))
            strings = string_tables[s[6]]
            fmt = 'IIIBBH' if bits == 32 else 'IBBHQQ'
            if s[9] < struct.calcsize(r.endian+fmt) or s[5] % s[9]:
                raise ReconError('ELF: invalid symbol entry size')
            if len(symbols) + s[5] // s[9] > MAX_SYMBOLS:
                raise ReconError(f'ELF: symbol count exceeds {MAX_SYMBOLS}')
            r.take(s[4], s[5])
            for index,pos in enumerate(range(s[4],s[4]+s[5],s[9])):
                f = r.unpack(fmt,pos)
                name,value,size,info,other,section = f if bits == 32 else (f[0],f[4],f[5],f[1],f[2],f[3])
                symbols.append(dict(name=strings.string(name), value=value, size=size, type=info&15,
                                    binding=info>>4, section=section, table=table_index, index=index))
        return symbols

    def relocations(self):
        r = self.reader
        result = {}
        for rel in self.sections:
            if rel[1] not in (4, 9):
                continue
            fmt = ('II' if rel[1] == 9 else 'IIi') if self.bits == 32 else ('QQ' if rel[1] == 9 else 'QQq')
            stride = rel[9]
            if stride < struct.calcsize(r.endian+fmt) or rel[5] % stride:
                raise ReconError('ELF: invalid relocation entry size')
            r.take(rel[4], rel[5])
            target = rel[7] if self.header[0] == 1 else None
            if target is not None and not 0 < target < len(self.sections):
                raise ReconError('ELF: invalid relocation target section')
            for pos in range(rel[4], rel[4]+rel[5], stride):
                offset, info = r.unpack(fmt, pos)[:2]
                typ = info & (255 if self.bits == 32 else 0xffffffff)
                result.setdefault(target, []).append((offset, typ))
        return {key: sorted(values) for key,values in result.items()}

    def functions(self):
        r, sections = self.reader, self.sections
        symbols = self.symbols()
        relocations = self.relocations()
        boundaries = {}
        for sym in symbols:
            if sym['type'] in (0, 2):
                boundaries.setdefault(sym['section'], set()).add(sym['value'])
        boundaries = {key: sorted(values) for key,values in boundaries.items()}
        functions = []
        for sym in symbols:
            idx = sym['section']
            if sym['type'] != 2 or not 0 < idx < len(sections) or not sym['name']:
                continue
            s = sections[idx]
            if not s[2] & 4 or s[1] == 8:
                continue
            start = sym['value'] - s[3]
            size = sym['size']
            inferred = not size
            if inferred:
                following = boundaries[idx]
                next_index = bisect_left(following, sym['value']+1)
                stop = following[next_index] if next_index < len(following) else s[3]+s[5]
                size = stop - sym['value']
            if start < 0 or size < 0 or start+size > s[5]:
                raise ReconError('ELF: function outside section: '+sym['name'])
            code = r.take(s[4]+start, size)
            masks = set(); unsupported = []
            rels = relocations.get(idx if self.header[0] == 1 else None, [])
            first = bisect_left(rels, (sym['value'], -1))
            last = bisect_left(rels, (sym['value']+size, -1))
            for offset,typ in rels[first:last]:
                relative = offset - sym['value']
                # Unknown widths cannot be guessed; this kit proves i386 only.
                width = 4 if self.header[1] == 3 and typ in (1,2,3,4,6,7,8,9,10,11,14,15,16,17,18,19,32,33,34,35,36,37,38) else 0
                if typ == 0:
                    continue
                if not width or relative+width > size:
                    unsupported.append(typ)
                else:
                    masks.update(range(relative,relative+width))
            fragment = (self.header[0] == 1 and sym['name'] in ('_init', '_fini')
                        and self.section_name(s) in ('.init', '.fini') and start+size == s[5])
            functions.append(dict(sym, code=code, masks=masks, unsupported=unsupported,
                                  inferred=inferred, fragment=fragment))
        return functions


def elf(data, units=False):
    image = ELFFile(data)
    r, bits, header = image.reader, image.bits, image.header
    sections, strings = image.sections, image.names
    kind, machine = header[:2]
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
        segments = []
        dynamics = []
        for p in image.program_headers():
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
    current = None
    last_table = None
    for entry in image.symbols():
        if entry['table'] != last_table:
            current = None
            last_table = entry['table']
        symbol, value, length = entry['name'], entry['value'], entry['size']
        typ, binding, section = entry['type'], entry['binding'], entry['section']
        if typ == 4:
            extensions[Path(symbol).suffix.lower() or '(none)'] += 1
            current = {'file': symbol, 'symbol_index': entry['index'], 'local_functions': [], 'compiler': None}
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
    machine, nsections, stamp, _, _, optional_size, characteristics = r.unpack('HHIIIHH', peoff + 4)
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
    r.take(opt + optional_size, 40 * nsections)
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
    delay_dlls = []
    if directory_count > 13:
        if optional_size < diroff + 14 * 8:
            raise ReconError('PE: missing delay import directory')
        imports, import_size = r.unpack('II', opt + diroff + 13 * 8)
        if imports:
            image_base, = r.unpack('I' if bits == 32 else 'Q', opt + (28 if bits == 32 else 24))
            cursor = 0
            while cursor + 32 <= import_size:
                entry = r.unpack('8I', offset(imports + cursor))
                if not any(entry):
                    break
                if entry[0] not in (0, 1):
                    raise ReconError('PE: delay import has unsupported attributes')
                name_rva = entry[1] if entry[0] & 1 else entry[1] - image_base
                delay_dlls.append(r.string(offset(name_rva)))
                cursor += 32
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
            'kind': 'library' if characteristics & 0x2000 else 'program',
            'code_sections': sum(bool(s[9] & 0x20) and bool(s[1] or s[3]) for s in sections),
            'code_section_bytes': sum(s[1] for s in sections if s[9] & 0x20),
            'rich': sorted(rich, key=lambda v: (v['tool_id'], v['build'], v['count'])),
            'imported_dlls': sorted(set(dlls), key=str.lower),
            'delay_imported_dlls': sorted(set(delay_dlls), key=str.lower),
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
    from .journal import generated_json
    from .state import invalidate_stage
    invalidate_stage(config.root, 'identify')
    generated_json(config.root, f'targets/{name}/identify.json', result)
    return result
