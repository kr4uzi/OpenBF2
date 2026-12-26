"""Small production bodies as read-only prompt examples for the same original."""
from functools import lru_cache
from hashlib import sha256
import re
from threading import Lock
from types import SimpleNamespace

from match import ELF, Unusable
from . import (assessment, auto_attribution_origins as origins, auto_class_examples, auto_plan,
               auto_published, auto_serialization, build, comparison, headers)
from .config import ReconError
from .util import digest, file_hash


_MAPPING = 'targets/'+auto_plan.PROGRAM+'/build.json'
_LOCK = Lock()
_ERRORS = (OSError, ValueError, LookupError, TypeError, AttributeError, RuntimeError, ReconError, Unusable)


@lru_cache(maxsize=1024)
def _pin(path, stamp):
    """Reuse the digest of unchanged large archives and the pinned image."""
    return file_hash(path)


def _identity(path):
    stat = path.stat()
    return _pin(path, (stat.st_dev, stat.st_ino, stat.st_size, stat.st_mtime_ns, stat.st_ctime_ns))


def _snapshot(root, original):
    if (root/'state/journal.json').exists():
        raise ValueError('pending integration')
    receipts = {}
    for folder in ('results/headers', 'results/functions'):
        for path in (root/folder).glob('*.json'):
            name = folder+'/'+path.name
            receipts[name] = _identity(headers._path(root, name))
    return digest([_identity(original), build.judge_hash(), file_hash(assessment.__file__),
                   file_hash(comparison.__file__), file_hash(headers._path(root, _MAPPING)),
                   comparison.source_inputs(root), receipts])


@lru_cache(maxsize=1)
def _collect(root, original, program_sha256, snapshot):
    config = SimpleNamespace(root=root, original=lambda _: original)
    profile = dict(program=auto_plan.PROGRAM, program_sha256=program_sha256, judge_sha256=build.judge_hash())
    installed = auto_published._installed(config, profile)
    if not installed:
        return ()
    # The current content-addressed joint receipt supplies the compiler identity.
    # No private plan, uncommitted worker output or discovery hint participates.
    desc, live, receipt = installed
    first = receipt['units'][0]
    profile.update(identity=first['toolchain'], spec=first['options'])
    exact = auto_published._symbols(root, profile, desc, live, receipt)
    image = ELF.read(original)
    if sha256(image.data).hexdigest() != program_sha256:
        return ()
    sources = {}
    result = []
    for sid, owner in sorted(exact.items()):
        table, index = map(int, sid.split(':'))
        sym = image.tables[table][index]
        if build.record_key(sym) != sid or sym.kind != 2 or not sym.section or not sym.size:
            continue
        path = desc['units'][owner]['source']
        if path not in sources:
            data = headers._path(root, path).read_bytes()
            if sha256(data).hexdigest() != live[path]:
                return ()
            sources[path] = data
        try:
            body = auto_class_examples._example(origins._body(sources[path], sid))
        except _ERRORS:
            continue
        if body:
            name = sym.name if re.fullmatch(r'_Z[A-Za-z0-9_.$]{1,2048}', sym.name) else ''
            result.append((sid, name, path, body))
    if _snapshot(root, original) != snapshot:
        raise ValueError('production changed during example collection')
    return tuple(result)


def candidates(config, program_sha256):
    """Only slots with binding and function facts in a current production replay."""
    if program_sha256 != auto_serialization.PROGRAM_SHA:
        return ()
    try:
        root = config.root
        original = config.original(auto_plan.PROGRAM)
        # Multiple workers can request the same large corpus in one dispatch.
        with _LOCK:
            return _collect(root, original, program_sha256, _snapshot(root, original))
    except _ERRORS:
        return ()
