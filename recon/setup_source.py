"""Stage the pinned setup source and its locked Rust dependencies for an offline build."""
import gzip
import hashlib
import http.client
import io
import json
import os
from pathlib import Path
import re
import secrets
import stat
import tarfile
import tomllib
import urllib.request
import zlib

from . import extract
from .config import ReconError


REVISION = 'd6a1fec50ea70626fa8f19d0b01841c908f67d10'
_SOURCE = 'openbf2-setup-'+REVISION
_URL = 'https://codeload.github.com/kr4uzi/openbf2-setup/tar.gz/'+REVISION
_SIZE = 1785903
_SHA256 = 'b32ccf4a6ef6297e5a9bec5ca0f15001bc35acfc57caa2191a8cf05d907b611c'
_REGISTRY = 'registry+https://github.com/rust-lang/crates.io-index'
_CRATES = {'proc-macro2', 'quote', 'syn', 'thiserror', 'thiserror-impl', 'unicode-ident'}
_MAX_CRATE = 4*1024*1024
_MAX_EXPANDED = 16*1024*1024


class _Direct(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        raise ReconError('setup source: download redirect refused')


def _publish(fd, name, data):
    """An existing cache entry must never be replaced, even by a racing setup."""
    temp = '.setup-'+secrets.token_hex(12)
    out = os.open(temp, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600, dir_fd=fd)
    try:
        with os.fdopen(out, 'wb') as stream:
            stream.write(data)
            stream.flush()
            os.fsync(out)
        os.link(temp, name, src_dir_fd=fd, dst_dir_fd=fd, follow_symlinks=False)
    finally:
        os.unlink(temp, dir_fd=fd)


def _archive(fd, name, url, sha, offline, *, size=None):
    limit = size or _MAX_CRATE
    try:
        file = os.open(name, os.O_RDONLY | os.O_NONBLOCK | os.O_NOFOLLOW, dir_fd=fd)
    except FileNotFoundError:
        if offline:
            raise ReconError('setup source: missing offline cache entry '+name)
        with urllib.request.build_opener(_Direct).open(url, timeout=60) as response:
            if response.status != 200:
                raise ReconError('setup source: download failed for '+name)
            data = response.read(limit+1)
        fresh = True
    else:
        with os.fdopen(file, 'rb') as stream:
            if not stat.S_ISREG(os.fstat(file).st_mode):
                raise ReconError('setup source: regular archive required')
            data = stream.read(limit+1)
        fresh = False
    if len(data) > limit or (size and len(data) != size) or hashlib.sha256(data).hexdigest() != sha:
        raise ReconError('setup source: size or SHA-256 mismatch for '+name)
    if fresh:
        _publish(fd, name, data)
    return data


def _unpack(data, target):
    """Discard tar metadata. Only write ordinary files inside a fresh private directory."""
    with gzip.GzipFile(fileobj=io.BytesIO(data), mode='rb') as compressed:
        raw = compressed.read(_MAX_EXPANDED+1)
    if len(raw) > _MAX_EXPANDED:
        raise ReconError('setup source: archive expansion exceeds limit')
    target.mkdir(mode=0o700)
    files, seen = {}, set()
    with tarfile.open(fileobj=io.BytesIO(raw), mode='r:') as archive, extract.directory(target) as fd:
        for item in archive:
            root, _, name = item.name.partition('/')
            if (root != target.name or item.name in seen or len(seen) >= 2048 or '\\' in item.name
                    or item.type not in (tarfile.DIRTYPE, tarfile.REGTYPE) or item.sparse is not None
                    or not 0 <= item.size <= len(raw)-item.offset_data):
                raise ReconError('setup source: unsafe or duplicate archive member')
            seen.add(item.name)
            if item.isdir():
                if name:
                    extract.safe_path(name)
                continue
            with extract.parent(fd, name, create=True) as (parent, leaf):
                out = os.open(leaf, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600, dir_fd=parent)
                with os.fdopen(out, 'wb') as stream:
                    content = raw[item.offset_data:item.offset_data+item.size]
                    stream.write(content)
            files[name] = hashlib.sha256(content).hexdigest()
    return files


def _crates(lock):
    packages = tomllib.loads(lock.read_text(encoding='utf-8')).get('package')
    if not isinstance(packages, list) or len(packages) != len(_CRATES)+2:
        raise ReconError('setup source: unexpected package list')
    result = {}
    local = {'openbf2-rtp-bridge', 'rtptool'}
    for item in packages:
        name, version, checksum = item.get('name'), item.get('version'), item.get('checksum')
        if name in local and 'source' not in item and 'checksum' not in item:
            local.remove(name)
        elif (name in _CRATES and name not in result and item.get('source') == _REGISTRY
              and re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+', version)
              and re.fullmatch('[0-9a-f]{64}', checksum)):
            result[name] = (version, checksum)
        else:
            raise ReconError('setup source: unexpected Cargo.lock dependency')
    return result


def prepare(root: Path, work: Path, *, offline: bool) -> Path:
    """The caller supplies a private directory and sets CARGO_HOME to work/cargo-home."""
    source = work/_SOURCE
    home = work/'cargo-home'
    vendor = home/'vendor'
    try:
        with extract.directory(work) as fd:
            os.mkdir(home.name, 0o700, dir_fd=fd)
        vendor.mkdir()
        with extract.directory(root/'cache/downloads', create=not offline) as fd:
            data = _archive(fd, _SOURCE+'.tar.gz', _URL, _SHA256, offline, size=_SIZE)
            _unpack(data, source)
            for name, (version, sha) in _crates(source/'core/rtp-bridge/Cargo.lock').items():
                key = name+'-'+version
                url = f'https://static.crates.io/crates/{name}/{key}.crate'
                data = _archive(fd, 'openbf2-setup-'+key+'.crate', url, sha, offline)
                files = _unpack(data, vendor/key)
                if 'Cargo.toml' not in files:
                    raise ReconError('setup source: missing crate manifest '+key)
                with (vendor/key/'.cargo-checksum.json').open('x', encoding='utf-8') as stream:
                    json.dump(dict(files=files, package=sha), stream, sort_keys=True)
        with (home/'config.toml').open('x', encoding='utf-8') as stream:
            stream.write('[net]\noffline = true\n[source.crates-io]\nreplace-with = "vendored"\n'
                         '[source.vendored]\ndirectory = '+json.dumps(str(vendor.absolute()), ensure_ascii=False)+'\n')
    except (OSError, EOFError, ValueError, zlib.error, tarfile.TarError, http.client.HTTPException,
            AttributeError, TypeError) as error:
        raise ReconError('setup source: '+str(error)) from error
    return source
