"""Expose measured direct callees and select fresh work when ordinary offers run out."""
from collections import defaultdict
from hashlib import sha256
import re

from . import auto_slots, build
from .config import ReconError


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
        declaration = auto_slots.declarations(data.decode(), slot, '').splitlines()
        if len(declaration) != 2 or not re.fullmatch(r'[\w:<>, &*~()[\]]{1,320};', declaration[1], re.ASCII):
            return
        return dict(unit=key, declaration=declaration[1], symbol=sid)
    except (KeyError, OSError, ValueError, TypeError, ReconError):
        return


def bind(policy, queues):
    """One pass shares immutable hints only for checked graph neighbours."""
    direct = getattr(policy, 'direct', {})
    if not direct or policy.scope is None or any(q.interrupted or q.replay for q in queues):
        return
    wanted = {s for neighbours in direct.values() for s in neighbours}
    providers = {}
    for q in queues:
        for item in q.plan['pilot']+q.plan['remainder']:
            sid = item['symbol']
            if sid in wanted and (provider := _provider(q, item)):
                providers[sid] = provider
    for q in queues:
        notes = {sid: [providers[s] for s in sorted(direct[sid] & providers.keys())[:4]]
                 for sid in q.rows if sid in direct and q.rows[sid]['state'] == 'different'}
        prior = getattr(q.view, 'exact_callees', {})
        q.view.exact_callees = notes
        if any(prior.get(k, []) != notes.get(k, []) for k in prior.keys() | notes.keys()):
            q.refresh()


def hints(config, item):
    notes = getattr(config, 'exact_callees', {}).get(item['symbol'], [])
    if not notes:
        return ''
    lines = ['// Direct callees with matching bodies. Verify declarations against your own headers.']
    lines.extend('// {symbol} in {unit}  {declaration}'.format(**note) for note in notes)
    return '\n'+'\n'.join(lines)+'\n'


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
    # Scores rank work, never acceptance. Permit a near match with one
    # unresolved site or a small complete call graph with no open sites.
    near = (row.get('percentage') or 0) >= 80 and graph['unresolved'] <= 1
    simple = not graph['unresolved'] and not graph['indirect'] and graph['callees'] <= 2
    if near or simple:
        return (not simple, graph['unresolved'], graph['callees'], -(row.get('percentage') or 0), item['size'], sid)


def replenish(policy, queues):
    """Offer one independent unattempted sibling per stalled file as a last resort."""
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
    return offers
