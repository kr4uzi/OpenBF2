"""Private PE evidence for cross-image comparisons. Inspect bytes, never load code.

An anonymous run can include adjacent tables or a switch. Its slots are
relocated addresses into executable sections, not proven function starts.
Paths, diagnostic sites and RTTI are observations, not source ownership.
"""
from collections import Counter, defaultdict
from hashlib import sha256
import re
import struct

from match import Unusable
from match.pe import PE

from . import editor_units, extract
from .config import ReconError
from .retail_dispatch import _operands, _storage, highlow
from .retail_event import Cursor, STRING_CTOR, STRING_DTOR, _local, require


_SOURCE = re.compile(rb'((?:[a-z]:[\\/]|^|(?<=\0))[A-Za-z0-9_ .+()~\\/\-]{1,511}'
                     rb'\.(?:cpp|cc|cxx|c|h|hpp|hxx|inl))\0', re.I)
_TYPE = re.compile(rb'\.\?A[VU]([a-zA-Z_0-9@?$]{1,512})@@\0')
_IMAGE = re.compile(r'[^/]+_r\.(dll|exe)', re.I)


class _Image(PE):
    """Allow an exported data address in writable zero fill, never a byte read.

    One library exports data from its virtual tail. During export validation
    only, an empty range at EOF represents the address. Name parsing still
    requires a nonempty, terminated, file-backed string.
    """
    def _exports(self):
        self._addresses = True
        super()._exports()
        self._addresses = False

    def _location(self, rva, size, executable=False):
        try:
            return super()._location(rva, size, executable)
        except Unusable:
            if executable or size != 1 or not getattr(self, '_addresses', False):
                raise
            _storage(self, rva, 1, writable=True)
            return len(self.data), len(self.data)


def _data(pe):
    """Iterate bounded read-only, nonexecutable file-backed storage."""
    for start, size, raw, code in pe._sections:
        if not code:
            try:
                _storage(pe, start, size, writable=False)
            except ValueError:
                continue
            yield start, pe.data[raw:raw+size]


def _paths(pe):
    records = {}
    for start, data in _data(pe):
        for match in _SOURCE.finditer(data):
            raw = match[1].decode('ascii').replace('\\', '/')
            project = re.split(r'(?:^|/)code/bf2/', raw, flags=re.I)
            path = project[-1] if len(project) == 2 else raw.rsplit('/', 1)[-1]
            if (not re.fullmatch(r'[A-Za-z0-9_ .+()~/\-]+', path)
                    or any(x in ('', '.', '..') for x in path.split('/'))):
                continue
            rva = start+match.start(1)
            records[rva] = dict(path=path, project=len(project) == 2, rva=rva, xrefs=[])
    return records


def _assertion(pe, fixups, path, field):
    """Recognize the two imported string constructions, actual arguments and guard."""
    c = Cursor(pe, fixups)
    fields = []

    def pointer(op):
        value = c.absolute(op)
        fields.append(c.pc-4)
        return value

    def string(symbol):
        local = _local(c, '8d', 1)[1]
        dll, name = pe.imports.get(pointer('ff 15'), ('', ''))
        require(dll.lower() == 'msvcp71.dll' and name == symbol, 'unexpected string operation')
        return local

    def push(local):
        reg, slot = _local(c, '8d')
        require(slot == local and reg < 3 and c.op('', 1) == 0x50+reg, 'wrong string argument')

    # PUSH expression, LEA ECX,[EBP+disp8/disp32], CALL [ctor], PUSH path.
    c.pc = field-15 if field-14 in fixups else field-18
    start = c.pc
    expression = pointer('68')
    arg = string(STRING_CTOR)
    require(c.pc+1 == field and pointer('68') == path['rva'], 'wrong path')
    filename = string(STRING_CTOR)
    require(abs(filename-arg) >= 28, 'overlapping strings')
    push(arg)
    line = c.op('6a', 1, signed=True) if pe.read_range(c.pc, 1) == b'\x6a' else c.op('68', 4)
    require(0 < line <= 65535, 'unexpected line')
    push(filename)
    c.op('6a 03')
    receiver = _local(c, '8d', 1)[1]
    require(receiver < min(arg, filename), 'overlapping diagnostic receiver')
    ctor = c.call()
    # A diagnostic may insert an additional message before destruction.
    if pe.read_range(c.pc, 3) == b'\x83\xc0\x40':
        c.op('83 c0 40')
        message = pointer('68')
        _storage(pe, message, 1, False)
        c.op('50')
        if pe.read_range(c.pc, 2) == b'\xff\x15':
            require(pointer('ff 15') in pe.imports, 'unresolved insertion')
        else:
            require(c.op('ff', 1) in (0xd3, 0xd6, 0xd7), 'unexpected insertion')
        c.op('83 c4 08')
    require(_local(c, '8d', 1)[1] == receiver, 'different diagnostic receiver')
    dtor = c.call()
    require(dtor != ctor and string(STRING_DTOR) == filename and string(STRING_DTOR) == arg,
            'different diagnostic cleanup')
    guard, displacement = pe.read_range(start-2, 2, executable=True)
    require(0x70 <= guard <= 0x7f and start+displacement == c.pc and displacement < 128,
            'unverified diagnostic guard')
    _operands(fixups, start-2, c.pc-start+2, *(field-start+2 for field in fields))
    _storage(pe, expression, 1, False)
    offset, end = pe._location(expression, 1)
    text = pe.data[offset:min(end, offset+513)].partition(b'\0')
    require(text[1] and text[0] and text[0].isascii() and text[0].decode().isprintable(),
            'missing diagnostic expression')
    return dict(path=path['path'], path_rva=path['rva'], field_rva=field,
                expression=text[0].decode(), expression_rva=expression, line=line,
                ctor_rva=ctor, dtor_rva=dtor, guard_rva=start-2, resume_rva=c.pc)


def _descriptors(pe, fixups):
    result = {}
    for start, size, raw, code in pe._sections:
        if code:
            continue
        for match in _TYPE.finditer(pe.data[raw:raw+size]):
            rva = start+match.start()-8
            if rva % 4 or match.start() < 8 or rva not in fixups:
                continue
            try:
                _storage(pe, rva, 8+len(match[0]), True)
                _operands(fixups, rva, 8+len(match[0]), 0)
                pointer, spare = struct.unpack('<II', pe.read_range(rva, 8))
                table = pointer-pe.base
                _storage(pe, table, 4, False)
                require(not spare and table in fixups, 'invalid descriptor')
                pe.read_range(int.from_bytes(pe.read_range(table, 4), 'little')-pe.base, 1, executable=True)
            except ValueError:
                continue
            # Retain decorations for templates and compressed name components.
            raw_name = match[1].decode()
            name = '::'.join(reversed(raw_name.split('@'))) if all(
                re.fullmatch(r'[A-Za-z_]\w*', part) for part in raw_name.split('@')) else match[0][:-1].decode()
            result[rva] = dict(name=name, rva=rva, bases=[], hierarchies=[])
    return result


def _hierarchy(pe, fixups, descriptors, table):
    """MSVC x86 complete object locator and preorder base-class descriptor array."""
    def pointer(field):
        value = Cursor(pe, fixups).pointer(field)
        require(value % 4 == 0, 'unaligned pointer')
        return value

    def record(rva, fmt, *pointers):
        size = struct.calcsize('<'+fmt)
        _storage(pe, rva, size, False)
        _operands(fixups, rva, size, *pointers)
        return struct.unpack('<'+fmt, pe.read_range(rva, size))

    locator = pointer(table-4)
    signature, offset, displacement, _, _ = record(locator, '5I', 12, 16)
    root = pointer(locator+12)
    require(signature == displacement == 0 and root in descriptors, 'unsupported locator')
    hierarchy = pointer(locator+16)
    signature, attributes, count, _ = record(hierarchy, '4I', 12)
    require(not signature and attributes <= 7 and 1 <= count <= 256, 'invalid hierarchy')
    array = pointer(hierarchy+12)
    _storage(pe, array, 4*count, False)
    pe.read_range(array, 4*count)
    bases, stack = [], []
    for i in range(count):
        base = pointer(array+4*i)
        _, children, member, vbptr, vbtable, flags = record(base, 'IIiiiI', 0)
        descriptor = pointer(base)
        while stack and i >= stack[-1]:
            stack.pop()
        require(descriptor in descriptors and (i or descriptor == root and children+1 == count)
                and (not i or stack and i+children < stack[-1]), 'invalid base subtree')
        bases.append(dict(name=descriptors[descriptor]['name'], descriptor_rva=descriptor, depth=len(stack),
                          member=member, vbptr=vbptr, vbtable=vbtable, attributes=flags))
        stack.append(i+children+1)
    return root, offset, dict(rva=hierarchy, locator_rva=locator, attributes=attributes, entries=bases)


def _stores(pe, fixups, targets):
    """Immediate C7 memory-store shapes. A store alone cannot type a receiver."""
    stores = defaultdict(list)
    for start, code in pe.code:
        for field in sorted(fixups):
            pos = field-start
            if not 2 <= pos <= len(code)-4:
                continue
            value = struct.unpack_from('<I', code, pos)[0]-pe.base
            if value not in targets:
                continue
            # MOV [reg+displacement],imm32. Exclude absolute, SIB and frame locals.
            for mode, width in ((0, 0), (0x40, 1), (0x80, 4)):
                op = pos-width-2
                if op < 0 or code[op] != 0xc7 or code[op+1]-mode not in (0, 1, 2, 3, 6, 7):
                    continue
                offset = int.from_bytes(code[op+2:pos], 'little', signed=True)
                if offset >= 0 and not offset % 4 and fixups.isdisjoint(range(start+op-3, field)):
                    stores[value].append(dict(field_rva=field, offset=offset))
                break
    return stores


def _tables(pe, fixups, descriptors):
    # Walk maximal runs once. Do not count overlapping candidate windows as separate tables.
    targets = {}
    boundaries = set()
    code = [(start, start+len(data)) for start, data in pe.code]
    for start, data in _data(pe):
        boundaries.add(start)
        for field in fixups:
            if field % 4 or not start <= field <= start+len(data)-4:
                continue
            target = struct.unpack_from('<I', data, field-start)[0]-pe.base
            if any(lo <= target < hi for lo, hi in code):
                targets[field] = target
    result = []
    stores = _stores(pe, fixups, targets)
    for rva in sorted(targets):
        if rva-4 in targets and rva not in boundaries:
            continue
        slots, references = [], []
        field = rva
        while field in targets and (field == rva or field not in boundaries):
            references.extend(dict(entry, slot=len(slots)) for entry in stores.get(field, ()))
            slots.append(targets[field])
            field += 4
        row = dict(rva=rva, slots=slots, name=None, offset=None, stores=references, basis='relocated-run')
        if rva not in boundaries and rva-4 in fixups:
            try:
                root, offset, hierarchy = _hierarchy(pe, fixups, descriptors, rva)
            except ValueError:
                pass
            else:
                desc = descriptors[root]
                desc['hierarchies'].append(hierarchy)
                row.update(name=desc['name'], descriptor_rva=root, offset=offset,
                           locator_rva=hierarchy['locator_rva'], basis='rtti')
        if row['name'] or len(slots) >= 2:
            result.append(row)
    return result


def tables(pe, fixups):
    """Return reproducible slot runs, keeping untyped candidates anonymous."""
    return _tables(pe, fixups, _descriptors(pe, fixups))


def inspect(pe):
    """Private, JSON-ready observations from one parsed PE. Addresses are image RVAs."""
    fixups = highlow(pe) if pe._directory(5)[0] else set()
    paths = _paths(pe)
    assertions = []
    for start, data in pe.code:
        for field in sorted(fixups):
            if start <= field <= start+len(data)-4:
                target = struct.unpack_from('<I', data, field-start)[0]-pe.base
                if target in paths:
                    paths[target]['xrefs'].append(field)
                    try:
                        assertions.append(_assertion(pe, fixups, paths[target], field))
                    except ValueError:
                        continue
    descriptors = _descriptors(pe, fixups)
    runs = _tables(pe, fixups, descriptors)
    for desc in descriptors.values():
        choices = {tuple(b['name'] for b in h['entries'] if b['depth'] == 1)
                   for h in desc['hierarchies']}
        desc['bases'] = list(choices.pop()) if len(choices) == 1 else []
    code, data = {}, {}
    for name, rva in sorted(pe.exports.items()):
        dest = code if any(s <= rva < s+len(blob) for s, blob in pe.code) else data
        dest[name] = rva
    return dict(paths=list(paths.values()), assertions=assertions, types=list(descriptors.values()),
                tables=runs, exports=code, data_exports=data, highlow=len(fixups))


def _images(config):
    settings, pairs = editor_units._mapping(config)
    source = config.data['sources']['editor']
    spec = settings['sources']['editor']
    if any(source[k] != spec[k] for k in ('kind', 'size', 'sha256', 'select')):
        raise ReconError('editor index: changed installer identity')
    expected = extract.read_lock(config.root/'targets/sources/editor.lock')
    output = config.root/source['output']
    if not output.is_dir() or any(not (output/name).is_file() for name in expected):
        extract.run(config, 'editor')
    else:
        extract.run(config, 'editor', check=True)
    pins = editor_units.read(config)
    for name, (size, stamp) in expected.items():
        if not _IMAGE.fullmatch(name):
            continue
        if size > 32 << 20:
            raise ReconError('editor index: oversized editor image')
        program, row = pairs.get(name.lower(), (None, None))
        if row and pins.get(program, {}).get('editor', {}).get('sha256') != stamp:
            raise ReconError('editor index: paired identity changed')
        yield 'editor', program, name, b''.join(editor_units._cached_image(output, name, size, stamp))
        if row:
            if not 0 < int(row['size']) <= 32 << 20:
                raise ReconError('editor index: oversized retail image')
            path = config.original(program)
            yield 'retail', program, row['file'], b''.join(editor_units._cached_image(
                path.parent, path.name, int(row['size']), row['sha256']))


def build(config):
    """Under the coordinator lock, validate the full extraction and retail inventory."""
    images, totals = [], Counter()
    for kind, program, name, data in _images(config):
        result = inspect(_Image(data))
        images.append(dict(kind=kind, program=program, name=name, sha256=sha256(data).hexdigest(), **result))
        totals[kind] += 1
        for key in ('paths', 'assertions', 'types', 'tables', 'exports', 'data_exports'):
            totals[key] += len(result[key])
        totals['references'] += sum(len(row['xrefs']) for row in result['paths'])
        totals['slots'] += sum(len(row['slots']) for row in result['tables'])
        totals['store_references'] += sum(len(row['stores']) for row in result['tables'])
        totals['rtti_tables'] += sum(row['basis'] == 'rtti' for row in result['tables'])
        totals['without_relocations'] += not result['highlow']
    if totals['editor'] != 13 or totals['retail'] != 11:
        raise ReconError('editor index: incomplete editor and retail inventory')
    return dict(version=1, images=images, summary=dict(totals))
