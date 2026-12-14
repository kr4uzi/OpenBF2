"""Bounded readers for PE self-extractors and InstallShield format-9 cabinets."""
from contextlib import contextmanager
from dataclasses import dataclass, field
import fnmatch
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import struct
import sys
import time
import zlib

from .config import ReconError
from .media import check_destinations, open_regular
from .output import status


def require(condition, message):
    if not condition:
        raise ReconError('extract: '+message)


def safe_path(value):
    value = value.replace('\\', '/')
    require(bool(value) and not value.startswith('/') and ':' not in value,
            f'unsafe pathname: {value!r}')
    for part in value.split('/'):
        require(part not in ('', '.', '..') and not part.endswith(('.', ' ')) and
                not any(c in '<>"|?*' or not 32 <= ord(c) < 127 for c in part),
                f'unsafe path component: {value!r}')
        device = part.split('.')[0].lower()
        require(device not in ('con', 'prn', 'aux', 'nul') and
                not re.fullmatch(r'(com|lpt)[1-9]', device),
                f'reserved Windows device pathname: {value!r}')
    return value


class View:
    """A bounded slice of an already open file; reads never materialize a volume."""
    def __init__(self, stream, base=0, size=None):
        self.stream = stream
        self.base = base
        self.size = os.fstat(stream.fileno()).st_size if size is None else size

    def sub(self, offset, length):
        require(0 <= offset <= self.size and 0 <= length <= self.size-offset,
                'range outside input')
        return View(self.stream, self.base+offset, length)

    def read(self, offset, length):
        self.sub(offset, length)
        self.stream.seek(self.base+offset)
        data = self.stream.read(length)
        require(len(data) == length, 'truncated/unreadable input')
        return data

    def chunks(self):
        for offset in range(0, self.size, 1024*1024):
            yield self.read(offset, min(1024*1024, self.size-offset))


def number(data, offset, width):
    require(0 <= offset <= len(data) and width <= len(data)-offset, 'truncated integer')
    return struct.unpack_from({2: '<H', 4: '<I', 8: '<Q'}[width], data, offset)[0]


def string(data, offset):
    require(0 <= offset < len(data), 'string outside header')
    end = data.find(b'\0', offset)
    require(end >= 0, 'unterminated string')
    try:
        return data[offset:end].decode('ascii')
    except UnicodeError as error:
        raise ReconError('extract: unsupported string encoding') from error


@dataclass
class SfxRecord:
    name: str
    path: str
    version: str
    view: View


def read_sfx(image):
    data = image.read(0, min(image.size, 65536))
    require(len(data) >= 64 and data[:2] == b'MZ', 'patch is not PE')
    pe = number(data, 60, 4)
    require(pe <= len(data) and 24 <= len(data)-pe and
            number(data, pe, 4) == 0x4550 and number(data, pe+4, 2) == 0x14c,
            'patch is not x86 PE')
    optional = pe+24
    require(number(data, optional, 2) == 0x10b, 'patch is not PE32')
    sections = optional+number(data, pe+20, 2)
    count = number(data, pe+6, 2)
    require(0 < count < 128, 'invalid PE section count')
    pos = 0
    for index in range(count):
        offset = sections+index*40
        require(offset+40 <= len(data), 'truncated PE section')
        start, size = number(data, offset+20, 4), number(data, offset+16, 4)
        image.sub(start, size)
        pos = max(pos, start+size)
    require(pos < image.size, 'missing SFX overlay')
    records = {}
    while pos < image.size:
        data = image.read(pos, min(2048, image.size-pos))
        values, cursor = [], 0
        for _ in range(4):
            value = string(data, cursor)
            values.append(value)
            cursor += len(value)+1
        name, path, version, size = values
        require(bool(name and path and size), 'invalid SFX header')
        path = safe_path(path)
        require(path.split('/')[-1] == name, 'SFX name/path mismatch')
        length = 0
        for digit in size:
            require('0' <= digit <= '9' and length <= ((1 << 64)-1-9)//10,
                    'invalid SFX size')
            length = length*10+int(digit)
        pos += cursor
        key = path.lower()
        require(key not in records, 'duplicate container pathname: '+path)
        records[key] = SfxRecord(name, path, version, image.sub(pos, length))
        pos += length
        require(len(records) < 10000, 'too many SFX records')
    require(pos == image.size, 'unparsed SFX trailer')
    return records


@dataclass
class Entry:
    path: str
    size: int
    md5: str
    flags: int
    compressed: int
    offset: int
    previous: int
    links: int
    volume: int
    groups: list = field(default_factory=list)

    @property
    def storage(self):
        if self.flags & 8 or not self.path:
            return 'invalid-descriptor'
        if self.links & 1:
            return 'cabinet-link'
        if self.offset:
            return 'deflated' if self.flags & 4 else 'stored'
        return 'empty-placeholder' if self.size == 0 else 'external'


class Cabinet:
    def __init__(self, records, prefix='disk1/'):
        def member(name):
            require(prefix+name in records, 'missing cabinet member: '+prefix+name)
            return records[prefix+name].view
        self.volumes = {1: member('data1.cab'), 2: member('data2.cab')}
        header = member('data1.hdr')
        require(header.size <= 16*1024*1024, 'oversized cabinet header')
        data = header.read(0, header.size)
        u16 = lambda p: number(data, p, 2)
        u32 = lambda p: number(data, p, 4)
        u64 = lambda p: number(data, p, 8)
        require(u32(0) == 0x28635349 and u32(4) == 0x01009500,
                'unsupported cabinet format (requires format 9)')
        base = u32(12)
        table = base+u32(base+12)
        ndirs, nfiles = u32(base+28), u32(base+40)
        require(ndirs < 100000 and nfiles < 100000 and u32(16) != 0, 'invalid cabinet counts')
        dirs = [string(data, table+u32(table+i*4)) for i in range(ndirs)]
        records_start = table+u32(base+44)
        self.files = []
        for index in range(nfiles):
            pos = records_start+index*0x57
            require(pos+0x57 <= len(data), 'truncated cabinet record')
            flags = u16(pos)
            path = ''
            if not flags & 8 and u32(pos+58):
                name = string(data, table+u32(pos+58))
                directory = u16(pos+62)
                require(directory < len(dirs), 'cabinet directory outside table')
                directory = dirs[directory].replace('\\', '/')
                # Reject rooted directories instead of stripping their leading slash.
                path = safe_path(directory+'/'+name if directory else name)
            self.files.append(Entry(path, u64(pos+2), data[pos+26:pos+42].hex(), flags,
                                    u64(pos+10), u64(pos+18), u32(pos+76), data[pos+84], u16(pos+85)))
        seen = set()
        for index in range(71):
            offset = u32(base+0x3e+index*4)
            while offset:
                require(offset not in seen, 'cyclic cabinet group list')
                seen.add(offset)
                desc = base+u32(base+offset+4)
                name = string(data, base+u32(desc))
                require(not any(ord(c) < 32 for c in name), 'invalid cabinet group name')
                first, last = u32(desc+22), u32(desc+26)
                require(first <= last < len(self.files), 'invalid cabinet group range')
                for item in self.files[first:last+1]:
                    item.groups.append(name)
                offset = u32(base+offset+8)

    def extract(self, index):
        entry = self.files[index]
        # Walk links iteratively: even a valid long chain must not exhaust Python's stack.
        while True:
            require(not entry.links & ~3, 'unsupported cabinet link flags')
            if not entry.links & 1:
                break
            require(entry.previous < index, 'invalid cabinet link')
            previous = self.files[entry.previous]
            require((previous.size, previous.md5) == (entry.size, entry.md5), 'invalid cabinet link')
            index, entry = entry.previous, previous
        require(not entry.flags & ~4 and entry.offset, 'unsupported cabinet flags/storage: '+entry.path)
        require(entry.volume in self.volumes, 'missing cabinet volume: '+str(entry.volume))
        source = self.volumes[entry.volume].sub(entry.offset, entry.compressed if entry.flags & 4 else entry.size)
        pos, total = 0, 0
        digest = hashlib.md5()
        while pos < source.size:
            if entry.flags & 4:
                length = number(source.read(pos, 2), 0, 2)
                pos += 2
                require(length != 0, 'empty cabinet deflate block')
                block = source.read(pos, length)+b'\0'
                pos += length
                try:
                    decoder = zlib.decompressobj(-15)
                    data = decoder.decompress(block, 65537)
                except zlib.error as error:
                    raise ReconError('extract: invalid cabinet deflate block') from error
                require(decoder.eof and len(data) <= 65536 and not decoder.unconsumed_tail and
                        len(decoder.unused_data) <= 1, 'invalid/oversized cabinet deflate block')
            else:
                data = source.read(pos, min(65536, source.size-pos))
                pos += len(data)
            require(len(data) <= entry.size-total, 'cabinet expansion exceeds declared size')
            digest.update(data)
            total += len(data)
            yield data
        require(total == entry.size and digest.hexdigest() == entry.md5,
                'cabinet size/MD5 mismatch: '+entry.path)


PATCH_ROOTS = {
    'Admin': 'Admin/standard_admin', 'Root - Binaries': '', 'Root - PunkBuster': 'pb',
    'Mods - bf2': 'mods/bf2', 'Mods - bf2 - level - md5s': 'mods/bf2/Levels',
    'Mods - bf2 - localization +': 'mods/bf2/Localization',
    'Mods - bf2 - menu - external - flashmenu - cursor': 'mods/bf2/menu/External/FlashMenu/Cursor',
    'Mods - bf2 - python - game': 'mods/bf2/python/game',
    'Mods - bf2 - settings - controls': 'mods/bf2/Settings', 'Mods - xpack': 'mods/xpack',
    'Mods - xpack - python - game': 'mods/xpack/python/game',
    'Mods - xpack - objects - weapons +': 'mods/xpack/Objects/Weapons/Handheld',
    'Mods - xpack - settings': 'mods/xpack/Settings', 'Python - bf2 - stats': 'python/bf2/stats',
    'Profiles (Falcon)': 'Profiles', 'Redist': 'Redist', 'Support': 'Support', 'SupportXP1': 'SupportXP1',
}


EDITOR_ROOTS = {'Editor Root': '', 'BF2Editor': 'BF2Editor', 'Maya': 'Maya', 'Navmesh': 'Navmesh'}


def destination(group, path, *, source='patch150'):
    if not group or group.startswith('<') or not path:
        return None
    if source == 'editor':
        require(group in EDITOR_ROOTS, 'unmapped editor group: '+group)
        root = EDITOR_ROOTS[group]
    elif group in PATCH_ROOTS:
        root = PATCH_ROOTS[group]
    elif group.startswith('Mods - bf2 - levels - '):
        rest = group[22:]
        if rest.startswith(('af - ', 'ef - ')):
            rest = rest[5:]
        root = 'mods/bf2/Levels/'+rest.replace(' - info', '/Info', 1)
    elif group.startswith('Support - '):
        if group != 'Support - English':
            return None
        root = 'Support'
    else:
        raise ReconError('extract: unmapped patch group: '+group)
    return safe_path(root+'/'+path if root else path)


def matches(path, patterns):
    return any(fnmatch.fnmatchcase(path.lower(), pattern.lower()) for pattern in patterns)


def choose(cabinet, patterns, all_files=False, *, source='patch150'):
    """Mapped patch groups use descriptor order. Editor paths must be unique.

    Orphan descriptors have no installer precedence. Equal aliases are harmless;
    differing orphan candidates require an explicit destination policy.
    """
    candidates = {}
    for index, entry in enumerate(cabinet.files):
        if entry.flags & 8 or not entry.path:
            continue
        if source == 'editor':
            require(len(entry.groups) == 1, 'expected one editor group: '+entry.path)
        destinations = [destination(group, entry.path, source=source) for group in entry.groups]
        if not entry.groups:
            destinations = [entry.path]
        for path in dict.fromkeys(p for p in destinations if p is not None):
            if not all_files and not matches(path, patterns):
                continue
            old = candidates.get(path.lower())
            if old is not None:
                require(source != 'editor', 'duplicate editor destination: '+path)
                previous = cabinet.files[old[0]]
                if not (previous.groups and entry.groups) and (previous.size, previous.md5) != (entry.size, entry.md5):
                    raise ReconError(f'extract: undecided destination {path}: descriptor {old[0]} '
                                     f'groups={previous.groups!r} size={previous.size} MD5={previous.md5}; '
                                     f'descriptor {index} groups={entry.groups!r} size={entry.size} MD5={entry.md5}')
            candidates[path.lower()] = (index, path)
    result = dict(sorted((path, index) for index, path in candidates.values()))
    check_destinations(result)
    return result


def validate_sources(sources):
    require(type(sources) is dict, 'sources: expected table')
    for name, spec in sources.items():
        require(bool(re.fullmatch(r'[a-z0-9][a-z0-9_-]*', name)), 'unsafe source name')
        require(type(spec) is dict, f'sources.{name}: expected table')
        require(spec.get('kind') in READERS, f'sources.{name}: unsupported kind')
        require(not set(spec)-{'kind', 'size', 'sha256', 'select', 'output', 'path'}, f'sources.{name}: unknown key')
        require(type(spec.get('size')) is int and spec['size'] > 0, f'sources.{name}.size: expected positive integer')
        require(type(spec.get('sha256')) is str and re.fullmatch('[a-f0-9]{64}', spec['sha256']),
                f'sources.{name}.sha256: expected SHA-256')
        require(type(spec.get('output')) is str and spec['output'], f'sources.{name}.output: expected path')
        require(type(spec.get('select')) is list and spec['select'] and
                all(type(p) is str and p for p in spec['select']), f'sources.{name}.select: expected patterns')
        require('path' not in spec or type(spec['path']) is str, f'sources.{name}.path: expected path')


READERS = {'sfx-cabinet': lambda image: Cabinet(read_sfx(image))}


@contextmanager
def directory(path, create=False):
    """Hold each ancestor open and refuse links, including ancestors of --out."""
    path = Path(os.path.abspath(path))
    fds = [os.open('/', os.O_RDONLY | os.O_DIRECTORY)]
    try:
        for part in path.parts[1:]:
            if create:
                try:
                    os.mkdir(part, dir_fd=fds[-1])
                except FileExistsError:
                    pass
            fds.append(os.open(part, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fds[-1]))
        yield fds[-1]
    finally:
        for fd in reversed(fds):
            os.close(fd)


@contextmanager
def parent(rootfd, path, create=False):
    parts = safe_path(path).split('/')
    fds = [os.dup(rootfd)]
    try:
        for index, part in enumerate(parts):
            collisions = [p for p in os.listdir(fds[-1]) if p.lower() == part.lower() and p != part]
            require(not collisions, 'ambiguous case in output: '+path)
            if index == len(parts)-1:
                try:
                    mode = os.stat(part, dir_fd=fds[-1], follow_symlinks=False).st_mode
                    require(stat.S_ISREG(mode), 'regular output file required: '+path)
                except FileNotFoundError:
                    pass
                yield fds[-1], part
            else:
                if create:
                    try:
                        os.mkdir(part, dir_fd=fds[-1])
                    except FileExistsError:
                        pass
                fds.append(os.open(part, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fds[-1]))
    finally:
        for fd in reversed(fds):
            os.close(fd)


def hash_stream(stream):
    md5, sha, size = hashlib.md5(), hashlib.sha256(), 0
    for data in iter(lambda: stream.read(1024*1024), b''):
        md5.update(data)
        sha.update(data)
        size += len(data)
    return size, md5.hexdigest(), sha.hexdigest()


def hash_output(rootfd, path):
    with parent(rootfd, path) as (fd, name):
        try:
            filefd = os.open(name, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=fd)
        except FileNotFoundError:
            return None
        with os.fdopen(filefd, 'rb') as stream:
            require(stat.S_ISREG(os.fstat(stream.fileno()).st_mode), 'regular output file required: '+path)
            return hash_stream(stream)


def publish(rootfd, path, chunks, entry):
    with parent(rootfd, path, create=True) as (fd, name):
        # A deterministic name lets a run interrupted even by SIGKILL resume.
        # Remove only this destination's regular staging file, never a link.
        temporary = '.extract-'+hashlib.sha256(path.encode('ascii')).hexdigest()
        try:
            mode = os.stat(temporary, dir_fd=fd, follow_symlinks=False).st_mode
            require(stat.S_ISREG(mode), 'unsafe temporary output: '+path)
            os.unlink(temporary, dir_fd=fd)
        except FileNotFoundError:
            pass
        filefd = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600, dir_fd=fd)
        try:
            with os.fdopen(filefd, 'wb') as stream:
                md5, sha, total = hashlib.md5(), hashlib.sha256(), 0
                for data in chunks:
                    require(len(data) <= entry.size-total, 'expansion exceeds declared size: '+path)
                    stream.write(data)
                    md5.update(data)
                    sha.update(data)
                    total += len(data)
                require((total, md5.hexdigest()) == (entry.size, entry.md5), 'size/MD5 mismatch: '+path)
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(temporary, name, src_dir_fd=fd, dst_dir_fd=fd)
            os.fsync(fd)
            return total, sha.hexdigest()
        finally:
            try:
                os.unlink(temporary, dir_fd=fd)
            except FileNotFoundError:
                pass


def write_text(path, text):
    # Lock and state files use the same link-refusing, atomic publication path.
    data = text.encode('utf-8')
    entry = Entry('', len(data), hashlib.md5(data).hexdigest(), 0, 0, 0, 0, 0, 0)
    with directory(path.parent, create=True) as fd:
        publish(fd, path.name, [data], entry)


def source_stamp(stream, path):
    info = os.fstat(stream.fileno())
    return [str(path), info.st_size, info.st_mtime_ns, info.st_ctime_ns, info.st_dev, info.st_ino]


def verify_source(config, name, spec, image, path):
    stamp = source_stamp(image.stream, path)
    receipt = config.root/'state/extract'/f'{name}.json'
    try:
        with open_regular(receipt.parent, receipt.name) as stream:
            cached = json.load(stream)
    except (ReconError, ValueError):
        cached = None
    if cached == {'stamp': stamp, 'sha256': spec['sha256']}:
        status(f'{name}: source SHA-256 remembered', file=sys.stderr)
        return
    digest, seen, last = hashlib.sha256(), 0, -1
    for data in image.chunks():
        digest.update(data)
        seen += len(data)
        percent = seen*100//image.size
        if percent//5 != last:
            status(f'{name}: source SHA-256 {percent}% ({seen}/{image.size})', file=sys.stderr)
            last = percent//5
    require(source_stamp(image.stream, path) == stamp, 'source changed during SHA-256 check')
    require(digest.hexdigest() == spec['sha256'], 'source SHA-256 mismatch: '+name)
    write_text(receipt, json.dumps({'stamp': stamp, 'sha256': spec['sha256']}, sort_keys=True)+'\n')


def read_lock(path):
    require(path.is_file(), 'source lock missing: '+path.name+'; run extract '+path.stem+' --write-lock')
    with open_regular(path.parent, path.name) as stream:
        text = stream.read().decode('utf-8')
    result, previous = {}, None
    for line in text.splitlines():
        fields = line.split('\t')
        require(len(fields) == 3, 'lock requires path, size, SHA-256')
        name, size, sha = fields
        safe_path(name)
        require(size.isascii() and size.isdigit() and re.fullmatch('[a-f0-9]{64}', sha), 'invalid lock size/SHA-256')
        require(previous is None or previous < name, 'lock paths must be unique and sorted')
        previous = name
        result[name] = (int(size), sha)
    check_destinations(result)
    return result


def output_rows(rootfd, patterns, all_files, locked):
    rows = {}
    def walk(fd, prefix=''):
        for name in sorted(os.listdir(fd)):
            path = prefix+name
            safe_path(path)
            mode = os.stat(name, dir_fd=fd, follow_symlinks=False).st_mode
            require(stat.S_ISREG(mode) or stat.S_ISDIR(mode), 'link/nonregular output refused: '+path)
            if stat.S_ISDIR(mode):
                child = os.open(name, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fd)
                try:
                    walk(child, path+'/')
                finally:
                    os.close(child)
            elif all_files or path in locked or matches(path, patterns):
                size, _, sha = hash_output(rootfd, path)
                rows[path] = (size, sha)
    walk(rootfd)
    check_destinations(rows)
    return rows


def compare_lock(actual, expected):
    differences = []
    for path in sorted(actual.keys() | expected.keys()):
        if path not in actual:
            differences.append('missing: '+path)
        elif path not in expected:
            differences.append('extra-selected: '+path)
        elif actual[path] != expected[path]:
            differences.append(f'differing: {path}: expected {expected[path]}, got {actual[path]}')
    require(not differences, 'lock mismatch:\n'+'\n'.join(differences))


def run(config, name, *, list_only=False, all_files=False, out=None, check=False, write_lock=False):
    start = time.monotonic()
    sources = config.data.get('sources', {})
    require(name in sources, 'unknown source: '+name)
    require(not (list_only and (out or check or write_lock)) and not (check and write_lock),
            'incompatible extract options')
    spec = sources[name]
    output = Path(os.path.abspath(config.root/(out if out is not None else spec['output'])))
    lock = config.root/'targets/sources'/f'{name}.lock'
    # A full editor export includes hundreds of additional tool and data files.
    # Preserve the regular program lock and verify its subset in both modes.
    programs = None
    if name == 'editor' and all_files and not list_only:
        programs = read_lock(lock) if lock.exists() else None
        lock = lock.with_suffix('.all.lock')
        require(not check or lock.exists(), 'full editor lock missing; run extract editor --all --write-lock')

    def verify_programs(rows):
        if programs is not None:
            compare_lock({p: row for p, row in rows.items() if matches(p, spec['select'])}, programs)

    if check:
        expected = read_lock(lock)
        verify_programs(expected)
        with directory(output) as fd:
            compare_lock(output_rows(fd, spec['select'], all_files, expected), expected)
        status(f'{name}: lock matches ({len(expected)} files)')
        return
    require(bool(spec.get('path')), f'sources.{name}.path: set the installer path in recon.local.toml')
    path = Path(os.path.abspath(config.root/spec['path']))
    require(list_only or not path.is_relative_to(output), 'source/output overlap')
    with directory(path.parent):
        with open_regular(path.parent, path.name) as stream:
            image = View(stream)
            require(image.size == spec['size'], f'source size mismatch: {name}: expected {spec["size"]}, got {image.size}')
            stamp = source_stamp(stream, path)
            require(stamp[1] == image.size, 'source changed during size check')
            if not list_only:
                verify_source(config, name, spec, image, path)
            cabinet = READERS[spec['kind']](image)
            if list_only:
                status('path\tsize\tMD5\tgroups\tstorage')
                if all_files:
                    for entry in cabinet.files:
                        paths = list(dict.fromkeys(p for g in entry.groups
                                                   if (p := destination(g, entry.path, source=name)) is not None))
                        status(f'{"|".join(paths) or entry.path}\t{entry.size}\t{entry.md5}\t{"|".join(entry.groups)}\t{entry.storage}')
                else:
                    for dest, index in choose(cabinet, spec['select'], source=name).items():
                        entry = cabinet.files[index]
                        status(f'{dest}\t{entry.size}\t{entry.md5}\t{"|".join(entry.groups)}\t{entry.storage}')
                require(source_stamp(stream, path) == stamp, 'source changed while listing')
                return
            selected = choose(cabinet, spec['select'], all_files, source=name)
            expected = read_lock(lock) if lock.exists() and not write_lock else None
            written, kept, rows = 0, 0, {}
            with directory(output, create=True) as fd:
                for dest, index in selected.items():
                    entry = cabinet.files[index]
                    try:
                        existing = hash_output(fd, dest)
                    except FileNotFoundError:
                        existing = None
                    if existing and existing[:2] == (entry.size, entry.md5):
                        rows[dest] = (existing[0], existing[2])
                        kept += 1
                        continue
                    if entry.storage == 'empty-placeholder':
                        chunks = []
                    else:
                        chunks = cabinet.extract(index)
                    rows[dest] = publish(fd, dest, chunks, entry)
                    written += entry.size
                    status(f'{name}: extracted {dest} ({entry.size} bytes)', file=sys.stderr)
                require(source_stamp(stream, path) == stamp, 'source changed during extraction')
                actual = output_rows(fd, spec['select'], all_files, rows)
                compare_lock(actual, rows)
                verify_programs(actual)
                if expected is not None:
                    compare_lock(actual, expected)
                if write_lock:
                    write_text(lock, ''.join(f'{p}\t{s}\t{h}\n' for p, (s, h) in sorted(rows.items())))
            status(f'{name}: {len(cabinet.files)} descriptors; {len(selected)} selected; '
                   f'{written} bytes written; {kept} kept; {time.monotonic()-start:.2f}s' +
                   ('; lock written' if write_lock else ''))
            return rows
