"""Freeze two disjoint sets of complete DICE units before varying ia32 flags."""
from hashlib import sha256
import json

import prepare_game as game
import prepare_mat3
import dice_discovery
import dice_holdout
from recon.util import dumps

BASE = 'cache/calibration-inputs/dice'
# Supplement the twelve existing probes with a mix of dispatch, arithmetic,
# bounds checks, vector operations, and large loops in those same two units.
EXTRA = {
    '33:1738': [
        (23612, 'call', 'Camera::disableCachedObject'),
        (12425, 'call', 'Camera::resetCameraView'),
        (36317, 'call', 'Camera::updateCameraView'),
        (60112, 'float', 'Camera::resetChaseCamera'),
        (11058, 'float', 'Camera::getActiveFOV'),
        (19567, 'call', 'Camera::handleMessage'),
        (29275, 'accessor', 'Camera::setInterpolatedMode'),
        (60407, 'accessor', 'Camera::setRecordingValid'),
        (23439, 'float', 'Camera::handleExplosion'),
        (39796, 'accessor', 'Camera::getAllowDynamicLights'),
    ],
    '33:3739': [
        (68308, 'accessor', 'CollisionMeshTemplate::setVersionToLoad'),
        (60101, 'loop', 'CollisionMeshTemplate::verify'),
        (59254, 'container', 'CollisionMeshTemplate::buildEdgeInfo'),
        (29680, 'accessor', 'CollisionMeshTemplate::isGeomValid'),
        (56914, 'accessor', 'CollisionMeshTemplate::isLodValid'),
        (66588, 'container', 'CollisionMeshTemplate::getVertexCount'),
        (56384, 'float', 'CollisionMeshTemplate::getBoundingRadius'),
        (34275, 'container', 'CollisionMeshTemplate::addVertex'),
        (26213, 'container', 'CollisionMeshTemplate::addFace'),
        (48524, 'loop', 'CollisionMeshTemplate::getBoundingBoxMinMax'),
    ],
}


def choices():
    """Each row changes one factor relative to the first row."""
    base = ['-fno-omit-frame-pointer', '-fno-strict-aliasing', '-march=i686', '-fno-exceptions', '-O2']
    yield base
    for i, value in [(4, '-O3'), (3, None), (2, None), (1, None), (0, '-fomit-frame-pointer')]:
        yield base[:i] + ([value] if value else []) + base[i+1:]
    for flag in ('-finline-functions', '-fno-inline', '-ffast-math', '-fmerge-all-constants',
                 '-ffunction-sections', '-fstack-check', '-falign-functions=1', '-fpack-struct'):
        yield base+[flag]


def discovery():
    sources = game.prepare()
    game.camera_probe_edits.apply(sources)
    game.mesh_probe_edits.apply(sources)
    units = {u: (name, probes+EXTRA[u]) for u, (name, probes) in game.reference.UNITS.items()}
    additional, other = dice_discovery.prepare()
    if any(sources[n] != additional[n] for n in sources.keys() & additional.keys()):
        raise ValueError('inconsistent shared headers')
    sources.update(additional)
    units.update(other)
    for name, text in prepare_mat3.prepare().items():
        sources['Math/'+name] = text
    units['33:3809'] = ('Math/Mat3.cpp', [(i, 'float', 'Mat3::'+method)
                                          for i, method in prepare_mat3.METHODS.items()])
    return sources, units


def freeze(label, sources, units):
    doc = json.loads((game.ROOT/'targets/bf2-linux-ia32/pilot.json').read_bytes())['profile']
    doc.update(macros=['DEDICATED=1'], includes=[BASE], options=['-fno-pic'])
    if label == 'discovery':
        doc['axes'] = {'settings': list(choices())}
    for name, text in sorted(sources.items()):
        data = text.encode()
        path = BASE+'/'+name
        game.publish(path, data)
        doc['pins'][path] = sha256(data).hexdigest()
    for unit, (name, probes) in units.items():
        doc['units'][unit] = BASE+'/'+name
        for index, kind, observation in probes:
            doc['probes'].append(dict(unit=unit, symbol='33:'+str(index), kind=kind,
                                      evidence=observation+' in '+name+' from '+game.reference.REVISION))
    path = 'cache/dice-'+label+'.json'
    data = dumps(doc).encode()
    game.publish(path, data)
    print(label, len(doc['probes']), 'probes in', len(units), 'units', sha256(data).hexdigest())
    return dict(path=path, sha256=sha256(data).hexdigest())


def main():
    anchors = ['33:'+str(index) for _, probes in game.reference.UNITS.values() for index, _, _ in probes]
    plan = dict(version=2, anchors=anchors, worker_includes=['src', 'include'],
                discovery=freeze('discovery', *discovery()),
                holdout=freeze('holdout', *dice_holdout.prepare()))
    if plan != json.loads((game.ROOT/'targets/bf2-linux-ia32/dice.json').read_bytes()):
        raise ValueError('prepared inputs differ from the registered study')


if __name__ == '__main__':
    main()
