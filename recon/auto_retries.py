"""Bounded paid attempts, retaining each claim and its original comparison report."""
from .config import ReconError
from .util import digest


LIMIT = 3


def history(state, sid):
    """Newest retry first. The single-retry record is also the oldest link."""
    retry = state.get('retried', {}).get(sid)
    records = []
    while retry is not None:
        if not isinstance(retry, dict) or len(records) >= LIMIT:
            raise ReconError('invalid automatic retry history')
        records.append(retry)
        retry = retry.get('previous')
    return records


def reports(state, sid):
    """Include older candidates even if the latest attempt is still in flight."""
    if job := state.get('finished', {}).get(sid):
        yield job
    for record in history(state, sid):
        if job := record.get('report'):
            yield job


def completed(state):
    return len(state['finished']) + sum(len(history(state, sid)) for sid in state.get('retried', {}))


def queue(plan_key, sid, record):
    # Keep the original reservation format. Later retries also bind the preceding
    # claim, even when two consecutive jobs saw the same original worker inputs.
    inputs = [plan_key, sid, record['report']['worker_inputs'], record['reason']]
    if 'previous' in record:
        inputs.append(record['previous']['queue'])
    return digest(inputs)


def validate(records, sid, parents):
    """Verify every saved debit before extending it or resuming a paid job."""
    for record in records:
        try:
            valid = any(record['queue'] == queue(plan_key, sid, record) for plan_key in parents)
        except (KeyError, TypeError):
            valid = False
        if not valid:
            raise ReconError('inconsistent supervisor retry')


def prepare(plan, state, sid, reason):
    prior = history(state, sid)
    old = state['finished'][sid]
    if len(prior) >= LIMIT or old['status'] != 'parked' or not old.get('worker_inputs'):
        raise ReconError('invalid automatic retry')
    record = dict(report=old, reason=reason)
    if prior:
        record['previous'] = prior[0]
    record['queue'] = queue(digest(plan), sid, record)
    return record
