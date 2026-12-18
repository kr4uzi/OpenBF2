"""Bounded source hypotheses for incomplete units. Only a fresh compare can accept one."""
import re

from . import auto_serialization, auto_storage, auto_weak_inline, source as cpp
from .auto_weak_inline import method as _method


# Observations tied to this original, not universal assumptions about input layouts.
_GAME = auto_serialization.PROGRAM_SHA
_AXES = auto_storage.AXES
_INPUT = auto_storage.INPUT
_ACTION = 'src/Game/Common/PlayerAction.h'
_INSERT = '_ZNSt4listIN4dice3hfe17ActionBufferEntryESaIS2_EE6insertESt14_List_iteratorIS2_RS2_PS2_ERKS2_'
_INITIALIZER = '_Z41__static_initialization_and_destruction_0ii'


def _kind(row):
    check, name = row['check'], row['name']
    if 'binding differs' in (row.get('reason') or ''):
        return 'binding'
    if check == 'startup' or name == '_ZSt8__ioinit':
        return 'startup'
    if check in ('data', 'bss', 'rodata'):
        return 'data'
    if check in ('functions', 'headers'):
        if re.search(r'C[123]E', name):
            return 'constructor'
        if re.search(r'D[012]E', name):
            return 'destructor'
        if row['state'] == 'extra':
            return 'extra'
    return check


def tasks(report):
    """Keep owner findings. Foreign header copies and program-wide gaps cannot direct edits."""
    result = []
    for row in report['checks']:
        if (row['state'] in ('exact', 'boundary') or row['check'] == 'extent' and not row.get('symbol')):
            continue
        f = row.get('function', {})
        symbol = row.get('symbol') or f.get('original')
        evidence = dict(check=row['check'])
        if symbol:
            evidence['symbol'] = f"{symbol['table']}:{symbol['index']}"
        evidence.update({k: f[k] for k in ('original_size', 'candidate_size', 'first_differing_offset')
                         if k in f})
        if 'size' in row:
            evidence['size'] = row['size']
        result.append(dict(kind=_kind(row), name=row['name'][:192], state=row['state'],
                           reason=(row.get('reason') or 'compare '+row['check'])[:240], evidence=evidence))
        if len(result) == 64:
            break
    return result


def _axis_table(text, header):
    """The local writable arrays contain 0..7,64 as nine words."""
    names = 'PIYaw PIPitch PIRoll PIThrottle PIMouseLookX PIMouseLookY PICameraX PICameraY PINone'.split()
    enums = re.findall(r'\benum\s+PlayerInputMap\s*\{([^{}]*)\}', cpp.masked(header))
    if len(enums) != 1 or 'playerInputAxes' in cpp.masked(header+text):
        return
    for name, value in zip(names, [*range(8), 64]):
        if re.findall(r'\b'+name+r'\s*=\s*(\d+)\s*(?=,|$)', enums[0]) != [str(value)]:
            return
    # Some files open the child namespace on the same line. Insert at
    # hfe scope so the local array never lands in the child's namespace.
    code = cpp.masked(text)
    starts = list(re.finditer(r'(?m)^namespace dice \{\s+namespace hfe \{', code))
    if len(starts) == 1 and not re.search(r'[{}]', code[:starts[0].start()]):
        table = ('namespace io {\nstatic PlayerInputMap playerInputAxes[] = {\n    '+
                 ', '.join(names[:4])+',\n    '+', '.join(names[4:])+'\n};\n}\n')
        i = starts[0].end()
        return text[:i]+'\n\n'+table+text[i:].lstrip()


def _inline(text, header, name):
    """Keep the API and implementation of an unused or weak, parameterless member."""
    method = _method(name)
    if not method or not name.endswith('Ev'):
        return
    owner, member = method.split('::')[-2:]
    definitions = cpp.definitions(text).get(method, [])
    if len(definitions) != 1 or definitions[0][2]:
        return
    lo, hi, _ = definitions[0]
    lines = text.splitlines(True)
    implementation = ''.join(lines[lo-1:hi])
    if '/* recon:' in implementation or '#' in implementation:
        return
    result = '' if member.startswith('~') else 'void '
    signature = result+owner+'::'+member+'()'
    if not implementation.startswith(signature):
        return
    body = implementation[len(signature):].strip()
    if not body.startswith('{') or not body.endswith('}'):
        return
    declaration = '    '+result+member+'();'
    masked = cpp.masked(header)
    classes = list(re.finditer(r'\b(?:class|struct) '+owner+r'\s*\{', masked))
    if (masked.count(declaration) != 1 or header.count(declaration) != 1 or len(classes) != 1
            or classes[0].end() > masked.index(declaration)):
        return
    depth = 1
    for brace in re.findall('[{}]', masked[classes[0].end():masked.index(declaration)]):
        depth += 1 if brace == '{' else -1
        if depth == 0:
            return
    if depth != 1:
        return
    inline = declaration[:-1]+'\n    '+body.replace('\n', '\n    ')
    return ''.join(lines[:lo-1]+lines[hi:]), header.replace(declaration, inline)


def _ordered(text, rows):
    """Move a contiguous run of paired definitions, preserving bodies and slot delimiters."""
    index = cpp.definitions(text)
    positions = {}
    for row in rows:
        if row['check'] != 'functions' or 'original' not in row.get('function', {}):
            continue
        name = _method(row['name'])
        if not name or len(index.get(name, [])) != 1:
            continue
        lo, hi, _ = index[name][0]
        address = row['function']['original']['address']
        positions[lo, hi] = min(positions.get((lo, hi), address), address)
    if not 2 <= len(positions) <= 64 or len(set(positions.values())) != len(positions):
        return
    lines = text.splitlines(True)
    blocks = []
    end = None
    for (lo, hi), address in sorted(positions.items()):
        start = lo-1
        while start and lines[start-1].lstrip().startswith('//'):
            start -= 1
        if end is None:
            first = start
        elif start < end:
            return
        elif gap := cpp.masked(''.join(lines[end:start])).strip():
            # The three internal MapInfo readers precede their sole caller.
            if (not lines[lo-1].startswith('void MapInfo::setFromDataBlock(')
                    or not gap.startswith('namespace {') or not gap.endswith('}')
                    or gap.count('{') != gap.count('}') or gap.count('namespace') != 1
                    or '/* recon:' in ''.join(lines[end:start])):
                return
            start = end
        body = ''.join(lines[start:hi])
        code = cpp.masked(body).strip()
        if '#' in code or not code.endswith('}') or code.count('{') != code.count('}'):
            return
        blocks.append((address, body))
        end = hi
    if blocks != sorted(blocks):
        return ''.join(lines[:first])+'\n'.join(b for _, b in sorted(blocks))+''.join(lines[end:])


def _map_info(path, files, rows):
    """Only change bodies with the expected source and known linked counterpart."""
    different = {r['function']['original']['index'] for r in rows
                 if r['check'] == 'functions' and r['state'] == 'different' and 'function' in r}
    if {53945, 46412} <= different:
        # In both constructors the scalar stores precede the vector initialization.
        text = files[path]
        members = (('m_maxNumberOfPlayers', '16'), ('m_commanderEnabled', 'true'),
                   ('m_challengeOrdinal', '0'), ('m_netBufferDirty', 'true'))
        assignments = ''.join(r'\s*'+key+r'\s*=\s*'+value+';' for key, value in members)
        match = re.search(r'\bMapInfo::MapInfo\(\)\s*\{'+assignments+r'\s*\}', cpp.masked(text))
        if match:
            ctor = 'MapInfo::MapInfo()\n    : '+', '.join(k+'('+v+')' for k, v in members)+'\n{\n}'
            yield 'constructor', 'Initialize the scalar fields before constructing the vector.', {
                path: text[:match.start()]+ctor+text[match.end():]}
    if 65410 in different:
        # One linked getEmptyString call followed by three assigns using each prior result.
        text = files[path]
        pattern = r'\bvoid MapInfo::clear\(\)\s*\{\s*(' + r'\s*'.join(
            n+r'\s*=\s*getEmptyString\(\);' for n in ('m_gameMode', 'm_levelPath', 'm_mapName'))+')'
        match = re.search(pattern, cpp.masked(text))
        if match:
            statement = 'm_gameMode = m_levelPath = m_mapName = getEmptyString();'
            yield 'assignment', 'Chain the three string assignments from the one linked getter call.', {
                path: text[:match.start(1)]+statement+text[match.end(1):]}


def _demo(text, rows):
    extra = [r['name'] for r in rows if r['state'] == 'extra' and r['check'] == 'functions']
    for name in ('writeAnnouncedString', 'readAnnouncedString'):
        signature = 'void '+name+'(io::BitStream&'
        if (not any('_GLOBAL__N_' in s and str(len(name))+name+'E' in s for s in extra)
                or text.count('\n'+signature) != 1 or '\n'+signature not in cpp.masked(text)):
            return
        text = text.replace('\n'+signature, '\ninline '+signature)
    return text


def _client_constructor(text, rows):
    """Both original constructors pass a second C string, the empty clan tag."""
    constructors = {r['function']['original']['index'] for r in rows
                    if r['check'] == 'functions' and r['state'] == 'different' and 'function' in r
                    and r['function']['original']['table'] == 33 and r['function'].get('original_size') == 138}
    prefix = 'ClientInfo::ClientInfo()\n    : m_playerName("Player")\n    , m_clanTag()'
    if {54105, 57747} <= constructors and text.count(prefix) == 1:
        return text.replace(prefix, prefix.replace('m_clanTag()', 'm_clanTag("")'))


def _steps(path, files, report, include_axes=False):
    """One source transformation per independent piece of evidence."""
    rows = report['checks']
    missing = {row['name']: row for row in rows if row['state'] == 'missing'}
    weak = {r['symbol']['name'] for r in report.get('weak_symbols', [])}
    siblings = [p for p in files if p.casefold() == (path[:-4]+'.h').casefold()]
    if len(siblings) == 1:
        header = siblings[0]
        for row in rows[:256]:
            if (row['check'] == 'functions' and row['state'] == 'different'
                    and row['name'] in weak and _kind(row) == 'binding'):
                result = auto_weak_inline.move(files[path], files[header], row['name'])
                if result:
                    yield 'binding', 'The linked virtual member has weak binding.', dict(zip((path, header), result))
                    break
    text = files[path]
    if ('_ZSt8__ioinit' in missing and _INITIALIZER in missing and
            missing['_ZSt8__ioinit']['check'] == 'bss' and missing[_INITIALIZER]['check'] == 'startup'
            and not re.search(r'(?m)^\s*#\s*include\s*<iostream>', cpp.masked(text))):
        yield 'startup', 'The unit lacks std::__ioinit and its compiler initializer.', {path: '#include <iostream>\n'+text}
    owner = report['unit']['index']
    linked = report.get('program_sha256') == _GAME and report['unit']['table'] == 33
    if linked and owner == 119 and path.endswith('/MapInfo.cpp'):
        yield from _map_info(path, files, rows)
    if linked and owner == 85 and path == auto_serialization.CLIENT:
        ctor = _client_constructor(files[path], rows)
        if ctor:
            yield 'constructor', 'Construct the clan tag from the linked empty string.', {path: ctor}
    if linked and owner == 91 and path.endswith('/DemoAvailableInfo.cpp'):
        helpers = _demo(files[path], rows)
        if helpers:
            yield 'extra', 'Both private serialization helpers appear only in the candidate.', {path: helpers}
    if linked and include_axes and owner != 571 and not re.search(r'(?m)^\s*#\s*include.*\bInput\.h', text):
        table = _axis_table(files[path], files[_INPUT])
        if table:
            yield 'data', 'Reuse the installed enum for the independently checked local array.', {
                path: auto_storage.input_include(path)+'\n'+table}
    if linked and owner == 571 and _INPUT in files and _AXES in missing:
        obj = missing[_AXES].get('symbol', {})
        if obj.get('table') == 33 and obj.get('index') == 572:
            table = _axis_table(files[path], files[_INPUT])
            if table:
                yield 'data', 'The local playerInputAxes words match eight named axes and PINone.', {path: table}
    if linked and owner == 571 and _ACTION in files:
        # Original list insert (33:38931) directly calls PlayerActionC1ERKS1_.
        header = files[_ACTION]
        declaration = '    PlayerAction() {}'
        if (any(r['name'] == _INSERT and r['state'] == 'different'
                and r.get('function', {}).get('original', {}).get('index') == 38931 for r in rows)
                and cpp.masked(header).count(declaration) == header.count(declaration) == 1
                and not re.search(r'\bPlayerAction\s*\(\s*[^)\s]', cpp.masked(header))):
            replacement = '    PlayerAction(const PlayerAction&);\n'+declaration
            yield 'constructor', 'Linked list insertion calls the out-of-line PlayerAction copy constructor.', {
                _ACTION: header.replace(declaration, replacement)}
    sibling = path[:-4]+'.h'
    if sibling in files:
        for row in rows[:256]:
            if row['check'] != 'functions':
                continue
            binding = _kind(row) == 'binding' and row['name'] in weak
            if not binding and (row['state'] != 'extra' or _kind(row) not in ('extra', 'destructor')):
                continue
            if _kind(row) == 'destructor' and any(
                    r['check'] == 'functions' and r['state'] != 'extra'
                    and _method(r['name']) == _method(row['name']) for r in rows):
                continue
            result = _inline(files[path], files[sibling], row['name'])
            if result:
                reason = ('The linked definition has weak binding.' if binding else
                          'No standalone symbol for this member. Preserve its implementation in the class.')
                yield 'binding' if binding else 'extra', reason, dict(zip((path, sibling), result))
                break
    # Remove the identified local helpers before attempting to reorder the method group.
    paired = auto_serialization.repair(path, files[path], report)
    if paired:
        yield 'serialization', 'Use typed bit operations and the paired reader and writer assertions.', {path: paired}
    if any(r['check'] == 'order' and r['name'] == 'functions' and r['state'] == 'different' for r in rows):
        ordered = _ordered(files[path], rows)
        if ordered:
            yield 'order', 'Arrange paired definitions by their linked function addresses.', {path: ordered}


def proposals(source, files, report, *, image=None):
    """Yield one combined repair, then bounded isolated alternatives on the same inputs."""
    if (not re.fullmatch(r'src/(?:[A-Za-z0-9_-]+/)*[A-Za-z0-9_-]+\.cpp', source)
            or source not in files or source.rsplit('/', 1)[-1] != report['unit']['name']):
        return
    wanted = {source, _INPUT, _ACTION}
    wanted.update(p for p in files if p.casefold() == (source[:-4]+'.h').casefold())
    if any(not isinstance(files[p], bytes) or len(files[p]) > 1024*1024 for p in wanted if p in files):
        return
    try:
        original = {p: files[p].decode('utf-8') for p in sorted(wanted) if p in files}
    except UnicodeError:
        return
    current = original.copy()
    reasons = []
    include_axes = auto_storage.input_dependency(source, files, image, report)

    def proposal(kind, reason, edits):
        result = dict(kind=kind, reason=reason, changes={p: s.encode() for p, s in edits.items()})
        if include_axes and auto_storage.input_include(source) in edits.get(source, ''):
            result['reused'] = [_INPUT]
        return result

    storage = None
    kinds = []
    for kind, reason, edits in _steps(source, current, report, include_axes):
        current.update(edits)
        reasons.append(reason)
        kinds.append(kind)
        if include_axes and kinds == ['startup', 'data']:
            storage = proposal('storage', ' '.join(reasons), edits)
    # Avoid tying a proven data dependency to an unrelated body/order experiment.
    if storage and len(reasons) > 2:
        yield storage
    if len(reasons) > 1:
        yield proposal('combined', ' '.join(reasons), {p: s for p, s in current.items() if original[p] != s})
    for kind, reason, edits in _steps(source, original, report, include_axes):
        yield proposal(kind, reason, edits)
