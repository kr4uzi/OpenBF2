"""Explore fresh Linux file admissions after quiet passes. Never create a worker offer."""
from collections import Counter
import secrets

from .util import digest


THRESHOLD = 2
ARMS = ('random', 'ranked')


def start(config, last=None):
    seed = getattr(config, 'data', {}).get('run', {}).get('random_seed')
    history = dict(seed=seed if seed is not None else secrets.randbits(63), quiet=0, files={})
    # A supervisor predating exploration may already have reached the end
    # of its ledger. Reuse its last complete comparison on an explicit resume.
    if last and last.get('study') == 'validated' and last.get('production') == 'current':
        finish(history, last)
    return history


def finish(history, report):
    """Worker dispatch or an accepted production change ends a scheduling stall."""
    progress = report['dispatched'] or report['accepted'] or report['production'] == 'published'
    history['quiet'] = 0 if progress else history['quiet'] + 1
    ledger = report.get('ledger') or {}
    history['exhausted'] = bool(not progress and report.get('study') == 'validated'
                                and report.get('production') == 'current' and not report.get('selected')
                                and ledger.get('ready') == ledger.get('admissions') == 0)


def select(config, policy, order, drafts, units):
    """Reorder fresh slots only, leaving recovery, pauses and provider demand in place."""
    from . import auto, auto_discover, auto_plan
    history = getattr(config, 'file_exploration', None)
    if (not history or history['quiet'] < THRESHOLD and not history.get('exhausted')
            or not order or policy.owners is not None
            or policy.scope is None or getattr(config, 'publication_pilot', True)):
        return {}
    seen = history['files']
    used = {value['source'].casefold() for value in seen.values()}
    sources = {k: drafts[k][0]['units'][k] for k in order}
    counts = Counter(path.casefold() for path in sources.values())
    slots, fresh = [], []
    for pos, key in enumerate(order):
        plan = drafts[key][0]
        source = sources[key]
        path = source.casefold()
        if (key in seen or path in used or counts[path] != 1 or key in auto_discover.RESERVED
                or key in policy.mapped or key in policy.partial or key in policy.providers
                or key in policy.scope and policy.scope[key] != source
                or plan.get('experiments') or plan.get('console_family') or plan.get('pilot')
                or not plan.get('remainder') or plan['units'].keys() != {key} or plan['profile'] != policy.profile):
            continue
        view = auto_discover.owner_view(config, key, plan)
        root = auto_plan.folder(view)
        if auto.paused(view):
            return {}
        if any((root/name).exists() for name in ('baseline', 'plan.json', 'run.json', 'blocked.json')):
            continue
        slots.append(pos)
        fresh.append(key)
    # One stable random permutation per run. Each selected file is removed
    # before the next draw, including when a one-file pass must resume.
    by_draw = sorted(fresh, key=lambda k: digest([history['seed'], 'admission', sources[k]]))
    picks = {}
    for position in slots:
        if position >= units:
            break
        arm = ARMS[(len(seen)+len(picks)) % len(ARMS)]
        key = by_draw[0] if arm == 'random' else fresh[0]
        picks[key] = dict(arm=arm, source=sources[key], ranked_first=fresh[0], population=len(fresh),
                          number=config.attribution_pass)
        fresh.remove(key)
        by_draw.remove(key)
        order[position] = key
    for position, key in zip(slots[len(picks):], fresh, strict=True):
        order[position] = key
    return picks


def record(config, key, assignment, plan, rows):
    """Save only measured baseline results, separately from any later repairs."""
    if not assignment:
        return
    history = config.file_exploration
    exact = [i for i in plan['remainder'] if rows and rows[i['symbol']]['state'] == 'exact']
    history['files'][key] = dict(assignment, plan=digest(plan), compiled=rows is not None,
                                 exact_functions=len(exact), exact_bytes=sum(i['size'] for i in exact))
    config.save_file_exploration()


def summary(history):
    result = dict(quiet=history['quiet'], seed=history['seed'], scope='private',
                  exhausted=history.get('exhausted', False))
    for arm in ARMS:
        rows = [r for r in history['files'].values() if r['arm'] == arm]
        size = sum(r['exact_bytes'] for r in rows)
        result[arm] = dict(files=len(rows), compiled=sum(r['compiled'] for r in rows),
                           exact_functions=sum(r['exact_functions'] for r in rows), exact_bytes=size,
                           bytes_per_file=round(size/len(rows), 2) if rows else None)
    return result


def production(history, events):
    """Intersect delivered symbol ranges with newly verified bytes. Abstain on gaps or aliases."""
    from . import calibration
    if not events or any(e['new_intervals'] is None or e['new_symbols'] is None for e in events):
        return
    measured = {arm: [] for arm in ARMS}
    for event in events:
        for sid in event['new_symbols']:
            row = event['symbols'][sid]
            sample = history['files'].get(row['unit'])
            if not sample or sample['number'] > event['pass']:
                continue
            start, end = row['address'], row['address']+row['size']
            for lo, hi in event['new_intervals']:
                a, b = max(lo, start), min(hi, end)
                if a < b:
                    measured[sample['arm']].append((a, b-a))
    totals = {arm: calibration.unique_bytes(ranges) for arm, ranges in measured.items()}
    if sum(totals.values()) != calibration.unique_bytes([pair for ranges in measured.values() for pair in ranges]):
        return
    return totals
