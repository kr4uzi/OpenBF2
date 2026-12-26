"""Check bounded type proposals against affected owners in an isolated source queue."""
from contextlib import ExitStack, closing
from hashlib import sha256
import re

from match import Unusable
from . import assessment, auto, auto_plan, auto_types, build, comparison, disasm
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest


NO_DEPENDENT_GAIN = 'no dependent body became exact'


def saved(config, profile, item, evidence, *, reference=False):
    """Read only an engine comparison for the named original, symbol and owner."""
    key, candidate = evidence['context'], evidence['candidate']
    if not all(re.fullmatch('[0-9a-f]{64}', k) for k in (key, candidate)):
        raise ReconError('invalid saved comparison')
    folder = build.tree_path(config.root, 'state/comparisons/'+key)
    record = auto.read(folder/'baseline.json')
    identity = record['identity']
    report = auto.read(folder/candidate/('reference.json' if reference else 'comparison.json'))
    body = (folder/candidate/'body').read_bytes()
    if (digest([identity, record['inputs'], record['baseline']]) != key
            or any(identity[k] != profile[k] for k in ('program', 'program_sha256'))
            or any(identity[k] != item[k] for k in ('symbol', 'unit'))
            or sha256(body).hexdigest() != candidate or digest(report) != evidence['report']
            or report['state'] != evidence['state'] or report.get('regressions')):
        raise ReconError('changed type trial evidence')
    comparison.body_bytes(body)
    return body, report


def callees(db, item):
    rows = [disasm.read_function(db, key) for key, in db.execute(
        'SELECT id FROM functions WHERE address=? AND coverage=1', (item['address'],))]
    matches = [row for row in rows if (item['symbol'] == f"{row['symbol_table']}:{row['symbol_index']}"
               and item['unit'] == f"{row['unit_table']}:{row['unit_index']}"
               and row['prototype'] == item['prototype'] and row['size'] == item['size'])]
    return list(matches[0]['listing'].get('callee_prototypes', {}).values()) if len(matches) == 1 else []


def _turns(config, plan, focus=None):
    """Narrow proposal generation only. All receipts remain in the comparison plan."""
    owners = getattr(config, 'issue_owners', None) or {}
    priority = getattr(config, 'issue_priority', None) or {}
    blocked = getattr(config, 'issue_bytes', None) or {}
    if focus is not None or not (owners or priority):
        yield None, plan if focus is None else focus
        return
    groups = {}
    for phase in ('pilot', 'remainder'):
        for item in plan[phase]:
            sid = item['symbol']
            if owners.get(sid, sid) != sid:
                continue
            # Give assigned owners individual turns before structural proposals
            # deduplicate by class. Keep unrelated work in its original order.
            key = (blocked.get(sid, 0), priority.get(sid, 0), owners.get(sid))
            groups.setdefault(key, dict(pilot=[], remainder=[]))[phase].append(item)
    for key in sorted(groups, key=lambda k: (-k[0], -k[1])):
        yield key[2], plan | groups[key]


def proposals(config, plan, state, current, files, histories, db, *, focus=None):
    for _, turn in _turns(config, plan, focus):
        items = {i['symbol']: i for i in turn['pilot']+turn['remainder']}
        yield from _requests(config, plan, state, current, files, histories, db, items)


def _requests(config, plan, state, current, files, histories, db, items):
    seen = set()
    for finished in histories:
        for sid, result in sorted(finished.items(), key=lambda pair: not pair[1].get('header_request')):
            if sid not in items or current[sid]['state'] != 'different' or result['status'] != 'parked':
                continue
            item = items[sid]
            sources = []
            if result.get('header_request'):
                sources.append((result.get('strongest') if result.get('retained') != 'source' else None,
                                result.get('retained') == 'reference'))
            sources.extend((e, False) for job in result['runs'] for e in job.get('evidence', [])
                           if e['state'] == 'compile_failed')
            for evidence, reference in sources:
                body, diagnostics = None, []
                if evidence:
                    body, report = saved(config, plan['profile'], item, evidence, reference=reference)
                    if report['state'] == 'compile_failed':
                        diagnostics.append(report['diagnostics'])
                for proposal in auto_types.proposals(
                        files, item, current[sid], request=result.get('header_request', ''),
                        diagnostics=diagnostics, evidence=callees(db, item),
                        failed_body=body.decode() if diagnostics else ''):
                    if (proposal['kind'] == 'arithmetic') != bool(diagnostics):
                        continue
                    # Only consumers of these headers are rebuilt. Other
                    # source changes do not justify repeating a failed trial.
                    consumers = affected(plan, current, item, proposal['changes'])
                    inputs = {i['unit']: current[i['symbol']]['dependencies'] for i in consumers}
                    base = [sid, proposal, (evidence or {}).get('candidate')]
                    key = digest([*base, inputs])
                    legacy = digest([*base, state['files']])
                    if {key, legacy} & state.get('type_trials', {}).keys() or key in seen:
                        continue
                    seen.add(key)
                    yield key, item, proposal, body


def affected(plan, current, item, changes):
    """Every consumer of any edited header participates, including exact siblings."""
    paths = {'/checkout/'+name for name in changes}
    owners = {item['unit']}
    items = plan['pilot']+plan['remainder']
    for other in items:
        dependencies = current[other['symbol']]['dependencies']
        if paths.intersection(dependencies) or any(isinstance(info, dict) and info.get('path') in paths
                                                 for info in dependencies.values()):
            owners.add(other['unit'])
    return [i for i in items if i['unit'] in owners]


def recover(root, plan, state):
    """Complete a group of verified replacements after interruption at any write."""
    pending = state['pending_type']
    updates = pending['updates']
    snapshot = auto.read(build.tree_path(root/'checks', pending['snapshot']+'.json'))
    if (digest(snapshot) != pending['snapshot'] or snapshot['plan'] != digest(plan)
            or not updates or updates.keys()-state['files'].keys() or state.get('pending')):
        raise ReconError('damaged pending type checkpoint')
    if 'worker' in pending:
        sid = pending['trial']['symbol']
        if (state.get('active', {}).get('symbol') != sid or pending['worker'].get('symbol') != sid
                or pending['worker']['status'] != 'exact' or snapshot['results'][sid]['state'] != 'exact'):
            raise ReconError('changed pending interface worker')
    actual = comparison.source_inputs(root/'current')
    if actual.keys() != state['files'].keys():
        raise ReconError('foreign files during type integration')
    for name, old in state['files'].items():
        if actual[name] not in (old, updates.get(name, old)):
            raise ReconError('foreign edit during type integration')
    staged = {}
    for name, expected in updates.items():
        if name not in plan['units'].values() and not name.endswith('.h'):
            raise ReconError('unexpected type update')
        content = build.tree_path(root/'type-stage', expected).read_bytes()
        if sha256(content).hexdigest() != expected:
            raise ReconError('damaged staged type update')
        staged[name] = content
    for name, content in staged.items():
        if actual[name] != updates[name]:
            atomic_bytes(build.tree_path(root/'current', name), content)
    state['files'].update(updates)
    if comparison.source_inputs(root/'current') != state['files']:
        raise ReconError('inconsistent type integration')
    state['snapshot'] = pending['snapshot']
    state.setdefault('type_trials', {})[pending['key']] = pending['trial']
    if 'worker' in pending:
        state['finished'][sid] = pending['worker']
        state.pop('active')
        state.pop('paused', None)
    del state['pending_type']
    atomic_json(root/'run.json', state)


def linkage(queue, image):
    """Re-derive a source-only trial under the same queue and comparison gates."""
    from . import auto_linkage
    if (image is None or auto.paused(queue.view) or not (candidate := auto_linkage.candidate(queue))
            or sha256(image.data).hexdigest() != queue.plan['profile']['program_sha256']):
        return
    key, item, data = candidate
    unit = auto.Candidate(queue.view, queue.plan, item, queue.rows[item['symbol']])
    proposal = dict(kind='local-linkage', type='static', changes={})
    trial = _check_edits(queue.view, queue.plan, image, queue.state, queue.rows, key, item, proposal,
                         unit, {unit.source: data})
    if trial['status'] != 'accepted':
        queue.state.setdefault('type_trials', {})[key] = trial
        atomic_json(queue.root/'run.json', queue.state)
    queue.refresh()
    return trial


def check_reader(queue, image, task, item, pin, proposal, body):
    """Recreate a source-only reader and apply the ordinary whole-queue checks."""
    from . import auto_event_family as family, auto_issue_tasks
    sid = item['symbol']
    if (task['kind'] not in family.BODY_READERS or proposal['kind'] != task['kind'] or proposal['changes'] or not body
            or task['key'] != auto_issue_tasks._key(task['kind'], queue.plan, item, queue.rows[sid])
            or auto_issue_tasks._prepare(queue, item, image, task, pin) != (proposal, body)):
        raise ReconError('changed scalar reader evidence')
    unit = auto.Candidate(queue.view, queue.plan, item, queue.rows[sid])
    return _check_edits(queue.view, queue.plan, image, queue.state, queue.rows, task['key'], item,
                        proposal, unit, {unit.source: unit.body(body)})


def check(config, plan, image, state, current, key, item, proposal, body, *, typed=None, shared=None):
    root = auto_plan.folder(config)
    tree = root/'current'
    sid = item['symbol']
    changes = proposal['changes']
    if not changes or not all(name in state['files'] and name.endswith('.h') and
                              '/checkout/'+name in current[sid]['dependencies'] for name in changes):
        raise ReconError('unexpected type proposal input')
    for data in changes.values():
        comparison.style(data, header=True)
    edits = {name: text.encode() for name, text in changes.items()}
    unit = auto.Candidate(config, plan, item, current[sid])
    if shared:
        from . import auto_issue_tasks, auto_type_shared
        files = {p: (tree/p).read_bytes().decode() for p in state['files']}
        if (typed or key != auto_issue_tasks._key(shared, plan, item, current[sid])
                or proposal != auto_type_shared.propose(config, plan, image, files, current[sid], item, shared)
                or body != (proposal.get('body', '').encode() or None)):
            raise ReconError('changed shared repair evidence')
    if typed:
        worker, report = typed
        if (proposal['kind'] != 'virtual-interface' or worker.item != item or worker.source != unit.source
                or report.get('symbol') != sid or report.get('status') != 'exact'
                or state.get('active', {}).get('symbol') != sid):
            raise ReconError('inconsistent typed worker')
        edits[unit.source] = worker.body(body) if report.get('best') else (worker.source_root/worker.source).read_bytes()
    elif body:
        edits[unit.source] = unit.body(body)
    if proposal['kind'] == 'boolean-accessors':
        from . import auto_accessors
        files = {p: (tree/p).read_bytes().decode() for p in state['files']}
        if (shared or typed or body or auto_accessors.propose(plan, current, files)
                != (key, item, proposal, None)):
            raise ReconError('changed accessor proposal')
        edits[unit.source] = proposal['definition'].encode()
    if proposal['kind'] == 'virtual-return':
        # The compiler's return convention is part of the declaration, not
        # expressible by a replacement body. Re-derive both edits locally.
        from . import auto_returns
        files = {p: (tree/p).read_bytes().decode() for p in state['files']}
        if body or not shared and proposal != auto_returns.propose(plan, image, files, current[sid], item):
            raise ReconError('changed virtual return evidence')
        edits[unit.source] = proposal['definition'].encode()
    return _check_edits(config, plan, image, state, current, key, item, proposal, unit, edits,
                        worker=report if typed else None, shared=shared)


def _replay_key(plan, state, sid, trial):
    # Both paths insert the same saved bytes with Candidate.body. Bind the
    # entire private tree, including headers first included by the new body.
    return digest([plan, state['snapshot'], state['files'], sid, trial['candidate'], trial['measured']])


def replay_miss(queue, item, saved, other_kind):
    """Skip only a measured miss that cannot pass either saved definition check."""
    sid = item['symbol']
    candidate = saved.evidence['candidate']
    if not queue.state.get('snapshot') or sha256(saved.body).hexdigest() != candidate:
        return False
    field = 'predecessor' if other_kind == 'predecessor' else 'symbol'
    for trial in queue.state.get('type_trials', {}).values():
        if (trial.get('non_improving_edit') and trial.get('kind') == other_kind and trial.get('status') == 'rejected'
                and trial.get(field) == sid and trial.get('candidate') == candidate
                and trial.get('owners') == [item['unit']] and trial.get('measured')
                and trial['non_improving_edit'] == _replay_key(queue.plan, queue.state, sid, trial)):
            return True
    return False


def _check_edits(config, plan, image, state, current, key, item, proposal, unit, edits, *, worker=None, shared=None,
                 analysis=None, providers=None):
    root = auto_plan.folder(config)
    tree = root/'current'
    sid, changes = item['symbol'], proposal['changes']
    if unit.inputs != state['files']:
        raise ReconError('changed type proposal source')
    selected = affected(plan, current, item, changes)
    prior = {i['symbol']: current[i['symbol']] for i in selected}
    trial = dict(symbol=sid, kind=proposal['kind'], type=proposal['type'], headers=sorted(changes),
                 owners=sorted({i['unit'] for i in selected}), status='rejected')
    if 'symbols' in proposal:
        trial['symbols'] = proposal['symbols']
    if proposal['kind'] == 'predecessor':
        trial.update(predecessor=proposal['predecessor'], candidate=proposal['candidate'],
                     targets=proposal['targets'])
    if proposal['kind'] == 'predecessor-group':
        trial.update(predecessors=proposal['predecessors'], targets=proposal['targets'])
    if proposal['kind'] == 'saved-body':
        trial.update({k: proposal[k] for k in ('candidate', 'context', 'changed')})
    if proposal['kind'] == 'expression':
        trial.update(candidate=proposal['candidate'], seed=proposal['seed'])
    if proposal.get('unresolved'):
        trial['unresolved'] = proposal['unresolved']

    counts = {}

    def measure(shared_layout=None):
        extra = {} if shared_layout is None else dict(measurement=shared_layout)
        return auto_plan.measure(config, plan, image, tree, selected, assisted=True, replacements=edits,
                                 unit_counts=counts, **extra)

    try:
        after = measure(analysis)
    except (comparison.CompileError, Unusable) as error:
        trial['reason'] = str(error)[:1024]
        return trial
    if prior.keys() != after.keys():
        raise ReconError('incomplete type trial')
    trial['measured'] = digest(after)
    if proposal['kind'] in ('saved-body', 'predecessor') and state.get('snapshot'):
        # A predecessor trial reports a dependent's percentage. Compare the
        # edited slot itself before recording a negative scheduling hint.
        edited = trial.get('predecessor', sid)
        if (edits.keys() == {unit.source} and edited in prior
                and after[edited].get('source_sha256') == sha256(edits[unit.source]).hexdigest()
                and prior[edited]['state'] == after[edited]['state'] == 'different'
                and after[edited]['percentage'] <= prior[edited]['percentage']):
            trial['non_improving_edit'] = _replay_key(plan, state, edited, trial)
    if proposal['kind'] == 'reference-family' and proposal['type'] == 'specialist provider':
        member, = proposal['members']
        facts = after[sid]['facts']
        trial.update(content='checks function '+member in facts or 'header_copies function '+member in facts,
                     binding='binding '+member in facts)
        if not trial['content'] and member not in after:
            from . import auto_provider_feedback
            feedback = auto_provider_feedback.differences(
                config, plan.get('profile', {}), image, item['unit'], member, after[sid])
            if feedback:
                trial['instructions'] = feedback
    else:
        trial.update(state=after[sid]['state'], percentage=after[sid]['percentage'])
    if proposal['kind'] == 'saved-body':
        trial['observed'] = {name: state['files'][name] for name in state['files']
                             if '/checkout/'+name in after[sid]['dependencies'] and name != unit.source}
    if proposal['kind'] == 'expression':
        trial['object_sha256'] = after[sid].get('object_sha256')
    if proposal['kind'] in ('saved-body', 'expression'):
        trial['preserved'] = not any(assessment.regressions(before, after[s]) for s, before in prior.items())
    if shared:
        from . import auto_issue_tasks
        if auto_issue_tasks.observe(config, image, item, prior, after, state, trial, edits):
            unit.check_inputs()
            return trial
    if proposal['kind'] in ('predecessor', 'predecessor-group'):
        earlier = [trial['predecessor']] if 'predecessor' in trial else trial['predecessors']
        targets = proposal['targets']
        gains = [s for s in targets if prior[s]['state'] == 'different' and after[s]['state'] == 'exact']
        if (not earlier or sid not in targets
                or any(s in targets or s not in prior or prior[s]['state'] != 'different'
                       or after[s]['state'] not in ('different', 'exact')
                       or after[s]['percentage'] <= prior[s]['percentage'] for s in earlier)
                or any(prior[s]['percentage'] > after[s]['percentage'] for s in targets)):
            trial['reason'] = 'predecessor did not improve or a dependent body regressed'
            return trial
        if not gains:
            trial['reason'] = NO_DEPENDENT_GAIN
            return trial
        sid = gains[0]
        trial.update(symbol=sid, symbols=gains, state='exact', percentage=after[sid]['percentage'])
    if proposal['kind'] == 'event-registry-width':
        trial['reason'] = 'registry width diagnostic only'
        return trial
    if 'symbols' in trial:
        if sid not in trial['symbols'] or any(s not in after or after[s]['state'] != 'exact' for s in trial['symbols']):
            trial['reason'] = 'accessor group remains unresolved'
            return trial
    if after[sid]['state'] != 'exact':
        trial['reason'] = 'target remains unresolved'
        return trial
    try:
        before = prior
        if (providers and worker is None and shared is None and proposal['kind'] == 'reference-family'
                and proposal['type'] == 'provider functions' and sorted(providers) == proposal['members']
                and providers.keys().isdisjoint(current) and trial['owners'] == [item['unit']]):
            from . import auto_providers
            before = auto_providers.comparison_before(image, prior, after, providers)
            if before is not prior:
                trial['header_copies'] = proposal['members']
        auto.preserved(before, after, state['finished'])
    except ReconError as error:
        trial['reason'] = str(error)
        return trial
    if any(before['state'] == 'unverified' and before['percentage'] == 100
           and after[s]['state'] != 'exact' and after[s]['percentage'] < 100 for s, before in prior.items()):
        trial['reason'] = 'lost provisional byte agreement'
        return trial
    if proposal['kind'] == 'local-linkage':
        from . import auto_linkage
        if not auto_linkage.removed(config.root, item['unit'], unit.source, edits[unit.source], prior, after):
            trial['reason'] = 'could not verify removal of anonymous helpers'
            return trial
    if proposal['kind'] == 'reference-family':
        from . import auto_partial
        trial['members'] = proposal['members']
        if not set(proposal['members']) <= set(auto_partial.bound(after[sid]['facts'], None)):
            trial['reason'] = 'reference family lacks matching content and binding'
            return trial
    if measure() != after:
        raise ReconError('type comparison did not reproduce')
    unit.check_inputs()
    snapshot = dict(plan=digest(plan), results=current | after)
    stamp = digest(snapshot)
    atomic_json(root/'checks'/(stamp+'.json'), snapshot)
    updates = {name: sha256(data).hexdigest() for name, data in edits.items()}
    for name, value in updates.items():
        atomic_bytes(root/'type-stage'/value, edits[name])
    trial.update(status='accepted', snapshot=stamp)
    if 'snapshot' in state:
        trial['before_snapshot'] = state['snapshot']
    if counts:
        state.setdefault('unit_counts', {}).update(counts)
    state['pending_type'] = dict(key=key, updates=updates, snapshot=stamp, trial=trial)
    if worker:
        state['pending_type']['worker'] = worker
    atomic_json(root/'run.json', state)
    recover(root, plan, state)
    return trial


def structural(config, plan, image, state, current, files, *, focus=None):
    """Build type proposals from the current receipts, never from a saved hint."""
    from . import auto_type_plan
    for _, turn in _turns(config, plan, focus):
        for item, proposal in auto_type_plan.proposals(config, turn, image, current, files):
            if turn is not plan and item not in turn['pilot'] and item not in turn['remainder']:
                continue
            consumers = affected(plan, current, item, proposal['changes'])
            dependencies = {i['unit']: current[i['symbol']]['dependencies'] for i in consumers}
            key = digest([item['symbol'], proposal, dependencies])
            if key not in state.get('type_trials', {}):
                body = proposal.get('body', '').encode() or None
                if body:
                    comparison.body_bytes(body)
                yield key, item, proposal, body


def _candidate(config, plan, image, state, current, files, *, returns=False, histories=(), db=None, tried=()):
    """Exhaust the enabled proposal sources in priority order before moving on."""
    from . import auto_returns
    skipped = getattr(config, 'issue_skipped', None)
    with ExitStack() as resources:
        opened = db is not None
        for owner, turn in _turns(config, plan):
            if owner and auto.paused(config):
                return
            if returns and auto_returns.BASE in files:
                for item in turn['remainder']:
                    sid = item['symbol']
                    proposal = auto_returns.propose(plan, image, files, current[sid], item)
                    if proposal:
                        key = digest([sid, proposal, state['files']])
                        if key not in state.get('type_trials', {}):
                            return key, item, proposal, None
            if histories:
                if not opened:
                    opened = True
                    db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=plan['profile']['program_sha256'])
                    if db is not None:
                        resources.callback(db.close)
                if db is not None:
                    candidate = next(proposals(config, plan, state, current, files, histories, db, focus=turn), None)
                    if candidate:
                        return candidate
            candidate = next(structural(config, plan, image, state, current, files, focus=turn), None)
            if candidate:
                return candidate
            if (owner and skipped is not None and owner not in tried and db is not None
                    and current[owner]['state'] == 'different'
                    and any(h.get(owner, {}).get('status') == 'parked' for h in histories)
                    and not auto.paused(config)):
                skipped.add(owner)


def prerequisite(config, plan, image, state, current, *, requests=False):
    """At most one original-backed declaration trial at a clean batch boundary."""
    if (len(plan['units']) != 1 or {'active', 'pending', 'paused', 'pending_type'} & state.keys()
            or state.get('batch') and state['batch']['phase'] not in state.get('checked', [])
            or image is None or auto.paused(config)):
        return None
    root = auto_plan.folder(config)
    files = {p: (root/'current'/p).read_bytes().decode() for p in state['files']}

    from . import auto_accessors
    candidate = auto_accessors.propose(plan, current, files)
    if not candidate or candidate[0] in state.get('type_trials', {}):
        candidate = _candidate(config, plan, image, state, current, files, returns=True,
                               histories=(state['finished'],) if requests else ())
    if not candidate:
        return
    key, item, proposal, body = candidate
    log('Checking', proposal['kind'], item['prototype'], flush=True)
    trial = check(config, plan, image, state, current, key, item, proposal, body)
    if trial['status'] != 'accepted':
        state.setdefault('type_trials', {})[key] = trial
        atomic_json(root/'run.json', state)
    return trial


def repair(config, plan, image, state, current, limit, *, previous=None):
    """Run serially under the coordinator lock, only at a checked batch boundary."""
    if any(k in state for k in ('active', 'pending', 'paused', 'pending_type')):
        raise ReconError('finish interrupted function work before type trials')
    root = auto_plan.folder(config)
    results = []
    db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=plan['profile']['program_sha256'])
    if db is None:
        raise ReconError('missing listing for type analysis')
    with closing(db):
        while len(results) < limit:
            if auto.paused(config):
                break
            files = {name: (root/'current'/name).read_bytes().decode() for name in state['files']}
            candidate = _candidate(config, plan, image, state, current, files,
                                   histories=(state['finished'], previous or {}), db=db,
                                   tried={trial['symbol'] for trial in results})
            if not candidate:
                break
            key, item, proposal, body = candidate
            log('Checking type', proposal['type'], item['symbol'], flush=True)
            trial = check(config, plan, image, state, current, key, item, proposal, body)
            if trial['status'] == 'accepted':
                current = auto.latest(root, auto.read(root/'baseline.json'), state)
            else:
                state.setdefault('type_trials', {})[key] = trial
                atomic_json(root/'run.json', state)
            results.append(trial)
    return current, results


def run(config, limit):
    """Check the continuation's requests and older attempts against today's declarations."""
    from . import auto_extend
    view, plan, image = auto_extend.prepare(config)
    current, state = auto.initialize(view, plan)
    if 'active' in state or 'paused' in state:
        raise ReconError('resume active work before type trials')
    changed = [i for i in plan['pilot']+plan['remainder']
               if state['files'][plan['units'][i['unit']]] != current[i['symbol']]['source_sha256']]
    if changed:
        current = auto.checkpoint(view, plan, image, state, current, batch=changed)
    previous = auto.read(auto_plan.folder(config)/'run.json')['finished']
    _, trials = repair(view, plan, image, state, current, limit, previous=previous)
    return dict(scope='isolated', trials=trials, accepted=sum(t['status'] == 'accepted' for t in trials))
