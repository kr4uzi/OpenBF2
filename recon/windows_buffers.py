"""Cross-check paired network-buffer getters and their callees in two originals.

Discovery uses the named Linux methods, common header declarations and the
linked PE only. A missing family member or conflicting observations leave the
whole pair open. No fixture addresses, object code or comparison scores.
"""
from collections import Counter, defaultdict
import re

from . import retail_calls, retail_dispatch
from .retail_event import require
from .type_evidence import key, unique


CLASSES = ('MapInfo', 'DemoAvailableInfo')
ROLES = ('getNetBuffer', 'getNetBufferSize', 'updateNetBuffer')


def _declarations(header, owner):
    text = re.sub(r'//[^\n]*|/\*.*?\*/', '', header.decode(), flags=re.S)
    body = unique(re.findall(r'\bclass\s+'+owner+r'\s*\{([^{}]+)\}\s*;', text), 'buffer class')
    require(re.search(r'namespace\s+dice\s*\{\s*namespace\s+hfe\s*\{\s*class\s+'+owner+r'\b', text),
            'unexpected buffer namespace')
    result = {}
    for role in ROLES:
        row = unique(list(re.finditer(r'\b'+role+r'\b', body)), 'buffer declaration')
        access = re.findall(r'\b(private|public|protected)\s*:', body[:row.start()])
        prefix = body[:row.start()].strip().split(';')[-1].split(':')[-1].strip()
        kind = {'const void*': 'PBX', 'int': 'H', 'unsigned int': 'I', 'void': 'X'}.get(' '.join(prefix.split()))
        require(access and access[-1] in ('public', 'private') and
                re.match(r'\s*\(\s*\)\s*;', body[row.end():]) and
                kind in {'getNetBuffer': ('PBX',), 'getNetBufferSize': ('I', 'H'),
                         'updateNetBuffer': ('X',)}[role], 'unsupported buffer signature')
        code = 'Q' if access[-1] == 'public' else 'A'
        result[role] = f'?{role}@{owner}@hfe@dice@@{code}AE{kind}XZ'
    return result


def _linux(elf, db, owner):
    names = [f'_ZN4dice3hfe{len(owner)}{owner}{len(m)}{m}Ev' for m in ROLES]
    methods = [retail_dispatch._indexed(elf, db, name) for name in names]
    writer, data, starts = methods[2]
    addresses = Counter(fn.value for fn in elf.symtab if fn.kind == 2 and fn.section)
    require(all(fn.binding == 1 and addresses[fn.value] == 1 and len(raw) > 32
                for fn, raw, _ in methods), 'ambiguous or incomplete buffer method')
    amount = int.from_bytes(data[2:6], 'little')
    require(data.startswith(b'\x55\xba') and {1, 6} <= starts and 128 <= amount < 65536
            and any(i < 96 and data.startswith(b'\x81\xc1'+data[2:6], i) and i+6 in starts
                    for i in starts), 'unconfirmed resize constant')
    flag, vector = methods[0][1][14], methods[0][1][20]
    for index, (fn, code, boundaries) in enumerate(methods[:2]):
        site, target = unique(retail_calls.linux_calls(elf, db, fn), 'buffer getter direct call')
        # Both getters preserve this in EBX, test the same dirty byte and
        # return either vector.begin or vector.end - vector.begin.
        body = (b'\x8b\x43'+bytes([vector+4])+b'\x8b\x53'+bytes([vector])+b'\x8b\x5d\xfc\x89\xec\x29\xd0\x5d\xc3'
                if index else b'\x8b\x43'+bytes([vector])+b'\x8b\x5d\xfc\x89\xec\x5d\xc3\x8d\x74\x26\x00')
        require(target == writer.value and {9, 12, 16, 18} <= boundaries and 0 < flag < vector <= 123
                and code[:9] == b'\x55\x89\xe5\x83\xec\x08\x89\x5d\xfc'
                and code[9:16] == b'\x8b\x5d\x08\x80\x7b'+bytes([flag, 0])
                and code[16:18] == bytes([0x75, len(body)]) and code[18:site-fn.value] == body+b'\x89\x1c\x24'
                and code[site-fn.value+5:] == bytes([0xeb, (18-len(code)) & 255]),
                'unsupported Linux buffer getter')
    return (amount, vector-flag), [fn for fn, _, _ in methods]


def _getters(pe):
    # Supported thiscall forms. The conditional branch skips the complete
    # call. Trace each whole function independently, without inferring a
    # boundary from the next function or from alignment bytes.
    groups = defaultdict(lambda: [[], []])
    for base, code in pe.code:
        for row in re.finditer(rb'\x56\x8b\xf1\x80\x7e(.)\x00\x74\x05\xe8....\x8b([\x46\x4e])(.)', code, re.S):
            flag, vector = row[1][0], row[3][0]
            sized = int(row[2] == b'\x4e')
            rva = base+row.start()
            if not 0 < flag < vector <= 123:
                continue
            tail = (b'\x85\xc9\x75\x04\x33\xc0\x5e\xc3\x8b\x46'+bytes([vector+4])+b'\x2b\xc1\x5e\xc3'
                    if sized else b'\x5e\xc3')
            if not code.startswith(tail, row.end()):
                continue
            flow = retail_calls.trace(pe, rva)
            _, writer = unique(flow['calls'], 'Windows buffer call')
            require(flow['size'] == flow['covered'] == len(row[0])+len(tail) and not flow['stack_bytes'],
                    'unsupported Windows buffer flow')
            groups[writer, flag, vector][sized].append((rva, flow['size']))
    return groups


def _prefix(pe, entry, flag, vector):
    # Keep the receiver in ESI / EBX and pass its vector member in ECX.
    # The MSVC vector has an extra word preceding begin.
    raw = pe.read_range(entry, 32, executable=True)
    prefix = re.match(rb'\x55\x8b\xec(?:\x81\xec....|\x83\xec.)\x53\x56'
                      rb'(\x57\x8b\xf1|\x8b\xd9\x57)\x6a\x00\x8d(..)\x68(....)', raw, re.S)
    require(prefix, 'unsupported resize prologue')
    esi = prefix[1][0] == 0x57
    offset = vector-4
    call_register = b'\x8b\xcf' if esi else b'\x8b\xce\x89\x5d\xf8'
    require(prefix[2] == bytes([0x7e if esi else 0x73, offset]) and offset > flag
            and raw.startswith(call_register+b'\xe8', prefix.end()), 'unexpected vector receiver')
    return (int.from_bytes(prefix[3], 'little'), offset-flag), bytes([0xc6, 0x46 if esi else 0x43, flag, 0])


def _writer(pe, entry, clear):
    """Contiguous reachable flow, allowing one aligned identity LEA before a loop."""
    data = next(code[entry-base:entry-base+1024] for base, code in pe.code if base <= entry < base+len(code))
    pending, seen, pos, calls, clears, returns = {0}, set(), 0, [], 0, 0
    while pending:
        if min(pending) != pos:
            require(min(pending) == pos+3 and not (entry+pos+3) % 16 and data[pos:pos+3] == b'\x8d\x49\x00',
                    'gap or overlapping branch in writer')
            pos += 3
        pending.remove(pos)
        seen.add(pos)
        raw = data[pos:pos+15]
        require(raw, 'writer exceeds bound')
        if raw.startswith(b'\xc1\xe8\x03'):
            size = 3
        elif raw.startswith(b'\x0f\xbe\x14\x30'):
            size = 4
        else:
            try:
                size = retail_calls._length(raw)
            except IndexError:
                raise ValueError('truncated writer operand') from None
        require(len(raw) >= size, 'truncated writer')
        op, ins = raw[0], raw[:size]
        require(op != 0xc2 and (op != 0xff or raw[1] & 0x38 == 0x10), 'unexpected writer cleanup or jump')
        if op == 0xe8:
            target = retail_calls._target(entry+pos, ins)
            pe.read_range(target, 1, executable=True)
            calls.append(target)
        if op in (0xe9, 0xeb) or 0x70 <= op <= 0x7f or op == 0x0f and 0x80 <= raw[1] <= 0x8f:
            dest = retail_calls._target(pos, ins, 1 if size == 2 else 4)
            if dest not in seen:
                pending.add(dest)
        clears += ins == clear
        returns += op == 0xc3
        pos += size
        if op not in (0xc3, 0xe9, 0xeb):
            pending.add(pos)
    require(returns and clears == returns and len(calls) >= 6
            and all(not entry <= dst < entry+pos for dst in calls), 'unconfirmed writer body')
    bits = unique([dst for dst, count in Counter(calls).items() if count >= 4], 'repeated writer call')
    require(len({calls[0], calls[1], bits}) == 3, 'overlapping helper roles')
    return (entry, pos), (calls[0], calls[1], bits)


def discover(elf, db, pe, files):
    groups = defaultdict(list)
    for (writer, flag, vector), pair in _getters(pe).items():
        try:
            discriminator, clear = _prefix(pe, writer, flag, vector)
        except ValueError:
            continue
        groups[discriminator].append((writer, clear, pair))
    found, helpers, writers = {}, set(), set()
    for owner in CLASSES:
        names = _declarations(files['Game/'+owner+'.h'], owner)
        identity, methods = _linux(elf, db, owner)
        writer, clear, pair = unique(groups[identity], 'matching resize and dirty-flag offset for '+owner)
        body, calls = _writer(pe, writer, clear)
        helpers.add(calls)
        writers.add(writer)
        ranges = [unique(rows, 'buffer getter') for rows in pair]+[body]
        require(all(not rva % 16 for rva, _ in ranges), 'unaligned buffer procedure')
        for role, fn, (rva, size) in zip(ROLES, methods, ranges):
            found[key(fn)] = dict(name=names[role], linux_name=fn.name, rva=rva, size=size,
                                  evidence=f'Paired getters call RVA {writer}, resize {identity[0]}, '
                                           f'dirty-to-vector delta {identity[1]}, three shared direct targets.')
    require(len(writers) == 2 and len(helpers) == 1 and len(found) == 6, 'conflicting buffer families')
    return found
