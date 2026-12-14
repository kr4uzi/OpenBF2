"""Raw, same-offset image agreement. This diagnostic has no production score."""
from datetime import date
from hashlib import sha256
import re

from .config import ReconError
from .identify import ELFFile, Reader


_OTHER = 'Other file bytes'
_CHUNK = 1024 * 1024
# Section strings are arbitrary input. Publish only conventional names, never
# paths, source identifiers or other strings embedded in the original image.
_NAMES = frozenset("""
    .text .rodata .data .data.rel.ro .tdata .init .fini .init_array .fini_array
    .ctors .dtors .jcr .comment .interp .dynamic .hash .gnu.hash .gnu.version
    .gnu.version_r .gnu.version_d .note.ABI-tag .note.gnu.build-id .note.gnu.property
    .rel.dyn .rel.plt .rela.dyn .rela.plt .got .got.plt .plt .plt.got .plt.sec
    .dynsym .dynstr .shstrtab .strtab .symtab .eh_frame .eh_frame_hdr .gcc_except_table
    .debug_aranges .debug_pubnames .debug_info .debug_abbrev .debug_line .debug_str
    .debug_ranges .debug_frame .debug_loc .debug_pubtypes
    .rdata .xdata .pdata .idata .edata .reloc .rsrc .tls .CRT .debug .sxdata
""".split())


def _require(condition, reason='inconsistent linked image data'):
    if not condition:
        raise ValueError(reason)


def _sections(data):
    """Use file coordinates only. Memory sizes and virtual addresses are irrelevant."""
    if data.startswith(b'\x7fELF'):
        image = ELFFile(data)
        for section in image.sections:
            if section[1] not in (0, 8) and section[5]:  # SHT_NULL and SHT_NOBITS have no payload
                yield section[4], section[5], image.section_name(section)
    elif data.startswith(b'MZ') and len(data) >= 64:
        reader = Reader(data)
        pe, = reader.unpack('I', 0x3c)
        if data[pe:pe+4] != b'PE\0\0':
            return
        count, = reader.unpack('H', pe+6)
        optional, = reader.unpack('H', pe+20)
        table = pe+24+optional
        reader.take(table, count*40)
        for i in range(count):
            name, size, offset = reader.unpack('8s8xII', table+i*40)
            if size and offset:
                yield offset, size, name.split(b'\0')[0].decode('ascii', 'replace')


def _spans(data):
    try:
        sections = sorted(_sections(data))
    except ReconError:
        raise ValueError('invalid original section table') from None
    seen = set()
    cursor = 0
    for index, (offset, size, name) in enumerate(sections, 1):
        _require(cursor <= offset < offset+size <= len(data),
                 'overlapping or out-of-range original sections')
        if cursor < offset:
            yield cursor, offset, _OTHER
        if name not in _NAMES or name in seen:
            name = f'Section {index}'
        seen.add(name)
        cursor = offset + size
        yield offset, cursor, name
    if cursor < len(data):
        yield cursor, len(data), _OTHER


def compare_image(original, rebuilt, row, today):
    """Partition the pinned original and compare all bytes at the same file offsets."""
    _require(rebuilt.is_file() and not rebuilt.samefile(original), 'supply a separate rebuilt linked file')
    with original.open('rb') as source:
        data = source.read(row['size']+1)
    _require(len(data) == row['size'] and sha256(data).hexdigest() == row['sha256'], 'wrong original')
    rebuilt_hash = sha256()
    sections = {}
    size = 0
    with rebuilt.open('rb') as stream:
        for start, end, name in _spans(data):
            bucket = sections.setdefault(name, dict(name=name, total=0, equal=0))
            bucket['total'] += end-start
            for offset in range(start, end, _CHUNK):
                left = data[offset:min(end, offset+_CHUNK)]
                right = stream.read(len(left))
                rebuilt_hash.update(right)
                size += len(right)
                bucket['equal'] += len(left) if left == right else sum(x == y for x, y in zip(left, right))
        # Extra rebuilt bytes affect the whole-file denominator and digest only.
        while chunk := stream.read(_CHUNK):
            rebuilt_hash.update(chunk)
            size += len(chunk)
    _require(size, 'empty linked image')
    if _OTHER in sections:
        sections[_OTHER] = sections.pop(_OTHER)
    item = dict(original=row['sha256'], sha256=rebuilt_hash.hexdigest(), size=size,
                equal=sum(s['equal'] for s in sections.values()), day=today, sections=list(sections.values()))
    validate(row, item)
    return item


def validate(row, item):
    """Check public counts and labels without reading private binaries."""
    _require(isinstance(item, dict) and item.keys() == {'original', 'sha256', 'size', 'equal', 'day', 'sections'})
    _require(isinstance(row, dict) and type(row.get('size')) is int and row['size'] > 0
             and item['original'] == row.get('sha256'))
    for key in ('original', 'sha256'):
        _require(isinstance(item[key], str) and re.fullmatch('[0-9a-f]{64}', item[key]))
    _require(type(item['size']) is int and item['size'] > 0
             and type(item['equal']) is int and 0 <= item['equal'] <= min(row['size'], item['size'])
             and (item['original'] == item['sha256']) == (item['equal'] == item['size'] == row['size'])
             and isinstance(item['day'], str) and date.fromisoformat(item['day']).isoformat() == item['day'])
    _require(isinstance(item['sections'], list))
    total = equal = 0
    names = set()
    for index, section in enumerate(item['sections'], 1):
        _require(isinstance(section, dict) and section.keys() == {'name', 'total', 'equal'})
        name = section['name']
        _require(isinstance(name, str) and name not in names and _OTHER not in names
                 and (name in _NAMES or name in (_OTHER, f'Section {index}')))
        names.add(name)
        _require(type(section['total']) is int and type(section['equal']) is int
                 and section['total'] > 0 and 0 <= section['equal'] <= section['total'])
        total += section['total']
        equal += section['equal']
    _require(total == row['size'] and equal == item['equal'])
