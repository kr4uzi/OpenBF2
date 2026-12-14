"""Obtain inventory-pinned Windows images using a local, trusted bf2_setup CLI.

Only the CLI is executed. Its install command verifies the disc contents and
published tree against the supplied edition manifest. Keep that entire tree
private and disposable; only the independently pinned images leave it.
"""
from contextlib import suppress
import os
from pathlib import Path
import re
import signal
import subprocess
from tempfile import TemporaryDirectory

from . import extract, originals_windows
from .config import ReconError, positive_seconds
from .media import open_regular
from .util import file_hash


# Official input identities in openbf2-setup/docs/patch-verification.md.
_PATCHES = {
    '1.41': (562044991, '7bfd6236b67c0380acb522d237273d51a2764769a8f9c223098f93350bdd5c64'),
    '1.50': (2067515943, 'c5b150c96916a4c642daff03da3e9e52a7bccec6a7d6c6492494b57733c77977'),
}


def _require(condition, message):
    if not condition:
        raise ReconError('Windows disc setup: '+message)


def _input(config, value, key, *, directory=False):
    _require(isinstance(value, str) and value.strip() and '\x00' not in value, 'configure '+key)
    try:
        path = (config.root/value).resolve(strict=True)
        _require(path.is_file() or (directory and path.is_dir()), 'invalid input for '+key)
        return path
    except (OSError, RuntimeError):
        raise ReconError('Windows disc setup: missing or unreadable '+key) from None


def _stamp(path):
    s = path.stat()
    return s.st_dev, s.st_ino, s.st_size, s.st_mtime_ns, s.st_ctime_ns


def _install(command, disc, old, new, support, manifest, timeout, special_forces):
    # Never consult PATH for the executable or forward coordinator credentials.
    work = support.parent
    env = dict(HOME=str(work), TMPDIR=str(work), PATH=os.defpath)
    args = [command, 'install', disc, old, new, support, manifest]
    if not special_forces:
        args.append('--no-special-forces')
    try:
        proc = subprocess.Popen(args, cwd=work, env=env, start_new_session=True,
                                stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except OSError:
        raise ReconError('Windows disc setup: cannot execute configured bf2_setup') from None
    try:
        result = proc.wait(timeout=timeout)
    except subprocess.TimeoutExpired:
        raise ReconError(f'Windows disc setup: bf2_setup install timed out after {timeout}s') from None
    finally:
        if proc.returncode is None:
            with suppress(ProcessLookupError):
                os.killpg(proc.pid, signal.SIGKILL)
            proc.wait()
    _require(result == 0, f'bf2_setup install failed (exit {result}). Check supported disc, edition manifest '
                          'and free space for the temporary installation.')


def _receipt(support, name):
    with open_regular(support, 'Setup/'+name) as stream:
        data = stream.read(2049)
        _require(len(data) <= 2048 and data.endswith(b'\n'), 'invalid setup receipt')
        return data


def _published(support, manifest_sha, special_forces):
    """Only a committed generation named by both local receipt files is eligible."""
    with extract.directory(support):
        current = _receipt(support, 'Current.txt')
        token = re.fullmatch(rb'GameData/1\.50-([0-9]{1,20})\nReceipt-\1\.txt\n', current)
        _require(token, 'invalid Setup/Current.txt')
        relative, receipt = current.splitlines()
        lines = _receipt(support, receipt.decode('ascii'))[:-1].split(b'\n')
        version = lines.pop(0)
        suffix = b'' if special_forces else b'-base'
        _require(lines and lines.pop() == b'generation='+relative, 'different published generation')
        if version == b'openbf2-setup-v1':
            counts = (1, 3)
        elif version == b'openbf2-setup-v2':
            _require(lines and lines.pop() == b'edition=deluxe'+suffix, 'invalid Deluxe receipt')
            counts = (1, 3)
        else:
            _require(version == b'openbf2-setup-v3' and lines
                     and lines.pop() == b'edition=complete'+suffix, 'unknown setup receipt or edition')
            counts = (6,)
        # Earlier receipts identify the image once. Current ones enumerate
        # three base cabinet files and three more for Complete Edition.
        expected = [_PATCHES[v][1].encode() for v in ('1.41', '1.50')]+[manifest_sha.encode()]
        _require(len(lines)-3 in counts and all(re.fullmatch(rb'[0-9a-f]{64}', v) for v in lines[:-3])
                 and lines[-3:] == expected, 'disc, patches or manifest differ in setup receipt')
        game = support/relative.decode('ascii')
        with extract.directory(game):
            return game


def acquire(config, spec):
    """Return independently checked Windows images without publishing any files."""
    source = config.data.get('sources', {}).get('patch150', {})
    special_forces = spec.get('special_forces', True)
    _require(type(special_forces) is bool, 'original_setup.windows.special_forces must be a boolean')
    command = _input(config, spec.get('command'), 'original_setup.windows.command')
    manifest = _input(config, spec.get('manifest'), 'original_setup.windows.manifest')
    old = _input(config, spec.get('patch141'), 'original_setup.windows.patch141')
    new = _input(config, source.get('path'), 'sources.patch150.path')
    disc = _input(config, config.data.get('media', {}).get('bf2_disc'), 'media.bf2_disc', directory=True)
    timeout = positive_seconds(config.data.get('container', {}).get('extract_timeout', 3600),
                               'container.extract_timeout')
    _require((source.get('size'), source.get('sha256')) == _PATCHES['1.50'], 'unexpected 1.50 source pins')
    try:
        _require(os.access(command, os.X_OK) and not any(command.samefile(p) for p in (disc, old, new, manifest)),
                 'configure a separate executable bf2_setup CLI')
        stamps = {p: _stamp(p) for p in (command, disc, old, new, manifest)}
        for version, path in (('1.41', old), ('1.50', new)):
            size, sha = _PATCHES[version]
            _require(stamps[path][2] == size, version+' patch size mismatch')
            _require(file_hash(path) == sha, version+' patch SHA-256 mismatch')
        manifest_sha = file_hash(manifest)
        cache = config.root/'cache'
        with extract.directory(cache, create=True), TemporaryDirectory(dir=cache, prefix='disc-') as temp:
            support = Path(temp)/'install'
            _require(not support.is_relative_to(disc), 'input disc overlaps setup workspace')
            _install(command, disc, old, new, support, manifest, timeout, special_forces)
            _require(all(_stamp(p) == stamp for p, stamp in stamps.items()), 'inputs changed during installation')
            game = _published(support, manifest_sha, special_forces)
            images = originals_windows.acquire(config, installed=game)
            _require(images, 'installation yielded no inventory-pinned images')
            return images
    except OSError:
        raise ReconError('Windows disc setup: unreadable input, unsafe cache or missing installation') from None
