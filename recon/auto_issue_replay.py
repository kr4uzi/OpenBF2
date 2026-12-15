"""Try one verified provider header in an isolated consumer queue."""
from hashlib import sha256

from . import auto, auto_issue_notes, auto_plan, auto_repair, auto_schedule, comparison
from .config import ReconError
from .util import atomic_json, digest


def _current(q, sid, unit, header, expected):
    """Only use checked, uninterrupted snapshots still bound to the same source files."""
    root, state, plan = q.root, q.state, q.plan
    if (q.interrupted or q.replay or auto_schedule.INTERRUPTED.intersection(state)
            or auto.paused(q.view) or root != auto_plan.folder(q.view)
            or state['files'][header] != expected):
        return False
    items = [i for i in plan['pilot']+plan['remainder'] if i['symbol'] == sid]
    if len(items) != 1 or items[0]['unit'] != unit:
        return False
    row = q.rows[sid]
    source = plan['units'][unit]
    for path in (source, header):
        name = '/checkout/'+path
        if row['dependencies'].get(name) != dict(path=name, sha256=state['files'][path]):
            return False
    if row['source_sha256'] != state['files'][source]:
        return False
    for name in ('plan.json', 'baseline.json', 'run.json', 'current'):
        if (root/name).resolve() != root/name:
            return False
    base = auto.read(root/'baseline.json')
    return (auto.read(root/'plan.json') == plan and auto.read(root/'run.json') == state
            and digest(base) == state['baseline'] and base['plan'] == digest(plan)
            and auto.latest(root, base, state) == q.rows
            and comparison.source_inputs(root/'current') == state['files'])


def _prepare(queue, item, note, provider):
    sid, unit = item['symbol'], item['unit']
    if (queue.view.root != provider.view.root or queue.root == provider.root
            or queue.plan['profile'] != provider.plan['profile']
            or queue.rows[sid]['state'] != 'different'
            or not auto_issue_notes.verified([note], queue.rows[sid])):
        return None
    header, prior, new = note['header'], note.get('previous_sha256'), note['sha256']
    if (not prior or prior == new or not header.startswith('src/') or not header.endswith('.h')
            or provider.rows[note['provider']]['state'] != 'exact'):
        return None
    selected = auto_repair.affected(queue.plan, queue.rows, item, [header])
    inputs = {i['unit']: queue.rows[i['symbol']]['dependencies'] for i in selected}
    key = digest(['issue-header', sid, note, inputs])
    if (key in queue.state.get('type_trials', {})
            or not _current(queue, sid, unit, header, prior)
            or not _current(provider, note['provider'], note['unit'], header, new)):
        return None
    path = provider.root/'current'/header
    if path.resolve() != path or not path.is_file():
        return None
    data = path.read_bytes()
    if sha256(data).hexdigest() != new:
        return None
    text = data.decode()
    comparison.style(text, header=True)
    return key, dict(kind='issue-header', type=note['issue'], changes={header: text})


def replay(queue, item, note, provider, image):
    """Abstain on stale findings. Propagate failures once the trial has started."""
    if image is None or provider is None:
        return None
    try:
        prepared = _prepare(queue, item, note, provider)
    except (OSError, ValueError, KeyError, TypeError, ReconError):
        return None
    if not prepared or auto.paused(queue.view) or auto.paused(provider.view):
        return None
    key, proposal = prepared
    trial = auto_repair.check(queue.view, queue.plan, image, queue.state, queue.rows,
                              key, item, proposal, None)
    if trial['status'] != 'accepted':
        queue.state.setdefault('type_trials', {})[key] = trial
        atomic_json(queue.root/'run.json', queue.state)
    queue.refresh()
    return trial
