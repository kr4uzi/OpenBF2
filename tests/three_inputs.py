"""Rebuild the fixed three-unit source snapshot from the local reference commit."""
from hashlib import sha256
from contextlib import closing
import json

import dice_discovery
import logic_source_edits
import matrix_source_edits
import prepare_dice
import prepare_game
import prepare_mat3
from match.layout import derive
from recon import calibration, disasm
from recon.util import digest, dumps

ROOT = prepare_game.ROOT
PREFIX = 'cache/calibration-inputs/three-units/'
BASE_DIGEST = 'd2562214fd084f088e2a5284fb094bb7238fa07c9a73a13f049ca488ffdde0a7'
# All attributed functions, including constructor variants, local startup
# functions and emitted template copies. Do not select by candidate output.
UNITS = {
    '33:3809': ('Math/Mat3.cpp', [18277, 34328, 14114, 67821, 25129, 3811, 3812, 3813]),
    '33:992': ('Game/GameServer/Vote.cpp', [
        55785, 61367, 34680, 30845, 19539, 13954, 45432, 46025, 25662, 30073,
        18173, 36529, 51335, 15874, 996, 997, 998, 27079, 45646, 53214, 45595, 35071]),
    '33:571': ('Game/GameLogic/ActionBuffer.cpp', [
        16218, 65094, 50516, 48484, 49812, 34358, 24738, 45664, 46565, 575, 576, 577, 41977, 38931, 46696]),
}


def prepare(config):
    if config.data['reference']['commit'] != prepare_game.reference.REVISION:
        raise ValueError('changed reference revision')
    sources, definitions = dice_discovery.prepare()
    kinds = {i: k for _, probes in definitions.values() for i, k, _ in probes}
    kinds.update(dict.fromkeys(prepare_mat3.METHODS, 'float'))
    kinds.update({16218: 'constructor', 50516: 'destructor', 55785: 'constructor', 51335: 'accessor'})
    kinds.update(dict.fromkeys((41977, 38931, 46696, 27079, 45646, 53214, 45595, 35071), 'container'))
    sources.update({'Math/'+p: t for p, t in prepare_mat3.prepare().items()})
    logic_source_edits.apply(sources)
    matrix_source_edits.apply(sources)
    if digest(sources) != BASE_DIGEST:
        raise ValueError('changed three-unit baseline')
    profile = json.loads((ROOT/'targets/bf2-linux-ia32/pilot.json').read_bytes())['profile']
    profile.update(options=['-fno-pic', *next(prepare_dice.choices())], macros=['DEDICATED=1'],
                   axes={}, units={}, includes=[PREFIX[:-1]], pins={}, probes=[])
    for path, text in sorted(sources.items()):
        data = text.encode()
        prepare_game.publish(PREFIX+path, data)
        profile['pins'][PREFIX+path] = sha256(data).hexdigest()
    for unit, (path, indices) in UNITS.items():
        profile['units'][unit] = PREFIX+path
        for index in indices:
            profile['probes'].append(dict(unit=unit, symbol='33:'+str(index), kind=kinds.get(index, 'call'),
                                          evidence='File ownership or weak emission in '+path))
    name = 'cache/three-units.json'
    prepare_game.publish(name, dumps(profile).encode())
    doc, axes = calibration.declaration(config, name)
    search = calibration.prepare(config, doc, axes)
    verify_scope(search)
    return search, sources


def verify_scope(search):
    rows, _, _ = derive(search.program)
    expected = {}
    for row in rows:
        index = row['emitted_index'] if row['binding'] == 'weak' else row['unit_index']
        key = str(row['symbol_table'])+':'+str(index)
        if key in UNITS:
            expected[str(row['symbol_table'])+':'+str(row['symbol_index'])] = key
    actual = {sid: item['unit'] for sid, item in search.dice.items()}
    if (actual != expected or len({p['address'] for p in search.dice.values() if p['size']}) != len(expected)
            or len(expected) != 45):
        raise ValueError('changed ownership or duplicate address in pilot')
    for unit in UNITS:
        key = tuple(map(int, unit.split(':')))
        if not any(s.scope == key and s.kind == 1 and s.name == '_ZSt8__ioinit' for s in search.program.symtab):
            raise ValueError('missing original iostream initializer for '+unit)


def streams(sources):
    result = sources.copy()
    for path, _ in UNITS.values():
        if '#include <iostream>' not in sources[path]:
            result[path] = '#include <iostream>\n'+sources[path]
    return result


def copy_constructor(search, sources):
    """The original emitted list insertion calls an out-of-line copy constructor."""
    ctor = '_ZN4dice3hfe12PlayerActionC1ERKS1_'
    definitions = search.program.functions.get(ctor, [])
    if len(definitions) != 1 or not definitions[0].size:
        raise ValueError('missing unique linked copy constructor')
    db = disasm.open_index(search.config, search.doc['program'], expected_sha=search.doc['program_sha256'])
    if db is None:
        raise ValueError('prepare the original disassembly index first')
    with closing(db):
        function = disasm.read_function(db, search.dice['33:38931']['name'])
        if not function or not function['coverage'] or ctor not in function['listing']['callees']:
            raise ValueError('missing copy constructor call in list insertion')
    path = 'Game/Common/PlayerAction.h'
    text = sources[path]
    start = text.index('    PlayerAction() {}')
    end = text.index('    void set(', start)
    declaration = '    PlayerAction() {}\n    PlayerAction(const PlayerAction&);\n\n'
    return {**sources, path: text[:start]+declaration+text[end:]}


def portable(sources):
    """Keep the arithmetic type aliases used by these three files on both platforms."""
    path = 'Platform/X87Compat.h'
    action = 'Game/Common/PlayerActionArithmetic.h'
    text = sources[path]
    aliases = ['typedef long double Real;', 'typedef Real BF2_X87_LIBRARY_RESULT;']
    if any(text.count(line) != 1 for line in aliases):
        raise ValueError('unexpected arithmetic type declarations')
    declarations = text[:text.index('#include')]+'namespace bf2x87 {\n'+'\n'.join(aliases)+'\n}\n#endif\n'
    quantization = sources[action]
    end = quantization.index('namespace dice { namespace hfe { namespace action_arithmetic')
    return {**sources, path: declarations, action: quantization[:end]+'#endif\n'}
