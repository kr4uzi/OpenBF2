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


def compile_units(execute, work):
    rows = []
    for unit in UNITS:
        obj = Path(unit).stem+'.obj'
        command = ['wine', '/opt/msvc1310/bin/cl.exe', '/nologo', '/c', '/O2', '/MD', '/DDEDICATED=1',
                   r'/IZ:\opt\msvc1310\include', r'/IZ:\opt\msvc1310\psdk\include', r'/IZ:\checkout',
                   '/Fo'+obj, 'Z:\\checkout\\'+unit.replace('/', '\\')]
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
            row.update(bytes=len(data), sha256=sha256(data).hexdigest(), comp_id=[96, 3077])
        rows.append(row)
    return rows


def run(config, name):
    sources = candidate(config.root, name)
    _, kit, _, installed = toolchains.check_install(config, KIT)
    parent = config.root/'cache/work'
    parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=parent) as temp:
        tree, work = Path(temp)/'sources', Path(temp)/'work'
        for path, text in sources.items():
            (tree/path).parent.mkdir(exist_ok=True, parents=True)
            (tree/path).write_bytes(text.encode())
        with toolchains.proof_runner(config, KIT, kit, work=work, checkout=False,
                                     readonly_sources=((tree, '/checkout'),)) as execute:
            rows = compile_units(execute, work)
    return dict(scope='compile-only', candidate=digest(sources), rootfs=installed['rootfs'], compiles=rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('candidate', type=Path)
    args = parser.parse_args()
    try:
        report = run(Config(Path.cwd()), args.candidate)
    except (OSError, ValueError, ReconError) as error:
        parser.error(str(error))
    print(dumps(report), end='')
    return int(any(r['status'] for r in report['compiles']))


if __name__ == '__main__':
    raise SystemExit(main())
