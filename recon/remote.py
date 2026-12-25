"""SSH transport for an existing checkout's pinned Linux kits."""
import gzip
import hashlib
import json
from pathlib import Path
import re
import shlex
import shutil
import stat
import subprocess
import sys
import tempfile
import tomllib

# The same code runs in memory on a build host with the original kit modules.
from recon import toolchains
from recon.config import Config, ReconError
from recon.lifetime import CommandInterrupted, command_signals
from recon.packages import root_path
from recon.util import file_hash

MIB = 1024 * 1024
OUTPUTS = {'unit.d': 16*MIB, 'unit.o': 256*MIB, 'objdump.txt': 1024*MIB, 'demangled': 64*MIB}
KITS = {'gcc336-i386', 'gcc424-i386'}
SOURCE_SUFFIXES = {'.c', '.cc', '.cpp', '.cxx', '.h', '.hh', '.hpp', '.hxx',
                   '.tcc', '.tpp', '.ipp', '.inc', '.inl', '.def'}


def enabled(config):
    local = getattr(config, 'local', {})
    settings = local.get('build_host')
    if 'build_host' not in local and 'build_host' not in getattr(config, 'data', {}):
        return False
    if (not isinstance(settings, dict) or set(settings) != {'host', 'identity_file', 'root'}
            or not all(isinstance(v, str) for v in settings.values())
            or getattr(config, 'data', {}).get('build_host', settings) != settings):
        raise ReconError('build_host: set host, identity_file and root only in recon.local.toml')
    if not re.fullmatch(r'[A-Za-z0-9_][\w.-]*@[A-Za-z0-9][A-Za-z0-9.-]*', settings['host'], re.ASCII):
        raise ReconError('build_host.host: expected user@host')
    for field in ('identity_file', 'root'):
        name = settings[field]
        if (not re.fullmatch(r'(?:/[a-zA-Z0-9_+.@ -]+)+', name)
                or any(part in ('.', '..') for part in name.split('/'))):
            raise ReconError('build_host.'+field+': expected a canonical absolute path')
    return True


def pins(config, kit):
    if kit not in KITS:
        raise ReconError('build_host: expected a supported ia32 GCC kit')
    folder = config.root/'toolchains'/kit
    return {file: file_hash(folder/file) for file in ('lock', 'expect.toml')}


def safe_name(name):
    return (isinstance(name, str) and '\\' not in name and '\0' not in name
            and all(part and not part.startswith('.') for part in name.split('/')))


def regular(path):
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
        raise ReconError('build_host: expected a regular unlinked input or output')
    return info.st_size


def inventory(files, *, inputs):
    # Hash every file before transmission and check the same bytes on receipt.
    rows, total = [], 0
    for name, path in files.items():
        size = regular(path)
        total += size
        if len(rows) >= 50000 or inputs and total > 512*MIB:
            raise ReconError('build_host: excessive file count or input bytes')
        if size > OUTPUTS.get(name, 256*MIB):
            raise ReconError('build_host: oversized file '+name)
        rows.append([name, size, file_hash(path)])
    return rows


def pack(stream, message, files):
    rows = inventory(files, inputs='action' in message)
    with gzip.GzipFile(fileobj=stream, mode='wb', compresslevel=1) as archive:
        archive.write(json.dumps([message, rows]).encode()+b'\n')
        for path in files.values():
            with path.open('rb') as source:
                shutil.copyfileobj(source, archive, MIB)


def unpack(stream, folder, *, reply=False):
    with gzip.GzipFile(fileobj=stream, mode='rb') as archive:
        header = archive.readline(16*MIB)
        if not header.endswith(b'\n'):
            raise ReconError('build_host: invalid transfer header')
        message, rows = json.loads(header)
        if not isinstance(message, dict) or not isinstance(rows, list) or len(rows) > 50000:
            raise ReconError('build_host: invalid transfer')
        files = {}
        total = 0
        for name, size, checksum in rows:
            if not safe_name(name) or name in files:
                raise ReconError('build_host: invalid transfer entry')
            limit = OUTPUTS.get(name) if reply else (
                256*MIB if name == 'original' or name.startswith('sources/') else 64*MIB if name == 'work/names' else None)
            if not limit or type(size) is not int or not 0 <= size <= limit:
                raise ReconError('build_host: invalid transfer entry')
            total += size
            if total > (sum(OUTPUTS.values()) if reply else 512*MIB):
                raise ReconError('build_host: transfer byte limit exceeded')
            path = folder/name
            path.parent.mkdir(parents=True, exist_ok=True)
            digest = hashlib.sha256()
            with path.open('xb') as out:
                while size:
                    chunk = archive.read(min(MIB, size))
                    if not chunk:
                        raise ReconError('build_host: truncated transfer')
                    out.write(chunk)
                    digest.update(chunk)
                    size -= len(chunk)
            if digest.hexdigest() != checksum:
                raise ReconError('build_host: file digest mismatch')
            files[name] = path
        if archive.read(1):
            raise ReconError('build_host: trailing transfer bytes')
    return message, files


def host_identity(config, kit):
    from recon.build import kit_identity
    identity = kit_identity(config, kit)
    expected = tomllib.loads((config.root/'toolchains'/kit/'expect.toml').read_text())
    root = config.root/'cache/toolchains'/kit/'rootfs'
    identity['compiler_sha256'] = file_hash(root_path(root, 'usr/bin/'+expected['compiler']))
    return identity


def execute(config, request, files, base, *, runner=None, identity=None):
    """Produce only the allowed files from this request's fresh workspace."""
    kit = request['kit']
    actual = pins(config, kit)
    if request['pins'] != actual:
        raise ReconError('build_host: differing kit lock or expectations')
    if request['action'] == 'identity':
        return dict(identity=identity or host_identity(config, kit), pins=actual), {}
    if request['action'] != 'run' or type(request['sources']) is not bool:
        raise ReconError('build_host: invalid action')
    mounts = []
    sources = None
    if request['sources']:
        sources = base/'sources'
        sources.mkdir(exist_ok=True)
        mounts.append((sources, '/checkout'))
    if 'original' in files:
        mounts.append((base/'original', '/original/program'))
    work = base/'work'
    work.mkdir(exist_ok=True)
    result = None
    if runner is not None and 'original' not in files:
        result = runner.run(kit, request['command'], work=work, sources=sources, pins=actual, identity=identity)
    if result is None:
        result = toolchains.run(config, kit, request['command'], work=str(work), capture=True,
                                merged=request['sources'], readonly=True, checkout=False,
                                readonly_sources=tuple(mounts))
    response = dict(pins=actual, returncode=result.returncode,
                    stdout=(result.stdout or '')[:MIB], stderr=(result.stderr or '')[:MIB])
    return response, {name: work/name for name in OUTPUTS if (work/name).exists()}


def serve(stream, output):
    """Invoked in the existing remote checkout. No checkout is mounted in the kit."""
    config = Config('.')
    if enabled(config):
        raise ReconError('build_host: nested remote execution is disabled')
    parent = config.root/'cache/work'
    parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=parent, prefix='remote-') as temp:
        base = Path(temp)
        request, files = unpack(stream, base)
        pack(output, *execute(config, request, files, base))


def ssh(host, code):
    command = 'cd '+shlex.quote(host['root'])+' && '+shlex.join(['python3', '-B', '-c', code])
    return ['ssh', '-T', '-o', 'BatchMode=yes', '-o', 'StrictHostKeyChecking=yes',
            '-o', 'IdentitiesOnly=yes', '-o', 'ConnectTimeout=10', '-o', 'ForwardAgent=no',
            '-o', 'ClearAllForwardings=yes', '-i', host['identity_file'], host['host'], command]


def response(stream, expected, work, *, serial=None):
    with tempfile.TemporaryDirectory(dir=work) as stage:
        try:
            value, returned = unpack(stream, Path(stage), reply=True)
        except (OSError, EOFError, ValueError, TypeError) as error:
            raise ReconError('build_host: invalid remote response') from error
        if value.get('pins') != expected:
            raise ReconError('build_host: differing kit lock or expectations')
        if serial is not None:
            if type(value.get('serial')) is not int or value['serial'] != serial:
                raise ReconError('build_host: response sequence mismatch')
            stats = value.get('stats')
            if (not isinstance(stats, dict) or any(type(stats.get(k)) is not int or stats[k] not in (0, 1)
                    for k in ('container_starts', 'warm_commands', 'identity_checks', 'identity_reuses'))):
                raise ReconError('build_host: invalid SSH helper counters')
            if 'identity' in value:
                if returned or work is not None:
                    raise ReconError('build_host: unexpected identity response')
            elif (type(value.get('returncode')) is not int
                  or any(not isinstance(value.get(k), str) for k in ('stdout', 'stderr'))):
                raise ReconError('build_host: invalid compiler response')
        if returned and work is None:
            raise ReconError('build_host: unexpected remote outputs')
        for name, path in returned.items():
            path.replace(work/name)
        return value


def pool(config, workers):
    """Enable scoped reuse across threads and build proxies, with zero for one-shot calls."""
    from . import remote_pool
    return remote_pool.pool(getattr(config, 'kit_config', config), workers)


def release(config):
    """Close idle channels before a long wait, which they might not survive. The next command opens new ones."""
    from . import remote_pool
    config = getattr(config, 'kit_config', config)
    active = remote_pool.current(config) if enabled(config) else None
    if active is not None:
        active.release()


def exchange(config, kit, request, files, work=None):
    config = getattr(config, 'kit_config', config)
    if not enabled(config):
        raise ReconError('build_host: no local configuration')
    host = config.local['build_host']
    key = Path(host['identity_file'])
    if not key.is_file():
        raise ReconError('build_host: missing configured SSH identity file')
    if any(path.resolve() == key.resolve() for path in files.values()):
        raise ReconError('build_host: private input refused')
    expected = pins(config, kit)
    request.update(kit=kit, pins=expected)
    timeout = config.data.get('container', {}).get('timeout', 600)+60
    from recon import remote_pool
    active = remote_pool.current(config)
    if active is not None:
        return active.exchange(request, files, work, timeout)
    argv = ssh(host, Path(__file__).read_text(encoding='utf-8'))
    with tempfile.TemporaryFile() as source, tempfile.TemporaryFile() as output:
        pack(source, request, files)
        source.seek(0)
        try:
            process = subprocess.run(argv, stdin=source, stdout=output, stderr=subprocess.PIPE, timeout=timeout)
        except subprocess.TimeoutExpired:
            raise ReconError('build_host: SSH operation timed out') from None
        if process.returncode:
            reason = process.stderr.decode('utf-8', 'replace').strip()[-1024:]
            raise ReconError(f'build_host: SSH exit {process.returncode}: '+reason)
        output.seek(0)
        return response(output, expected, work)


def identity(config, kit):
    response = exchange(config, kit, dict(action='identity'), {})
    value = response.get('identity', {})
    if (not isinstance(value, dict) or value.get('kit') != kit or not value.get('image') or
            any(not re.fullmatch('[0-9a-f]{64}', value.get(k, '')) for k in ('rootfs', 'compiler_sha256'))):
        raise ReconError('build_host: invalid kit identity')
    return value


def source_files(config, folder):
    """Only source directories of the live checkout, or an isolated build tree."""
    if folder.is_symlink():
        raise ReconError('build_host: linked source root')
    folder = folder.resolve()
    if folder == config.root:
        roots = [folder/name for name in ('src', 'include', 'third_party')]
    else:
        # Isolated trees can also contain upstream patches and probe sources.
        if (folder.name != 'tree' or not folder.is_relative_to(config.root/'cache')
                or folder.relative_to(config.root/'cache').parts[0] not in ('work', 'comparison')):
            raise ReconError('build_host: expected the checkout or an isolated build tree')
        roots = [folder]
    files = {}
    for root in roots:
        if root.is_symlink() or (root.exists() and not root.is_dir()):
            raise ReconError('build_host: invalid source directory')
        for path in root.rglob('*'):
            name = path.relative_to(folder).as_posix()
            if (not safe_name(name) or path.is_symlink() or
                    path.name.lower().endswith(('.local.toml', '.key', '.pem', '.p12', '.pfx')) or
                    path.name.lower() in ('credentials', 'id_ed25519', 'id_rsa', 'id_ecdsa', 'password')):
                raise ReconError('build_host: hidden, linked or private source refused')
            # Standard library headers such as <cstdint> have no suffix.
            if not path.is_dir() and (folder != config.root or path.suffix.lower() in SOURCE_SUFFIXES
                                      or not path.suffix and root.name == 'include'):
                files['sources/'+name] = path
    return files


def run(config, kit, command, *, work=None, sources=None, original=None):
    config = getattr(config, 'kit_config', config)
    if not enabled(config):
        raise ReconError('build_host: no local configuration')
    files = {} if sources is None else source_files(config, Path(sources))
    if work is not None:
        work = config.path(work)
        toolchains.validate_work(config, work)
        work.mkdir(parents=True, exist_ok=True)
    if original is not None:
        program = Path(original)
        regular(program)
        with program.open('rb') as stream:
            if stream.read(4) != b'\x7fELF':
                raise ReconError('build_host: expected an ELF original')
        files['original'] = program
        if work is not None and (work/'names').exists():
            files['work/names'] = work/'names'
    response = exchange(config, kit, dict(action='run', command=command, sources=sources is not None),
                        files, work)
    return subprocess.CompletedProcess(command, response['returncode'], response['stdout'], response['stderr'])


if __name__ == '__main__':
    try:
        with command_signals():
            serve(sys.stdin.buffer, sys.stdout.buffer)
    except CommandInterrupted:
        sys.exit(130)
    except (OSError, ReconError, KeyError, ValueError, EOFError) as error:
        sys.exit(str(error))
