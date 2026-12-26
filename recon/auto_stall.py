"""Classify idle Linux work and bound alternative tooling reviews between production gains."""
from collections import Counter

from .config import ReconError


def backlog(units):
    """Count mutually exclusive scheduler dispositions, never production bytes."""
    counts = Counter()
    for unit in units.values():
        for row in unit['functions']:
            if row.get('covered') or row['state'] == 'exact':
                continue
            if row.get('context'):
                kind = 'register context'
            elif row.get('priority') is not None:
                kind = 'ready'
            elif row['state'] in ('build blocked', 'unmeasured'):
                kind = row['state']
            elif row.get('deferred'):
                kind = 'deferred'
            else:
                kind = row.get('blocker') or 'unsupported'
            counts[kind] += 1
    return dict(counts)


def diagnosis(last):
    ledger, issues = last.get('ledger') or {}, last.get('issues') or {}
    backlog = ledger.get('backlog', {})
    waiting = issues.get('repair_tasks', {}).get('waiting', 0)
    exhausted = not (ledger.get('ready') or ledger.get('admissions'))
    dependencies = sum(backlog.get(k, 0) for k in ('type', 'dispatch', 'data', 'dependency'))
    routes = []
    if ledger.get('weak_tasks') or last.get('blocked_owners'):
        routes.append('binding and provider comparisons')
    if dependencies or waiting:
        routes.append('shared declarations and storage')
    if backlog.get('register context') or ledger.get('context_dependent'):
        routes.append('earlier definitions and file order')
    if last.get('blocked_files') or exhausted:
        routes.append('admission and build failures')
    if backlog.get('body'):
        routes.append('saved body replay and evidence')
    return dict(no_ready_work=exhausted, unhandled_repairs=waiting, dependencies=dependencies,
                unchanged_owner_trials=last.get('blocked_owners', 0), backlog=backlog,
                strategies=routes)


def review(state, previous, verified):
    """Offer up to three distinct approaches. Only verified production gains reset the limit."""
    if state.get('status') != 'idle' or 'before' in state:
        raise ReconError('review requires a settled idle supervisor')
    run = state['attribution']['run']
    if (not run or type(verified) is not int or verified < 0
            or not isinstance(previous, dict)):
        raise ReconError('invalid idle review inputs')
    seen = []
    if previous.get('run') == run and 'verified_bytes' in previous:
        if verified < previous['verified_bytes']:
            raise ReconError('production evidence regressed during review')
        if verified == previous['verified_bytes']:
            seen = previous['strategies']
            if not isinstance(seen, list) or not all(isinstance(s, str) for s in seen):
                raise ReconError('invalid prior review history')
    analysis = diagnosis(state.get('last', {}))
    choices = [s for s in analysis['strategies'] if s not in seen]
    if len(seen) >= 3 or not choices:
        return None
    return dict(run=run, verified_bytes=verified, strategies=[*seen, choices[0]], focus=choices[0])
