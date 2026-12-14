"""Reproduce the ten-unit discovery corpus and two untouched metadata units."""
from hashlib import sha256
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from match import ELF
from match.layout import derive
from prepare_game import publish
from recon import profiles, type_inventory
from recon.config import Config
from recon.util import dumps


REVISION = 'f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582'
CLASSES = {'33:91': 'DemoAvailableInfo', '33:119': 'MapInfo'}
ROOT_PATH = profiles.AUTO_ROOT+'/'
TARGET = ROOT/'targets/bf2-linux-ia32/auto-profile.json'


def properties(rows):
    """All property reads and writes. Bulk serialization and lifecycle are separate APIs."""
    probes = []
    for row in rows:
        unit = f"{row['symbol_table']}:{row['unit_index']}"
        if unit not in CLASSES or row['binding'] != 'global':
            continue
        cls = CLASSES[unit]
        name = row['name']
        field = re.fullmatch(r'_ZNK?4dice3hfe'+str(len(cls))+cls+r'\d+((?:get|set)[A-Z]\w*)E(v|i|b|RKSs)', name)
        if not field:
            continue
        method, args = field.groups()
        kind = 'container' if method.startswith('getNetBuffer') else 'call' if args == 'RKSs' else 'accessor'
        reason = dict(container='reads the lazy vector buffer', call='assigns a string and marks dirty',
                      accessor='accesses a metadata field')[kind]
        probes.append(dict(unit=unit, symbol='33:'+str(row['symbol_index']), kind=kind,
                           evidence=f'{cls}::{method} {reason} in Game/{cls}.cpp at {REVISION}'))
    if len(probes) != 20:
        raise ValueError('unexpected metadata property population')
    return probes


def freeze(label, manifest):
    data = dumps(manifest).encode()
    path = 'cache/auto-profile-'+label+'.json'
    publish(path, data)
    return dict(path=path, sha256=sha256(data).hexdigest())


def prepare():
    config = Config(ROOT)
    old, discovery, names = profiles.auto_discovery(config)
    for old_name, new_name in names.items():
        data = (ROOT/old_name).read_bytes()
        if sha256(data).hexdigest() != discovery['pins'][new_name]:
            raise ValueError('changed discovery source '+old_name)
        publish(new_name, data)
    units = {u: 'Game/'+name+'.cpp' for u, name in CLASSES.items()}
    revision, files = type_inventory.headers(config, sources=tuple(units.values()))
    if revision != REVISION:
        raise ValueError('unexpected reference revision')
    pins = {k: h for k, h in discovery['pins'].items() if k not in discovery['units'].values()}
    for name in [*units.values(), 'Game/MapInfo.h', 'Game/DemoAvailableInfo.h', 'IO/BitStream.h']:
        data = files[name]
        publish(ROOT_PATH+name, data)
        pins[ROOT_PATH+name] = sha256(data).hexdigest()
    program = ELF.read(config.original(discovery['program']))
    holdout = dict(discovery, pins=pins, axes={}, probes=properties(derive(program)[0]),
                   units={k: ROOT_PATH+p for k, p in units.items()})
    return dict(old, discovery=freeze('discovery', discovery), holdout=freeze('holdout', holdout))


if __name__ == '__main__':
    prepared = prepare()
    if prepared != profiles.plan(TARGET):
        raise ValueError('automatic profile differs from registered inputs')
    print(dumps(prepared), end='')
