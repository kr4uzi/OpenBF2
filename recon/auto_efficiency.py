"""Read-only accounting for jobs linked to one durable supervisor checkpoint."""
from collections import defaultdict
import math
import re

from . import auto, auto_discover, auto_supervise, loop, workers
from .config import ReconError
from .util import atomic_json, digest


def _read(path):
    if path.resolve() != path:
        raise ReconError('linked supervisor accounting input')
    return auto.read(path) if path.is_file() else None


def _plan_keys(path, current):
    """Accounting only. A replay must not rename earlier claims or worker jobs."""
    data = _read(path/'session-plans.json')
    if data is None and not (path/'session-plans.json').exists():
        return [current]
    if (not isinstance(data, dict) or data.pop('checksum', None) != digest(data)
            or data.get('version') != 1 or data.get('plan') != current
            or not isinstance(data.get('prior'), list) or not data['prior']
            or not all(isinstance(k, str) and re.fullmatch('[0-9a-f]{64}', k) for k in data['prior'])
            or len(set(data['prior']) | {current}) != len(data['prior'])+1):
        raise ReconError('invalid session plan history')
    return [current, *data['prior']]


def migrate_sessions(path, old_plan, new_plan):
    """Record the previous plan keys beside a staged queue, preserving the run verbatim."""
    def population(plan):
        return {i['symbol']: (i.get('unit'), i.get('address'), i.get('size'))
                for i in plan['pilot']+plan['remainder']}

    state = _read(path/'run.json') or {}
    if (old_plan['profile']['program_sha256'] != new_plan['profile']['program_sha256']
            or population(old_plan) != population(new_plan)
            or {'active', 'paused', 'pending', 'pending_type'} & state.keys()):
        raise ReconError('changed population or unfinished session migration')
    old, new = digest(old_plan), digest(new_plan)
    keys = _plan_keys(path, old)
    if old == new:
        return
    if new in keys:
        raise ReconError('repeated session plan')
    record = dict(version=1, plan=new, prior=keys)
    atomic_json(path/'session-plans.json', dict(record, checksum=digest(record)))


def _sessions(config, claims):
    """A retry moves the original report into retried and has a distinct queue key."""
    if not claims:
        return
    symbols = set(claims.values())
    pool = auto_discover.pool(config)/'units'
    root = getattr(config, 'queue_root', config.root/'state')
    for path in (root/'auto', root/'auto-next', *sorted(pool.glob('*'))):
        plan = _read(path/'plan.json')
        if not plan:
            continue
        common = symbols.intersection(i['symbol'] for i in plan['pilot']+plan['remainder'])
        if not common:
            continue
        state = _read(path/'run.json')
        if not state:
            continue
        parents = _plan_keys(path, digest(plan))
        for sid in sorted(common):
            # A parked job and its one permitted retry can straddle a replay.
            original = [p for p in parents if digest([p, sid]) in claims]
            if len(original) > 1:
                raise ReconError('ambiguous supervisor claim')
            retry = state.get('retried', {}).get(sid)
            if retry:
                previous = retry['report']
                queue = retry['queue']
                if not any(queue == digest([p, sid, previous['worker_inputs'], retry['reason']])
                           for p in parents):
                    raise ReconError('inconsistent supervisor retry')
                if original:
                    yield plan, original[0], sid, previous, False
                if digest([queue, sid]) in claims:
                    yield plan, queue, sid, state['finished'].get(sid), True
            elif original:
                yield plan, original[0], sid, state['finished'].get(sid), False


def _jobs(config, plan, queue, sid, result):
    key = loop.session_key(plan['profile']['program_sha256'], sid, True, queue=queue)
    session = _read(config.root/'state/loops'/(key+'.json'))
    saved = session['jobs'] if session else {}
    if (not session and not result) or (
            result and saved != {row['tier']: row['job'] for row in result['runs']}):
        return None
    jobs = []
    for tier, handle in saved.items():
        if not re.fullmatch('[0-9a-f]{64}', handle):
            raise ReconError('invalid supervisor job identifier')
        folder = config.root/'state/jobs'/handle
        if not workers.manifest_path(folder).exists():
            return None
        job = workers.read_job(folder)
        if (digest([key, tier, job['task']['model']]) != handle or job['tier'] != tier
                or job['task']['request']['symbol'] != sid or not job.get('trial')
                or len(job['functions']) != 1):
            raise ReconError('unrelated supervisor job')
        jobs.append(job)
    return jobs


def _number(value):
    if type(value) not in (int, float) or value < 0 or not math.isfinite(value):
        raise ReconError('invalid worker accounting value')
    return value


def _metrics(jobs, incomplete=False):
    """One record per logical request, including calls still awaiting a durable answer."""
    elapsed, costs, truncated, repeated = [], [], [], []
    pending = unknown = commands = attempts = identical = headers = shortened = 0
    for job in jobs:
        function, = job['functions']
        attempts += len(job['results'])
        duplicates = {key for key, row in job['results'].items()
                      if (row.get('evidence') or {}).get('diagnostics', '').endswith(
                          'Identical source already measured. Try a different expression or request a declaration.')}
        identical += len(duplicates)
        number = 0
        for run in job['runs']:
            http = 'key_name' in run
            if run['status'] == 'running':
                pending += int(http)
                continue
            elapsed.append(_number(run['seconds']))
            if not http:
                commands += 1
                continue
            # Single-function chat jobs give each non-header answer a consecutive attempt.
            is_header = function in run.get('header_requests', {})
            headers += int(is_header)
            consumes = not is_header and (run['status'] == 'completed' or run.get('consume_attempt'))
            if consumes:
                number += 1
            short = run['status'] == 'truncated'
            shortened += int(short)
            if run.get('cost') is None or run.get('delivery_uncertain'):
                unknown += 1
                continue
            costs.append(_number(run['cost']))
            if short:
                truncated.append(run['cost'])
            if consumes and f'{function}/{number}' in duplicates:
                repeated.append(run['cost'])
    known = math.fsum(costs)
    return dict(jobs=len(jobs), requests=len(costs)+unknown, pending_requests=pending,
                unknown_cost_requests=unknown, command_runs=commands, worker_seconds=math.fsum(elapsed),
                attempts=attempts, identical_attempts=identical, truncated_requests=shortened,
                header_requests=headers, known_cost_usd=known, known_identical_cost_usd=math.fsum(repeated),
                known_truncated_cost_usd=math.fsum(truncated),
                cost_usd=None if pending or unknown or incomplete else known)


def _report(config, state):
    claims = state.get('claims', {})
    if len(claims) != state.get('dispatched', 0):
        raise ReconError('inconsistent supervisor claims')
    jobs, seen, exact = [], set(), set()
    tiers, tier_exact = defaultdict(list), defaultdict(set)
    finished = retries = parked = 0
    for plan, queue, sid, result, retry in _sessions(config, claims):
        key = digest([queue, sid])
        if key in seen or claims[key] != sid:
            raise ReconError('ambiguous supervisor claim')
        group = _jobs(config, plan, queue, sid, result)
        if group is None:
            continue
        seen.add(key)
        retries += int(retry)
        accepted = result and result['status'] == 'exact'
        if result:
            finished += 1
            parked += int(result['status'] == 'parked')
            if accepted:
                exact.add(sid)
        for job in group:
            jobs.append(job)
            tiers[job['tier']].append(job)
            if accepted and any((v.get('evidence') or {}).get('state') == 'exact' for v in job['results'].values()):
                tier_exact[job['tier']].add(sid)
    unresolved = len(claims)-len(seen)
    totals = _metrics(jobs, incomplete=bool(unresolved))
    units = len(auto_supervise.published(config, state))
    cost, known = totals['cost_usd'], totals['known_cost_usd']
    return dict(status=state.get('status', 'absent'), passes=state.get('passes', 0),
                activity=state.get('activity'), pilot=state.get('pilot'),
                stopped=state.get('stopped') or state.get('reason'),
                claims=len(claims), unresolved_claims=unresolved,
                retry_claims=retries, finished_claims=finished, parked_claims=parked, exact_functions=len(exact),
                accepted_units=units, partial_units=len(state.get('partial_units', [])),
                unfinished_claims=len(seen)-finished,
                cost_per_exact_function_usd=cost/len(exact) if exact and cost is not None else None,
                cost_per_accepted_unit_usd=cost/units if units and cost is not None else None,
                known_cost_per_exact_function_usd=known/len(exact) if exact else None,
                known_cost_per_accepted_unit_usd=known/units if units else None,
                tiers={k: dict(_metrics(v), exact_functions=len(tier_exact[k])) for k, v in tiers.items()},
                **totals)


def _production(config):
    """Last validated dashboard totals, independent of this run's worker claims."""
    from . import auto_plan, progress, progress_inventory
    path = config.root/progress.DATA
    if not path.exists():
        return None
    try:
        if path.resolve() != path:
            return None
        inventory = {r['program']: r for r in progress_inventory.inventory(config)}
        records, _ = progress.read(config, inventory)
        record = records.get(auto_plan.PROGRAM)
        if record:
            measured = record['match']
            return dict(program=auto_plan.PROGRAM, day=record['day'],
                        exact_functions=measured['functions']['exact'], exact_bytes=measured['bytes']['exact'],
                        complete_units=measured['units']['complete'], partial_units=measured.get('partial_units'))
    except (OSError, KeyError, ValueError, TypeError, AttributeError, ReconError):
        # An unavailable or inconsistent dashboard must not obscure job costs.
        return None


def report(config):
    """Use engine manifests directly, without adding their usage-log copies a second time."""
    from . import auto_attribution
    try:
        state = auto_supervise._read(auto_supervise._path(config))
        result = _report(config, state)
        result['production'] = _production(config)
        result['attribution'] = auto_attribution.report(config, state=state, compact=True)
        return result
    except (OSError, KeyError, ValueError, TypeError, AttributeError, OverflowError):
        raise ReconError('malformed supervisor accounting inputs') from None
