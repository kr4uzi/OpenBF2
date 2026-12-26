"""Promote one checked body at a time, under the ordinary production gates.

A queue checkpoint selects candidates only. A dry run inspects mappings
without invoking a kit. The caller holds run_lock for actual publication.
"""
from hashlib import sha256
from pathlib import Path

from . import auto, auto_plan, ownership_profile, auto_slots, build, comparison, loop
from .auto_analysis import original_hash as file_hash
from .config import ReconError
from .util import digest



def _require(ok, reason):
    if not ok:
        raise ReconError(reason)


def _queue(config, root, state):
    plan, base = (auto.read(root/(stem+'.json')) for stem in ('plan', 'baseline'))
    _require(digest(plan) == base['plan'] and digest(base) == state['baseline'],
             'changed automatic queue plan or baseline')
    results = auto.latest(root, base, state)
    items = plan['pilot']+plan['remainder']
    _require(len(results) == len(items) and results.keys() == {i['symbol'] for i in items},
             'inconsistent checkpoint population')
    _require(plan['profile']['program'] == auto_plan.PROGRAM and plan['profile']['judge_sha256'] == build.judge_hash()
             and plan['profile']['program_sha256'] == file_hash(config.original(auto_plan.PROGRAM)),
             'changed automatic queue original or judge')
    tree = root/'current'
    _require(tree.resolve() == tree and comparison.source_inputs(tree) == state['files']
             and auto.read(tree/'targets'/auto_plan.PROGRAM/'build.json') == plan['description'],
             'changed automatic worktree')
    return plan, items, results


def _mapping(config, desc, profile, root, plan, state, item, row):
    key, sid = item['unit'], item['symbol']
    record = desc['units'].get(key, {})
    _require('partial' not in record, 'partial files require an independent owner replay')
    source = plan['units'][key]
    _require(record.get('source') == source and source.startswith('src/') and record.get('kind') == 'source'
             and record.get('name') == Path(source).name, 'missing or inconsistent production source mapping')
    live = build.tree_path(config.root, source)
    _require(live.resolve() == live and live.is_file(), 'missing production translation unit')
    _require(profile and build.tree_path(config.root, profile).is_file(), 'missing production profile')
    option = record.get('option_set', desc['defaults'].get(build.language(source)))
    spec = plan.get('experiments', {}).get(key, plan['profile']['spec'])
    _require(desc['option_sets'].get(option) == spec, 'production settings differ from the queue')
    _require(row.get('source_sha256') == state['files'].get(source)
             and row.get('dependencies', {}).get('/checkout/'+source) == dict(
                 path='/checkout/'+source, sha256=state['files'][source])
             and build.dependency_hashes(root/'current', row['dependencies']) == row['dependencies'],
             'recheck the current queue source and dependencies')
    signature = []
    for owner, path in ((record, live), (plan['description']['units'][key], root/'current'/source)):
        slots = owner.get('bodies', {})
        _require(isinstance(slots, dict) and isinstance(slots.get(sid), str)
                 and list(slots.values()).count(slots[sid]) == 1,
                 'missing or ambiguous body mapping')
        signature.append(auto_slots.declarations(path.read_text(), slots[sid], ''))
    _require(signature[0] == signature[1], 'different marked definitions')


def _promote(config, root, plan, state, item, row, task, desc):
    unit = comparison.Unit(config, task)
    _require(auto.read(unit.description) == desc, 'changed production build mapping')
    candidate = auto.Candidate(config, plan, item, row)
    _require(unit.profile['status'] == 'validated' and all(unit.profile[k] == candidate.profile[k] for k in
             ('program', 'program_sha256', 'kit', 'language', 'identity', 'judge_sha256', 'spec', 'unit_name'))
             and unit.identity.get('runtime') == candidate.identity.get('runtime'),
             'validated profile or runtime differs from the measured candidate')
    _require(unit.source == candidate.source and unit.target.binding in (0, 1) and candidate.inputs == state['files']
             and (item['address'], item['size']) == (unit.target.value, unit.target.size),
             'inconsistent candidate source or identity')
    # Candidate.measure() reuses its baseline for unchanged inputs. Explicitly
    # call the ordinary comparison here so the isolated checkpoint is replayed.
    body = candidate.body()
    from . import auto_source_quality
    auto_source_quality.check(body.decode())
    _require(comparison.Unit.measure(candidate) == row, 'isolated checkpoint did not replay')
    loop.single_owner(unit)
    unit.body()
    baseline = unit.measure()
    unit.check_baseline(baseline)
    sid = item['symbol']
    key = loop.session_key(unit.profile['program_sha256'], sid, False)
    path = config.root/'state/loops'/(key+'.json')
    session = auto.read(path) if path.exists() else dict(
        unit=unit.unit, route=[], jobs={}, both=False, reference={'source': 'automatic queue'})
    _require(session['unit'] == unit.unit and not session.get('type_plan'), 'conflicting production task')
    pending = session.get('pending')
    origin = dict(plan=digest(plan), checkpoint=state['snapshot'], symbol=sid,
                  body=sha256(body).hexdigest(), result=digest(row))
    receipt = 'results/functions/'+path.name

    def check():
        candidate.check_inputs()
        base = auto.read(root/'baseline.json')
        _require(auto.read(root/'run.json') == state and digest(base) == state['baseline']
                 and auto.latest(root, base, state)[sid] == row, 'queue changed before publication')

    if pending:
        _require(session.get('automatic') == origin and pending['identity'] == unit.identity
                 and pending['profile'] == unit.profile and pending['candidate'] == origin['body'],
                 'different pending production comparison')
        if unit.inputs[unit.source] == pending['after']['source_sha256']:
            _require(unit.body() == body and baseline == pending['after'] and baseline['state'] == 'exact',
                     'published body failed recovery replay')
            check()
            unit.check_inputs()
            loop.finish(unit, path, session)
            return dict(status='published', receipt=receipt)
        _require(unit.inputs[unit.source] == pending['before'] and digest(baseline['facts']) == pending['baseline'],
                 'changed production baseline during recovery')
    if baseline['state'] == 'exact':
        check()
        unit.check_inputs()
        return dict(status='current')
    replay = loop.Comparison(unit, baseline, sid).evaluate(body)
    _require(replay['state'] == 'exact', 'production candidate failed the comparison or regression gate')
    _require(not pending or digest(pending['after']) == replay['report'], 'changed production comparison')
    check()
    session['automatic'] = origin
    loop.publish(unit, path, session, unit.body(body), replay)
    return dict(status='published', receipt=receipt)


def run(config, *, publish=False, profile=ownership_profile.PATH, experiment='1', symbols=None):
    """Report static mappings or independently replay and publish selected bodies."""
    root = auto_plan.folder(config)
    state = auto.read(root/'run.json') if (root/'run.json').is_file() else {}
    scope = 'production' if publish else 'mappings only'
    if not state.get('snapshot') or 'pending' in state or 'pending_type' in state:
        return dict(scope=scope, queue=root.name, checkpoint=state.get('snapshot'), candidates=0, rows={},
                    mapped=0, published=0, current=0, blocked=0,
                    reason='complete the queue checkpoint and pending integrations before publication')
    plan, items, results = _queue(config, root, state)
    selected = set(results) if symbols is None else set(symbols)
    _require(selected <= results.keys(), 'unknown automatic queue symbol')
    path = build.description_path(config, auto_plan.PROGRAM)
    desc = build.validate_description(auto.read(path)) if path.is_file() else None
    rows = {}
    for item in items:
        sid = item['symbol']
        row = results[sid]
        if sid not in selected or row['state'] != 'exact':
            continue
        try:
            _require(desc and path.resolve() == path, 'missing production build mapping')
            _mapping(config, desc, profile, root, plan, state, item, row)
            outcome = dict(status='mapped')
            if publish:
                _require(not state.get('active'), 'finish the active queue task before publication')
                task = dict(profile=profile, experiment=experiment, unit=item['unit'], symbol=sid)
                outcome = _promote(config, root, plan, state, item, row, task, desc)
        except (ReconError, OSError, ValueError) as error:
            outcome = dict(status='blocked', reason=str(error))
        rows[sid] = dict(unit=item['unit'], **outcome)
    counts = {s: sum(r['status'] == s for r in rows.values()) for s in ('mapped', 'published', 'current', 'blocked')}
    report = dict(scope=scope, queue=root.name,
                  checkpoint=state['snapshot'], candidates=len(rows), rows=rows, **counts)
    reasons = {r.get('reason') for r in rows.values()}
    if not rows:
        report['reason'] = 'no selected exact checkpoint bodies'
    elif len(reasons) == 1 and None not in reasons:
        report['reason'] = reasons.pop()
    return report
