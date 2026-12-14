"""Disposable MSVC compilation and offline replay of bounded sets of shared inputs."""
import base64
from hashlib import sha256
import inspect
import json
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

from . import kitproof, remote, toolchains
from .config import ReconError
from .util import digest, dumps, file_hash


KIT = 'msvc1310'
# Checked kit rootfs in the committed proof. The local image ID can vary
# across installations of this same filesystem.
ROOTFS = 'c95a72b0c57b18a95c0f68bd7d91aea99dd1edef73bd9a716fbe24e33123907d'


def read_input(path):
    if (path.resolve() != path or not path.is_file() or path.stat().st_nlink != 1
            or path.stat().st_size > 1024*1024):
        raise ValueError('missing, linked or oversized pilot input: '+path.name)
    return path.read_bytes()


def unique_keys(pairs):
    if len(dict(pairs)) != len(pairs):
        raise ValueError('duplicate key in compilation record')
    return dict(pairs)


def compile_command(unit, *, dedicated=True):
    return ['wine', '/opt/msvc1310/bin/cl.exe', '/nologo', '/c', '/O2', '/MD', *(['/DDEDICATED=1'] if dedicated else []),
            r'/IZ:\opt\msvc1310\include', r'/IZ:\opt\msvc1310\psdk\include', r'/IZ:\checkout',
            '/Fo'+Path(unit).stem+'.obj', 'Z:\\checkout\\'+unit.replace('/', '\\')]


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
    if 'build_host' in config.data or not 1 <= len(payload['units']) <= 16:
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
                command = compile_command(unit, dedicated=payload['dedicated'])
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


def _request(config, files, units, shared, dedicated=True):
    pins = {k: file_hash(config.root/'toolchains'/KIT/k) for k in ('lock', 'expect.toml', 'media.lock')}
    sources = {k: sha256(data).hexdigest() for k, data in files.items()}
    if (not 1 <= len(units) <= 16 or not shared and len(units) not in (3, 8)
            or len(files) > 512 or sum(map(len, files.values())) > 16*1024*1024
            or len({Path(name).stem.lower() for name in units}) != len(units)
            or set(units) != {p for p in files if p.endswith('.cpp')}
            or len(files) != len({p.lower() for p in files})
            or any(not remote.safe_name(p) or not re.fullmatch(r'[A-Za-z0-9_./+-]+', p)
                   or Path(p).suffix not in ('.cpp', '.h', '.hpp', '.inl')
                   for p in files)):
        raise ValueError('invalid pilot source set')
    commands = [compile_command(u, dedicated=dedicated) for u in units]
    key = digest([sources, pins, commands])
    folder = config.root/('state/windows' if shared else 'state/auto/windows')/key
    if folder.resolve() != folder:
        raise ValueError('linked Windows output')
    return folder, pins, sources, commands


def recorded(config, files, units, *, dedicated=True):
    """A present record must replay, including a damaged record or broken link."""
    folder, _, _, _ = _request(config, files, units, True, dedicated)
    current = folder/'current.json'
    return current.exists() or current.is_symlink()


def objects(config, files, units, *, compile=False, shared=False, dedicated=True, compilation=None):
    """Compile once in a disposable tree or recheck the recorded bytes offline."""
    folder, pins, sources, commands = _request(config, files, units, shared, dedicated)
    if compilation is not None and (compile or not shared):
        raise ValueError('compilation identity requires shared offline replay')
    if compile and not shared and folder.exists():
        raise ValueError('linked or existing Windows pilot output')
    if compile:
        report = _call(config, dict(units=units, pins=pins, sources=sources, dedicated=dedicated,
                                    files={k: base64.b64encode(v).decode('ascii') for k, v in files.items()}))
    else:
        if shared:
            if compilation is None:
                current = json.loads(read_input(folder/'current.json'), object_pairs_hook=unique_keys)
                compilation = current['compilation_sha256']
            if not re.fullmatch('[a-f0-9]{64}', compilation):
                raise ValueError('invalid Windows compilation reference')
            folder /= compilation
        report = json.loads(read_input(folder/'results.json'), object_pairs_hook=unique_keys)
        if shared and digest(report) != folder.name:
            raise ValueError('changed Windows compilation record')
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
        if (len(data) > 1024*1024 or len(data) != row['bytes'] or sha256(data).hexdigest() != row['sha256']
                or kitproof.comp_id(data) != (96, 3077)):
            raise ValueError('changed object or unexpected compiler')
        saved[name] = data
    if compile:
        if shared:
            folder /= digest(report)
        if folder.exists():
            if (not shared or read_input(folder/'results.json') != dumps(report).encode()
                    or any(read_input(folder/k) != v for k, v in saved.items())):
                raise ValueError('changed saved Windows compilation')
        else:
            save_objects(folder, report, saved)
    return folder, report, saved
