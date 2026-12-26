"""Replay retained source locally before buying another Linux function attempt."""
from hashlib import sha256
from types import SimpleNamespace

from . import auto, auto_plan, auto_repair, auto_retries, auto_saved, auto_schedule, build, comparison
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


def _before_marking(q):
    """Resolve the measured owner only when the added comments are the entire edit."""
    from . import auto_migrate, auto_reindex
    if 'fragments' in q.plan or 'extension_retry' not in q.plan:
        return
    key, = q.plan['units']
    source = q.plan['units'][key]
    root = auto_plan.folder(q.view)
    parent, plan, state = auto_reindex.predecessor(root, q.plan)
    if (q.state['files'] != state['files'] | {source: q.state['files'][source]}
            or comparison.source_inputs(root/'current') != q.state['files']):
        return
    raw = build.tree_path(root/'current', source).read_bytes()
    if sha256(auto_reindex.strip_extra(raw, q.plan, key)).hexdigest() != state['files'][source]:
        return
    previous, _, rows = auto_migrate._old(parent, plan)
    if previous != state:
        return
    return SimpleNamespace(root=parent, plan=plan, state=state, rows=rows)


def _already_compared(q, previous, item, saved):
    """Avoid a duplicate miss only. Preserve the body and every retry opportunity."""
    from . import auto_reindex, auto_retained
    key, sid = item['unit'], item['symbol']
    if not previous or sid not in previous.rows or saved.report['state'] != 'different':
        return False
    source = q.plan['units'][key]
    old, row = previous.rows[sid], q.rows[sid]
    deps = dict(row['dependencies'])
    path = '/checkout/'+source
    deps[path] = dict(path=path, sha256=old['source_sha256'])
    if dict(row, dependencies=deps, source_sha256=old['source_sha256']) != old:
        return False

    def body(root, plan, state):
        unit = SimpleNamespace(source_root=root/'current', source=source, inputs=state['files'],
                               task=item, record=plan['description']['units'][key])
        return comparison.Unit.body(unit, saved.body)

    candidate = body(previous.root, previous.plan, previous.state)
    current = body(auto_plan.folder(q.view), q.plan, q.state)
    if auto_reindex.strip_extra(current, q.plan, key) != candidate:
        return False
    inputs = _inputs(previous.plan, previous.state, item, old, saved)
    if not inputs:
        record = auto.read(q.view.root/'state/comparisons'/saved.evidence['context']/'baseline.json')
        return (saved.inputs == previous.state['files'] == record['inputs']
                and digest([record['identity'], record['inputs'], record['baseline']]) == saved.evidence['context']
                and auto_retained._baseline(record, previous.plan['profile'], old)
                and sha256(candidate).hexdigest() == saved.report['source_sha256'])
    trial = previous.state.get('type_trials', {}).get(inputs[0], {})
    return (trial.get('kind') == KIND and trial.get('symbol') == sid
            and trial.get('owners') == [key] and trial.get('changed') == inputs[1]
            and isinstance(trial.get('measured'), str) and len(trial['measured']) == 64
            and isinstance(trial.get('observed'), dict) and trial['observed'].items() <= previous.state['files'].items()
            and trial.get('candidate') == saved.evidence['candidate']
            and trial.get('context') == saved.evidence['context']
            and trial.get('status') == 'rejected' and trial.get('state') == 'different'
            and trial.get('percentage', 100) <= saved.percentage
            and q.state.get('type_trials', {}).get(inputs[0]) == trial)


def _pending(q):
    if (q.interrupted or q.replay or not q.state.get('snapshot')
            or q.plan.get('destructor_family') or auto_schedule.compiler_only(q.plan)
            or q.plan['profile'].get('program') != auto_plan.PROGRAM):
        return
    check_markers = 'extension_retry' in q.plan
    previous = None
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
            if (not inputs or inputs[0] in q.state.get('type_trials', {})
                    or auto_repair.replay_miss(q, item, saved, 'predecessor')):
                continue
            if check_markers:
                previous = _before_marking(q)
                check_markers = False
            if previous and _already_compared(q, previous, item, saved):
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


def _outside(q, item):
    """Fingerprint everything except the one marked body selected for a worker."""
    key, sid = item['unit'], item['symbol']
    name = q.plan['units'][key]
    try:
        slot = q.plan['description']['units'][key]['bodies'][sid]
        if slot != 'slot_'+sid.replace(':', '_'):
            return
        path = build.tree_path(q.root/'current', name)
        if path.resolve() != path or path.stat().st_size > 1024*1024:
            return
        data = path.read_bytes()
        files = q.state['files']
        if sha256(data).hexdigest() != files[name]:
            return
        start, end = (f'/* {tag}:{slot} */'.encode() for tag in ('recon', 'end'))
        comments = {m[0].encode() for m in comparison.MASK.finditer(data.decode()) if m[0].startswith('/*')}
        if data.count(start) != 1 or data.count(end) != 1 or not {start, end} <= comments:
            return
        before, _, rest = data.partition(start)
        body, _, after = rest.partition(end)
        comparison.body_bytes(body)
        return digest([q.base['plan'], files | {name: None}, sha256(before).hexdigest(), sha256(after).hexdigest()])
    except (OSError, KeyError, ValueError, ReconError):
        return


class Replays:
    """Drain fresh evidence before work. Batch recent misses across sibling edits."""

    def __init__(self, limit, config=None):
        self.limit = limit
        self.trials = []
        self.pending = False
        self.deferred = {}
        self.before = {}
        self.number = getattr(config, 'attribution_pass', None)
        run = getattr(config, 'attribution_run', None)
        self.windows = None
        if run and self.number:
            # Hints live only on this supervisor. Restarting checks the latest
            # input immediately. A second edit cannot extend the first deadline.
            prior, windows = getattr(config, '_sibling_replays', (None, {}))
            self.windows = {k: v for k, v in windows.items() if prior == run and v > self.number}
            config._sibling_replays = run, self.windows

    def capture(self, batch):
        """Remember the exact pre-edit inputs before worker threads can modify them."""
        if self.windows is None:
            return
        for q, _, (_, items), _ in batch:
            if len(items) != 1 or q.replay or q.interrupted:
                continue
            item, = items
            outside = _outside(q, item)
            if outside:
                old = dict(files=q.state['files'].copy(), type_trials=q.state.get('type_trials', {}).copy())
                self.before[q.root] = item, outside, old, q.rows

    def _changes(self, q):
        if q.root in self.before:
            item, outside, old, rows = self.before.pop(q.root)
            sid = item['symbol']
            if (q.rows[sid]['state'] == 'exact' and rows[sid]['state'] != 'exact'
                    and outside == _outside(q, item) and old['files'] != q.state['files']):
                return item, old, rows

    def _work(self, q, flush):
        self.deferred.pop(q.root, None)
        edit = self._changes(q)
        ready = {i['symbol'] for i in q.ready}
        for entry in _pending(q):
            priority, _, item, saved, _ = entry
            key, sid = priority[-1], item['symbol']
            if edit and edit[0]['unit'] == item['unit'] and edit[0]['symbol'] != sid:
                # The original saved context may predate several header changes.
                # Require a measured miss on the immediately preceding file or a
                # continuous chain of edits to other marked bodies only.
                old = _inputs(q.plan, edit[1], item, edit[2][sid], saved)
                if old:
                    trial = edit[1]['type_trials'].get(old[0], {})
                    if old[0] in self.windows:
                        self.windows[key] = self.windows[old[0]]
                    elif (trial.get('kind') == KIND and trial.get('symbol') == sid
                          and trial.get('candidate') == saved.evidence['candidate']
                          and trial.get('status') == 'rejected' and trial.get('state') == 'different'
                          and trial.get('percentage', 100) < 90):
                        self.windows[key] = self.number+2
            if (not flush and self.windows and key in self.windows
                    and sid not in q.retries and sid not in ready):
                self.deferred.setdefault(q.root, {})[key] = sid
            else:
                yield entry

    def flush(self, queues, image):
        waiting = [q for q in queues if q.root in self.deferred]
        if waiting and not self.pending:
            self.run(waiting, image, flush=True)

    def run(self, queues, image, *, flush=False):
        if not queues or image is None or any(q.interrupted or q.replay for q in queues):
            return
        from match.measurement import Measurement
        analysis = None
        self.pending = False
        while True:
            pending = sorted((entry for q in queues for entry in self._work(q, flush)), key=lambda r: r[0])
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
        result = dict(attempted=len(self.trials), accepted=sum(t['status'] == 'accepted' for t in self.trials),
                      pending=self.pending)
        if self.deferred:
            result['deferred'] = sum(map(len, self.deferred.values()))
        return result


def improved(view, plan, state, item, row):
    """Only a measured gain over all prior jobs can reopen a header-only retry."""
    sid = item['symbol']
    if (plan['profile'].get('program') != auto_plan.PROGRAM or row.get('regressions')
            or row.get('judge_state') != 'different' or not state.get('type_trials')
            or row['source_sha256'] != state['files'][plan['units'][item['unit']]]):
        return False
    best = row['percentage']
    for job in auto_retries.reports(state, sid):
        score = (job.get('strongest') or {}).get('percentage')
        if type(score) not in (int, float) or not 0 <= score < 100:
            return False
        best = max(best, score)
    # Check inexpensive metadata before walking any retained objects.
    def gain(trial):
        return (trial.get('kind') == KIND and trial.get('symbol') == sid
                and trial.get('preserved') and trial.get('status') == 'rejected'
                and trial.get('state') == 'different' and best < trial['percentage'] < 100
                and (trial['percentage'] >= 90 or trial['percentage'] >= max(50, best+5)))

    history = state['type_trials']
    if not any(map(gain, history.values())):
        return False
    for saved in auto_saved.candidates(view, plan, state, item):
        inputs = _inputs(plan, state, item, row, saved)
        if not inputs or not any(name.endswith(('.h', '.hpp', '.inl')) for name in inputs[1]):
            continue
        trial = history.get(inputs[0], {})
        if (gain(trial) and trial['candidate'] == saved.evidence['candidate']
                and trial['percentage'] > saved.percentage):
            return True
    return False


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
