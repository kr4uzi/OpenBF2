"""Read-only summaries of isolated, content-addressed experiments.

The stored validation gate describes that compiler study alone. Production
selection still needs the independent replay in profiles.select. Type gates
count participant ledgers with no header failures, never complete classes.
"""
import itertools
import math
from pathlib import Path
import re
from types import SimpleNamespace

from match import ELF
from . import build, calibration, profiles, type_batch, type_check, type_family, types
from .config import ReconError
from .util import digest, file_hash


_INVALID = (ValueError, OSError, KeyError, IndexError, AttributeError, TypeError, ReconError)
_HASH = re.compile('[a-f0-9]{64}')


def _check(value):
    if not value:
        raise ValueError('inconsistent study evidence')


def _path(config, name):
    path = config.root/name
    _check(path.resolve() == path and path.is_relative_to(config.root))
    return path


def _read(config, path, pin=None):
    path = _path(config, path)
    _check(path.is_file() and path.stat().st_size <= 32 << 20)
    if pin is not None:
        _check(file_hash(path) == pin)
    return types.request(config, path)


def _verify(config, program, inputs, manifest):
    kit = manifest['kit']
    folder = config.root/'toolchains'/kit
    identity = inputs['identity']
    _check(inputs['manifest'] == manifest and manifest['program'] == program
           and file_hash(config.original(program)) == manifest['program_sha256']
           and calibration.DRIVERS[kit] == (manifest['language'], inputs['compiler'])
           and identity['kit'] == kit and _HASH.fullmatch(inputs['compiler_sha256'])
           and identity.get('compiler_sha256', inputs['compiler_sha256']) == inputs['compiler_sha256']
           and _HASH.fullmatch(identity['image'].removeprefix('sha256:'))
           and _HASH.fullmatch(identity['rootfs'])
           and inputs['lock_sha256'] == file_hash(folder/'lock')
           and inputs['expect_sha256'] == file_hash(folder/'expect.toml')
           and inputs['judge_sha256'] == build.judge_hash()
           and inputs['calibration_sha256'] == file_hash(calibration.__file__)
           and inputs['build_sha256'] == file_hash(build.__file__))


def _scores(probes, checks, recorded):
    """Recount the recorded symbols and the union of their original byte ranges."""
    sizes, failed = {}, set()
    for symbol, entry in probes.items():
        address, size = entry['address'], entry['size']
        _check(entry['symbol'] == symbol and type(size) is int and size > 0 and type(address) is int)
        sizes[address] = max(sizes.get(address, 0), size)
        if checks[symbol]['state'] != 'exact':
            failed.add(address)
    result = dict(symbols=len(probes), exact=len(sizes)-len(failed),
                  code_bytes=calibration.unique_bytes(sizes.items()),
                  exact_bytes=calibration.unique_bytes((a, s) for a, s in sizes.items() if a not in failed))
    _check(recorded['eligible'] == len(sizes) and all(recorded[k] == v for k, v in result.items()))
    return result


def _positive_gate(config, image, manifest, fingerprint, result, anchors=None):
    """A recorded positive needs an independent match against the saved objects."""
    records = calibration.records_for(image, manifest)
    library, probes, units = calibration.corpus(image, manifest, records)
    if anchors:
        probes = {s: probes[s] for s in anchors}
    search = SimpleNamespace(config=config, program=image, doc=manifest, fingerprint=fingerprint,
                             dice=probes, library=library, units=units)
    _check(result['builds'].keys() == manifest['units'].keys())
    objects = type_check._objects(search, result)
    scores, checks = calibration.gates(search, objects)
    _check(objects.keys() == manifest['units'].keys() and all(
        checks[s] == result['checks'][s] and checks[s]['state'] == 'exact' for s in probes))
    if anchors:
        _check(scores['probes']['passed'])


def _compiler(config, program):
    plan = profiles.plan(_path(config, 'targets/'+program+'/dice.json'))
    if plan is None:
        return None
    train, axes = profiles.component(config, plan['discovery'])
    test, reserved = profiles.component(config, plan['holdout'])
    _check(not reserved and train['program'] == test['program'] == program
           and train['program_sha256'] == test['program_sha256'])
    for doc in (train, test):
        for path, pin in doc['pins'].items():
            _check(file_hash(_path(config, path)) == pin)
    # No "latest" rule. Only a unique validation for this exact registered
    # plan and policy is usable. A partial search has no validation file.
    base = _path(config, 'state/calibration')
    candidates = []
    for path in base.glob('*/validation.json'):
        folder = path.parent
        if not _HASH.fullmatch(folder.name):
            continue
        saved = _read(config, folder/'inputs.json', folder.name)
        if saved.get('plan') == plan and saved.get('policy_sha256') == file_hash(profiles.__file__):
            candidates.append((folder, saved))
    if not candidates:
        return None
    (folder, saved), = candidates
    key = saved['discovery']
    _check(_HASH.fullmatch(key) and saved['holdout'] == test)
    inputs = _read(config, base/key/'inputs.json', key)
    _verify(config, program, inputs, train)
    total = math.prod(map(len, axes))
    search = SimpleNamespace(doc=train, folder=base/key, fingerprint=key, inputs=inputs,
                             total=total, choices=itertools.product(*axes))
    holdout = SimpleNamespace(folder=folder, fingerprint=folder.name)
    study = SimpleNamespace(doc=plan, discovery=search, holdout=holdout, key=folder.name, folder=folder)
    for path in [folder/'selection.json', folder/'validation.json',
                 *(search.folder/(str(i)+'.json') for i in range(1, total+1))]:
        _path(config, path)
    _, selection = profiles.ranking(study)
    _check(selection)
    result = profiles.locked(study, selection, create=False)
    winner = calibration.evidence(search, selection['winner'])
    _check(result['selection'] == selection and result['spec'] == winner['spec'])
    probes = inputs['corpus']['probes']
    _check(probes.keys() == {r['symbol'] for r in train['probes']}
           and saved['corpus'].keys() == {r['symbol'] for r in test['probes']}
           and probes.keys().isdisjoint(saved['corpus']))
    discovery = _scores(probes, winner['checks'], winner['scores']['probes'])
    required = _scores({s: probes[s] for s in plan['anchors']}, winner['checks'], result['anchors'])
    held = _scores(saved['corpus'], result['checks'], result['holdout'])
    anchors_passed = (required['symbols'] == required['exact'] == 12
                      and result['anchors']['diverse'] and result['anchors']['scoped'])
    held_passed = held['symbols'] == held['exact'] and held['symbols'] >= 12
    passed = anchors_passed and held_passed
    _check(result['anchors']['passed'] is anchors_passed and result['holdout']['passed'] is held_passed
           and result['status'] == ('validated' if passed else 'measured'))
    if passed:
        image = ELF.read(config.original(program))
        _positive_gate(config, image, train, key, winner, plan['anchors'])
        _positive_gate(config, image, test, folder.name, result)
    return dict(experiment=selection['winner'], settings=total, discovery=discovery, required=required,
                holdout=held, status=result['status'], production_validated=int(passed),
                evidence_sha256=digest([folder.name, result]))


def _measurement(config, path):
    saved = _read(config, path)
    inputs, result = saved['inputs'], saved['result']
    _check(saved['fingerprint'] == digest([digest(inputs), result]))
    return inputs, result


def _participant(config, record, folder, owner, program, baseline, proposal, after):
    ledger = _read(config, record['ledger'], record['ledger_sha256'])
    props = ledger['properties']
    _check(ledger['scope'] == 'isolated' and ledger['owner'] == owner == record['owner']
           and ledger['program'] == program and ledger['judge'] == build.judge_hash()
           and ledger['baseline'] == baseline and ledger['proposal'] == proposal
           and props['table_supported'] is record['table_supported']
           and ledger['header']['failures'] == record['failures']
           and ledger['objects'].keys() == after['builds'].keys())
    for unit, obj in ledger['objects'].items():
        _check(obj['sha256'] == after['builds'][unit]['sha256']
               and obj['dependencies'] == digest(after['builds'][unit]['dependencies']))
    probe = record['layout']['probe']
    location = folder/'bases'/ledger['plan']['table'] if 'unit' in record else folder.parent/'layout'
    _check(probe == _read(config, location/'probe.json') and probe['owner'] == owner
           and probe['status'] == 'diagnostic' and probe['fingerprint'] == baseline
           and file_hash(_path(config, location/'probe.o')) == probe['object_sha256']
           and type(probe['size']) is int and probe['size'] > 0)
    return dict(owner=owner, layout_bytes=probe['size'])


def _study(config, program, path):
    path = _path(config, path)
    _check(path.name == 'report.json' and path.parent.parent == config.root/'state/types/batches'
           and _HASH.fullmatch(path.parent.name))
    report = _read(config, path)
    inputs, summary = report['inputs'], report['summary']
    relative = 'state/types/batches/'+digest(inputs)+'/report.json'
    _check(path == config.root/relative and summary['report'] == relative and file_hash(path) == digest(report)
           and summary['scope'] == 'isolated' and summary['measured'] == 1
           and summary['pending'] == summary['blocked'] == 0)
    plan = _read(config, 'targets/'+program+'/camera-parents.json')
    _check(inputs['plan'] == plan)
    type_batch.validate(plan, config.data['reference']['commit'], 1)
    modules = Path(__file__).parent
    code = [*modules.glob('type*.py'), modules/'source.py', modules/'comparison.py', modules/'assessment.py']
    _check(inputs['code'] == {p.name: file_hash(p) for p in code})
    target, = plan['targets']
    variant, = target['variants']
    _check(all(re.fullmatch(r'[a-zA-Z_]\w*(?:::[a-zA-Z_]\w*)*', row['class'], re.ASCII)
               for row in [target, *target['bases']]))
    trial, = report['trials']
    folder = _path(config, trial['path'])
    _check(folder.parent.parent == path.parent and folder.name == variant and _HASH.fullmatch(folder.parent.name))
    row = type_batch.load(config, folder)
    owner = target['class']
    _check(trial == dict(row, path=folder.relative_to(config.root).as_posix(), owner=owner, variant=variant)
           and row['status'] == 'measured')
    source = _read(config, folder.parent/'source.json', folder.parent.name)
    proposal = _read(config, folder/'proposal.json')
    _check(row['proposal'] == digest([path.parent.name, source, proposal['edits'], proposal['changes']]))
    manifest, prefix, _ = types.inputs(config, plan['snapshot'])
    before, _ = _measurement(config, path.parent/'before/measurement.json')
    _verify(config, program, before, manifest)
    _check(digest(before) == inputs['baseline'])
    changed, after = _measurement(config, folder/'after/measurement.json')
    pins = manifest['pins'].copy()
    for name, edit in proposal['changes'].items():
        pin = file_hash(_path(config, folder/'candidate'/name))
        _check(edit == dict(before=pins[prefix+name], after=pin))
        pins[prefix+name] = pin
    _check(changed == dict(before, manifest=dict(manifest, pins=pins))
           and row['after'] == after['scores']['probes'] and after['builds'].keys() == manifest['units'].keys()
           and row['units'] == len(manifest['units']))
    probes = _scores(changed['corpus']['probes'], after['checks'], row['after'])
    family = row['family']
    records = [trial, *family['bases']]
    classes = [_participant(config, record, folder, member['class'], program, inputs['baseline'],
                            row['proposal'], after)
               for member, record in zip([target, *target['bases']], records, strict=True)]
    comparison = _read(config, folder/'comparison.json')
    checks = comparison['type_checks']
    tally = type_family.tally(checks, family['bases'], row['table_supported'])
    _check(family == dict(tally, bases=family['bases']))
    counts = dict(owner=owner, variant=variant, methods=tally['methods'], thunks=tally['thunks'],
                  supported_methods=tally['methods']-len(tally['open_methods']),
                  supported_thunks=tally['thunks']-len(tally['open_thunks']))
    _check(summary['families'] == [counts] and _HASH.fullmatch(inputs['catalog']))
    index = _read(config, 'state/types/catalog/'+inputs['catalog']+'/index.json', inputs['catalog'])
    _check(index['program'] == program and index['original'] == manifest['program_sha256']
           and index['revision'] == plan['revision'])
    catalog = dict(headers=len(index['graph']['edges']), named_tables=len(index['tables']),
                   unique_pairs=sum('header' in t for t in index['tables'].values()))
    return dict(counts, units=len(after['builds']), classes=classes, layout_bytes=classes[0]['layout_bytes'],
                tables=len(records), supported_tables=sum(r['table_supported'] for r in records),
                type_gates_passed=sum(not r['failures'] for r in records),
                fields=len(checks['fields']), supported_fields=sum(f['corroborated'] for f in checks['fields'].values()),
                probes=probes, catalog=catalog, report_sha256=digest(report))


def collect(config, program, report_path=None):
    """Allow only the registered studies. Never read results from mock runs or invoke a compiler."""
    try:
        _check(re.fullmatch('[A-Za-z0-9_.-]+', program) and program in config.data['programs']
               and not config.data.get('testing', {}).get('enabled'))
        study = _study(config, program, report_path) if report_path else None
    except _INVALID:
        if report_path:
            raise ValueError('unverified isolated study') from None
        return dict(scope='isolated', study=None, compiler=None)
    try:
        compiler = _compiler(config, program)
    except _INVALID:
        compiler = None
    return dict(scope='isolated', study=study, compiler=compiler)
