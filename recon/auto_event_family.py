"""Coordinated, isolated trials for event overrides and scalar serialization."""
from hashlib import sha256
import re

from . import (auto_analysis, auto_returns, auto_serialization as serial, auto_slots, auto_type_events as events,
               build, source, type_evidence)
from .config import ReconError


CLIENT = 'event-client-return'
CLIENT_IDS = {'EnterVehicleEvent', 'ExitVehicleEvent', 'DestroyObjectEvent', 'DestroyPlayerEvent'}
REGISTRY = 'event-registry-width'
SCALAR = 'event-scalar-width'
READ = 'event-typed-fields'
DECODE = 'event-decoded-fields'
REFERENCES = 'event-field-references'
VALUES = 'event-field-values'
GROUPED = 'event-grouped-fields'
BODY_READERS = (DECODE, REFERENCES, VALUES, GROUPED)
READERS = (READ, *BODY_READERS)
_HEADER = re.compile(r'src/Game/(?:GameEvents|Common)/(\w+Event)\.h', re.ASCII)
_READER = re.compile(r'dice::hfe::(\w+Event)::deSerialize\(dice::hfe::io::BitStream\*\)', re.ASCII)
_WRITER = re.compile(r'dice::hfe::(\w+Event)::serialize\(dice::hfe::io::BitStream\*\)', re.ASCII)
METHODS = {CLIENT: (auto_returns.METHOD, 9), **dict.fromkeys(READERS, (_READER, 11)),
           REGISTRY: (_WRITER, 12), SCALAR: (_WRITER, 12)}


def slot(image, cls, index, symbol):
    """One zero-offset GameEvent base and the named override in the primary table."""
    table = auto_analysis.declaration_index(image).describe(f'_ZTVN4dice3hfe{len(cls)}{cls}E')
    primary, = table['groups']
    slots = primary['slots']
    base, = table['hierarchy'][table['type']]['bases']
    if (not primary['subobject_offset'] and len(slots) == 13 and not base['offset'] and base['public']
            and table['hierarchy'][base['type']]['name'] == '_ZTIN4dice3hfe9GameEventE'
            and slots[index]['targets'] == [dict(symbol=type_evidence.key(symbol), name=symbol.name)]):
        return slots


def _derived(text, cls):
    """Locate one direct override, skipping balanced inline constructor bodies."""
    code = source.masked(text)
    classes = list(re.finditer(r'\bclass\s+'+re.escape(cls)+r'\s*:\s*public\s+GameEvent\s*\{', code))
    declarations = list(auto_returns.DECL.finditer(code))
    if len(classes) != 1 or len(declarations) != 1:
        return
    hit, = declarations
    start = classes[0].end()
    if start > hit.start():
        return
    depth = 1
    for brace in re.findall('[{}]', code[start:hit.start()]):
        depth += 1 if brace == '{' else -1
        if depth == 0:
            return
    if depth == 1:
        return text[:hit.start(1)]+'bool'+text[hit.end(1):]


def client_headers(image, headers, header):
    """Type every direct sibling visibility brings into this compiler invocation."""
    if not auto_returns._constant(image, 'GameEvent'):
        return
    common = auto_returns._declarations(headers[auto_returns.BASE], ['GameEvent', 'PostRemoteEvent'])
    if not common:
        return
    edits = {auto_returns.BASE: common}
    for path, text in headers.items():
        if path == auto_returns.BASE or 'executeClient' not in text:
            continue
        match = _HEADER.fullmatch(path)
        if not match or not auto_returns.DECL.search(source.masked(text)):
            continue
        cls = match[1]
        derived = _derived(text, cls)
        if not derived:
            return
        # The caller already verified the target. A peer declaration must
        # independently own the same slot before it can join the trial.
        if path != header:
            method = image.function(f'_ZN4dice3hfe{len(cls)}{cls}13executeClientEv')
            if not slot(image, cls, 9, method):
                return
        edits[path] = derived
    if header in edits:
        return edits


def siblings(board, group, kind, supported):
    """Bind other parked overrides to the same measured base, independent of request wording."""
    if kind not in (CLIENT, REGISTRY):
        return
    pins = {m.get('header_sha256') for m in group['members']}
    if len(pins) != 1 or None in pins:
        return
    pin, = pins
    owned = {m['symbol'] for issue in board.issues for m in issue['members']
             if issue['header'] is not None or issue['status'] == 'conflict'}
    for sid, q in sorted(board.lookup.items()):
        if sid in owned or q.state.get('finished', {}).get(sid, {}).get('status') != 'parked':
            continue
        if q.state['files'].get(auto_returns.BASE) != pin or len(q.plan['units']) != 1:
            continue
        item, = [i for i in q.plan['pilot']+q.plan['remainder'] if i['symbol'] == sid]
        match = METHODS[kind][0].fullmatch(item.get('prototype', ''))
        if not match or kind == CLIENT and match[1] not in supported:
            continue
        yield dict(unit=item['unit'], symbol=sid, header_sha256=pin, state='waiting')


_BUFFER = r"""stream->readBits(m_name, NAME_BUFFER_SIZE * 8);
    m_name[NAME_BUFFER_SIZE - 1] = '\0';"""
_POSITION = """float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    stream->readBits(&x, 32);
    stream->readBits(&y, 32);
    stream->readBits(&z, 32);

    m_position.x = x;
    m_position.y = y;
    m_position.z = z;"""


def _read_fields(body, header):
    """Replace complete scalar reads only. Preserve bulk reads and their postprocessing."""
    if (not body or not body.startswith('{') or not body.endswith(events._SUCCESS+'\n}')
            or '??' in body or '\\' in body.replace(r"'\0'", '')):
        return
    fields = body.removesuffix(events._SUCCESS+'\n}')
    fields = source.MASK.sub(lambda m: ' ' if m[0].startswith('/') else m[0], fields)
    pos, widths, lines, used = 1, [], ['{'], {'stream'}
    while field := events._FIELD.match(fields, pos):
        name, bits, member, expr = field.groups()
        if name in used or member in used or name == member or len(widths) >= 4:
            return
        used.update((name, member))
        value = f'stream->readUnsigned({bits})'
        conversion = {
            ('1', f'({name} == 1)'): 'stream->readBool()',
            ('8', f'static_cast<unsigned char>({name})'): f'static_cast<unsigned char>({value})',
            ('16', f'static_cast<unsigned short>({name})'): f'static_cast<unsigned short>({value})',
            ('8', name): f'static_cast<int>({value})',
            ('32', name): f'static_cast<int>({value})',
            ('32', f'static_cast<unsigned int>({name})'): value,
        }.get((bits, expr))
        if not conversion:
            return
        widths.append(int(bits))
        lines.append(f'    {member} = {conversion};')
        pos = field.end()
    if not widths:
        return
    tail = fields[pos:].strip()
    if tail:
        if (tail == _BUFFER and 'm_name' not in used
                and re.search(r'\benum\s*\{\s*NAME_BUFFER_SIZE\s*=\s*32\s*[,}]', source.masked(header))):
            widths.append(256)
        elif tail == _POSITION and not used.intersection(('x', 'y', 'z', 'm_position')):
            widths.extend([32]*3)
        else:
            return
        lines.extend(['', '    '+tail])
    if 2 <= len(widths) <= 6:
        return widths, '\n'.join([*lines, '', events._ERROR, '}'])


def has_reader(q, item):
    """Keep unknown source shapes out of the pending task list."""
    match = _READER.fullmatch(item.get('prototype', ''))
    path = q.plan['units'][item['unit']]
    if not match or path != 'src/Game/GameEvents/'+match[1]+'.cpp':
        return False
    try:
        sid = item['symbol']
        marker = q.plan['description']['units'][item['unit']]['bodies'][sid]
        tree = q.root/'current'
        data = build.tree_path(tree, path).read_bytes()
        if sha256(data).hexdigest() != q.rows[sid]['source_sha256']:
            return False
        body = events._body(data.decode(), marker, match[1], 'deSerialize')
        return bool(_read_fields(body, build.tree_path(tree, path[:-4]+'.h').read_text()))
    except (OSError, KeyError, ValueError, ReconError):
        return False


def _read_widths(listing, address):
    """Recognize immediate third arguments through simple argument setup only."""
    constants = {}
    width = None
    for instruction in listing['instructions']:
        raw = bytes.fromhex(instruction['bytes'])
        if len(raw) == 5 and 0xb8 <= raw[0] <= 0xba:
            constants[raw[0]-0xb8] = int.from_bytes(raw[1:], 'little')
        elif len(raw) == 1 and 0x50 <= raw[0] <= 0x57:
            # A register push moves the argument slots relative to ESP,
            # but preserves an immediate still held in EAX, ECX or EDX.
            width = None
        elif len(raw) == 8 and raw[:4] == b'\xc7\x44\x24\x08':
            width = int.from_bytes(raw[4:], 'little')
        elif len(raw) == 4 and raw[0] == 0x89 and raw[1] & 0xc7 == 0x44 and raw[2:] == b'\x24\x08':
            width = constants.get(raw[1] >> 3 & 7)
        elif len(raw) == 5 and raw[0] == 0xe8:
            yield address+instruction['offset'], width
            width = None
            constants.clear()
        else:
            op = instruction.get('mnemonic', '')
            if op.startswith('call'):
                raise ValueError('unexpected indirect reader call')
            if op.startswith(('mov', 'lea', 'xor', 'sub', 'set', 'fst')):
                dest = instruction['operands'].rsplit(',', 1)[-1].strip()
                for reg, letter in enumerate('acd'):
                    if dest in ('%e'+letter+'x', '%'+letter+'x', '%'+letter+'l', '%'+letter+'h'):
                        constants.pop(reg, None)
                if dest == '%esp' or dest in ('0x8(%esp)', '8(%esp)'):
                    width = None
            elif not op.startswith(('cmp', 'test', 'nop', 'fld')):
                constants.clear()
                width = None


def _member_reads(cls, header, original, widths):
    """Bind the entire scalar sequence to unambiguous fields and conversions."""
    owners = [c for c in auto_slots._classes(header) if c['name'] == 'dice::hfe::'+cls]
    if len(owners) != 1 or owners[0]['issues']:
        return
    fields = list(events._FIELD.finditer(source.masked(original)))
    if [int(f[2]) for f in fields] != widths:
        return
    reads = []
    for field in fields:
        name, bits, member, expr = field.groups()
        types = [f['type'] for f in owners[0]['fields'] if f['name'] == member]
        if len(types) != 1:
            return
        kind, = types
        if kind == 'bool' and bits == '1':
            expected = f'({name} == 1)'
        elif kind == 'int':
            expected = name
        elif kind in ('unsigned char', 'unsigned short', 'unsigned int'):
            expected = f'static_cast<{kind}>({name})'
        else:
            return
        if expr != expected:
            return
        reads.append((kind, member, bits))
    return reads


def _references(cls, header, original, widths):
    """Try local output parameters for the same checked stack reads and conversions."""
    fields = _member_reads(cls, header, original, widths)
    if not fields:
        return
    helpers, reads = {}, []
    for kind, member, bits in fields:
        value = '(value == 1)' if kind == 'bool' else f'static_cast<{kind}>(value)'
        helpers[kind] = f'''        static void read(io::BitStream* stream, {kind}& result, unsigned int bits)
        {{
            unsigned int value = 0;
            stream->readBits(&value, bits);
            result = {value};
        }}'''
        reads.append(f'    Reader::read(stream, {member}, {bits});')
    return '\n'.join(['{', '    struct Reader', '    {', *helpers.values(), '    };', '',
                      *reads, '', events._ERROR, '}'])


def _values(cls, header, original, widths):
    """Try the value-returning local helpers used by the block event readers."""
    fields = _member_reads(cls, header, original, widths)
    if not fields:
        return
    helpers, reads = {}, []
    for kind, member, bits in fields:
        if kind == 'bool':
            helpers['bool'] = '''        static bool readBool(io::BitStream* stream)
        {
            int value = 0;
            stream->readBits(&value, 1);
            return value == 1;
        }'''
            value = 'Reader::readBool(stream)'
        else:
            helpers['int'] = '''        static int readInt(io::BitStream* stream, unsigned int bits)
        {
            int value = 0;
            stream->readBits(&value, bits);
            return value;
        }'''
            value = f'Reader::readInt(stream, {bits})'
            if kind != 'int':
                value = f'static_cast<{kind}>({value})'
        reads.append(f'    {member} = {value};')
    return '\n'.join(['{', '    struct Reader', '    {', *helpers.values(), '    };', '',
                      *reads, '', events._ERROR, '}'])


def _grouped(cls, header, original, widths):
    """Try one local record for the independently zeroed input words."""
    fields = _member_reads(cls, header, original, widths)
    if not fields:
        return
    # scalar_reader checks descending stack addresses, four bytes apart.
    # Declare the record in address order but keep the reads in wire order.
    words = [f'        int {member};' for _, member, _ in reversed(fields)]
    reads = []
    for kind, member, bits in fields:
        word = 'words.'+member
        value = word
        if kind == 'bool':
            value = f'({word} == 1)'
        elif kind != 'int':
            value = f'static_cast<{kind}>({word})'
        reads.extend([f'    {word} = 0;', f'    stream->readBits(&{word}, {bits});',
                      f'    {member} = {value};', ''])
    return '\n'.join(['{', '    struct', '    {', *words, '    } words;', '', *reads, events._ERROR, '}'])


def reader(cls, text, marker, headers, header, image, symbol, calls, listing, *, kind=READ):
    """Check ordered readBits calls before trying alternate spellings of the scalar reads."""
    stream = headers[serial.STREAM].encode()
    if (sha256(stream).hexdigest() != serial._STREAM_SHA
            or symbol.name != f'_ZN4dice3hfe{len(cls)}{cls}11deSerializeEPNS0_2io9BitStreamE'
            or marker != f'slot_{symbol.table}_{symbol.index}'
            or symbol.binding != 1 or image.relocated(symbol.value, symbol.size)
            or not auto_slots.declarations(text, marker, '').startswith('// Target dice::hfe::'+cls+'::deSerialize\n')):
        return
    original = events._body(text, marker, cls, 'deSerialize')
    parsed = _read_fields(original, headers[header])
    if not parsed:
        return
    widths, body = parsed
    target = image.function('_ZN4dice3hfe2io9BitStream8readBitsEPvj').value
    observed = list(_read_widths(listing, symbol.value))
    if calls != [(site, target) for site, _ in observed] or widths != [bits for _, bits in observed]:
        return
    if kind in BODY_READERS:
        # Reuse the owner proposal only when the linked stack words and
        # member stores also agree. Keep the queue's original declarations.
        from . import auto_startup
        code = auto_startup._code(image, symbol)
        changed = events.scalar_reader(original, code, calls, symbol.value, target)
        if changed and kind != DECODE:
            render = {REFERENCES: _references, VALUES: _values, GROUPED: _grouped}[kind]
            changed = render(cls, headers[header], original, widths)
        if changed:
            return dict(kind=kind, type='dice::hfe::io::BitStream', body=changed, changes={})
        return
    return dict(kind=READ, type='dice::hfe::io::BitStream', body=body,
                changes={serial.STREAM: events._typed(stream).decode()})


_SCALAR = re.compile(
    r'    int (\w+) = (m_\w+)( \? 1 : 0)?;\n'
    r'    stream->writeBits\(&\1, (1|8|16|32)\);', re.ASCII)


def has_flag(q, item):
    """Avoid repeatedly scheduling unsupported scalar-only writers."""
    if not _WRITER.fullmatch(item.get('prototype', '')):
        return False
    try:
        path = q.plan['units'][item['unit']]
        data = build.tree_path(q.root/'current', path).read_bytes()
        if sha256(data).hexdigest() != q.rows[item['symbol']]['source_sha256']:
            return False
        return any(field[3] for field in _SCALAR.finditer(data.decode()))
    except (OSError, UnicodeError, ReconError):
        return False


def writer(proposal, stream, calls):
    """Use the same inline value helpers as the checked stream header.

    Only the small scalar grammar is supported. Taking a field's address
    directly and writing a value through a local word are different cases.
    These width trials are private diagnostics, never installation inputs.
    """
    if not proposal or not stream:
        return
    raw = events.original_header(stream.encode())
    if sha256(raw).hexdigest() != serial._STREAM_SHA:
        return
    body = proposal['body']
    if (len(calls) != body.count('stream->writeBits(')
            or body.count('gameEventTypeIdBitCount()') != 1):
        return
    fields = list(_SCALAR.finditer(body))
    # Splitting the bool paths is a real control-flow change. Plain
    # unsigned helpers alone inline to the already tested local word.
    if not any(field[3] for field in fields):
        return
    for field in reversed(fields):
        name, member, flag, width = field.groups()
        if ((width == '1') != bool(flag) or len(re.findall(r'\b'+name+r'\b', body)) != 2):
            return
        edit = 'writeBool('+member+')' if flag else 'writeUnsigned('+member+', '+width+')'
        body = body[:field.start()]+'    stream->'+edit+';'+body[field.end():]
    projection = serial._stream_header(raw).decode()
    helpers = projection[projection.index('    void writeUnsigned('):projection.index('    void writeSigned(')]
    before = events._END.decode()
    if stream.count(before) != 1:
        return
    changes = proposal['changes'] | {serial.STREAM: stream.replace(before, helpers+before)}
    return dict(proposal, changes=changes, body=body)
