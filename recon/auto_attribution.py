"""Private, read-only observations of function jobs and their published bodies.

No ledger input is ever used to grant a match, schedule a retry or settle a bill.
"""
from hashlib import sha256
import re
import time

from . import auto, auto_efficiency as efficiency, auto_supervise, build, comparison
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest

ROOT = 'state/auto-attribution'
_ERRORS = (OSError, ReconError, ValueError, TypeError, KeyError, IndexError, AttributeError, OverflowError)
_HASH = re.compile('[a-f0-9]{64}')


def _path(config, run, name):
    if not re.fullmatch('[a-f0-9]{32}', run):
        raise ReconError('invalid attribution run')
    path = build.tree_path(config.root, f'{ROOT}/runs/{run}/{name}')
    if path.resolve() != path:
        raise ReconError('linked attribution record')
    return path


def baseline(config):
    """Anchor a new reporting window without claiming any of the existing coverage."""
    from . import auto_attribution_production as production, auto_dashboard
    try:
        match = production._dashboard(config.root)
        return dict(inputs=auto_dashboard._inputs(config.root), program_sha256=match['program_sha256'],
                    functions=match['functions']['exact'], bytes=match['bytes']['exact'])
    except _ERRORS:
        return None


def _body(config, best):
    context, key = best.get('context', ''), best.get('candidate', '')
    if not (_HASH.fullmatch(context) and _HASH.fullmatch(key)):
        return None
    folder = config.root/'state/comparisons'/context/key
    try:
        if any((folder/f).resolve() != folder/f for f in ('comparison.json', 'body')):
            return None
        raw = (folder/'body').read_bytes()
        measured = auto.read(folder/'comparison.json')
        if (sha256(raw).hexdigest() == key and digest(measured) == best.get('report')
                and measured['state'] == best['state'] == 'exact'):
            return sha256(comparison.body_bytes(raw)).hexdigest()
    except _ERRORS:
        return None


def _request(job, run, number, best):
    """Keep the request identity and checked outcome, never the payload or key."""
    http = 'key_name' in run
    pending = run['status'] == 'running'
    cost = run.get('cost') if http and not pending and not run.get('delivery_uncertain') else None
    function, = job['functions']
    evidence = (job['results'].get(f'{function}/{number}', {}).get('evidence') or {}) if number else {}
    row = dict(tier=job['tier'], model=run.get('model_value'), status=run['status'],
               started=run.get('started'), seconds=run.get('seconds'), tokens=run.get('tokens'),
               cost_usd=cost, http=http, attempt=number, verdict=evidence.get('state'),
               percentage=evidence.get('percentage'), header=function in run.get('header_requests', {}))
    if (evidence.get('state') == 'exact' and evidence.get('candidate')
            and all(evidence.get(k) == best.get(k) for k in ('candidate', 'context', 'report', 'state'))):
        row['winner'] = True
    if prompt := run.get('prompt'):
        row['prompt'] = {k: prompt.get(k) for k in (
            'version', 'experiment', 'arm', 'percent', 'bucket', 'effort', 'rules_sha256', 'template_sha256',
            'variant_sha256', 'prompt_sha256', 'evidence', 'size', 'open_dependencies', 'indirect')}
    return row


def _legacy(config, plan, queue, sid, job):
    """Recover only evidence still bound by the job's original hashes."""
    from . import auto_experiment, loop
    fields = {}
    task = job['task']
    model = task['model']
    settings = getattr(config, 'data', {}).get('models', {}).get(model)
    if settings and digest(settings) == task.get('adapter'):
        fields['effort'] = settings.get('effort')
    key = loop.session_key(plan['profile']['program_sha256'], sid, True, queue=queue)
    handle = digest([key, job['tier'], model])
    function, = job['functions']
    name = f'packet/{function}/packet.md'
    path = config.root/'state/jobs'/handle/name
    try:
        if (path.resolve() == path and path.is_relative_to(config.root/'state/jobs'/handle)
                and path.is_file() and path.stat().st_size <= 32*1024*1024):
            data = path.read_bytes()
            if sha256(data).hexdigest() == job['protected'].get(name):
                fields['packet_evidence'] = auto_experiment.evidence(data.decode())
    except _ERRORS:
        pass
    return fields


def _claim(config, plan, queue, sid, result, retry, jobs):
    item = next(i for i in plan['pilot']+plan['remainder'] if i['symbol'] == sid)
    best = (result or {}).get('best') or {}
    requests = []
    for job in jobs:
        number = 0
        function, = job['functions']
        legacy = None
        for run in job['runs']:
            consumes = function not in run.get('header_requests', {}) and (
                run['status'] == 'completed' or run.get('consume_attempt', False))
            if consumes:
                number += 1
            entry = _request(job, run, number if consumes else None, best)
            if entry['http'] and 'prompt' not in entry:
                if legacy is None:
                    legacy = _legacy(config, plan, queue, sid, job)
                entry.update(legacy)
            requests.append(entry)
    requests.sort(key=lambda r: r['started'] or 0)
    status = result['status'] if result else 'pending'
    method = 'unclassified'
    body = _body(config, best) if status == 'exact' else None
    if body:
        ref = result.get('reference') or {}
        if result.get('retained') == 'reference' and (ref.get('evidence') or {}).get('candidate') == best['candidate']:
            if 'observation' in ref:
                method = 'decompiler'
            elif 'commit' in ref:
                method = 'reference'
        elif any(r.get('winner') for r in requests):
            method = 'worker'
    return dict(claim=digest([queue, sid]), unit=item.get('unit'), symbol=sid, size=item.get('size'),
                address=item.get('address'), program_sha256=plan['profile']['program_sha256'],
                retry=retry, status=status, method=method, body_sha256=body, requests=requests,
                baseline=(result or {}).get('baseline_percentage'), best=best.get('percentage'))


def _rows(config, state, *, save=False):
    """Freeze settled claims once. Keep their attribution if a queue is later retired."""
    tracking = state.get('attribution')
    claims = state.get('claims', {})
    rows = {}
    if tracking:
        run = tracking['run']
        for key, sid in claims.items():
            if not _HASH.fullmatch(key):
                raise ReconError('invalid attribution claim')
            path = _path(config, run, f'claims/{key}.json')
            if not path.exists():
                continue
            doc = auto.read(path)
            if (doc.pop('checksum') != digest(doc) or doc['run'] != run or doc['version'] != 1
                    or doc['row']['claim'] != key or doc['row']['symbol'] != sid):
                raise ReconError('invalid attribution claim record')
            rows[key] = doc['row']
    missing = {k: v for k, v in claims.items() if k not in rows}
    for plan, queue, sid, result, retry in efficiency._sessions(config, missing):
        key = digest([queue, sid])
        if key in rows or missing.get(key) != sid:
            raise ReconError('ambiguous attribution claim')
        jobs = efficiency._jobs(config, plan, queue, sid, result)
        if jobs is None:
            continue
        row = rows[key] = _claim(config, plan, queue, sid, result, retry, jobs)
        if (save and tracking and result and row['status'] in ('exact', 'parked')
                and all(r['status'] != 'running' for r in row['requests'])):
            doc = dict(version=1, run=run, row=row)
            atomic_json(_path(config, run, f'claims/{key}.json'), dict(doc, checksum=digest(doc)))
    return list(rows.values())


def _production(config, state, workers, *, save=False):
    from . import auto_attribution_origins as origins, auto_attribution_production as production
    tracking = state.get('attribution')
    events = production.events(config, run=tracking['run']) if tracking else []
    for event in events:
        key = event['id']
        if not _HASH.fullmatch(key):
            raise ReconError('invalid attribution publication')
        path = _path(config, tracking['run'], f'origins/{key}.json')
        if path.exists():
            doc = auto.read(path)
            if (doc.pop('checksum') != digest(doc) or doc['event'] != digest(event)
                    or doc['version'] != 1):
                raise ReconError('invalid publication provenance')
            records = doc['rows']
        else:
            symbols = [dict(row, symbol=sid) for sid, row in event['symbols'].items()]
            eligible = [r for r in workers if r['program_sha256'] == event['program_sha256']
                        and all((q['started'] or 0) <= event['timestamp'] for q in r['requests'])]
            records = origins.classify(config, symbols, eligible)
            if save:
                doc = dict(version=1, event=digest(event), rows=records)
                atomic_json(path, dict(doc, checksum=digest(doc)))
        event['origins'] = records
    return events


def checkpoint(config, state):
    """Only a successful coordinator can write observations. Never hold up production on missing analytics."""
    try:
        workers = _rows(config, state, save=True)
        _production(config, state, workers, save=True)
    except Exception as error:
        # This observer runs after delivery. Never turn its failure into a
        # production retry, including when private observations are corrupt.
        log('Attribution unavailable for this checkpoint', type(error).__name__, flush=True)


def _current(config, workers):
    from . import auto_attribution_origins as origins
    path = config.root/'state/auto-next/plan.json'
    if not path.is_file() or path.resolve() != path:
        return []
    profile = auto.read(path)['profile']
    rows = origins.current_mapped(config, profile)
    eligible = [r for r in workers if r['program_sha256'] == profile['program_sha256']]
    return origins.classify(config, rows, eligible)


def _reviews(config, start):
    """Class proposals share the allowance. Read each source receipt once."""
    if start is None:
        return []
    rows = []
    for path in (config.root/'state/auto-classes/jobs').glob('family-*/request.json'):
        doc = efficiency._read(path)
        for run in doc['runs']:
            if run['started'] >= start:
                rows.append(dict(started=run['started'], http=True, status=run['status'],
                                 cost_usd=None if run.get('delivery_uncertain') else run.get('cost')))
    return rows


def report(config, *, symbols=None, compact=False, state=None):
    from . import auto_attribution_report as stats
    try:
        if state is None:
            state = auto_supervise._read(auto_supervise._path(config))
        workers = _rows(config, state)
        events = _production(config, state, workers)
        current = _current(config, workers) if not compact or not events else events[-1]['origins']
        tracking = state.get('attribution', {})
        reviews = _reviews(config, tracking.get('started'))
        unchanged = bool(not events and tracking.get('baseline') and tracking['baseline'] == baseline(config))
        return stats.summarize(state, workers, events, current, reviews, symbols, compact,
                               tracking.get('stopped') or time.time(), unchanged=unchanged)
    except _ERRORS as error:
        if compact:
            return dict(status='unavailable', reason=type(error).__name__)
        raise ReconError('unavailable attribution records: '+type(error).__name__) from error
