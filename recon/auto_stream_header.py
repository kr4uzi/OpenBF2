"""Private compiler trials for chained diagnostic insertions.

Each queue has a separate header copy. Only a new exact consumer with
preserved sibling evidence can advance that queue. Promotion remains a
separate production-wide check.
"""
from hashlib import sha256
import re

from . import auto_serialization as serial
from .config import ReconError
from .util import atomic_json, digest


KIND = 'shared-header'
SHORT = '5a0752e19f68ba5bf3ddb9743d2c342c7a5f2aeb7076244131dde99c29243e18'
LONG = 'dce17f883c59d3ecc11569734ff43047a6d2c02fc0ea603d49c459c56e3115f7'
STREAM_SHORT = 'f3d8fd457520baa85fc5724808a9666dd6f15f0529ba7cc16907e58926ffceef'
STREAM_LONG = '24de57bd67533aa19f89f73e89999cfdedeb74ffd09611f3be5d329463dc3d94'
_PAIRS = {SHORT: (b'value', STREAM_SHORT), LONG: (b'v', STREAM_LONG)}
_CHAIN = re.compile(r'\bDebug\s*\([^;{}]*?\)\s*<<[^;{}]*?<<')


def corrected(data):
    """Match both entire inputs and outputs, preserving all other lines."""
    form = _PAIRS.get(sha256(data).hexdigest())
    if not form:
        return
    name, expected = form
    old = b'Debug& operator<<(const T& '+name+b') { m_stream << '+name+b'; return *this; }'
    new = b'std::ostream& operator<<(const T& '+name+b') { return m_stream << '+name+b'; }'
    if data.count(old) != 1:
        return
    result = data.replace(old, new, 1)
    if sha256(result).hexdigest() == expected:
        return result


def joint_required(live, changes):
    """A stream return type changes code in other already installed files.

    Keep both declaration forms readable, but a single owner cannot
    migrate the shared signature. Its consumers need a joint replay.
    """
    header = serial.DEBUG
    return (header in changes and header in live and live[header] != changes[header]
            and sha256(changes[header]).hexdigest() in (STREAM_SHORT, STREAM_LONG)
            and sha256(live[header]).hexdigest() not in (STREAM_SHORT, STREAM_LONG))


def _offer(q):
    """Prefer many independently callable chains with already verified controls."""
    from . import auto, auto_class_examples, auto_schedule, build, source
    key = getattr(q.view, 'pool_unit', None)
    if (not key or not q.state.get('snapshot') or q.replay or q.interrupted
            or auto_schedule.INTERRUPTED.intersection(q.state) or auto.paused(q.view)
            or getattr(q.view, 'publication_pilot', False) or q.plan.get('experiments')
            or q.plan.get('destructor_family') or set(q.plan['units']) != {key}
            or q.state['files'].get(serial.DEBUG) not in _PAIRS
            or q.policy.scope is None or q.policy.scope.get(key) != q.plan['units'][key]
            or key in q.policy.mapped or key in q.policy.partial
            or q.policy.owners is not None and key not in q.policy.owners
            or q.policy.live.get(serial.DEBUG) not in (SHORT, STREAM_SHORT)):
        return
    path = q.plan['units'][key]
    items = q.plan['pilot']+q.plan['remainder']
    if (not items or any(i['unit'] != key for i in items)
            or set(q.rows) != {i['symbol'] for i in items}):
        return
    control = sum(r['state'] == 'exact' for r in q.rows.values())
    header = '/checkout/'+serial.DEBUG
    pin = dict(path=header, sha256=q.state['files'][serial.DEBUG])
    row = q.rows[items[0]['symbol']]
    if (row['dependencies'].get(header) != pin or not row.get('object_sha256')
            or any(r.get('object_sha256') != row['object_sha256']
                   or r['source_sha256'] != q.state['files'][path]
                   or r['dependencies'] != row['dependencies'] for r in q.rows.values())):
        return
    replacement = corrected(build.tree_path(q.root/'current', serial.DEBUG).read_bytes())
    if not replacement:
        return
    changes = {serial.DEBUG: replacement}
    stamp = digest([KIND, q.base['plan'], row['dependencies'], sha256(replacement).hexdigest()])
    if stamp in q.state.get('type_trials', {}):
        return
    data = build.tree_path(q.root/'current', path).read_bytes()
    chains = []
    for item in items:
        sid = item['symbol']
        if q.rows[sid]['state'] != 'different' or sid in q.policy.covered:
            continue
        body = auto_class_examples._reference(data, sid)
        if body and _CHAIN.search(source.masked(body.decode())):
            chains.append(item)
    if chains:
        return (not control, -len(chains), -sum(i['size'] for i in chains), key), stamp, changes, chains


def _trial(q, image, stamp, changes, chains):
    """Find the affected methods, then replay gains through normal type integration."""
    from match import Unusable
    from . import auto, auto_plan, auto_repair, comparison
    if (auto_plan.folder(q.view) != q.root or auto.read(q.root/'plan.json') != q.plan
            or auto.read(q.root/'run.json') != q.state or auto.read(q.root/'baseline.json') != q.base
            or q.state['baseline'] != digest(q.base) or q.base['plan'] != digest(q.plan)
            or auto.latest(q.root, q.base, q.state) != q.rows
            or comparison.source_inputs(q.root/'current') != q.state['files']):
        raise ReconError('changed shared header trial inputs')
    selected = auto_repair.affected(q.plan, q.rows, chains[0], changes)
    unit = chains[0]['unit']
    trial = dict(kind=KIND, type='diagnostic-stream', headers=sorted(changes),
                 owners=[unit], symbol=chains[0]['symbol'], status='rejected')
    try:
        after = auto_plan.measure(q.view, q.plan, image, q.root/'current', selected, assisted=True,
                                  replacements=changes)
    except (comparison.CompileError, Unusable):
        trial['reason'] = 'shared header compilation failed'
    else:
        if after.keys() != q.rows.keys():
            raise ReconError('incomplete shared header comparison')
        gained = [i for i in chains if after[i['symbol']]['state'] == 'exact']
        if gained:
            item = gained[0]
            candidate = auto.Candidate(q.view, q.plan, item, q.rows[item['symbol']])
            proposal = dict(kind=KIND, type=trial['type'], symbols=[i['symbol'] for i in gained],
                            changes={name: data.decode() for name, data in changes.items()})
            return auto_repair._check_edits(q.view, q.plan, image, q.state, q.rows, stamp,
                                            item, proposal, candidate, changes)
        trial.update(measured=digest(after), reason='no new exact consumer of the shared header')
    return trial


def run(queues, image, limit):
    """At most one private variant per eligible queue and dependency fingerprint."""
    from . import auto, auto_plan, auto_schedule, build
    if image is None or limit <= 0:
        return []
    choices = []
    for q in queues:
        if (isinstance(q, auto_schedule.Queue) and not auto_schedule.compiler_only(q.plan)
                and (offer := _offer(q))):
            choices.append((*offer, q))
    if not choices:
        return []
    original = sha256(image.data).hexdigest()
    judge = build.judge_hash()
    trials = []
    for _, stamp, changes, chains, q in sorted(choices, key=lambda x: x[0])[:limit]:
        if auto.paused(q.view):
            break
        profile = q.plan['profile']
        if (profile['program'] != auto_plan.PROGRAM or profile['program_sha256'] != original
                or original != serial.PROGRAM_SHA or profile['judge_sha256'] != judge):
            raise ReconError('changed shared header comparison profile')
        trial = _trial(q, image, stamp, changes, chains)
        if trial['status'] != 'accepted':
            if auto.read(q.root/'run.json') != q.state:
                raise ReconError('changed shared header trial history')
            q.state.setdefault('type_trials', {})[stamp] = trial
            atomic_json(q.root/'run.json', q.state)
        q.refresh()
        trials.append(dict(unit=chains[0]['unit'], **trial))
    return trials
