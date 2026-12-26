"""Reopen the original committed header inputs of one isolated console proposal."""
from hashlib import sha256
from pathlib import Path
import re
from types import SimpleNamespace

from . import auto, auto_headers, build, type_inventory


def repository(config):
    """Use the verified checkout for isolated trees that carry its configuration."""
    origin = getattr(config, 'kit_config', config)
    try:
        with type_inventory._git(origin, 'rev-parse', '--show-toplevel') as git:
            root = git.stdout.read(4096).decode().strip()
    except (ValueError, OSError):
        raise ValueError('console header input repository unavailable') from None
    if not root or Path(root).resolve() != origin.root:
        raise ValueError('wrong console header input repository')
    return origin


def _last(origin, names, revision=None):
    """A commit touching these headers, independent of unrelated changes."""
    paths = sorted(names)
    if not paths or len(paths) > 256 or any(not auto_headers._PATH.fullmatch(p) for p in paths):
        raise ValueError('invalid console header inputs')
    selection = [revision] if revision else []
    with type_inventory._git(origin, 'log', '-1', '--first-parent', '--format=%H', *selection, '--', *paths) as git:
        value = git.stdout.read(128).decode().strip()
    if not re.fullmatch('[a-f0-9]{40}(?:[a-f0-9]{24})?', value):
        raise ValueError('missing committed console header inputs')
    return value


def restore(origin, pin):
    """Verify local ancestry, the Git object IDs and each enrolled preimage digest."""
    if (not isinstance(pin, dict) or set(pin) != {'revision', 'files'} or not isinstance(pin['files'], dict)
            or not isinstance(pin['revision'], str)
            or not re.fullmatch('[a-f0-9]{40}(?:[a-f0-9]{24})?', pin['revision'])):
        raise ValueError('invalid console header receipt')
    revision = pin['revision']
    try:
        with type_inventory._git(origin, 'merge-base', '--is-ancestor', revision, 'HEAD'):
            pass
    except (ValueError, OSError):
        raise ValueError('missing console header ancestry') from None
    if _last(origin, pin['files'], revision) != revision:
        raise ValueError('wrong console header revision')
    snapshot = SimpleNamespace(root=origin.root, data=dict(reference=dict(commit=revision)))
    _, data = type_inventory.headers(snapshot, prefix='src')
    result = {}
    for path, expected in pin['files'].items():
        name = path[4:]
        if name not in data or sha256(data[name]).hexdigest() != expected:
            raise ValueError('different committed console header '+path)
        result[name] = data[name]
    return result


def inputs(config, origin, folder, live):
    """Private replay uses the preimages, never a possibly half-installed header."""
    path = build.tree_path(folder, 'plan.json')
    if path.resolve() != path:
        raise ValueError('linked console header enrollment')
    if path.exists():
        plan = auto.read(path)
        if not plan.get('console_interval'):
            raise ValueError('already enrolled console owner')
        pin = plan.get('console_headers')
        return restore(origin, pin), pin
    available = {}
    for name, expected in live.items():
        if name.startswith('src/') and name.endswith('.h'):
            data = build.tree_path(config.root, name).read_bytes()
            if sha256(data).hexdigest() != expected:
                raise ValueError('changed shared header '+name)
            available[name[4:]] = data
    return available, None


def freeze(origin, prior, available, files):
    hashes = {p: sha256(available[p[4:]]).hexdigest() for p in files}
    if prior is not None:
        if prior['files'] != hashes:
            raise ValueError('changed console header closure')
        return prior
    pin = dict(revision=_last(origin, hashes), files=hashes)
    restore(origin, pin)
    return pin
