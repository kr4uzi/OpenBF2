"""Replay source diagnostics against the evaluated baseline without selecting flags."""
from collections import Counter
from hashlib import sha256
import json
from types import SimpleNamespace

import prepare_abi as abi
from abi_storage import storage
from match import ELF
from match.unit import run_unit
from recon import assessment, build, calibration, profiles
from recon.config import Config
from recon.util import digest, dumps, file_hash

CAMERA_TABLE = '_ZTVN4dice3hfe5world6CameraE'


def unit_facts(program, obj, unit):
    judge, report, _ = run_unit(program, obj, int(unit.split(':')[1]))
    tables = [row['state'] for group in ('checks', 'header_copies') for row in report[group]
              if row['check'] == 'types' and row['name'] == CAMERA_TABLE]
    pending = assessment._unsettled(judge, report)
    return dict(unit_state=report['state'], facts=assessment._facts(judge, report, pending),
                camera_table=tables)


def changes(program, before, after):
    report = {}
    for unit in before:
        old = unit_facts(program, before[unit], unit)
        new = unit_facts(program, after[unit], unit)
        row = dict(before=old['unit_state'], after=new['unit_state'],
                   lost_facts=assessment.regressions(old, new))
        if old['camera_table'] or new['camera_table']:
            row['camera_table'] = dict(before=old['camera_table'], after=new['camera_table'])
        report[unit] = row
    return report


def verify_build(row, unit, doc, identity, option):
    source = '/checkout/'+doc['units'][unit]
    if ('failure' in row or row['identity'] != dict(identity, options=option)
            or row['source'] != source or source not in row['dependencies']):
        raise ValueError('missing or inconsistent build for '+unit)
    for name, dep in row['dependencies'].items():
        if name.startswith('/checkout/') and (
                dep['path'] != name or doc['pins'].get(name.removeprefix('/checkout/')) != dep['sha256']):
            raise ValueError('dependency differs from pin '+name)


def replay(search, inputs, result, option):
    """Verify each recorded identity and rerun the independent comparisons."""
    saved = json.loads((search.folder/'inputs.json').read_bytes())
    if (saved != inputs or digest(saved) != search.fingerprint or not result
            or result['spec'] != option or result['status'] != 'measured'
            or result['builds'].keys() != search.doc['units'].keys()):
        raise ValueError('changed inputs, setting or incomplete evidence')
    objects = {}
    for unit, row in result['builds'].items():
        verify_build(row, unit, search.doc, search.inputs['identity'], option)
        folder = search.config.root/'cache/calibration'/search.fingerprint/unit.replace(':', '-')
        path = next((p for p in folder.glob('*/unit.o') if file_hash(p) == row['sha256']), None)
        if not path:
            raise ValueError('missing matching object for '+unit)
        obj = ELF.read(path)
        if sha256(obj.data).hexdigest() != row['sha256']:
            raise ValueError('changed object for '+unit)
        objects[unit] = obj
    scores, checks = calibration.score(search.dice, search.program, objects)
    counts = result['holdout'] if 'holdout' in result else result['scores']['probes']
    if checks != result['checks'] or any(counts[k] != v for k, v in scores.items()):
        raise ValueError('comparison disagrees with evidence')
    return objects


def delta(entries, before, after):
    if (before.keys() != entries.keys() or after.keys() != entries.keys()
            or calibration.unique_bytes((r['address'], r['size']) for r in entries.values())
            != sum(r['size'] for r in entries.values())):
        raise ValueError('changed or overlapping function set')

    def totals(symbols):
        def count(checks):
            matches = {s for s in symbols if checks[s]['state'] == 'exact'}
            return dict(exact=len(matches), exact_bytes=sum(entries[s]['size'] for s in matches))
        return dict(functions=len(symbols), code_bytes=sum(entries[s]['size'] for s in symbols),
                    before=count(before), after=count(after))

    units = {r['unit'] for r in entries.values()}
    old = {s for s, r in before.items() if r['state'] == 'exact'}
    new = {s for s, r in after.items() if r['state'] == 'exact'}
    return dict(total=totals(entries), gained=sorted(new-old), lost=sorted(old-new),
                states=dict(Counter(r['state'] for r in after.values())),
                units={u: totals([s for s, r in entries.items() if r['unit'] == u]) for u in units})


def snapshot(config, train, rows, option, label):
    doc, files = abi.prepare(config, label)
    if (profiles.component(config, dict(path='cache/'+label+'.json', sha256=abi.PINS[label]))[0] != doc
            or any(build.tree_path(config.root, n).read_bytes() != b for n, b in files.items())):
        raise ValueError('diagnostic snapshot changed')
    inputs = dict(train.inputs, manifest=doc, corpus=dict(library={}, probes=rows))
    key = digest(inputs)
    candidate = SimpleNamespace(config=config, fingerprint=key, folder=config.root/'state/calibration'/key,
                                program=train.program, inputs=inputs, doc=doc, dice=rows)
    measured = calibration.evidence(candidate, '1')
    after = replay(candidate, inputs, measured, dict(option, includes=doc['includes']))
    return key, measured, after


def locked_baseline(study):
    train = study.discovery
    selection = json.loads((study.folder/'selection.json').read_bytes())
    original = calibration.evidence(train, '1')
    reserved = profiles.locked(study, selection, create=False)
    if (selection['study'] != study.key or selection['winner'] != '1' or not original
            or selection['evidence']['1'] != digest(original)
            or not reserved or reserved['selection'] != selection):
        raise ValueError('missing or changed baseline selection')
    return original, reserved


def main():
    label = abi.variant()
    config = Config(abi.ROOT)
    study = profiles.prepare(config, profiles.plan(abi.PLAN))
    train, test = study.discovery, study.holdout
    original, reserved = locked_baseline(study)
    option = calibration.spec(train, train.doc, next(train.choices))
    rows = train.dice | test.dice
    extra = {}
    if label == 'dice-abi-ordered':
        base, prior, before = snapshot(config, train, rows, option, 'dice-abi-reduced')
        prior_checks = prior['checks']
        extra['baseline'] = base
    else:
        before = replay(train, train.inputs, original, option) | replay(test, study.inputs, reserved, option)
        prior_checks = original['checks'] | reserved['checks']
    key, measured, after = snapshot(config, train, rows, option, label)
    if label == 'dice-abi-ordered':
        extra['external_storage'] = storage(train.program, measured['checks'])
    result = delta(rows, prior_checks, measured['checks'])
    result.update(diagnostic=key, discovery=train.fingerprint, validation=study.key,
                  unit_comparison=changes(train.program, before, after), **extra)
    print(dumps(result), end='')
    if result['lost'] or any(r['lost_facts'] for r in result['unit_comparison'].values()):
        raise SystemExit('regression in diagnostic snapshot')


if __name__ == '__main__':
    main()
