"""Expose measured direct callees and select fresh work when ordinary offers run out."""
from collections import defaultdict
from hashlib import sha256
import re

from . import auto, auto_published, auto_slots, build, loop
from .config import ReconError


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


def replenish(policy, queues):
    """Offer one unattempted sibling per stalled file as a last resort."""
    if (not getattr(policy, 'direct', None) or policy.scope is None or policy.owners is not None
            or any(q.eligible() for q in queues)):
        return {}
    parked = {sid for q in queues for sid, job in q.state['finished'].items()
              if job.get('status') == 'parked' and q.rows[sid]['state'] != 'exact'
              and sid not in policy.covered}
    candidates = defaultdict(list)
    for q in queues:
        for item in q.plan['pilot']+q.plan['remainder']:
            if score := _candidate(policy, q, item, parked):
                candidates[item['unit']].append(score)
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
        return auto_retained.replenish(policy, queues)
    return offers
