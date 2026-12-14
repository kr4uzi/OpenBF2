"""Offline summaries of a program's registered compiler calibration.

The recorded gate describes the compiler study alone. Production selection
still requires independent replay by the registered selector.
"""
import itertools
import json
import math
import re
from types import SimpleNamespace

from match import ELF
from . import build, calibration, profiles, type_check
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


def _read(config, path, pin):
    path = _path(config, path)
    _check(path.is_file() and path.stat().st_size <= 32 << 20)
    doc = json.loads(path.read_bytes())
    _check(isinstance(doc, dict) and digest(doc) == pin and file_hash(path) == pin)
    return doc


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


def _positive_gate(config, image, manifest, fingerprint, result, anchors=None, controls=()):
    """A recorded positive needs an independent match against the saved objects."""
    records = calibration.records_for(image, manifest)
    library, probes, units = calibration.corpus(image, manifest, records)
    extra = {s: probes[s] for s in controls}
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
    if extra:
        _, checks = calibration.score(extra, image, objects)
        _check(all(checks[s] == result['checks'][s] and checks[s]['state'] == 'exact' for s in extra))


def _registered_study(config, program):
    """Use the explicitly registered component study when its manifests are installed."""
    from . import ownership_profile
    if (ownership_profile.PATH == 'targets/'+program+'/ownership.json'
            and _path(config, ownership_profile.PATH).is_file()
            and _path(config, 'cache/ownership-discovery.json').is_file()):
        record, proof = ownership_profile._registered(config, False)
        return record['study'], dict(declaration=record, ownership=proof,
                                     policy_sha256=file_hash(ownership_profile.__file__),
                                     profiles_sha256=file_hash(profiles.__file__)), record['required_controls']
    plan = profiles.plan(_path(config, 'targets/'+program+'/dice.json'))
    return plan, dict(plan=plan, policy_sha256=file_hash(profiles.__file__)), []


def _compiler(config, program):
    plan, registration, controls = _registered_study(config, program)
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
        try:
            saved = _read(config, folder/'inputs.json', folder.name)
        except _INVALID:
            # A broken receipt for another program cannot invalidate this plan.
            continue
        if all(saved.get(k) == v for k, v in registration.items()):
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
    if controls:
        _check(len(set(controls)) == len(controls) == 12 and set(controls).isdisjoint(plan['anchors'])
               and result['controls'] == {k: 'exact' for k in controls}
               and all(winner['checks'][k]['state'] == 'exact' for k in controls))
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
        _positive_gate(config, image, train, key, winner, plan['anchors'], controls)
        _positive_gate(config, image, test, folder.name, result)
    return dict(experiment=selection['winner'], settings=total, discovery=discovery, required=required,
                holdout=held, status=result['status'], production_validated=int(passed),
                evidence_sha256=digest([folder.name, result]))


def collect(config, program):
    """Return verified calibration counts for one program, or None if unavailable."""
    try:
        _check(re.fullmatch('[A-Za-z0-9_.-]+', program) and program in config.data['programs']
               and not config.data.get('testing', {}).get('enabled'))
        return _compiler(config, program)
    except _INVALID:
        return None
