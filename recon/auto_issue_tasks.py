"""Bounded local declaration tasks. A blocked trial can identify a storage dependency."""
from hashlib import sha256

from match import Unusable
from . import (auto, auto_blockers, auto_event_family as family, auto_issue_replay, auto_repair,
               auto_returns, auto_type_plan, auto_type_shared, build, comparison)
from .config import ReconError
from .util import atomic_json, digest


_LABELS = {
    'dice::hfe::gameEventTypeIdBitCount()': 'event-registry-width',
    'dice::hfe::GameEvent::executeClient()': 'event-client-return',
    'dice::hfe::IID_IGameServer': 'external-interface-id',
}


def _header(kind):
    if kind in (family.READ, family.DECODE):
        return family.serial.STREAM
    return 'src/Core/Ids.h' if kind == 'external-interface-id' else auto_returns.BASE


def _key(kind, plan, item, row):
    # Each supported proposal edits one isolated owner. Unrelated jobs, the
    # queue snapshot, new waiters and worker messages cannot renew this turn.
    # Revisit only clients with an additional peer declaration or a
    # reviewed external ID load, the two changed declaration projections.
    dependencies = row['dependencies']
    method = auto_returns.METHOD.fullmatch(item.get('prototype', ''))
    updated = kind == family.CLIENT and (
        sum(name.endswith('Event.h') for name in dependencies) > 2
        or method and method[1] in family.CLIENT_IDS and '/checkout/src/Core/Ids.h' in dependencies)
    return digest(['shared-declaration', 2 if updated else 1, kind, plan['profile'], item, dependencies])


def _receipt(state, kind, plan, item, row):
    """An older storage lead still refers to the same measured inputs."""
    key = _key(kind, plan, item, row)
    trials = state.get('type_trials', {})
    if kind == family.CLIENT and key not in trials:
        prior = digest(['shared-declaration', 1, kind, plan['profile'], item, row['dependencies']])
        if trials.get(prior, {}).get('storage'):
            return prior, trials[prior]
    return key, trials.get(key)


def tasks(board):
    """Require a current compiler receipt and, for shared event methods, multiple owners."""
    policy = board.policy
    for group in board.issues:
        kind = _LABELS.get(group['label'])
        if group['status'] == 'conflict':
            continue
        # A parked reader can use the typed stream independently of any
        # request about an event base or writer in the same file.
        if (group['label'] == 'individual symbol' and group['header'] is None and len(group['members']) == 1
                and group['members'][0].get('source', '').startswith('src/Game/GameEvents/')):
            kind = family.READ
        elif (not kind or group['header'] != _header(kind)
              or kind != 'external-interface-id' and len({m['unit'] for m in group['members']}) < 2):
            continue
        path = _header(kind)
        peers = family.siblings(board, group, kind, auto_type_shared._BODIES)
        for m in [*group['members'], *peers]:
            sid, unit = m['symbol'], m['unit']
            q = board.lookup[sid]
            plan, row = q.plan, q.rows[sid]
            if (m['state'] != 'waiting' or row['state'] != 'different' or q.interrupted or q.replay
                    or plan['units'].keys() != {unit} or plan.get('experiments')
                    or q.view.root != policy.config.root or plan['profile'] != policy.profile
                    or policy.scope is None or policy.scope.get(unit) != plan['units'][unit]
                    or unit in policy.mapped or policy.covered.get(sid) == unit
                    or policy.owners is not None and unit not in policy.owners):
                continue
            header = '/checkout/'+path
            pin = family.serial._STREAM_SHA if kind == family.READ else m.get('header_sha256')
            if (not pin or row.get('dependencies', {}).get(header) != dict(path=header, sha256=pin)
                    or q.state['files'].get(path) != pin):
                continue
            item, = [i for i in plan['pilot']+plan['remainder'] if i['symbol'] == sid]
            if kind == family.READ:
                report = q.state['finished'].get(sid, {})
                if (report.get('status') != 'parked' or sid in policy.covered
                        or auto_blockers.data_only(report.get('best') or {}) or not q.state.get('snapshot')
                        or getattr(q.view, 'pool_unit', None) != unit or plan['pilot'] or plan.get('destructor_family')
                        or not family.has_reader(q, item)):
                    continue
            key, previous = _receipt(q.state, kind, plan, item, row)
            task = dict(key=key, kind=kind, unit=unit, symbol=sid, issue=group['id'],
                        impact=group['impact'], status='pending')
            if previous:
                task.update(status=previous['status'])
                if previous.get('storage'):
                    task.update(status='storage', globals=previous['storage']['globals'])
            yield task, q, item, pin
            # A header conflict can prevent the owner stage from ever trying
            # its separate scalar words. Require a measured helper mismatch
            # on these same inputs before proposing the body alone.
            if (kind == family.READ and previous and previous.get('kind') == family.READ
                    and previous.get('symbol') == sid and previous.get('owners') == [unit]
                    and previous.get('headers') == [path] and previous.get('status') == 'rejected'
                    and previous.get('state') == 'different' and previous.get('measured')
                    and previous.get('reason') == 'target remains unresolved' and not previous.get('storage')):
                key, second = _receipt(q.state, family.DECODE, plan, item, row)
                yield dict(task, key=key, kind=family.DECODE,
                           status=second['status'] if second else 'pending'), q, item, pin
            # Try inline value helpers only after the basic registry lookup
            # compiled but disagreed. Never repeat a provisional storage match.
            if (kind == family.REGISTRY and previous and previous.get('state') == 'different'
                    and previous.get('status') == 'rejected' and not previous.get('storage')):
                key, next_trial = _receipt(q.state, family.SCALAR, plan, item, row)
                if not next_trial and not family.has_flag(q, item):
                    continue
                sibling = dict(task, key=key, kind=family.SCALAR, status='pending')
                if next_trial:
                    sibling['status'] = next_trial['status']
                    if next_trial.get('storage'):
                        sibling.update(status='storage', globals=next_trial['storage']['globals'])
                yield sibling, q, item, pin


def _prepare(q, item, image, task, pin):
    sid, unit = item['symbol'], item['unit']
    if not auto_issue_replay._current(q, sid, unit, _header(task['kind']), pin):
        return
    row = q.rows[sid]
    tree = q.root/'current'
    if build.dependency_hashes(tree, row['dependencies']) != row['dependencies']:
        return
    files = {p: build.tree_path(tree, p).read_bytes().decode() for p in q.state['files']}
    proposal = auto_type_shared.propose(q.view, q.plan, image, files, row, item, task['kind'])
    if not proposal:
        return
    for text in proposal['changes'].values():
        comparison.style(text, header=True)
    body = proposal.get('body', '').encode() or None
    if body:
        comparison.body_bytes(body)
    if task['kind'] == family.DECODE:
        # A previous worker may have supplied this very body.
        if not body:
            return
        candidate = sha256(body).hexdigest()
        prior = q.state.get('retried', {}).get(sid, {}).get('report', {})
        if any(e.get('candidate') == candidate
               for report in (q.state['finished'][sid], prior)
               for job in report.get('runs', ()) for e in job.get('evidence', ())):
            return
    return proposal, body


def run(board, image, limit):
    """Spend the shared compiler budget on small, supported consumers first."""
    if image is None or limit < 1 or any(q.interrupted or q.replay for q in board.queues):
        return []
    pending = [entry for entry in tasks(board) if entry[0]['status'] == 'pending']
    pending.sort(key=lambda e: (e[2]['size'], -e[0]['impact'], e[0]['symbol']))
    results = []
    while pending and len(results) < limit:
        task, q, item, pin = pending.pop(0)
        if auto.paused(q.view):
            break
        try:
            prepared = _prepare(q, item, image, task, pin)
        except auto_type_plan._UNSUPPORTED:
            continue
        if not prepared:
            continue
        proposal, body = prepared
        if task['kind'] == family.DECODE:
            trial = auto_repair.check_reader(q, image, task, item, pin, proposal, body)
        else:
            trial = auto_repair.check(q.view, q.plan, image, q.state, q.rows, task['key'], item,
                                      proposal, body, shared=task['kind'])
        if trial['status'] != 'accepted':
            q.state.setdefault('type_trials', {})[task['key']] = trial
            atomic_json(q.root/'run.json', q.state)
        q.refresh()
        results.append(dict(unit=task['unit'], issue=task['issue'], **trial))
        # Give each distinct blocker one turn before trying more consumers.
        pending = [e for e in pending if e[1] is not q]
        pending.sort(key=lambda e: sum(r['issue'] == e[0]['issue'] for r in results))
    if results:
        board.refresh()
    return results


def observe(config, image, item, prior, after, state, trial, edits):
    """Attach a reproducible BSS lead to a rejected trial. Never integrate it."""
    from . import auto_data
    sid, unit = item['symbol'], item['unit']
    row = after[sid]
    if not auto_blockers.data_only(row) or 'runtime' in row:
        return False
    try:
        auto.preserved(prior, after, state['finished'])
        if any(old['state'] == 'unverified' and old['percentage'] == 100
               and after[s]['percentage'] < 100 for s, old in prior.items()):
            return False
        changes = {'/checkout/'+p: dict(path='/checkout/'+p, sha256=sha256(data).hexdigest())
                   for p, data in edits.items()}
        if (not changes.keys() <= prior[sid]['dependencies'].keys()
                or prior[sid]['dependencies'] | changes != row['dependencies']):
            return False
        obj = auto_data._cached(config.root, unit, row)
        _, variables = auto_data.inspect_unit(image, obj, unit, [(item, row)])
    except (ReconError, Unusable, OSError, KeyError, TypeError, ValueError):
        return False
    if not variables:
        return False
    trial.update(reason='unverified external storage', storage=dict(
        globals={s: v['name'] for s, v in variables.items()}, changes=changes, comparison=digest([item, row]),
        row={k: v for k, v in row.items() if k != 'dependencies'}))
    return True


def pending(plan, state, items, current):
    """Recreate compiler receipts for independent comparison in the provider inventory."""
    if (len(plan['units']) != 1 or not any(t.get('storage') for t in state.get('type_trials', {}).values())
            or {'paused', 'active', 'pending', 'pending_type'} & state.keys()
            or state.get('batch') and state['batch']['phase'] not in state.get('checked', [])):
        return {}
    result = {}
    for sid, item in items.items():
        row = current[sid]
        if row['state'] != 'different' or sid not in state.get('finished', {}):
            continue
        for kind in (*_LABELS.values(), family.SCALAR):
            _, trial = _receipt(state, kind, plan, item, row)
            if (not trial or trial['status'] != 'rejected' or trial['symbol'] != sid
                    or 'storage' not in trial or trial['owners'] != [item['unit']]):
                continue
            info = trial['storage']
            changes = info['changes']
            source = '/checkout/'+plan['units'][item['unit']]
            expected = {'/checkout/'+p for p in trial['headers']}
            if kind == 'external-interface-id':
                if (trial.get('kind') != kind or trial['headers'] != [_header(kind)]
                        or row['dependencies'].get(source) != dict(path=source, sha256=row['source_sha256'])):
                    continue
            else:
                expected.add(source)
            dependencies = row['dependencies'] | changes
            if (changes.keys() != expected or not changes.keys() <= row['dependencies'].keys()
                    or any(v['path'] != p for p, v in changes.items())
                    or not auto_blockers.data_only(info['row'])
                    or info['row']['source_sha256'] != dependencies[source]['sha256']):
                continue
            candidate = dict(info['row'], dependencies=dependencies)
            if info.get('comparison') == digest([item, candidate]):
                result[sid] = candidate
    return result
