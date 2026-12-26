"""Bounded local declaration tasks. A blocked trial can identify a storage dependency."""
from hashlib import sha256

from match import Unusable
from . import (auto, auto_blockers, auto_event_family as family, auto_issue_replay, auto_repair, auto_retries,
               auto_returns, auto_type_plan, auto_type_shared, build, comparison)
from .config import ReconError
from .util import atomic_json, digest


_LABELS = {
    'dice::hfe::gameEventTypeIdBitCount()': 'event-registry-width',
    'dice::hfe::GameEvent::executeClient()': 'event-client-return',
    'dice::hfe::IID_IGameServer': 'external-interface-id',
}


def _header(kind):
    if kind in family.READERS:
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


def _trials(q, item, kind):
    """Offer alternatives only after a measured mismatch on the same inputs."""
    row = q.rows[item['symbol']]
    key, trial = _receipt(q.state, kind, q.plan, item, row)
    yield kind, key, trial
    if (kind == family.REGISTRY and trial and trial.get('state') == 'different'
            and trial.get('status') == 'rejected' and not trial.get('storage')):
        key, followup = _receipt(q.state, family.SCALAR, q.plan, item, row)
        if followup or family.has_flag(q, item):
            yield family.SCALAR, key, followup
    if kind != family.READ:
        return
    for following in family.BODY_READERS:
        headers = [family.serial.STREAM] if kind == family.READ else []
        if (not trial or trial.get('kind') != kind or trial.get('symbol') != item['symbol']
                or trial.get('owners') != [item['unit']] or trial.get('headers') != headers
                or trial.get('status') != 'rejected' or trial.get('state') != 'different'
                or not trial.get('measured') or trial.get('reason') != 'target remains unresolved'
                or trial.get('storage')):
            return
        kind = following
        key, trial = _receipt(q.state, kind, q.plan, item, row)
        yield kind, key, trial


def tasks(board, *, report_skips=False):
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
            for attempt, key, previous in _trials(q, item, kind):
                task = dict(key=key, kind=attempt, unit=unit, symbol=sid, issue=group['id'],
                            impact=group['impact'], blocked_bytes=group.get('blocked_bytes', 0), status='pending')
                if previous:
                    task.update(status=previous['status'])
                    if previous.get('storage'):
                        task.update(status='storage', globals=previous['storage']['globals'])
                elif report_skips:
                    # A proposal can become valid with fresh evidence on the
                    # same snapshot. A skip describes only the last check.
                    skip = getattr(board, 'skipped', {}).get(key)
                    if skip and skip[0] == q.state.get('snapshot'):
                        task.update(status='waiting', reason=skip[1])
                yield task, q, item, pin


def _prepare(q, item, image, task, pin):
    sid, unit = item['symbol'], item['unit']
    if not auto_issue_replay._current(q, sid, unit, _header(task['kind']), pin):
        return 'stale checkpoint or declaration'
    row = q.rows[sid]
    tree = q.root/'current'
    if build.dependency_hashes(tree, row['dependencies']) != row['dependencies']:
        return 'compiler dependencies changed'
    files = {p: build.tree_path(tree, p).read_bytes().decode() for p in q.state['files']}
    proposal = auto_type_shared.propose(q.view, q.plan, image, files, row, item, task['kind'])
    if not proposal:
        return 'no supported proposal for measured inputs'
    for text in proposal['changes'].values():
        comparison.style(text, header=True)
    body = proposal.get('body', '').encode() or None
    if body:
        comparison.body_bytes(body)
    if task['kind'] in family.BODY_READERS:
        # A previous worker may have supplied this very body.
        if not body or (task['kind'], task['key'], None) not in _trials(q, item, family.READ):
            return 'reader no longer eligible'
        candidate = sha256(body).hexdigest()
        if any(e.get('candidate') == candidate
               for report in auto_retries.reports(q.state, sid)
               for job in report.get('runs', ()) for e in job.get('evidence', ())):
            return 'worker already compared this body'
    return proposal, body


def run(board, image, limit):
    """Spend the shared compiler budget on small, supported consumers first."""
    if image is None or limit < 1 or any(q.interrupted or q.replay for q in board.queues):
        return []
    pending = [entry for entry in tasks(board) if entry[0]['status'] == 'pending']
    if not hasattr(board, 'skipped'):
        board.skipped = {}
    pending.sort(key=lambda e: (-e[0]['blocked_bytes'], -e[0]['impact'], e[2]['size'], e[0]['symbol']))
    results = []
    while pending and len(results) < limit:
        task, q, item, pin = pending.pop(0)
        if auto.paused(q.view):
            break
        try:
            prepared = _prepare(q, item, image, task, pin)
        except auto_type_plan._UNSUPPORTED:
            prepared = 'unsupported input or declaration'
        if isinstance(prepared, str):
            board.skipped[task['key']] = q.state.get('snapshot'), prepared
            continue
        proposal, body = prepared
        if task['kind'] in family.BODY_READERS:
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


def declaration_inputs(q, sid):
    """Freeze only compiler-observed drafts that a private consumer can test."""
    from . import auto_schedule
    unit = getattr(q.view, 'pool_unit', None)
    policy = q.policy
    if (unit is None or policy.scope is None or unit in policy.mapped or unit in policy.partial
            or q.plan['units'].keys() != {unit} or policy.scope.get(unit) != q.plan['units'][unit]
            or policy.owners is not None and unit not in policy.owners or sid in policy.covered
            or q.plan.get('experiments') or q.plan.get('destructor_family') or q.plan.get('pilot')
            or q.rows[sid]['state'] != 'different' or not q.state.get('snapshot')
            or q.plan['profile'] != policy.profile or q.view.root != policy.config.root
            or q.blockers.get(sid, {}).get('kind') not in ('type', 'dispatch', 'dependency')
            or q.interrupted or q.replay or auto_schedule.compiler_only(q.plan)):
        return {}
    deps = q.rows[sid]['dependencies']
    return {path[4:]: pin for path, pin in q.state['files'].items()
            if path.startswith('src/') and path.endswith('.h')
            and deps.get('/checkout/'+path) == dict(path='/checkout/'+path, sha256=pin)}


def declarations(board, image, offers, limit):
    """Test a parsed declaration only on the exact draft observed by its compiler."""
    if not offers or limit <= 0 or any(q.interrupted or q.replay for q in board.queues):
        return []
    from . import emission
    policy = board.policy
    pending = []
    for sid, (name, old, new) in offers.items():
        q = board.lookup.get(sid)
        if not q or auto.paused(q.view) or old == new:
            continue
        pin = sha256(old.encode()).hexdigest()
        if (declaration_inputs(q, sid).get(name) != pin
                or emission._DIAGNOSTIC.search(old) or emission._DIAGNOSTIC.search(new)):
            continue
        unit = q.view.pool_unit
        path = 'src/'+name
        key = digest(['class-declaration', policy.profile, unit, q.rows[sid]['dependencies'], path, new])
        if key in q.state.get('type_trials', {}):
            continue
        item = next(i for i in q.plan['remainder'] if i['symbol'] == sid)
        pending.append((-getattr(board, 'byte_priorities', {}).get(sid, 0), -board.priorities.get(sid, 0),
                        -item['size'], sid, q, item, path, pin, new, key))
    tried, results = set(), []
    for _, _, _, sid, q, item, path, pin, new, key in sorted(pending):
        unit = item['unit']
        if unit in tried or auto.paused(q.view):
            continue
        if (not auto_issue_replay._current(q, sid, unit, path, pin)
                or build.dependency_hashes(q.root/'current', q.rows[sid]['dependencies']) != q.rows[sid]['dependencies']):
            continue
        try:
            comparison.style(new, header=True)
        except ReconError:
            continue
        proposal = dict(kind='class-declaration', type=path, changes={path: new})
        trial = auto_issue_replay._check(q, image, key, item, proposal)
        results.append(dict(unit=unit, **trial))
        tried.add(unit)
        if len(results) >= limit:
            break
    return results
