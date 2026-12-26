"""Read-only job accounting and production observations at supervisor checkpoints."""
from collections import defaultdict
import math
import re
import time

from . import auto, auto_discover, auto_retries, auto_supervise, loop, workers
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
    _write_keys(path, keys, new)


def _write_keys(path, keys, new):
    if new in keys:
        raise ReconError('repeated session plan')
    record = dict(version=1, plan=new, prior=keys)
    atomic_json(path/'session-plans.json', dict(record, checksum=digest(record)))


def extend_sessions(parent, staged, old, new, state):
    """Keep debits on their original keys, including retries made before a judge change."""
    record = new['extension_retry']
    if (record['plan'] != digest(old) or record['state'] != digest(state)
            or record['parent'] != parent.name or old['profile'] != new['profile']
            or old['pilot'] or new['pilot'] or new['remainder'][:len(old['remainder'])] != old['remainder']
            or sorted(i['symbol'] for i in new['remainder'][len(old['remainder']):]) != record['added']
            or {'active', 'paused', 'pending', 'pending_type'} & state.keys()):
        raise ReconError('inconsistent expanded session')
    keys = _plan_keys(parent, record['plan'])
    for sid in state.get('retried', {}):
        auto_retries.validate(auto_retries.history(state, sid), sid, keys)
    _write_keys(staged, keys, digest(new))


def _superseded(pool):
    """A verified expansion has inherited all the jobs of its immutable parent."""
    from . import auto_reindex
    for child in pool.glob('*'+auto_reindex.SUFFIX):
        plan = _read(child/'plan.json')
        parent, old, before = auto_reindex.predecessor(child, plan)
        keys = _plan_keys(child, digest(plan))
        after = _read(child/'run.json')
        if (not set(_plan_keys(parent, digest(old))).intersection(keys[1:]) or not after
                or any(any(job not in auto_retries.reports(after, sid)
                           for job in auto_retries.reports(before, sid))
                       for sid in before['finished'].keys() | before.get('retried', {}).keys())):
            raise ReconError('lost expanded worker history')
        yield parent


def _sessions(config, claims):
    for plan, queue, sid, result, reason in _records(config, claims):
        yield plan, queue, sid, result, reason is not None


def _records(config, claims):
    """A retry moves the original report into retried and has a distinct queue key."""
    if not claims:
        return
    symbols = set(claims.values())
    pool = auto_discover.pool(config)/'units'
    root = getattr(config, 'queue_root', config.root/'state')
    superseded = set(_superseded(pool))
    for path in (root/'auto', root/'auto-next', *sorted(pool.glob('*'))):
        if path in superseded:
            continue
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
            # A parked job and subsequent retries can straddle plan migrations.
            original = [p for p in parents if digest([p, sid]) in claims]
            if len(original) > 1:
                raise ReconError('ambiguous supervisor claim')
            retries = list(reversed(auto_retries.history(state, sid)))
            auto_retries.validate(retries, sid, parents)
            reports = [r['report'] for r in retries] + [state['finished'].get(sid)]
            if original:
                yield plan, original[0], sid, reports[0], None
            for retry, report in zip(retries, reports[1:]):
                if digest([retry['queue'], sid]) in claims:
                    yield plan, retry['queue'], sid, report, retry['reason']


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


def _instruction_retries(rows):
    """Credit each function once, against the locally remeasured seed and current source."""
    gains, exact, jobs = {}, set(), []
    unresolved = unfinished = unmeasured = 0
    for sid, report, group in rows:
        if group is None:
            unresolved += 1
            continue
        jobs.extend(group)
        if not report:
            unfinished += 1
            continue
        # The highest raw percentage (best) can have lost verified unit facts.
        # Only loop.retained's worker choice survived the regression check.
        seed = report.get('instruction_retry') or {}
        kept = report.get('strongest') or {}
        if (seed.get('baseline_percentage') is None or seed.get('seed_percentage') is None
                or kept.get('percentage') is None):
            unmeasured += 1
            continue
        if (report.get('retained') != 'worker' or kept.get('regressions')
                or kept.get('state') not in ('different', 'exact')):
            continue
        baseline = _number(seed['baseline_percentage'])
        local = _number(seed['seed_percentage'])
        score = _number(kept['percentage'])
        if max(baseline, local, score) > 100:
            raise ReconError('invalid instruction retry percentage')
        delta = score-max(baseline, local)
        if delta > 0:
            gains[sid] = max(gains.get(sid, 0), delta)
        if report['status'] == kept['state'] == 'exact':
            exact.add(sid)
    metrics = _metrics(jobs, incomplete=bool(unresolved))
    return dict(claims=len(rows), unresolved_claims=unresolved, unfinished_claims=unfinished,
                finished_claims=len(rows)-unresolved-unfinished, unmeasured_claims=unmeasured,
                improved_functions=len(gains), percentage_points_gained=round(math.fsum(gains.values()), 6),
                exact_functions=len(exact), **{k: metrics[k] for k in (
                    'attempts', 'requests', 'pending_requests', 'unknown_cost_requests', 'known_cost_usd', 'cost_usd')})


def _report(config, state):
    claims = state.get('claims', {})
    if len(claims) != state.get('dispatched', 0):
        raise ReconError('inconsistent supervisor claims')
    jobs, seen, exact = [], set(), set()
    tiers, tier_exact = defaultdict(list), defaultdict(set)
    finished = retries = parked = 0
    guided = []
    for plan, queue, sid, result, reason in _records(config, claims):
        key = digest([queue, sid])
        if key in seen or claims[key] != sid:
            raise ReconError('ambiguous supervisor claim')
        group = _jobs(config, plan, queue, sid, result)
        if reason is not None:
            from . import auto_guided
            if reason == auto_guided.REASON:
                guided.append((sid, result, group))
        if group is None:
            continue
        seen.add(key)
        retries += int(reason is not None)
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
    if guided:
        totals['instruction_retries'] = _instruction_retries(guided)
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
            return dict(program=auto_plan.PROGRAM, day=record['day'], judge=record['judge'],
                        program_sha256=measured['program_sha256'],
                        exact_functions=measured['functions']['exact'], exact_bytes=measured['bytes']['exact'],
                        complete_units=measured['units']['complete'], partial_units=measured.get('partial_units'))
    except (OSError, KeyError, ValueError, TypeError, AttributeError, ReconError):
        # An unavailable or inconsistent dashboard must not obscure job costs.
        return None


def throughput(before, after):
    """Compare two production observations with Unix timestamps in seconds.

    The counters are cumulative dashboard totals, never sums of candidate
    sizes or job outcomes. Missing evidence is distinct from a measured zero.
    """
    from .auto_plan import PROGRAM
    unknown = dict(verified_bytes_per_hour=None, verified_functions_per_hour=None,
                   verified_bytes_gained=None, verified_functions_gained=None,
                   elapsed_seconds=None, started=None, ended=None)
    counters = ('exact_bytes', 'exact_functions')
    for row in (before, after):
        if (not isinstance(row, dict) or row.get('program', PROGRAM) != PROGRAM
                or row.get('scope', 'production') != 'production'
                or type(row.get('timestamp')) not in (int, float)
                or not 0 <= row['timestamp'] < 10**12
                or any(type(row.get(k)) is not int or not 0 <= row[k] < 2**63 for k in counters)):
            return unknown
    if any(before.get(k) != after.get(k) for k in ('program_sha256', 'judge', 'run')):
        return unknown
    seconds = after['timestamp']-before['timestamp']
    size, functions = (after[k]-before[k] for k in counters)
    if seconds <= 0 or min(size, functions) < 0:
        return unknown
    rates = [n*3600/seconds for n in (size, functions)]
    if not all(map(math.isfinite, rates)):
        return unknown
    return dict(verified_bytes_per_hour=round(rates[0], 6), verified_functions_per_hour=round(rates[1], 6),
                verified_bytes_gained=size, verified_functions_gained=functions,
                elapsed_seconds=seconds, started=before['timestamp'], ended=after['timestamp'])


def observe(config, state, window):
    """Keep only two samples for this invocation. Resuming starts a new clock."""
    from . import auto_attribution, auto_dashboard
    try:
        run = state['attribution']['run']
        path = auto_attribution._path(config, run, 'throughput.json')
        # A pending installation may still contain the prior dashboard.
        current = None if (config.root/auto_dashboard.INTENT).exists() else _production(config)
        sample = dict(current, timestamp=time.time()) if current else None
        if not window and sample:
            window.extend((sample, sample))
        elif window and sample != window[-1]:
            if throughput(window[-1], sample)['elapsed_seconds'] is None:
                # Never bridge a missing or regressing intermediate checkpoint.
                window[0] = None
            window[-1] = sample
        record = dict(run=run, status=state['status'], passes=state['passes'],
                      first=window[0] if window else None, last=sample)
        atomic_json(path, dict(record, checksum=digest(record)))
    except Exception:
        # Optional analytics cannot interrupt a publication or change its result.
        window[:] = [None, None]


def _window(config, state, current):
    from . import auto_attribution, build
    unknown = throughput(None, None)
    if not current or 'attribution' not in state:
        return unknown
    try:
        run = state['attribution']['run']
        row = _read(auto_attribution._path(config, run, 'throughput.json'))
        if (not row or row.pop('checksum') != digest(row) or row['run'] != run
                or row['status'] != state['status'] or row['passes'] != state['passes']
                or current['judge'] != build.judge_hash() or not row['last']
                or row['last'] != dict(current, timestamp=row['last']['timestamp'])):
            return unknown
        return throughput(row['first'], row['last'])
    except auto_attribution._ERRORS:
        return unknown


def report(config):
    """Use engine manifests directly, without adding their usage-log copies a second time."""
    from . import auto_attribution
    try:
        state = auto_supervise._read(auto_supervise._path(config))
        result = _report(config, state)
        result['production'] = _production(config)
        result['production_window'] = _window(config, state, result['production'])
        result['verified_bytes_per_hour'] = result['production_window']['verified_bytes_per_hour']
        result['attribution'] = auto_attribution.report(config, state=state, compact=True)
        if 'exploration' in state:
            from . import auto_attribution_production, auto_explore
            history = state['exploration']
            result['file_exploration'] = dict(private=auto_explore.summary(history),
                verified_new_bytes=auto_explore.production(
                    history, auto_attribution_production.events(config, state['attribution']['run'])))
        # Reuse the last pass instead of loading the image and scanning the experiment store here.
        last = state.get('last')
        console = last.get('console') if isinstance(last, dict) else None
        keys = ('batches', 'measured', 'remaining', 'failed', 'classes', 'exact_functions', 'exact_bytes')
        if (isinstance(console, dict) and console.get('scope') == 'private'
                and all(type(console.get(k)) is int and console[k] >= 0 for k in keys)):
            result['console_experiment'] = dict(
                scope='private', checkpoint=state.get('passes'), measured_batches=console['measured'],
                batches=console['batches'], failed_batches=console['failed'], remaining=console['remaining'],
                tested_properties=console['classes'], matched_methods=console['exact_functions'],
                summed_method_bytes=console['exact_bytes'], dashboard_command='python3 -m recon auto console --dashboard')
        return result
    except (OSError, KeyError, ValueError, TypeError, AttributeError, OverflowError):
        raise ReconError('malformed supervisor accounting inputs') from None
