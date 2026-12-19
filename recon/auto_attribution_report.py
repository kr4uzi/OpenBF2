"""Aggregate independent production gains and worker costs without attributing hints as causes."""
from collections import Counter, defaultdict
import math


def _divide(a, b):
    return round(a/b, 6) if a is not None and b else None


def _cost(requests):
    paid = [r for r in requests if r['http']]
    pending = sum(r['status'] == 'running' for r in paid)
    known = [r['cost_usd'] for r in paid if r['status'] != 'running' and r['cost_usd'] is not None]
    unknown = len(paid)-pending-len(known)
    total = math.fsum(known)
    return dict(requests=len(paid), known_cost_usd=total, unknown_cost_requests=unknown,
                pending_requests=pending, cost_usd=None if pending or unknown else total)


def _credits(events):
    """Split at every symbol boundary. Credit overlapping bytes only once and never guess a winner."""
    methods, claims = defaultdict(Counter), defaultdict(Counter)
    count = size = 0
    complete = bool(events)
    previous = None
    for event in events:
        baseline = event['baseline']
        if baseline is None or previous and previous['inputs'] != baseline['inputs']:
            complete = False
        previous = event
        if baseline is None:
            continue
        rows = {r['symbol']: r for r in event['origins']}
        added = set(event['new_symbols'])
        for sid in added:
            row = rows[sid]
            methods[row['method']]['functions'] += 1
            if len(row['claims']) == 1:
                claims[row['claims'][0]]['functions'] += 1
        count += len(added)
        # Exact byte intervals already incorporate the judge's alias and library rules.
        for lo, hi in event['new_intervals']:
            overlaps = [(r['address'], r['address']+r['size'], r) for r in rows.values()
                        if r['address'] < hi and lo < r['address']+r['size']]
            edges = sorted({lo, hi, *(x for a, b, _ in overlaps for x in (a, b) if lo < x < hi)})
            for start, end in zip(edges, edges[1:]):
                owners = [r for a, b, r in overlaps if a <= start < b]
                kinds = {r['method'] for r in owners}
                method = next(iter(kinds)) if len(kinds) == 1 else 'unclassified'
                methods[method]['bytes'] += end-start
                ids = {tuple(r['claims']) if r['symbol'] in added else () for r in owners}
                if len(ids) == 1:
                    key = next(iter(ids))
                    if len(key) == 1:
                        claims[key[0]]['bytes'] += end-start
                size += end-start
        if (len(rows)-baseline['functions'] != len(added)
                or sum(b-a for a, b in event['intervals'])-baseline['bytes'] != event['new_bytes']
                or sum(b-a for a, b in event['new_intervals']) != event['new_bytes']):
            complete = False
    if not complete:
        return None, None, {}, {}
    return count, size, dict(methods), dict(claims)


def _first(row):
    return next((r.get('prompt') or {} for r in row['requests'] if r['http']), {})


def _winner(row):
    if row['method'] == 'worker':
        return next((r for r in row['requests'] if r.get('winner')), None)


def _band(value, cutoffs):
    if value is None:
        return 'unknown'
    for limit, name in cutoffs:
        if value <= limit:
            return name
    return 'high'


def _complexity(row):
    prompt = _first(row)
    return (_band(row['size'], [(64, 'short'), (256, 'medium')]),
            _band(prompt.get('open_dependencies'), [(0, 'none'), (7, 'low')]),
            _band(prompt.get('indirect'), [(0, 'none')]))


def _evidence(row):
    flags = _first(row).get('evidence') or row['requests'][0].get('packet_evidence')
    if not isinstance(flags, dict):
        return 'unknown'
    return '+'.join(sorted(k for k, v in flags.items() if v)) or 'none'


def _metrics(group, matched, credits, measured, start):
    """Each entry is one claim with the requests belonging to this group."""
    calls = [r for _, batch in group for r in batch]
    costs = _cost(calls)
    winners = [row for row, batch in group if (winner := _winner(row)) and winner in batch]
    finished = sum(row['status'] != 'pending' for row, batch in group)
    paid = costs['cost_usd']
    tracked = [r for r in winners if start is not None and (r['requests'][0]['started'] or 0) >= start]
    period = _cost([r for r in calls if start is not None and (r['started'] or 0) >= start])
    size = sum(credits.get(r['claim'], {}).get('bytes', 0) for r in tracked) if measured else None
    functions = sum(credits.get(r['claim'], {}).get('functions', 0) for r in tracked) if measured else None
    return dict(claims=len(group), finished=finished, worker_exact=len(winners),
                first_request_exact=sum(r['requests'][0].get('winner', False) for r in winners),
                exact_rate=_divide(len(winners), finished), current_mapped=sum(r['claim'] in matched for r in winners),
                attempts=sum(r['attempt'] is not None for r in calls),
                tokens=sum(r['tokens'] or 0 for r in calls),
                worker_seconds=round(math.fsum(r['seconds'] or 0 for r in calls), 3),
                window_cost_usd=period['cost_usd'], new_verified_bytes=size, new_verified_functions=functions,
                new_bytes_per_usd=_divide(size, period['cost_usd']),
                new_functions_per_usd=_divide(functions, period['cost_usd']),
                usd_per_worker_exact=_divide(paid, len(winners)), **costs)


def _cohort(row):
    p = _first(row)
    if not p:
        return ('unversioned', None, None, 'unversioned')
    return (p['experiment'], p['template_sha256'], p['percent'], p['arm'])


def _arms(workers, metrics):
    """A claim includes all escalations. Compare only common pre-treatment strata."""
    groups = defaultdict(list)
    strata = defaultdict(lambda: defaultdict(list))
    for row in workers:
        calls = row['requests']
        if not calls:
            continue
        key = _cohort(row)
        groups[key].append((row, calls))
        if key[-1] in ('control', 'treatment') and row['status'] != 'pending' and not row['retry']:
            entry = calls[0]
            bucket = (entry['model'], _first(row).get('effort'), entry['tier'],
                      *_complexity(row), _evidence(row), row['baseline'] is not None and row['baseline'] >= 80)
            strata[key[:-1], bucket][key[-1]].append(row)
    arms = [dict(experiment=k[0], template_sha256=k[1], percent=k[2], arm=k[3],
                 **metrics(v)) for k, v in sorted(groups.items(), key=str)]
    # Weight by the smaller arm in each comparable cell. A one-sided cell
    # supplies no evidence about the effect of changing the prompt.
    paired = defaultdict(Counter)
    for (experiment, _), cells in strata.items():
        control, treatment = cells['control'], cells['treatment']
        weight = min(len(control), len(treatment))
        if not weight:
            continue
        pairs = paired[experiment]
        pairs['weight'] += weight
        pairs['strata'] += 1
        for arm, rows in cells.items():
            pairs[arm] += weight*sum(bool(_winner(r)) for r in rows)/len(rows)
    comparisons = [dict(experiment=k[0], template_sha256=k[1], percent=k[2],
                        matched_per_arm=v['weight'], common_strata=v['strata'],
                        exact_rate_difference=_divide(v['treatment']-v['control'], v['weight']))
                   for k, v in paired.items()]
    return arms, comparisons


def summarize(state, workers, events, current, reviews, symbols, compact, until, *, unchanged=False):
    tracking = state.get('attribution', {})
    start = tracking.get('started')
    unresolved = len(state.get('claims', {}))-len(workers)
    count, size, methods, credits = _credits(events)
    if unchanged:
        count = size = 0
    elif events and tracking.get('baseline'):
        initial = tracking['baseline']
        first = events[0]['baseline'] or {}
        if (any(initial[k] != first.get(k) for k in ('inputs', 'functions', 'bytes'))
                or events[0]['program_sha256'] != initial['program_sha256']):
            count, size, methods, credits = None, None, {}, {}
    measured = size is not None
    matched = {r['claims'][0] for r in current if r['method'] == 'worker' and len(r['claims']) == 1}
    calls = [req for row in workers for req in row['requests']
             if start is not None and (req['started'] or 0) >= start]
    cost = _cost(calls+reviews)
    hours = max(0, until-start)/3600 if start is not None else None
    paid = cost['cost_usd'] if not unresolved else None
    window = dict(started=start, publications=len(events), new_exact_functions=count, new_exact_bytes=size,
                  wall_hours=round(hours, 4) if hours is not None else None,
                  new_bytes_per_usd=_divide(size, paid), new_functions_per_usd=_divide(count, paid),
                  new_bytes_per_hour=_divide(size, hours), new_functions_per_hour=_divide(count, hours),
                  class_reviews=_cost(reviews), **cost)
    def metrics(group):
        return _metrics(group, matched, credits, measured, start)

    arms, comparisons = _arms(workers, metrics)
    result = dict(status='incomplete' if unresolved else 'ok', unresolved_claims=unresolved, window=window,
                  by_origin=methods, current_worker_bodies=len(matched),
                  experiment=[a for a in arms if a['arm'] in ('control', 'treatment')],
                  comparisons=comparisons)
    if compact:
        return result
    if symbols:
        selected = set(symbols)
        return dict(claims=[r for r in workers if r['symbol'] in selected],
                    mapped=[r for r in current if r['symbol'] in selected],
                    publications=[dict(commit=e['commit'], timestamp=e['timestamp'],
                                       added=None if e['new_symbols'] is None else r['symbol'] in e['new_symbols'],
                                       **r) for e in events for r in e['origins'] if r['symbol'] in selected])
    models, evidence, complexity = defaultdict(list), defaultdict(list), defaultdict(list)
    for row in workers:
        batches = defaultdict(list)
        for req in row['requests']:
            effort = (req.get('prompt') or {}).get('effort', req.get('effort'))
            batches[req['model'], effort, req['tier']].append(req)
        for key, batch in batches.items():
            models[key].append((row, batch))
        if row['requests']:
            evidence[_evidence(row)].append((row, row['requests']))
            complexity[_complexity(row)].append((row, row['requests']))
    result.update(current_mapped_by_origin=Counter(r['method'] for r in current),
                  prompts=arms,
                  models=[dict(model=k[0], effort=k[1], tier=k[2], **metrics(v))
                          for k, v in sorted(models.items(), key=str)],
                  evidence={k: metrics(v) for k, v in evidence.items()},
                  complexity=[dict(size=k[0], dependencies=k[1], indirect=k[2],
                                   **metrics(v)) for k, v in sorted(complexity.items())])
    return result
