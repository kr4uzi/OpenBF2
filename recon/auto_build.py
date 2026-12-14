"""Schedule disjoint groups of a private automatic build with the calibrated builder."""
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
from pathlib import Path
import tempfile
import threading

from . import build
from .config import ReconError
from .util import atomic_json, file_hash


def compile_units(config, name, *, units, description, manifest, cache):
    """Each call owns its staging tree. Only the comparison cache may be shared."""
    host = config.kit_config
    width = getattr(host, 'compile_workers', 1)
    if not units:
        raise ReconError('automatic build requires an explicit unit list')
    keys = sorted(set(units), key=lambda k: tuple(map(int, k.split(':'))))
    with ExitStack() as stack:
        # A runtime provider can occur in more than one isolated queue.
        locks = getattr(host, 'build_locks', None)
        if locks is not None and not Path(cache).is_relative_to(Path(manifest).parent):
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

        def compile_group(index):
            return build.build(config, name, units=keys[index::count], description=description,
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
