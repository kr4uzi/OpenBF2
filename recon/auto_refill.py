"""Expose measured direct callees and select fresh work when ordinary offers run out."""
from collections import defaultdict
from hashlib import sha256
import re

from . import auto, auto_published, auto_slots, build, loop
from .config import ReconError
from .output import status as log


def _declaration(data, slot, key, sid):
    lines = auto_slots.declarations(data.decode(), slot, '').splitlines()
    if len(lines) == 2 and re.fullmatch(r'[\w:<>, &*~()[\]]{1,320};', lines[1], re.ASCII):
        return dict(unit=key, declaration=lines[1], symbol=sid)


def _provider(queue, item):
    """Recover a declaration from the exact compiled source, never from a worker response."""
    sid, key = item['symbol'], item['unit']
    row = queue.rows[sid]
    if (row['state'] != 'exact' or not queue.state.get('snapshot') or queue.interrupted or queue.replay
            or key in queue.plan.get('experiments', {}) or key not in queue.policy.scope):
        return
    try:
        path = queue.plan['units'][key]
        slot = queue.plan['description']['units'][key]['bodies'][sid]
        root = queue.root/'current'
        source = build.tree_path(root, path)
        if (source.resolve() != source or not source.is_file() or source.stat().st_size > 1024*1024
                or queue.policy.scope[key] != path
                or row['source_sha256'] != queue.state['files'][path]
                or build.dependency_hashes(root, row['dependencies']) != row['dependencies']):
            return
        data = source.read_bytes()
        if sha256(data).hexdigest() != row['source_sha256']:
            return
        return _declaration(data, slot, key, sid)
    except (KeyError, OSError, ValueError, TypeError, ReconError):
        return


def _production(policy, wanted):
    """Use only covered callees whose current source and mapping still agree."""
    candidates = wanted & policy.covered.keys()
    if not candidates or not hasattr(policy, 'sources'):
        return {}
    try:
        path = build.description_path(policy.config, policy.profile['program'])
        records = build.validate_description(auto.read(path))['units']
        if auto_published.covered(policy.config, policy.profile) != policy.covered:
            return {}
    except (OSError, ValueError, KeyError, TypeError, ReconError):
        return {}
    result = {}
    for sid in candidates:
        try:
            key = policy.covered[sid]
            record = records[key]
            source = record['source']
            slot = record['bodies'][sid]
            data = policy.sources[source]
            if (record != policy.partial.get(key, policy.mapped.get(key)) or record['kind'] != 'source'
                    or sid in record.get('partial', {})
                    or not source.startswith('src/') or len(data) > 1024*1024
                    or sha256(data).hexdigest() != policy.live[source]
                    or build.tree_path(policy.config.root, source).read_bytes() != data):
                continue
            if declaration := _declaration(data, slot, key, sid):
                result[sid] = declaration
        except (OSError, ValueError, KeyError, TypeError, ReconError):
            continue
    return result


def bind(policy, queues):
    """One pass shares immutable hints only for checked graph neighbours."""
    direct = getattr(policy, 'direct', {})
    if not direct and not any(getattr(q.view, 'exact_callees', {}) for q in queues):
        return
    if policy.scope is None or any(q.interrupted or q.replay for q in queues):
        return
    wanted = {s for neighbours in direct.values() for s in neighbours}
    providers = {}
    for q in queues:
        for item in q.plan['pilot']+q.plan['remainder']:
            sid = item['symbol']
            if sid in wanted and (provider := _provider(q, item)):
                providers[sid] = provider
    # The isolated source can lag a production repair. Publishing a callee
    # already present in the packet supplies no additional retry evidence.
    providers.update(_production(policy, wanted-providers.keys()))
    for q in queues:
        notes = {sid: [providers[s] for s in sorted(direct[sid] & providers.keys())[:4]]
                 for sid in q.rows if sid in direct and q.rows[sid]['state'] == 'different'}
        prior = getattr(q.view, 'exact_callees', {})
        q.view.exact_callees = notes
        if any(prior.get(k, []) != notes.get(k, []) for k in prior.keys() | notes.keys()):
            q.refresh()
    from .auto_schedule import family_history
    family_history(policy, queues)


def hints(config, item):
    notes = getattr(config, 'exact_callees', {}).get(item['symbol'], [])
    if not notes:
        return ''
    lines = ['// Direct callees with matching bodies. Verify declarations against your own headers.']
    lines.extend('// {symbol} in {unit}  {declaration}'.format(**note) for note in notes)
    return '\n'+'\n'.join(lines)+'\n'


def _low_yield(q, key):
    """Count stalled comparisons in this file only, using the best measured result."""
    stalled = 0
    for sid in q.holds.get(key, ()):
        job = q.state['finished'][sid]
        start = job.get('baseline_percentage')
        best = (job.get('best') or {}).get('percentage')
        if start is None or best is None:
            continue
        score = max(start, best, q.rows[sid].get('percentage') or 0)
        if score < 25 and score-start < 5:
            stalled += 1
    return stalled >= 3


def _candidate(policy, q, item, parked):
    sid, key = item['symbol'], item['unit']
    row = q.rows[sid]
    if (len(q.holds.get(key, ())) < 2 or sid in q.state['finished'] or row['state'] != 'different'
            or not q.deferred.get(sid, '').startswith('waiting for parked functions ')
            or key not in policy.scope or key in policy.mapped or sid in policy.covered
            or key in q.plan.get('experiments', {}) or q.plan.get('destructor_family')):
        return
    graph = policy.graph.get(sid)
    if (not graph or graph['truncated'] or sid not in policy.direct or policy.direct[sid] & parked):
        return
    from .auto_schedule import independent, sample_body
    notes = getattr(q.view, 'exact_callees', {}).get(sid, ())
    percent = row.get('percentage') or 0
    near = percent >= 80 and graph['unresolved'] <= 1
    if _low_yield(q, key) and not near and not independent(policy, sid, notes):
        q.deferred[sid] = 'waiting for stronger evidence after low-scoring sibling trials'
        return
    close = getattr(policy, 'near_match_attempts', 0) and loop.near_match(row)
    if getattr(policy, 'random_seed', None) is not None:
        sample = sample_body(policy, item, notes)
        return (bool(sample.get('parked_owners')), sample['group'], not close, sample['body'], sid)
    # A virtual call can remain unresolved even when its class and
    # declaration are available. Offer a short measured sibling after
    # closed graphs and near matches, never a previously failed body.
    simple = not graph['unresolved'] and not graph['indirect'] and graph['callees'] <= 2
    sites = max(graph['unresolved'], graph['indirect'])
    short = (0 < item['size'] <= 512 and 0 < percent < 100 and graph['callees'] <= 2
             and (sites <= 1 or sites == 2 and (percent >= 25 or graph['ghidra'])))
    if simple or near or short:
        return (not close, not simple, not near, sites, graph['callees'], -percent, item['size'], sid)


def _caller(policy, queues, parked):
    """Try one fresh caller when only the implementation of its callee is parked.

    The caller has already compiled against the declaration. Leave that declaration,
    the failed body and its retry history alone. A header or data issue still blocks.
    """
    if getattr(policy.config, 'publication_pilot', False) or any(q.eligible() for q in queues):
        return {}
    bodies = set()
    for q in queues:
        for sid in parked.intersection(q.rows):
            job = q.state['finished'].get(sid, {})
            if (job.get('status') == 'parked' and job.get('symbol') == sid and not job.get('header_request')
                    and q.rows[sid]['state'] == 'different' and sid not in q.deferred
                    and q.blockers.get(sid, {}).get('kind') == 'body'):
                bodies.add(sid)
    candidates = []
    for q in queues:
        for item in q.plan['pilot'] + q.plan['remainder']:
            sid, key = item['symbol'], item['unit']
            graph = policy.graph.get(sid)
            direct = policy.direct.get(sid, ())
            if (not graph or graph['truncated'] or graph['callees'] != 1
                    or len(direct) != 1 or bodies.isdisjoint(direct) or not 0 < item['size'] <= 512
                    or not q.deferred.get(sid, '').startswith('waiting for parked functions ')):
                continue
            percent = q.rows[sid].get('percentage') or 0
            sites = max(graph['unresolved'], graph['indirect'])
            near = 80 <= percent < 100 and sites <= 1
            if not near and not (item['size'] <= 128 and 20 <= percent < 100 and sites == 0):
                continue
            if _candidate(policy, q, item, parked - direct):
                candidates.append(((not near, sites, -percent, item['size'], sid), q))
    return _one(policy, candidates)


def _one(policy, candidates):
    """Stop at the best admissible sibling when a single slot is open."""
    for score, q in sorted(candidates, key=lambda pair: pair[0]):
        sid = score[-1]
        policy.refill = {sid}
        q.refresh()
        for row in q.ready:
            if row['symbol'] == sid and row.get('refill'):
                return {sid: row['unit']}
    policy.refill = set()
    return {}


def replenish(policy, queues, *, image=None):
    """Retain the pass report so a withdrawn offer and its replacement are both visible."""
    policy.refill_offers = _offers(policy, queues, image)
    return policy.refill_offers


def replace(queues, image):
    """Refill a wave withdrawn by local checks before a worker was reserved."""
    policy = queues[0].policy
    previous = getattr(policy, 'refill_offers', None)
    budget = getattr(policy, 'emission_budget', None)
    if (not previous or not budget or not budget.replacements or image is None
            or getattr(policy.config, 'publication_pilot', False)
            or getattr(getattr(policy, 'recompilations', None), 'pending', False)
            or any(q.settling or auto.paused(q.view) for q in queues)):
        return False
    remaining = getattr(queues[0].view, 'automatic_remaining', None)
    if remaining and remaining() <= 0:
        return False
    offers = _offers(policy, queues, image, set(previous.values()))
    if not offers:
        return False
    # The replacement must go through the ordinary selection and emission
    # checks, even when the previous wave consumed its position sweep.
    budget.replacements -= 1
    budget.probes = max(1, budget.probes)
    previous.update(offers)
    log('Replacing withdrawn offer with', *offers, flush=True)
    return True


def _offers(policy, queues, image, excluded=()):
    """Offer one unattempted sibling per stalled file as a last resort."""
    if (not getattr(policy, 'direct', None) or policy.scope is None or policy.owners is not None
            or any(q.eligible() for q in queues)):
        return {}
    parked = {sid for q in queues for sid, job in q.state['finished'].items()
              if job.get('status') == 'parked' and q.rows[sid]['state'] != 'exact'
              and sid not in policy.covered}
    # Keep parked dependencies from the entire population. Only independent
    # queues can replace withdrawn offers, and each can be selected once.
    if excluded:
        queues = [q for q in queues if excluded.isdisjoint(q.plan['units'])]
    from . import auto_predecessors
    candidates = defaultdict(list)
    for q in queues:
        predecessors = auto_predecessors.demand(q)
        for item in q.plan['pilot']+q.plan['remainder']:
            if score := _candidate(policy, q, item, parked):
                # Preserve near-match and independence safeguards before breaking ties by file order.
                weight = -predecessors.get(item['symbol'], 0)
                candidates[item['unit']].append((*score[:3], weight, *score[3:]))
    # A replacement has a single position sweep. Never authorize a second
    # fallback on the strength of the first one's local check.
    if excluded:
        by_unit = {k: q for q in queues for k in q.plan['units']}
        offers = _one(policy, [(min(scores), by_unit[key]) for key, scores in candidates.items()])
    else:
        policy.refill = {min(scores)[-1] for scores in candidates.values()}
        offers = {}
        for q in queues:
            if not policy.refill.isdisjoint(q.rows):
                q.refresh()
                for row in q.ready:
                    if row['symbol'] in policy.refill:
                        offers[row['symbol']] = row['unit']
    if not offers:
        from . import auto_retained
        offers = auto_retained.replenish(policy, queues, single=bool(excluded))
    if not offers and image is not None:
        from . import auto_guided
        offers = auto_guided.replenish(policy, queues, image, single=bool(excluded))
    return offers or _caller(policy, queues, parked)
