"""Recheck a substantially better body when ordinary Linux work is exhausted."""
from collections import defaultdict
from hashlib import sha256
import re

from . import auto, auto_plan, auto_repair, comparison
from .config import ReconError
from .util import digest


REASON = 'recheck retained worker improvement'


def _baseline(record, profile, row):
    old = record['baseline']
    if record['profile']['judge_sha256'] == profile['judge_sha256']:
        return old == row
    # A replay can vary anonymous symbol names in the object and diagnostics.
    # Require the same measured facts, dependencies, score and verdict.
    ignored = {'object_sha256', 'diagnostics'}
    return old.keys()-ignored == row.keys()-ignored and all(old[k] == row[k] for k in old.keys()-ignored)


def _prior_context(view, plan, state, item, row, record):
    """Only added slot comments may differ from the worker's actual compiler inputs."""
    from . import auto_reindex
    prior = auto_reindex.original(view, plan, item, record['identity'])
    if not prior:
        return False
    _, old, before = prior
    key = item['unit']
    source = old['units'][key]
    original = before['files'][source]
    if before['files'] != record['inputs'] or state['files'] != before['files'] | {source: row['source_sha256']}:
        return False
    data = (auto_plan.folder(view)/'current'/source).read_bytes()
    if sha256(auto_reindex.strip_extra(data, plan, key)).hexdigest() != original:
        return False
    deps = dict(row['dependencies'])
    path = '/checkout/'+source
    if path in deps:
        if deps[path] != dict(path=path, sha256=row['source_sha256']):
            return False
        deps[path] = dict(path=path, sha256=original)
    return _baseline(record, plan['profile'], dict(row, source_sha256=original, dependencies=deps))


def _read(view, plan, state, item, row, job):
    """Old scores guide selection only. Never transfer a result to the current judge."""
    sid, key = item['symbol'], item['unit']
    best = job['strongest']
    source = plan['units'][key]
    score = best['percentage']
    if (job['symbol'] != sid or job['status'] != 'parked' or not job['worker_inputs']
            or job.get('header_request') or job['retained'] != 'worker' or best['state'] != 'different'
            or row['state'] != 'different' or not 50 <= score < 100 or score-row['percentage'] < 5
            or not any(all(e.get(k) == best[k] for k in ('context', 'candidate', 'report', 'state'))
                       for run in job['runs'] for e in run.get('evidence', ()))):
        return
    if not all(re.fullmatch('[a-f0-9]{64}', best[k]) for k in ('context', 'candidate', 'report')):
        return
    folder = view.root/'state/comparisons'/best['context']
    sample = folder/best['candidate']
    for path in (folder/'baseline.json', sample/'body', sample/'comparison.json'):
        if path.resolve() != path or not path.is_file() or path.stat().st_size > 2**20:
            return
    body, result = auto_repair.saved(view, plan['profile'], item, best)
    record = auto.read(folder/'baseline.json')
    identity = record['identity']
    # A checker upgrade may change the profile fingerprint. Retain the source
    # only if the original, compiler inputs and baseline observation agree.
    prior = identity['description'] != digest(plan['description'])
    if (identity['source'] != source
            or prior and not _prior_context(view, plan, state, item, row, record)
            or not prior and (record['inputs'] != state['files'] or not _baseline(record, plan['profile'], row))
            or any(record['profile'][k] != plan['profile'][k] for k in ('kit', 'language', 'spec'))
            or result['percentage'] != score or not result['diagnostics'].startswith('Original ')
            or re.search(rb'\bvolatile\b', body)
            or comparison.source_inputs(auto_plan.folder(view)/'current') != state['files']):
        return
    return body, result, prior


def eligible(q, item):
    sid = item['symbol']
    try:
        return bool(_read(q.view, q.plan, q.state, item, q.rows[sid], q.state['finished'][sid]))
    except (OSError, KeyError, TypeError, ValueError, AttributeError, RecursionError, ReconError):
        return False


def seed(unit, state, previous):
    """Revalidate after reservation, including on resume, before asking for a fresh comparison."""
    result = _read(unit.config, unit.plan, state, unit.item, unit.before, previous)
    if not result or hasattr(unit, 'prior_body'):
        raise ReconError('changed retained worker inputs')
    body, measured, prior = result
    data = unit.body(body)
    if prior:
        from . import auto_reindex
        data = auto_reindex.strip_extra(data, unit.plan, unit.item['unit'])
    if sha256(data).hexdigest() != measured['source_sha256']:
        raise ReconError('changed retained worker source')
    best = previous['strongest']
    unit.prior_body = (dict(prior=best['context'], sha256=best['candidate']), body)


def replenish(policy, queues, *, single=False):
    """One bounded retry per symbol, one body per owner, least open dependencies first."""
    from . import auto_schedule
    if (getattr(policy, 'profile', {}).get('program') != auto_plan.PROGRAM
            or getattr(policy.config, 'publication_pilot', False)
            or policy.owners is not None or policy.scope is None):
        return {}
    levels = defaultdict(list)
    for q in queues:
        if (q.interrupted or q.replay or not q.state.get('snapshot') or q.plan.get('destructor_family')
                or auto_schedule.compiler_only(q.plan)):
            continue
        for item in q.plan['pilot']+q.plan['remainder']:
            key, sid = item['unit'], item['symbol']
            if (not 0 < item['size'] <= 512 or key not in policy.scope or key in policy.mapped
                    or sid in policy.covered or key in q.plan.get('experiments', {}) or sid in q.plan.get('seeds', {})
                    or sid in q.state.get('retried', {}) or sid in q.deferred
                    or q.blockers.get(sid, {}).get('kind') != 'body'):
                continue
            notes = getattr(q.view, 'exact_callees', {}).get(sid, ())
            pending = auto_schedule._pending(policy, item, notes)
            if pending is None or not 0 <= pending < auto_schedule.HEAVY_DEPENDENCIES or not eligible(q, item):
                continue
            score = q.state['finished'][sid]['strongest']['percentage']
            levels[pending].append((-score, item['size'], sid, key, q))
    for pending in sorted(levels):
        seen, offered = set(), {}
        for _, _, sid, key, q in sorted(levels[pending]):
            if key in seen:
                continue
            seen.add(key)
            q.retained.add(sid)
            q.refresh()
            if any(row['symbol'] == sid for row in q.ready):
                offered[sid] = key
                if single:
                    return offered
        if offered:
            return offered
    return {}
