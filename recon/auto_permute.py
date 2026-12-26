"""Finite local C++ expression trials on near matches, before worker reservations."""
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
import threading
from hashlib import sha256

from match.measurement import Measurement

from . import (auto, auto_class_examples, auto_plan, auto_repair, auto_retries, auto_saved, auto_schedule,
               auto_transform, build)
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest


KIND = 'expression'
_MINIMUM = 65
_MAX_SIZE = 768
_MAX_VARIANTS = 8


@dataclass(frozen=True)
class Proposal:
    item: dict
    rewrite: auto_transform.Rewrite
    start: float
    seed: str
    key: str
    candidate: str

    def request(self):
        return dict(kind=KIND, type=self.rewrite.rule, changes={}, candidate=self.candidate, seed=self.seed)


def _records(view, plan, state, item, row, current, *, transfer=None):
    """Use current inputs and up to two independently measured, stronger seeds."""
    sid = item['symbol']
    if not auto_transform.safe_body(current):
        return
    seeds = [(current, row['percentage'])]
    known = {_sha(current)}
    for job in auto_retries.reports(state, sid):
        known.update(e.get('candidate') for run in job.get('runs', ()) for e in run.get('evidence', ())
                     if isinstance(e, dict))
    for saved in auto_saved.candidates(view, plan, state, item):
        if (saved.report['state'] == 'different' and saved.percentage > row['percentage']
                and all(state['files'].get(p) == h for p, h in saved.dependencies.items())
                and saved.body.count(b'\n') == current.count(b'\n')
                and _sha(saved.body) == saved.evidence.get('candidate')):
            seeds.append((saved.body, saved.percentage))
            known.add(_sha(saved.body))
            if len(seeds) == 3:
                break
    context = digest([KIND, plan['profile'], plan['description'], sid, row['object_sha256'],
                      row['source_sha256'], row['dependencies']])
    for body, start in sorted(seeds, key=lambda x: -x[1]):
        if not _MINIMUM <= start < 100:
            continue
        choices = list(auto_transform.variants(body))
        if transfer and body == current:
            choices.insert(0, transfer)
        for rewrite in choices:
            candidate = _sha(rewrite.body)
            if candidate in known:
                continue
            known.add(candidate)
            yield Proposal(item, rewrite, start, _sha(body), digest([context, candidate]), candidate)


def _sha(data):
    return sha256(data).hexdigest()


def _sources(queues):
    files = {}
    for q in queues:
        if (q.plan.get('destructor_family') or auto_schedule.compiler_only(q.plan)
                or q.plan['profile'].get('program') != auto_plan.PROGRAM or not q.state.get('snapshot')):
            continue
        for key, path in q.plan['units'].items():
            if key in q.plan.get('experiments', {}) or not path.endswith('.cpp'):
                continue
            file = build.tree_path(q.root/'current', path)
            if file.resolve() != file or not file.is_file() or file.stat().st_size > 1024*1024:
                continue
            data = file.read_bytes()
            if _sha(data) == q.state['files'].get(path):
                files[q.root, key] = data
    return files


def _eligible(q, item, row):
    sid, owner = item['symbol'], item['unit']
    job = q.state.get('finished', {}).get(sid, {})
    path = q.plan['units'][owner]
    return (0 < item['size'] <= _MAX_SIZE and 0 <= row['percentage'] < 100
            and row.get('state') == row.get('judge_state') == 'different' and row.get('object_sha256')
            and not row.get('regressions') and row['source_sha256'] == q.state['files'][path]
            and q.policy.scope is not None and q.policy.scope.get(owner) == path
            and owner not in q.policy.mapped and sid not in q.policy.covered
            and (q.policy.owners is None or owner in q.policy.owners)
            and not job.get('header_request') and (not job or job.get('status') == 'parked')
            and q.plan['description']['units'][owner]['bodies'].get(sid) == 'slot_'+sid.replace(':', '_'))


def _ranked(q, item, row, data, library):
    current = auto_class_examples._reference(data, item['symbol'])
    if not current:
        return
    history = q.state.get('type_trials', {})
    count = 0
    options = []
    transfer = auto_transform.transfer(library, item, data, current)
    for option in _records(q.view, q.plan, q.state, item, row, current, transfer=transfer):
        if option.key in history:
            count += 1
            continue
        learned, instances = library.rank(item['unit'], option.rewrite)
        priority = (not learned, -option.start, -instances, -item['size'], item['symbol'], option.rewrite.rule)
        options.append((priority, option))
    if options and count < _MAX_VARIANTS:
        priority, proposal = min(options, key=lambda entry: entry[0])
        return (count, *priority), proposal


def candidates(queues):
    """At most one new source per function. A new accepted body invalidates the batch."""
    files = _sources(queues)
    library = auto_transform.learn(queues, files)
    offers = []
    from . import auto_emission
    for q in queues:
        protected = auto_emission.held(q) if q.state.get('positions') else {}
        for item in q.plan['pilot']+q.plan['remainder']:
            if item['symbol'] in protected:
                continue
            data = files.get((q.root, item['unit']))
            if not data:
                continue
            row = q.rows[item['symbol']]
            if not _eligible(q, item, row):
                continue
            # Cheap exclusion for low scoring bodies with no alternatives.
            if (row['percentage'] < _MINIMUM and item['symbol'] not in q.state.get('finished', {})
                    and item['symbol'] not in q.plan.get('seeds', {})):
                continue
            try:
                entry = _ranked(q, item, row, data, library)
            except auto_class_examples._ERRORS:
                continue
            if entry:
                offers.append((*entry, q))
    # Give each file one chance first. Avoid filling a pass with identical sibling failures.
    ordered = sorted(offers, key=lambda entry: entry[0])
    first, rest, owners = [], [], set()
    for entry in ordered:
        owner = entry[1].item['unit']
        (rest if owner in owners else first).append(entry)
        owners.add(owner)
    return library, first+rest


def _check(q, image, proposal, analysis, library):
    plan = q.plan
    root, item = q.root, proposal.item
    sid = item['symbol']
    row = q.rows[sid]
    if (root != auto_plan.folder(q.view) or auto.read(root/'plan.json') != plan
            or auto.read(root/'run.json') != q.state or auto.read(root/'baseline.json') != q.base
            or q.state['baseline'] != digest(q.base) or q.base['plan'] != digest(plan)
            or auto.latest(root, q.base, q.state) != q.rows or auto_schedule.INTERRUPTED.intersection(q.state)
            or not _eligible(q, item, row) or proposal.key in q.state.get('type_trials', {})
            or any((root/name).resolve() != root/name for name in ('current', 'plan.json', 'baseline.json', 'run.json'))
            or build.dependency_hashes(root/'current', row['dependencies']) != row['dependencies']):
        raise ReconError('changed expression trial checkpoint')
    unit = auto.Candidate(q.view, plan, item, row)
    body = unit.body()
    source = (root/'current'/unit.source).read_bytes()
    transfer = auto_transform.transfer(library, item, source, body)
    if (unit.inputs != q.state['files'] or unit.identity['judge'] != plan['profile']['judge_sha256']
            or proposal not in _records(q.view, plan, q.state, item, row, body, transfer=transfer)):
        raise ReconError('changed expression trial inputs')
    # Replace inside the exact marker pair, retaining surrounding indentation and newlines.
    slot = plan['description']['units'][item['unit']]['bodies'][sid]
    prefix, start, rest = source.partition(('/* recon:'+slot+' */').encode())
    inside, end, suffix = rest.partition(('/* end:'+slot+' */').encode())
    if not start or not end or inside.strip() != body:
        raise ReconError('expression trial changed source markers')
    updated = prefix+start+inside.replace(body, proposal.rewrite.body)+end+suffix
    if updated.count(b'\n') != source.count(b'\n'):
        raise ReconError('expression trial changed source line count')
    trial = auto_repair._check_edits(q.view, plan, image, q.state, q.rows, proposal.key, item,
                                     proposal.request(), unit, {unit.source: updated}, analysis=analysis)
    if trial['status'] != 'accepted':
        unit.check_inputs()
        if auto.read(root/'run.json') != q.state:
            raise ReconError('changed expression trial history')
        q.state.setdefault('type_trials', {})[proposal.key] = trial
        atomic_json(root/'run.json', q.state)
    return dict(unit=item['unit'], **trial)


def _wave(pending, width):
    """One writer per queue, file and function."""
    wave, later = [], []
    roots, owners, symbols = set(), set(), set()
    for entry in pending:
        q = entry[2]
        if (len(wave) == width or q.root in roots or owners.intersection(q.plan['units'])
                or symbols.intersection(q.rows)):
            later.append(entry)
        else:
            roots.add(q.root)
            owners.update(q.plan['units'])
            symbols.update(q.rows)
            wave.append(entry)
    return wave, later


def run(queues, image, limit):
    """The ordinary owner matcher and fresh replay remain the only acceptance path."""
    if (not queues or image is None or limit <= 0 or any(
            not isinstance(q, auto_schedule.Queue) or q.interrupted or q.replay
            or q.plan['profile'].get('program') != auto_plan.PROGRAM or q.policy.scope is None
            or getattr(q.view, 'publication_pilot', False) or auto.paused(q.view) for q in queues)):
        return []
    library, offers = candidates(queues)
    if not offers and not library.examples:
        return []
    q = queues[0]
    profile = q.plan['profile']
    if (any(other.plan['profile'] != profile for other in queues)
            or _sha(image.data) != profile['program_sha256'] or build.judge_hash() != profile['judge_sha256']):
        raise ReconError('changed expression trial original or matcher')
    auto_transform.persist(q, library)
    width = max(1, min(4, limit, getattr(q.view, 'compile_workers', 1)))
    local = threading.local()

    def compare(entry):
        _, proposal, queue = entry
        if not hasattr(local, 'analysis'):
            local.analysis = Measurement(image)
        return _check(queue, image, proposal, local.analysis, library)

    pending, trials = offers[:limit], []
    with ThreadPoolExecutor(max_workers=width) as pool:
        while pending:
            batch, pending = _wave(pending, width)
            if any(auto.paused(q.view) for _, _, q in batch):
                break
            # An error drains the already started comparisons and prevents a new wave.
            results = list(pool.map(compare, batch)) if width > 1 else list(map(compare, batch))
            for (_, _, q), trial in zip(batch, results):
                q.refresh()
                trials.append(trial)
                log('Expression', trial['symbol'], trial['type'], trial['status'], trial.get('percentage'), flush=True)
            if any(t['status'] == 'accepted' for t in results):
                break
    return trials


def seed(unit, state):
    """Recreate a stronger permutation from current inputs before requesting another attempt."""
    history = state.get('type_trials', {})
    if not history or hasattr(unit, 'prior_body') or getattr(unit, 'program', None) != auto_plan.PROGRAM:
        return
    try:
        if not any(t.get('kind') == KIND and t.get('symbol') == unit.item['symbol'] for t in history.values()):
            return
        best = unit.before['percentage']
        for proposal in _records(unit.config, unit.plan, state, unit.item, unit.before, unit.body()):
            trial = history.get(proposal.key, {})
            if (trial.get('kind') == KIND and trial.get('preserved') and trial.get('state') == 'different'
                    and trial.get('candidate') == proposal.candidate and trial.get('seed') == proposal.seed
                    and trial['percentage'] > max(best, proposal.start)):
                best = trial['percentage']
                unit.prior_body = (dict(prior=proposal.key, sha256=proposal.candidate), proposal.rewrite.body)
    except auto_class_examples._ERRORS:
        return
