"""One instruction-guided revisit for parked bodies after ordinary work is exhausted."""
from collections import defaultdict
from contextlib import closing
from hashlib import sha256
import sqlite3
from types import SimpleNamespace

from match import Unusable

from . import (auto_blockers, auto_instruction_feedback, auto_plan, auto_saved, auto_source_quality,
               disasm)
from .config import ReconError
from .util import digest


REASON = 'first instruction-guided body comparison'
WAVE = 4
MIN_ALIGNMENT = 700
SMALL = 512
MAX_NEAR = 2048
MAX_PENDING_NEAR = 18
_INVALID = (OSError, sqlite3.Error, ValueError, TypeError, LookupError, AttributeError,
            RecursionError, ReconError, Unusable)


def eligible(q, item):
    from . import auto_schedule
    key, sid = item['unit'], item['symbol']
    policy, plan = q.policy, q.plan
    job, row = q.state['finished'].get(sid, {}), q.rows[sid]
    return (policy.profile.get('program') == auto_plan.PROGRAM and policy.scope is not None
            and policy.owners is None and not getattr(policy.config, 'publication_pilot', False)
            and q.state.get('snapshot') and not plan.get('destructor_family')
            and not auto_schedule.compiler_only(plan) and 'parent' in plan
            and 0 < item['size'] <= MAX_NEAR and key in policy.scope and key not in policy.mapped
            and (item['size'] <= SMALL or row.get('percentage', 0) >= 90)
            and key not in plan.get('experiments', {}) and sid not in plan.get('seeds', {})
            and sid not in policy.covered and sid not in q.state.get('retried', {})
            and job.get('symbol') == sid and job.get('status') == 'parked' and job.get('worker_inputs')
            and job.get('runs') and not job.get('instruction_feedback') and not job.get('header_request')
            and row['state'] == 'different' and row.get('judge_state') == 'different'
            and not row.get('regressions') and 0 <= row['percentage'] < 100
            and row['source_sha256'] == q.state['files'][plan['units'][key]]
            and auto_blockers.classify(row=row, report=job)['kind'] == 'body')


def _guide(db, image, config, profile, item):
    """Use the verified instruction listing and object reader of the actual worker."""
    table, index = map(int, item['symbol'].split(':'))
    target = image.tables[table][index]
    ids = db.execute('SELECT id FROM functions WHERE name=? AND address=? AND coverage=1',
                     (target.name, target.value))
    records = [r for key, in ids if (r := disasm.read_function(db, key))
               and (r['symbol_table'], r['symbol_index']) == (table, index)
               and item['unit'] == f"{r['unit_table']}:{r['unit_index']}"
               and (item['address'], item['size'], item['prototype']) ==
                   (r['address'], r['size'], r['prototype'])]
    if len(records) != 1:
        return
    unit = SimpleNamespace(config=config, program=profile['program'], original=image,
                           target=target, unit=item['unit'], profile=profile)
    return auto_instruction_feedback.start(SimpleNamespace(unit=unit, context=None), records[0])


def actionable(advice):
    # A pure field offset or data reference is a poor body-only target.
    return bool(advice and advice.score >= MIN_ALIGNMENT
                and advice.counts.keys() - {'displacement', 'reference'})


def _quality(q, item, db, image):
    try:
        guide = _guide(db, image, q.view, q.plan['profile'], item)
        advice = guide and guide.advice(q.rows[item['symbol']])
        if item['size'] > SMALL:
            # A nearly matching caller can already compile against many declarations.
            # Require stable calls and a body difference beyond offsets and registers.
            if (not advice or advice.score < 850 or advice.counts.get('call')
                    or not advice.counts.keys() - {'reference', 'displacement', 'register'}):
                return
        if actionable(advice):
            return advice.score
    except _INVALID:
        return None


def stamp(q, sid):
    return digest([q.state['finished'][sid], q.rows[sid]])


def replenish(policy, queues, image, *, single=False):
    """Offer one body per independent queue, starting with the least open call sites."""
    from . import auto_schedule
    if (image is None or policy.profile.get('program') != auto_plan.PROGRAM
            or any(q.eligible() for q in queues)):
        return {}
    levels = defaultdict(list)
    for q in queues:
        for item in q.plan['pilot']+q.plan['remainder']:
            sid = item['symbol']
            if sid in q.deferred or not eligible(q, item):
                continue
            notes = getattr(q.view, 'exact_callees', {}).get(sid, ())
            pending = auto_schedule._pending(policy, item, notes)
            if pending is None or pending < 0:
                continue
            large = item['size'] > SMALL
            if large:
                graph = policy.graph[sid]
                if pending > MAX_PENDING_NEAR or max(graph['unresolved'], graph['indirect']) > 2:
                    continue
            elif pending >= auto_schedule.HEAVY_DEPENDENCIES:
                continue
            levels[large, pending].append((q, item))
    if not levels:
        return {}
    try:
        db = disasm.open_index(policy.config, auto_plan.PROGRAM, expected_sha=policy.profile['program_sha256'])
    except _INVALID:
        return {}
    if db is None:
        return {}
    offered, seen = {}, set()
    with closing(db):
        for large, pending in sorted(levels):
            if large and offered:
                break
            candidates = []
            for q, item in levels[large, pending]:
                sid = item['symbol']
                if q.root in seen or not (score := _quality(q, item, db, image)):
                    continue
                weight = 1
                if history := getattr(policy, 'yields', None):
                    weight = history.estimate(item['size'], True, q.rows[sid]['percentage'])['weight']
                priority = (-score*weight, -q.rows[sid]['percentage'], item['size'], sid)
                candidates.append((priority, q, item))
            for _, q, item in sorted(candidates, key=lambda c: c[0]):
                key, sid = item['unit'], item['symbol']
                if q.root in seen or sid in offered or key in offered.values():
                    continue
                # Normal owner, header conflict and shared issue gates still apply.
                q.guided[sid] = stamp(q, sid)
                q.refresh()
                if any(r['symbol'] == sid and r['retry'] == REASON for r in q.ready):
                    offered[sid] = key
                    seen.add(q.root)
                    if single or large or len(offered) >= WAVE:
                        return offered
                else:
                    q.guided.pop(sid)
            # Spare slots can take the next least dependent owners.
            # Never enqueue more work on a file already selected this pass.
    return offered


def seed(unit, previous):
    """Select a better aligned saved submission. The current source always gets feedback."""
    unit.instruction_retry = True
    if hasattr(unit, 'prior_body'):
        raise ReconError('instruction retry cannot replace a plan seed')
    item = unit.item
    options = [e for run in previous['runs'] for e in run.get('evidence', ())
               if isinstance(e, dict) and e.get('state') == 'different']
    if not options:
        return
    try:
        db = disasm.open_index(unit.config, unit.program, expected_sha=unit.profile['program_sha256'])
        if db is None:
            return
        with closing(db):
            guide = _guide(db, unit.original, unit.config, unit.profile, item)
        current = guide and guide.advice(unit.before)
        if not current:
            return
        top = 10*unit.before['percentage']+current.score
        seen = set()
        for e in options:
            try:
                if e['candidate'] in seen:
                    continue
                saved = auto_saved._read(unit.config, unit.plan, item, e, False, guidance=True)
                if (not saved or any(unit.inputs.get(k) != h for k, h in saved.dependencies.items())
                        or auto_source_quality.reason(saved.body.decode())
                        or saved.body == unit.body()
                        or sha256(unit.body(saved.body)).hexdigest() != saved.report['source_sha256']):
                    continue
                seen.add(e['candidate'])
                advice = guide.advice(saved.report)
                if advice and advice.counts and 10*saved.percentage+advice.score > top:
                    top = 10*saved.percentage+advice.score
                    unit.prior_body = (dict(prior=e['context'], sha256=e['candidate']), saved.body)
            except _INVALID:
                continue
    except _INVALID:
        return
