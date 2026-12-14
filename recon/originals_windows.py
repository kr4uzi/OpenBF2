"""Read pinned Windows originals from local installations without modifying them."""
from hashlib import sha256
import os
from pathlib import Path
import re
import stat
import sys

from . import extract, inventory
from .config import ReconError


_GENERATION = re.compile(r'1\.50-[A-Za-z0-9_-]+')


def _pins(config):
    pins = {}
    for row in inventory.read_reference(config) or ():
        if row['root'] != 'windows':
            continue
        name, size, digest = row['file'], row['size'], row['sha256']
        if (not re.fullmatch(r'[\w][\w. +()-]*\.(?:exe|dll)', name, re.ASCII | re.I)
                or extract.safe_path(name) != name or name.casefold() in pins or row['format'] != 'PE'
                or not re.fullmatch('[0-9]{1,9}', size) or not 0 < int(size) <= inventory.MAX_BINARY_SIZE
                or not re.fullmatch('[0-9a-f]{64}', digest)):
            raise ReconError('Windows originals: invalid or duplicate inventory pin')
        pins[name.casefold()] = (name, int(size), digest)
    if not pins:
        raise ReconError('Windows originals: missing inventory pins')
    return pins


def _read(fd, name, size, digest):
    info = os.stat(name, dir_fd=fd, follow_symlinks=False)
    if not stat.S_ISREG(info.st_mode):
        raise ReconError('Windows originals: expected a regular file '+name)
    if info.st_size != size:
        return None
    opened = os.open(name, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=fd)
    with os.fdopen(opened, 'rb') as source:
        current = os.fstat(opened)
        if not stat.S_ISREG(current.st_mode) or not os.path.samestat(info, current):
            raise ReconError('Windows originals: changed input '+name)
        data = source.read(size+1)
    if len(data) == size and sha256(data).hexdigest() == digest:
        return data
    return None


def _collect(fd, pins, images, *, setup=None):
    # Only look up inventory filenames. In particular never open setup
    # receipts, profiles, registry files, credentials or unrelated DLLs.
    names = os.listdir(fd)
    found = {}
    for name in names:
        key = name.casefold()
        if not name.isascii() or key not in pins:
            continue
        if key in found:
            raise ReconError('Windows originals: ambiguous case for '+pins[key][0])
        found[key] = name
    for key, name in found.items():
        canonical, size, digest = pins[key]
        data = _read(fd, name, size, digest)
        if data is not None:
            images['windows', canonical] = data
            del pins[key]
    # A supplied path may be a game directory, GameData or the setup
    # root. Only immediate generation directories are candidates.
    for name in sorted(names):
        if not setup or not pins:
            break
        container = setup == 'root' and name == 'GameData'
        if not container and not _GENERATION.fullmatch(name):
            continue
        child = os.open(name, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fd)
        try:
            _collect(child, pins, images, setup='generations' if container else None)
        finally:
            os.close(child)


def acquire(config, *, installed=None):
    """Combine partial, independently pinned sources. Only the caller may publish the bytes."""
    pins, images = _pins(config), {}
    roots = []
    windows = config.data.get('originals', {}).get('windows')
    if windows:
        roots.append((config.root/windows, None, False))
    patch = config.data.get('sources', {}).get('patch150', {}).get('output', 'cache/originals/patch150')
    if patch:
        roots.append((config.root/patch, None, False))
    if installed is not None:
        roots.append((Path(installed), 'root', True))
    elif sys.platform == 'darwin':
        roots.append((Path.home()/'Library/Application Support/OpenBF2/GameData', 'generations', False))
    for root, setup, required in roots:
        if not root.is_absolute() or '..' in root.parts:
            raise ReconError('Windows originals: expected an absolute input directory without traversal')
        if not pins and not required:
            continue
        try:
            with extract.directory(root) as fd:
                _collect(fd, pins, images, setup=setup)
        except FileNotFoundError:
            if required:
                raise ReconError('Windows originals: missing configured installation directory') from None
        except OSError:
            raise ReconError('Windows originals: linked, changed or unreadable installation') from None
    return images
