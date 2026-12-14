"""Provisional dedicated-server ranges derived before opening any candidate object.

Use the supported primary IStream prefix and independently checked secondary
prefix. Extend only through the named Linux MemStream virtuals, stopping at
the destructor pair in the primary group. Never infer size from the next slot.
"""
from collections import Counter
from contextlib import closing
from hashlib import sha256

from . import (correspondence, disasm, editor_index, retail, retail_calls, retail_dispatch,
               retail_stream_secondary, retail_streams, retail_tables, type_declarations)
from .retail_event import Cursor, require
from .type_evidence import TypeEvidence, key, unique


HEADER = 'IO/Stream/MemStream.h'
OWNER = 'dice::hfe::io::MemStream'
STEM = '4dice3hfe2io9MemStream'
# Supported 32-bit MSVC and Itanium argument spellings. The name
# substitutions are scoped to public, non-const virtuals of this class.
TYPES = {
    'void': ('X', 'v'), 'int': ('H', 'i'), 'unsigned int': ('I', 'j'), 'bool': ('_N', 'b'),
    'void*': ('PAX', 'Pv'), 'void const*': ('PBX', 'PKv'),
    'dice::hfe::io::SeekOrigin': ('W4SeekOrigin@234@', 'NS1_10SeekOriginE'),
    'dice::hfe::io::IAsyncResult*': ('PAVIAsyncResult@234@', 'PNS1_12IAsyncResultE'),
    'IAsyncResult*': ('PAVIAsyncResult@234@', None), 'IStream*': ('PAVIStream@234@', None),
}


def declarations(header):
    entries = type_declarations.analyze(header.decode())['declarations']
    cls = unique([c for c in entries if c['name'] == OWNER], 'stream class declaration')
    require(not cls['issues'], 'unresolved stream declaration')
    methods = cls['virtuals']
    result = {}
    for method in methods:
        name = method['name']
        if (method['const'] or method['access'] != 'public' or method['pure']
                or method['return_type'] not in TYPES or sum(m['name'] == name for m in methods) != 1):
            continue
        raw = method['parameters'].strip()
        args = [a.strip() for a in raw.split(',')] if raw else []
        if any(a not in TYPES or not TYPES[a][1] or a == 'void' for a in args):
            continue
        windows = '?'+name+'@MemStream@io@hfe@dice@@UAE'+TYPES[method['return_type']][0]
        windows += ''.join(TYPES[a][0] for a in args)+'@Z' if args else 'XZ'
        linux = '_ZN'+STEM+str(len(name))+name+'E'+(''.join(TYPES[a][1] for a in args) or 'v')
        result[linux] = (windows, 4*len(args))
    return result


def extent(pe, entry, cleanup):
    """Walk contiguous forward-only control flow. Every path must return."""
    data = next((code[entry-base:entry-base+512] for base, code in pe.code
                 if base <= entry < base+len(code)), b'')
    pending, pos = {0}, 0
    while pending:
        require(pos < len(data) and min(pending) == pos, 'gap or branch into an operand')
        pending.remove(pos)
        raw = data[pos:pos+15]
        op = raw[0]
        # Narrow additional forms for a word copy, trailing bytes and a
        # register addition to a member with a signed byte displacement.
        if raw.startswith(b'\xc1\xe9\x02') or op == 1 and len(raw) >= 3 and raw[1] & 0xc7 in (0x42, 0x46):
            size = 3
        elif raw.startswith((b'\xf3\xa4', b'\xf7\xd9')):
            size = 2
        else:
            try:
                size = retail_calls._length(raw)
            except IndexError:
                raise ValueError('truncated stream operand') from None
        pos += size
        require(size <= len(raw), 'truncated stream instruction')
        if op in (0xc2, 0xc3):
            require(int.from_bytes(raw[1:size], 'little') == cleanup, 'unexpected return cleanup')
            continue
        require(op not in (0xe9, 0xeb) and not (op == 0xff and raw[1] & 0x38 != 0x10),
                'unsupported jump')
        if op == 0xe8:
            target = entry+pos+int.from_bytes(raw[1:5], 'little', signed=True)
            pe.read_range(target, 1, executable=True)
        if 0x70 <= op <= 0x7f or op == 0x0f and 0x80 <= raw[1] <= 0x8f:
            pending.add(pos+int.from_bytes(raw[1 if size == 2 else 2:size], 'little', signed=True))
        pending.add(pos)
    return pos


def _seek_gap(elf, db, pe, found):
    """Explain why the one helper call cannot anchor a cdecl comparison."""
    method = elf.function('_ZN'+STEM+'4seekENS1_10SeekOriginEi')
    helper = elf.function('_ZN4dice3hfe2io8calcSeekENS1_10SeekOriginEijRj')
    _, address = unique(retail_calls.linux_calls(elf, db, method), 'Linux seek call')
    require(address == helper.value and key(method) in found, 'no sole call to calcSeek')
    caller = retail_calls.trace(pe, found[key(method)]['rva'])
    _, target = unique(caller['calls'], 'Windows seek call')
    extent(pe, target, 8)
    return key(helper), ('The sole call in the proposed Windows seek method returns with 8 bytes of '
                         'callee cleanup, inconsistent with the shared cdecl declaration.')


def _groups(evidence, pe, fixups, tables, primary):
    table = evidence.describe('_ZTVN'+STEM+'E')
    first, second = table['groups']
    counterpart = unique(retail_stream_secondary.check(
        evidence, 'MemStream', pe, fixups, primary['methods'], tables), 'secondary stream group')
    require(counterpart['state'] == 'agree', 'unconfirmed secondary stream table')
    left, right = counterpart['windows_table_rva'], primary['table_rva']
    targets = [unique(slot['targets'], 'primary stream target') for slot in first['slots']]
    pair = ['_ZN'+STEM+code+'Ev' for code in ('D1', 'D0')]
    stop = [t['name'] for t in targets].index(pair[0])
    length = len(second['slots'])
    require([t['name'] for t in targets[stop:stop+2]] == pair and stop >= 12 and length >= 12
            and left+4*length == right and len(targets) == stop+2+length-12,
            'unsupported stream group boundaries')
    cursor = Cursor(pe, fixups)
    main = retail_tables._targets(cursor, right, stop+1)
    secondary = retail_tables._targets(cursor, left, length)
    # Verify that the final primary slot reinstalls this exact pair of
    # tables before cleanup. A neighboring run alone gives no boundary.
    destructor = main[stop]
    code = pe.read_range(destructor, 23, executable=True)
    require(code[:12] == bytes.fromhex('55 8b ec 56 8b f1 8b 46 0c 50 c7 06')
            and code[16:19] == bytes.fromhex('c7 46 04')
            and cursor.pointer(destructor+12) == right and cursor.pointer(destructor+19) == left
            and second['subobject_offset'] == 4, 'unsupported stream cleanup receiver')
    retail_dispatch._operands(fixups, destructor, len(code), 12, 19)
    for i, target in enumerate(targets[:stop]):
        yield right, i, main[i], target
    for i, slot in enumerate(second['slots'][12:], 12):
        thunk = unique(slot['targets'], 'async stream thunk')
        target = targets[stop+2+i-12]
        require(thunk.get('target_name') == target['name'] and thunk.get('this_adjustment') == -4,
                'secondary role differs from Linux target')
        yield left, i, secondary[i], target


def discover(config, elf, pe, header):
    evidence = TypeEvidence(elf)
    fixups = retail_dispatch.highlow(pe)
    runs = editor_index.tables(pe, fixups)
    tables = correspondence._prefixes(runs)
    db = disasm.open_index(config, retail.LINUX, expected_sha=sha256(elf.data).hexdigest())
    require(db is not None, 'missing Linux listing')
    with closing(db):
        predictions = retail_streams.predictions(evidence, db, pe, fixups, tables, review=True)
        found, skipped = _methods(evidence, pe, fixups, tables, predictions['classes']['MemStream'], runs, header)
        try:
            sid, reason = _seek_gap(elf, db, pe, found)
            skipped[sid] = reason
        except ValueError:
            pass
        return found, skipped


def _methods(evidence, pe, fixups, tables, row, runs, header):
    elf = evidence.program
    require(row['state'] == 'proposed' and len(row['candidates']) == 1, 'ambiguous primary stream table')
    checks = retail_streams.retail_stream_checks.check(elf, pe, fixups, row['methods'], review=True)
    require(all(c['state'] == 'agree' for c in checks), 'unconfirmed capability slots')
    counts = Counter(target for run in runs for target in run['slots'])
    names = declarations(header)
    found, skipped = {}, {}
    for table, slot, rva, target in _groups(evidence, pe, fixups, tables, row):
        if target['name'] not in names:
            continue
        sid = target['symbol']
        try:
            fn = elf.function(target['name'])
            require(key(fn) == sid and evidence.methods[fn.value] == [fn] and fn.binding == 1,
                    'weak or ambiguous Linux method')
            require(counts[rva] == 1 and not rva % 16, 'shared or unaligned Windows entry')
            name, cleanup = names[fn.name]
            size = extent(pe, rva, cleanup)
            require(not any(rva+i in counts for i in range(1, size)), 'interior table target')
            found[sid] = dict(name=name, rva=rva, size=size, linux_name=fn.name,
                              evidence=f'Unique stream ID set and secondary receiver, table RVA {table}, '
                                       f'slot {slot}, contiguous return flow. Provisional.')
        except ValueError as error:
            skipped[sid] = str(error)
    return found, skipped
