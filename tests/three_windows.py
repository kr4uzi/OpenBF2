"""Compile a saved three-unit candidate in the local Windows kit. No retail comparison."""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import re
import tempfile
import time

from recon import kitproof, toolchains
from recon.config import Config, ReconError
from recon.util import digest, dumps


KIT = 'msvc1310'
# Checked kit rootfs in the committed proof. The local image ID can vary
# across installations of this same filesystem.
ROOTFS = 'c95a72b0c57b18a95c0f68bd7d91aea99dd1edef73bd9a716fbe24e33123907d'
UNITS = ('Math/Mat3.cpp', 'Game/GameServer/Vote.cpp', 'Game/GameLogic/ActionBuffer.cpp')
FILES = {*UNITS, 'Math/Mat3.h', 'Game/GameServer/Vote.h', 'Game/GameLogic/ActionBuffer.h',
         'Core/IBase.h', 'Core/System.h', 'Platform/X87Compat.h', 'IO/Input/Input.h',
         'IO/Input/PlayerInput.h', 'Game/Common/PlayerAction.h', 'Game/Common/PlayerActionArithmetic.h'}


def candidate(root, name):
    folder = root/name
    if folder.resolve() != folder or not re.fullmatch(
            'state/three-units/[0-9a-f]{64}/candidates/[0-9a-f]{64}', folder.relative_to(root).as_posix()):
        raise ValueError('expected a saved three-unit candidate directory')
    sources = {}
    for path in folder.rglob('*'):
        key = path.relative_to(folder).as_posix()
        if path.is_symlink():
            raise ValueError('linked candidate input')
        if path.is_dir():
            continue
        if key not in FILES or not path.is_file() or path.stat().st_size > 1024*1024:
            raise ValueError('unexpected candidate input')
        sources[key] = path.read_bytes().decode('utf-8')
    if sources.keys() != FILES or digest(sources) != folder.name:
        raise ValueError('incomplete or changed three-unit candidate')
    return sources


def compile_command(unit):
    return ['wine', '/opt/msvc1310/bin/cl.exe', '/nologo', '/c', '/O2', '/MD', '/DDEDICATED=1',
            r'/IZ:\opt\msvc1310\include', r'/IZ:\opt\msvc1310\psdk\include', r'/IZ:\checkout',
            '/Fo'+Path(unit).stem+'.obj', 'Z:\\checkout\\'+unit.replace('/', '\\')]


def compile_units(execute, work, *, objects=None):
    rows = []
    for unit in UNITS:
        obj = Path(unit).stem+'.obj'
        command = compile_command(unit)
        start = time.monotonic()
        result = execute(command, capture=True, merged=True)
        row = dict(unit=unit, command=command, status=result.returncode, output=result.stdout,
                   seconds=round(time.monotonic()-start, 3))
        if not result.returncode:
            directory = os.open(work, os.O_RDONLY | os.O_DIRECTORY)
            try:
                data = toolchains.read_work_file(directory, obj)
            finally:
                os.close(directory)
            if kitproof.comp_id(data) != (96, 3077):
                raise ValueError('unexpected compiler identity')
            if objects is not None:
                if len(data) > 1024*1024:
                    raise ValueError('oversized pilot object')
                objects[obj] = data
            row.update(bytes=len(data), sha256=sha256(data).hexdigest(), comp_id=[96, 3077])
        rows.append(row)
    return rows


def local_identity(config, installed):
    if installed['rootfs'] != ROOTFS:
        raise ValueError('unexpected kit rootfs for Windows pilot')
    # Query the same local engine as proof_runner, even if a build host is configured.
    result = toolchains.engine(config, ['image', 'inspect', '--format', '{{.Id}}',
                                        toolchains.image_tag(config, KIT)], capture_output=True, text=True)
    image = result.stdout.strip().removeprefix('sha256:')
    if result.returncode or not re.fullmatch('[a-f0-9]{64}', image):
        raise ValueError('missing local kit image identity')
    return dict(kit=KIT, image=image, rootfs=installed['rootfs'])


def save_objects(folder, report, objects):
    folder.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=folder.parent) as temp:
        pending = Path(temp)/'objects'
        pending.mkdir(mode=0o700)
        for name, data in objects.items():
            (pending/name).write_bytes(data)
        receipt = dumps(report).encode()
        if len(receipt) > 1024*1024:
            raise ValueError('oversized pilot compilation record')
        (pending/'results.json').write_bytes(receipt)
        pending.rename(folder)


def run(config, name, *, save=False):
    sources = candidate(config.root, name)
    key = digest(sources)
    folder = config.root/'state/win-three'/key
    if save and (folder.resolve() != folder or folder.exists()):
        raise ValueError('linked or existing Windows pilot output directory')
    _, kit, _, installed = toolchains.check_install(config, KIT)
    if save:
        identity = local_identity(config, installed)
    objects = {} if save else None
    parent = config.root/'cache/work'
    parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=parent) as temp:
        tree, work = Path(temp)/'sources', Path(temp)/'work'
        for path, text in sources.items():
            (tree/path).parent.mkdir(exist_ok=True, parents=True)
            (tree/path).write_bytes(text.encode())
        with toolchains.proof_runner(config, KIT, kit, work=work, checkout=False,
                                     readonly_sources=((tree, '/checkout'),)) as execute:
            rows = compile_units(execute, work, objects=objects)
    report = dict(scope='compile-only', candidate=key, rootfs=installed['rootfs'], compiles=rows)
    if save and not any(row['status'] for row in rows):
        report.update(identity=identity, pins=installed['inputs'],
                      sources={p: sha256(s.encode()).hexdigest() for p, s in sources.items()})
        save_objects(folder, report, objects)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--save', action='store_true', help='save all three successful objects and their '
                        'compilation record under state/win-three/<candidate digest>')
    parser.add_argument('candidate', type=Path)
    args = parser.parse_args()
    try:
        report = run(Config(Path.cwd()), args.candidate, save=args.save)
    except (OSError, ValueError, ReconError) as error:
        parser.error(str(error))
    print(dumps(report), end='')
    return int(any(r['status'] for r in report['compiles']))


if __name__ == '__main__':
    raise SystemExit(main())
