"""Schedule disjoint groups of an automatic build with the calibrated builder."""
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
from hashlib import sha256
import json
from pathlib import Path
import tempfile
import threading

from match import ELF
from . import build
from .config import ReconError
from .util import atomic_json, file_hash


def compile_units(config, name, *, units, description, manifest, cache):
    """Use a private cache, or the ordinary installed cache under the coordinator lock."""
    host = getattr(config, 'kit_config', config)
    width = getattr(host, 'compile_workers', 1)
    if not units:
        raise ReconError('automatic build requires an explicit unit list')
    keys = sorted(set(units), key=lambda k: tuple(map(int, k.split(':'))))
    with ExitStack() as stack:
        # A runtime provider can occur in more than one isolated queue.
        locks = getattr(host, 'build_locks', None)
        if cache is not None and locks is not None and not Path(cache).is_relative_to(Path(manifest).parent):
            for key in keys:
                stack.enter_context(locks.setdefault((name, key), threading.Lock()))
        if width < 2 or len(keys) == 1:
            return build.build(config, name, units=units, description=description, manifest=manifest, cache=cache)
        before = file_hash(description)
        count = min(len(keys), width)
        parent = Path(stack.enter_context(tempfile.TemporaryDirectory(dir=Path(manifest).parent)))
        identities, lock = {}, threading.Lock()

        def identity(view, kit):
            with lock:
                if kit not in identities:
                    identities[kit] = build.kit_identity(view, kit)
                return identities[kit]

        # Distribute populated records first. Empty file records still have
        # their ordinary manifest rows, with defaults selected by the builder.
        order = keys
        if cache is None:
            records = build.validate_description(json.loads(Path(description).read_bytes()))['units']
            order = sorted(keys, key=lambda k: records[k]['kind'] == 'source' and not records[k]['source'])

        def compile_group(index):
            return build.build(config, name, units=order[index::count], description=description,
                               manifest=parent/f'{index}.json', cache=cache, identity_fn=identity)

        with ThreadPoolExecutor(max_workers=count) as pool:
            groups = list(pool.map(compile_group, range(count)))
        rows = [row for group in groups for row in group['units']]
        by_key = {row['unit']: row for row in rows}
        if (len(rows) != len(keys) or by_key.keys() != set(keys) or before != file_hash(description)
                or len({(group['version'], group['program_sha256']) for group in groups}) != 1):
            raise ReconError('inconsistent automatic build inputs or units')
        result = dict(groups[0], units=[by_key[key] for key in keys])
        atomic_json(manifest, result)
        return result


def installed(config, name, *, unchanged):
    """Refresh all installed objects with the ordinary cache keys and dependency scans.

    Build in disjoint groups under the coordinator lock. Only publish the
    ordered manifest once every group has finished on the same inputs.
    """
    path = build.description_path(config, name)
    original = path.read_bytes()
    image = ELF.read(config.original(name))
    program_hash = sha256(image.data).hexdigest()
    description = build.refresh(image, json.loads(original))
    keys = [build.record_key(s) for s in image.symtab if s.kind == 4]
    if not keys or len(set(keys)) != len(keys):
        raise ReconError('missing or duplicate installed file records')
    if not unchanged():
        raise ReconError('production inputs changed before dashboard build')
    work = config.root/'cache/work'
    work.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=work, prefix='dashboard-') as tmp:
        staged = Path(tmp)/'build.json'
        atomic_json(staged, description)
        result = compile_units(config, name, units=keys, description=staged,
                               manifest=Path(tmp)/'manifest.json', cache=None)
    if (result['program_sha256'] != program_hash or file_hash(config.original(name)) != program_hash
            or path.read_bytes() != original or not unchanged()):
        raise ReconError('production inputs changed during dashboard build')
    atomic_json(config.root/'cache/build'/name/'manifest.json', result)
    return result
