"""Constrain fresh supervisor work until the first verified source publication."""
import re

from . import auto_schedule
from .config import ReconError


BUDGET = 3
STOP = 'publication pilot incomplete: no verified source published, general workers remain disabled'


def start(previous):
    """Changing the run options cannot replenish an unfinished pilot."""
    if previous and previous.get('status') == 'waiting':
        if (type(previous.get('used')) is not int or not 0 <= previous['used'] <= BUDGET
                or previous.get('limit') != BUDGET):
            raise ReconError('invalid publication pilot checkpoint')
        return previous.copy()
    return dict(status='waiting', limit=BUDGET, used=0)


def choose(ready, budget=BUDGET):
    """Select the best eligible file from measured work only."""
    if budget <= 0:
        return None
    candidates = [row for row in ready if row.get('needed_by') or row.get('remaining', BUDGET+1) <= budget]
    choice = min(candidates, key=auto_schedule.rank, default=None)
    return choice['unit'] if choice else None


def restrict(queues, policy, budget=BUDGET):
    """One owner at a time, favoring work that can unblock a whole file."""
    owner = choose((row for q in queues for row in q.ready), budget)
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
