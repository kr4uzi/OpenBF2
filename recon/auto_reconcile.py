"""Stage narrow shared declarations before ordinary owner comparison.

All edits remain hypotheses. The owner still has to build with the exact
proposed include closure and production replay must retain every old object.
"""
from collections import defaultdict
from functools import lru_cache
from hashlib import sha256
import posixpath
import re

from . import (auto_headers, auto_interfaces, auto_serialization as serial, auto_storage,
               auto_stream_header, source, stream_tree, type_declarations, type_inventory)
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
_DEBUG = auto_stream_header.LONG
_DEBUG_EDITS = (
    (b'enum DebugType { DebugTypeAssert = 3 };',
     b'enum DebugType { DebugTypeAssert = 3, DebugTypeError = 6, DEBUGTYPE_6 = DebugTypeError };'),
    (b'    ~Debug();', b'    ~Debug();\n\n    template <typename T>\n'
     b'    Debug& operator<<(const T& value) { m_stream << value; return *this; }'),
)
_STREAM_INSERTION = (
    b'Debug& operator<<(const T& value) { m_stream << value; return *this; }',
    b'std::ostream& operator<<(const T& value) { return m_stream << value; }',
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
    if serial.DEBUG in paths:
        result['diagnostic_header'] = file_hash(auto_stream_header.__file__)
    if 'src/'+stream_tree.IDS in paths:
        from . import auto_id_linkage
        result['identifier_linkage'] = file_hash(auto_id_linkage.__file__)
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


def _debug_views(live, *, ranged=False, stream=False):
    """Always retain a stream insertion already present in accepted source."""
    current = live.get(serial.DEBUG, b'')
    legacy = current.replace(_STREAM_INSERTION[1], _STREAM_INSERTION[0])
    before = legacy.replace(_RANGE_TYPE[1], _RANGE_TYPE[0])
    for small, extended in _DEBUG_EDITS:
        before = before.replace(extended, small)
    if sha256(before).hexdigest() == serial._DEBUG_SHA:
        extended = before
        for small, large in _DEBUG_EDITS:
            extended = extended.replace(small, large)
        with_range = extended.replace(*_RANGE_TYPE)
        if legacy in (before, extended, with_range):
            output = with_range if ranged or legacy == with_range else extended
            if stream or legacy != current:
                output = output.replace(*_STREAM_INSERTION)
            return before, output
    return None, None


@lru_cache(maxsize=1)
def _linked_image(data):
    from match import ELF
    if sha256(data).hexdigest() == serial.PROGRAM_SHA:
        return ELF(data)


def _ids(files, live, config=None):
    """Keep only the referenced names in the full, pinned identifier registry."""
    path = 'src/'+stream_tree.IDS
    if path not in files or sha256(files[path]).hexdigest() != stream_tree.PINS.get(stream_tree.IDS):
        return
    registry = auto_headers._constants(auto_headers._clean(files[path]))
    if not registry:
        raise ReconError('expected the identifier registry')
    if path in live:
        current = auto_headers._constants(auto_headers._clean(live[path]))
        if (current and hasattr(config, 'original')
                and any(current[k][:2] == ('unsigned int', None) and registry[k][1] is not None
                        for k in current.keys() & registry.keys())):
            from . import auto_id_linkage
            image = _linked_image(config.original('bf2-linux-ia32').read_bytes())
            registry = auto_id_linkage.align(image, registry, current)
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
    if not groups:
        # The include can be transitive. The checked current declarations
        # suffice when the dependency closure names no registry entry. Never
        # reintroduce the full private definitions after verifying linkage.
        if path in live:
            files[path] = live[path]
        return
    if sum(map(len, groups.values())) > 32:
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


_STREAM_USERS = {
    'src/Game/GameEvents/ChangeSquadNameEvent.cpp': {'skipBits'},
    'src/Game/DemoRecorder/DemoRecorder.cpp': {'setBuffer', 'resetPositions', 'getBuffer', 'm_highWaterBits'},
}
_WATER = b'    unsigned int m_highWaterBits;\n'
_PUBLIC_WATER = b'public:\n'+_WATER+b'private:\n'


class _StreamMembers(type_declarations._Reader):
    """Keep complete public declarations, including any inline body, from the pinned input."""
    owner = 'dice::hfe::io::BitStream'

    def __init__(self, data):
        super().__init__(auto_headers._clean(data))
        self.methods = defaultdict(list)
        self.water = False
        self.scope(0, len(self.code))

    def member(self, pos, stop, head, row, access, body):
        if row['name'] != self.owner or row['bases'] or access != 'public':
            return
        if not body and ' '.join(head.split()) == 'unsigned int m_highWaterBits':
            self.water = True
        method = re.fullmatch(r'(?:inline\s+)?(?:(?:void|bool|(?:unsigned\s+)?int)\s+|'
                              r'(?:const\s+)?(?:(?:unsigned\s+)?char|void)\s*\*\s*)'
                              r'(setBuffer|resetPositions|getBuffer|skipBits)\s*\([^(){};]*\)(?:\s*const)?', head)
        if method:
            end = self.pairs[stop]+1 if body else stop+1
            self.methods[method[1]].append(b'    '+self.text[pos:end].encode()+b'\n')

    def render(self, base, names):
        if self.blocked or sum(row['name'] == self.owner for row in self.rows) != 1:
            return
        anchor = b'    bool readBits('
        if 'm_highWaterBits' in names:
            if not self.water or base.count(_WATER) != 1:
                return
            base = base.replace(_WATER, _PUBLIC_WATER)
        methods = names - {'m_highWaterBits'}
        if not methods <= self.methods.keys() or base.count(anchor) != 1:
            return
        additions = b''.join(member for name in sorted(methods) for member in self.methods[name])
        return base.replace(anchor, additions+anchor)


def _stream_view(path, code, original, current, variants):
    """Reconstruct any installed additions before extending the same layout for another owner."""
    wanted = {name for name in _STREAM_USERS.get(path, ())
              if re.search(r'(?:->|\.)\s*'+name+(r'\b' if name == 'm_highWaterBits' else r'\s*\('), code)}
    installed = set()
    members = None
    if current in variants:
        version = variants.index(current)
    else:
        members = _StreamMembers(original)
        installed = {name for name, declarations in members.methods.items() if declarations[0] in current}
        if _PUBLIC_WATER in current:
            installed.add('m_highWaterBits')
        version = next((i for i, v in enumerate(variants) if members.render(v, installed) == current), None)
        if version is None:
            return
    if re.search(r'(?:->|\.)setError\(', code):
        version = 2
    elif re.search(r'(?:->|\.)(?:clearError|hasError)\(', code):
        version = max(version, 1)
    if wanted or installed:
        return (members or _StreamMembers(original)).render(variants[version], wanted | installed)
    return variants[version]


def _prune_input_base(files, path, overlay):
    # Only the full input device API includes IBase. Retain the ordinary
    # compatibility check and every independent route to the same header.
    base = 'src/'+stream_tree.BASE
    if overlay['conflicts'] or base not in overlay['reused'] or auto_storage.INPUT not in overlay['reused']:
        return
    graph = type_inventory.graph({k[4:]: v for k, v in files.items()})
    reachable = type_inventory.closure(graph, path[4:])
    if (auto_storage.INPUT[4:] in reachable and stream_tree.BASE not in reachable
            and not any(graph['unresolved'][p] for p in reachable)):
        del files[base]
        overlay['reused'].remove(base)


@lru_cache(maxsize=32)
def _event_checks(image, data, index):
    """Keep every variant for the constructor check, including non-extra entries."""
    from match import ELF
    from match.unit import run_unit
    _, report, _ = run_unit(image, ELF(data), index)
    return [r for r in report['checks'] if r['check'] == 'functions']


def _event_replay(view, path, inputs, live, dedicated):
    """Recreate the paired source edits when a prior trial installed the inline members."""
    event = re.fullmatch(r'src/Game/(?:GameEvents|Common)/(\w+Event)\.cpp', path, re.ASCII)
    key = getattr(view, 'pool_unit', None)
    sibling = path[:-4]+'.h'
    if not event or not key or b'extern const int GE' not in live.get(sibling, b''):
        return
    from . import auto, auto_data, auto_globals, auto_owners, auto_plan, auto_publish, auto_startup, build
    try:
        folder = auto_plan.folder(view)
        state = auto.read(folder/'run.json')
        batch = state.get('batch')
        if (not state.get('snapshot') or {'active', 'pending', 'pending_type', 'paused'} & state.keys()
                or batch and batch['phase'] not in state.get('checked', [])):
            return
        plan, items, rows = auto_publish._queue(view, folder, state)
        spec = plan['profile']['spec']
        unit = plan['description']['units'][key]
        if (plan['units'] != {key: path} or plan.get('experiments') or not rows
                or any(item['unit'] != key for item in items)
                or unit['source'] != path or unit['bodies'].keys() != rows.keys()
                or plan['description']['option_sets'][unit['option_set']] != spec
                or ('-DDEDICATED=1' in spec['options']) != dedicated
                or plan['profile']['program_sha256'] != serial.PROGRAM_SHA):
            return
        owner = auto_owners.Owner(view, state, plan, key, {i['symbol']: i for i in items}, rows)
        row = next(iter(rows.values()))
        deps = owner.dependencies
        if (auto_owners.project(deps) != inputs.keys()
                or build.dependency_hashes(folder/'current', deps) != deps
                or not auto_owners.hashes(inputs).items() <= state['files'].items()
                or any(r['source_sha256'] != state['files'][path] or r['dependencies'] != deps
                       or r['object_sha256'] != row['object_sha256'] for r in rows.values())):
            return
        # Reopen the receipt and check the input bytes on every call. Only
        # the pure comparison can be shared across scheduler refreshes.
        obj = auto_data._cached(view.root, key, row)
        image = auto_globals._image(view.original(auto_plan.PROGRAM).read_bytes())
        record = image.file_record(int(key.split(':')[1]))
        if (sha256(image.data).hexdigest() != serial.PROGRAM_SHA or build.record_key(record) != key
                or record.name != event[1]+'.cpp'):
            return
        checks = _event_checks(image, obj.data, record.index)
        scoped = [s for s in image.symtab if s.scope == record.scope]
        header = auto_headers._prepare(sibling, inputs[sibling], inputs.keys() | live.keys(),
                                       inputs.keys()-{path}, dedicated=dedicated is True, reuse=False)
        text = owner.clean(inputs[path]).decode()
        linked = auto_startup._event_id(image, scoped, checks, event[1], text, header)
        if linked:
            text, header = auto_startup._inline_constructor(checks, event[1], *linked)
            if header.encode() == live[sibling]:
                return {path: owner.clean(text.encode()), sibling: live[sibling]}
    except (OSError, ValueError, LookupError, TypeError, AttributeError, ReconError):
        return


_FILE_SYSTEM = 'src/IO/File/IFileSystem.h'
_FILE_SYSTEM_SHA = 'f69a259edd5180e59ce610bd3e69f516a8eaa8868874ca95e3ef7e58c2849d40'


def _vector_dependency(files, live, narrowed, updates):
    """The narrower stream drops the vector declaration used by the file interface."""
    name = _FILE_SYSTEM
    if name not in files or name not in live:
        return
    original = auto_headers._clean(files[name]).encode()
    if sha256(original).hexdigest() != _FILE_SYSTEM_SHA:
        return
    # Fill the blank line after the guard. No source or declaration moves.
    with_vector = original.replace(b'\n\n#include "../Stream/IStream.h"',
                                   b'\n#include <vector>\n#include "../Stream/IStream.h"', 1)
    if live[name] == with_vector:
        files[name] = with_vector
    elif live[name] == original and 'src/IO/Stream/IStream.h' in narrowed and with_vector != original:
        updates[name] = with_vector


def prepare(path, inputs, live, *, dedicated, config=None):
    """Return proposed files, extra live dependencies and the normal header overlay."""
    files = auto_headers.owner_inputs(path, inputs)
    files = auto_interfaces.project(config, path, files)
    code = source.masked(files[path].decode())
    debug_pin = sha256(files.get(serial.DEBUG, b'')).hexdigest()
    stream_insert = debug_pin in (auto_stream_header.STREAM_LONG, auto_stream_header.STREAM_SHORT)
    debug, extended_debug = _debug_views(live, ranged=bool(re.search(r'\bDEBUGTYPE_7\b', code)),
                                         stream=stream_insert)
    checked = live if not debug else live | {serial.DEBUG: debug}
    files, extra = serial.inputs(path, files, checked)
    files = files.copy()
    _ids(files, live, config if dedicated else None)
    enums = _enums(files)
    narrowed = {name: live[name] for name, (full, narrow) in _NARROW.items()
                if sha256(files.get(name, b'')).hexdigest() == full
                and sha256(live.get(name, b'')).hexdigest() == narrow}
    files.update(narrowed)

    # Extend the compared stream only for operations used in this source.
    stream = files.get(serial.STREAM, b'')
    updates = {}
    _vector_dependency(files, live, narrowed, updates)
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
        if current and stream:
            view = _stream_view(path, code, original, current, (base, extended, ranged))
            if view:
                files[serial.STREAM] = current
                if view != current:
                    updates[serial.STREAM] = view
                _prune(files, path)
            elif path in _STREAM_USERS:
                # Even if the minimal include closure already selected the
                # subset, let ordinary overlay checks report the conflict.
                files[serial.STREAM] = inputs[serial.STREAM]

    # Compare the ordinary declarations with the original release macro
    # removed from both temporary views. Restore it verbatim on output.
    staged = live.copy()
    macro = stream_tree.ASSERT_MACRO.encode()
    if debug and serial.DEBUG in files and files[serial.DEBUG] == live[serial.DEBUG]:
        # A family replay already consumed the checked production assertion macro.
        updates[serial.DEBUG] = live[serial.DEBUG]
        staged[serial.DEBUG] = files[serial.DEBUG] = live[serial.DEBUG].replace(macro, b'')
    elif debug and debug_pin in (_DEBUG, auto_stream_header.STREAM_LONG,
                                 auto_stream_header.SHORT, auto_stream_header.STREAM_SHORT):
        updates[serial.DEBUG] = extended_debug
        staged[serial.DEBUG] = files[serial.DEBUG] = live[serial.DEBUG].replace(macro, b'')
    overlay = auto_headers.propose(staged, files, files.keys()-{path}, dedicated=dedicated)
    sibling = path[:-4]+'.h'
    if overlay['conflicts'] == {sibling: 'incompatible existing header'}:
        if pair := _event_replay(config, path, inputs, live, dedicated):
            files.update(pair)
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
    if auto_storage.INPUT in narrowed:
        _prune_input_base(files, path, overlay)
    from . import auto_component_base
    auto_component_base.reconcile(config, files, live, overlay, dedicated=dedicated)
    return files, extra, overlay
