"""Schedule prerequisites from measured observations. Never award comparison credit."""
import re

from . import auto_evidence, auto_issue_notes, rea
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
    """One further bounded job, and only on a positive change in usable inputs."""
    sid = item['symbol']
    prior = state['finished'].get(sid, {})
    before = prior.get('worker_inputs')
    if (prior.get('status') != 'parked' or sid in state.get('retried', {}) or data_only(prior.get('best') or {})
            or row['state'] != 'different' or not before):
        return None
    after = evidence(config, plan, item, row, doc)
    levels = auto_evidence.LEVELS
    if before['headers'] != after['headers']:
        return 'changed compiler-observed headers'
    if levels.get(after['correspondence'], 0) > levels.get(before['correspondence'], 0):
        return 'stronger cross-build identity'
    if (after['observation'] and after['observation'] != before['observation']
            and auto_evidence.strength(config, doc, item)['type_evidence']):
        return 'new verified observation input'
    if after.get('findings') and after['findings'] != before.get('findings'):
        return 'verified shared header in current compiler inputs'
    # An older report without this sample cannot prove the callee was missing.
    if not prior.get('header_request') and _added_callee(before, after):
        return 'new exact direct callee declaration'
    return None
