"""Compare the locked discovery tie on the same Camera proposal. No new selection."""
import prepare_abi as abi
import report_abi
from recon import assessment, calibration, profiles, type_check, types
from recon.config import Config
from recon.util import atomic_json, digest, dumps, file_hash


def options(doc, spec):
    defines = ['-D'+m for m in doc['macros']]
    split = len(spec['options']) - len(defines)
    if (split < 0 or spec['options'][split:] != defines or spec['kit'] != doc['kit']
            or spec['options'][:len(doc['options'])] != doc['options']):
        raise ValueError('changed base flags, defines or kit')
    return spec['options'][:split]


def run():
    config = Config(abi.ROOT)
    study = profiles.prepare(config, profiles.plan(abi.PLAN))
    original, reserved = report_abi.locked_baseline(study)
    selection = reserved['selection']
    if selection['tied'] != ['1', '10', '11']:
        raise ValueError('unexpected discovery tie')
    frozen = {p: file_hash(study.folder/p) for p in ('selection.json', 'validation.json')}
    item = types.proposal(config, 'targets/bf2-linux-ia32/camera-type.json')
    unit, doc = item.plan['unit'], item.doc
    probes = [p for p in doc['probes'] if p['unit'] == unit]
    selected = {s for s, row in study.discovery.dice.items() if row['unit'] == unit}
    if (unit in study.holdout.doc['units'] or {p['symbol'] for p in probes} != selected or not selected
            or doc['program_sha256'] != study.discovery.doc['program_sha256']
            or options(doc, original['spec']) != doc['options']):
        raise ValueError('expected only the pinned Camera discovery probes')
    rows = {}
    folder = item.folder/'controls'
    for number in selection['tied']:
        saved = calibration.evidence(study.discovery, number)
        if digest(saved) != selection['evidence'][number]:
            raise ValueError('changed discovery measurement')
        spec = saved['spec']
        local = dict(doc, units={unit: doc['units'][unit]}, probes=probes, options=options(doc, spec))
        search = calibration.prepare(config, local, [])
        if (calibration.spec(search, local) != dict(spec, includes=local['includes']) or
                any(search.inputs[k] != study.discovery.inputs[k] for k in
                    ('compiler_sha256', 'identity', 'judge_sha256'))):
            raise ValueError('differing compiler or judge')
        result, objects = type_check.measure(item, search, item.proposed, folder/number)
        facts = type_check.facts(search.program, objects[unit], unit, item.evidence)
        checks = type_check.type_checks(item.evidence, facts)
        if not rows:
            reference = facts
        matched = sorted(k for k, r in result['checks'].items() if r['state'] == 'exact')
        rows[number] = dict(spec=result['spec'], object=result['builds'][unit]['sha256'],
                            dependencies=digest(result['builds'][unit]['dependencies']),
                            scores=result['scores']['probes'], matched=matched,
                            methods=sorted(set(checks['methods'])-set(checks['open_methods'])),
                            thunks=checks['thunks']-len(checks['open_thunks']),
                            table=checks['types'].get(item.plan['table'], []),
                            lost=assessment.regressions(reference, facts),
                            gained=assessment.regressions(facts, reference))
        atomic_json(folder/number/'comparison.json', rows[number])
    if any(file_hash(study.folder/p) != pin for p, pin in frozen.items()):
        raise ValueError('selection or holdout changed')
    report = dict(scope='discovery diagnostic only', study=study.key, frozen=frozen,
                  proposal=item.folder.name, controls=rows)
    atomic_json(folder/'report.json', report)
    return report


if __name__ == '__main__':
    print(dumps(run()), end='')
