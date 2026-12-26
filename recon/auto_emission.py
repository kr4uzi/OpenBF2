"""Optional, bounded local trials of source ordering and register choices.

The legacy compiler can generate different code for an unchanged body after another definition changes.
File repairs need a newly exact marked function, preserved earlier evidence and normal queue acceptance.
An isolated position probe defers rewriting the same body on unchanged compiler inputs, but earns no match or production credit.
"""
from dataclasses import dataclass
import time
from functools import lru_cache
from hashlib import sha256
from pathlib import Path

from match import Unusable

from . import auto, auto_data, auto_plan, auto_repair, auto_source_quality, build, calibration, comparison, emission
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest


KIND = 'emission'
HELD = 'body matched in a position probe, check earlier definitions'
_NEAR = 50                                               # a body that agrees less is not worth the builds of a look
_MAX_BYTES = 1024*1024
_TEXTS = ({}, dict(order=False), dict(words=False))      # both changes, then each of them alone
_ERRORS = (ReconError, Unusable, OSError, ValueError)


@dataclass
class Budget:
    # Shared across the local phase and every reselection before paid dispatch.
    repairs: int = 8
    probes: int = 1
    rebuilds: int = 2
    replacements: int = 3


def _budget(policy, limit):
    """Use one allowance even if discovery expands its catalog and replaces the policy."""
    config = getattr(policy, 'config', None)
    run = getattr(config, 'attribution_run', None)
    number = getattr(config, 'attribution_pass', None)
    previous = getattr(config, '_emission_window', None)
    if run and number and previous and previous[:2] == (run, number):
        return previous[2]
    budget = Budget(repairs=min(limit, 8), probes=int(limit > 0), replacements=min(3, limit))
    if run and number:
        config._emission_window = (run, number, budget)
    return budget


def enabled(view, step):
    """The configuration accepts this table in the local file only."""
    return getattr(view, 'data', {}).get(KIND, {}).get(step) is True


def _sha(data):
    return sha256(data).hexdigest()


@lru_cache(maxsize=1)
def _program(image):
    return emission.Program(image)


def _idle(q):
    """Only a checked production queue without saved or interrupted work takes part."""
    from . import auto_schedule
    return bool(q.state.get('snapshot') and not q.interrupted and not q.replay and q.policy.scope is not None
                and q.plan['profile'].get('program') == auto_plan.PROGRAM and not q.plan.get('destructor_family')
                and not auto_schedule.compiler_only(q.plan) and not getattr(q.view, 'publication_pilot', False)
                and not auto.paused(q.view))


def _file(q, key):
    """(path, text, functions) of a registered file that was measured as it is now, or None."""
    plan, policy, path = q.plan, q.policy, q.plan['units'][key]
    items = [i for i in plan['pilot']+plan['remainder'] if i['unit'] == key]
    if (not items or not path.endswith('.cpp') or plan.get('experiments') or policy.scope.get(key) != path
            or key in policy.partial or key in policy.mapped or path in policy.live
            or any(i['symbol'] in policy.covered for i in items)
            or policy.owners is not None and key not in policy.owners):
        return
    try:
        file = build.tree_path(q.root/'current', path)
        if file.resolve() != file or file.stat().st_size > _MAX_BYTES:
            return
        data, pin = file.read_bytes(), q.state['files'][path]
        if _sha(data) == pin and all(q.rows[i['symbol']]['source_sha256'] == pin for i in items):
            return path, data.decode(), items
    except _ERRORS:
        return


def _unchanged(q):
    if (q.root != auto_plan.folder(q.view) or auto.read(q.root/'run.json') != q.state
            or auto.read(q.root/'plan.json') != q.plan or auto.read(q.root/'baseline.json') != q.base
            or comparison.source_inputs(q.root/'current') != q.state['files']
            or auto.latest(q.root, q.base, q.state) != q.rows):
        raise ReconError('changed emission checkpoint')


# -- the order and the inline functions of the original -----------------------------------------------------------
def _object(q, image, key, items, budget=None):
    """The compiled file that the rows describe, or None.

    When a refused trial of a header alone has replaced it, the file is measured again as it is.
    """
    sid = items[0]['symbol']
    try:
        return auto_data._cached(q.view.root, key, q.rows[sid])
    except auto_data.MissingReceipt:
        from . import auto_receipts
        return auto_receipts.restore(q, image, key, items, budget)
    except _ERRORS:
        return


def _texts(q, image, key, obj, text, items):
    """The changed texts of a file that were not tried with these inputs, best first."""
    functions = [emission.Compiled(name, d.binding, d.section, d.value)
                 for name, definitions in obj.functions.items() for d in definitions]
    found = dict.fromkeys(emission.change(text, functions, _program(image), **options).text for options in _TEXTS)
    found.pop(text, None)
    pins = [KIND, q.plan['profile'], q.plan['description'], key, q.rows[items[0]['symbol']]['dependencies']]
    slots = q.plan['description']['units'][items[0]['unit']].get('bodies', {})
    expected = {i['symbol'] for i in items
                if slots.get(i['symbol']) == 'slot_'+i['symbol'].replace(':', '_')}
    if not found or len(expected) != len(items) or not expected <= {i.slot for i in emission.read(text)}:
        return
    for changed in found:
        data = changed.encode()
        stamp = digest([*pins, _sha(data)])
        if stamp not in q.state.get('type_trials', {}) and emission.same(text, changed):
            auto_source_quality.marked(data)
            yield stamp, data


def _trial(q, image, key, path, items, stamp, data):
    """Measure a changed file. Only new evidence sends it to the ordinary acceptance, which measures it again."""
    _unchanged(q)
    trial = dict(kind=KIND, type='file', headers=[], owners=[key], status='rejected')
    try:
        after = auto_plan.measure(q.view, q.plan, image, q.root/'current', items, assisted=True,
                                  replacements={path: data})
    except (comparison.CompileError, Unusable) as error:
        trial['reason'] = str(error)[:1024]
    else:
        gained = [i for i in items if after[i['symbol']]['state'] == 'exact'
                  and q.rows[i['symbol']]['state'] != 'exact']
        if gained:
            if auto.paused(q.view):
                return
            _unchanged(q)
            item = gained[0]
            unit = auto.Candidate(q.view, q.plan, item, q.rows[item['symbol']])
            trial = auto_repair._check_edits(q.view, q.plan, image, q.state, q.rows, stamp, item,
                                             dict(kind=KIND, type='file', changes={},
                                                  symbols=sorted(i['symbol'] for i in gained)), unit, {path: data})
        else:
            trial['reason'] = 'no newly exact function'
    if trial['status'] != 'accepted':
        _unchanged(q)
        trial['symbol'] = key                            # it tells nothing about any one function
        q.state.setdefault('type_trials', {})[stamp] = trial
        atomic_json(q.root/'run.json', q.state)
    q.refresh()
    return trial


def _repair(q, image, key, budget):
    """Try the next change of one file. None when nothing is left to try.

    A file that the matcher could not bind at all has a retry of its own, which expects an untouched queue.
    """
    if not budget.repairs or auto.paused(q.view):
        return
    file = _file(q, key)
    if not file or not any(q.rows[i['symbol']]['state'] == 'different' for i in file[2]):
        return
    path, text, items = file
    obj = _object(q, image, key, items, budget)
    try:
        entry = next(_texts(q, image, key, obj, text, items), None) if obj else None
    except _ERRORS:
        return
    if entry and not auto.paused(q.view):                # the object may just have been built again
        budget.repairs -= 1
        result = _trial(q, image, key, path, items, *entry)
        if result is None:
            return
        trial = dict(unit=key, **result)
        log('Emission', key, trial['status'], trial.get('reason', ''), flush=True)
        return trial


# -- bodies that are right behind other code --------------------------------------------------------------------------
def _stamps(q, symbols):
    """What a measurement of these functions depends on."""
    settings = digest(['positions-v1', q.plan['profile'], q.plan['description'], q.plan['units']])
    return {sid: digest([settings, sid, q.rows[sid]['source_sha256'], q.rows[sid]['dependencies']]) for sid in symbols}


def _eligible(q):
    return (enabled(q.view, 'positions') and q.policy.scope is not None
            and not q.plan.get('experiments') and not getattr(q.view, 'publication_pilot', False))


def positions(q):
    """Advisory matches for the current inputs, independent of restarts and elapsed time."""
    if not _eligible(q):
        return {}
    saved = q.state.get('positions', {})
    if not isinstance(saved, dict) or not saved:
        return {}
    owners = {i['symbol']: i['unit'] for i in q.plan['pilot']+q.plan['remainder']}
    stamps = _stamps(q, saved.keys() & q.rows.keys() & owners.keys())
    result = {}
    for sid, stamp in stamps.items():
        key, entry = owners[sid], saved[sid]
        if (key in q.policy.mapped or key in q.policy.partial or sid in q.policy.covered
                or q.policy.scope.get(key) != q.plan['units'][key] or q.plan['units'][key] in q.policy.live
                or q.policy.owners is not None and key not in q.policy.owners
                or q.rows[sid]['state'] != 'different' or not isinstance(entry, dict)
                or type(entry.get('position')) is not int or entry['position'] not in range(emission.STATES)
                or entry.get('inputs') != stamp):
            continue
        result[sid] = entry['position']
    return result


def held(q):
    """Keep decisions across restarts. A fresh ordinary comparison invalidates stale hints."""
    return positions(q)


def _look(q, image, key, budget=None):
    """Compile one file in every position of the turn.

    True when the matcher accepted a body that is different now, None when there is nothing new to look at.
    """
    if budget is not None and not budget.probes:
        return
    file = _file(q, key)
    if not file:
        return
    path, text, items = file
    saved = q.state.get('positions', {})
    if not isinstance(saved, dict):
        return
    stamps = _stamps(q, [i['symbol'] for i in items if q.rows[i['symbol']]['state'] == 'different'])
    checked = {sid for sid, stamp in stamps.items()
               if isinstance(saved.get(sid), dict) and saved[sid].get('inputs') == stamp}
    retry = {sid for sid in checked if saved[sid].get('retry') is True}
    wanted = (stamps.keys() - checked) | retry
    if not wanted or not any(q.rows[sid]['percentage'] >= _NEAR for sid in wanted):
        return
    try:
        marked = {item.slot for item in emission.read(text)} & wanted
    except emission.Unclear:
        return
    if not any(q.rows[sid]['percentage'] >= _NEAR for sid in marked):
        return
    _unchanged(q)
    if budget is not None:
        budget.probes -= 1
    found, incomplete = {}, False
    try:
        with calibration.workspace(q.view) as work:      # none of these objects is of use a second time
            for position in range(emission.STATES):
                if auto.paused(q.view):
                    return                               # nothing is known yet, and nothing is stored
                data = emission.positioned(text, marked, position).encode()
                after = auto_plan.measure(q.view, q.plan, image, q.root/'current', items, assisted=True,
                                          replacements={path: data}, cache=Path(work)/'objects')
                found = dict.fromkeys((sid for sid in marked if after[sid]['state'] == 'exact'), position) | found
                if marked <= found.keys():
                    break
    except comparison.CompileError:
        incomplete = position > 0                        # retry only once if an earlier position compiled
    except Unusable:
        pass                                             # the file says nothing in this form
    if auto.paused(q.view):
        return
    _unchanged(q)
    at = {'run': getattr(q.view, 'attribution_run', None), 'pass': getattr(q.view, 'attribution_pass', 0),
          'time': int(time.time())}
    q.state['positions'] = saved | {
        sid: dict(at, inputs=stamps[sid], position=found.get(sid), retry=incomplete and sid not in found and sid not in retry)
        for sid in marked}
    atomic_json(q.root/'run.json', q.state)
    q.refresh()
    log('Positions', key, len(marked), 'bodies,', len(found), 'right behind other code', flush=True)
    return bool(found)


# -- before a paid attempt --------------------------------------------------------------------------------------------
def _changed(q, image, key, budget):
    """Whether one of the two steps changed what the queue can offer of this file."""
    while enabled(q.view, 'repair') and (trial := _repair(q, image, key, budget)):
        if trial['status'] == 'accepted':
            return True
    return enabled(q.view, 'positions') and bool(_look(q, image, key, budget))


def settle(queues, selected, image):
    """Do the free work on the files that are next for paid work. After a change, the choice has to be made again."""
    if not any(enabled(q.view, 'repair') or enabled(q.view, 'positions') for q in selected):
        return False
    changed = False
    budget = getattr(queues[0].policy, 'emission_budget', None) or Budget()
    for q in selected:
        if ((budget.repairs and enabled(q.view, 'repair') or budget.probes and enabled(q.view, 'positions'))
                and _idle(q)):
            _, q.state = auto.initialize(q.view, q.plan)
            q.refresh()
            if q.ready and _idle(q) and _changed(q, image, q.ready[0]['unit'], budget):
                changed = True
    if changed:                                          # as after any other local change between two paid batches
        from . import auto_refill
        policy = queues[0].policy
        if replays := getattr(policy, 'recompilations', None):
            replays.run(selected, image)
        auto_refill.bind(policy, queues)
        if board := getattr(policy, 'board', None):
            board.refresh()
    return changed


# -- one pass -----------------------------------------------------------------------------------------------------
def run(queues, image, limit):
    """Share one repair and probe allowance with all dispatch batches in this pass."""
    if not queues or not any(enabled(q.view, 'repair') or enabled(q.view, 'positions') for q in queues):
        return []
    budget = _budget(queues[0].policy, limit)
    queues[0].policy.emission_budget = budget
    from . import auto_context
    trials = auto_context.run(queues, image, budget)
    work = []
    for q in queues:
        if not _idle(q):
            continue
        sizes = {}
        for item in q.plan['pilot']+q.plan['remainder']:
            row = q.rows[item['symbol']]
            if row['state'] == 'different':
                total = item['size'] if row['percentage'] >= _NEAR else 0
                sizes[item['unit']] = sizes.get(item['unit'], 0)+total
        work.extend((size, q, key) for key, size in sizes.items())
    # Large near matches leave more bytes recoverable by a single change of context.
    for size, q, key in sorted(work, key=lambda row: -row[0]):
        if enabled(q.view, 'repair') and budget.repairs:
            while trial := _repair(q, image, key, budget):
                trials.append(trial)
                if trial['status'] == 'accepted':
                    break
        if enabled(q.view, 'positions') and size and budget.probes and len(q.holds.get(key, ())) > 1:
            _look(q, image, key, budget)
    return trials
