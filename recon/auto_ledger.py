"""Private scheduling evidence. Never read a saved rank as proof of a match."""
from . import auto_evidence, auto_pilot, auto_schedule
from .util import atomic_json, digest


PATH = auto_evidence.FOLDER+'/ledger.json'


def _pilot_remaining(config):
    """Show the current pass or the next resume without altering a reservation."""
    if hasattr(config, 'publication_pilot'):
        return config.pilot_remaining if config.publication_pilot else 0
    from . import auto_supervise
    state = auto_supervise._read(auto_supervise._path(config))
    prior = state.get('pilot')
    if not prior:
        return auto_pilot.BUDGET
    if prior.get('status') == 'passed':
        return 0
    pilot = auto_pilot.start(prior)
    remaining = pilot['limit']-pilot['used']
    if state['status'] in ('blocked', 'running', 'paused'):
        remaining = min(remaining, state['options']['limit']-state['dispatched'])
    return max(0, remaining)


def index(policy, plans, *, prepare=False):
    """Share the same verified evidence between the queue and its preview."""
    from . import auto_graph
    items = [item for plan in plans for item in plan['pilot']+plan['remainder']]
    summary = {}
    if prepare:
        summary = auto_graph.prepare(policy.config, policy.profile, items, limit=1024)
    policy.direct = {}
    policy.graph = auto_graph.signals(policy.config, policy.profile, items, direct=policy.direct)
    run = getattr(policy.config, 'data', {}).get('run', {})
    seed = run.get('random_seed')
    attempts = run.get('near_match_attempts', 0)
    policy.near_match_attempts = 0
    if seed is not None or attempts:
        pilot = getattr(policy.config, 'publication_pilot', None)
        if pilot is None:
            pilot = _pilot_remaining(policy.config) > 0
        policy.random_seed = None if pilot else seed
        if not pilot and attempts and 'large' in policy.config.data.get('tiers', {}):
            policy.near_match_attempts = attempts
        if not pilot and seed is not None:
            from . import auto_header_pool
            policy.observed_headers = auto_header_pool.observed(policy.config, policy.profile)
    return summary


def snapshot(config, policy, queues, drafts, order, index):
    """Include unbuilt and blocked owners so absent evidence stays visible."""
    units = {}
    ready = sorted((item for q in queues for item in q.ready), key=auto_schedule.rank)
    priorities = {item['symbol']: (n, item) for n, item in enumerate(ready, 1)}
    admissions = [u for u in order if u in drafts and not any(u in q.plan['units'] for q in queues)]

    def record(key, plan, queue):
        members = [i for i in plan['pilot']+plan['remainder'] if i['unit'] == key]
        rows = []
        for item in members:
            sid = item['symbol']
            priority, offer = priorities.get(sid, (None, {}))
            row = dict(symbol=sid, size=item['size'], graph=policy.graph.get(sid), priority=priority)
            if offer:
                row['ranking'] = {k: offer[k] for k in (
                    'remaining', 'unit_gaps', 'unverified', 'unresolved', 'headers', 'calls', 'parked_siblings',
                    'correspondence', 'type_consumers', 'issue_impact', 'refill', 'retry', 'independent',
                    'sample', 'compiled_headers', 'near_match_attempts') if k in offer}
            if queue is None:
                row['state'] = 'unmeasured' if key in admissions else 'build blocked'
            else:
                result = queue.rows[sid]
                row.update(state=result['state'], percentage=result.get('percentage'),
                           blocker=queue.blockers.get(sid, {}).get('kind'), deferred=queue.deferred.get(sid),
                           covered=policy.covered.get(sid) == key)
            rows.append(row)
        unit = dict(source=plan['units'][key], mapped=key in policy.mapped, needed_by=policy.providers.get(key, []),
                    partial=key in getattr(policy, 'partial', {}), functions=rows, measured=bool(queue))
        if queue and rows:
            unit.update(auto_schedule.completion([queue.rows[i['symbol']] for i in members],
                                                 hint=queue.state.get('unit_counts', {}).get(key)))
            unit['checkpoint'] = queue.state.get('snapshot')
        units[key] = unit

    for q in queues:
        for key in q.plan['units']:
            record(key, q.plan, q)
    for key, (plan, _) in drafts.items():
        if key not in units:
            record(key, plan, None)
    observed = [r['graph'] for u in units.values() for r in u['functions'] if r['graph'] is not None]
    counts = dict(units=len(units), functions=sum(len(u['functions']) for u in units.values()),
                  graphs=len(observed), ghidra=sum(v['ghidra'] for v in observed),
                  ready=len(ready), admissions=len(admissions))
    budget = _pilot_remaining(config)
    if getattr(policy, 'random_seed', None) is not None:
        counts['random_seed'] = policy.random_seed
        counts['compiled_headers'] = len(getattr(policy, 'observed_headers', {}))
    doc = dict(version=1, program=policy.profile['program'], program_sha256=policy.profile['program_sha256'],
               production=digest(policy.live), summary=counts, units=units, admissions=admissions,
               pilot_remaining=budget, pilot_candidate=auto_pilot.choose(
                   ready, budget, mapped=policy.mapped, providers=policy.providers),
               ready=[r['symbol'] for r in ready], replay=[q.replay for q in queues if q.replay])
    if hasattr(policy, 'inventory_inputs'):
        from . import auto_symbols
        image, catalog = policy.inventory_inputs
        counts['inventory'] = auto_symbols.record(config, policy.profile, image, catalog, units)
    atomic_json(auto_evidence._path(config, PATH), dict(doc, checksum=digest(doc)))
    return dict(path=PATH, summary=counts, pilot_remaining=budget,
                pilot_candidate=doc['pilot_candidate'], index={k: index[k] for k in
                ('status', 'indexed', 'failed', 'reused', 'deferred') if k in index},
                next=[{k: r.get(k) for k in ('symbol', 'unit', 'source', 'remaining', 'unit_gaps',
                                               'needed_by', 'parked_siblings', 'graph')} for r in ready[:10]])
