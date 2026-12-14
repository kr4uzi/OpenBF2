"""Frozen, independently selected lifetime and direct component field probes."""
import re

from . import auto_profiles, destructor_ownership, header_drafts, type_inventory
from .calibration import require

UNITS = {'33:2007': 'Game/Objects/GameLogicComp/AbilityGLComp.cpp',
         '33:2098': 'Game/Objects/StrategicObjectComp.cpp'}
CHECKS = {
    '33:2007': {'constructor': [25329, 36278], 'destructor': [33357, 25775, 51305],
                'accessor': [48003, 20395]},
    '33:2098': {'constructor': [66651, 61370], 'destructor': [46055, 40764, 19949],
                'accessor': [37643, 28116]},
}
RULE = ('All strong component constructors and destructors, including each ABI entry, and direct '
        'component field stores and payload address getters. Compile the entire source files. '
        'Exclude delegation, shared state and the separate holder class. Require all probes.')
OMITTED = {
    '33:2007': {},
    '33:2098': {58096: 'global registration', 18122: 'global removal',
                34400: 'template call', 59627: 'template call', 59798: 'template call',
                19511: 'template call', 55506: 'template call', 28471: 'holder class',
                18971: 'holder class', 26462: 'holder class', 63673: 'holder class',
                18414: 'holder query', 63378: 'holder call and static state'},
}


def verify_tables(image):
    """Check the structural hypothesis from linked metadata before scoring any code."""
    reader = destructor_ownership.TypeEvidence(image)
    for unit, name, slot, slots in [('33:2007', 'AbilityGLComp', 15, 18),
                                    ('33:2098', 'StrategicObjectComp', 29, 31)]:
        owner = '4dice3hfe5world'+str(len(name))+name
        base = '4dice3hfe5world'+str(len(name)+1)+'I'+name
        require(not reader.objects.get('_ZTVN'+base+'E')
                and not any(s.name.startswith('_ZN'+base+'D') for s in image.symtab),
                'contradictory component metadata')
        table, entries = destructor_ownership.primary(reader, owner, base, slot, base_must_be_root=False)
        require(len(entries) == slots and
                [table['methods'][v]['symbol'] for v in ('D2', 'D1', 'D0')] ==
                ['33:'+str(i) for i in CHECKS[unit]['destructor']], 'unexpected component destructor slots')


def _adapt(path, data):
    """Convert only the pinned ia32 language and platform constructs used by these files."""
    text = data.decode('utf-8-sig').replace('#include <cstdint>', '#include <stdint.h>')
    text = text.replace('std::uint8_t', 'uint8_t').replace('std::intptr_t', 'int')
    if path.endswith('/IAbilityGLComp.h'):
        # The concrete class explicitly declares the virtual destructor before hasUpdate.
        # The abstract base has no separate table or destructor symbol in the original.
        text, n = re.subn(r'^    virtual ~IAbilityGLComp\(\) \{\}[^\n]*\n', '', text, flags=re.M)
        require(n == 1, 'expected one inferred ability interface destructor')
    if path.endswith('/IGameLogic.h'):
        text = text.replace('EventCategory : int;', 'EventCategory {};').replace(' : int {', ' {')
    if path.endswith('/IStrategicObjectComp.h'):
        text = text.replace('#include <type_traits>\n', '')
        text, n = re.subn(r'#if defined\(_M_IX86\)\nstatic_assert\(std::is_same<int, int>::value,\n'
                          r'[^\n]+\n#endif', 'typedef char CheckHandleWidth[sizeof(int) == 4 ? 1 : -1];', text)
        require(n == 1, 'changed component handle width check')
    if path.endswith('/StrategicObjectComp.cpp'):
        text = text.replace('static Vec3 position = {0.0f, 0.0f, 0.0f};', 'static Vec3 position(0.0f, 0.0f, 0.0f);')
        text, n = re.subn(r'#if defined\(_WIN64\) \|\| defined\(__LP64__\)\n(?://[^\n]*\n)+static_assert[^\n]*\n'
                          r'#else\nstatic_assert\(sizeof\(StrategicObjectComp\) == 24,[^\n]*\n#endif',
                          'typedef char CheckComponentSize[sizeof(StrategicObjectComp) == 24 ? 1 : -1];', text)
        require(n == 1, 'changed component layout check')
    return text.encode()


def materialize(config, root, discovery):
    revision, raw = type_inventory.headers(config, sources=UNITS.values())
    require(revision == auto_profiles.REVISION, 'unexpected component revision')
    shared = {k[len(root):]: v for k, v in discovery.items() if k.startswith(root) and not k.endswith('.cpp')}
    graph = type_inventory.graph(raw | shared)
    names = type_inventory.closure(graph, UNITS.values())
    values, pins = {}, {}
    for path in sorted(names):
        require(not graph['unresolved'][path], 'unresolved component include '+path)
        if path in shared:
            values[root+path] = shared[path]
            continue
        require(path in UNITS.values() or path.endswith('.h'), 'unregistered validation input')
        data, _, issues = header_drafts._convert(path, _adapt(path, raw[path]), graph)
        require(not issues, 'unsupported component input '+path+' '+str(issues[:2]))
        values[root+path] = data
        pins[path] = graph['sha256'][path]
    return values, pins
