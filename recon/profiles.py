"""Profile policy for the flag search, workers and reviewed header changes.

Version 1 retains the combined library and probe gates. Version 2 ranks a
frozen DICE discovery study and checks a single setting on separate units.
"""
from collections import Counter
from copy import copy
import itertools
import json
from pathlib import Path
from types import SimpleNamespace

from . import build, calibration
from .calibration import fields, require
from .config import ReconError
from .util import atomic_json, digest, file_hash


def plan(path):
    def unique(pairs):
        require(len(dict(pairs)) == len(pairs), 'duplicate study field')
        return dict(pairs)

    # Existing profiles are still parsed and validated by calibration.
    if not path.is_file():
        return None
    doc = json.loads(path.read_bytes(), object_pairs_hook=unique)
    if not isinstance(doc, dict) or doc.get('version') != 2:
        return None
    fields(doc, 'version discovery holdout anchors worker_includes')
    require(calibration.strings(doc['worker_includes']) and all(
        name.split('/')[0] in ('src', 'include', 'third_party') for name in doc['worker_includes']),
        'worker includes must be in the source snapshot')
    require(type(doc['version']) is int and calibration.strings(doc['anchors'])
            and len(doc['anchors']) == len(set(doc['anchors'])) == 12, 'expected twelve distinct anchors')
    return doc


def component(config, ref):
    fields(ref, 'path sha256')
    path = build.tree_path(config.root, ref['path'])
    require(file_hash(path) == ref['sha256'], 'changed study declaration')
    doc, axes = calibration.declaration(config, path)
    require(file_hash(path) == ref['sha256'] and 'library' not in doc and 'override' not in doc,
            'expected a pinned game study without a library or override')
    return doc, axes


def prepare(config, doc):
    first, axes = component(config, doc['discovery'])
    last, reserved = component(config, doc['holdout'])
    require(not reserved and all(first[key] == last[key] for key in
            ('program', 'program_sha256', 'kit', 'language', 'options', 'macros', 'includes')),
            'holdout must use the discovery target and settings without another search')
    require(len(first['units']) >= 3 and len(last['units']) >= 2 and
            first['units'].keys().isdisjoint(last['units']), 'require separate discovery and holdout units')
    for a, b in ((first, last), (last, first)):
        require({a['pins'][name] for name in a['units'].values()}.isdisjoint(b['pins'].values()),
                'translation unit appears in both sets')
        for name in a['pins'].keys() & b['pins'].keys():
            require(a['pins'][name] == b['pins'][name], 'inconsistent shared header '+name)
    search = calibration.prepare(config, first, axes)
    for name in doc['worker_includes']:
        build.tree_path(config.root, name)
    registered = build.tree_path(config.root, 'targets/'+first['program']+'/dice.json')
    require(registered.is_file() and plan(registered) == doc, 'study differs from the registered target plan')
    options = {tuple(itertools.chain.from_iterable(choice)) for choice in itertools.product(*axes)}
    require(len(options) == search.total >= 2, 'discovery requires distinct competing settings')
    test = copy(search)
    test.doc = last
    test.records = calibration.records_for(search.program, last)
    test.library, test.dice, test.units = calibration.corpus(search.program, last, test.records)
    require(len(search.dice) >= 50 and set(doc['anchors']) <= search.dice.keys()
            and len(test.dice) >= 12 and len({s['kind'] for s in test.dice.values()}) >= 3
            and any(s['size'] > 16 for s in test.dice.values()), 'insufficient discovery or holdout coverage')
    rows = [*search.dice.values(), *test.dice.values()]
    require(all(r['size'] > 0 and r['unit'] and r['binding'] in ('local', 'global') for r in rows),
            'expected sized probes with unambiguous strong ownership')
    sizes = [(r['address'], r['size']) for r in rows]
    require(calibration.unique_bytes(sizes) == sum(n for _, n in sizes), 'overlapping probe addresses')
    pins = first['pins'] | last['pins']
    for name, expected in pins.items():
        require(file_hash(build.tree_path(config.root, name)) == expected, 'changed input '+name)
    inputs = dict(policy_sha256=file_hash(__file__), plan=doc, discovery=search.fingerprint,
                  holdout=last, corpus=test.dice)
    key = digest(inputs)
    test.fingerprint = key
    test.folder = config.root/'state/calibration'/key
    return SimpleNamespace(discovery=search, holdout=test, doc=doc, inputs=inputs, pins=pins,
                           folder=test.folder, key=key)


def ranking(study):
    """Rank only fully built options. Do not open any holdout result here."""
    search = study.discovery
    rows, ranks, hashes = {}, {}, {}
    for i, choice in enumerate(search.choices, 1):
        number = str(i)
        result = calibration.evidence(search, number)
        if result is None:
            break
        require(result['spec'] == calibration.spec(search, search.doc, choice), 'changed experiment settings')
        hashes[number] = digest(result)
        score = result['scores']['probes']
        checks = result['checks']
        rows[number] = dict(spec=result['spec'], status=result['status'], scores=result['scores'],
                            anchors=sum(checks[s]['state'] == 'exact' for s in study.doc['anchors']),
                            states=dict(Counter(r['state'] for r in checks.values())),
                            failures={u: b['failure'] for u, b in result['builds'].items() if 'failure' in b})
        if result['status'] == 'measured':
            ranks[number] = score['exact'], score['exact_bytes']
    if len(rows) != search.total or len(ranks) < 2:
        return rows, None
    best = max(ranks.values())
    tied = [n for n, rank in ranks.items() if rank == best]
    return rows, dict(winner=tied[0], tied=tied, evidence=hashes, study=study.key)


def measure(search, option):
    with calibration.workspace(search.config) as folder:
        work = Path(folder)
        calibration.snapshot(search, work/'tree')
        return calibration.measure(search, work, option)


def validate(study, selection):
    """Reuse the original twelve-probe gate on the very same discovery objects."""
    train = study.discovery
    saved = calibration.evidence(train, selection['winner'])
    require(saved and digest(saved) == selection['evidence'][selection['winner']], 'changed winning evidence')
    option = saved['spec']
    anchors = copy(train)
    anchors.dice = {s: train.dice[s] for s in study.doc['anchors']}
    replay = measure(anchors, option)
    require(replay['builds'] == saved['builds'] and replay['checks'] == {
        s: saved['checks'][s] for s in anchors.dice}, 'changed discovery objects or anchor checks')
    required = replay['scores']['probes']
    test = measure(study.holdout, option)
    counts = {k: test['scores']['probes'][k] for k in
              ('symbols', 'eligible', 'exact', 'code_bytes', 'exact_bytes')}
    passed = counts['symbols'] == counts['eligible'] == counts['exact']
    status = ('blocked' if test['status'] == 'blocked' else
              'validated' if required['passed'] and passed else 'measured')
    return dict(selection=selection, spec=option, status=status, anchors=required,
                holdout=dict(counts, passed=passed), builds=test['builds'], checks=test['checks'])


def locked(study, selection, *, create):
    """A resumed study cannot switch settings in response to validation scores."""
    path = study.folder/'selection.json'
    if create and not path.exists():
        atomic_json(path, selection)
    require(path.is_file() and json.loads(path.read_bytes()) == selection, 'missing or changed frozen selection')
    return calibration.evidence(study.holdout, 'validation')


def flagsearch(config, path, limit):
    path = config.path(path)
    doc = plan(path)
    if doc is None:
        return calibration.flagsearch(config, path, limit)
    require(type(limit) is int and 1 <= limit <= calibration.MAX_EXPERIMENTS, 'explicit positive limit required')
    report = dict(status='blocked', completed=0, experiments={})
    try:
        study = prepare(config, doc)
        train = study.discovery
        report.update(total=train.total+1, evidence=str(study.folder.relative_to(config.root)),
                      discovery=str(train.folder.relative_to(config.root)))
        atomic_json(study.folder/'inputs.json', study.inputs)
        missing = sum(not (train.folder/(str(i)+'.json')).is_file() for i in range(1, train.total+1))
        if missing:
            partial = calibration.flagsearch(config, doc['discovery']['path'], min(limit, missing))
            require(partial.get('evidence') == report['discovery'] and 'reason' not in partial,
                    partial.get('reason', 'changed discovery study'))
            limit -= min(limit, missing)
        rows, selection = ranking(study)
        report.update(experiments=rows, completed=len(rows))
        if any(r['status'] == 'measured' for r in rows.values()):
            report['status'] = 'measured'
        if selection is None:
            report['phase'] = 'discovery' if len(rows) < train.total else 'insufficient complete builds'
            if len(rows) == train.total:
                report.update(status='blocked', reason='need at least two successful builds for comparison')
            return report
        report.update(winner=selection['winner'], tied=selection['tied'], phase='selected')
        result = locked(study, selection, create=True)
        if result is None and limit:
            result = validate(study, selection)
            stamp = digest([study.key, 'validation', result])
            atomic_json(study.folder/'validation.json', dict(result=result, fingerprint=stamp))
        if result is not None:
            require(result['selection'] == selection, 'stale validation')
            report.update(status=result['status'], completed=train.total+1, phase='evaluated',
                          anchors=result['anchors'], holdout=result['holdout'],
                          failures={k: v['failure'] for k, v in result['builds'].items() if 'failure' in v})
    except (ReconError, ValueError, OSError) as error:
        report.update(status='blocked', reason=str(error))
    return report


def select(config, path, experiment, unit, *, pilot=False):
    path = config.path(path)
    doc = plan(path)
    if doc is None:
        return calibration.select(config, path, experiment, unit, pilot=pilot)
    study = prepare(config, doc)
    train = study.discovery
    require(unit in train.doc['units'] or unit in study.holdout.doc['units'], 'unit outside measured game scope')
    _, selection = ranking(study)
    require(selection and selection['winner'] == experiment, 'expected the selected discovery experiment')
    saved = locked(study, selection, create=False)
    require(saved and (saved['status'] == 'validated' or pilot and saved['status'] == 'measured'),
            'validated game profile required for production')
    require(validate(study, selection) == saved, 'stale game profile evidence')
    return dict(program=train.doc['program'], program_sha256=train.doc['program_sha256'], kit=train.doc['kit'],
                language=train.doc['language'], unit_name=train.records[unit], override=None,
                experiment=experiment, spec=dict(saved['spec'], includes=doc['worker_includes']),
                status=saved['status'], pins=study.pins,
                fingerprint=digest([study.key, saved]), scope='game',
                **{k: train.inputs[k] for k in ('identity', 'compiler_sha256', 'judge_sha256', 'lock_sha256')})
