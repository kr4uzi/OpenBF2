"""Explicit file ownership during an integration step; no blanket resets."""
from contextlib import contextmanager
import fcntl
import json
import os
import subprocess
import sys
import hashlib
from pathlib import Path
from . import programs
from .output import status as print
from .config import ReconError
from .reference import git
from .util import atomic_json, atomic_bytes, dumps, file_hash, digest


PROTECTED = ('src', 'include', 'third_party', 'targets', 'results', 'toolchains')


def content(path):
    return file_hash(path) if path.is_file() and not path.is_symlink() else None


def staged_matches(root, name, expected):
    changed = subprocess.run([programs.path('git'), '-C', str(root), 'diff', '--cached', '--name-only', '-z', '--', name],
                             capture_output=True, check=True)
    if not changed.stdout:
        return True
    blob = subprocess.run([programs.path('git'), '-C', str(root), 'show', ':'+name], capture_output=True)
    sha = hashlib.sha256(blob.stdout).hexdigest() if blob.returncode == 0 else None
    return sha in expected


@contextmanager
def run_lock(root, *, required=True):
    state = Path(root) / 'state'
    state.mkdir(parents=True, exist_ok=True)
    with (state / 'run.lock').open('a') as stream:
        try:
            fcntl.flock(stream, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError as error:
            if required:
                raise ReconError('another recon run holds state/run.lock') from error
            yield False
            return
        try:
            yield True
        finally:
            fcntl.flock(stream, fcntl.LOCK_UN)


def checked_paths(root, paths):
    result = []
    for value in paths:
        path = Path(value)
        if path.is_absolute() or '..' in path.parts or not path.parts or path.parts[0] not in PROTECTED:
            raise ReconError(f'journal: unsafe file {value}')
        absolute = Path(root) / path
        if Path(root).resolve() not in absolute.resolve().parents:
            raise ReconError(f'journal: file escapes tree {value}')
        if absolute.is_symlink() or absolute.is_dir():
            raise ReconError(f'journal: expected regular file {value}')
        result.append(path.as_posix())
    return sorted(set(result))


def begin(root, paths):
    """Caller holds run_lock, starts from a clean protected tree, then commits itself."""
    path = Path(root) / 'state' / 'journal.json'
    if path.exists():
        raise ReconError('journal: unfinished step already exists')
    refuse_dirty(root)
    atomic_json(path, {'files': {name: content(Path(root)/name) for name in checked_paths(root, paths)}})


def write(root, name, data):
    """Record the expected content before replacing an owned file (None deletes)."""
    path = Path(root)/'state/journal.json'
    record = json.loads(path.read_text())
    if name not in record['files']:
        raise ReconError(f'journal: unowned file {name}')
    checked_paths(root, [name])
    before = record['files'][name]
    after = hashlib.sha256(data).hexdigest() if data is not None else None
    record.setdefault('pending', {})[name] = [before, after]
    atomic_json(path, record)
    if data is None:
        (Path(root)/name).unlink(missing_ok=True)
    else:
        atomic_bytes(Path(root)/name, data)
    record['files'][name] = after
    record['pending'].pop(name)
    atomic_json(path, record)


def ownership_path(root, name):
    return Path(root)/'state/generated'/(digest(name)+'.json')


def owned_hashes(root, name):
    record = ownership_path(root, name)
    if record.exists():
        value = json.loads(record.read_text())
        if value['name'] != name:
            raise ReconError('generated ownership name mismatch')
        return value['hashes']
    # Read old manifests for recovery; startup migrates and prunes them.
    legacy = Path(root)/'state/generated.json'
    owned = json.loads(legacy.read_text()) if legacy.exists() else {}
    return generated_hashes(owned[name]) if name in owned else []


def prepare_generated(root, name, data):
    """Check ownership before taking a database write lock; return durable publish."""
    checked_paths(root, [name])
    path = Path(root)/name
    sha = hashlib.sha256(data).hexdigest()
    current = content(path)
    if current != sha:
        proc = subprocess.run([programs.path('git'), '-C', str(root), 'status', '--porcelain=v1', '--', name], capture_output=True, check=True)
        if proc.stdout and current not in owned_hashes(root, name):
            raise ReconError(f'generated output has foreign content: {name}')
    if not staged_matches(root, name, [sha, current]):
        raise ReconError(f'generated output has foreign staged content: {name}')

    def publish():
        # A per-output record has bounded size, including both crash outcomes.
        record = ownership_path(root, name)
        atomic_json(record, {'name': name, 'hashes': [current, sha]})
        atomic_bytes(path, data)
        atomic_json(record, {'name': name, 'hashes': [sha]})
        print(f'to be committed: {name}', file=sys.stderr)
    return publish


def generated(root, name, data):
    """Publish reviewable output; only these exact bytes bypass the dirty guard."""
    prepare_generated(root, name, data)()


def generated_json(root, name, value):
    generated(root, name, dumps(value).encode())


def generated_hashes(value):
    return value if isinstance(value, list) else [value]


def committed(root):
    """Call only after the integrator has committed its step."""
    (Path(root) / 'state' / 'journal.json').unlink()


def recover(root):
    path = Path(root) / 'state' / 'journal.json'
    if not path.exists():
        return []
    try:
        record = json.loads(path.read_text())
        paths = record['files']
        if not isinstance(paths, dict) or not all(isinstance(v, str) for v in paths):
            raise ValueError('files must map paths to expected content hashes; legacy journal requires manual recovery')
    except (ValueError, KeyError) as error:
        raise ReconError(f'journal {path}: {error}') from error
    paths = checked_paths(root, paths)
    # Validate every file before restoring any, including an interrupted atomic write.
    for name in paths:
        expected = record.get('pending', {}).get(name, [record['files'][name]])
        if content(Path(root)/name) not in expected:
            raise ReconError(f'journal: content changed after step: {name}; refusing recovery')
        if not staged_matches(root, name, expected):
            raise ReconError(f'journal: staged content changed after step: {name}; refusing recovery')
    tracked = set()
    if paths:
        proc = subprocess.run([programs.path('git'), '-C', str(root), 'ls-tree', '-r', '--name-only', '-z', 'HEAD', '--', *paths], capture_output=True)
        if proc.returncode:
            raise ReconError('journal: cannot read HEAD: ' + proc.stderr.decode(errors='replace'))
        tracked = {os.fsdecode(name) for name in proc.stdout.split(b'\0') if name}
    for name in paths:
        if name in tracked:
            git(root, 'restore', '--source=HEAD', '--staged', '--worktree', '--', name)
        else:
            git(root, 'rm', '--cached', '--ignore-unmatch', '--', name)
            (Path(root) / name).unlink(missing_ok=True)
    path.unlink()
    return paths


def staged_contents(root):
    """Hash changed index blobs with two Git calls, regardless of file count."""
    proc = subprocess.run([programs.path('git'), '-C', str(root), 'diff', '--cached', '--raw', '-z',
                           '--no-abbrev', '--no-renames', '--', *PROTECTED], capture_output=True, check=True)
    entries = iter(proc.stdout.split(b'\0'))
    objects = {}
    for entry in entries:
        if not entry:
            continue
        fields = entry.split()
        name = os.fsdecode(next(entries))
        # Unmerged paths and non-regular staged files never bypass protection.
        if len(fields) != 5 or fields[4] == b'U' or fields[1] not in (b'100644', b'100755', b'000000'):
            objects[name] = False
        else:
            objects[name] = fields[3].decode() if fields[1] != b'000000' else None
    ids = sorted({v for v in objects.values() if v})
    hashes = {}
    if ids:
        blobs = subprocess.run([programs.path('git'), '-C', str(root), 'cat-file', '--batch'],
                               input=('\n'.join(ids)+'\n').encode(), capture_output=True, check=True).stdout
        cursor = 0
        for oid in ids:
            end = blobs.index(b'\n', cursor)
            header = blobs[cursor:end].split()
            if len(header) != 3 or header[1] != b'blob':
                raise ReconError('journal: invalid staged blob')
            size = int(header[2]); cursor = end+1
            hashes[oid] = hashlib.sha256(blobs[cursor:cursor+size]).hexdigest()
            cursor += size+1
    return {name: hashes[value] if value else value for name,value in objects.items()}


def refuse_dirty(root):
    # -z avoids quoting ambiguities, including paths containing whitespace or newlines.
    proc = subprocess.run([programs.path('git'), '-C', str(root), 'status', '--porcelain=v1', '-z', '--untracked-files=all',
                           '--', *PROTECTED], capture_output=True)
    if proc.returncode:
        raise ReconError('journal: root must be a git repository: ' + proc.stderr.decode(errors='replace'))
    staged = staged_contents(root)
    manifest = Path(root)/'state/generated.json'
    if manifest.exists():
        for name, hashes in json.loads(manifest.read_text()).items():
            checked_paths(root, [name])
            record = ownership_path(root, name)
            if not record.exists():
                atomic_json(record, {'name': name, 'hashes': generated_hashes(hashes)})
        manifest.unlink()
    names = []
    dirty = set()
    parts = iter(proc.stdout.split(b'\0'))
    for part in parts:
        if not part:
            continue
        status, name = part[:2], os.fsdecode(part[3:])
        dirty.add(name)
        if b'R' in status or b'C' in status:
            next(parts, None)
            names.append(os.fsdecode(part))
        else:
            expected = owned_hashes(root, name)
            if expected and content(Path(root)/name) in expected and (name not in staged or staged[name] in expected):
                print(f'to be committed: {name}', file=sys.stderr)
            else:
                names.append(os.fsdecode(part))
    if names:
        raise ReconError('uncommitted protected files; refusing to discard foreign work:\n' + '\n'.join(names))
    # Once committed, ownership is unnecessary. Avoid retaining receipt history here.
    for record in (Path(root)/'state/generated').glob('*.json'):
        if json.loads(record.read_text())['name'] not in dirty:
            record.unlink()
