"""Prepare private analysis for measured, eligible workers without spending a job."""
from collections import Counter
import sqlite3
import subprocess
import sys

from . import rea
from .config import ReconError
from .output import status as log
from .util import file_hash


_ERRORS = (OSError, ValueError, LookupError, TypeError, ReconError, sqlite3.Error, subprocess.TimeoutExpired)
_FIELDS = ('unit', 'symbol', 'address', 'size', 'prototype')


def _items(rows):
    """Keep scheduler decorations out of the immutable procedure identity."""
    unique = {}
    for row in rows:
        item = {k: row[k] for k in _FIELDS}
        if unique.setdefault(item['symbol'], item) != item:
            raise ReconError('conflicting eligible procedure identities')
    return list(unique.values())


def prepare(config, profile, items, *, collect, index, limit=None, cancel=None):
    """Limit new lookups, not cache hits. Each successful observation is durable."""
    from . import rea_index
    sha = profile['program_sha256']
    selected = _items(items)
    if (collect or index) and selected and file_hash(config.original(profile['program'])) != sha:
        raise ReconError('changed analysis binary')
    rows, ready, attempted = [], [], 0
    cancelled = False
    for item in selected:
        sid = item['symbol']
        if cancel and cancel():
            cancelled = True
            break
        row = dict(symbol=sid)
        rows.append(row)
        requesting = False
        try:
            path = rea.path(config, sha, sid)
            if path.exists():
                row['state'] = 'cached' if rea.section(config, sha, item) else 'absent'
            elif not collect or limit is not None and attempted >= limit:
                row['state'] = 'pending'
            else:
                attempted += 1
                requesting = True
                log('Preparing procedure', sid, file=sys.stderr, flush=True)
                row['state'] = rea.collect(config, profile, item)
            if row['state'] != 'pending' or not collect:
                ready.append(item)
        except _ERRORS as error:
            row.update(state='failed', reason=_reason(error))
            # Keep independent listing and declaration hints on a cold failure.
            # A rejected existing observation stays out of the index.
            if requesting and not path.exists():
                ready.append(item)
    counts = Counter(row['state'] for row in rows)
    report = dict(program=profile['program'], eligible=len(selected), attempted=attempted,
                  counts=dict(counts), rows=rows, status='partial' if counts['failed'] or counts['absent'] else 'ok')
    if cancelled or cancel and cancel():
        report['status'] = 'cancelled'
    elif index and ready:
        try:
            report['index'] = rea_index.build(config, profile, ready)
            if report['index'].get('failed') or report['index'].get('status') in ('partial', 'unavailable'):
                report['status'] = 'partial'
        except _ERRORS as error:
            report.update(status='partial', index=dict(status='unavailable', reason=_reason(error)))
    return report


def _reason(error):
    # TimeoutExpired includes the entire invocation, which can contain private paths.
    return 'analysis timed out' if isinstance(error, subprocess.TimeoutExpired) else str(error)[:240]


def before_workers(batch):
    """Run before threads or paid reservations. Interrupted jobs keep frozen inputs."""
    from . import auto
    config = batch[0][0].view
    settings = getattr(config, 'local', {}).get('rea', {})
    if not settings:
        return
    rows = []
    for q, _, (_, group), bound in batch:
        if q.interrupted:
            continue
        eligible = {i['symbol'] for i in q.ready}
        rows.extend([i for i in group if i['symbol'] in eligible][:bound])
    if not rows:
        return
    try:
        report = prepare(config, batch[0][0].plan['profile'], rows,
                         collect=settings.get('on_demand', True), index=True,
                         cancel=lambda: any(auto.paused(q.view) for q, *_ in batch))
        log('Procedure preparation', report['status'], report['counts'], file=sys.stderr, flush=True)
        # Do not immediately retry a failed optional cold start at every tier.
        attempted = frozenset(r['symbol'] for r in report['rows'])
        for q, *_ in batch:
            q.view.analysis_attempted = attempted
        if report['status'] == 'partial':
            for row in report['rows']:
                if row.get('reason'):
                    log(row['symbol'], row['reason'], file=sys.stderr, flush=True)
            if reason := report.get('index', {}).get('reason'):
                log('Procedure index', reason, file=sys.stderr, flush=True)
    except _ERRORS as error:
        log('Optional procedure preparation unavailable:', _reason(error), file=sys.stderr, flush=True)


def queue(config, *, symbols=(), limit=0, cancel=None):
    """Use the scheduler's production filters without enrolling or mutating queues."""
    from . import auto, auto_discover, auto_extend, auto_issues, auto_plan, auto_schedule
    catalog, drafts, image = auto_discover.discover(config)
    root = auto_plan.folder(auto_extend.extended(config))
    profile = auto.read(root/'plan.json')['profile']
    policy = auto_schedule.Policy(config, profile, production=True)
    _, measured = auto_discover._queues(config, catalog, drafts, policy)
    queues = [auto_discover._continuation(config, policy), *measured.values()]
    auto_discover._providers(config, queues, policy, image)
    auto_schedule.rank_types(queues)
    auto_issues.Board(policy, queues)
    rows = sorted((r for q in queues for r in q.ready), key=auto_schedule.rank)
    if symbols:
        if set(symbols)-{r['symbol'] for r in rows}:
            raise ReconError('requested procedure is not in the eligible queue')
        rows = [r for r in rows if r['symbol'] in symbols]
    return prepare(config, profile, rows, collect=limit != 0, index=limit != 0, limit=limit, cancel=cancel)
