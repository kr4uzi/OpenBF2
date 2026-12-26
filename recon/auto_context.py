"""Recheck position-dependent functions behind real saved predecessor definitions."""
from hashlib import sha256

from . import (auto, auto_emission, auto_plan, auto_predecessors, auto_repair, auto_saved,
               auto_source_quality, emission)
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest


def _anchors(data):
    return [(line, text) for line, text in enumerate(data.splitlines())
            if emission._DIAGNOSTIC.search(text.decode())]


def _offers(q, key, positions, demand):
    items = [i for i in q.plan['pilot']+q.plan['remainder'] if i['unit'] == key]
    order = sorted((i for i in items if i['symbol'] in demand),
                   key=lambda i: (-demand[i['symbol']], -q.rows[i['symbol']]['percentage'], -i['address']))
    history = q.state.get('type_trials', {})
    groups = {}
    for item in order:
        sid = item['symbol']
        targets = [i for i in items if i['symbol'] in positions and
                   item['address']+item['size'] <= i['address']]
        if not targets or q.state.get('finished', {}).get(sid, {}).get('header_request'):
            continue
        names = [i['symbol'] for i in targets]
        for saved in auto_saved.candidates(q.view, q.plan, q.state, item):
            if (saved.report.get('state') != 'different' or saved.percentage <= q.rows[sid]['percentage']
                    or saved.missing or sha256(saved.body).hexdigest() != saved.evidence.get('candidate')):
                continue
            candidate = saved.evidence['candidate']
            stamp = digest(['predecessor-v1', q.plan['profile'], q.plan['description'], sid,
                            q.rows[sid]['dependencies'], q.rows[sid]['source_sha256'], candidate, names])
            if stamp in history:
                # This verdict requires a gain on the edited slot and no
                # percentage loss on the dependents. It only guides selection.
                prior = history[stamp]
                if (prior.get('kind') == 'predecessor' and prior.get('status') == 'rejected'
                        and prior.get('reason') == auto_repair.NO_DEPENDENT_GAIN and prior.get('measured')
                        and prior.get('owners') == [key] and prior.get('targets') == names
                        and prior.get('predecessor') == sid and prior.get('candidate') == candidate):
                    _, group = groups.setdefault(tuple(names), (targets, {}))
                    group.setdefault(sid, (stamp, item, saved))
            elif (stamp not in q.state.get('context_skips', {})
                  and not auto_repair.replay_miss(q, item, saved, 'saved-body')):
                yield stamp, targets, [(item, saved)]

    # One file proposal per common set of dependents. Take only the strongest
    # checked body per slot and never enumerate subsets or permutations.
    for targets, group in groups.values():
        if len(group) < 2:
            continue
        stamp = digest(['predecessor-group-v1', sorted(s for s, _, _ in group.values())])
        if stamp not in history and stamp not in q.state.get('context_skips', {}):
            yield stamp, targets, [(item, saved) for _, item, saved in group.values()]


def _together(text, edits, targets):
    """Splice disjoint definitions from individually checked Candidate.body outputs."""
    cursor, chunks, seen = 0, [], set()
    wanted = edits.keys() | set(targets)
    for part in emission.read(text):
        sid = part.slot
        if sid not in wanted:
            continue
        if part.kind != 'function' or sid in seen:
            raise emission.Unclear('ambiguous predecessor group')
        seen.add(sid)
        if sid in targets:
            if not edits.keys() <= seen:
                raise emission.Unclear('a predecessor follows its target in source')
            continue
        changed = edits[sid].decode()
        end = part.end + len(changed) - len(text)
        if end <= part.start or changed[:part.start] != text[:part.start] or changed[end:] != text[part.end:]:
            raise emission.Unclear('edit outside predecessor definition')
        chunks.extend((text[cursor:part.start], changed[part.start:end]))
        cursor = part.end
    if seen != wanted:
        raise emission.Unclear('unmarked predecessor or target')
    chunks.append(text[cursor:])
    return ''.join(chunks).encode()


def _attempt(q, image, key, demand):
    positions = auto_emission.positions(q)
    if not positions or not (file := auto_emission._file(q, key)):
        return
    path, text, _ = file
    unit = None
    for stamp, targets, group in _offers(q, key, positions, demand):
        if auto.paused(q.view):
            return
        names = [i['symbol'] for i in targets]
        candidates = {item['symbol']: saved.evidence['candidate'] for item, saved in group}
        edits = {}
        reason = None
        auto_emission._unchanged(q)
        try:
            for item, saved in group:
                if edits and auto.paused(q.view):
                    return
                sid = item['symbol']
                if unit is None or unit.item != item:
                    unit = auto.Candidate(q.view, q.plan, item, q.rows[sid])
                if (unit.source != path or unit.inputs != q.state['files']
                        or unit.identity['judge'] != q.plan['profile']['judge_sha256']):
                    raise ReconError('changed predecessor identity')
                if unit.body() == saved.body.strip():
                    raise emission.Unclear('unchanged predecessor')
                edits[sid] = unit.body(saved.body)
            if len(group) == 1:
                data, = edits.values()
            else:
                data = _together(text, edits, names)
            auto_source_quality.marked(data)
            if _anchors(data) != _anchors(text.encode()):
                reason = 'diagnostic lines would change'
        except (auto_source_quality.Rejected, emission.Unclear, UnicodeError) as error:
            reason = str(error)[:160]
        if reason:
            auto_emission._unchanged(q)
            q.state.setdefault('context_skips', {})[stamp] = dict(
                symbol=sid, reason=reason, snapshot=q.state['snapshot'])
            atomic_json(q.root/'run.json', q.state)
            continue
        # All edits come from checked comparison receipts, never from probes.
        if auto.paused(q.view):
            return
        if len(group) == 1:
            (sid, candidate), = candidates.items()
            proposal = dict(kind='predecessor', type='saved definition', changes={},
                            predecessor=sid, candidate=candidate, targets=names)
        else:
            proposal = dict(kind='predecessor-group', type='saved definitions', changes={}, targets=names,
                            predecessors=candidates)
        trial = auto_repair._check_edits(q.view, q.plan, image, q.state, q.rows, stamp, targets[0],
                                         proposal, unit, {path: data})
        if trial['status'] != 'accepted':
            auto_emission._unchanged(q)
            q.state.setdefault('type_trials', {})[stamp] = trial
            atomic_json(q.root/'run.json', q.state)
        q.refresh()
        log('Predecessor', key, ','.join(edits), 'for', ','.join(proposal['targets']),
            trial['status'], trial.get('reason', ''), flush=True)
        return dict(unit=key, **trial)


def run(queues, image, budget):
    """Use at most half the ordinary file-repair allowance. One change per owner."""
    if not budget.repairs or image is None or any(q.interrupted or q.replay for q in queues):
        return []
    work = []
    for q in queues:
        if (not q.state.get('positions') or not auto_emission.enabled(q.view, 'repair')
                or not auto_emission._idle(q)):
            continue
        demand = auto_predecessors.demand(q)
        for key in q.plan['units']:
            priority = max((demand[i['symbol']] for i in q.plan['pilot']+q.plan['remainder']
                            if i['unit'] == key and i['symbol'] in demand), default=0)
            if priority:
                work.append((priority, key, q, demand))
    limit = budget.repairs//2
    trials = []
    for _, key, q, demand in sorted(work, key=lambda a: (-a[0], a[1])):
        if len(trials) >= limit or auto.paused(q.view):
            break
        if trial := _attempt(q, image, key, demand):
            trials.append(trial)
            budget.repairs -= 1
    return trials
