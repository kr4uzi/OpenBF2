"""Materialize a frozen, unverified reference candidate for the ia32 probe gate."""
from hashlib import sha256
import json
from pathlib import Path
import posixpath
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from recon.util import atomic_json

REVISION = 'f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582'
PREFIX = 'Code/BF2/'
DEST = 'cache/calibration-inputs/probes'
# File and symbol records from the executable. Each pair is a distinct address.
UNITS = {
    '33:1738': ('Game/Objects/Base/Camera.cpp', [
        (25511, 'accessor', 'Camera::getViewMode const, 14-byte member read'),
        (23148, 'accessor', 'CameraTemplate::setHasTarget, boolean store'),
        (15235, 'call', 'Camera::init calls RotationalBundle::init at +0xf'),
        (60004, 'float', 'Camera::addRecoilImpulse takes two float arguments'),
        (58978, 'float', 'implicitEulerSpring, x87 multiplication at +0x15'),
        (67191, 'float', 'Camera::updateCameraRecoil, x87 multiplication at +0x21'),
    ]),
    '33:3739': ('Physics/CollisionMeshTemplate.cpp', [
        (32612, 'constructor', 'CollisionMeshTemplate complete constructor C1'),
        (26380, 'destructor', 'CollisionMeshTemplate complete destructor D1'),
        (45429, 'accessor', 'getValidLodRaw non-const, signed bounds checks'),
        (18117, 'loop', 'getMaxBoundingRadius, back edge from +0x48 to +0x26'),
        (43097, 'loop', 'getAdjacentCollisionFaceIndices, back edge from +0x59 to +0x40'),
        (64673, 'container', 'addEdgeIndex calls vector insertion at +0x64'),
    ]),
}


def snapshot():
    """Follow quoted includes in both conditional arms, reading only pinned blobs."""
    tree = subprocess.check_output(['git', 'ls-tree', '-r', '-z', REVISION, '--', PREFIX], cwd=ROOT)
    blobs = {}
    for row in tree.split(b'\0'):
        if row.startswith(b'100644 blob '):
            header, path = row.decode().split('\t', 1)
            blobs[path.removeprefix(PREFIX)] = header.split()[2]
    todo = [name for name, _ in UNITS.values()]
    pins = {}
    with subprocess.Popen(['git', 'cat-file', '--batch'], cwd=ROOT, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as git:
        while todo:
            name = todo.pop()
            relative = DEST+'/'+name
            if relative in pins:
                continue
            key = blobs[name]
            git.stdin.write((key+'\n').encode())
            git.stdin.flush()
            actual, kind, size = git.stdout.readline().decode().split()
            data = git.stdout.read(int(size))
            if actual != key or kind != 'blob' or len(data) != int(size) or git.stdout.read(1) != b'\n':
                raise ValueError('invalid reference blob '+name)
            path = ROOT/relative
            if path.resolve() != path or path.is_symlink():
                raise ValueError('linked input '+relative)
            if path.exists():
                if path.read_bytes() != data:
                    raise ValueError('different cached input '+relative)
            else:
                path.parent.mkdir(exist_ok=True, parents=True)
                with path.open('xb') as stream:
                    stream.write(data)
            pins[relative] = sha256(data).hexdigest()
            for quoted in re.findall(rb'^\s*#\s*include\s*"([^"\n]+)"', data, re.M):
                header = quoted.decode().replace('\\', '/')
                local = posixpath.normpath(posixpath.join(posixpath.dirname(name), header))
                if local in blobs or header in blobs:
                    todo.append(local if local in blobs else header)
        git.stdin.close()
        if git.wait():
            raise ValueError('failed to read pinned inputs')
    return pins


def main():
    pilot = json.loads((ROOT/'targets/bf2-linux-ia32/pilot.json').read_bytes())
    doc = pilot['profile']
    for unit, (name, probes) in UNITS.items():
        doc['units'][unit] = DEST+'/'+name
        for index, kind, observation in probes:
            doc['probes'].append(dict(unit=unit, symbol='33:'+str(index), kind=kind,
                                      evidence=observation+'. Unverified source '+REVISION+' '+name))
    doc.update(pins=snapshot(), includes=[DEST], macros=['DEDICATED=1'])
    atomic_json(ROOT/'cache/probes.json', doc)
    print('cache/probes.json', len(doc['probes']), 'probes,', len(doc['pins']), 'pinned inputs')


if __name__ == '__main__':
    main()
