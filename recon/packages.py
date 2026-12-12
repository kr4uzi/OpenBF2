"""Pinned archives and safe, script-free extraction of ar/data.tar.gz packages."""
from dataclasses import dataclass
import gzip
import hashlib
import io
import os
from pathlib import Path, PurePosixPath
import posixpath
import re
import tarfile
import urllib.request

from .config import ReconError
from .util import atomic_bytes, file_hash

BASE = 'http://old-releases.ubuntu.com/ubuntu/'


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
    for line in Path(path).read_text().splitlines():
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
    if p.is_absolute() or '..' in p.parts:
        raise ReconError(f'package: unsafe path {name}')
    return p


def unpack_deb(data, root):
    root = Path(root).resolve(); root.mkdir(parents=True, exist_ok=True)
    members = list(ar_members(data))
    if [blob for name,blob in members if name == 'debian-binary'] != [b'2.0\n']:
        raise ReconError('deb: expected debian-binary 2.0')
    payload = [blob for name,blob in members if name == 'data.tar.gz']
    if len(payload) != 1:
        raise ReconError('deb: expected one data.tar.gz')
    with tarfile.open(fileobj=io.BytesIO(payload[0]), mode='r:gz') as archive:
        links = []
        for member in archive:
            relative = safe_name(member.name)
            if not relative.parts:
                if member.isdir(): continue
                raise ReconError('package: empty member path')
            path = root/relative
            path.parent.mkdir(parents=True, exist_ok=True)
            if root not in path.parent.resolve().parents and path.parent.resolve() != root:
                raise ReconError('package: parent escapes rootfs')
            if member.isdir():
                if path.is_symlink(): raise ReconError('package: directory replaces symlink')
                path.mkdir(exist_ok=True)
                path.chmod(member.mode & 0o777)
            elif member.issym():
                target = member.linkname
                logical = posixpath.normpath(target.lstrip('/') if target.startswith('/') else str(relative.parent/target))
                safe_name(logical)
                # Relative links work both on the host and inside the scratch image.
                if path.exists() or path.is_symlink(): path.unlink()
                path.symlink_to(posixpath.relpath(logical, str(relative.parent)))
            elif member.islnk():
                links.append((path, safe_name(member.linkname)))
            elif member.isfile():
                if path.is_symlink(): path.unlink()
                stream = archive.extractfile(member)
                with path.open('wb') as output:
                    while chunk := stream.read(1024*1024): output.write(chunk)
                path.chmod(member.mode & 0o777)
            else:
                raise ReconError(f'package: unsupported member {member.name}')
        for path,relative in links:
            target = root/relative
            if root not in target.resolve().parents or not target.is_file():
                raise ReconError('package: unsafe hard link')
            if path.exists() or path.is_symlink(): path.unlink()
            os.link(target, path)
