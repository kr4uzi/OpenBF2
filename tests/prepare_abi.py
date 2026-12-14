"""Prepare a fixed-option diagnostic from the two already evaluated DICE sets."""
import argparse
from hashlib import sha256

import prepare_dice as dice
import geometry_source_edits
import logic_source_edits
import mesh_abi
import matrix_source_edits
import stream_source_edits
import vector_source_edits
from recon import build, profiles
from recon.config import Config
from recon.util import digest, dumps

ROOT = dice.game.ROOT
PLAN = ROOT/'targets/bf2-linux-ia32/dice.json'
PINS = {
    'dice-abi-ordered': 'cd513f06417dfb3f612e6c139eb3f854c16a1134df769064a08c371f1fec64af',
    'dice-abi-fixed': '61d3c32c3f4d9e81170d181011104265c67aa737aa6b8e72f77deb7b8172aad3',
    'dice-abi-reduced': 'e3ca4a73a805782933af3b8c4b20cf68d5a66162dfeeb60d784be542600a7155',
}


def variant():
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--exploratory', dest='label', action='store_const', const='dice-abi-fixed',
                       help='include rejected shared-header changes')
    group.add_argument('--ordered', dest='label', action='store_const', const='dice-abi-ordered',
                       help='compare vector and mesh definition changes with the reduced snapshot')
    return parser.parse_args().label or 'dice-abi-reduced'


def combine(first, last, base):
    """Retain all identities and option order, including the original macros."""
    fields = ('program', 'program_sha256', 'kit', 'language', 'options', 'includes', 'macros')
    if (any(first[k] != last[k] for k in fields) or first['includes'] != [dice.BASE]
            or set(first['axes']) != {'settings'} or last['axes']):
        raise ValueError('incompatible study settings')
    probes = first['probes']+last['probes']
    if (first['units'].keys() & last['units'].keys()
            or len({p['symbol'] for p in probes}) != len(probes)):
        raise ValueError('overlapping units or symbols')
    if any(first['pins'][k] != last['pins'][k] for k in first['pins'].keys() & last['pins'].keys()):
        raise ValueError('conflicting header pins')
    pins = first['pins'] | last['pins']
    if not all(name.startswith(dice.BASE+'/') for name in pins):
        raise ValueError('input outside study')
    units = {u: base+name[len(dice.BASE):] for u, name in (first['units'] | last['units']).items()}
    return dict(first, options=first['options']+first['axes']['settings'][0], axes={},
                includes=[base], probes=probes, units=units, pins={}), pins


def prepare(config, label):
    base = 'cache/calibration-inputs/'+label
    exploratory = label == 'dice-abi-fixed'
    plan = profiles.plan(PLAN)
    first, last = (profiles.component(config, plan[k])[0] for k in ('discovery', 'holdout'))
    doc, pins = combine(first, last, base)
    sources = {}
    for path, pin in pins.items():
        data = build.tree_path(config.root, path).read_bytes()
        if sha256(data).hexdigest() != pin:
            raise ValueError('changed source '+path)
        sources[path.removeprefix(dice.BASE+'/')] = data.decode()
    if exploratory:
        vector_source_edits.apply(sources)
    geometry_source_edits.apply(sources, exploratory)
    matrix_source_edits.apply(sources)
    logic_source_edits.apply(sources)
    stream_source_edits.apply(sources, exploratory)
    if label == 'dice-abi-ordered':
        mesh_abi.apply(sources)
    files = {base+'/'+name: text.encode() for name, text in sources.items()}
    doc['pins'] = {name: sha256(data).hexdigest() for name, data in files.items()}
    if digest(doc) != PINS[label]:
        raise ValueError('unexpected diagnostic manifest '+digest(doc))
    return doc, files


def main():
    label = variant()
    dice.main()
    doc, files = prepare(Config(ROOT), label)
    for name, data in files.items():
        dice.game.publish(name, data)
    dice.game.publish('cache/'+label+'.json', dumps(doc).encode())
    print('diagnostic', len(doc['probes']), 'functions in', len(doc['units']), 'units', digest(doc))


if __name__ == '__main__':
    main()
