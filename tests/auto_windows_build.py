"""Isolated single-pass MSVC compilation for the fixed eight-unit pilot.

Only source bytes and kit fingerprints are sent to the configured build host.
The compiler command is the same one used by the previous Windows pilot.
"""
import base64
from hashlib import sha256
import inspect
import json
from pathlib import Path
import re
import shlex
import subprocess

from recon import kitproof, remote
from recon.config import ReconError
from recon.util import digest, file_hash
from three_windows import KIT, ROOTFS, compile_command, local_identity, save_objects
from windows_pilot import read_input, unique_keys


def _serve(payload):
    """Executed in memory on the build host. Mount only the staged sources."""
    import base64
    import os
    import tempfile
    import time
    from hashlib import sha256
    from recon import toolchains
    from recon.config import Config
    from recon.util import file_hash

    config = Config('.')
    if 'build_host' in config.data or len(payload['units']) not in (3, 8):
        raise ValueError('unexpected build host or unit count')
    folder = config.root/'toolchains'/KIT
    pins = {k: file_hash(folder/k) for k in ('lock', 'expect.toml', 'media.lock')}
    if pins != payload['pins']:
        raise ValueError('different kit inputs')
    _, spec, _, installed = toolchains.check_install(config, KIT)
    identity = local_identity(config, installed)
    rows = []
    with tempfile.TemporaryDirectory(dir=config.root/'cache/work') as temp:
        tree, work = Path(temp)/'sources', Path(temp)/'work'
        work.mkdir()
        for name, encoded in payload['files'].items():
            path = tree/name
            if not path.resolve().is_relative_to(tree.resolve()) or path.suffix not in ('.cpp', '.h', '.hpp', '.inl'):
                raise ValueError('invalid input path')
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open('xb') as out:
                out.write(base64.b64decode(encoded, validate=True))
            if file_hash(path) != payload['sources'][name]:
                raise ValueError('source changed during transfer')
        with toolchains.proof_runner(config, KIT, spec, work=work, checkout=False,
                                     readonly_sources=((tree, '/checkout'),)) as execute:
            for unit in payload['units']:
                if unit not in payload['files'] or not unit.endswith('.cpp'):
                    raise ValueError('missing source')
                command = compile_command(unit)
                start = time.monotonic()
                proc = execute(command, capture=True, merged=True)
                row = dict(unit=unit, command=command, status=proc.returncode,
                           seconds=round(time.monotonic()-start, 3))
                if proc.returncode:
                    row['errors'] = [line.strip()[:300] for line in (proc.stdout or '').splitlines()
                                     if 'error ' in line][:5]
                else:
                    fd = os.open(work, os.O_DIRECTORY | os.O_RDONLY)
                    try:
                        data = toolchains.read_work_file(fd, Path(unit).stem+'.obj')
                    finally:
                        os.close(fd)
                    if len(data) > 1024*1024:
                        raise ValueError('oversized pilot object')
                    row.update(bytes=len(data), sha256=sha256(data).hexdigest(),
                               data=base64.b64encode(data).decode('ascii'))
                rows.append(row)
    return dict(identity=identity, compiles=rows, pins=pins, sources=payload['sources'])


def _call(config, payload):
    # This kit uses a persistent Wine runner. The ordinary GCC transport
    # cannot run this workload. Reuse the existing local proof runner.
    if not remote.enabled(config):
        raise ReconError('configured build host required')
    host = config.local['build_host']
    script = '\n'.join(['import sys, json, re', 'from pathlib import Path', 'from recon import toolchains',
                        f'KIT={KIT!r}', f'ROOTFS={ROOTFS!r}', inspect.getsource(compile_command),
                        inspect.getsource(local_identity), inspect.getsource(_serve),
                        'print(json.dumps(_serve(json.load(sys.stdin))))'])
    command = 'cd '+shlex.quote(host['root'])+' && '+shlex.join(['python3', '-B', '-c', script])
    args = ['ssh', '-T', '-o', 'BatchMode=yes', '-o', 'StrictHostKeyChecking=yes', '-o', 'IdentitiesOnly=yes',
            '-o', 'ForwardAgent=no', '-o', 'ClearAllForwardings=yes', '-o', 'ConnectTimeout=10',
            '-i', host['identity_file'], host['host'], command]
    try:
        result = subprocess.run(args, input=json.dumps(payload).encode(), capture_output=True, timeout=300)
    except subprocess.TimeoutExpired:
        raise ReconError('Windows host timed out') from None
    if result.returncode:
        raise ReconError(f'Windows kit operation failed (exit {result.returncode})')
    return json.loads(result.stdout, object_pairs_hook=unique_keys)


def objects(config, files, units, *, compile=False):
    """Compile once in a disposable tree or recheck the recorded bytes offline."""
    pins = {k: file_hash(config.root/'toolchains'/KIT/k) for k in ('lock', 'expect.toml', 'media.lock')}
    sources = {k: sha256(data).hexdigest() for k, data in files.items()}
    if (len(units) not in (3, 8) or len({Path(name).stem.lower() for name in units}) != len(units)
            or set(units) != {p for p in files if p.endswith('.cpp')}
            or len(files) != len({p.lower() for p in files})
            or any(not remote.safe_name(p) or Path(p).suffix not in ('.cpp', '.h', '.hpp', '.inl')
                   for p in files)):
        raise ValueError('invalid pilot source set')
    commands = [compile_command(u) for u in units]
    key = digest([sources, pins, commands])
    folder = config.root/'state/auto/windows'/key
    if folder.resolve() != folder or compile and folder.exists():
        raise ValueError('linked or existing Windows pilot output')
    if compile:
        report = _call(config, dict(units=units, pins=pins, sources=sources,
                                    files={k: base64.b64encode(v).decode('ascii') for k, v in files.items()}))
    else:
        report = json.loads(read_input(folder/'results.json'), object_pairs_hook=unique_keys)
    identity = report['identity']
    if (identity['kit'] != KIT or identity['rootfs'] != ROOTFS or not re.fullmatch('[0-9a-f]{64}', identity['image'])
            or report['pins'] != pins or report['sources'] != sources or len(report['compiles']) != len(units)):
        raise ValueError('wrong kit or source identity')
    saved = {}
    for row, unit, command in zip(report['compiles'], units, commands):
        if row['unit'] != unit or row['command'] != command or type(row['status']) is not int:
            raise ValueError('unexpected compile request')
        name = Path(unit).stem+'.obj'
        if row['status']:
            if any(k in row for k in ('data', 'bytes', 'sha256')) or (folder/name).exists():
                raise ValueError('object attributed to failed compilation')
            continue
        data = base64.b64decode(row.pop('data'), validate=True) if compile else read_input(folder/name)
        if (len(data) != row['bytes'] or sha256(data).hexdigest() != row['sha256']
                or kitproof.comp_id(data) != (96, 3077)):
            raise ValueError('changed object or unexpected compiler')
        saved[name] = data
    if compile:
        save_objects(folder, report, saved)
    return folder, report, saved
