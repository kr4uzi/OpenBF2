"""Pin the two complete parent translation units alongside the ordered ia32 study."""
from hashlib import sha256
import posixpath
import re

import prepare_game as game
from recon import type_inventory, types
from recon.config import Config
from recon.util import digest, dumps


ROOT = game.ROOT
UNITS = {'33:3002': 'Scene/Object/Object.cpp', '33:1815': 'Game/Objects/Game/RotationalBundle.cpp'}
PROBES = [
    ('33:3002', '33:50638', 'call', 'Object::makeScript adjustment from IConsoleSaveable'),
    ('33:3002', '33:50855', 'container', 'Object::makeScript'),
    ('33:1815', '33:54189', 'call', 'RotationalBundle::getTransform adjustment from ISoundNode'),
    ('33:1815', '33:31347', 'call', 'RotationalBundle::getTransform'),
    ('33:1815', '33:34319', 'call', 'RotationalBundle::getVelocity adjustment from ISoundNode'),
    ('33:1815', '33:66536', 'accessor', 'RotationalBundle::getVelocity'),
]


def read(config):
    previous = types.request(config, 'targets/bf2-linux-ia32/type-batch.json')
    doc, prefix, sources = types.inputs(config, previous['snapshot'])
    revision, files = type_inventory.headers(config, sources=UNITS.values())
    if previous['revision'] != revision:
        raise ValueError('reference revision changed')
    raw = {}
    for path, data in files.items():
        try:
            raw[path] = data.decode('utf-8-sig')
        except UnicodeDecodeError:
            continue  # The include walk refuses any required input that did not decode.
    return doc, prefix, sources, raw


def add(raw, sources, unit):
    if unit == '33:1815':
        from bundle_parent_edits import adapt
    else:
        from object_parent_edits import adapt
    todo = [UNITS[unit]]
    while todo:
        path = todo.pop()
        if path in sources:
            continue
        if path not in raw:
            raise ValueError('unknown reference input '+path)
        text = sources[path] = adapt(raw, path)
        for name in re.findall(r'^\s*#\s*include\s*"([^"\n]+)"', text, re.M):
            local = posixpath.normpath(posixpath.join(posixpath.dirname(path), name))
            todo.append(local if local in raw else name)


def prepare(config):
    doc, prefix, sources, raw = read(config)
    for unit in UNITS:
        add(raw, sources, unit)
    # Preserve __FILE__ and every existing compiler path. Each study copies only
    # its own manifest into the isolated workspace.
    files = {prefix+name: value.encode() for name, value in sources.items()}
    units = doc['units'] | {unit: prefix+path for unit, path in UNITS.items()}
    probes = doc['probes']+[dict(unit=u, symbol=s, kind=k, evidence=e) for u, s, k, e in PROBES]
    pins = {name: sha256(data).hexdigest() for name, data in files.items()}
    if not doc['pins'].items() <= pins.items() or doc['units'].keys() & UNITS.keys():
        raise ValueError('changed ordered study input or unit')
    result = dict(doc, probes=probes, units=units, pins=pins)
    return result, files


def main():
    config = Config(ROOT)
    doc, files = prepare(config)
    request = types.request(config, 'targets/bf2-linux-ia32/camera-parents.json')
    if digest(doc) != request['snapshot']['sha256'] or request['snapshot']['path'] != 'cache/dice-camera-parents.json':
        raise ValueError('unexpected parent study digest '+digest(doc))
    for path, data in sorted(files.items()):
        game.publish(path, data)
    game.publish(request['snapshot']['path'], dumps(doc).encode())
    print(len(files), 'inputs,', len(doc['units']), 'units,', len(doc['probes']), 'probes,', digest(doc))


if __name__ == '__main__':
    main()
