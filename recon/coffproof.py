"""Bounded archive/COFF/PE readers and anchored runtime-library evidence."""
from dataclasses import dataclass
import hashlib
import re

from .config import ReconError
from .identify import Reader, MAX_SYMBOLS
from .kits import relative


@dataclass
class Relocation:
    offset: int
    kind: int
    target: str
    addend: int


@dataclass
class Piece:
    name: str
    member: str
    code: bytes
    mask: bytes
    relocations: list
    error: str = ''

    @property
    def searchable(self):
        return self.unmasked >= 16 and any(len(m[0]) >= 4 for m in re.finditer(b'\x01+', self.mask))

    @property
    def unmasked(self):
        return sum(self.mask)


def validate(spec):
    imports = spec.get('import_libraries', [])
    if not isinstance(imports, list):
        raise ReconError('proof: import_libraries must be a list of relative paths')
    spellings = {}
    for path in imports:
        relative(path)
        old = spellings.setdefault(path.casefold(), path)
        if old != path:
            raise ReconError(f'proof: keys differ only in case: {old}, {path}')
    claims = spec.get('pieces', {})
    if not isinstance(claims, dict):
        raise ReconError('proof: pieces must be a name-to-member table')
    if not claims:
        return
    relative(spec.get('library'))
    for path in imports:
        if path.casefold() == spec['library'].casefold() and path != spec['library']:
            raise ReconError(f'proof: keys differ only in case: {spec["library"]}, {path}')
    relative(spec.get('entry'))
    for paths in (claims, claims.values()):
        spellings = {}
        for path in paths:
            relative(path)
            old = spellings.setdefault(path.casefold(), path)
            if old != path:
                raise ReconError(f'proof: keys differ only in case: {old}, {path}')
    if spec['entry'] not in claims:
        raise ReconError('proof: entry must be among the claimed pieces')


class Library(dict):
    def __init__(self):
        super().__init__()
        self.imports = {}


def import_member(blob, library):
    r = Reader(blob)
    _, _, _, machine, _, length, _, flags = r.unpack('HHHHIIHH', 0)
    payload = Reader(r.take(20, length), errors='replace')
    if machine != 0x14c:
        return
    fields = []
    def field(index):
        offset = 0
        while len(fields) <= index:
            if fields:
                offset = fields[-1][0]
            try:
                value = payload.string(offset)
            except ReconError as error:
                raise ReconError(f'COFF archive: invalid or unterminated import name: {error}') from error
            stop = payload.data.find(b'\0', offset) + 1
            fields.append((stop, value))
        return fields[index][1]
    symbol = field(0)
    dll = field(1)
    name_kind = (flags >> 2) & 7
    if name_kind == 0:  # ordinal import cannot establish a named import
        return
    name = symbol
    if name_kind in (2, 3):
        name = name[1:] if name[:1] in ('_', '@', '?') else name
        if name_kind == 3:
            name = name.split('@', 1)[0]
    elif name_kind == 4:
        name = field(2)
    elif name_kind != 1:
        raise ReconError('COFF archive: unsupported import name type')
    key = '__imp_'+symbol
    value = (dll, name)
    if key in library.imports and library.imports[key] != value:
        raise ReconError('COFF archive: conflicting import member: '+key)
    library.imports[key] = value


def archive(data):
    """COFF archives use NUL long names; also accept the standard ar terminator."""
    r = Reader(data)
    if r.take(0, 8) != b'!<arch>\n':
        raise ReconError('COFF archive: invalid signature')
    offset, names = 8, b''
    members = {}
    library = Library()
    library.sha256 = hashlib.sha256(data).hexdigest()
    while offset < len(data):
        header = r.take(offset, 60)
        if header[58:] != b'`\n':
            raise ReconError('COFF archive: invalid member header')
        try:
            size = int(header[48:58])
            name = header[:16].decode('ascii').strip()
        except (ValueError, UnicodeError) as error:
            raise ReconError('COFF archive: invalid member fields') from error
        start = offset+60
        blob = r.take(start, size)
        offset = start+size
        if size & 1:
            r.take(offset, 1)
            offset += 1
        if name == '//':
            names = blob
            continue
        if name in ('/', '/SYM64/'):
            continue
        if name.startswith('/'):
            try:
                index = int(name[1:])
            except ValueError as error:
                raise ReconError('COFF archive: invalid long name offset') from error
            if not 0 <= index < len(names):
                raise ReconError('COFF archive: long name offset out of range')
            ends = [end for end in (names.find(b'\0', index), names.find(b'/\n', index)) if end >= 0]
            if not ends:
                raise ReconError('COFF archive: unterminated long name')
            raw = names[index:min(ends)]
        else:
            raw = name.rstrip('/').encode('ascii')
        try:
            name = raw.decode('utf-8')
        except UnicodeError as error:
            raise ReconError('COFF archive: invalid member name') from error
        # Short import objects are not code evidence. Other machines do not count.
        if blob.startswith(b'\0\0\xff\xff'):
            imported = Reader(blob)
            imported.take(0, 20)
            imported.take(20, imported.unpack('I', 12)[0])
            if imported.unpack('I', 12)[0]:
                import_member(blob, library)
            continue
        if len(blob) < 2:
            raise ReconError('COFF archive: truncated object member')
        if blob[:2] != b'\x4c\x01':
            continue
        basename = name.replace('\\', '/').rsplit('/', 1)[-1]
        relative(basename)
        pieces = object_pieces(blob, basename)
        if import_descriptor(blob):
            continue
        key = basename.casefold()
        if key in members:
            raise ReconError(f'COFF archive: duplicate member basename: {members[key][0]}, {name}')
        members[key] = (name, pieces)
    library.update({name.replace('\\', '/').rsplit('/', 1)[-1]: pieces for name, pieces in members.values()})
    return library


def import_descriptor(data):
    r = Reader(data)
    _, count, _, _, _, optional, _ = r.unpack('HHIIIHH', 0)
    r.take(20+optional, count*40)
    sections = [r.unpack('8sIIIIIIHHI', 20+optional+i*40) for i in range(count)]
    return any(s[0].startswith(b'.idata$') for s in sections) and not any(s[-1] & 0x20 for s in sections)


def object_pieces(data, member):
    r = Reader(data)
    machine, count, _, symoff, nsym, optional, _ = r.unpack('HHIIIHH', 0)
    if nsym > MAX_SYMBOLS:
        raise ReconError(f'COFF: symbol count exceeds {MAX_SYMBOLS}')
    if machine != 0x14c or optional:
        raise ReconError('COFF: expected i386 object without optional header')
    r.take(20, count*40)
    sections = []
    for i in range(count):
        s = r.unpack('8sIIIIIIHHI', 20+i*40)
        _, _, _, size, start, relstart, _, nrel, _, flags = s
        if size and not start and flags & 0x20:
            raise ReconError('COFF: code section has no file data')
        code = r.take(start, size) if size and start else b''
        if flags & 0x01000000:
            raise ReconError('COFF: relocation overflow tables are unsupported')
        r.take(relstart, nrel*10)
        sections.append((code, relstart, nrel, flags, s[2]))
    r.take(symoff, nsym*18)
    stringoff = symoff+nsym*18
    stringsize = r.unpack('I', stringoff)[0] if nsym else 4
    if stringsize < 4:
        raise ReconError('COFF: invalid string table size')
    strings = Reader(r.take(stringoff, stringsize) if nsym else b'\4\0\0\0')
    symbols = {}
    inline_names = {}
    functions = {}
    index = 0
    while index < nsym:
        raw, value, section, typ, storage, aux = r.unpack('8sIhHBB', symoff+index*18)
        if raw[:4] == bytes(4):
            nameoff, = Reader(raw).unpack('I', 4)
            if nameoff < 4:
                raise ReconError('COFF: invalid symbol string offset')
            name = strings.string(nameoff)
        else:
            if raw not in inline_names:
                inline_names[raw] = raw.split(b'\0', 1)[0].decode('utf-8', 'backslashreplace')
            name = inline_names[raw]
        if section > count or section < -2:
            raise ReconError('COFF: symbol section index out of range')
        symbols[index] = name
        if section > 0 and storage in (2, 3) and typ >> 4 == 2:
            code = sections[section-1][0]
            if value > len(code):
                raise ReconError('COFF: function offset out of range')
            functions.setdefault(section-1, []).append((value, name))
        index += 1+aux
        if index > nsym:
            raise ReconError('COFF: truncated auxiliary symbols')
    relocations = {}
    for si, (code, start, count, flags, address) in enumerate(sections):
        entries = []
        for i in range(count):
            off, target, kind = r.unpack('IIH', start+i*10)
            off -= address
            if target not in symbols:
                raise ReconError('COFF: relocation symbol index out of range')
            # Every offset is checked even when the section is not claimed.
            width = 4 if kind in (6, 7, 20) else 1
            if off < 0 or off+width > len(code):
                raise ReconError('COFF: relocation offset out of range')
            entries.append((off, kind, symbols[target]))
        relocations[si] = entries
    pieces = []
    for si, funcs in functions.items():
        code, _, _, flags, _ = sections[si]
        if not flags & 0x20:  # IMAGE_SCN_CNT_CODE
            continue
        funcs.sort()
        for i, (start, name) in enumerate(funcs):
            end = funcs[i+1][0] if i+1 < len(funcs) else len(code)
            mask = bytearray(b'\1'*(end-start))
            rels = []
            error = ''
            for off, kind, target in relocations[si]:
                if start <= off < end:
                    if kind not in (6, 7, 20):
                        error = f'unknown relocation type {kind}'
                        continue
                    if off+4 > end:
                        error = 'relocation crosses piece boundary'
                        continue
                    pos = off-start
                    if not all(mask[pos:pos+4]):
                        error = 'overlapping relocation fields'
                    mask[pos:pos+4] = bytes(4)
                    addend = int.from_bytes(code[off:off+4], 'little')
                    rels.append(Relocation(pos, kind, target, addend))
            # Do not strip a relocated byte that happens to look like padding.
            while end > start and code[end-1] in (0xcc, 0x90) and mask[end-start-1]:
                end -= 1
            pieces.append(Piece(name, member, code[start:end], bytes(mask[:end-start]), rels, error))
    return pieces


class Executable:
    def __init__(self, data):
        r = self.reader = Reader(data)
        if r.take(0, 2) != b'MZ':
            raise ReconError('PE: invalid DOS signature')
        peoff, = r.unpack('I', 0x3c)
        if r.take(peoff, 4) != b'PE\0\0':
            raise ReconError('PE: invalid signature')
        machine, count, _, _, _, size, _ = r.unpack('HHIIIHH', peoff+4)
        opt = peoff+24
        r.take(opt, size)
        if machine != 0x14c or size < 96 or r.unpack('H', opt)[0] != 0x10b:
            raise ReconError('PE: expected i386 PE32 optional header')
        self.entry, = r.unpack('I', opt+16)
        self.base, = r.unpack('I', opt+28)
        self.headers, = r.unpack('I', opt+60)
        r.take(0, self.headers)
        ndir, = r.unpack('I', opt+92)
        if ndir > (size-96)//8:
            raise ReconError('PE: data directories exceed optional header')
        r.take(opt+size, count*40)
        self.sections = []
        for i in range(count):
            _, vsize, rva, rawsize, rawoff, _, _, _, _, flags = r.unpack('8sIIIIIIHHI', opt+size+i*40)
            raw = r.take(rawoff, rawsize)
            # Raw file alignment after VirtualSize is not executable evidence.
            extent = min(vsize, rawsize)
            self.sections.append((rva, extent, rawoff, flags, raw[:extent]))
        self.imports = {}
        self.import_steps = 0
        if ndir > 1:
            imports, length = r.unpack('II', opt+104)
            if imports:
                self.read_imports(imports, length)

    def offset(self, rva, length):
        if rva < self.headers and rva+length <= self.headers:
            return rva
        for start, size, off, _, _ in self.sections:
            if start <= rva and rva+length <= start+size:
                return off+rva-start
        raise ReconError('PE: unmapped or truncated RVA range')

    def at(self, rva, length):
        return self.reader.take(self.offset(rva, length), length)

    def string(self, rva):
        # Bound the terminator by its mapped region, not just the whole file.
        off = self.offset(rva, 1)
        end = self.headers if rva < self.headers else next(
            raw+size for start, size, raw, _, _ in self.sections if start <= rva < start+size)
        return self.reader.string(off, end)

    def read_imports(self, start, size):
        self.at(start, size)
        walked = {}
        for pos in range(0, size-19, 20):
            values = Reader(self.at(start+pos, 20)).unpack('IIIII', 0)
            if not any(values):
                return
            lookup, _, _, dll, slots = values
            dll_name = self.string(dll)
            if not slots:
                raise ReconError('PE: missing import address table')
            lookup = lookup or slots
            index = 0
            while True:
                # A position can serve both tables in one descriptor, but can
                # never be walked again by another descriptor, including ordinals.
                self.import_steps += 1
                if self.import_steps > len(self.reader.data):
                    raise ReconError('PE: import table step limit exceeded')
                for address in {lookup+4*index, slots+4*index}:
                    position = self.offset(address, 4)
                    if position in walked and walked[position] != pos:
                        raise ReconError('PE: import table position already walked')
                    walked[position] = pos
                # Each advance must remain in a mapped, file-backed region.
                target = int.from_bytes(self.at(lookup+4*index, 4), 'little')
                self.at(slots+4*index, 4)
                if not target:
                    break
                if not target & 0x80000000:
                    self.at(target, 2)
                    name = self.string(target+2)
                    slot = self.base+slots+4*index
                    if slot in self.imports:
                        raise ReconError('PE: duplicate import slot')
                    self.imports[slot] = (dll_name, name)
                index += 1
        raise ReconError('PE: unterminated import directory')

    def hits(self, piece):
        # The longest unmasked run is an exact seed. Checking the whole mask
        # keeps relocated fields free while retaining overlapping occurrences.
        runs = list(re.finditer(b'\x01+', piece.mask))
        if not piece.searchable:
            return []
        seed = max(runs, key=lambda m: m.end()-m.start())
        needle = piece.code[seed.start():seed.end()]
        hits = []
        for rva, _, _, flags, data in self.sections:
            if not flags & 0x20000000:
                continue
            cursor = 0
            while True:
                pos = data.find(needle, cursor)
                if pos < 0:
                    break
                cursor = pos+1
                begin = pos-seed.start()
                end = begin+len(piece.code)
                if begin >= 0 and end <= len(data) and all(
                        not mask or a == b for a, b, mask in zip(piece.code, data[begin:end], piece.mask)):
                    hits.append(rva+begin)
        return hits


def import_expectations(library, spec, import_libraries):
    """Keep the first source for reporting, but refuse conflicting declarations."""
    sources = [(spec['library'], library)] if 'library' in spec else []
    for path in spec.get('import_libraries', []):
        if path not in import_libraries:
            raise ReconError('proof: import library not loaded: '+path)
        sources.append((path, import_libraries[path]))
    expectations = {}
    for path, source in sources:
        for symbol, value in source.imports.items():
            if symbol in expectations:
                old, origin = expectations[symbol]
                if old[0].casefold() != value[0].casefold() or old[1] != value[1]:
                    raise ReconError(f'proof: conflicting import symbol {symbol}: {origin} {old}, {path} {value}')
            else:
                expectations[symbol] = (value, path)
    return expectations


def compare(library, spec, data, import_libraries=None):
    """Compare all claims and inventory unclaimed functions for one original."""
    validate(spec)
    import_libraries = {} if import_libraries is None else import_libraries
    expectations = import_expectations(library, spec, import_libraries)
    image = Executable(data)
    rows = []
    found = {}
    claimed = spec.get('pieces', {})
    for name, member in sorted(claimed.items()):
        candidates = [p for p in library.get(member, []) if p.name == name]
        row = {'name': name, 'member': member, 'piece': None, 'hits': [], 'error': ''}
        if len(candidates) != 1:
            row['error'] = 'symbol absent' if not candidates else 'duplicate symbol definition'
        else:
            piece = row['piece'] = candidates[0]
            if piece.error:
                row['error'] = piece.error
            elif not piece.searchable:
                row['error'] = 'trivial claimed piece'
            else:
                hits = row['hits'] = image.hits(piece)
                if len(hits) != 1:
                    row['error'] = f'{len(hits)} hits (unique match required)'
                else:
                    found[name] = hits[0]
        rows.append(row)
    entry_ok = spec.get('entry') in found and image.entry == found[spec['entry']]
    counts = dict(equal=0, different=0, imports_equal=0, imports_different=0, not_checked=0)
    import_details = []
    for row in rows:
        name, piece = row['name'], row['piece']
        if name not in found:
            continue
        for rel in piece.relocations:
            place = found[name]+rel.offset
            field = int.from_bytes(image.at(place, 4), 'little')
            # Arithmetic is in the 32-bit address space, including signed REL32
            # displacements and negative addends represented modulo 2**32.
            if rel.kind == 20:
                target = (place+4+field-rel.addend) & 0xffffffff
            elif rel.kind == 6:
                target = (field-image.base-rel.addend) & 0xffffffff
            else:  # DIR32NB stores an RVA, without the image base.
                target = (field-rel.addend) & 0xffffffff
            if rel.target in found:
                ok = target == found[rel.target]
                counts['equal' if ok else 'different'] += 1
            elif rel.target.startswith('__imp__'):
                wanted, origin = expectations.get(rel.target, (None, None))
                actual = image.imports.get(image.base+target)
                ok = bool(wanted and actual and wanted[0].casefold() == actual[0].casefold() and wanted[1] == actual[1])
                source = f'from {origin}' if origin else 'no declared library has it'
                import_details.append(f'{rel.target}: expected {wanted} ({source}), observed {actual}')
                counts['imports_equal' if ok else 'imports_different'] += 1
            else:
                counts['not_checked'] += 1
                continue
            if not ok:
                row['error'] = 'cross-reference differs: '+rel.target
    unclaimed = dict(unique=[], ambiguous=[], absent=[], trivial=[])
    for member, pieces in sorted(library.items()):
        for piece in sorted(pieces, key=lambda p:p.name):
            if claimed.get(piece.name) == member:
                continue
            label = piece.name+' ('+member+')'
            if not piece.searchable:
                kind = 'trivial'
            elif piece.error:
                kind = 'absent'
            else:
                hits = image.hits(piece)
                kind = 'unique' if len(hits) == 1 else 'ambiguous' if hits else 'absent'
            unclaimed[kind].append(label)
    checked = counts['equal']+counts['imports_equal']
    passed = bool(rows) and all(not row['error'] for row in rows) and entry_ok and checked > 0
    return dict(passed=passed, sha256=hashlib.sha256(data).hexdigest(), rows=rows,
                import_libraries=[(path, import_libraries[path].sha256) for path in spec.get('import_libraries', [])],
                entry_ok=entry_ok, entry=image.entry, counts=counts, unclaimed=unclaimed, import_details=import_details)


def report_text(report):
    text = f'Original SHA-256: `{report["sha256"]}`.\n\n'
    for path, sha in report['import_libraries']:
        text += f'Import library: `{path}`; SHA-256: `{sha}`.\n\n'
    text += f'Entry point: {"PASS" if report["entry_ok"] else "FAIL"} (RVA `{report["entry"]:#x}`).\n\n'
    for row in report['rows']:
        piece = row['piece']
        size = len(piece.code) if piece else 0
        unmasked = piece.unmasked if piece else 0
        address = f'RVA {row["hits"][0]:#x}' if len(row['hits']) == 1 else 'none'
        result = 'FAIL: '+row['error'] if row['error'] else 'PASS'
        text += f'- {row["name"]}: {row["member"]}; size {size}; unmasked {unmasked}; {address}; {result}.\n'
    c = report['counts']
    text += (f'\nCross-references: equal {c["equal"]}, different {c["different"]}, '
             f'imports equal {c["imports_equal"]}, imports different {c["imports_different"]}, '
             f'not checked {c["not_checked"]}.\n')
    for detail in report['import_details']:
        text += 'Import: '+detail+'.\n'
    text += '\nUnclaimed pieces: '+', '.join(f'{k} {len(v)}' for k,v in report['unclaimed'].items())+'.\n'
    text += 'Unclaimed unique names: '+(', '.join(report['unclaimed']['unique']) or 'none')+'.\n'
    if not c['equal']+c['imports_equal']:
        text += '\nFAIL: at least one checked cross-reference is required.\n'
    return text
