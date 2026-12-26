"""Schedule prerequisites from measured observations. Never award comparison credit."""
import re

from . import auto_evidence, auto_issue_notes, auto_retries, rea
from .util import digest, file_hash


ACTIONS = {
    'dispatch': 'verify the interface and call slots',
    'type': 'reconcile declarations and replay affected owners',
    'dependency': 'resolve source or provider dependencies',
    'compiler': 'validate compiler settings',
    'data': 'verify data and retained definitions at unit scope',
    'body': 'compare the function body',
    'covered': 'keep the verified production body',
}


def data_only(evidence):
    """A body loop cannot prove backing storage even at full byte agreement."""
    return (evidence.get('state') == 'unverified' and evidence.get('percentage') == 100
            and evidence.get('diagnostics', '').startswith('uninitialised data: requires unit verification'))


def classify(reason='', *, row=None, report=None):
    """Return a next check, not a diagnosis inferred from the percentage."""
    row, report = row or {}, report or {}
    request = report.get('header_request') or ''
    message = str(reason or request or report.get('reason') or row.get('diagnostics', ''))
    lowered = message.lower()
    if not reason and data_only(report.get('best') or {}):
        kind = 'data'
        message = report['best']['diagnostics'].splitlines()[0]
    elif reason == 'verified in production':
        kind = 'covered'
    elif re.search(r'vtable|virtual (?:call|dispatch|slot)|raw (?:call|access)|geometrypartaccess|vptr', lowered):
        kind = 'dispatch'
    elif re.search(r'compiler settings|compiler profile|experimental compiler|unrecognized (?:command|option)', lowered):
        kind = 'compiler'
    elif re.search(r'no such file|unresolved include|missing (?:compiler dependencies|include)|'
                   r'provider|unresolved external|undefined reference', lowered):
        kind = 'dependency'
    elif request or re.search(r'header|declaration|incomplete type|opaque|undeclared|enum|no member', lowered):
        kind = 'type'
    elif re.search(r'uninitiali[sz]ed data|\.bss|\.rodata|data ownership|literal pool|weak definition', lowered):
        kind = 'data'
    elif reason or row.get('state') == 'unverified':
        kind = 'dependency'
    else:
        kind = 'body'
    return dict(kind=kind, next=ACTIONS[kind], reason=message[:280])


def evidence(config, plan, item, row, doc):
    """Only include material available to this worker, never adjacent body edits."""
    headers = {v['path']: v['sha256'] for v in row.get('dependencies', {}).values()
               if v != 'kit' and v['path'].endswith(('.h', '.hpp', '.inl'))}
    support = auto_evidence.strength(config, doc, item)
    # Expert escalation can produce a warm observation during this attempt.
    # Record its hash at completion so the next index refresh cannot cause a retry.
    path = rea.path(config, plan['profile']['program_sha256'], item['symbol'])
    observed = (file_hash(path) if path.is_file() and path.resolve() == path and path.stat().st_size <= 2**20
                else None)
    inputs = dict(headers=digest(headers), correspondence=support['correspondence'], observation=observed)
    callees = getattr(config, 'exact_callees', {})
    if item['symbol'] in callees:
        inputs['callees'] = sorted(note['symbol'] for note in callees[item['symbol']])
    notes = getattr(config, 'issue_notes', {}).get(item['symbol'], [])
    # A different version merits a local comparison only. Its rejection
    # cannot create a new paid reservation.
    versions = {(n['issue'], n['header'], n['sha256']) for n in auto_issue_notes.verified(notes, row)
                if headers.get('/checkout/'+n['header']) == n['sha256']}
    if versions:
        inputs['findings'] = digest(sorted(versions))
    return inputs


def _added_callee(before, after):
    """Credit only an additional direct symbol in two comparable worker packets."""
    old, new = before.get('callees'), after.get('callees')
    if not all(isinstance(sample, list) and len(sample) <= 4
               and all(isinstance(s, str) and re.fullmatch(r'[1-9]\d*:[1-9]\d*', s, re.ASCII)
                       for s in sample) for sample in (old, new)):
        return False
    return set(old) < set(new)


def retry(config, plan, item, row, state, doc):
    """Reopen only for evidence the function's earlier jobs did not have."""
    sid = item['symbol']
    prior = state['finished'].get(sid, {})
    before = prior.get('worker_inputs')
    history = auto_retries.history(state, sid)
    if (prior.get('status') != 'parked' or data_only(prior.get('best') or {})
            or row['state'] != 'different' or not isinstance(before, dict) or not before
            or len(history) >= auto_retries.LIMIT):
        return None
    inputs = [before]
    for record in history:
        old = record.get('report', {})
        packet = old.get('worker_inputs')
        if (old.get('status') != 'parked' or not isinstance(packet, dict) or not packet
                or not record.get('queue') or not record.get('reason')):
            return None
        inputs.append(packet)
    after = evidence(config, plan, item, row, doc)
    levels = auto_evidence.LEVELS
    if not history and before['headers'] != after['headers']:
        return 'changed compiler-observed headers'
    if all(levels.get(after['correspondence'], 0) > levels.get(p.get('correspondence'), 0) for p in inputs):
        return 'stronger cross-build identity'
    if (after['observation'] and all(after['observation'] != p.get('observation') for p in inputs)
            and auto_evidence.strength(config, doc, item)['type_evidence']):
        return 'new verified observation input'
    if after.get('findings') and all(after['findings'] != p.get('findings') for p in inputs):
        return 'verified shared header in current compiler inputs'
    # An older report without this sample cannot prove the callee was missing.
    if (not prior.get('header_request') and _added_callee(before, after)
            and set(after['callees']) - {s for p in inputs for s in p.get('callees', [])}):
        return 'new exact direct callee declaration'
    # Generic header churn is not a reason to buy a second or third retry.
    # Let the local compiler demonstrate a gain on this function first.
    if (history and all(p.get('headers') and after['headers'] != p['headers'] for p in inputs)
            and state.get('snapshot') and state.get('type_trials')):
        from . import auto_recompile
        if auto_recompile.improved(config, plan, state, item, row):
            return 'improved saved body after a compiler dependency change'
    return None
