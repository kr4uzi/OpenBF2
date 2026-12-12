"""Explicit file ownership during an integration step; no blanket resets."""
from contextlib import contextmanager
import fcntl
import json
import os
import subprocess
import sys
import hashlib
from pathlib import Path
from .config import ReconError
from .reference import git
from .util import atomic_json, atomic_bytes, dumps, file_hash


PROTECTED = ('src', 'third_party', 'targets', 'results', 'toolchains')


def content(path):
    return file_hash(path) if path.is_file() and not path.is_symlink() else None


def staged_matches(root, name, expected):
    changed = subprocess.run(['git', '-C', str(root), 'diff', '--cached', '--name-only', '-z', '--', name],
                             capture_output=True, check=True)
    if not changed.stdout:
        return True
    blob = subprocess.run(['git', '-C', str(root), 'show', ':'+name], capture_output=True)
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


def generated(root, name, data):
    """Publish reviewable output; only these exact bytes bypass the dirty guard."""
    checked_paths(root, [name])
    path = Path(root)/name
    manifest = Path(root)/'state/generated.json'
    owned = json.loads(manifest.read_text()) if manifest.exists() else {}
    sha = hashlib.sha256(data).hexdigest()
    current = content(path)
    if current != sha:
        proc = subprocess.run(['git', '-C', str(root), 'status', '--porcelain=v1', '--', name], capture_output=True, check=True)
        if proc.stdout and (name not in owned or current not in generated_hashes(owned[name])):
            raise ReconError(f'generated output has foreign content: {name}')
    if not staged_matches(root, name, [sha, current]):
        raise ReconError(f'generated output has foreign staged content: {name}')
    owned[name] = [current, sha]
    atomic_json(manifest, owned)
    atomic_bytes(path, data)
    owned[name] = sha
    atomic_json(manifest, owned)
    print(f'to be committed: {name}', file=sys.stderr)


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
        proc = subprocess.run(['git', '-C', str(root), 'ls-tree', '-r', '--name-only', '-z', 'HEAD', '--', *paths], capture_output=True)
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


def refuse_dirty(root):
    # -z avoids quoting ambiguities, including paths containing whitespace or newlines.
    proc = subprocess.run(['git', '-C', str(root), 'status', '--porcelain=v1', '-z', '--untracked-files=all',
                           '--', *PROTECTED], capture_output=True)
    if proc.returncode:
        raise ReconError('journal: root must be a git repository: ' + proc.stderr.decode(errors='replace'))
    manifest = Path(root)/'state/generated.json'
    owned = json.loads(manifest.read_text()) if manifest.exists() else {}
    names = []
    parts = iter(proc.stdout.split(b'\0'))
    for part in parts:
        if not part:
            continue
        status, name = part[:2], os.fsdecode(part[3:])
        if b'R' in status or b'C' in status:
            next(parts, None)
            names.append(os.fsdecode(part))
        elif (name in owned and content(Path(root)/name) in generated_hashes(owned[name])
              and staged_matches(root, name, generated_hashes(owned[name]))):
            print(f'to be committed: {name}', file=sys.stderr)
        else:
            names.append(os.fsdecode(part))
    if names:
        raise ReconError('uncommitted protected files; refusing to discard foreign work:\n' + '\n'.join(names))
