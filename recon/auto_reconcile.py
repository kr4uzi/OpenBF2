"""Stage narrow shared declarations before ordinary owner comparison.

All edits remain hypotheses. The owner still has to build with the exact
proposed include closure and production replay must retain every old object.
"""
from collections import defaultdict
from hashlib import sha256
import posixpath
import re

from . import auto_headers, auto_interfaces, auto_serialization as serial, source, stream_tree, type_inventory
from .config import ReconError
from .util import file_hash


_OUT_OF_LINE = {
    # The compared event base declares its destructor out of line. Only the
    # old empty inline body differs. Other base and return types stay blocked.
    'src/Game/Common/GameEvent.h': ('1047c490bb65665a4946151f3b855eac02364f393c8a2591032cf08af8a96bab',
                                    'b4371199d2d8ef6b3b6cab59406d5078822bfd4568ebebea844790eb547b88fd'),
}
# The full stream interface adds a string reader. The larger input header
# contains device APIs unrelated to the checked player input record.
_NARROW = {
    **_OUT_OF_LINE,
    'src/IO/Stream/IStream.h': ('6b58d5c0b97466602842771ce0adedff308eff3ef32b66dd8e1461f99a0b9942',
                               '7c83e3fbf4fa2dc13de4cf77fbc1f88bf735f60ab3a5a9c840f0bd45b351aa39'),
    'src/IO/Input/Input.h': ('eb2203b65df365d8d9d4251992291465f32963a2da84da1ec3f5ab211d1f8d27',
                            '3ccdc1b2ba8725b3d8c2cb7971fd2061e0fe683c084f5ac83cdc9fc5e036a868'),
}
_DEBUG = 'dce17f883c59d3ecc11569734ff43047a6d2c02fc0ea603d49c459c56e3115f7'
_DEBUG_EDITS = (
    (b'enum DebugType { DebugTypeAssert = 3 };',
     b'enum DebugType { DebugTypeAssert = 3, DebugTypeError = 6, DEBUGTYPE_6 = DebugTypeError };'),
    (b'    ~Debug();', b'    ~Debug();\n\n    template <typename T>\n'
     b'    Debug& operator<<(const T& value) { m_stream << value; return *this; }'),
)
_RANGE_TYPE = (b'DEBUGTYPE_6 = DebugTypeError };', b'DEBUGTYPE_6 = DebugTypeError, DEBUGTYPE_7 = 7 };')
_ENUM = re.compile(r'^#ifndef PROBE_ENUM_([A-Za-z_]\w*)\n#define PROBE_ENUM_\1\n'
                   r'enum \1 \{ \1_UNRECOVERED = 0 \};\n#endif\n', re.M | re.ASCII)
_BOTH = ('UpdateFreqencyType', 'ObjectLodType')
_GUARDED = {
    'src/Game/IGame.h': ('ChannelMessageType', 'VehicleType'),
    'src/Game/Objects/IObject.h': _BOTH,
    'src/Game/Objects/Object.h': _BOTH,
    'src/Game/Objects/IPlayer.h': ('UpdateFreqencyType', 'PlayerVotingStatus'),
    'src/Scene/Object/ObjectManager.h': ('UpdateFreqencyType',),
}


def shared_header(dependencies, live):
    """Identify consumers of a definition moved out of line, for scheduling only."""
    for dep in dependencies.values():
        if dep == 'kit':
            continue
        name = dep['path'].removeprefix('/checkout/')
        if name in _OUT_OF_LINE and (dep['sha256'], live.get(name)) == _OUT_OF_LINE[name]:
            return True
    return False


def pins(paths, live):
    """Include possible shared declarations in this owner's failed trial key."""
    affected = _NARROW.keys() | _GUARDED.keys() | {
        serial.STREAM, serial.DEBUG, 'src/'+stream_tree.IDS, auto_interfaces.ADAPTER}
    if paths.isdisjoint(affected):
        return {}
    result = {'reconciliation': file_hash(__file__)}
    result.update(auto_interfaces.pins(paths, live))
    for path in paths & _GUARDED.keys():
        for name in _GUARDED[path]:
            target = 'src/Game/Enums/'+name+'.h'
            if target in live:
                result[target] = live[target]
    return result


def _enums(files):
    """Declare only the enum type. The generated dummy values are not evidence."""
    additions = {}
    for path, data in files.items():
        if path not in _GUARDED or b'PROBE_ENUM_' not in data:
            continue
        text = auto_headers._clean(data)
        includes = []
        for match in _ENUM.finditer(text):
            name = match[1]
            stack = []
            for block in re.finditer(r'\bnamespace\s+(\w+)\s*\{|[{}]', source.masked(text[:match.start()])):
                if block[0] == '}':
                    if not stack:
                        raise ReconError('unbalanced enumeration namespace')
                    stack.pop()
                else:
                    stack.append(block[1])
            expected = ['dice', 'hfe'] if name == 'ChannelMessageType' else ['dice', 'hfe', 'world']
            if name not in _GUARDED[path] or stack != expected:
                raise ReconError('unsupported enumeration namespace')
            target = 'src/Game/Enums/'+name+'.h'
            guard = 'GAME_ENUMS_'+name.upper()+'_H'
            lines = ['#ifndef '+guard, '#define '+guard, '']
            lines.extend('namespace '+part+' {' for part in stack)
            lines.extend(['', 'enum '+name+' {};', ''])
            lines.extend('}' for part in stack)
            header = ('\n'.join(lines)+'\n\n#endif\n').encode()
            if target in files or additions.setdefault(target, header) != header:
                raise ReconError('conflicting generated enumeration '+name)
            includes.append('#include "'+posixpath.relpath(target, posixpath.dirname(path))+'"')
        text = _ENUM.sub('', text)
        if path == 'src/Game/IGame.h':
            text = text.replace('enum HudNodeTypes        { HudNodeTypes_UNRECOVERED = 0 };',
                                'enum HudNodeTypes {};')
        if not includes or 'PROBE_ENUM_' in text or len(set(includes)) != len(includes):
            raise ReconError('unsupported enumeration guard')
        index = text.find('namespace dice')
        if index < 0:
            raise ReconError('missing enumeration namespace')
        files[path] = (text[:index]+'\n'.join(includes)+'\n\n'+text[index:]).encode()
    if any(b'_UNRECOVERED' in data and '_UNRECOVERED' in source.masked(data.decode())
           for data in files.values()):
        raise ReconError('use of unknown enumeration value')
    files.update(additions)
    return additions


def _debug_views(live, *, ranged=False):
    """Recognize the release header and its two additive extensions."""
    current = live.get(serial.DEBUG, b'')
    before = current.replace(_RANGE_TYPE[1], _RANGE_TYPE[0])
    for small, extended in _DEBUG_EDITS:
        before = before.replace(extended, small)
    if sha256(before).hexdigest() == serial._DEBUG_SHA:
        extended = before
        for small, large in _DEBUG_EDITS:
            extended = extended.replace(small, large)
        with_range = extended.replace(*_RANGE_TYPE)
        if current in (before, extended, with_range):
            return before, with_range if ranged or current == with_range else extended
    return None, None


def _ids(files, live):
    """Keep only the referenced names in the full, pinned identifier registry."""
    path = 'src/'+stream_tree.IDS
    if path not in files or sha256(files[path]).hexdigest() != stream_tree.PINS.get(stream_tree.IDS):
        return
    registry = auto_headers._constants(auto_headers._clean(files[path]))
    if not registry:
        raise ReconError('expected the identifier registry')
    if path in live:
        current = auto_headers._constants(auto_headers._clean(live[path]))
        if not current or any(current[key][:2] != registry[key][:2] for key in current.keys() & registry.keys()):
            raise ReconError('incompatible identifier registry')
    used = set()
    for name, contents in files.items():
        if name != path:
            used.update(re.findall(r'\b\w+\b', source.masked(contents.decode())))
    groups = defaultdict(list)
    for (scope, name), (_, _, declaration) in registry.items():
        if name in used:
            groups[scope].append(declaration)
    if not groups or sum(map(len, groups.values())) > 32:
        return
    lines = ['#ifndef CORE_IDS_H', '#define CORE_IDS_H', '']
    for scope, declarations in groups.items():
        lines.extend('namespace '+part+' {' for part in scope)
        lines.extend(declarations)
        lines.extend('}' for _ in scope)
        lines.append('')
    files[path] = ('\n'.join(lines)+'\n#endif\n').encode()


def _prune(files, path):
    # Narrowing BitStream can remove only its vector math dependencies.
    graph = type_inventory.graph({k[4:]: v for k, v in files.items()})
    reachable = {'src/'+p for p in type_inventory.closure(graph, path[4:])}
    for name in {'src/Math/Quat.h', 'src/Math/Vec3.h', 'src/Platform/X87Compat.h'}-reachable:
        files.pop(name, None)


def prepare(path, inputs, live, *, dedicated, config=None):
    """Return proposed files, extra live dependencies and the normal header overlay."""
    files = auto_headers.owner_inputs(path, inputs)
    files = auto_interfaces.project(config, path, files)
    code = source.masked(files[path].decode())
    debug, extended_debug = _debug_views(live, ranged=bool(re.search(r'\bDEBUGTYPE_7\b', code)))
    checked = live if not debug else live | {serial.DEBUG: debug}
    files, extra = serial.inputs(path, files, checked)
    files = files.copy()
    _ids(files, live)
    enums = _enums(files)
    for name, (full, narrow) in _NARROW.items():
        if (sha256(files.get(name, b'')).hexdigest() == full
                and sha256(live.get(name, b'')).hexdigest() == narrow):
            files[name] = live[name]

    # Extend the compared stream only for operations used in this source.
    stream = files.get(serial.STREAM, b'')
    updates = {}
    from .auto_type_events import original_header
    original = original_header(inputs.get(serial.STREAM, b''))
    if sha256(original).hexdigest() == serial._STREAM_SHA:
        base = serial._stream_header(original)
        extended = base.replace(b'    int getErrorStatus()', b'    bool hasError() const { return m_error; }\n'
                                b'    void clearError() { m_errorCode = 0; m_error = false; }\n'
                                b'    int getErrorStatus()')
        ranged = extended.replace(b'    int getErrorStatus()',
                                  b'    void setError(int code) { m_error = true; m_errorCode = code; }\n'
                                  b'    int getErrorStatus()')
        current = live.get(serial.STREAM)
        if current in (base, extended, ranged) and stream:
            files[serial.STREAM] = current
            if re.search(r'(?:->|\.)setError\(', code):
                updates[serial.STREAM] = ranged
            elif current == base and re.search(r'(?:->|\.)(?:clearError|hasError)\(', code):
                updates[serial.STREAM] = extended
            _prune(files, path)

    # Compare the ordinary declarations with the original release macro
    # removed from both temporary views. Restore it verbatim on output.
    staged = live.copy()
    macro = stream_tree.ASSERT_MACRO.encode()
    if debug and sha256(files.get(serial.DEBUG, b'')).hexdigest() == _DEBUG:
        updates[serial.DEBUG] = extended_debug
        staged[serial.DEBUG] = files[serial.DEBUG] = live[serial.DEBUG].replace(macro, b'')
    overlay = auto_headers.propose(staged, files, files.keys()-{path}, dedicated=dedicated)
    interface = auto_interfaces.HEADER
    if interface in overlay['changes'] and interface not in inputs:
        overlay['changes'][interface] = (
            b'// Partial interface. Private slots preserve order, their signatures are unknown.\n'
            b'// Operation names and discarded return types are provisional.\n'
            + overlay['changes'][interface])
    for name in enums.keys() & overlay['changes'].keys():
        overlay['changes'][name] = overlay['changes'][name].replace(
            b'\nenum ', b'\n// The original enumerators are unknown.\nenum ')
    for name, value in updates.items():
        declaration = value.replace(macro, b'') if name == serial.DEBUG else value
        auto_headers._prepare(name, declaration, live.keys() | files.keys(), files.keys()-{path},
                              dedicated=dedicated is True, reuse=False)
        files[name] = value
        if name in overlay['reused'] and live[name] != value:
            overlay['reused'].remove(name)
            overlay['changes'][name] = value
    return files, extra, overlay
