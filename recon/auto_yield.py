"""Estimate verified source yield for scheduling. Never a source of match credit."""
from collections import defaultdict
from dataclasses import dataclass
import math

from .config import ReconError


def _number(value):
    return type(value) in (float, int) and math.isfinite(value) and value >= 0


def _bucket(size, retry, baseline):
    return (size > 64, size > 256, bool(retry), baseline >= 50, baseline >= 90)


@dataclass
class Sample:
    claims: int = 0
    verified: int = 0
    bytes: int = 0
    seconds: float = 0
    usd: float = 0

    def add(self, size, seconds, usd, verified):
        self.claims += 1
        self.bytes += size
        self.verified += size if verified else 0
        self.seconds += seconds
        self.usd += usd


class History:
    """Shrink sparse estimates toward the whole run, preserving exploration."""

    def __init__(self):
        self.total = Sample()
        self.groups = defaultdict(Sample)

    def estimate(self, size, retry, baseline):
        group = self.groups.get(_bucket(size, retry, baseline), Sample())
        total = self.total
        prior = 6 / total.claims
        probability = (group.verified + prior*total.verified)/(group.bytes + prior*total.bytes)
        expected = size*probability
        per_second = expected*(group.claims+6)/(group.seconds + prior*total.seconds)
        per_usd = expected*(group.claims+6)/(group.usd + prior*total.usd)
        # Compare with this run's measured throughput. Clip extreme estimates
        # and retain a random draw within each dependency and provider class.
        factor = math.sqrt(per_second*per_usd*total.seconds*total.usd)/total.verified
        return dict(samples=group.claims, expected_bytes=round(expected, 5),
                    bytes_per_worker_hour=round(3600*per_second, 4), bytes_per_usd=round(per_usd, 4),
                    weight=round(min(4, max(0.25, factor)), 6))


def fit(program, claims, current):
    winners = {(v['unit'], v['symbol'], v['claims'][0], v['body_sha256']) for v in current
               if v['method'] == 'worker' and len(v['claims']) == 1 and v.get('body_sha256')}
    seen, credited = set(), set()
    history = History()
    for row in claims:
        calls = row['requests']
        size, base = row['size'], row.get('baseline')
        if (row['program_sha256'] != program or row['status'] not in ('exact', 'parked')
                or type(size) is not int or size <= 0 or not _number(base) or base > 100
                or not calls or not all(c['http'] and c['status'] != 'running'
                                        and _number(c['seconds']) and _number(c['cost_usd']) for c in calls)):
            continue
        if row['claim'] in seen:
            return
        seen.add(row['claim'])
        seconds = math.fsum(c['seconds'] for c in calls)
        usd = math.fsum(c['cost_usd'] for c in calls)
        addr = row['address']
        verified = (row['status'] == 'exact' and row['method'] == 'worker'
                    and type(addr) is int and addr not in credited
                    and (row['unit'], row['symbol'], row['claim'], row['body_sha256']) in winners)
        if verified:
            credited.add(addr)
        for group in history.total, history.groups[_bucket(size, row['retry'], base)]:
            group.add(size, seconds, usd, verified)
    total = history.total
    if total.claims >= 12 and total.verified and total.seconds and total.usd:
        return history


def history(config, profile):
    from . import auto_attribution, auto_supervise
    try:
        state = auto_supervise._read(auto_supervise._path(config))
        if not state.get('attribution') or state.get('pilot', {}).get('status') != 'passed':
            return
        claims = auto_attribution._rows(config, state)
        return fit(profile['program_sha256'], claims, auto_attribution._current(config, claims))
    except (OSError, ReconError, ValueError, TypeError, LookupError, AttributeError, ArithmeticError):
        return
