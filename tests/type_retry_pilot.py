"""Replay one saved MemStream getter across an interrupted pilot-only type retry."""
from copy import copy
from hashlib import sha256
import json
from pathlib import Path
import shutil
import sys
import tempfile
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from recon import assessment, build, comparison, journal, loop, profiles, type_retry, types
from recon.config import Config, ReconError
from recon.lifetime import command_signals
from recon.util import atomic_bytes, atomic_json, digest, dumps, file_hash


PLAN = 'targets/bf2-linux-ia32/memstream-type.json'
SYMBOL = '33:19085'
SOURCE = 'IO/Stream/MemStream.cpp'
REQUEST = 'HEADER REQUEST '+json.dumps(dict(type='dice::hfe::io::MemStream',
    reason='The getSizeLimit body reads the position offset. Check the final two member declarations.'))


class InterruptedAtRetry(Exception):
    """Stop only after the coordinator has recorded the candidate and retry intent."""


def prepare(config, root):
    """Create an independent source tree with the configured kit and measured profile."""
    pilot = copy(config)
    pilot.root = root
    pilot.original = config.original
    plan = types.request(config, PLAN)
    doc, _ = profiles.component(config, plan['snapshot'])
    target = 'targets/'+doc['program']
    for path in (PLAN, plan['snapshot']['path'], target+'/disasm.json', *doc['pins']):
        destination = build.tree_path(root, path)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(build.tree_path(config.root, path), destination)
    for path in ('toolchains', 'cache/toolchains', 'cache/disasm', 'cache/calibration', 'state/calibration'):
        if (config.root/path).is_dir():
            (root/path).parent.mkdir(parents=True, exist_ok=True)
            (root/path).symlink_to(config.root/path, target_is_directory=True)

    item = types.proposal(pilot, PLAN)
    header = item.plan['header']
    # Keep the stale header compilable, with the right total size. Only the
    # offsets of the last two members are in doubt in this controlled example.
    order = '    unsigned int m_position;\n    unsigned int m_sizeLimit;'
    body = '{ return m_sizeLimit; }'
    if item.proposed[header].count(order) != 1 or item.proposed[SOURCE].count(body) != 1:
        raise ValueError('unexpected MemStream declaration or getter')
    stale = item.proposed[header].replace(order, '\n'.join(reversed(order.splitlines())))
    marked = item.proposed[SOURCE].replace(body, '/* recon:limit */ { return 0; } /* end:limit */')
    for name, text in {**item.proposed, header: stale, SOURCE: marked}.items():
        atomic_bytes(build.tree_path(root, 'src/'+name), text.encode())
    record = dict(name=Path(SOURCE).name, source='src/'+SOURCE, kind='source', bodies={SYMBOL: 'limit'})
    atomic_json(root/target/'build.json', dict(version=1, defaults={}, option_sets={}, units={plan['unit']: record}))
    task = dict(unit=plan['unit'], symbol=SYMBOL, profile=plan['snapshot']['path'], experiment='1',
                type_plan=dict(path=PLAN, sha256=file_hash(root/PLAN), before_sha256=sha256(stale.encode()).hexdigest()))
    return pilot, task, body.encode()


def run(config):
    work = config.root/'cache/work'
    work.mkdir(parents=True, exist_ok=True)
    # Retain the saved candidate, session, two reports and ledger for review.
    root = Path(tempfile.mkdtemp(prefix='type-retry-', dir=work))
    pilot, task, candidate = prepare(config, root)
    approval = type_retry.approved(pilot, task, pilot=True)
    unit = comparison.Unit(pilot, task, pilot=True)
    unit.identity['type_plan'] = task['type_plan']
    baseline = unit.measure()
    if baseline['unit_state'] == 'unusable' or baseline['state'] != 'different':
        raise ValueError('expected a compilable and differing baseline')
    path = root/'state/session.json'
    session = dict(unit=unit.unit, type_plan=task['type_plan'])
    compare = loop.Comparison(unit, baseline, SYMBOL)
    compare.retry = type_retry.Retry(unit, approval, compare.context, session, path)
    with patch.object(type_retry.Retry, 'prepare', side_effect=InterruptedAtRetry):
        try:
            compare.evaluate(candidate, request=REQUEST)
        except InterruptedAtRetry:
            pass
        else:
            raise ValueError('retry did not reach the interruption point')
    session = json.loads(path.read_bytes())
    pending = session['type_retry']
    key = sha256(candidate).hexdigest()
    folder = compare.base/key
    if (pending['status'] != 'pending' or pending['candidate'] != key
            or pending['trigger'] != 'header_request' or file_hash(folder/'body') != key):
        raise ValueError('missing retry intent or changed submission')
    atomic_json(root/'state/interrupted.json', session)

    resumed = loop.Comparison(unit, baseline, SYMBOL)
    resumed.retry = type_retry.Retry(unit, approval, resumed.context, session, path)
    evidence = resumed.evaluate((folder/'body').read_bytes())
    retry = json.loads(path.read_bytes())['type_retry']
    if retry['status'] != 'compared':
        raise ValueError('retry blocked in '+str(root.relative_to(config.root))+': '+str(retry.get('reason')))
    before = json.loads((folder/'before_type.json').read_bytes())
    after = json.loads((folder/'comparison.json').read_bytes())
    unit.check_inputs()
    if (before['state'] != 'different' or after['state'] != 'exact'
            or evidence['candidate'] != key or evidence['report'] != digest(after)
            or evidence['type_retry'] != retry['validation'] or retry['candidate'] != key
            or assessment.regressions(baseline, after) or assessment.regressions(before, after)
            or (root/'results').exists()):
        raise ValueError('retry did not preserve the submission and prior verified facts in '+str(root))
    report = dict(scope='isolated saved body', folder=str(root.relative_to(config.root)),
                  program=unit.program, unit=unit.unit, symbol=SYMBOL, profile=unit.profile['status'],
                  baseline=baseline['state'], candidate=key, resumed=True, submissions=1, retry=retry,
                  before=dict(state=before['state'], percentage=before['percentage'], object=before['object_sha256']),
                  after=dict(state=after['state'], percentage=after['percentage'], object=after['object_sha256']),
                  lost_facts=[], published=False)
    atomic_json(root/'report.json', report)
    return report


if __name__ == '__main__':
    try:
        with journal.run_lock(ROOT), command_signals():
            print(dumps(run(Config(ROOT))), end='')
    except (OSError, ValueError, ReconError) as error:
        sys.exit('type retry pilot failed: '+str(error))
