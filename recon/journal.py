"""Explicit file ownership during an integration step; no blanket resets."""
from contextlib import contextmanager
import fcntl
import json
import os
import subprocess
from pathlib import Path
from .config import ReconError
from .reference import git
from .util import atomic_json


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
        if path.is_absolute() or '..' in path.parts or not path.parts or path.parts[0] not in ('src', 'third_party', 'targets'):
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
    atomic_json(path, {'files': checked_paths(root, paths)})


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
        if not isinstance(paths, list) or not all(isinstance(v, str) for v in paths):
            raise ValueError('files must be a list of strings')
    except (ValueError, KeyError) as error:
        raise ReconError(f'journal {path}: {error}') from error
    paths = checked_paths(root, paths)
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
                           '--', 'src', 'third_party', 'targets'], capture_output=True)
    if proc.returncode:
        raise ReconError('journal: root must be a git repository: ' + proc.stderr.decode(errors='replace'))
    if proc.stdout:
        names = [part.decode(errors='backslashreplace') for part in proc.stdout.split(b'\0') if part]
        raise ReconError('uncommitted protected files; refusing to discard foreign work:\n' + '\n'.join(names))
