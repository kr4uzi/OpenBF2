"""Find second witnesses in an i386 PE without using proposed addresses.

These are comparisons against compiler output. They can corroborate a
location hypothesis, never supply a trusted procedure record.
"""
from collections import Counter, defaultdict
import struct

from . import editor_index, retail_calls
from .retail_event import require


def flow(data):
    """Independent bounded traversal. No proposed length or following symbol."""
    pending, seen, calls, returns = {0}, set(), {}, set()
    end = 0
    while pending:
        pos = min(pending)
        pending.remove(pos)
        require(pos == end or pos == end+3 and pos % 16 == 0 and data[end:pos] == b'\x8d\x49\x00',
                'unaccounted gap or branch inside instruction')
        seen.add(pos)
        raw = data[pos:pos+15]
        require(raw and pos < 1024, 'unbounded procedure')
        op = raw[0]
        if raw.startswith((b'\xc1\xe9\x02', b'\xc1\xe8\x03')) or (
                op == 1 and len(raw) >= 3 and raw[1] & 0xc7 in (0x42, 0x46)):
            size = 3
        elif raw.startswith(b'\x0f\xbe\x14\x30'):
            size = 4
        elif raw.startswith((b'\xf3\xa4', b'\xf7\xd9')):
            size = 2
        else:
            try:
                size = retail_calls._length(raw)
            except IndexError:
                raise ValueError('truncated operand') from None
        end = pos+size
        require(size <= len(raw) and end <= 1024, 'truncated instruction')
        if op in (0xc3, 0xc2):
            returns.add(int.from_bytes(raw[1:size], 'little'))
            continue
        require(op != 0xff or raw[1] & 0x38 == 0x10, 'indirect jump')
        if op == 0xe8:
            calls[pos+1] = end+int.from_bytes(raw[1:5], 'little', signed=True)
        if op in (0xe9, 0xeb) or 0x70 <= op < 0x80 or op == 0x0f and 0x80 <= raw[1] < 0x90:
            target = end+int.from_bytes(raw[1 if size == 2 else size-4:size], 'little', signed=True)
            if target not in seen:
                pending.add(target)
        if op not in (0xe9, 0xeb):
            pending.add(end)
    require(len(returns) == 1, 'no consistent return cleanup')
    return end, returns.pop(), calls


def _tables(obj):
    """Read complete .rdata vftables only from an already parsed COFF object."""
    data = obj.data
    _, offset, count = struct.unpack_from('<H4xII', data, 2)
    symbols, groups = {}, defaultdict(list)
    index = 0
    while index < count:
        raw, value, section, typ, storage, aux = struct.unpack_from('<8sIhHBB', data, offset+18*index)
        if raw[:4] == bytes(4):
            start = offset+18*count+int.from_bytes(raw[4:], 'little')
            raw = data[start:data.index(0, start)]
        label = raw.rstrip(b'\0').decode('latin1')
        symbols[index] = label, typ, storage
        if section > 0:
            groups[section].append((label, value, typ, storage, aux))
        index += aux+1
    counts = Counter(name for name, _, _ in symbols.values())
    for section, entries in groups.items():
        names = [name for name, value, typ, storage, aux in entries
                 if name.startswith('??_7') and (value, typ, storage, aux) == (0, 0, 2, 0)]
        if (len(names) != 1 or counts[names[0]] != 1 or len(entries) != 2
                or ('.rdata', 0, 0, 3, 1) not in entries):
            continue
        label, size, start, rel, n, flags = struct.unpack_from('<8s8xIII4xH2xI', data, 20+40*(section-1))
        if (label.rstrip(b'\0') != b'.rdata' or flags != 0x40401040 or not 6 <= n <= 128
                or size != n*4 or data[start:start+size] != bytes(size)):
            continue
        slots = []
        for i in range(n):
            off, target, kind = struct.unpack_from('<IIH', data, rel+10*i)
            if off != 4*i or kind != 6:
                break
            name, typ, storage = symbols[target]
            slots.append(name if typ == 32 and storage == 2 and counts[name] == 1 else None)
        if len(slots) == n:
            yield names[0], slots


def pointers(pe, fixups):
    """Aligned HIGHLOW address fields in file-backed, read-only data."""
    result = {}
    for start, data in editor_index._data(pe):
        for field in fixups:
            if not field % 4 and start <= field <= start+len(data)-4:
                addr = struct.unpack_from('<I', data, field-start)[0]-pe.base
                if any(lo <= addr < lo+len(code) for lo, code in pe.code):
                    result[field] = addr
    return result


def _anchor(fn):
    if not fn or fn.relocations or not 3 <= len(fn.code) <= 48:
        return False
    try:
        size, _, calls = flow(fn.code)
        return size == len(fn.code) and not calls
    except ValueError:
        return False


def projections(pe, obj, functions, fields):
    """Withhold the selected slot and every slot with its body from selection."""
    for label, slots in _tables(obj):
        anchors = {i: functions[name].code for i, name in enumerate(slots) if _anchor(functions.get(name))}
        if len(set(anchors.values())) < 4:
            continue
        support = defaultdict(dict)
        for block, raw in pe.code:
            for field, entry in fields.items():
                if not block <= entry < block+len(raw) or entry % 16:
                    continue
                for i, code in anchors.items():
                    if raw.startswith(code, entry-block):
                        support[field-4*i][i] = code
        windows = [(start, hits) for start, hits in support.items()
                   if len(hits) >= 4 and all(start+4*i in fields for i in range(len(slots)))]
        for i, name in enumerate(slots):
            if name not in functions or slots.count(name) != 1:
                continue
            choices = []
            for start, hits in windows:
                bodies = {code for j, code in hits.items() if j != i and code != functions[name].code
                          and fields[start+4*j] != fields[start+4*i]}
                if len(bodies) >= 4 and sum(map(len, bodies)) >= 16:
                    choices.append(dict(vftable=label, table_rva=start, slot=i, anchors=len(bodies),
                                        rva=fields[start+4*i]))
            if choices:
                yield name, choices


def caller(pe, fn, fixups):
    """One IA32 byte-test substitution. All other bytes except REL32 must agree."""
    if len(fn.relocations) != 1 or not 18 <= len(fn.code) <= 64:
        return
    rel, = fn.relocations
    if (rel.kind != 20 or rel.addend or not rel.target_external or not rel.target_procedure
            or rel.offset != 11 or not fn.code.startswith(b'\x56\x8b\xf1\x8a\x46')
            or fn.code[6:11] != b'\x84\xc0\x74\x05\xe8'):
        return
    # ESI preserves this. mov al,[esi+d]; test al,al and cmp byte [esi+d],0
    # feed the same zero branch. Only supported tails overwrite EAX.
    tail = fn.code[15:]
    if not (len(tail) == 5 and tail.startswith(b'\x8b\x46') and tail.endswith(b'\x5e\xc3')
            or len(tail) == 18 and tail.startswith(b'\x8b\x4e')
            and tail[3:13] == b'\x85\xc9\x75\x04\x33\xc0\x5e\xc3\x8b\x46'
            and tail[-4:] == b'\x2b\xc1\x5e\xc3'):
        return
    variant = fn.code[:3]+b'\x80\x7e'+fn.code[5:6]+b'\0\x74\x05\xe8'
    hits = []
    for base, data in pe.code:
        for prefix in (variant, fn.code[:11]):
            pos = data.find(prefix)
            while pos >= 0:
                after = pos+len(prefix)+4
                if data.startswith(tail, after) and not (base+pos) % 16:
                    hits.append((base+pos, data[pos:after+len(tail)], len(prefix)))
                pos = data.find(prefix, pos+1)
    if len(hits) == 1:
        start, data, operand = hits[0]
        size, cleanup, calls = flow(data)
        if (size == len(data) and not cleanup and len(calls) == 1 and operand in calls
                and not any(field in fixups for field in range(start-3, start+size))):
            target = start+calls[operand]
            pe.read_range(target, 1, executable=True)
            return dict(caller=fn.name, rva=start, site_rva=start+operand-1, target=rel.target,
                        target_rva=target, coff_offset=rel.offset)
