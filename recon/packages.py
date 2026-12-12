"""Pinned downloads and safe, script-free extraction of Debian packages."""
from dataclasses import dataclass
import gzip
import hashlib
import io
import lzma
import os
from pathlib import Path, PurePosixPath
import re
import stat
import tarfile
import urllib.request

from .config import ReconError
from .util import atomic_bytes, file_hash

BASE = 'https://old-releases.ubuntu.com/ubuntu/'


@dataclass(frozen=True)
class Entry:
    sha256: str
    size: str
    url: str
    package: str
    version: str
    suite: str
    component: str

    @property
    def pending(self):
        return self.sha256.startswith('TODO') or self.url.startswith('TODO')


def read_lock(path, *, pending=False):
    entries = []
    text = Path(path).read_bytes().decode('utf-8')
    if '\r' in text:
        raise ReconError(f'{path}: lock requires LF line endings')
    for line in text.split('\n'):
        if not line.strip() or line.startswith('#'):
            continue
        fields = line.split()
        if len(fields) != 7:
            raise ReconError(f'{path}: lock requires seven fields per line')
        entry = Entry(*fields)
        if entry.pending:
            if not pending:
                raise ReconError(f'{path}: TODO entries require setup --resolve')
        elif not re.fullmatch('[0-9a-f]{64}', entry.sha256) or not entry.url.startswith(('http://', 'https://')):
            raise ReconError(f'{path}: invalid checksum or URL')
        if entry.size != '-' and (not entry.size.isdigit() or int(entry.size) <= 0):
            raise ReconError(f'{path}: invalid size')
        if not re.fullmatch('[a-z0-9][a-z0-9+.-]*', entry.package):
            raise ReconError(f'{path}: invalid package name')
        if entry.suite not in ('hardy', 'hardy-updates', '-') or entry.component not in ('main', 'universe', '-'):
            raise ReconError(f'{path}: unsupported package index')
        entries.append(entry)
    if not entries or len({e.package for e in entries}) != len(entries):
        raise ReconError(f'{path}: empty lock or duplicate package')
    return entries


def retrieve(url):
    with urllib.request.urlopen(url, timeout=60) as stream:
        return stream.read()


def paragraphs(data):
    record = {}
    for line in data.splitlines()+['']:
        if not line:
            if record:
                yield record
                record = {}
        elif not line[0].isspace() and ':' in line:
            key, value = line.split(':', 1)
            record[key] = value.strip()


def resolve(path):
    entries = read_lock(path, pending=True)
    if not any(entry.pending for entry in entries):
        return entries
    indices = {}
    resolved = []
    for entry in entries:
        if not entry.pending:
            resolved.append(entry)
            continue
        key = entry.suite, entry.component
        if '-' in key:
            raise ReconError(f'{entry.package}: TODO entry has no package index')
        if key not in indices:
            url = BASE+f'dists/{key[0]}/{key[1]}/binary-i386/Packages.gz'
            indices[key] = list(paragraphs(gzip.decompress(retrieve(url)).decode('utf-8', 'replace')))
        hits = [r for r in indices[key] if r.get('Package') == entry.package and r.get('Version') == entry.version
                and r.get('Architecture') in ('i386', 'all')]
        if len(hits) != 1:
            raise ReconError(f'{entry.package} {entry.version}: expected one record in {key}, found {len(hits)}')
        hit = hits[0]
        try:
            filename = hit['Filename']
            if not filename.startswith('pool/') or '..' in PurePosixPath(filename).parts:
                raise ReconError('package index: unsafe filename')
            resolved.append(Entry(hit['SHA256'], hit['Size'], BASE+filename,
                                  entry.package, entry.version, *key))
        except KeyError as error:
            raise ReconError(f'{entry.package}: package index missing {error}') from error
    text = '# sha256 size url package version suite component\n'
    text += ''.join(' '.join(vars(e).values())+'\n' for e in resolved)
    # Validate everything before changing the reviewable lock.
    temporary = Path(path).with_name('lock.resolved')
    try:
        atomic_bytes(temporary, text.encode())
        read_lock(temporary)
        atomic_bytes(path, text.encode())
    finally:
        temporary.unlink(missing_ok=True)
    return resolved


def verify(path, entry):
    if (entry.size != '-' and path.stat().st_size != int(entry.size)) or file_hash(path) != entry.sha256:
        raise ReconError(f'checksum/size mismatch: {path}; remove the corrupt cache file explicitly')


def download(entry, folder):
    folder = Path(folder); folder.mkdir(parents=True, exist_ok=True)
    path = folder/(entry.sha256+'.deb')
    if not path.exists():
        data = retrieve(entry.url)
        if hashlib.sha256(data).hexdigest() != entry.sha256 or (entry.size != '-' and len(data) != int(entry.size)):
            raise ReconError(f'checksum/size mismatch downloading {entry.package}')
        atomic_bytes(path, data)
    verify(path, entry)
    return path


def ar_members(data):
    if not data.startswith(b'!<arch>\n'):
        raise ReconError('ar: invalid signature')
    offset, names = 8, b''
    while offset < len(data):
        header = data[offset:offset+60]
        if len(header) != 60 or header[58:] != b'`\n':
            raise ReconError('ar: truncated or invalid member header')
        try:
            size = int(header[48:58]); name = header[:16].decode('ascii').strip()
        except (ValueError, UnicodeError) as error:
            raise ReconError('ar: invalid member fields') from error
        start = offset+60; end = start+size
        if size < 0 or end > len(data):
            raise ReconError('ar: truncated member')
        blob = data[start:end]; offset = end+(size & 1)
        if name == '//':
            names = blob
            continue
        if name in ('/', '/SYM64/'):
            continue
        if name.startswith('#1/'):
            try: length = int(name[3:])
            except ValueError as error: raise ReconError('ar: invalid extended name') from error
            if not 0 <= length <= len(blob): raise ReconError('ar: invalid name length')
            name = blob[:length].rstrip(b'\0').decode(); blob = blob[length:]
        elif name.startswith('/'):
            try:
                index = int(name[1:]); stop = names.index(b'/\n', index)
                if index < 0: raise ValueError()
                name = names[index:stop].decode()
            except (ValueError, UnicodeError) as error:
                raise ReconError('ar: invalid long name') from error
        else:
            name = name.rstrip('/')
        yield name, blob


def safe_name(name):
    p = PurePosixPath(name)
    if '\0' in name or '\\' in name or p.is_absolute() or '..' in p.parts:
        raise ReconError(f'package: unsafe path {name}')
    return p


def root_path(root, name, *, follow_final=True):
    """Resolve using rootfs semantics, including absolute links, without host traversal.

    Validate the complete walk before a caller creates anything. The private
    extraction tree must not be modified concurrently by another process.
    """
    pending = str(name).split('/')
    parts = []
    links = 0
    while pending:
        part = pending.pop(0)
        if part in ('', '.'):
            continue
        if part == '..':
            if not parts:
                raise ReconError('package: unsafe path escapes rootfs')
            parts.pop()
            continue
        candidate = root.joinpath(*parts, part)
        try:
            mode = os.lstat(candidate).st_mode
        except FileNotFoundError:
            mode = None
        except OSError as error:
            raise ReconError(f'package: cannot inspect {candidate}: {error}') from error
        if mode is not None and stat.S_ISLNK(mode) and (pending or follow_final):
            links += 1
            if links > 40:
                raise ReconError('package: unsafe symlink loop')
            target = os.readlink(candidate)
            if target.startswith('/'):
                parts = []
            pending = target.split('/') + pending
        else:
            if pending and mode is not None and not stat.S_ISDIR(mode):
                raise ReconError('package: non-directory path component')
            parts.append(part)
    return root.joinpath(*parts)


def validate_symlinks(root):
    """Recheck the complete installed graph after all package members are present."""
    root = Path(root).resolve()
    try:
        for directory, dirs, files in os.walk(root, followlinks=False, onerror=walk_error):
            for name in dirs + files:
                path = Path(directory)/name
                if stat.S_ISLNK(os.lstat(path).st_mode):
                    root_path(root, path.relative_to(root))
    except OSError as error:
        raise ReconError(f'package: cannot validate links: {error}') from error


def walk_error(error):
    raise error


def prepare_directories(root, modes):
    """Keep earlier packages' directories traversable until the final graph check."""
    def allow(path):
        value = os.lstat(path)
        if stat.S_ISDIR(value.st_mode):
            mode = stat.S_IMODE(value.st_mode)
            modes.setdefault(path, mode)
            path.chmod(mode | 0o700)
    allow(root)
    for directory, dirs, files in os.walk(root, followlinks=False, onerror=walk_error):
        for name in dirs:
            allow(Path(directory)/name)


def make_directories(root, path, modes):
    current = root
    for part in path.relative_to(root).parts:
        current = current/part
        current.mkdir(exist_ok=True)
        mode = stat.S_IMODE(os.lstat(current).st_mode)
        modes.setdefault(current, mode)
        current.chmod(mode | 0o700)


def apply_directory_modes(root, modes):
    try:
        for path, mode in sorted(modes.items(), key=lambda item: len(item[0].parts), reverse=True):
            # A package may have replaced a directory alias; never chmod links.
            if stat.S_ISDIR(os.lstat(path).st_mode):
                path.chmod(mode)
    except OSError as error:
        raise ReconError(f'package: cannot apply directory modes: {error}') from error


def replace_entry(path):
    if path.is_dir() and not path.is_symlink():
        raise ReconError('package: link replaces directory')
    if path.exists() or path.is_symlink():
        path.unlink()


def unpack_deb(data, root, *, directory_modes=None):
    own_modes = directory_modes is None
    modes = {} if own_modes else directory_modes
    try:
        root = Path(root).resolve(); root.mkdir(parents=True, exist_ok=True)
        prepare_directories(root, modes)
        unpack_members(data, root, modes)
        if own_modes:
            validate_symlinks(root)
            apply_directory_modes(root, modes)
    except (OSError, tarfile.TarError, lzma.LZMAError, EOFError) as error:
        raise ReconError(f'package: cannot unpack: {error}') from error


def unpack_members(data, root, modes):
    root = Path(root).resolve(); root.mkdir(parents=True, exist_ok=True)
    members = list(ar_members(data))
    if [blob for name,blob in members if name == 'debian-binary'] != [b'2.0\n']:
        raise ReconError('deb: expected debian-binary 2.0')
    payload = [(name, blob) for name,blob in members if name in ('data.tar.gz', 'data.tar.xz')]
    if len(payload) != 1:
        raise ReconError('deb: expected one data.tar.gz or data.tar.xz')
    with tarfile.open(fileobj=io.BytesIO(payload[0][1]), mode='r:gz' if payload[0][0].endswith('.gz') else 'r:xz') as archive:
        links = []
        for member in archive:
            relative = safe_name(member.name)
            if not relative.parts:
                if member.isdir():
                    # The extraction boundary belongs to the caller. A package
                    # root member must never restrict or otherwise change it.
                    continue
                raise ReconError('package: empty member path')
            # Resolve parents on disk before mkdir; never follow the last link
            # when replacing a directory entry. Preserve symlink text verbatim.
            path = root_path(root, relative, follow_final=False)
            if member.issym():
                target = member.linkname
                logical = target if target.startswith('/') else str(path.parent.relative_to(root)/target)
                root_path(root, logical)
            elif member.islnk():
                target = safe_name(member.linkname)
                target = root_path(root, target)
                if path.is_dir() and not path.is_symlink():
                    raise ReconError('package: link replaces directory')
                links.append((path, target))
                continue
            elif not (member.isdir() or member.isfile()):
                raise ReconError(f'package: unsupported member {member.name}')
            make_directories(root, path.parent, modes)
            if member.isdir():
                if path.is_symlink(): raise ReconError('package: directory replaces symlink')
                if path.exists() and not path.is_dir():
                    raise ReconError('package: directory replaces file')
                path.mkdir(exist_ok=True)
                modes[path] = member.mode & 0o777
                path.chmod((member.mode & 0o777) | 0o700)
            elif member.issym():
                replace_entry(path)
                path.symlink_to(member.linkname)
            else:
                if path.is_dir() and not path.is_symlink():
                    raise ReconError('package: file replaces directory')
                if path.is_symlink(): path.unlink()
                stream = archive.extractfile(member)
                with path.open('wb') as output:
                    while chunk := stream.read(1024*1024): output.write(chunk)
                path.chmod(member.mode & 0o777)
        for path, target in links:
            # Freeze both walks at member-read time. Never let later aliases
            # move the destination or source of a deferred hard link.
            if (root_path(root, path.relative_to(root), follow_final=False) != path or
                    root_path(root, target.relative_to(root)) != target):
                raise ReconError('package: unsafe hard link path changed')
            if not target.is_file():
                raise ReconError('package: unsafe hard link')
            if path == target:
                continue
            make_directories(root, path.parent, modes)
            replace_entry(path)
            os.link(target, path)
