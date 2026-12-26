"""One scheduling opportunity for a measured repair of an unfinished owner."""
from collections import Counter
import re

from . import auto, auto_partial, auto_plan, auto_schedule, auto_weak, headers
from .config import ReconError
from .util import digest


def _available(owner):
    state = owner.state
    batch = state.get('batch')
    return (not auto_schedule.INTERRUPTED.intersection(state)
            and (not batch or batch['phase'] in state.get('checked', ())) and not auto.paused(owner.view))


def _gain(owner, covered, remaining):
    """Compare the two checkpoints of a single accepted edit. Never infer a production verdict."""
    key, plan, state, rows = owner.key, owner.plan, owner.state, owner.rows
    if (not state.get('type_trials') or not 0 < owner.exact < len(rows)
            or plan['units'].keys() != {key} or plan.get('pilot') or plan.get('experiments')
            or plan.get('destructor_family') or auto_schedule.compiler_only(plan)
            or not _available(owner)):
        return
    trials = [t for t in state['type_trials'].values()
              if t.get('status') == 'accepted' and t.get('snapshot') == state['snapshot']]
    if len(trials) != 1:
        return
    trial, = trials
    old, plan_id = trial.get('before_snapshot'), digest(plan)
    if (trial['owners'] != [key] or not isinstance(old, str) or not re.fullmatch('[0-9a-f]{64}', old)
            or trial.get('measured') != digest(rows)
            or state['snapshot'] != digest(dict(plan=plan_id, results=rows))):
        return
    previous = auto.read(headers._path(auto_plan.folder(owner.view), 'checks/'+old+'.json'))
    prior = previous['results']
    if digest(previous) != old or previous['plan'] != plan_id or prior.keys() != rows.keys():
        return
    sid = trial['symbol']
    target, before = rows[sid], prior[sid]
    facts = Counter(target['facts'])
    exact = {s for s, row in rows.items() if row['state'] == 'exact'}
    earlier = {s for s, row in prior.items() if row['state'] == 'exact'}
    if (sid not in exact or not earlier <= exact or not (covered & rows.keys()) <= exact
            or target['source_sha256'] != state['files'][owner.path]
            or facts[f"unit {key} {plan['profile']['program_sha256']}"] != 1
            or any(row[k] != target[k] for row in rows.values()
                   for k in ('object_sha256', 'source_sha256', 'facts', 'dependencies'))
            or any(facts['checks function '+s] != 1 or facts['binding '+s] != 1 for s in exact)):
        return
    added = auto_weak._bytes(owner, earlier, covered)
    available = auto_weak._bytes(owner, {}, covered)
    if not available:
        return
    if not added:
        members = set(trial.get('members', ()))
        if (not members or not members <= set(auto_partial.bound(facts, None))
                or not members - set(auto_partial.bound(before['facts'], None))):
            return
    # Prefer closing the last known binding, then new ordinary matches.
    # A member repair can make the earlier measured bodies usable together.
    work = auto_schedule.completion(rows.values(), hint=state.get('unit_counts', {}).get(key))
    gaps = work['unit_gaps']
    return (remaining == 0, bool(added), gaps is not None,
            (added or available) / (1 + work['remaining'] + (gaps or 0)))


def reserve(ready, desc, units, remaining):
    """Change only the last ordinary slot. The subsequent provider grouping still wins."""
    if units < 2 or len(ready) <= units:
        return ready
    last = ready[units-1][0]
    if remaining[last.key] == 0 or any(r.get('unit_state') == 'complete' for r in getattr(last, 'rows', {}).values()):
        return ready
    covered = {sid for entry in desc['units'].values() for sid in entry.get('bodies', {})
               if sid not in entry.get('partial', {})}
    winner = best = None
    for i, (owner, _) in enumerate(ready):
        # A known missing provider still prevents partial admission.
        if remaining[owner.key]:
            continue
        try:
            score = _gain(owner, covered, remaining[owner.key])
        except (OSError, ValueError, LookupError, TypeError, AttributeError, RecursionError, ReconError):
            # Old repair history is optional. Do not lose ordinary work to a stale hint.
            continue
        if score:
            if i < units:
                return ready
            if best is None or score > best:
                winner, best = i, score
    if winner is None:
        return ready
    return ready[:units-1] + [ready[winner]] + ready[units-1:winner] + ready[winner+1:]


def _cost(owner):
    """Only compare gaps measured on the very object in the current queue."""
    hint = owner.state.get('unit_counts', {}).get(owner.key)
    work = auto_schedule.completion(owner.rows.values(), hint=hint)
    if work['unit_gaps'] is not None:
        return hint['counts']['missing'], work['remaining'] + work['unit_gaps']


def balance(ready, desc, units, remaining, requested, reserved):
    """Offer spare completion trials to new files with strictly less outstanding work."""
    records = desc['units']
    # With no unresolved markers, only a complete unit can improve this
    # installation. Keep one ordinary completion chance and any suppliers.
    costly = [i for i, (o, _) in enumerate(ready[:units])
              if records.get(o.key, {}).get('partial') == {} and o.key != reserved
              and not requested.get(o.key) and remaining[o.key] is None
              and not auto_schedule.compiler_only(o.plan) and o.exact == len(o.rows)
              and all(r.get('unit_state') == 'incomplete' for r in o.rows.values()) and _available(o)]
    if not costly:
        return ready
    fresh = {}
    for i, (owner, _) in enumerate(ready[units:], units):
        if (owner.key in records or not owner.exact or remaining[owner.key]
                or auto_schedule.compiler_only(owner.plan) or owner.plan.get('destructor_family')
                or not (cost := _cost(owner))):
            continue
        if any(r['state'] == 'exact' and r.get('facts', ()).count('binding '+sid) == 1
               and r['facts'].count('checks function '+sid) == 1 for sid, r in owner.rows.items()):
            fresh[i] = cost
    ranked = ready.copy()
    for i in costly:
        cost = _cost(ready[i][0])
        if not cost:
            continue
        missing, total = cost
        j = next((j for j, (n, gaps) in fresh.items()
                  if n < missing and gaps < total and _available(ready[j][0])), None)
        if j is not None:
            ranked[i], ranked[j] = ranked[j], ranked[i]
            del fresh[j]
    return ranked
