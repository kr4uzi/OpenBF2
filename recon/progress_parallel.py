"""The production measurement with its units judged in parallel, here and on judge hosts.

match.all.measure() reads the objects of a build manifest, finds the appended symbols and the runtime
provider, judges every unit one after the other and then checks them jointly. With run.measure_workers above
1, local judge processes judge the units before that, the biggest first; with a judge_hosts table in
recon.local.toml the judge hosts take part as for the corpus (recon/judge_hosts.py), with the same rules for
hosts which fail and for the audit. Each unit is judged with the same code and inputs as in the serial
measurement: the original, the object, the appended symbols and the runtime provider of the measurement
(recon/unit_results.py, match/plain.py). The results enter the tables of the measurement, and measure() then
runs as before and finds them there. A unit without such a result is judged by measure() itself. With
run.measure_workers = 1 the measurement is serial in this process as before and uses no host.
"""
from concurrent.futures import ProcessPoolExecutor
from contextlib import contextmanager
from functools import partial
from hashlib import sha256
import multiprocessing
import os
from pathlib import Path
import sys

from match import all as judge, plain

from . import build, unit_results
from .util import digest, file_hash

# The rule of the stamp of a unit, from which the audit of a host's result is chosen.
STAMP = 1


def default_workers():
    """Bounded to leave the computer responsive, as the corpus judge processes."""
    return max(1, min(5, (os.cpu_count() or 2)-2))


def workers(config):
    """run.measure_workers. A configuration without tables (as in tests) measures serially."""
    data = getattr(config, 'data', None)
    if not isinstance(data, dict):
        return 1
    return data.get('run', {}).get('measure_workers', default_workers())


def measure(config, original, image, rows, directory):
    """match.all.measure of the manifest rows, with the units judged in parallel when configured."""
    width = workers(config)
    if width <= 1:
        return judge.measure(image, rows, manifest_directory=directory)
    paths = {int(row['unit'].split(':')[1]): Path(directory)/row['object'] for row in rows if row.get('object')}
    return judge.measure(image, rows, manifest_directory=directory,
                         prepare=partial(prepare, config, original, paths, width))


def requests(measurement, units, context, runtime, paths):
    """(path, unit request, stamp) of every unit, as unit_results takes them."""
    program = sha256(measurement.program.data).hexdigest()
    appended = sorted([table, index] for table, index in context)
    provider = None
    if runtime is not None:
        provider = dict(record=runtime[0], sha256=sha256(runtime[1].data).hexdigest(), size=len(runtime[1].data),
                        path=str(paths[runtime[0]]))
    pins = [STAMP, build.judge_hash(), file_hash(unit_results.__file__), program]
    items = []
    for index, kind, obj in units:
        request = dict(task='unit', program=program, sha256=sha256(obj.data).hexdigest(), record=index, kind=kind,
                       appended=appended, runtime=None if kind == 'library' else provider)
        stamp = digest([pins, {k: v for k, v in request.items() if k != 'runtime'},
                        provider and {k: v for k, v in provider.items() if k != 'path'}])
        items.append((str(paths[index]), request, stamp))
    return items


def prepare(config, original, paths, width, measurement, units, context, runtime):
    """The hook of match.all.measure: judge every unit elsewhere and give the results to the measurement."""
    if not units:
        return
    items = requests(measurement, units, context, runtime, paths)
    program = measurement.program

    def check(item, value):
        if value is not None:
            plain.check(program, value, item[1]['sha256'], witness=item[1]['kind'] != 'library')

    with judges(config, original, width, check) as pool:
        results = pool.map(unit_results.judge_item, items)
    for (index, kind, obj), item, value in zip(units, items, results):
        if value is None:
            continue
        try:
            check(item, value)
        except ValueError:
            # No plain result of its object, from a local process (the dispatcher refuses such a result of a
            # host): the measurement judges that unit itself, as one whose judging failed elsewhere.
            continue
        if kind == 'library':
            plain.bind_other(measurement, obj, index, context, value)
        else:
            plain.bind_source(measurement, obj, index, context, runtime, value)


class _Local:
    """The local judge processes alone: every unit, the biggest first."""

    def __init__(self, pool):
        self.pool = pool

    def map(self, function, items):
        order = sorted(range(len(items)), key=lambda n: -os.stat(items[n][0]).st_size)
        futures = {n: self.pool.submit(function, items[n]) for n in order}
        return [futures[n].result() for n in range(len(items))]


def _stop(pool):
    """End the local judge processes. Once every unit has its result, a copy of a unit which a host held long
    is of no use any more and is not waited for."""
    from .judge_hosts import stop_pool
    stop_pool(pool)


@contextmanager
def judges(config, original, width, check):
    """width local judge processes, and with configured judge hosts a dispatcher which also uses the hosts."""
    from . import judge_hosts
    pool = ProcessPoolExecutor(width, mp_context=multiprocessing.get_context('spawn'),
                               initializer=unit_results.load, initargs=(str(original),))
    try:
        if judge_hosts.settings(config) is None:
            yield _Local(pool)
            return
        with judge_hosts.Dispatcher(config, original, pool, width, None, check, sys.stderr) as dispatcher:
            try:
                yield dispatcher
            finally:
                # A copy still running ends now, so that the dispatcher need not wait for its thread.
                _stop(pool)
    finally:
        _stop(pool)
