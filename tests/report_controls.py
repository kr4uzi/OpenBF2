"""Replay fixed controls on distinct units without revising the game selection."""
from collections import Counter

import prepare_controls as controls
import report_abi
from recon import build, calibration, profiles
from recon.config import Config
from recon.util import digest, dumps, file_hash


def check_split(previous, fresh):
    rows = [*previous.values(), *fresh.values()]
    spans = [(r['address'], r['size']) for r in rows]
    if (not fresh or fresh.keys() & previous.keys()
            or {r['unit'] for r in previous.values()} & {r['unit'] for r in fresh.values()}
            or any(not r['unit'] or r['size'] <= 0 for r in rows)
            or calibration.unique_bytes(spans) != sum(size for _, size in spans)):
        raise ValueError('unresolved, overlapping or reused controls')


def breakdown(rows, checks):
    if checks.keys() != rows.keys():
        raise ValueError('incomplete comparison')
    matches = sorted(s for s in checks if checks[s]['state'] == 'exact')
    return dict(symbols=len(rows), code_bytes=sum(r['size'] for r in rows.values()),
                states=dict(Counter(r['state'] for r in checks.values())), exact=matches,
                exact_bytes=sum(rows[s]['size'] for s in matches))


def main():
    config = Config(controls.game.ROOT)
    study = profiles.prepare(config, profiles.plan(report_abi.abi.PLAN))
    _, reserved = report_abi.locked_baseline(study)
    selection = reserved['selection']
    if selection['tied'] != [str(i) for i in controls.SETTINGS]:
        raise ValueError('changed discovery tie')
    reference = dict(path=controls.OUTPUT, sha256=controls.MANIFEST_SHA256)
    doc, axes = profiles.component(config, reference)
    for name, pin in doc['pins'].items():
        if file_hash(build.tree_path(config.root, name)) != pin:
            raise ValueError('changed control input '+name)
    search = calibration.prepare(config, doc, axes)
    check_split(study.discovery.dice | study.holdout.dice, search.dice)
    if search.total != len(controls.SETTINGS):
        raise ValueError('unexpected number of controls')
    rows = {}
    for number, (setting, choice) in enumerate(zip(controls.SETTINGS, search.choices), 1):
        baseline = calibration.evidence(study.discovery, str(setting))
        spec = calibration.spec(search, doc, choice)
        if (not baseline or digest(baseline) != selection['evidence'][str(setting)]
                or spec != dict(baseline['spec'], includes=doc['includes'])):
            raise ValueError('changed compiler settings or evidence')
        result = calibration.evidence(search, str(number))
        report_abi.replay(search, search.inputs, result, spec)
        rows[str(setting)] = breakdown(search.dice, result['checks'])
    print(dumps(dict(diagnostic=search.fingerprint, study=study.key, controls=rows)), end='')


if __name__ == '__main__':
    main()
