"""Stage a judge change at an idle checkpoint. Never write into a live queue."""
from concurrent.futures import ProcessPoolExecutor
from copy import copy
from hashlib import sha256
from multiprocessing import get_context
from pathlib import Path
import shutil
import tempfile

from match import ELF
from match.measurement import Measurement

from . import (auto, auto_advance, auto_efficiency, auto_extend, auto_migrate_catalog, auto_plan,
               auto_publish, auto_supervise, build, comparison, headers, journal, remote)
from .config import Config, ReconError
from .util import atomic_json, digest, file_hash

ROOTS = ('auto', 'auto-next', 'auto-pool')


def require(flag, message):
    if not flag:
        raise ReconError('queue migration: '+message)


def inventory(root, names=ROOTS):
    result = {}
    for name in names:
        base = root/name
        require(base.is_dir() and base.resolve() == base, 'missing or linked folder '+name)
        for path in base.rglob('*'):
            require(not path.is_symlink() and (path.is_dir() or path.is_file()), 'unsafe input '+path.name)
            if path.is_file():
                result[path.relative_to(root).as_posix()] = file_hash(path)
    return digest(result)


def queues(state):
    units = state/'auto-pool/units'
    require(units.is_dir() and units.resolve() == units, 'missing owner directory')
    return [Path('auto'), Path('auto-next'), *(p.relative_to(state) for p in sorted(units.iterdir()))]


def checked_inputs(old, fresh):
    previous = old['profile']
    fields = {'judge_sha256', 'fingerprint'}
    require(previous.keys() == fresh.keys() and all(previous[k] == fresh[k] for k in previous.keys()-fields),
            'compiler, settings or original changed')
    require(previous['judge_sha256'] != fresh['judge_sha256'] and
            previous['fingerprint'] != fresh['fingerprint'], 'expected a fresh calibration')


def checked_results(saved, measured, finished):
    auto.preserved(saved, measured, finished)
    changed = set()
    for symbol, row in saved.items():
        new = measured[symbol]
        # An older compiler may generate different anonymous symbol names.
        # Keep the new bytes and diagnostics. Require identical measured facts,
        # dependency identities, scores and verdicts before accepting them.
        fields = {'object_sha256', 'diagnostics'}
        require(row.keys()-fields == new.keys()-fields and
                all(row[k] == new[k] for k in row.keys()-fields), 'replay changed evidence '+symbol)
        if row['object_sha256'] != new['object_sha256']:
            changed.add((row['object_sha256'], new['object_sha256']))
    return sorted(changed)


def _old(path, plan):
    require(comparison.source_inputs(path/'baseline') == plan['files'], 'changed baseline '+path.name)
    for key in plan.get('seeds', {}).values():
        require(file_hash(build.tree_path(path/'seeds', key)) == key, 'changed saved body')
    if (path/'blocked.json').exists():
        blocked = auto.read(path/'blocked.json')
        require(not (path/'run.json').exists() and not (path/'baseline.json').exists() and
                blocked['status'] == 'blocked' and blocked['plan'] == digest(plan), 'invalid blocked queue')
        return None
    base = auto.read(path/'baseline.json')
    state = auto.read(path/'run.json')
    require(not {'active', 'pending', 'pending_type', 'paused'} & state.keys(), 'unfinished work '+path.name)
    require(base['plan'] == digest(plan) and state['baseline'] == digest(base), 'invalid baseline '+path.name)
    current = auto.latest(path, base, state)
    require(comparison.source_inputs(path/'current') == state['files'] and
            auto.read(path/'current/targets'/auto_plan.PROGRAM/'build.json') == plan['description'],
            'changed working tree '+path.name)
    symbols = [i['symbol'] for i in plan['pilot']+plan['remainder']]
    require(len(symbols) == len(current) and set(symbols) == base['results'].keys() == current.keys(),
            'changed population '+path.name)
    return state, base['results'], current


def _assisted(view, path, side, saved):
    # Some earlier pool baselines predate the optional startup provider.
    # Reproduce each snapshot's own link inputs, even for identical sources.
    if getattr(view, 'pool_unit', None):
        return any('runtime' in row for row in saved.values())
    return side == 'current' or path.name != 'auto'


def _provider_baseline(image, plan, state, baseline, current):
    """Reprove each accepted provider's move between evidence lists on both fresh builds."""
    if len(plan['units']) != 1 or plan.get('pilot') or plan.get('destructor_family') or plan.get('experiments'):
        return baseline
    from . import auto_providers
    for trial in state.get('type_trials', {}).values():
        members = trial.get('header_copies')
        if (not members or trial.get('kind') != 'reference-family' or trial.get('type') != 'provider functions'
                or trial.get('status') != 'accepted' or trial.get('members') != members
                or trial.get('owners') != list(plan['units']) or trial.get('symbol') not in current
                or not isinstance(members, list) or not 1 <= len(members) <= 8):
            continue
        names = {build.record_key(s): s.name for s in image.symtab if s.kind == 2 and build.record_key(s) in members}
        if sorted(names) == members:
            baseline = auto_providers.comparison_before(image, baseline, current, names)
    return baseline


def _replay(view, path, plan, checked, analysis, cache):
    state, before, previous = checked
    items = plan['pilot']+plan['remainder']
    counts = {}
    results = {}
    changed = {}
    for side, saved in [('baseline', before), ('current', previous)]:
        assisted = _assisted(view, path, side, saved)
        if (side == 'current' and state['files'] == plan['files']
                and assisted == _assisted(view, path, 'baseline', before)):
            rows = results['baseline']['results']
        else:
            rows = auto_plan.measure(view, plan, analysis.program, path/side, items, assisted=assisted,
                                     unit_counts=counts, measurement=analysis, cache=cache)
        changed[side] = checked_results(saved, rows, state['finished'] if side == 'current' else {})
        results[side] = dict(plan=digest(plan), results=rows)
    base, check = results['baseline'], results['current']
    prior = _provider_baseline(analysis.program, plan, state, base['results'], check['results'])
    auto.preserved(prior, check['results'], {})
    updated = dict(state, baseline=digest(base), snapshot=digest(check))
    if 'unit_counts' in updated:
        updated['unit_counts'] = counts
    atomic_json(path/'baseline.json', base)
    atomic_json(path/'checks'/(digest(check)+'.json'), check)
    atomic_json(path/'run.json', updated)
    require(auto_publish._queue(view, path, updated)[2] == check['results'], 'invalid replay '+path.name)
    return dict(objects_changed=changed, symbols=len(items))


def _convert(config, prior, staged, relative, plan, analysis, cache):
    marker = staged.parent/'done'/(relative.name+'.json')
    if marker.is_file():
        record = auto.read(marker)
        require(record['plan'] == digest(plan) and record['files'] == inventory(staged, [str(relative)]),
                'changed intermediate replay '+relative.name)
        return record['result']
    result = _remeasure(config, prior, staged, relative, plan, analysis, cache)
    atomic_json(marker, dict(plan=digest(plan), files=inventory(staged, [str(relative)]), result=result))
    return result


def _remeasure(config, prior, staged, relative, plan, analysis, cache):
    path = staged/relative
    old = auto.read(prior/relative/'plan.json')
    require(set(old) == set(plan) and all(old[k] == plan[k] for k in old.keys()-{'profile', 'parent'}),
            'changed queue definition '+path.name)
    checked_inputs(old, plan['profile'])
    checked = _old(prior/relative, old)
    atomic_json(path/'plan.json', plan)
    if checked is None:
        # A compiler rejection is historical negative evidence only.
        block = auto.read(prior/relative/'blocked.json')
        atomic_json(path/'blocked.json', dict(block, plan=digest(plan)))
        return dict(blocked=True)
    view = copy(config)
    if relative.name == 'auto-next':
        view = auto_extend.extended(config)
    elif relative.name != 'auto':
        require(len(plan['units']) == 1, 'expected a single discovered owner')
        view.pool_unit, = plan['units']
    return _replay(view, path, plan, checked, analysis, cache)


def _batch(root, work, names, original, profile, parent, old_parent):
    config = Config(root)
    config.queue_root = work/'staged'
    image = ELF.read(config.original(auto_plan.PROGRAM))
    require(sha256(image.data).hexdigest() == profile['program_sha256'] and
            build.judge_hash() == profile['judge_sha256'], 'changed matcher or original')
    analysis = Measurement(image)
    result = {}
    with remote.pool(config, 1):
        for relative in names:
            old = auto.read(root/'state'/relative/'plan.json')
            require(old['parent'] == old_parent and old['profile'] == original,
                    'changed parent or study '+relative.name)
            plan = dict(old, parent=parent, profile=profile)
            result[relative.name] = _convert(config, root/'state', work/'staged', relative, plan,
                                              analysis, work/'objects')
            if len(result) % 20 == 0:
                print('Replayed', len(result), 'of', len(names), 'through', relative.name, flush=True)
    return result


def _background(config, work, names, original, profile, parent, old_parent):
    # All variants of a file share an object cache and stay on one process.
    groups = {}
    result = {}
    for name in names:
        marker = work/'done'/(name.name+'.json')
        if marker.is_file():
            record = auto.read(marker)
            old = auto.read(config.root/'state'/name/'plan.json')
            require(old['parent'] == old_parent and old['profile'] == original and
                    record['plan'] == digest(dict(old, profile=profile, parent=parent)) and
                    record['files'] == inventory(work/'staged', [str(name)]), 'changed replay '+name.name)
            result[name.name] = record['result']
            continue
        groups.setdefault(name.name.split('-')[0], []).append(name)
    width = min(len(groups), getattr(config, 'compile_workers', 1) or 1)
    if not width:
        return result
    batches = list(groups.values())
    with ProcessPoolExecutor(width, mp_context=get_context('spawn')) as pool:
        jobs = [pool.submit(_batch, config.root, work, sum(batches[i::width], []), original, profile,
                            parent, old_parent) for i in range(width)]
        for job in jobs:
            result.update(job.result())
    return result


def _idle(config):
    headers.refuse_pending_header(config.root)
    require(not (config.root/'state/journal.json').exists(), 'unfinished source transaction')
    checkpoint = auto_supervise._read(auto_supervise._path(config))
    # A supervisor paused between two passes has no more pending work than an idle one.
    require(not checkpoint or (checkpoint['status'] in ('idle', 'paused') and 'before' not in checkpoint),
            'supervisor must be idle or paused between passes')
    require(not auto_advance._resume(config) and not auto_advance._paused(config), 'pending or paused automation')
    journal.refuse_dirty(config.root)


def stage(config, work):
    """Caller holds run_lock and has stopped dispatch. Resume only from the same private copy."""
    _idle(config)
    prior = config.root/'state'
    require(work.resolve() == work and config.root/'cache' in work.parents, 'expected private cache directory')
    staged = work/'staged'
    names = queues(prior)
    before = dict(live=inventory(prior), judge=build.judge_hash())
    if work.exists():
        require(auto.read(work/'inputs.json') == before, 'changed inputs since staging')
    else:
        work.mkdir(parents=True)
        for name in ROOTS:
            shutil.copytree(prior/name, staged/name, symlinks=True)
        require(inventory(staged) == before['live'], 'unstable queue copy')
        source = config.root/'cache/comparison'/auto_plan.PROGRAM/'objects'
        if source.exists():
            inventory(source.parent, ['objects'])
            shutil.copytree(source, work/'objects')
        atomic_json(work/'inputs.json', before)
    old = auto.read(prior/'auto/plan.json')
    extension = auto.read(prior/'auto-next/plan.json')
    require(extension['parent'] == digest([old, auto.read(prior/'auto/run.json')])
            and extension['profile'] == old['profile'], 'changed continuation parent')
    view = copy(config)
    view.queue_root = work/'pilot'
    results = {}
    workers = getattr(config, 'compile_workers', 1) or 1
    with remote.pool(view, workers):
        pilot, image = auto_plan.freeze(view)
        view.queue_root = staged
        analysis = Measurement(image)
        print('Replaying original pilot', flush=True)
        results['auto'] = _convert(view, prior, staged, names[0], pilot, analysis, work/'objects')
        updated = dict(extension, profile=pilot['profile'], parent=digest([pilot, auto.read(staged/'auto/run.json')]))
        print('Replaying continuation', flush=True)
        results['auto-next'] = _convert(view, prior, staged, names[1], updated, analysis, work/'objects')
        require(auto_extend.prepare(view)[1] == updated, 'changed staged parent')
    print('Replaying', len(names)-2, 'owner queues', flush=True)
    results.update(_background(config, work, names[2:], old['profile'], pilot['profile'],
                               digest(updated), digest(extension)))
    require(len(results) == len(names) and inventory(prior) == before['live'] and build.judge_hash() == before['judge'],
            'changed inputs during staging')
    record = dict(inputs=before, staged=inventory(staged), results=results)
    atomic_json(work/'replay.json', record)
    return record


def _account(config, staged):
    view = copy(config)
    view.queue_root = staged
    state = auto_supervise._read(auto_supervise._path(config))
    before = auto_efficiency._report(config, state)
    require(before == auto_efficiency._report(view, state) and not before['unresolved_claims']
            and not before['unfinished_claims'], 'changed or incomplete worker history')
    return {k: before[k] for k in ('claims', 'retry_claims', 'parked_claims', 'exact_functions')}


def _history(source, target):
    old, new = (auto.read(p/'plan.json') for p in (source, target))
    auto_efficiency.migrate_sessions(target, old, new)
    checked = _old(target, new)
    if checked is None:
        return
    before, after = auto.read(source/'run.json'), checked[0]
    for key in before.keys() | after.keys():
        if key not in ('baseline', 'snapshot', 'unit_counts'):
            require(before.get(key) == after.get(key), 'changed owner history '+source.name)


def _check(config, work, record):
    require(work.resolve() == work and config.root/'cache' in work.parents, 'expected private cache directory')
    require(record['inputs'] == dict(live=inventory(config.root/'state'), judge=build.judge_hash()),
            'live queues or checker changed')
    profile = auto.read(work/'staged/auto/plan.json')['profile']
    require(file_hash(config.original(auto_plan.PROGRAM)) == profile['program_sha256'] and
            profile['judge_sha256'] == build.judge_hash(), 'changed original or matcher')


def finalize(config, work):
    """Prepare a separate candidate for installation. Caller holds run_lock."""
    _idle(config)
    record = auto.read(work/'replay.json')
    _check(config, work, record)
    prior, staged = config.root/'state', work/'staged'
    require(not (work/'ready').exists() and record['staged'] == inventory(staged),
            'already finalized or changed replay')
    with tempfile.TemporaryDirectory(dir=work) as tmp:
        candidate = Path(tmp)/'candidate'
        shutil.copytree(staged, candidate, symlinks=True)
        require(record['staged'] == inventory(candidate), 'unstable staged copy')
        changes = auto_migrate_catalog.migrate(config, prior, candidate)
        names = queues(prior)
        require(queues(candidate) == names and {p.name for p in names} == record['results'].keys(),
                'changed queue population')
        for path in names:
            _history(prior/path, candidate/path)
        summary = _account(config, candidate)
        results = record['results'].values()
        receipt = dict(inputs=record['inputs'], ready=inventory(candidate), history=summary, retries=changes,
                       measured=sum('symbols' in r for r in results), blocked=sum('blocked' in r for r in results))
        _check(config, work, record)
        atomic_json(work/'receipt.json', receipt)
        candidate.rename(work/'ready')
        return receipt


def install(config, work):
    """Swap only the three checked queue roots under run_lock. Retain the old roots for recovery."""
    _idle(config)
    receipt = auto.read(work/'receipt.json')
    _check(config, work, receipt)
    ready, archive, live = work/'ready', work/'archive', config.root/'state'
    require(inventory(ready) == receipt['ready'] and _account(config, ready) == receipt['history'],
            'changed staged evidence or claims')
    archive.mkdir()
    moves = []
    try:
        for name in ROOTS:
            for src, dst in ((live, archive), (ready, live)):
                (src/name).rename(dst/name)
                moves.append((src/name, dst/name))
        require(inventory(live) == receipt['ready'] and inventory(archive) == receipt['inputs']['live'],
                'installation changed queue contents')
    except BaseException:
        for previous, current in reversed(moves):
            current.rename(previous)
        raise
    return receipt
