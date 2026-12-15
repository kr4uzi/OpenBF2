"""Constrain fresh supervisor work until the first verified source publication."""
from collections import defaultdict
import re

from . import auto_schedule
from .config import ReconError


BUDGET = 25
STOP = 'publication pilot incomplete: no verified source published, general workers remain disabled'


def start(previous):
    """Changing the run options cannot replenish an unfinished pilot."""
    if previous and previous.get('status') == 'waiting':
        limit, used = previous.get('limit'), previous.get('used')
        if (type(limit) is not int or limit not in (3, BUDGET)
                or type(used) is not int or not 0 <= used <= limit):
            raise ReconError('invalid publication pilot checkpoint')
        # Migrate a three-job checkpoint once, retaining every reservation.
        return dict(previous, limit=BUDGET)
    return dict(status='waiting', limit=BUDGET, used=0)


def choose(ready, budget=BUDGET, *, mapped=(), providers=None):
    """Prefer an independently publishable body, then a fully actionable file."""
    if budget <= 0:
        return None
    groups = defaultdict(list)
    for row in ready:
        groups[row['unit']].append(row)
    candidates = []
    for key, rows in groups.items():
        # The ready list already excludes held retries, compiler failures and
        # covered symbols. Counting distinct offers leaves their gaps visible.
        count = len({row['symbol'] for row in rows})
        best = min(rows, key=auto_schedule.rank)
        if key in mapped:
            priority = 0
        elif count <= budget and all(row.get('remaining') == count and not row.get('unverified')
                                     for row in rows):
            priority = 1
        elif (providers and providers.get(key) and best.get('needed_by') == providers[key]
              and not best.get('parked_siblings')):
            # A current provider request may justify a job even when this
            # file alone would not fit. Never spend on an unrelated sibling.
            priority = 2
        else:
            continue
        candidates.append((priority, auto_schedule.gap_rank(best), auto_schedule.rank(best), key))
    return min(candidates)[-1] if candidates else None


def restrict(queues, policy, budget=BUDGET):
    """One owner at a time, favoring work that can unblock a whole file."""
    owner = choose((row for q in queues for row in q.ready), budget,
                   mapped=policy.mapped, providers=policy.providers)
    policy.owners = {owner} if owner else set()
    for queue in queues:
        queue.refresh()
    return owner


def accepted(config, result):
    """Only the production path can attest to a completed pilot."""
    delivery = result.get('publication', {})
    if delivery.get('status') == 'blocked' or result.get('dashboard', {}).get('status') == 'blocked':
        return None
    if getattr(config, 'local', {}).get('publication'):
        commit = delivery.get('commit')
        sources = delivery.get('sources') or []
        if (delivery.get('status') == 'pushed' and isinstance(commit, str)
                and re.fullmatch(r'[0-9a-f]{40}(?:[0-9a-f]{24})?', commit)
                and any(p.startswith('src/') for p in sources)):
            return dict(commit=commit, sources=sources)
        return None
    # Local-only installations must pass the dashboard rebuild as well.
    production = result.get('production', {})
    units = production.get('accepted') or list(production.get('units', {}))
    bodies = sum(q.get('published', 0) for q in production.get('queues', {}).values())
    if (result.get('dashboard', {}).get('status') in ('refreshed', 'recovered')
            and (bodies or units and production.get('status') in ('published', 'partial'))):
        return dict(units=units, bodies=bodies)
    return None
