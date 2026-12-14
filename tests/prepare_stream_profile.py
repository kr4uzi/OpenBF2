"""Freeze stream discovery and disjoint reference lifetime probes before scoring."""
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import prepare_dice
from match import ELF
from match.layout import derive
from recon import profiles, stream_factory, stream_peers, stream_registration, stream_source, types
from recon.config import Config
from recon.util import dumps


TARGET = ROOT/'targets/bf2-linux-ia32'
BASE = 'cache/calibration-inputs/stream-profile/'
REFERENCE = 'f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582'
# All the attributed strong functions in two previously unmeasured interface
# implementations. Keep every variant at its own address, including deletion.
RESERVED = {
    '33:2990': ('IObjectTemplate', [32500, 41429, 52974, 17961, 26840, 57588]),
    '33:2996': ('IPlayer', [47642, 27655, 40447, 64417, 26264, 14111]),
}
OPERATIONS = [('C2Ev', 'constructor'), ('C1Ev', 'constructor'), ('D2Ev', 'destructor'),
              ('D1Ev', 'destructor'), ('D0Ev', 'destructor'), ('10getWeakPtrEv', 'call')]


def reserved(program):
    functions = derive(program)[0]
    units, probes, sources = {}, [], {}
    for key, (name, symbols) in RESERVED.items():
        path = 'Game/Objects/'+name+'.cpp'
        prefix = '_ZN4dice3hfe5world'+str(len(name))+name
        rows = [r for r in functions if r['binding'] == 'global'
                and f"{r['symbol_table']}:{r['unit_index']}" == key]
        if [(r['symbol_index'], r['name'], r['unit']) for r in rows] != [
                (sid, prefix+suffix, name+'.cpp') for sid, (suffix, _) in zip(symbols, OPERATIONS, strict=True)]:
            raise ValueError('unexpected interface population '+name)
        data = subprocess.check_output(['git', 'cat-file', 'blob', REFERENCE+':Code/BF2/'+path], cwd=ROOT)
        sources[path] = data.decode('utf-8')
        units[key] = BASE+path
        for row, (_, kind) in zip(rows, OPERATIONS, strict=True):
            probes.append(dict(unit=key, symbol='33:'+str(row['symbol_index']), kind=kind,
                               evidence=row['name']+' in '+path+' from '+REFERENCE))
    return units, probes, sources


def freeze(label, doc, sources):
    for name, text in sources.items():
        prepare_dice.game.publish(BASE+name, text.encode())
    pins = {BASE+k: sha256(v.encode()).hexdigest() for k, v in sources.items()}
    data = dumps(dict(doc, pins=pins, includes=[BASE.rstrip('/')])).encode()
    path = 'cache/stream-profile-'+label+'.json'
    prepare_dice.game.publish(path, data)
    return dict(path=path, sha256=sha256(data).hexdigest())


def prepare():
    config = Config(ROOT)
    initial = profiles.plan(TARGET/'dice.json')
    item = types.proposal(config, TARGET/'memstream-interfaces.json')
    program = ELF.read(config.original(item.doc['program']))
    evidence = stream_registration.collect(program)
    prior = stream_factory.candidate(item.proposed, evidence['rows'], stream_peers.declarations(config))
    sources = stream_source.candidate(prior, program)
    del sources[stream_factory.MODULE_PATH]
    # Apply the implicit nonvirtual base destructor policy consistently in
    # both snapshots. Leave the two withheld implementations byte-identical.
    base = 'Core/IPersistant.h'
    destructor = 'protected:\n    ~IPersistant() {}\n'
    if sources[base].count(destructor) != 1:
        raise ValueError('changed persistence interface')
    sources[base] = sources[base].replace(destructor, '')
    settings = list(prepare_dice.choices())
    if item.doc['options'] != ['-fno-pic']+settings[0]:
        raise ValueError('changed option order')
    units = {k: BASE+v.removeprefix(item.prefix) for k, v in item.doc['units'].items()}
    units[stream_source.UTILITY] = BASE+stream_source.PATH
    probes = item.doc['probes']+[dict(unit=stream_source.UTILITY, symbol='33:28427',
                                     kind='accessor', evidence='calcSeek bounds and translates a cursor offset')]
    train = dict(item.doc, units=units, probes=probes, options=['-fno-pic'],
                 axes=dict(settings=[settings[i] for i in (0, 1, 9, 10)]))
    headers = {n: text for n, text in sources.items() if not n.endswith('.cpp')}
    units, probes, reserve = reserved(program)
    test = dict(train, units=units, probes=probes, axes={})
    return dict(initial, discovery=freeze('discovery', train, sources),
                holdout=freeze('holdout', test, headers | reserve))


if __name__ == '__main__':
    result = prepare()
    if result != profiles.plan(TARGET/'stream-profile.json'):
        raise ValueError('stream declaration differs from registered profile')
    print(dumps(result), end='')
