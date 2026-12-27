"""Run checkpointed automatic passes under the existing coordinator lock."""
from contextlib import closing
from copy import copy
import re
import threading
import time
import uuid

from . import auto, auto_advance, auto_commit, auto_dashboard, auto_discover, auto_pilot, build, journal, usage, workers
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest, file_hash


RECORD = 'state/auto-supervisor.json'


def _path(config):
    path = build.tree_path(config.root, RECORD)
    if path.resolve() != path:
        raise ReconError('linked supervisor record')
    return path


def _save(path, state):
    atomic_json(path, dict(state, checksum=digest(state)))


def _read(path):
    if not path.exists():
        return {}
    state = auto.read(path)
    if (not isinstance(state, dict) or state.pop('checksum', None) != digest(state)
            or state.get('version') != 1):
        raise ReconError('invalid supervisor checkpoint')
    return state


def summary(state):
    result = {k: v for k, v in state.items() if k not in ('before', 'claims', 'version', 'pass_start')}
    if 'exploration' in state:
        from . import auto_explore
        result['exploration'] = auto_explore.summary(state['exploration'])
    return result


def published(config, state):
    """Include deliveries recovered by an earlier supervisor without a new owner trial."""
    units = dict.fromkeys(state.get('published', []))
    pilot, last = state.get('pilot', {}), state.get('last_push', {})
    deliveries = {item['commit']: item for item in (pilot, last)
                  if item.get('status') in ('passed', 'pushed') and isinstance(item.get('commit'), str)}
    for item in deliveries.values():
        units.update(dict.fromkeys(auto_commit.delivered_owners(config.root, item)))
    return list(units)


def status(config):
    result = summary(_read(_path(config)))
    if 'published' in result:
        result['published'] = published(config, result)
    if 'windows' in result:
        result['windows']['current_inputs'] = result['windows']['inputs'] == auto_dashboard._inputs(config.root)
    if result.get('status') == 'running':
        with journal.run_lock(config.root, required=False) as available:
            if available:
                result['status'] = 'interrupted'
    return result


def frontier(config):
    """Observe durable changes only. Ignore timestamps, logs, caches and model costs."""
    root = config.root
    pool = auto_discover.pool(config)/'units'
    queues = [root/'state/auto-next', *sorted(pool.glob('*'))]
    observed = {}
    for folder in queues:
        for name in ('baseline.json', 'run.json', 'blocked.json'):
            path = folder/name
            if path.is_file():
                if path.resolve() != path:
                    raise ReconError('linked supervisor queue')
                observed[str(path.relative_to(root))] = file_hash(path)
    # A specialist can decline a repair without changing a queue. Only a
    # newly completed, finite offer permits another pass, never a pending
    # request, a rewritten receipt or an ordinary advisory class review.
    for path in (root/'state/auto-classes/jobs').glob('family-specialist-*/answer.json'):
        if path.resolve() != path or not path.is_file():
            raise ReconError('linked or missing specialist answer')
        if auto.read(path)['reply'].get('status') == 'completed':
            observed[str(path.relative_to(root))] = 'completed'
    bulk_ledger = root/'results/bulk/functions.csv'
    if bulk_ledger.is_file():
        observed['bulk'] = file_hash(bulk_ledger)
    waiting = sorted(p.name for p in (root/'state/owners/blocked').glob('*.json'))
    # Each rejected expanded population is pinned to one prior checkpoint.
    # The receipt consumes a finite alternative without changing that owner.
    waiting.extend('expansion/'+p.name for p in sorted((pool.parent/'expansions').glob('*.json')))
    return digest([observed, waiting, auto_dashboard._inputs(root), auto_advance._resume(config)])


def _transient(message):
    return re.match(r'^(?:(?:queue build failed )?[0-9]+:[0-9]+ |build unavailable: |'
                    r'toolchain identity differs from profile: )?build_host: SSH (?:exit 255:|operation timed out)',
                    str(message)) is not None


def _report(result):
    # A blocked owner can be left behind. A broken host or publication cannot.
    production = result.get('production', {})
    owners = production.get('owners', {})
    dashboard = result.get('dashboard', {})
    publication = result.get('publication', {})
    study = result.get('study', {})
    pool = result.get('pool', {})
    templates = result.get('templates', {})
    return dict(dispatched=result.get('dispatched', 0), selected=pool.get('selected', []),
                console=result.get('console', {}), receiver=result.get('receiver', {}), bulk=result.get('bulk', {}),
                module=result.get('module', {}),
                compiler_observation=pool.get('compiler_observation'),
                header_probes=pool.get('header_probes'),
                file_choices=pool.get('file_choices', {}),
                extension_trials=pool.get('extension_trials', {}),
                local_search=[{k: t[k] for k in ('kind', 'unit', 'symbol', 'type', 'members', 'status', 'percentage') if k in t}
                              for t in pool.get('repairs', []) if t.get('kind') in ('expression', 'reference-family', 'emission', 'shared-header')],
                local_only=pool.get('local_only', False), pilot_owner=pool.get('pilot_owner'),
                refill=pool.get('refill', {}),
                recompiles=pool.get('recompiles', {}),
                ledger=pool.get('ledger', {}).get('summary'),
                issues=pool.get('issues', {}).get('summary'),
                repairs=len(pool.get('repairs', [])) + len(result.get('repair', {}).get('trials', [])),
                deferred=len(pool.get('deferred', {})),
                blocked_owners=sum(v.startswith('unchanged blocked trial') for v in
                                   production.get('deferred', {}).values()),
                owner_trials={k: len(v.get('trials', [])) for k, v in owners.items()},
                templates={k: templates[k] for k in ('status', 'reason', 'experiments') if k in templates},
                blocked_files=len(pool.get('blocked', {})), study=study.get('status'),
                production=production.get('status'), accepted=production.get('accepted', []),
                partial_units=production.get('partial_units', []),
                owners={k: v.get('reason', v.get('status')) for k, v in owners.items()},
                dashboard=dashboard.get('status'),
                reason=(publication.get('reason') or dashboard.get('reason') or result.get('stopped') or
                        study.get('reason') or production.get('reason') or result.get('reason')))


def _windows(config, state):
    """Measure each distinct production snapshot once. Keep Windows results advisory."""
    from . import auto_windows
    inputs = auto_dashboard._inputs(config.root)
    if state.get('windows', {}).get('inputs') == inputs:
        return
    try:
        result = auto_windows.ensure(config)
        state['windows'] = dict(inputs=inputs, **{k: result[k] for k in (
            'status', 'report', 'replay', 'attempted', 'compiled', 'summary', 'skipped')})
    except (OSError, ReconError) as error:
        state['windows'] = dict(inputs=inputs, status='blocked', reason=str(error))
    from . import auto_targets, correspondence
    registered = getattr(config, 'data', {}).get('programs', {})
    if auto_targets.FIRST not in registered:
        return
    if state['windows'].get('compiled'):
        images = state['windows']['images'] = {}
        for name in ('bf2-w32ded', 'bf2-client', correspondence.EDITOR, auto_targets.FIRST):
            if auto_advance._paused(config):
                return
            try:
                row = auto_windows.additional(config, name, save=True)
                images[name] = {k: row[k] for k in ('status', 'summary', 'report', 'exports')}
            except (OSError, ReconError) as error:
                images[name] = dict(status='blocked', reason=str(error))
    # The editor queue has its own bounded compiler work. It cannot consume
    # model reservations or trigger an unbounded pass on its own.
    if 'probes' not in state and not auto_advance._paused(config):
        try:
            row = auto_targets.run(config, units=min(3, state['options']['units']), compile=True, advance=True)
            state['probes'] = {k: row[k] for k in ('status', 'attempted', 'eligible', 'summary', 'failures')}
            state['probes']['reports'] = [r['report'] for r in row['rows']]
        except auto_targets.ERRORS as error:
            state['probes'] = dict(status='blocked', reason=str(error))


def _configure(view):
    """Only guarded HTTP routes, bounded command text routes and bounded session entries can overlap independent
    requests."""
    data = getattr(view, 'data', {})
    run = data.get('run', {})
    view.build_locks = {}
    view.parallel_jobs = 1
    view.automatic_models = frozenset()
    if run.get('parallel_jobs', 1) > 1:
        policy = data.get('spending', {})
        managed = policy.get('provider_managed', ())
        limits = policy.get('daily_limits', {})
        models = data.get('models', {})
        sessions = {name for tier in data.get('tiers', {}).values() for name in tier.get('sessions', ())}
        texts = {name for tier in data.get('tiers', {}).values() for name in tier['models']}
        routes = {name for name, m in models.items()
                  if m['kind'] == 'chat' and m.get('transport', 'http') == 'http' and
                  (m.get('key') in managed or
                   limits.get(m.get('key'), 0) > 0 and m.get('max_output_tokens', 0) > 0)}
        entries = set()
        if not run.get('http_only'):
            routes |= {name for name, m in models.items() if workers.bounded_command(m)}
            # An agent command takes part only as a session entry of a tier, whose folder the bulk stage keeps.
            # Named among the models of a tier, other stages would run it in the checkout.
            entries = {name for name in sessions if name in models and workers.bounded_session(models[name])}
        if (texts or sessions) and texts <= routes and sessions <= entries:
            view.automatic_models = frozenset(texts | sessions)
            view.parallel_jobs = run['parallel_jobs']
    return run.get('compile_workers', 0)


def _held(view, bulk):
    """The bulk stage sent nothing because a selected command text route or session entry is paused by its limit
    or has reached its bound of the day."""
    from .bulk_work import PAUSED
    if bulk.get('reason') != PAUSED:
        return False
    models = getattr(view, 'data', {}).get('models', {})
    names = [name for name in view.automatic_models
             if workers.bounded_command(models[name]) or workers.bounded_session(models[name])]
    pauses = workers.scheduling(view)['pauses'] if names else {}
    return any(pauses.get(name, {}).get('until', 0) > time.time() or usage.bound_reason(view, name)
               for name in names)


def run(config, units=1, limit=0, *, passes=None, retries=1, publish=False, windows=False, resume=False):
    """A positive job limit is shared across all passes, including crash recovery."""
    if (type(units) is not int or units < 1 or type(limit) is not int or limit < 0
            or passes is not None and (type(passes) is not int or passes < 1)
            or type(retries) is not int or retries < 0):
        raise ReconError('invalid supervisor bounds')
    from . import remote
    view = copy(config)
    size = _configure(view)
    if publish:
        # One verified production snapshot, private to this supervisor.
        from .auto_incremental import ProductionObjects
        view.production_objects = ProductionObjects()
        view.production_replay = {}
    from . import auto_class_work, auto_owner_batch
    with (remote.pool(view, size) as channels, auto_class_work.service(view),
          closing(auto_owner_batch.Judges()) as judges):
        view.owner_judges = judges
        if channels is not None:
            view.compile_workers = remote.connections(view, size)
        return _supervise(view, units, limit, passes, retries, publish, windows, resume)


def _supervise(view, units, limit, passes, retries, publish, windows, resume):
    options = dict(units=units, limit=limit, passes=passes, retries=retries, publish=publish, windows=windows)
    path = _path(view)
    state = _read(path)
    prior = state.get('pilot')
    if limit and not publish and getattr(view, 'local', {}).get('publication'):
        raise ReconError('use --apply for supervised jobs with configured source publication')
    if (prior and prior.get('status') == 'waiting' and 'before' in state
            and state.get('options') != options):
        raise ReconError('resume the interrupted publication pilot with its original options')
    # An idle published run may gain new discovery inputs or local repairs.
    # Re-open it only explicitly, under the same bounds and existing debits.
    refill = (state.get('status') == 'idle' and publish and not windows and limit
              and (prior or {}).get('status') == 'passed'
              and state.get('dispatched', limit) < limit and 'before' not in state
              and (passes is None or state.get('passes', passes) < passes))
    if resume and (not refill and state.get('status') not in ('running', 'paused', 'blocked')
                   or state.get('options') != options or len(state['claims']) != state['dispatched']
                   or not 0 <= state['dispatched'] <= limit):
        raise ReconError('no matching unfinished supervisor to resume')
    if resume or state.get('status') in ('running', 'paused') and state['options'] == options:
        if state['status'] == 'blocked':
            # A blocked production pass already consumed its function work.
            # Older checkpoints kept that count only in the last report.
            last = state.get('last', {})
            if 'before' in state and last.get('production') == 'blocked':
                used = min(last['dispatched'], state['allowance'], state['dispatched'])
                state.setdefault('pass_start', state['dispatched']-used)
        state.pop('stopped', None)
        state.pop('reason', None)
        state.pop('idle_analysis', None)
        state['status'] = 'running'
        state['published'] = published(view, state)
    else:
        state = dict(version=1, options=options, status='running', passes=0, dispatched=0,
                     claims={}, retries=0, published=[])
        if prior and prior.get('status') == 'waiting':
            state['pilot'] = auto_pilot.start(prior)
    if publish and limit and state.get('pilot', {}).get('status') != 'passed':
        state['pilot'] = auto_pilot.start(state.get('pilot'))
    update = publish and getattr(view, 'data', {}).get('run', {}).get('bulk_publish', False)
    if publish:
        from . import auto_update
        if (view.root/auto_update.RECORD).exists():
            recovered = auto_update.recover(view, update)
            if recovered:
                state['source_update'] = recovered
                if recovered['status'] in ('interrupted', 'paused'):
                    state['update_due'] = True
        # Older claims have no comparable wall-clock or production baseline.
        from . import auto_attribution, auto_efficiency
        if 'attribution' not in state:
            state['attribution'] = dict(run=uuid.uuid4().hex, started=time.time(), first_pass=state['passes']+1,
                                        baseline=auto_attribution.baseline(view))
        tracking = state['attribution']
        tracking.pop('stopped', None)
        view.attribution_run = tracking['run']
        production_window = []
        auto_efficiency.observe(view, state, production_window)

    def pending():
        return publish and state.get('pilot', {}).get('status') == 'waiting'

    claims_lock = threading.Lock()
    # Older checkpoints have no durable compilation totals. Keep their pass
    # and worker counts, and identify the first pass with local accounting.
    activity = state.setdefault('activity', dict(first_pass=state['passes']+1, built=0, cached=0,
                                                 failed=0, owner_trials=0, repairs=0, local_only_passes=0))

    def phase(name):
        with claims_lock:
            activity['phase'] = name
            _save(path, state)

    def source_update():
        # Save the pass and all its debits before touching installed source.
        # A restart can finish even when this was the last permitted pass.
        if update and state.get('update_due'):
            if report := auto_update.run(view):
                state['source_update'] = report
            if not auto_advance._paused(view):
                state.pop('update_due')
            _save(path, state)

    def completed(unit, status):
        # Parallel compilers and worker reservations share one checkpoint.
        with claims_lock:
            activity[status] += 1
            activity['last_build'] = dict(unit=unit, status=status)
            _save(path, state)

    view.automatic_phase = phase
    view.automatic_build = completed

    def production_counts(side, built, reused):
        with claims_lock:
            totals = activity.setdefault('production_objects', dict(built=0, reused=0))
            totals['built'] += built
            totals['reused'] += reused
            totals[side] = dict(built=built, reused=reused)
            _save(path, state)

    view.production_counts = production_counts

    def remaining():
        # A restarted pass can contain already completed peers as well as
        # interrupted claims. Only fresh batches need unused reservations.
        with claims_lock:
            available = min(limit, state['pass_start']+state['allowance'])-state['dispatched']
            if pending():
                available = min(available, auto_pilot.BUDGET-state['pilot']['used'])
            return available

    def reserve(plan, symbol, retry=None):
        # Write ahead of the worker. One resumed function may reuse its own
        # debit even if the coordinator died before the next queue checkpoint.
        key = digest([retry or digest(plan), symbol])
        with claims_lock:
            if key not in state['claims']:
                if state['dispatched'] >= limit:
                    return False
                if pending():
                    if state['pilot']['used'] >= auto_pilot.BUDGET:
                        return False
                    state['pilot']['used'] += 1
                state['claims'][key] = symbol
                state['dispatched'] += 1
                activity['phase'] = 'workers'
                _save(path, state)
            return True

    def stop(status, reason):
        if publish:
            tracking['stopped'] = time.time()
        if status == 'idle' and publish and not windows:
            from . import auto_stall
            state['idle_analysis'] = auto_stall.diagnosis(state.get('last', {}))
        state['status'] = status
        activity['phase'] = status
        state['stopped' if status in ('paused', 'blocked') else 'reason'] = reason
        if publish:
            auto_efficiency.observe(view, state, production_window)
        _save(path, state)
        return summary(state)

    view.reserve_automatic_job = reserve
    view.automatic_remaining = remaining
    if publish and not windows:
        from . import auto_explore
        if 'exploration' not in state:
            state['exploration'] = auto_explore.start(view, state.get('last'))
        view.file_exploration = state['exploration']

        def remember():
            with claims_lock:
                _save(path, state)
        view.save_file_exploration = remember
    while True:
        if auto_advance._paused(view):
            return stop('paused', 'pause file')
        if 'before' not in state:
            source_update()
            if auto_advance._paused(view):
                return stop('paused', 'pause file')
            if passes is not None and state['passes'] >= passes:
                return stop('complete', 'pass limit')
            if limit and state['dispatched'] >= limit:
                if pending():
                    return stop('blocked', auto_pilot.STOP)
                return stop('complete', 'function limit')
            state['before'] = frontier(view)
            width = getattr(view, 'data', {}).get('run', {}).get('jobs_per_pass', 3)
            state['allowance'] = min(1 if pending() else width, limit-state['dispatched'])
            state['attempt'] = 0
        # An older checkpoint lacks a per-pass count. Its total still binds.
        state.setdefault('pass_start', state['dispatched'])
        if publish:
            view.attribution_pass = state['passes']+1
        view.publication_pilot = pending()
        if view.publication_pilot:
            view.pilot_remaining = min(limit-state['dispatched'], auto_pilot.BUDGET-state['pilot']['used'])
        phase('preflight')
        log('Automatic pass', state['passes']+1, 'jobs reserved', state['dispatched'], flush=True)

        def advance():
            return auto_advance.run(view, units, state['allowance'], publish=publish, require_validated=True)

        try:
            result = auto_dashboard.run(view, advance) if publish else advance()
            if publish:
                auto_attribution.checkpoint(view, state)
            row = state['last'] = _report(result)
            if publication := result.get('publication'):
                row['publication'] = publication
                if publication['status'] == 'blocked':
                    return stop('blocked', publication['reason'])
                state['last_push'] = publication
                # Recovery can deliver a prior commit in a pass with no accepted owners.
                for unit in auto_commit.delivered_owners(view.root, publication):
                    if unit not in state['published']:
                        state['published'].append(unit)
                delivered = auto_commit.delivered_owners(view.root, publication, incomplete=True)
                if delivered or state.get('partial_units'):
                    state['partial_units'] = sorted((set(state.get('partial_units', [])) | set(delivered))
                                                    - set(state['published']))
            if pending() and (proof := auto_pilot.accepted(view, result)):
                state['pilot'].update(status='passed', **proof)
                _save(path, state)
                log('Verified source publication, enabling general workers', flush=True)
            transient = next((v for v in [row['reason'], *row['owners'].values()] if _transient(v)), None)
        except ReconError as error:
            if not _transient(error):
                raise
            transient = str(error)
        if transient:
            if state['attempt'] >= retries:
                return stop('blocked', transient)
            state['attempt'] += 1
            state['retries'] += 1
            _save(path, state)
            time.sleep(2 ** min(5, state['attempt']-1))
            continue
        if result.get('dashboard', {}).get('status') == 'blocked':
            return stop('blocked', row['reason'])
        if result.get('stopped') == 'supervisor function limit':
            if pending():
                return stop('blocked', auto_pilot.STOP)
            return stop('complete', 'function limit')
        if 'stopped' in result:
            return stop('paused', result['stopped'])
        if row['study'] != 'validated':
            return stop('blocked', row['reason'] or 'validated compiler settings required')
        if row['production'] == 'blocked' and (not row['owners'] or row['accepted']):
            # Failed joint proof or an unavailable production tree affects
            # the whole run. Only a rejected individual owner can be skipped.
            return stop('blocked', row['reason'] or 'production integration blocked')
        if publish and row['production'] in ('published', 'partial'):
            partial = set(row['partial_units'])
            state['published'].extend(k for k in row['accepted'] if k not in state['published'] and k not in partial)
            if partial or state.get('partial_units'):
                state['partial_units'] = sorted((set(state.get('partial_units', [])) | partial)
                                                - set(state['published']))
        if windows and not auto_advance._paused(view) and not auto_advance._resume(view):
            _windows(view, state)
        state['passes'] += 1
        if publish and not windows and not view.publication_pilot:
            auto_explore.finish(view.file_exploration, row)
        activity['owner_trials'] += sum(row['owner_trials'].values())
        activity['repairs'] += row['repairs']
        activity['local_only_passes'] += int(row['local_only'])
        before = state.pop('before')
        state.pop('attempt')
        state.pop('allowance')
        state.pop('pass_start')
        if update:
            state['update_due'] = True
            _save(path, state)
            source_update()
            if auto_advance._paused(view):
                return stop('paused', 'pause file')
        # Restoring the same held corpus and rolling it back is no progress.
        changed = before != frontier(view)
        if publish:
            auto_efficiency.observe(view, state, production_window)
        _save(path, state)
        if limit and state['dispatched'] >= limit:
            if pending():
                return stop('blocked', auto_pilot.STOP)
            return stop('complete', 'function limit')
        # A durable receipt consumes one of a finite number of batches.
        # Do not let a missing host or an unchanged inventory cause a loop.
        more_console = (row['console'].get('status') in ('measured', 'compile_failed', 'recovered')
                        and row['console'].get('remaining', 0) > 0)
        module = row.get('module', {})
        more_module = (module.get('status') in ('measured', 'compile_failed', 'comparison_limit')
                       and module.get('remaining', 0) > 0)
        # Every bulk job consumes one of its target's finite attempts. A paused
        # request route is waited for a bounded number of times. The limit or the
        # daily bound of a command text route ends by itself and is waited out.
        lane = row['bulk'].get('status')
        state['bulk_waits'] = state.get('bulk_waits', 0)+1 if lane == 'waiting' and not _held(view, row['bulk']) else 0
        more_bulk = lane in ('progress', 'measured') or lane == 'waiting' and state['bulk_waits'] <= 20
        if not changed and not more_console and not more_module and not more_bulk:
            if pending() and limit:
                return stop('blocked', auto_pilot.STOP)
            return stop('blocked' if result.get('status') == 'blocked' else 'idle',
                        row['reason'] or 'no progress')
