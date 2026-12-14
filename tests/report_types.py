"""Inspect two GCC ia32 class layouts and replay the unit judge on their type data."""
import prepare_abi as abi
import report_abi
from match.unit import run_unit
from recon import profiles
from recon.config import Config
from recon.type_evidence import TypeEvidence
from recon.util import dumps

TABLES = {
    '33:1738': report_abi.CAMERA_TABLE,
    '33:4677': '_ZTVN4dice3hfe2io9MemStreamE',
}


def comparisons(program, obj, unit, evidence):
    _, report, _ = run_unit(program, obj, int(unit.split(':')[1]))
    names = {evidence['name']} | {node['name'] for node in evidence['hierarchy'].values()}
    checks = {name: [] for name in names}
    for group in ('checks', 'header_copies'):
        for row in report[group]:
            if row['check'] != 'types' or row['name'] not in names:
                continue
            issues = [field for data in row.get('data_ranges', []) for field in data.get('relocation_fields', [])
                      if field['state'] != 'equal']
            checks[row['name']].append(dict(group=group, state=row['state'], reason=row.get('reason'),
                                            relocation_issues=issues))
    return dict(unit_state=report['state'], object=report['object_sha256'], checks=checks)


def main():
    config = Config(abi.ROOT)
    study = profiles.prepare(config, profiles.plan(abi.PLAN))
    original, _ = report_abi.locked_baseline(study)
    train = study.discovery
    reader = TypeEvidence(train.program)
    tables = {unit: reader.describe(name) for unit, name in TABLES.items()}
    snapshots = {}
    for label in ('dice-abi-reduced', 'dice-abi-ordered'):
        fingerprint, _, objects = report_abi.snapshot(
            config, train, train.dice | study.holdout.dice, original['spec'], label)
        snapshots[label] = dict(study=fingerprint, units={
            u: comparisons(train.program, objects[u], u, evidence) for u, evidence in tables.items()})
    print(dumps(dict(original=train.doc['program_sha256'], judge=train.inputs['judge_sha256'],
                     tables=tables, snapshots=snapshots)), end='')


if __name__ == '__main__':
    main()
