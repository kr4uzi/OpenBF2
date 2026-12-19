"""Replay retained source locally before buying another Linux function attempt."""
from hashlib import sha256

from . import auto, auto_plan, auto_repair, auto_saved, auto_schedule, build
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest


KIND = 'saved-body'


def _observed(row):
    return {entry['path'].removeprefix('/checkout/'): entry['sha256']
            for entry in row['dependencies'].values() if entry != 'kit'
            and entry['path'].startswith('/checkout/')}


def _inputs(plan, state, item, row, saved):
    """Fingerprint only compiler inputs. A model hint or a new score cannot change the object."""
    source = plan['units'][item['unit']]
    sid = item['symbol']
    files = state['files']
    current = _observed(row)
    if (row['source_sha256'] != files[source] or current.get(source) != files[source]
            or any(files.get(k) != h for k, h in current.items())):
        raise ReconError('stale saved-body compiler inputs')
    names = current.keys() | saved.dependencies.keys()
    for name in saved.missing:
        names.update(p for p in files if p == name or p.endswith('/'+name))
    body = saved.evidence['candidate']
    changed = sorted(name for name in names if saved.inputs.get(name) != files.get(name))
    if not changed:
        return None
    stamps = {name: files.get(name) for name in names}
    key = digest([KIND, plan['profile'], plan['description'], item['unit'], sid, body, stamps])
    # A conditional include can first appear in the substituted body.
    # Its preimage is known only after the compiler has seen the new source.
    history = state.get('type_trials', {})
    while key in history:
        extra = history[key].get('observed', {})
        delta = {p: files.get(p) for p in extra if extra[p] != files.get(p)}
        if not delta:
            break
        changed = sorted(set(changed) | delta.keys())
        key = digest([key, delta])
    return key, changed


def _pending(q):
    if (q.interrupted or q.replay or not q.state.get('snapshot')
            or q.plan.get('destructor_family') or auto_schedule.compiler_only(q.plan)
            or q.plan['profile'].get('program') != auto_plan.PROGRAM):
        return
    for item in q.plan['pilot']+q.plan['remainder']:
        sid, owner = item['symbol'], item['unit']
        row = q.rows[sid]
        if (row['state'] != 'different' or q.policy.covered.get(sid) == owner
                or q.policy.owners is not None and owner not in q.policy.owners
                or q.state['finished'].get(sid, {}).get('status') != 'parked'
                and sid not in q.plan.get('seeds', {})):
            continue
        for saved in auto_saved.candidates(q.view, q.plan, q.state, item):
            inputs = _inputs(q.plan, q.state, item, row, saved)
            if not inputs or inputs[0] in q.state.get('type_trials', {}):
                continue
            key, changed = inputs
            header = any(n != q.plan['units'][owner] for n in changed)
            priority = (sid not in q.retries, not header, -saved.percentage, sid, key)
            yield priority, q, item, saved, changed


def _check(q, image, item, saved, changed, key, analysis):
    """Use the ordinary full owner replay, including every sibling and a second exact check."""
    sid = item['symbol']
    root = q.root
    if (root != auto_plan.folder(q.view) or auto.read(root/'plan.json') != q.plan
            or auto.read(root/'run.json') != q.state or auto.read(root/'baseline.json') != q.base
            or q.state['baseline'] != digest(q.base) or q.base['plan'] != digest(q.plan)
            or auto.latest(root, q.base, q.state) != q.rows or auto_schedule.INTERRUPTED.intersection(q.state)
            or any((root/name).resolve() != root/name for name in ('current', 'plan.json', 'baseline.json', 'run.json'))
            or _inputs(q.plan, q.state, item, q.rows[sid], saved) != (key, changed)):
        raise ReconError('changed saved-body replay checkpoint')
    unit = auto.Candidate(q.view, q.plan, item, q.rows[sid])
    if (unit.inputs != q.state['files'] or sha256(saved.body).hexdigest() != saved.evidence['candidate']
            or unit.identity['judge'] != q.plan['profile']['judge_sha256']):
        raise ReconError('changed saved-body trial inputs')
    proposal = dict(kind=KIND, type='function', changes={}, candidate=saved.evidence['candidate'],
                    context=saved.evidence['context'], changed=changed)
    trial = auto_repair._check_edits(q.view, q.plan, image, q.state, q.rows, key, item, proposal,
                                     unit, {unit.source: unit.body(saved.body)}, analysis=analysis)
    if trial['status'] != 'accepted':
        unit.check_inputs()
        if auto.read(root/'run.json') != q.state:
            raise ReconError('changed saved-body trial history')
        q.state.setdefault('type_trials', {})[key] = trial
        atomic_json(root/'run.json', q.state)
    q.refresh()
    return trial


class Replays:
    """A pass has a finite local budget. Unfinished replay work precedes any new reservations."""

    def __init__(self, limit):
        self.limit = limit
        self.trials = []
        self.pending = False

    def run(self, queues, image):
        if not queues or image is None or any(q.interrupted or q.replay for q in queues):
            return
        from match.measurement import Measurement
        analysis = None
        self.pending = False
        while True:
            pending = sorted((entry for q in queues for entry in _pending(q)), key=lambda r: r[0])
            if not pending:
                return
            for priority, q, item, saved, changed in pending:
                if len(self.trials) >= self.limit or auto.paused(q.view):
                    self.pending = True
                    return
                if analysis is None:
                    profile = q.plan['profile']
                    if (sha256(image.data).hexdigest() != profile['program_sha256']
                            or build.judge_hash() != profile['judge_sha256']):
                        raise ReconError('changed saved-body original or matcher')
                    analysis = Measurement(image)
                log('Recompiling saved body', item['symbol'], 'changed inputs', len(changed), flush=True)
                trial = _check(q, image, item, saved, changed, priority[-1], analysis)
                self.trials.append(trial)
                log('Saved body', item['symbol'], trial['status'], trial.get('percentage'), flush=True)
                if trial['status'] == 'accepted':
                    # A different body can change any other method in this translation unit.
                    # Discard the remaining selections and derive them from the new checkpoint.
                    break
            else:
                return

    def summary(self):
        return dict(attempted=len(self.trials), accepted=sum(t['status'] == 'accepted' for t in self.trials),
                    pending=self.pending)


def seed(unit, state):
    """Offer the best still-improving replay to an independently authorized worker retry."""
    if hasattr(unit, 'prior_body') or not state.get('type_trials'):
        return
    strongest = unit.before.get('percentage', 0)
    for saved in auto_saved.candidates(unit.config, unit.plan, state, unit.item):
        inputs = _inputs(unit.plan, state, unit.item, unit.before, saved)
        if not inputs:
            continue
        trial = state['type_trials'].get(inputs[0])
        if (trial and trial.get('kind') == KIND and trial.get('preserved') and trial['state'] == 'different'
                and trial['candidate'] == saved.evidence['candidate'] and trial['percentage'] > strongest):
            strongest = trial['percentage']
            unit.prior_body = (dict(prior=saved.evidence['context'], sha256=trial['candidate']), saved.body)
