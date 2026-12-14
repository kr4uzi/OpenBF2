"""Check bounded type proposals against affected owners in an isolated source queue."""
from contextlib import closing
from hashlib import sha256
import re

from match import Unusable
from . import auto, auto_plan, auto_types, build, comparison, disasm
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest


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


def proposals(config, plan, state, current, files, histories, db):
    items = {i['symbol']: i for i in plan['pilot']+plan['remainder']}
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


def check(config, plan, image, state, current, key, item, proposal, body, *, typed=None):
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
    if typed:
        worker, report = typed
        if (proposal['kind'] != 'virtual-interface' or worker.item != item or worker.source != unit.source
                or report.get('symbol') != sid or report.get('status') != 'exact'
                or state.get('active', {}).get('symbol') != sid):
            raise ReconError('inconsistent typed worker')
        edits[unit.source] = worker.body(body) if report.get('best') else (worker.source_root/worker.source).read_bytes()
    elif body:
        edits[unit.source] = unit.body(body)
    if proposal['kind'] == 'virtual-return':
        # The compiler's return convention is part of the declaration, not
        # expressible by a replacement body. Re-derive both edits locally.
        from . import auto_returns
        files = {p: (tree/p).read_bytes().decode() for p in state['files']}
        if body or proposal != auto_returns.propose(plan, image, files, current[sid], item):
            raise ReconError('changed virtual return evidence')
        edits[unit.source] = proposal['definition'].encode()
    if unit.inputs != state['files']:
        raise ReconError('changed type proposal source')
    selected = affected(plan, current, item, changes)
    prior = {i['symbol']: current[i['symbol']] for i in selected}
    trial = dict(symbol=sid, kind=proposal['kind'], type=proposal['type'], headers=sorted(changes),
                 owners=sorted({i['unit'] for i in selected}), status='rejected')
    if proposal.get('unresolved'):
        trial['unresolved'] = proposal['unresolved']

    counts = {}

    def measure():
        return auto_plan.measure(config, plan, image, tree, selected, assisted=True, replacements=edits,
                                 unit_counts=counts)

    try:
        after = measure()
    except (comparison.CompileError, Unusable) as error:
        trial['reason'] = str(error)[:1024]
        return trial
    if prior.keys() != after.keys():
        raise ReconError('incomplete type trial')
    trial.update(state=after[sid]['state'], percentage=after[sid]['percentage'], measured=digest(after))
    if after[sid]['state'] != 'exact':
        trial['reason'] = 'target remains unresolved'
        return trial
    try:
        auto.preserved(prior, after, state['finished'])
    except ReconError as error:
        trial['reason'] = str(error)
        return trial
    if any(before['state'] == 'unverified' and before['percentage'] == 100
           and after[s]['state'] != 'exact' and after[s]['percentage'] < 100 for s, before in prior.items()):
        trial['reason'] = 'lost provisional byte agreement'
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
    if counts:
        state.setdefault('unit_counts', {}).update(counts)
    state['pending_type'] = dict(key=key, updates=updates, snapshot=stamp, trial=trial)
    if typed:
        state['pending_type']['worker'] = report
    atomic_json(root/'run.json', state)
    recover(root, plan, state)
    return trial


def structural(config, plan, image, state, current, files):
    """Build type proposals from the current receipts, never from a saved hint."""
    from . import auto_type_plan
    for item, proposal in auto_type_plan.proposals(config, plan, image, current, files):
        consumers = affected(plan, current, item, proposal['changes'])
        dependencies = {i['unit']: current[i['symbol']]['dependencies'] for i in consumers}
        key = digest([item['symbol'], proposal, dependencies])
        if key not in state.get('type_trials', {}):
            body = proposal.get('body', '').encode() or None
            if body:
                comparison.body_bytes(body)
            yield key, item, proposal, body


def prerequisite(config, plan, image, state, current, *, requests=False):
    """At most one original-backed declaration trial at a clean batch boundary."""
    from . import auto_returns
    if (len(plan['units']) != 1 or {'active', 'pending', 'paused', 'pending_type'} & state.keys()
            or state.get('batch') and state['batch']['phase'] not in state.get('checked', [])
            or image is None or auto.paused(config)):
        return None
    root = auto_plan.folder(config)
    files = {p: (root/'current'/p).read_bytes().decode() for p in state['files']}

    def choices():
        if auto_returns.BASE in files:
            for item in plan['remainder']:
                sid = item['symbol']
                proposal = auto_returns.propose(plan, image, files, current[sid], item)
                if proposal:
                    key = digest([sid, proposal, state['files']])
                    if key not in state.get('type_trials', {}):
                        yield key, item, proposal, None
        if requests:
            # A parked queue may no longer have any dispatchable functions.
            # Replay its saved request against the current compiler inputs.
            db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=plan['profile']['program_sha256'])
            if db is not None:
                with closing(db):
                    yield from proposals(config, plan, state, current, files, (state['finished'],), db)
        yield from structural(config, plan, image, state, current, files)

    candidate = next(choices(), None)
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
            candidate = next(proposals(config, plan, state, current, files,
                                       (state['finished'], previous or {}), db), None)
            if not candidate:
                candidate = next(structural(config, plan, image, state, current, files), None)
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
