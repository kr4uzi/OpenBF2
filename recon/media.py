"""Offline source extraction and a reviewable, per-installed-file media lock."""
from contextlib import contextmanager
import hashlib
import os
from pathlib import Path
import re
import stat
import tempfile

from .config import ReconError
from .kits import relative
from .util import atomic_bytes


@contextmanager
def open_regular(root, member):
    """Walk held directory descriptors without following any helper-created link."""
    relative(member)
    descriptors = []
    try:
        fd = os.open(root, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
        descriptors.append(fd)
        parts = member.split('/')
        for part in parts[:-1]:
            fd = os.open(part, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fd)
            descriptors.append(fd)
        before = os.stat(parts[-1], dir_fd=fd, follow_symlinks=False)
        if not stat.S_ISREG(before.st_mode):
            raise ReconError(f'media: regular file required: {member}')
        filefd = os.open(parts[-1], os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=fd)
        with os.fdopen(filefd, 'rb') as stream:
            after = os.fstat(stream.fileno())
            if not stat.S_ISREG(after.st_mode) or (before.st_dev, before.st_ino) != (after.st_dev, after.st_ino):
                raise ReconError(f'media: regular file changed: {member}')
            yield stream
    except OSError as error:
        raise ReconError(f'media: cannot read {member}: {error}') from error
    finally:
        for fd in reversed(descriptors):
            os.close(fd)


def inventory(root):
    """Validate the whole helper output, including unselected entries."""
    result = []
    def walk(directory, prefix=''):
        for entry in sorted(os.scandir(directory), key=lambda e: e.name):
            name = prefix+entry.name
            relative(name)
            mode = entry.stat(follow_symlinks=False).st_mode
            if stat.S_ISDIR(mode):
                child = os.open(entry.name, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=directory)
                try:
                    walk(child, name+'/')
                finally:
                    os.close(child)
            elif stat.S_ISREG(mode):
                result.append(name)
            else:
                raise ReconError(f'media: regular files and directories only: {name}')
    try:
        fd = os.open(root, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
        try:
            walk(fd)
        finally:
            os.close(fd)
    except OSError as error:
        raise ReconError(f'media: cannot inspect source: {error}') from error
    return result


def listing_paths(reader, output, *, files_only=False):
    if '\r' in output:
        raise ReconError('media: archive listing requires LF line endings')
    if reader == 'msiextract':
        paths = output.split('\n')
        paths = [p for p in paths if p]
    else:
        paths = []
        for block in re.split(r'\n[ \t]*\n', output):
            fields = [line.partition(' = ') for line in block.split('\n')]
            if any(key and not separator for key, separator, _ in fields):
                raise ReconError('media: malformed archive listing field')
            members = [value for key, separator, value in fields if key == 'Path' and separator]
            if not members:
                continue
            if len(members) != 1:
                raise ReconError('media: expected one Path field per archive member')
            member = members[0]
            for key, separator, value in fields:
                if separator and ((key in ('Symbolic Link', 'Hard Link') and value.strip()) or
                                  (key == 'Mode' and value.strip().startswith('l'))):
                    raise ReconError(f'media: archive links refused: {member}')
            relative(member)
            if not files_only or not any(key == 'Folder' and value.strip() == '+' for key, _, value in fields):
                paths.append(member)
    if not paths and not files_only:
        raise ReconError('media: empty archive listing')
    for path in paths:
        relative(path)
    if len(paths) != len(set(paths)):
        raise ReconError('media: duplicate archive member')
    return paths


def extract_sources(config, kit, downloads, work):
    from . import toolchains as tc
    tc.check_install(config, 'unpack-tools')
    if not tc.image_exists(config, 'unpack-tools'):
        raise ReconError('media: run setup --only toolchains --name unpack-tools first')
    sources = {}
    waiting = dict(kit['sources'])
    while waiting:
        progress = False
        for name, spec in list(waiting.items()):
            if 'source' in spec and spec['source'] not in sources:
                continue
            progress = True
            del waiting[name]
            reader = spec.get('reader', '7z')
            if 'media' in spec:
                setting = config.data.get('media', {}).get(spec['media'])
                if not setting:
                    raise ReconError(f'media.{spec["media"]}: supply an image or disc folder in recon.local.toml')
                path = config.path(setting)
                if path.is_dir():
                    inventory(path)
                    sources[name] = path
                    continue
            elif 'entry' in spec:
                path = downloads[spec['entry']]
            else:
                parent = sources[spec['source']]
                # Check the input before handing its parent directory to the helper.
                with open_regular(parent, spec['member']):
                    pass
                path = parent/spec['member']
            if not path.is_file() or path.is_symlink():
                raise ReconError(f'media: archive must be a regular file: {name}')
            # Only MSI readers need adjacent cabinets. Other readers see one file.
            mount = path.parent.resolve() if reader == 'msiextract' else path.resolve()
            target = '/source' if reader == 'msiextract' else '/source/'+path.name
            archive = '/source/'+path.name
            listing_output = Path(tempfile.mkdtemp(prefix=name+'-listing-', dir=work))
            def invoke(command, destination):
                result = tc.run(config, 'unpack-tools', command, work=destination, capture=True,
                                readonly_sources=[(mount, target)], readonly=True, checkout=False,
                                timeout=config.data.get('container', {}).get('extract_timeout', 3600))
                if result.returncode:
                    raise ReconError(f'media: {name}: {reader} exited {result.returncode}: {result.stderr or result.stdout}')
                return result.stdout
            listing = invoke(['7z', 'l', '-slt', '-ba', '--', archive] if reader == '7z' else
                             ['msiextract', '-l', archive], listing_output)
            listed = listing_paths(reader, listing)
            listed_files = listing_paths(reader, listing, files_only=True)
            if inventory(listing_output):
                raise ReconError(f'media: {name}: listing wrote unexpected files')
            output = Path(tempfile.mkdtemp(prefix=name+'-', dir=work))
            invoke(['7z', 'x', '-y', '-o/work', '--', archive] if reader == '7z' else
                   ['msiextract', '-C', '/work', archive], output)
            files = inventory(output)
            if set(files)-set(listed):
                raise ReconError(f'media: {name}: unlisted helper output')
            for member in listed_files:
                wanted = any(s['source'] == name and
                             (member.startswith(s['prefix']) if 'prefix' in s else member == s['path'])
                             for s in kit.get('select', []))
                if wanted and member not in files:
                    raise ReconError(f'media: {name}: listed selected member missing: {member}')
            sources[name] = output
        if not progress:
            raise ReconError('media: cyclic source graph')
    return sources


def select(kit, sources, *, require_matches=False):
    files = {name: inventory(path) for name,path in sources.items()}
    chosen = {}
    folded = {}
    for spec in kit['select']:
        source = spec['source']
        matches = [p for p in files[source] if p.startswith(spec['prefix'])] if 'prefix' in spec else [
            p for p in files[source] if p == spec['path']]
        if not matches and require_matches:
            raise ReconError(f'media: selection matched no files: {source}:{spec.get("prefix", spec.get("path"))}')
        for member in matches:
            destination = spec['destination']+(member[len(spec['prefix']):] if 'prefix' in spec else '')
            relative(destination)
            key = destination.casefold()
            if key in folded:
                raise ReconError(f'media: duplicate or case-colliding destination: {folded[key]}, {destination}')
            # Include parents: a file cannot also be another file's parent, even by case.
            folded[key] = destination
            with open_regular(sources[source], member) as stream:
                h = hashlib.sha256(); size = 0
                for chunk in iter(lambda: stream.read(1024*1024), b''):
                    h.update(chunk); size += len(chunk)
            chosen[destination] = (h.hexdigest(), str(size), source, member, destination)
    check_destinations(chosen)
    for destination in chosen:
        parts = destination.split('/')
        if any('/'.join(parts[:i]).casefold() in folded for i in range(1, len(parts))):
            raise ReconError(f'media: destination file/directory conflict: {destination}')
    return dict(sorted(chosen.items()))


def check_destinations(paths):
    spellings = {}
    files = set(paths)
    for path in paths:
        parts = path.split('/')
        for i in range(1, len(parts)+1):
            parent = '/'.join(parts[:i])
            old = spellings.setdefault(parent.casefold(), parent)
            if old != parent:
                raise ReconError(f'media: case-colliding destinations: {old}, {parent}')
            if i < len(parts) and parent in files:
                raise ReconError(f'media: destination file/directory conflict: {parent}, {path}')


def write_lock(path, selected):
    atomic_bytes(path, ''.join('\t'.join(row)+'\n' for row in selected.values()).encode())


def read_lock(path):
    if not path.is_file():
        raise ReconError('media.lock missing; run setup --only toolchains --name '+path.parent.name+' --resolve')
    rows = {}
    previous = None
    try:
        lines = path.read_bytes().decode('utf-8').removesuffix('\n').split('\n')
    except (OSError, UnicodeError) as error:
        raise ReconError('media.lock: unreadable UTF-8 lock') from error
    for line in lines:
        fields = line.split('\t')
        if len(fields) != 5:
            raise ReconError('media.lock: expected five tab-separated fields')
        sha, size, source, member, dest = fields
        if not re.fullmatch('[a-f0-9]{64}', sha) or not size.isdigit() or not re.fullmatch('[a-z0-9][a-z0-9-]*', source):
            raise ReconError('media.lock: invalid checksum, size or source')
        relative(member); relative(dest)
        if previous is not None and dest <= previous:
            raise ReconError('media.lock: destinations must be unique and sorted')
        previous = dest
        rows[dest] = tuple(fields)
    if not rows:
        raise ReconError('media.lock: empty destinations')
    check_destinations(rows)
    return rows


def compare(locked, selected):
    differences = []
    for dest in sorted(locked.keys() | selected.keys()):
        label = 'extra' if dest not in locked else 'missing' if dest not in selected else 'different' if locked[dest] != selected[dest] else None
        if label:
            differences.append(f'{label}: {dest}')
    if differences:
        raise ReconError(f'media.lock mismatch ({len(differences)} paths; first 20):\n'+'\n'.join(differences[:20]))


def install(root, kit, sources, selected):
    import shutil
    from .packages import root_path
    for row in selected.values():
        sha, size, source, member, destination = row
        path = root_path(root, kit['install']+'/'+destination, follow_final=False)
        path.parent.mkdir(parents=True, exist_ok=True)
        if os.path.lexists(path):
            raise ReconError(f'media: installed destination already exists: {destination}')
        with open_regular(sources[source], member) as stream, path.open('xb') as output:
            shutil.copyfileobj(stream, output)
        path.chmod(0o644)
        # Detect source replacement between selection and installation.
        from .util import file_hash
        if str(path.stat().st_size) != size or file_hash(path) != sha:
            raise ReconError(f'media: selected file changed: {destination}')


def verify_installed(root, kit, locked):
    base = root/kit['install']
    selected = {}
    for destination in inventory(base):
        with open_regular(base, destination) as stream:
            h = hashlib.sha256(); size = 0
            for chunk in iter(lambda: stream.read(1024*1024), b''):
                h.update(chunk); size += len(chunk)
        old = locked.get(destination, ('', '', '-', destination, destination))
        selected[destination] = (h.hexdigest(), str(size), old[2], old[3], destination)
    compare(locked, selected)
