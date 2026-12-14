"""One bounded pass across independent compiler, type, worker and production gates."""
from . import (auto, auto_bootstrap, auto_discover, auto_extend, auto_plan, ownership_profile,
               auto_publish, auto_repair, build)
from .config import ReconError
from .util import digest


def _paused(config):
    return auto.paused(auto_extend.extended(config)) or (auto_discover.pool(config)/'pause').exists()


def _resume(config):
    """A pending production intent must retain its original queue checkpoint."""
    receipt = config.root/auto_bootstrap.RECEIPT
    if receipt.exists() and not auto.read(receipt)['applied']:
        return 'bootstrap'
    for path in sorted((config.root/'state/loops').glob('*.json')):
        record = auto.read(path)
        if record.get('pending') and record.get('automatic'):
            return record['automatic']
    return None


def production(config, study, apply, resume=None):
    view = auto_extend.extended(config)
    if study['status'] != 'validated':
        return dict(status='blocked', reason=study.get('reason', 'validated game profile required for production'))
    options = dict(profile=ownership_profile.PATH, experiment=study['winner'], publish=apply)
    if resume == 'bootstrap' or not build.description_path(config, auto_plan.PROGRAM).exists():
        return auto_bootstrap.run(view, **options)
    views = [view]+[auto_discover.owner_view(config, key) for key in auto_discover.status(config).get('owners', {})]
    reports = {}
    for queue in views:
        folder = auto_plan.folder(queue)
        if resume and digest(auto.read(folder/'plan.json')) != resume['plan']:
            continue
        if auto.paused(queue):
            return dict(status='blocked', reason='pause file', queues=reports)
        selected = [resume['symbol']] if resume else None
        report = auto_publish.run(queue, symbols=selected, **options)
        reports[folder.name] = {k: v for k, v in report.items() if k != 'rows'}
    if not reports:
        return dict(status='blocked', reason='pending publication has no matching queue')
    done = sum(row['published']+row['current']+row['mapped'] for row in reports.values())
    missed = sum(row['blocked'] for row in reports.values())
    result = 'blocked' if not done else 'partial' if missed else 'checked'
    return dict(status=result, queues=reports)


def run(config, units, limit=0, *, publish=False):
    """Share a dispatch bound between queues. Never infer a worker budget from file count."""
    if type(units) is not int or units < 1 or type(limit) is not int or limit < 0:
        raise ReconError('invalid automatic pass bounds')
    result = dict(dispatched=0)
    if _paused(config):
        return dict(result, stopped='pause file')
    resume = _resume(config)
    if resume and not publish:
        return dict(result, stopped='resume pending production integration with --apply')
    study = result['study'] = ownership_profile.run(config, 4)
    if not resume:
        view = auto_extend.extended(config)
        path = auto_plan.folder(view)/'run.json'
        state = auto.read(path) if path.exists() else {}
        interrupted = bool({'paused', 'active', 'pending'} & state.keys())
        if interrupted and not limit:
            return dict(result, stopped='resume interrupted work with a function limit')
        if interrupted:
            result['continuation'] = auto_extend.run(config, limit=limit, refill=False)
            result['dispatched'] = result['continuation']['dispatched']
            if 'stopped' in result['continuation']:
                return dict(result, stopped=result['continuation']['stopped'])
        if not state.get('snapshot') and not interrupted:
            auto_extend.run(config, verify=True)
        if _paused(config):
            return dict(result, stopped='pause file')
        result['repair'] = auto_repair.run(config, 1)
        pool = result['pool'] = auto_discover.run(config, units, limit-result['dispatched'])
        result['dispatched'] += pool['dispatched']
        if 'stopped' in pool:
            return dict(result, stopped=pool['stopped'])
        if result['dispatched'] < limit and not interrupted:
            more = auto_extend.run(config, limit=limit-result['dispatched'], refill=False)
            result['continuation'] = more
            result['dispatched'] += more['dispatched']
            if 'stopped' in more:
                return dict(result, stopped=more['stopped'])
        elif not interrupted:
            result['continuation'] = auto.status(view)
    if _paused(config):
        return dict(result, stopped='pause file')
    outcome = result['production'] = production(config, study, publish, resume)
    if publish and outcome['status'] in ('blocked', 'partial'):
        result['status'] = 'blocked'
    return result
