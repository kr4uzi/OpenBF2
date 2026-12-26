"""Try one checked header in an isolated consumer queue."""
from hashlib import sha256
import re

from . import (auto, auto_issue_notes, auto_issues, auto_plan, auto_reconcile, auto_repair,
               auto_schedule, auto_type_events as events, auto_type_plan, build, comparison)
from .config import ReconError
from .util import atomic_json, digest


def checked_owner(q):
    """Verify one idle server queue and its common compiler inputs before a header trial."""
    from . import auto_dedicated, auto_owners
    plan, policy, unit = q.plan, q.policy, q.view.pool_unit
    if (not unit or q.interrupted or q.replay or auto_schedule.INTERRUPTED.intersection(q.state)
            or not q.state.get('snapshot') or plan['units'].keys() != {unit}
            or plan.get('pilot') or plan.get('experiments') or plan.get('destructor_family')
            or auto_schedule.compiler_only(plan) or plan['profile'] != policy.profile
            or not auto_dedicated._enabled(policy.profile) or not policy.scope
            or policy.scope.get(unit) != plan['units'][unit] or unit in policy.mapped
            or policy.owners is not None and unit not in policy.owners):
        return
    items = {i['symbol']: i for i in plan['remainder']}
    owner = auto_owners.Owner(q.view, q.state, plan, unit, items, q.rows)
    record = plan['description']['units'][unit]
    if (not owner.exact or record['kind'] != 'source' or record['source'] != owner.path
            or record['bodies'].keys() != items.keys() or items.keys() != q.rows.keys()
            or any(i['unit'] != unit for i in items.values()) or q.root != auto_plan.folder(q.view)):
        return
    owner.verify()
    tree = q.root/'current'
    current = q.state['files']
    deps = owner.dependencies
    paths = auto_owners.project(deps)
    row = next(iter(q.rows.values()))
    if (build.dependency_hashes(tree, deps) != deps or owner.path not in paths
            or any(r['source_sha256'] != current[owner.path] or r['dependencies'] != deps
                   or r['object_sha256'] != row['object_sha256'] for r in q.rows.values())):
        return
    files = {p: build.tree_path(tree, p).read_bytes() for p in paths}
    if auto_owners.hashes(files).items() <= current.items():
        return owner, files


def _current(q, sid, unit, header, expected):
    """Only use checked, uninterrupted snapshots still bound to the same source files."""
    root, state, plan = q.root, q.state, q.plan
    if (q.interrupted or q.replay or auto_schedule.INTERRUPTED.intersection(state)
            or auto.paused(q.view) or root != auto_plan.folder(q.view)
            or state['files'][header] != expected):
        return False
    items = [i for i in plan['pilot']+plan['remainder'] if i['symbol'] == sid]
    if len(items) != 1 or items[0]['unit'] != unit:
        return False
    row = q.rows[sid]
    source = plan['units'][unit]
    for path in (source, header):
        name = '/checkout/'+path
        if row['dependencies'].get(name) != dict(path=name, sha256=state['files'][path]):
            return False
    if row['source_sha256'] != state['files'][source]:
        return False
    for name in ('plan.json', 'baseline.json', 'run.json', 'current'):
        if (root/name).resolve() != root/name:
            return False
    base = auto.read(root/'baseline.json')
    return (auto.read(root/'plan.json') == plan and auto.read(root/'run.json') == state
            and digest(base) == state['baseline'] and base['plan'] == digest(plan)
            and auto.latest(root, base, state) == q.rows
            and comparison.source_inputs(root/'current') == state['files'])


def _prepare(queue, item, note, provider):
    sid, unit = item['symbol'], item['unit']
    if (queue.view.root != provider.view.root or queue.root == provider.root
            or queue.plan['profile'] != provider.plan['profile']
            or queue.rows[sid]['state'] != 'different'
            or not auto_issue_notes.verified([note], queue.rows[sid])):
        return None
    header, prior, new = note['header'], note.get('previous_sha256'), note['sha256']
    if (not prior or prior == new or not header.startswith('src/') or not header.endswith('.h')
            or provider.rows[note['provider']]['state'] != 'exact'):
        return None
    selected = auto_repair.affected(queue.plan, queue.rows, item, [header])
    inputs = {i['unit']: queue.rows[i['symbol']]['dependencies'] for i in selected}
    key = digest(['issue-header', sid, note, inputs])
    if (key in queue.state.get('type_trials', {})
            or not _current(queue, sid, unit, header, prior)
            or not _current(provider, note['provider'], note['unit'], header, new)):
        return None
    path = provider.root/'current'/header
    if path.resolve() != path or not path.is_file():
        return None
    data = path.read_bytes()
    if sha256(data).hexdigest() != new:
        return None
    text = data.decode()
    comparison.style(text, header=True)
    return key, dict(kind='issue-header', type=note['issue'], changes={header: text})


def replay(queue, item, note, provider, image):
    """Abstain on stale findings. Propagate failures once the trial has started."""
    if image is None or provider is None:
        return None
    try:
        prepared = _prepare(queue, item, note, provider)
    except (OSError, ValueError, KeyError, TypeError, ReconError):
        return None
    if not prepared or auto.paused(queue.view) or auto.paused(provider.view):
        return None
    key, proposal = prepared
    return _check(queue, image, key, item, proposal)


def _check(queue, image, key, item, proposal):
    trial = auto_repair.check(queue.view, queue.plan, image, queue.state, queue.rows,
                              key, item, proposal, None)
    if trial['status'] != 'accepted':
        queue.state.setdefault('type_trials', {})[key] = trial
        atomic_json(queue.root/'run.json', queue.state)
    queue.refresh()
    return trial


def reader_candidate(q):
    """A typed reader can be exact while its paired base edit blocks the entire file."""
    plan, policy = q.plan, q.policy
    base, stream = events._BASE, events.serial.STREAM
    if (q.state.get('files', {}).get(stream) != events._TYPED or q.interrupted or q.replay
            or not q.state.get('snapshot') or len(plan['units']) != 1 or plan.get('experiments')
            or plan.get('pilot') or plan['profile'] != policy.profile):
        return
    unit, path = next(iter(plan['units'].items()))
    original, installed = auto_reconcile._OUT_OF_LINE[base]
    if (getattr(q.view, 'pool_unit', None) != unit or not policy.scope or policy.scope.get(unit) != path
            or unit in policy.mapped or not hasattr(policy, 'sources')
            or policy.owners is not None and unit not in policy.owners
            or policy.live.get(base) != installed or q.state['files'].get(base) == installed
            or plan['files'].get(base) != original):
        return
    trials = q.state.get('type_trials', {})
    for item in plan['remainder']:
        sid = item['symbol']
        method = re.fullmatch(r'dice::hfe::(\w+Event)::deSerialize\(dice::hfe::io::BitStream\*\)',
                              item.get('prototype', ''), re.ASCII)
        if (not method or path != 'src/Game/GameEvents/'+method[1]+'.cpp' or item['unit'] != unit
                or q.rows[sid]['state'] != 'exact' or sid in policy.covered):
            continue
        key = digest(['event-reader-base', plan['profile'], item, q.rows[sid]['dependencies'], installed])
        if key in trials:
            return
        for trial in trials.values():
            if (trial.get('kind') == 'event-inline-read' and trial.get('status') == 'accepted'
                    and trial.get('symbol') == sid and trial.get('state') == 'exact'
                    and trial.get('owners') == [unit] and trial.get('headers') == sorted([base, stream])):
                return key, item, trial


def _reader_base(q, item, trial, image):
    """Keep the reader and typed stream unchanged. Test only the installed base declaration."""
    auto_type_plan._identity(q.plan, image)
    sid, unit = item['symbol'], item['unit']
    base, stream = events._BASE, events.serial.STREAM
    original, installed = auto_reconcile._OUT_OF_LINE[base]
    if not _current(q, sid, unit, base, q.state['files'][base]):
        return
    before = auto_issues._snapshot(q, trial.get('before_snapshot'))
    after = auto_issues._snapshot(q, trial.get('snapshot'))
    if (not before or not after or digest(after) != trial['measured'] or after[sid]['state'] != 'exact'
            or after.keys() != q.rows.keys() or before.keys() != q.rows.keys()
            or q.rows.keys() != {i['symbol'] for i in q.plan['remainder']}):
        return
    deps = q.rows[sid]['dependencies']
    for name, old in ((base, original), (stream, events.serial._STREAM_SHA)):
        path = '/checkout/'+name
        if (before[sid]['dependencies'].get(path) != dict(path=path, sha256=old)
                or after[sid]['dependencies'].get(path) != dict(path=path, sha256=q.state['files'][name])
                or deps.get(path) != after[sid]['dependencies'][path]):
            return
    tree = q.root/'current'
    if (build.dependency_hashes(tree, deps) != deps
            or any(r['dependencies'] != deps or r['source_sha256'] != q.rows[sid]['source_sha256']
                   or r['object_sha256'] != q.rows[sid]['object_sha256'] for r in q.rows.values())):
        return
    paths = {v['path'].removeprefix('/checkout/') for v in deps.values() if v != 'kit'}
    files = {name: build.tree_path(tree, name).read_bytes() for name in paths}
    # Reverse exactly the primary edge introduced by the reader trial.
    # In particular, never fold a changed virtual return into this proposal.
    inherited = b'class GameEvent : public IBase'
    live = q.policy.sources
    header = build.tree_path(q.view.root, base)
    if (files[base].count(inherited) != 1
            or sha256(files[base].replace(inherited, b'class GameEvent')).hexdigest() != original
            or sha256(live[base]).hexdigest() != installed or header.resolve() != header
            or header.read_bytes() != live[base]):
        return
    _, _, overlay = auto_reconcile.prepare(q.plan['units'][unit], files, live, config=q.view,
                                          dedicated='-DDEDICATED=1' in q.plan['profile']['spec']['options'])
    if overlay['conflicts'] == {base: 'incompatible existing header'} and stream in overlay['reused']:
        return dict(kind='event-reader-base', type='dice::hfe::GameEvent', changes={base: live[base].decode()})


def replay_reader(q, image):
    candidate = reader_candidate(q)
    if not candidate or image is None:
        return
    key, item, trial = candidate
    try:
        proposal = _reader_base(q, item, trial, image)
    except auto_type_plan._UNSUPPORTED:
        return
    if proposal and not auto.paused(q.view):
        return _check(q, image, key, item, proposal)
