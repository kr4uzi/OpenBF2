"""Read six pinned Linux originals without executing the Makeself installer."""
import gzip
import hashlib
import http.client
import os
from pathlib import Path
import stat
import tarfile
import urllib.request
import zlib

from . import extract, inventory
from .config import ReconError


_INSTALLER = dict(
    url='https://ftp.bf-games.net/server-files/bf2/bf2-linuxded-1.5.3153.0-installer.tgz',
    size=330688322, sha256='4d849218c1725e7bd6a7e7f164e27b036248f8ded2e30340dd0722c1dfffbab6')
_CACHE = 'cache/downloads/linux-dedicated.tgz'
_SCRIPT = 'bf2-linuxded-1.5.3153.0-installer.sh'
_OFFSET, _LENGTH = 8893, 330901002
_PAYLOAD_MD5 = '344118e2aa87111fe3c2f50ccaabd5d7'
_FILES = {f'./bin/{arch}/{name}': (root, name)
          for arch, root in [('ia-32', 'linux_ia32'), ('amd-64', 'linux_amd64')]
          for name in ('bf2', 'libaidll.so', 'libdice_py.so')}
_MAX_TOTAL = 400 * 1024 * 1024


def validate(spec):
    if (type(spec) is not dict or set(spec) - {*_INSTALLER, 'path'}
            or any(spec.get(k) != v for k, v in _INSTALLER.items()) or type(spec['size']) is not int):
        raise ReconError('original_setup.linux: expected pinned installer URL, size and SHA-256')
    path = spec.get('path', '')
    if type(path) is not str or '\0' in path or '..' in Path(path).parts:
        raise ReconError('original_setup.linux.path: expected installer path')


def _pins(config):
    result = {}
    for row in inventory.read_reference(config) or []:
        key = row['root'], row['file']
        if key not in _FILES.values():
            continue
        bits = '32' if key[0] == 'linux_ia32' else '64'
        if (key in result or row['format'] != 'ELF' or row['bits'] != bits
                or not row['size'].isdecimal() or not 20 <= int(row['size']) <= 32*1024*1024):
            raise ReconError('invalid or duplicate Linux inventory record')
        result[key] = int(row['size']), row['sha256']
    if len(result) != len(_FILES):
        raise ReconError('missing Linux inventory records')
    return result


class _NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        raise ReconError('Linux installer redirect refused')


def _download(fd, name):
    def chunks():
        digest = hashlib.sha256()
        with urllib.request.build_opener(_NoRedirect).open(_INSTALLER['url'], timeout=60) as response:
            if response.status != 200:
                raise ReconError('Linux installer download failed')
            for block in iter(lambda: response.read(1024*1024), b''):
                digest.update(block)
                yield block
        if digest.hexdigest() != _INSTALLER['sha256']:
            raise ReconError('Linux installer download SHA-256 mismatch')

    # The common publisher also verifies size and MD5 before installing the cache file.
    extract.publish(fd, name, chunks(), _CACHE_ENTRY)


_CACHE_ENTRY = extract.Entry('', _INSTALLER['size'], '4bb02ad6a7bd07f8c2f08493091e36fc', 0, 0, 0, 0, 0, 0)


class _Payload:
    """Limit the inner gzip reader to its declared slice of the outer member."""
    def __init__(self, stream):
        self.stream, self.remaining = stream, _LENGTH
        self.md5 = hashlib.md5()

    def read(self, n):
        data = self.stream.read(min(n, self.remaining))
        self.remaining -= len(data)
        self.md5.update(data)
        return data


def _end(stream):
    # Two zero blocks terminate tar. Allow bounded zero padding to a record boundary.
    trailer = stream.read(65537)
    if not 512 <= len(trailer) <= 65536 or any(trailer):
        raise ReconError('missing tar terminator or unexpected trailing data')


def _files(stream, pins):
    # Read ordinary tar headers one at a time. No names from the archive become output paths.
    result, seen, total = {}, set(), 0
    while True:
        block = stream.read(512)
        if block == bytes(512):
            _end(stream)
            break
        item = tarfile.TarInfo.frombuf(block, 'utf-8', 'strict')
        if (item.type not in (tarfile.REGTYPE, tarfile.DIRTYPE) or item.name in seen
                or '..' in item.name.split('/') or item.name.startswith('/') or '\\' in item.name
                or len(seen) >= 1024 or item.size < 0 or (item.isdir() and item.size)):
            raise ReconError('unsupported or duplicate Linux tar member')
        seen.add(item.name)
        total += item.size
        if total > _MAX_TOTAL:
            raise ReconError('Linux installer expansion exceeds limit')
        key = _FILES.get(item.name)
        if key:
            size, sha = pins[key]
            if item.size != size or item.type != tarfile.REGTYPE:
                raise ReconError('Linux original size mismatch: '+item.name)
            data = stream.read(size)
            if len(data) != size or hashlib.sha256(data).hexdigest() != sha:
                raise ReconError('Linux original SHA-256 mismatch: '+item.name)
            if not data.startswith(b'\x7fELF' + (b'\1' if key[0] == 'linux_ia32' else b'\2')):
                raise ReconError('Linux original has wrong ELF class: '+item.name)
            result[key] = data
        else:
            remaining = item.size
            while remaining:
                chunk = stream.read(min(remaining, 1024*1024))
                if not chunk:
                    raise ReconError('truncated Linux tar member')
                remaining -= len(chunk)
        stream.read(-item.size % 512)
    if result.keys() != pins.keys():
        raise ReconError('missing Linux originals from installer')
    return result


def _unpack(stream, pins):
    view = extract.View(stream)
    if view.size != _INSTALLER['size']:
        raise ReconError('Linux installer size mismatch')
    stamp = os.fstat(stream.fileno())
    digest = hashlib.sha256()
    for chunk in view.chunks():
        digest.update(chunk)
    if digest.hexdigest() != _INSTALLER['sha256']:
        raise ReconError('Linux installer SHA-256 mismatch')
    stream.seek(0)
    with gzip.GzipFile(fileobj=stream, mode='rb') as outer:
        script = tarfile.TarInfo.frombuf(outer.read(512), 'utf-8', 'strict')
        if script.type != tarfile.REGTYPE or script.name != _SCRIPT or script.size != _OFFSET+_LENGTH:
            raise ReconError('unexpected Linux installer script')
        header = outer.read(_OFFSET)
        if (not header.startswith(b'#!/bin/sh\n') or f'MD5="{_PAYLOAD_MD5}"'.encode() not in header.splitlines()
                or f'filesizes="{_LENGTH}"'.encode() not in header.splitlines()):
            raise ReconError('invalid Makeself payload declaration')
        payload = _Payload(outer)
        with gzip.GzipFile(fileobj=payload, mode='rb') as inner:
            result = _files(inner, pins)
        if payload.remaining or payload.md5.hexdigest() != _PAYLOAD_MD5:
            raise ReconError('Linux installer payload mismatch')
        outer.read(-script.size % 512)
        if outer.read(512) != bytes(512):
            raise ReconError('extra Linux installer member')
        _end(outer)
    if os.fstat(stream.fileno()).st_ctime_ns != stamp.st_ctime_ns:
        raise ReconError('Linux installer changed during extraction')
    return result


def acquire(config, spec, *, download=False):
    """Use a supplied file or the verified cache. Only setup may enable a cache fill."""
    validate(spec)
    try:
        pins = _pins(config)
        path = config.root / (spec.get('path') or _CACHE)
        fetch = download and not spec.get('path')
        with extract.directory(path.parent, create=fetch) as fd:
            flags = os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK
            try:
                source = os.open(path.name, flags, dir_fd=fd)
            except FileNotFoundError:
                if not fetch:
                    raise
                _download(fd, path.name)
                source = os.open(path.name, flags, dir_fd=fd)
            with os.fdopen(source, 'rb') as stream:
                if not stat.S_ISREG(os.fstat(source).st_mode):
                    raise ReconError('Linux installer must be a regular file')
                return _unpack(stream, pins)
    except (OSError, EOFError, ValueError, zlib.error, tarfile.TarError, http.client.HTTPException) as error:
        raise ReconError('Linux installer: '+str(error)) from error
