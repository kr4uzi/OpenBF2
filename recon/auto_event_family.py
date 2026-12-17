"""Coordinated, isolated trials for event overrides and scalar serialization."""
from hashlib import sha256
import re

from . import auto_returns, auto_serialization as serial, auto_type_events as events, build, source, type_evidence
from .config import ReconError


CLIENT = 'event-client-return'
CLIENT_IDS = {'EnterVehicleEvent', 'ExitVehicleEvent', 'DestroyObjectEvent', 'DestroyPlayerEvent'}
REGISTRY = 'event-registry-width'
SCALAR = 'event-scalar-width'
_HEADER = re.compile(r'src/Game/(?:GameEvents|Common)/(\w+Event)\.h', re.ASCII)
_WRITER = re.compile(r'dice::hfe::(\w+Event)::serialize\(dice::hfe::io::BitStream\*\)', re.ASCII)


def slot(image, cls, index, symbol):
    """One zero-offset GameEvent base and the named override in the primary table."""
    table = type_evidence.TypeEvidence(image).describe(f'_ZTVN4dice3hfe{len(cls)}{cls}E')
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
        match = (auto_returns.METHOD if kind == CLIENT else _WRITER).fullmatch(item.get('prototype', ''))
        if not match or kind == CLIENT and match[1] not in supported:
            continue
        yield dict(unit=item['unit'], symbol=sid, header_sha256=pin, state='waiting')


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
