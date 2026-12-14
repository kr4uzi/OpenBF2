"""Validate compiler settings on fresh component lifetimes after correcting console inputs."""
from copy import copy
from hashlib import sha256
import json
from types import SimpleNamespace

from match.layout import derive
from . import auto_profiles as prior, build, calibration, component_corpus as corpus, destructor_ownership, profiles
from .calibration import require
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest, dumps, file_hash

PATH = 'targets/bf2-linux-ia32/ownership.json'
ROOT = 'cache/calibration-inputs/ownership/'
ENROLLED = frozenset(('33:85', '33:3927', '33:1854'))
CONTROL = '33:63197'


def _forwarder(data):
    """Retain the embedded parser expression as a named reference in the output overload."""
    text = data.decode()
    opening = ('Console::ResultType LocalConsole::executeLine(const std::string& line, std::string& result)\n'
               '{\n')
    call = '    return static_cast<ResultType>(m_parser.handleCommand(line, result, static_cast<AccessType>(2)));\n'
    require(text.count(opening+call+'}') == 1, 'changed parser forwarder')
    return text.replace(opening+call, opening+'    Parser& parser = m_parser;\n'
                        +call.replace('m_parser.', 'parser.')).encode()


def _hashes(files):
    return {k: sha256(v).hexdigest() for k, v in files.items()}


def declaration(config):
    previous, data = prior._declaration(config)
    registered = build.tree_path(config.root, prior.PATH)
    require(registered.resolve() == registered and registered.read_bytes() == dumps(previous).encode(),
            'changed prior registration')
    parent = previous['study']
    train, last = (json.loads(data[parent[label]['path']]) for label in ('discovery', 'holdout'))
    raw = {k: data[k] for k in train['pins'].keys() | last['pins'].keys()}
    require(_hashes(raw) == train['pins'] | last['pins'] and all(k.startswith(prior.ROOT) for k in raw),
            'unexpected prior inputs')

    def moved(path):
        return ROOT+path[len(prior.ROOT):]
    files, proof = destructor_ownership.propose(config, {moved(k): v for k, v in raw.items()}, ROOT)
    forwarder = ROOT+prior.UNITS['33:4544']
    files[forwarder] = _forwarder(files[forwarder])
    units = {k: moved(v) for k, v in (train['units'] | last['units']).items()}
    first = dict(train, includes=[ROOT[:-1]], units=units, pins=_hashes(files),
                 probes=train['probes']+last['probes'])
    extra, pins = corpus.materialize(config, ROOT, files)
    require(not any(files[k] != extra[k] for k in files.keys() & extra.keys()), 'conflicting header bytes')
    reserved = dict(first, units={u: ROOT+p for u, p in corpus.UNITS.items()}, pins=_hashes(extra), axes={},
                    probes=[dict(unit=u, symbol='33:'+str(i), kind=kind,
                                 evidence=corpus.UNITS[u]+' at '+prior.REVISION+' '+corpus.RULE)
                            for u, groups in corpus.CHECKS.items() for kind, ids in groups.items() for i in ids])
    files.update(extra)
    doc = dict(parent)
    for label, value in (('discovery', first), ('holdout', reserved)):
        path = 'cache/ownership-'+label+'.json'
        files[path] = dumps(value).encode()
        doc[label] = dict(path=path, sha256=sha256(files[path]).hexdigest())
    return dict(version=1, study=doc, prior_sha256=digest(previous), reference=prior.REVISION, reference_pins=pins,
                eligibility=corpus.RULE, eligible=corpus.CHECKS, omitted={
                    u: {'33:'+str(i): why for i, why in rows.items()} for u, rows in corpus.OMITTED.items()},
                ownership_sha256=digest(proof), corrected_files={
                    moved(k): first['pins'][moved(k)] for k in raw if files[moved(k)] != raw[k]},
                required_controls=[p['symbol'] for p in last['probes']],
                ranking=previous['ranking']), files, proof


def _registered(config, write):
    path = build.tree_path(config.root, PATH)
    record, files, proof = declaration(config)
    require(path.resolve() == path and path.read_bytes() == dumps(record).encode(),
            'changed component study registration')
    for name, data in files.items():
        target = build.tree_path(config.root, name)
        require(target.resolve() == target, 'linked component input')
        if write and not target.exists():
            atomic_bytes(target, data)
        require(target.read_bytes() == data, 'changed component input '+name)
    return record, proof


def _coverage(first, last, study, layout):
    require(not (first['units'].keys() | profiles._REVEALED | ENROLLED) & last['units'].keys()
            and last['units'] == {k: ROOT+p for k, p in corpus.UNITS.items()}
            and len(first['units']) == 14 and set(prior.UNITS) <= first['units'].keys(),
            'component study reuses a measured unit')
    for a, b in ((first, last), (last, first)):
        require({a['pins'][p] for p in a['units'].values()}.isdisjoint(b['pins'].values())
                and all(a['pins'][k] == b['pins'][k] for k in a['pins'].keys() & b['pins'].keys()),
                'overlapping source or conflicting headers')
    anchors, controls = map(set, (study.doc['anchors'], study.controls))
    require(len(study.discovery.dice) == 112 and len(anchors) == len(controls) == 12
            and anchors.isdisjoint(controls) and CONTROL in controls and
            anchors | controls <= study.discovery.dice.keys(), 'incomplete discovery controls')
    require(len(study.holdout.dice) == 14 and {p['kind'] for p in study.holdout.dice.values()} ==
            {'constructor', 'destructor', 'accessor'} and any(p['size'] > 16 for p in study.holdout.dice.values()),
            'insufficient independent probes')
    for u in corpus.UNITS:
        defined = {r['symbol_index'] for r in layout if r['binding'] == 'global'
                   and f"{r['symbol_table']}:{r['unit_index']}" == u}
        selected = {i for ids in corpus.CHECKS[u].values() for i in ids}
        require(defined == selected | corpus.OMITTED[u].keys() and selected.isdisjoint(corpus.OMITTED[u])
                and {p['symbol'] for p in last['probes'] if p['unit'] == u} == {'33:'+str(i) for i in selected},
                'changed attribution or component probe set '+u)
    entries = [*study.discovery.dice.values(), *study.holdout.dice.values()]
    spans = [(p['address'], p['size']) for p in entries]
    require(all(p['size'] > 0 and p['unit'] and p['binding'] in ('local', 'global') for p in entries)
            and calibration.unique_bytes(spans) == sum(n for _, n in spans), 'overlapping or unowned probes')


def prepare(config, *, write=False):
    registration, proof = _registered(config, write)
    doc = registration['study']
    first, axes = profiles.component(config, doc['discovery'])
    last, reserved = profiles.component(config, doc['holdout'])
    require(not reserved and len(axes) == 1 and len({tuple(s) for s in axes[0]}) == 3 and
            all(first[k] == last[k] for k in
                ('program', 'program_sha256', 'kit', 'language', 'options', 'macros', 'includes')),
            'changed discovery settings or target')
    search = calibration.prepare(config, first, axes)
    require(proof['program_sha256'] == first['program_sha256'], 'destructor evidence for another program')
    corpus.verify_tables(search.program)
    test = copy(search)
    test.doc = last
    test.records = calibration.records_for(search.program, last)
    test.library, test.dice, test.units = calibration.corpus(search.program, last, test.records)
    inputs = dict(policy_sha256=file_hash(__file__), profiles_sha256=file_hash(profiles.__file__),
                  declaration=registration, ownership=proof, discovery=search.fingerprint,
                  holdout=last, corpus=test.dice)
    test.fingerprint = digest(inputs)
    test.folder = config.root/'state/calibration'/test.fingerprint
    study = SimpleNamespace(discovery=search, holdout=test, doc=doc, inputs=inputs,
                            pins=first['pins'] | last['pins'], folder=test.folder, key=test.fingerprint,
                            controls=registration['required_controls'])
    _coverage(first, last, study, derive(search.program)[0])
    return study


def _controls(study, decision):
    winner = decision['winner']
    evidence = calibration.evidence(study.discovery, winner)
    require(evidence and digest(evidence) == decision['evidence'][winner], 'changed chosen discovery result')
    return {k: evidence['checks'][k]['state'] for k in study.controls}


def _evaluate(study, decision):
    controls = _controls(study, decision)
    require(set(controls.values()) == {'exact'}, 'unresolved corrected control')
    evidence = calibration.evidence(study.discovery, decision['winner'])
    subset = copy(study.discovery)
    subset.doc = dict(subset.doc, units={k: subset.doc['units'][k] for k in prior.UNITS})
    subset.dice = {s: subset.dice[s] for s in controls}
    replay = profiles.measure(subset, evidence['spec'])
    require(replay['builds'] == {k: evidence['builds'][k] for k in prior.UNITS}
            and replay['checks'] == {k: evidence['checks'][k] for k in controls},
            'discovery controls did not reproduce')
    return dict(profiles.validate(study, decision), controls=controls)


def run(config, limit):
    require(type(limit) is int and 1 <= limit <= 4, 'expected compiler study limit 1..4')
    try:
        study = prepare(config, write=True)
        train = study.discovery
        atomic_json(study.folder/'inputs.json', study.inputs)
        report = dict(status='blocked', profile=PATH, evidence=str(study.folder.relative_to(config.root)),
                      discovery=str(train.folder.relative_to(config.root)), total=train.total+1,
                      discovery_probes=len(train.dice), validation_probes=len(study.holdout.dice))
        missing = sum(not (train.folder/(str(i)+'.json')).exists() for i in range(1, train.total+1))
        if missing:
            partial = calibration.flagsearch(config, study.doc['discovery']['path'], min(limit, missing))
            require(partial.get('evidence') == report['discovery'] and 'reason' not in partial,
                    partial.get('reason', 'changed component discovery'))
            limit -= min(limit, missing)
        rows, choice = profiles.ranking(study)
        report.update(experiments=rows, completed=len(rows), phase='discovery')
        if any(row['status'] == 'measured' for row in rows.values()):
            report['status'] = 'measured'
        if not choice:
            if len(rows) == train.total:
                report.update(status='blocked', reason='need at least two complete discovery builds')
            return report
        controls = _controls(study, choice)
        report.update(winner=choice['winner'], tied=choice['tied'], phase='selected', controls=controls)
        saved = profiles.locked(study, choice, create=True)
        if rows[choice['winner']]['anchors'] != 12 or set(controls.values()) != {'exact'}:
            return dict(report, status='blocked', reason='anchor or corrected control mismatch before validation')
        if not saved and limit:
            saved = _evaluate(study, choice)
            atomic_json(study.folder/'validation.json',
                        dict(result=saved, fingerprint=digest([study.key, 'validation', saved])))
        if saved:
            require(saved['selection'] == choice and saved['controls'] == controls, 'changed validation selection')
            report.update(status=saved['status'], phase='evaluated', completed=train.total+1,
                          anchors=saved['anchors'], holdout=saved['holdout'],
                          failures={u: b['failure'] for u, b in saved['builds'].items() if 'failure' in b})
        return report
    except (OSError, ValueError, ReconError) as error:
        return dict(status='blocked', profile=PATH, reason=str(error))


def enrolled(config):
    """Reproduce existing enrollments without adding any calibration or validation probes."""
    from . import auto, auto_discover, auto_plan
    paths = {}
    for key in ENROLLED - auto_discover.RESERVED:
        folder = auto_plan.folder(auto_discover.owner_view(config, key))
        if (folder/'baseline.json').is_file():
            paths[key] = folder
    if not paths:
        return {}
    _, drafts, _ = auto_discover.discover(config)
    result = {}
    for key, folder in paths.items():
        if key not in drafts:
            continue
        plan, _ = drafts[key]
        if (auto.read(folder/'plan.json') == plan and auto.read(folder/'baseline.json')['plan'] == digest(plan)
                and set(plan['units']) == {key} and key not in plan.get('experiments', {})):
            result[key] = plan['units'][key]
    return result


def select(config, experiment, unit, *, pilot=False):
    study = prepare(config)
    train = study.discovery
    if unit not in train.doc['units']:
        require(unit in ENROLLED and unit not in study.holdout.doc['units'] and not pilot,
                'unit outside component study discovery scope')
        path = enrolled(config).get(unit)
        require(path and train.records.get(unit) == path.split('/')[-1]
                and calibration.language(path) == train.doc['language'], 'unverified source enrollment')
    _, decision = profiles.ranking(study)
    require(decision and decision['winner'] == experiment, 'expected selected discovery experiment')
    saved = profiles.locked(study, decision, create=False)
    require(saved and (saved['status'] == 'validated' or pilot and saved['status'] == 'measured')
            and set(saved['controls'].values()) == {'exact'}, 'validated component profile required for production')
    require(_evaluate(study, decision) == saved, 'stale component evidence')
    return dict(program=train.doc['program'], program_sha256=train.doc['program_sha256'], kit=train.doc['kit'],
                language=train.doc['language'], unit_name=train.records[unit], override=None,
                experiment=experiment, spec=dict(saved['spec'], includes=study.doc['worker_includes']),
                status=saved['status'], pins=study.pins, fingerprint=digest([study.key, saved]), scope='game',
                **{k: train.inputs[k] for k in ('identity', 'compiler_sha256', 'judge_sha256', 'lock_sha256')})
