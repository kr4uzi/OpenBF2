"""Compare a bounded wave against one immutable production snapshot."""
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from concurrent.futures.process import BrokenProcessPool
from contextlib import contextmanager
from copy import copy, deepcopy
from dataclasses import dataclass, field
from multiprocessing import get_context
from types import SimpleNamespace

from match import ELF
from . import auto_owners as owners
from .config import ReconError
from .util import file_hash


def _start(data):
    from .auto_owner_measurement import Measurement
    global _measurement
    _measurement = Measurement(ELF(data))


def _evaluate(owner, rows, scope):
    return owners._assess(_measurement.program, owner, rows, scope, measurement=_measurement)


class Judges:
    """One lazy pool per supervisor. Workers keep only fixed-image analysis between waves."""

    def __init__(self):
        self._pool = self._image = self._width = None

    def close(self):
        pool = self._pool
        self._pool = self._image = self._width = None
        if pool is not None:
            pool.shutdown(wait=True, cancel_futures=True)

    @contextmanager
    def wave(self, image, width):
        # The coordinator requests one wave at a time. Individual compilations
        # can submit checks concurrently, always for the same immutable bytes.
        data = bytes(image.data)
        if self._image != data or self._width != width:
            self.close()
            self._pool = ProcessPoolExecutor(width, mp_context=get_context('spawn'), initializer=_start,
                                             initargs=(data,))
            self._image, self._width = data, width
        try:
            yield self._pool
        except BaseException:
            self.close()
            raise


@dataclass
class Trial:
    detail: dict = field(default_factory=dict)
    outcome: tuple | None = None
    retained: tuple | None = None
    error: Exception | None = None

    def defer(self, files, best):
        self.retained = files, best

    def consume(self, config, owner, detail):
        detail.update(self.detail)
        if self.retained:
            detail['retained'] = owners._retain(config, owner, *self.retained)
        if self.error:
            raise self.error
        return self.outcome


def _evaluator(judges):
    """Share only regressing comparisons within one owner's bounded attempt."""
    rejected = {}

    def evaluate(owner, rows, units):
        frozen = SimpleNamespace(key=owner.key, items=owner.items, rows=owner.rows,
                                 plan=dict(destructor_family=bool(owner.plan.get('destructor_family'))))
        scope = set(units)
        # Different edit sequences can emit the same object. compile_tree
        # checked every fresh build, including the runtime and dependencies.
        # Recheck the actual files before skipping a second judge submission.
        key = frozenset(scope), frozenset((k, row['sha256']) for k, row in rows.items())
        prior = rejected.get(key)
        if prior and prior[0] == frozen:
            for name, row in rows.items():
                owners.require(file_hash(row['object']) == row['sha256'], 'changed trial object '+name)
            return deepcopy(prior[1])

        result = judges.submit(_evaluate, frozen, rows, scope).result()
        if result is not None:
            detail, _, passed = result
            if not passed and detail['state'] == 'incomplete' and detail['regressions'] and 'partial' not in detail:
                rejected[key] = deepcopy((frozen, result))
        return result

    return evaluate


def screen(config, image, batch, live, desc, profile, scope, limit, publish):
    """Share the existing SSH channels. Spawn only for CPU work, with no coordinator state."""
    def compare(owner):
        view = copy(config)
        view.compile_workers = 1
        view.evaluate_owner = _evaluator(judges)
        trial = Trial()
        view.defer_retained_owner = trial.defer
        try:
            owner.verify()
            trial.outcome = owners.attempt(view, image, owner, live, desc, profile, scope, limit, trial.detail,
                                           retain=publish, allow_partial=True)
        except owners.ERRORS as error:
            trial.error = error
        return owner.key, trial

    shared = getattr(config, 'owner_judges', None)
    pool = shared or Judges()
    # Keep the capacity stable even if the last wave has fewer candidates.
    width = min(4, config.compile_workers) if shared else len(batch)
    try:
        with pool.wave(image, width) as judges, ThreadPoolExecutor(len(batch)) as compilers:
            return dict(compilers.map(compare, batch))
    except BrokenProcessPool as error:
        raise ReconError('owner: parallel comparison process failed') from error
    finally:
        if shared is None:
            pool.close()
