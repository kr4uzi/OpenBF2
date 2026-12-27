"""One bounded pass across independent compiler, type, worker and production gates."""
import re

from . import (auto, auto_analysis, auto_bootstrap, auto_discover, auto_evidence, auto_extend, auto_plan, auto_schedule,
               auto_owners, auto_promote, auto_publish, auto_published, auto_repair, build, headers, ownership_profile, source)
from .config import ReconError
from .util import digest


# The initial object is followed by at most four distinct alternatives.
COMPLETION_TRIALS = 4


def _paused(config):
    return auto.paused(auto_extend.extended(config)) or (auto_discover.pool(config)/'pause').exists()


def _phase(config, name):
    if observe := getattr(config, 'automatic_phase', None):
        observe(name)


def _allow_workers(outcome):
    """Only a clean no-op or fully recorded local rejections can precede dispatch."""
    if outcome.get('accepted') or any(q.get('published') or q.get('blocked')
                                      for q in outcome.get('queues', {}).values()):
        return False
    return (outcome['status'] == 'current' or
            outcome['status'] == 'blocked' and outcome.get('local_rejections') is True
            and bool(outcome.get('owners'))
            and all(row.get('status') == 'blocked' for row in outcome['owners'].values()))


def _resume(config):
    """A pending production intent must retain its original queue checkpoint."""
    receipt = config.root/auto_bootstrap.RECEIPT
    if receipt.exists() and not auto.read(receipt)['applied']:
        return 'bootstrap'
    if auto_promote.pending(config.root):
        return 'owners'
    for path in sorted((config.root/'state/loops').glob('*.json')):
        record = auto.read(path)
        if record.get('pending') and record.get('automatic'):
            return record['automatic']
    return None


def _shared_ready(config):
    """Never put local backlog ahead of recovery, pause requests or initial setup."""
    if not build.description_path(config, auto_plan.PROGRAM).is_file():
        return False
    folders = [auto_plan.folder(auto_extend.extended(config))]
    folders.extend((auto_discover.pool(config)/'units').glob('*'))
    for folder in folders:
        if (folder/'pause').exists():
            return False
        path = folder/'run.json'
        if path.exists():
            if path.resolve() != path:
                raise ReconError('linked automatic queue')
            state = auto.read(path)
            batch = state.get('batch')
            if (auto_schedule.INTERRUPTED.intersection(state)
                    or batch and batch['phase'] not in state.get('checked', [])):
                return False
    return True


def _without_comments(body):
    # Preserve whitespace inside literals and separation across comments.
    plain = source.MASK.sub(lambda m: ' ' if m[0].startswith('/') else m[0], body.decode())
    return re.sub(source.MASK.pattern+r'|\s+', lambda m: ' ' if m[0].isspace() else m[0], plain, flags=re.S)


def _changes(queue, desc):
    """Avoid selecting a compiler profile once per unchanged published body."""
    # Each pool queue concerns just one file. New or partial files must
    # take the owner replay path, which validates the entire queue.
    unit = getattr(queue, 'pool_unit', None)
    if unit and (unit not in desc['units'] or 'partial' in desc['units'][unit]):
        return []
    root = auto_plan.folder(queue)
    if not (root/'run.json').is_file():
        return []
    state = auto.read(root/'run.json')
    if not state.get('snapshot') or {'active', 'pending', 'pending_type', 'paused'} & state.keys():
        return []
    plan, items, rows = auto_publish._queue(queue, root, state)
    selected = []
    sources = {}
    for item in items:
        key, sid = item['unit'], item['symbol']
        record = desc['units'].get(key)
        if not record or 'partial' in record or rows[sid]['state'] != 'exact':
            continue
        path = plan['units'][key]
        slot = record.get('bodies', {}).get(sid)
        if slot and record.get('source') == path and slot == plan['description']['units'][key]['bodies'].get(sid):
            left, right = (f'/* {tag}:{slot} */'.encode() for tag in ('recon', 'end'))
            if path not in sources:
                sources[path] = [headers._path(base, path).read_bytes() for base in (queue.root, root/'current')]
            data = sources[path]
            if all(d.count(left) == d.count(right) == 1 and d.index(left) < d.index(right) for d in data):
                bodies = [d.split(left)[1].split(right)[0].strip() for d in data]
                if bodies[0] == bodies[1]:
                    continue
                # Automatic registration removes reference comments. Equality
                # here only saves dispatch and never supplies a match fact.
                if all(b'__LINE__' not in b for b in bodies) and len(set(map(_without_comments, bodies))) == 1:
                    continue
        selected.append(sid)
    if selected:
        # A portable production body may reproduce the exact same object as
        # the older isolated text. Do not keep replaying that old spelling.
        covered = auto_published.covered(queue, plan['profile'])
        owners = {item['symbol']: item['unit'] for item in items}
        selected = [sid for sid in selected if covered.get(sid) != owners[sid]]
    return selected


def production(config, study, apply, resume=None, *, units=1):
    view = auto_extend.extended(config)
    if study['status'] != 'validated':
        return dict(status='blocked', reason=study.get('reason', 'validated game profile required for production'))
    options = dict(profile=ownership_profile.PATH, experiment=study['winner'], publish=apply)
    if resume == 'bootstrap' or not build.description_path(config, auto_plan.PROGRAM).exists():
        return auto_bootstrap.run(view, **options)
    if resume == 'owners':
        return auto_promote.run(config, units, limit=COMPLETION_TRIALS, publish=apply, study=study)
    desc = None if resume else build.validate_description(auto.read(build.description_path(config, auto_plan.PROGRAM)))
    reports = {}
    for queue in auto_owners.queues(config):
        folder = auto_plan.folder(queue)
        if resume and digest(auto.read(folder/'plan.json')) != resume['plan']:
            continue
        if auto.paused(queue):
            return dict(status='blocked', reason='pause file', queues=reports)
        selected = [resume['symbol']] if resume else _changes(queue, desc)
        if not selected:
            continue
        report = auto_publish.run(queue, symbols=selected, **options)
        reports[folder.name] = {k: v for k, v in report.items() if k != 'rows'}
    if not resume:
        if _resume(config):
            return dict(status='blocked', reason='pending symbol integration', queues=reports)
        result = auto_promote.run(config, units, limit=COMPLETION_TRIALS, publish=apply, study=study)
        if any(r['blocked'] for r in reports.values()):
            result['status'] = 'blocked'
        return dict(result, queues=reports)
    if not reports:
        return dict(status='blocked', reason='pending publication has no matching queue')
    done = sum(row['published']+row['current']+row['mapped'] for row in reports.values())
    missed = sum(row['blocked'] for row in reports.values())
    result = 'blocked' if not done else 'partial' if missed else 'checked'
    return dict(status=result, queues=reports)


@auto_analysis.batch()
def run(config, units, limit=0, *, publish=False, require_validated=False):
    """Share a dispatch bound between queues. Never infer a worker budget from file count."""
    if type(units) is not int or units < 1 or type(limit) is not int or limit < 0:
        raise ReconError('invalid automatic pass bounds')
    result = dict(dispatched=0)
    if _paused(config):
        return dict(result, stopped='pause file')
    resume = _resume(config)
    if resume and not publish:
        return dict(result, stopped='resume pending production integration with --apply')
    _phase(config, 'compiler validation')
    study = result['study'] = ownership_profile.run(config, 4)
    if require_validated and study['status'] != 'validated':
        return dict(result, status='blocked')
    # Fresh supervised work can fill its private queues before the single
    # production transaction. Recovery always owns the original snapshot.
    general = (not resume and limit and publish and study['status'] == 'validated'
               and getattr(config, 'publication_pilot', None) is False)
    workers_first = general and getattr(config, 'data', {}).get('run', {}).get('workers_first')
    priority = dict(shared_first=True) if general else dict(shared_only=True)
    if general and getattr(config, 'production_objects', None) is not None:
        auto_published.refresh(config, study)
        from . import auto_similarity_notes
        auto_similarity_notes.refresh(config)
    if general and require_validated and not _paused(config):
        # The bulk corpus is independent of every queue. While it has work,
        # it yields far more exact code per compile and per request.
        from . import bulk
        if bulk.available(config):
            from . import auto_update, bulk_work
            _phase(config, 'bulk reconstruction')
            try:
                auto_update.resume_corpus(config)
                result['bulk'] = bulk_work.advance(config)
            except auto_owners.ERRORS as error:
                if 'build_host' in str(error):
                    raise
                result['bulk'] = dict(status='blocked', reason=str(error)[:384])
            result['dispatched'] += result['bulk'].get('jobs', 0)
            if result['bulk']['status'] in bulk.ACTIVE:
                return result
            if result['bulk']['status'] == 'unfunded':
                return dict(result, status='blocked', reason=result['bulk']['reason'])
            if _paused(config):
                return dict(result, stopped='pause file')
    if general and require_validated and not _paused(config) and _shared_ready(config):
        # One local build, outside model dispatch and never during recovery.
        from . import auto_console_queue
        _phase(config, 'console binding comparisons')
        try:
            result['console'] = auto_console_queue.run(config)
            if result['console'].get('receipt'):
                from . import experimental
                try:
                    experimental.dashboard(config)
                except auto_owners.ERRORS as error:
                    result['console']['dashboard_error'] = str(error)[:384]
        except auto_owners.ERRORS as error:
            result['console'] = dict(status='blocked', scope='private', reason=str(error)[:384])
        if result['console'].get('status') == 'idle' and not _paused(config):
            from . import auto_receiver
            _phase(config, 'console receiver layouts')
            try:
                result['receiver'] = auto_receiver.advance(config)
            except auto_owners.ERRORS as error:
                result['receiver'] = dict(status='blocked', scope='private', reason=str(error)[:384])
        if result.get('receiver', {}).get('status') == 'idle' and not _paused(config):
            from . import auto_module_run
            _phase(config, 'ordinary module comparison')
            try:
                result['module'] = auto_module_run.run(config)
            except auto_owners.ERRORS as error:
                result['module'] = dict(status='blocked', scope='private', reason=str(error)[:384])
        if _paused(config):
            return dict(result, stopped='pause file')
    if not workers_first and not resume and publish and study['status'] == 'validated' and _shared_ready(config):
        _phase(config, 'shared header comparisons')
        outcome = auto_promote.run(config, units, limit=COMPLETION_TRIALS, publish=True,
                                   study=study, **priority)
        if outcome['status'] != 'current':
            result.update(production=outcome, pool=dict(local_only=True))
            if outcome['status'] in ('blocked', 'partial'):
                result['status'] = 'blocked'
            return result
    if not resume:
        _phase(config, 'queue checks')
        view = auto_extend.extended(config)
        path = auto_plan.folder(view)/'run.json'
        state = auto.read(path) if path.exists() else {}
        interrupted = bool(auto_schedule.INTERRUPTED.intersection(state))
        validated = study['status'] == 'validated'
        if interrupted and not limit:
            return dict(result, stopped='resume interrupted work with a function limit')
        if interrupted:
            result['continuation'] = auto_extend.run(
                config, limit=limit, refill=False, resume_only=True, production=validated)
            result['dispatched'] = result['continuation']['dispatched']
            if 'stopped' in result['continuation']:
                return dict(result, stopped=result['continuation']['stopped'])
        if not state.get('snapshot') and not interrupted:
            auto_extend.run(config, verify=True)
        if _paused(config):
            return dict(result, stopped='pause file')
        remaining = limit-result['dispatched']
        options = dict(continuation=True, production=validated) if remaining else {}
        if validated and not interrupted:
            options.update(continuation=True, production=True, repair_continuation=True)
        else:
            result['repair'] = auto_repair.run(config, 1)
        if remaining and (evidence := auto_evidence.ensure(config)):
            result['evidence'] = evidence
        if remaining and publish and validated and not interrupted and not workers_first:
            def before_workers():
                from . import auto_dashboard
                if _paused(config):
                    return True
                _phase(config, 'local comparisons')
                inputs = auto_dashboard._inputs(config.root)
                outcome = result['production'] = production(config, study, True, units=units)
                if (not _allow_workers(outcome) or _paused(config) or _resume(config)
                        or inputs != auto_dashboard._inputs(config.root)):
                    return True
                _phase(config, 'worker selection')
                return False

            options['before_workers'] = before_workers
        pool = result['pool'] = auto_discover.run(config, units, remaining, **options)
        if 'continuation_repair' in pool:
            result['repair'] = pool.pop('continuation_repair')
        if 'continuation' in pool:
            report = result['continuation'] = pool.pop('continuation')
            report['dispatched'] += result['dispatched']
            result['dispatched'] = report['dispatched']
        elif not interrupted:
            result['continuation'] = auto.status(view)
        result['dispatched'] += pool['dispatched']
        if 'stopped' in pool:
            return dict(result, stopped=pool['stopped'])
    if _paused(config):
        return dict(result, stopped='pause file')
    if workers_first and _shared_ready(config):
        _phase(config, 'shared header comparisons')
        outcome = auto_promote.run(config, units, limit=COMPLETION_TRIALS, publish=True,
                                   study=study, **priority)
        if outcome['status'] != 'current':
            result['production'] = outcome
    # A rejected batch used this pass's local file allowance. Changed queue
    # checkpoints will be eligible for comparison on the next pass.
    if ('production' not in result or not workers_first and result['dispatched']
            and not result['production'].get('local_rejections')):
        _phase(config, 'production checks')
        result['production'] = production(config, study, publish, resume, units=units)
    outcome = result['production']
    if publish and outcome['status'] in ('blocked', 'partial'):
        result['status'] = 'blocked'
    if not resume and study['status'] == 'validated' and not _paused(config) and not _resume(config):
        from . import auto_templates
        try:
            templates = auto_templates.run(config)
        except auto_owners.ERRORS as error:
            # A private control cannot block unrelated work or undo publication.
            templates = dict(status='blocked', reason=str(error)[:512])
        if templates['status'] != 'idle':
            result['templates'] = templates
    return result
