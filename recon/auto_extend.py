"""Continue a completed pilot without mutating its inputs, results or worker budgets."""
from collections import defaultdict
from copy import copy, deepcopy
from hashlib import sha256
from pathlib import Path

from match import ELF
from . import (auto, auto_geometry, auto_math, auto_plan, auto_schedule, auto_slots, build,
               calibration, comparison, profiles, stream_tree)
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest, file_hash


def extended(config):
    view = copy(config)
    view.extended_queue = True
    return view


def inputs(config, profile):
    """Only materialize study units whose separate validation was already revealed."""
    for path in sorted((config.root/'targets'/auto_plan.PROGRAM).glob('*-profile.json')):
        doc = profiles.plan(path)
        if not doc:
            continue
        study = profiles.prepare(config, doc, path=path)
        _, decision = profiles.ranking(study)
        if not decision or not (study.folder/'selection.json').exists():
            continue
        result = profiles.locked(study, decision, create=False)
        if not result or result['status'] not in ('measured', 'validated'):
            continue
        if (result['selection'] != decision
                or dict(result['spec'], includes=doc['worker_includes']) != profile['spec']
                or any(study.holdout.doc[k] != profile[k] for k in
                       ('program', 'program_sha256', 'kit', 'language'))):
            raise ReconError('incompatible study '+path.name)
        yield study.holdout, digest(result)


def add_units(config, plan, files, image):
    units = {}
    for study, receipt in inputs(config, plan['profile']):
        doc = study.doc
        prefix = doc['includes'][0]+'/'
        for path, expected in doc['pins'].items():
            if not path.startswith(prefix):
                raise ReconError('unscoped study source')
            name = 'src/'+path[len(prefix):]
            data = build.tree_path(config.root, path).read_bytes()
            if sha256(data).hexdigest() != expected:
                raise ReconError('changed study input '+name)
            if name in files:
                # The completed pilot owns its marked sources and release macro.
                if (name not in plan['units'].values() and name != 'src/'+stream_tree.DEBUG
                        and files[name].encode() != data):
                    raise ReconError('disagreeing study inputs '+name)
            else:
                files[name] = data.decode()
        for key, path in doc['units'].items():
            if key in plan['units']:
                continue
            name = 'src/'+path[len(prefix):]
            if key in units or Path(name).name != study.records[key] or name in plan['units'].values():
                raise ReconError('duplicate or mismapped extension unit '+key)
            units[key] = name
            plan['receipts'][key] = receipt
    pool = auto_plan.population(config, dict(program_sha256=plan['profile']['program_sha256'], units=units), image)
    groups = {}
    for key, name in units.items():
        files[name], slots, rejected = auto_slots.map_slots(
            files[name], {s: r['prototype'] for s, r in pool[key].items()})
        plan['excluded'].update(rejected)
        if not slots:
            continue
        plan['units'][key] = name
        plan['description']['units'][key] = dict(kind='source', source=name, name=Path(name).name,
                                                option_set='streams', bodies=slots)
        groups[key] = [pool[key][sid] for sid in slots]
    return auto_plan.interleave(groups)


def prior(config, row, item):
    """Verify the retained evidence before copying any body into the new queue."""
    best = row['strongest']
    folder = build.tree_path(config.root, 'state/comparisons/'+best['context'])
    context = auto.read(folder/'baseline.json')
    identity = context['identity']
    candidate = build.tree_path(folder, best['candidate'])
    report = auto.read(candidate/('reference.json' if row['retained'] == 'reference' else 'comparison.json'))
    body = (candidate/'body').read_bytes()
    if (digest([identity, context['inputs'], context['baseline']]) != best['context']
            or (identity['symbol'], identity['unit']) != (item['symbol'], item['unit'])
            or digest(report) != best['report'] or report.get('regressions')
            or sha256(body).hexdigest() != best['candidate'] or report['state'] != 'different'):
        raise ReconError('changed earlier comparison '+item['symbol'])
    comparison.body_bytes(body)
    return body


def prepare(config):
    parent = auto_plan.folder(config)
    view = extended(config)
    root = auto_plan.folder(view)
    state = auto.read(parent/'run.json') if (parent/'run.json').is_file() else {}
    if (state.get('checked') != ['pilot', 'remainder']
            or {'active', 'paused', 'pending'}.intersection(state)):
        raise ReconError('complete the original queue before extending it')
    original = auto.read(parent/'plan.json')
    current, state = auto.initialize(config, original)
    stamp = digest([original, state])
    image = ELF.read(config.original(auto_plan.PROGRAM))
    if (sha256(image.data).hexdigest() != original['profile']['program_sha256']
            or original['profile']['judge_sha256'] != build.judge_hash()):
        raise ReconError('changed original or comparison tools')
    if (root/'baseline.json').exists():
        plan = auto.read(root/'plan.json')
        if plan['parent'] != stamp or comparison.source_inputs(root/'baseline') != plan['files']:
            raise ReconError('changed parent or continuation baseline')
        return view, plan, image
    if (root/'run.json').exists():
        raise ReconError('missing continuation baseline for existing run')
    log('Checking revealed study records and prior candidates', flush=True)
    files = {name: (parent/'current'/name).read_bytes().decode() for name in state['files']}
    if any(sha256(files[name].encode()).hexdigest() != value for name, value in state['files'].items()):
        raise ReconError('changed pilot tree')
    plan = dict(deepcopy(original), version=2, parent=stamp, receipts={}, seeds={}, hints={})
    plan['pilot'] = original['pilot']+original['remainder']
    plan['remainder'] = add_units(config, plan, files, image)
    items = plan['pilot']+plan['remainder']
    spans = [(i['address'], i['size']) for i in items]
    if (calibration.unique_bytes(spans) != sum(n for _, n in spans)
            or len(set(i['symbol'] for i in items)) != len(items)
            or len(set(plan['units'].values())) != len(plan['units'])):
        raise ReconError('overlapping extension population')
    for item in plan['pilot']:
        sid = item['symbol']
        if current[sid]['state'] != 'different':
            continue
        row = state['finished'][sid]
        if row['retained'] != 'source':
            body = prior(config, row, item)
            key = sha256(body).hexdigest()
            atomic_bytes(root/'seeds'/key, body)
            plan['seeds'][sid] = key
        hint = auto_math.hint(original, sid)
        if hint:
            plan['hints'][sid] = hint
    files.update(auto_geometry.geometry(files))
    matrix = auto_math.UNIT
    name = plan['units'][matrix]
    files[name] = auto_math.candidate(files[name])
    spec = plan['profile']['spec']
    experiment = dict(spec, options=auto_math.settings(spec['options'])['sse-387'])
    plan['experiments'] = {matrix: experiment}
    plan['description']['option_sets']['matrix'] = experiment
    plan['description']['units'][matrix]['option_set'] = 'matrix'
    build.validate_description(plan['description'])
    plan['files'] = {k: sha256(v.encode()).hexdigest() for k, v in files.items()}
    tree = root/'baseline'
    if tree.resolve() != tree or any(plan['files'].get(k) != v for k, v in comparison.source_inputs(tree).items()):
        raise ReconError('unexpected continuation input')
    for name, text in files.items():
        atomic_bytes(build.tree_path(tree, name), text.encode())
    if comparison.source_inputs(tree) != plan['files']:
        raise ReconError('changed continuation input')
    log('Comparing', len(items), 'functions in', len(plan['units']), 'units', flush=True)
    rows = auto_plan.measure(view, plan, image, tree, items, assisted=True)
    auto.preserved(current, {s: rows[s] for s in current}, state['finished'])
    if rows[auto_math.INVERSE]['state'] != 'exact':
        raise ReconError('matrix setting did not reproduce the isolated comparison')
    if auto.read(parent/'run.json') != state or comparison.source_inputs(parent/'current') != state['files']:
        raise ReconError('pilot changed during continuation')
    atomic_json(root/'plan.json', plan)
    atomic_json(root/'baseline.json', dict(plan=digest(plan), results=rows))
    return view, plan, image


def order(plan, rows):
    """Alternate new owners and parked candidates. Never spend on data-only gaps."""
    def candidates(items):
        buckets = defaultdict(list)
        for item in items:
            if rows[item['symbol']]['state'] == 'different':
                buckets[item['unit']].append(item)
        return auto_plan.interleave(buckets)

    old = candidates(plan['pilot'])
    new = sorted(candidates(plan['remainder']), key=lambda i: i['size'])
    # Retry a repaired header first, then prefer complete type hints and small bodies.
    priority = [auto_geometry.SYMBOL, '33:32833']  # Nested Geom and Frame declarations.
    old.sort(key=lambda item: priority.index(item['symbol']) if item['symbol'] in priority else len(priority))
    if old and old[0]['symbol'] == auto_geometry.SYMBOL:
        yield old.pop(0)
    for i in range(max(len(old), len(new))):
        if i < len(new):
            yield new[i]
        if i < len(old):
            yield old[i]


def batches(root, plan, initial, state, size=3, *, ready=None):
    """Persist each refill before dispatch. A restart resumes the same partial batch."""
    by_id = {i['symbol']: i for i in plan['pilot']+plan['remainder']}
    while True:
        number = len(state.get('checked', []))+1
        phase = 'batch-'+str(number)
        batch = state.get('batch')
        if not batch or batch['phase'] in state.get('checked', []):
            ranked = order(plan, auto.latest(root, initial, state)) if ready is None else ready
            todo = [i['symbol'] for i in ranked if i['symbol'] not in state['finished'] or i.get('retry')]
            if not todo:
                return
            # Confirm the repaired type with its retained body before trying
            # unrelated workers, so later dispatches see the verified tree.
            repaired = todo[0] == auto_geometry.SYMBOL and todo[0] in plan.get('seeds', {})
            batch = state['batch'] = dict(phase=phase, symbols=todo[:1 if repaired else size])
            # A crash can land after the supervisor claims the retry but before
            # process() moves the earlier report. Preserve the selected input.
            if ready is not None and (guided := next((r.get('guided') for r in ready
                                                       if r['symbol'] == todo[0]), None)):
                batch.update(symbols=todo[:1], guided={todo[0]: guided})
            atomic_json(root/'run.json', state)
            log('Refilled', phase, *batch['symbols'], flush=True)
        if batch['phase'] != phase or not batch['symbols'] or len(set(batch['symbols'])) != len(batch['symbols']):
            raise ReconError('inconsistent continuation batch')
        yield phase, [by_id[sid] for sid in batch['symbols']]
        if phase not in state.get('checked', []):
            raise ReconError('cannot refill before a batch has been replayed')


def run(config, *, limit=None, verify=False, refill=True, resume_only=False, production=False):
    view, plan, image = prepare(config)
    current, state = auto.initialize(view, plan)
    if verify:
        auto.checkpoint(view, plan, image, state, current)
        return auto.status(view)
    policy = auto_schedule.Policy(config, plan['profile'], production=production)
    queue = auto_schedule.Queue(view, plan, state, policy)
    from . import auto_recompile
    replay = auto_recompile.Replays(3*len(plan['units']))
    if not resume_only and limit != 0 and not getattr(config, 'publication_pilot', False):
        policy.recompilations = replay
        replay.run([queue], image)
    count, stopped = (0, None) if replay.pending else auto_schedule.dispatch(
        [queue], image, limit, resume_only=resume_only)
    result = dict(auto.status(view), dispatched=count, deferred=queue.deferred)
    if replay.trials:
        result['recompiles'] = replay.summary()
    if replay.pending:
        return result
    if stopped:
        return dict(result, stopped=stopped)
    if refill and limit and not queue.eligible():
        remaining = limit-result['dispatched']
        if remaining > 0:
            from . import auto_discover
            result['pool'] = auto_discover.run(config, units=remaining, limit=remaining)
            result['dispatched'] += result['pool']['dispatched']
            if 'stopped' in result['pool']:
                result['stopped'] = result['pool']['stopped']
    return result
