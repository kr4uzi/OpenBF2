"""Private per-file controls for the compiler settings in the registered study."""
from copy import deepcopy
from hashlib import sha256

from . import assessment, auto, auto_plan, auto_profiles, auto_schedule, build, comparison
from .config import ReconError
from .util import atomic_json, digest


def alternatives(profile):
    """Change one registered settings axis. Preserve every other flag and include."""
    spec = profile['spec']
    flags = spec['options']
    variants = [list(v) for v in auto_profiles.SETTINGS if v]
    if any(f.startswith(('-msse', '-mno-sse', '-mfpmath')) for f in flags):
        return []
    return [dict(spec, options=flags+v) for v in variants]


def score(rows, measured, items):
    """Reject loss of any previously verified fact, including earlier siblings."""
    if set(measured) != set(rows):
        raise ReconError('different compiler study population')
    improvements, losses = [], []
    for sid, before in rows.items():
        after = measured[sid]
        if (after['source_sha256'] != before['source_sha256']
                or after['dependencies'] != before['dependencies']):
            raise ReconError('compiler study changed source inputs')
        if (assessment.regressions(before, after)
                or before['state'] == 'exact' and after['state'] != 'exact'):
            losses.append(sid)
        elif before['state'] == 'different' and after['state'] == 'exact':
            improvements.append(sid)
    return dict(gained=sorted(improvements), lost=sorted(losses),
                gained_bytes=sum(item['size'] for item in items if item['symbol'] in improvements),
                identical=all(measured[s]['object_sha256'] == row['object_sha256'] for s,row in rows.items()))


def select(outcomes):
    """Only independent, additional matches can distinguish an alternative."""
    eligible = [r for r in outcomes if not r.get('error') and not r['lost'] and len(r['gained']) >= 2]
    best = max((r['gained_bytes'] for r in eligible), default=None)
    winners = [r for r in eligible if r['gained_bytes'] == best]
    return winners[0]['options'] if len(winners) == 1 else None


def _offer(q):
    key = getattr(q.view, 'pool_unit', None)
    if (not key or q.interrupted or q.replay or not q.state.get('snapshot')
            or q.plan.get('experiments') or q.plan.get('destructor_family') or auto_schedule.compiler_only(q.plan)
            or set(q.plan['units']) != {key} or q.plan['profile']['program'] != auto_plan.PROGRAM
            or q.policy.owners is not None or key in q.policy.mapped):
        return
    items = q.plan['pilot']+q.plan['remainder']
    if (not items or any(i['unit'] != key for i in items)
            or sum(r['state']=='exact' for r in q.rows.values()) < 2):
        return
    pending = [i for i in items if q.rows[i['symbol']]['state']=='different'
               and q.state['finished'].get(i['symbol'], {}).get('status')=='parked']
    variants = alternatives(q.plan['profile'])
    if len(pending)<2 or not variants:
        return
    stamp = digest(['owner-options-v1', q.base['plan'], q.state['files'], q.state['snapshot'], variants])
    path = build.tree_path(q.root, 'settings/'+stamp+'.json')
    if path.resolve() != path:
        raise ReconError('linked compiler survey path')
    if path.exists():
        saved = auto.read(path)
        if saved.pop('checksum') != digest(saved) or saved['inputs'] != stamp:
            raise ReconError('changed compiler survey record')
        if saved['suggestion']:
            q.view.compiler_observation = saved
        return
    return -sum(i['size'] for i in pending), key, stamp, path, variants, items


def variant(base, key, spec):
    """Only the registered option axis may vary on one frozen source."""
    if (base.get('experiments') or spec not in alternatives(base['profile'])
            or set(base['description']['units']) != {key}):
        raise ReconError('unexpected compiler survey scope')
    plan = deepcopy(base)
    name = plan['description']['units'][key]['option_set']
    if (plan['description']['option_sets'][name] != plan['profile']['spec']
            or any(k!=key and entry.get('option_set')==name for k,entry in plan['description']['units'].items())):
        raise ReconError('ambiguous compiler survey settings')
    plan['description']['option_sets'][name] = spec
    plan['experiments'] = {key:spec}
    return plan


def _measure(q, image, key, spec, items):
    plan = variant(q.plan, key, spec)
    return auto_plan.measure(q.view, plan, image, q.root/'current', items, assisted=True,
                             survey_base=q.plan)


def survey(queues, image):
    """One bounded experiment per pass. No effect on the frozen build description."""
    choices = []
    for q in queues:
        if proposal := _offer(q):
            choices.append((proposal,q))
    if not choices:
        return
    (_, key, stamp, path, variants, items), q = min(choices, key=lambda pair: pair[0][:3])
    profile = q.plan['profile']
    if (sha256(image.data).hexdigest() != profile['program_sha256'] or build.judge_hash() != profile['judge_sha256']
            or auto.read(q.root/'plan.json') != q.plan or auto.read(q.root/'run.json') != q.state
            or comparison.source_inputs(q.root/'current') != q.state['files']
            or auto.latest(q.root, q.base, q.state) != q.rows):
        raise ReconError('changed compiler survey inputs')
    outcomes = []
    for spec in variants:
        if auto.paused(q.view):
            return
        trial = dict(options=spec['options'])
        try:
            rows = _measure(q, image, key, spec, items)
            trial.update(score(q.rows, rows, items))
        except comparison.CompileError:
            trial['error'] = 'compilation failed'
        outcomes.append(trial)
    if comparison.source_inputs(q.root/'current') != q.state['files']:
        raise ReconError('changed compiler survey tree')
    record = dict(unit=key, inputs=stamp, settings=outcomes, suggestion=select(outcomes),
                  controls=sum(r['state']=='exact' for r in q.rows.values()))
    atomic_json(path, dict(record, checksum=digest(record)))
    if record['suggestion']:
        q.view.compiler_observation = record
    return record
