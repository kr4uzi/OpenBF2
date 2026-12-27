from contextlib import contextmanager
from contextvars import ContextVar
import hashlib
import json
import os
from pathlib import Path
import tempfile


_staging = ContextVar('atomic_staging', default=None)


@contextmanager
def staged_writes(directory, paths):
    """Keep interrupted temporary writes out of the selected checkout paths."""
    token = _staging.set((directory, paths))
    try:
        yield
    finally:
        _staging.reset(token)


def dumps(value):
    return json.dumps(value, sort_keys=True, indent=2, ensure_ascii=True) + '\n'


def digest(value):
    return hashlib.sha256(dumps(value).encode()).hexdigest()


def file_hash(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def atomic_json(path, value):
    atomic_bytes(path, dumps(value).encode())


def atomic_bytes(path, value):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    staging = _staging.get()
    folder = staging[0] if staging and any(path.is_relative_to(p) for p in staging[1]) else path.parent
    fd, temporary = tempfile.mkstemp(dir=folder, prefix='.' + path.name)
    try:
        with os.fdopen(fd, 'wb') as stream:
            stream.write(value)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
        directory = os.open(path.parent, os.O_RDONLY)
        try:
            os.fsync(directory)
        finally:
            os.close(directory)
    finally:
        if os.path.exists(temporary):
            os.unlink(temporary)
