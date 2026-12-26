"""Recognize equivalent builds in one function's checked comparison history."""
from hashlib import sha256
import json
import re

from . import auto_saved
from .util import digest

REASON = 'compiled object already measured for this function'
_HASH = re.compile('[0-9a-f]{64}')


def fingerprint(source, report):
    """Compare the whole relocatable object, including its relocations and symbols.

    The original, owner, compiler and function are fixed. A current
    comparison must independently reproduce any earlier object and score.
    Older judges can contribute a spelling, never a current verdict.
    """
    if (report.get('state') != 'different' or report.get('judge_state') != 'different'
            or report.get('regressions') or not _HASH.fullmatch(report.get('object_sha256', ''))
            or not _HASH.fullmatch(report.get('source_sha256', ''))):
        return
    deps = dict(report['dependencies'])
    key = '/checkout/'+source
    if deps.pop(key, None) != dict(path=key, sha256=report['source_sha256']):
        return
    return digest([report['object_sha256'], deps, report.get('runtime'), report['percentage']])


def prior(unit, previous):
    """Read only the previous reservation for this symbol, never scan a cache."""
    if not previous or previous.get('symbol') != unit.item['symbol']:
        return {}
    known = {}
    for run in previous.get('runs', ()):
        for evidence in run.get('evidence', ()):
            if not isinstance(evidence, dict) or evidence.get('state') != 'different':
                continue
            try:
                saved = auto_saved._read(unit.config, unit.plan, unit.item, evidence, False, guidance=True)
                if (not saved or any(unit.inputs.get(k) != h for k, h in saved.dependencies.items())
                        or sha256(unit.body(saved.body)).hexdigest() != saved.report['source_sha256']):
                    continue
                stamp = fingerprint(unit.source, saved.report)
                if stamp:
                    known.setdefault(stamp, saved.body)
            except auto_saved._INVALID:
                continue
    return known


def _report(compare, evidence):
    if (not isinstance(evidence, dict) or evidence.get('context') != compare.context
            or evidence.get('state') != 'different' or 'type_retry' in evidence
            or not _HASH.fullmatch(evidence.get('candidate', ''))):
        return
    folder = compare.base/evidence['candidate']
    path = folder/'comparison.json'
    if not auto_saved._regular(path) or not auto_saved._regular(folder/'body'):
        return
    row = json.loads(path.read_bytes())
    body = (folder/'body').read_bytes()
    if (digest(row) != evidence['report'] or sha256(body).hexdigest() != evidence['candidate']
            or row['percentage'] != evidence['percentage']
            or sha256(compare.unit.body(body)).hexdigest() != row['source_sha256']):
        return
    return row


def repeated(compare, attempts):
    """A scheduling hint. A stale record can never preempt a new comparison."""
    try:
        if not attempts or not hasattr(compare.unit, 'measured_objects'):
            return
        tier, last = attempts[-1]
        row = _report(compare, last)
        source = compare.unit.source
        if not row or not (stamp := fingerprint(source, row)):
            return
        # A first miss on a weak starting body often gives the first
        # useful diagnostic. Allow one follow-up within the existing cap.
        if len(attempts) == 1 and compare.baseline['percentage'] < 50:
            return
        kind = None
        if stamp in compare.unit.measured_objects:
            kind = 'previous job'
        elif stamp == fingerprint(source, compare.baseline):
            kind = 'current source'
        else:
            for _, earlier in reversed(attempts[:-1]):
                old = _report(compare, earlier)
                if old and stamp == fingerprint(source, old):
                    kind = 'earlier attempt'
                    break
        if kind:
            return dict(attempts=len(attempts), tiers=list(dict.fromkeys(t for t, _ in attempts)),
                        object_sha256=row['object_sha256'], equivalent=kind)
    except auto_saved._INVALID:
        return
