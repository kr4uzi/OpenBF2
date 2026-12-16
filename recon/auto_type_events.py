"""Typed scalar reads and inline event registry lookups in isolated ia32 trials."""
from hashlib import sha256
import re

from . import auto_returns, auto_serialization as serial, auto_slots, comparison, retail_calls, source, type_evidence
from .config import ReconError


# Bind both known shared declarations, including the separate return-type trial.
_HEADERS = {'1047c490bb65665a4946151f3b855eac02364f393c8a2591032cf08af8a96bab',
            'f649d8808aec0ebde6bc150ffe4a8ca083474f1d28ea026017a0c3233a370678'}
_BASE = auto_returns.BASE
_WRITER = '_ZN4dice3hfe2io9BitStream9writeBitsEPKvj'
_DECL = 'unsigned int gameEventTypeIdBitCount();'
_REGISTRY = 'extern GameEventRegistry* gameEventRegistry;'
_INLINE = '''
inline unsigned int gameEventTypeIdBitCount()
{
    const unsigned int highest = gameEventRegistry->getHighestEventId();
    unsigned int bits = 0;
    while (bits < 32 && highest > (1u << bits) - 1u)
        ++bits;
    return bits;
}
'''
_SUCCESS = '''    if (!stream->hasError())
        return true;
    stream->clearError();
    return false;'''
_ERROR = '''    if (stream->hasError())
    {
        stream->clearError();
        return false;
    }
    return true;'''


def _width(code, registry):
    """Virtual getType, save result, load highest ID, count bits and supply width."""
    return (code[20:29] == bytes.fromhex('ff5018 31c9 8945f0 a1')
            and code[29:33] == registry.to_bytes(4, 'little')
            and code[33:62] == bytes.fromhex('8b5020 83fa00 7611 bb01000000 6690 '
                                             '41 89d8 d3e0 48 39c2 77f6 894c2408'))


def _body(text, marker, cls, method):
    begin, end = '/* recon:'+marker+' */', '/* end:'+marker+' */'
    comments = {m[0] for m in source.MASK.finditer(text) if m[0].startswith('/*')}
    if text.count(begin) != 1 or text.count(end) != 1 or not {begin, end} <= comments:
        return
    signature, _, tail = text.partition(begin)
    if not signature.rstrip().endswith('bool '+cls+'::'+method+'(io::BitStream* stream)'):
        return
    body, _, _ = tail.partition(end)
    body = comparison.body_bytes(body.encode()).decode()
    if method == 'deSerialize':
        return body
    if (body.startswith('{\n    int type = getType();\n    stream->writeBits(&type, gameEventTypeIdBitCount());')
            and body.count(_SUCCESS) == 1 and body.endswith(_SUCCESS+'\n}')):
        return body.replace(_SUCCESS, _ERROR)


_TYPED = '182bb1ea272f2fa657dd6b97ec06b1ff507a16f9e77af282cefa765e8b9de908'
_START = b'    unsigned int readUnsigned('
_END = b'    bool hasError()'


def _typed(original):
    canonical = serial._stream_header(original)
    helpers = canonical[canonical.index(_START):canonical.index(b'    void readSigned(')]
    candidate = original.replace(_END, helpers+_END)
    if sha256(candidate).hexdigest() != _TYPED:
        raise ValueError('unexpected typed stream declaration')
    return candidate


def original_header(data):
    # The shared production projection already includes these same methods.
    if sha256(data).hexdigest() != _TYPED:
        return data
    original = data[:data.index(_START)]+data[data.index(_END):]
    if sha256(original).hexdigest() != serial._STREAM_SHA or _typed(original) != data:
        raise ValueError('different isolated stream header')
    return original


def cleanup_target(item):
    return item['symbol'] == '33:55405' and item['unit'] == '33:249'


def _cleanup(item, body):
    # Recognize one checked, already equivalent source body. Never introduce
    # a volatile access or generalize its removal to a different expression.
    if (cleanup_target(item) and sha256(body.encode()).hexdigest()
            == 'd8220f7092bd5a4b6a322a9aa70f6236ff5f1c00dd16b1ebabfa62f11730f204'):
        return body.replace('*static_cast<volatile int*>(&playerId)', 'static_cast<unsigned char>(playerId)')


def _reader(body, code):
    # Full-word stack result followed by narrowing the store to the member.
    field = re.fullmatch(r'\{\s+int (\w+) = 0;\s+stream->readBits\(&\1, (8|16)\);\s+'
                         r'(m_\w+) = static_cast<unsigned (char|short)>\(\1\);\s+(.*)\n\}',
                         body, re.ASCII | re.S)
    if not field or field[5] not in (_SUCCESS.strip(), _ERROR.strip(), _ERROR.strip().replace('\n    {', ' {')):
        return
    width = int(field[2])
    kind, store = ('char', '88500c') if width == 8 else ('short', '6689500c')
    if (len(code) != 87 or field[4] != kind or code[:2] != b'\x55\xb8'
            or int.from_bytes(code[2:6], 'little') != width
            or not code[43:].startswith(bytes.fromhex('8b55f8 8b4508 '+store+' 807b1c00 74'))):
        return
    return ('{\n    '+field[3]+' = static_cast<unsigned '+kind+'>(stream->readUnsigned('
            +field[2]+'));\n\n'+_ERROR+'\n}')


_FIELD = re.compile(
    r'\s+int ([a-z]\w*) = 0;\s+stream->readBits\(&\1, (1|8|16|32)\);\s+'
    r'(m_\w+) = (\1|\(\1 == 1\)|static_cast<unsigned (?:char|short|int)>\(\1\));', re.ASCII)


def _read_sites(code):
    # The word-sized second store adds a one-byte operand-size prefix.
    if len(code) == 167:
        return (40, 77, 115 if code[85] == 0x66 else 114)
    return {135: (44, 81), 158: (40, 77, 114), 199: (40, 77, 114, 151)}.get(len(code), ())


def scalar_reader(body, code, calls, address, target):
    """Try a separate decoded value for each observed scalar read. No declaration changes."""
    sites = _read_sites(code)
    if (not sites or calls != [(address+offset, target) for offset in sites]
            or not body.startswith('{') or not body.endswith('}') or '\\' in body or '??' in body):
        return
    text = re.sub(r'//[^\n]*', '', body)
    used = {'stream'}
    start, pos = 0, 1
    result = ['{']
    for n, offset in enumerate(sites):
        field = _FIELD.match(text, pos)
        if not field:
            return
        name, bits, member, expr = field.groups()
        raw = name+'Bits'
        if used.intersection((name, raw, member)):
            return
        used.update((name, raw, member))
        pos = field.end()
        # The argument slot points to a separate, zero-initialized word on each call.
        slot = bytes([0xf4-4*n])
        before = code[start:offset]
        passed = b'\xc7\x45'+slot+bytes(4)+bytes.fromhex('89442404 893424')
        if (code[offset] != 0xe8 or retail_calls._target(address+offset, code[offset:offset+5]) != target
                or not before.endswith(passed) or b'\x8d\x45'+slot not in before):
            return
        # An immediate move to eax, ecx or edx precedes the width argument.
        width = int(bits).to_bytes(4, 'little')
        if not any(bytes([0x89, 0x44+8*reg, 0x24, 8]) in before.partition(bytes([0xb8+reg])+width)[2]
                   for reg in range(3)):
            return
        stores = {(1, '('+name+' == 1)'): '0f9443', (8, name): '8943', (32, name): '8943',
                  (8, 'static_cast<unsigned char>('+name+')'): '8843',
                  (16, 'static_cast<unsigned short>('+name+')'): '668943',
                  (32, 'static_cast<unsigned int>('+name+')'): '8943'}
        store = stores.get((int(bits), expr))
        start = offset+5
        after = code[start:sites[n+1] if n+1 < len(sites) else len(code)]
        load = b'\x83\x7d'+slot+b'\x01' if bits == '1' else b'\x8b\x45'+slot
        # The next width can be loaded into ecx or edx before this member store.
        if not store or not re.match(re.escape(load)+rb'(?:[\xb9\xba].\x00\x00\x00)?'
                                     +re.escape(bytes.fromhex(store))+rb'[\x0c-\x7f]', after, re.S):
            return
        kind = 'int' if bits == '32' and expr == name else 'unsigned int'
        result.extend([f'    {kind} {raw} = 0;', f'    stream->readBits(&{raw}, {bits});',
                       f'    {kind} {name} = {raw};', f'    {member} = {expr};', ''])
    if (text[pos:-1].strip() not in (_SUCCESS.strip(), _ERROR.strip())
            or bytes.fromhex('807e1c00 74') not in after):
        return
    return '\n'.join([*result, _ERROR, '}'])


def repair_reader(image, path, text, report):
    """Offer a body for one differing, marked event reader in a fresh owner report."""
    from . import auto_startup
    event = re.fullmatch(r'src/Game/GameEvents/(\w+Event)\.cpp', path, re.ASCII)
    if (not event or image is None or report.get('program_sha256') != serial.PROGRAM_SHA
            or sha256(image.data).hexdigest() != serial.PROGRAM_SHA):
        return
    cls = event[1]
    name = f'_ZN4dice3hfe{len(cls)}{cls}11deSerializeEPNS0_2io9BitStreamE'
    try:
        owner = image.file_record(report['unit']['index'])
        if report['unit'] != dict(table=owner.table, index=owner.index, name=owner.name) or owner.name != cls+'.cpp':
            return
        row, = [r for r in report['checks'] if r['check'] == 'functions' and r['name'] == name]
        fn = row['function']
        symbol = image.function(name)
        original = dict(table=symbol.table, index=symbol.index, address=symbol.value)
        if (row['state'] != 'different' or fn['state'] != 'different' or fn['original'] != original
                or fn['name'] != name or fn['original_size'] != symbol.size or symbol.binding != 1):
            return
        marker = f'slot_{symbol.table}_{symbol.index}'
        expected = '// Target dice::hfe::'+cls+'::deSerialize\n'
        if not auto_slots.declarations(text, marker, '').startswith(expected):
            return
        body = _body(text, marker, cls, 'deSerialize')
        if not body:
            return
        code = auto_startup._code(image, symbol)
        target = image.function('_ZN4dice3hfe2io9BitStream8readBitsEPvj').value
        calls = [(symbol.value+i, retail_calls._target(symbol.value+i, code[i:i+5])) for i in _read_sites(code)]
        changed = scalar_reader(body, code, calls, symbol.value, target)
        if changed:
            start = text.index(body, text.index('/* recon:'+marker+' */'))
            updated = text[:start]+comparison.body_bytes(changed.encode()).decode()+text[start+len(body):]
            return f'{symbol.table}:{symbol.index}', updated
    except (KeyError, ValueError, ReconError):
        return


def propose(plan, item, files, headers, evidence, symbol, calls, image, base, *, exact=False):
    method = re.fullmatch(r'dice::hfe::(\w+Event)::(serialize|deSerialize)\(dice::hfe::io::BitStream\*\)',
                          item['prototype'], re.ASCII)
    if (not method or not base or base['type'] != 'dice::hfe::GameEvent'
            or set(base['changes']) != {_BASE} or sha256(headers[_BASE].encode()).hexdigest() not in _HEADERS):
        return
    primary = evidence['table']['groups'][0]
    slots = primary['slots']
    reader = method[2] == 'deSerialize'
    if (primary['subobject_offset'] or len(slots) != 13 or len(slots[6]['targets']) != 1
            or slots[11 if reader else 12]['targets'] != [{'symbol': item['symbol'], 'name': symbol.name}]):
        return
    path = plan['units'][item['unit']]
    marker = plan['description']['units'][item['unit']]['bodies'][item['symbol']]
    body = _body(files[path], marker, method[1], method[2])
    if not body:
        return
    code = image.bytes(symbol.section, symbol.value-image.section(symbol.section).address, symbol.size)
    cleaned = _cleanup(item, body)
    if exact and not (reader and cleaned):
        return
    if reader:
        target = image.function('_ZN4dice3hfe2io9BitStream8readBitsEPvj')
        changed = _reader(cleaned or body, code)
        if (not changed or calls != [(symbol.value+38, target.value)]
                or sha256(headers[serial.STREAM].encode()).hexdigest() != serial._STREAM_SHA):
            return
        stream = _typed(headers[serial.STREAM].encode()).decode()
        return dict(base, kind='event-inline-read', body=changed,
                    changes=base['changes'] | {serial.STREAM: stream})
    getter = evidence['signatures'][slots[6]['targets'][0]['name']]
    if (getter['state'] != 'resolved' or getter['aliases'] or getter['method'] != 'getType'
            or getter['parameters'] or not getter['const'] or getter['owner'] != 'dice::hfe::'+method[1]):
        return
    registry = type_evidence.unique([s for s in image.symtab if s.kind == 1 and s.size == 4
                                     and s.section and s.name == '_ZN4dice3hfe17gameEventRegistryE'],
                                    'event registry')
    target = image.function(_WRITER)
    if not _width(code, registry.value) or len(calls) < 2 or any(addr != target.value for _, addr in calls):
        return
    header = base['changes'][_BASE]
    if header.count(_DECL) != 1 or header.count(_REGISTRY) != 1:
        return
    changed = header.replace(_DECL, 'inline '+_DECL).replace(_REGISTRY, _REGISTRY+'\n'+_INLINE)
    return dict(kind='event-registry-inline', type=base['type'], changes={_BASE: changed}, body=body,
                unresolved=base['unresolved']+['The registry maps and writer return type remain hypotheses.'])
