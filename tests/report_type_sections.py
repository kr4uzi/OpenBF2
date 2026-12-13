"""Replay whole discovery objects behind the frozen tie without rebuilding or ranking."""
import prepare_abi as abi
import report_abi
from recon import assessment, calibration, profiles
from recon.config import Config
from recon.util import digest, dumps


def run():
    config = Config(abi.ROOT)
    study = profiles.prepare(config, profiles.plan(abi.PLAN))
    baseline, reserved = report_abi.locked_baseline(study)
    selection = reserved['selection']
    if selection['tied'] != ['1', '10', '11']:
        raise ValueError('unexpected discovery tie')
    train = study.discovery
    before, rows = {}, {}
    for number in selection['tied']:
        saved = calibration.evidence(train, number)
        if not saved or digest(saved) != selection['evidence'][number]:
            raise ValueError('changed discovery evidence')
        objects = report_abi.replay(train, train.inputs, saved, saved['spec'])
        units = {}
        for unit, obj in objects.items():
            if unit not in before:
                before[unit] = report_abi.unit_facts(train.program, obj, unit)
            unchanged = saved['builds'][unit]['sha256'] == baseline['builds'][unit]['sha256']
            after = before[unit] if unchanged else report_abi.unit_facts(train.program, obj, unit)
            units[unit] = dict(identical_object=unchanged, state=after['unit_state'],
                               lost=assessment.regressions(before[unit], after),
                               gained=assessment.regressions(after, before[unit]))
        rows[number] = units
    return dict(scope='frozen discovery only', study=study.key, controls=rows)


if __name__ == '__main__':
    print(dumps(run()), end='')
