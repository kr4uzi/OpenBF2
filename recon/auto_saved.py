"""Verified historical source candidates. No earlier comparison grants current credit."""
from copy import copy
from dataclasses import dataclass
from pathlib import PurePosixPath
import re

from . import auto, auto_plan, auto_repair, auto_retries
from .config import ReconError
from .util import digest


@dataclass(frozen=True)
class Saved:
    body: bytes
    evidence: dict
    reference: bool
    inputs: dict
    dependencies: dict
    missing: tuple
    percentage: float
    report: dict
    pinned: bool = False


_INVALID = (OSError, ValueError, TypeError, AttributeError, LookupError, RecursionError, ReconError)
_HASH = re.compile('[a-f0-9]{64}')
_MISSING = re.compile(r'''(?::\s+|^)[<"']?([a-zA-Z0-9_./+-]+)[>"']?(?:: No such file or directory| file not found)''',
                      re.MULTILINE)
_DECLARATION = re.compile(r'\b(?:undeclared|not declared|no member|no field|not a member|incomplete (?:type|class)|'
                          r'forward declaration|undefined type|unknown (?:type|class)|does not name a type|'
                          r'no matching function|invalid use of undefined|implicit declaration)\b', re.I)


def _regular(path):
    return path.resolve() == path and path.is_file() and path.stat().st_size <= 2**20


def _dependencies(inputs, source, baseline, report):
    # The candidate's .cpp includes the substituted body. A dependency change
    # must compare the original context with today's source before substitution.
    observed = {}
    if baseline['source_sha256'] != inputs[source]:
        raise ReconError('wrong original source hash')
    for row in [baseline] if report['state'] == 'compile_failed' else [baseline, report]:
        deps = row['dependencies']
        if '/checkout/'+source not in deps:
            raise ReconError('missing owner dependency')
        for path, entry in deps.items():
            if entry == 'kit' and not path.startswith('/checkout/'):
                continue
            name = path.removeprefix('/checkout/')
            original = inputs[name]
            expected = row['source_sha256'] if name == source else original
            relative = PurePosixPath(name)
            if (path == name or relative.parts[0] not in ('src', 'include', 'third_party')
                    or '..' in relative.parts or '\\' in name or str(relative) != name
                    or not _HASH.fullmatch(expected) or entry != dict(path=path, sha256=expected)):
                raise ReconError('changed compiler dependency')
            observed[name] = original
    return observed


def _read(view, plan, item, evidence, reference, *, pilot=None, guidance=False):
    key, sid = item['unit'], item['symbol']
    profile, source = plan['profile'], plan['units'][key]
    if ('type_retry' in evidence or not all(_HASH.fullmatch(evidence[k])
                                           for k in ('context', 'candidate', 'report'))):
        return
    folder = view.root/'state/comparisons'/evidence['context']
    sample = folder/evidence['candidate']
    name = 'reference.json' if reference else 'comparison.json'
    if not all(_regular(p) for p in (folder/'baseline.json', sample/'body', sample/name)):
        return
    body, result = auto_repair.saved(view, profile, item, evidence, reference=reference)
    if re.search(rb'\bvolatile\b', body):
        return
    record = auto.read(folder/'baseline.json')
    old, inputs, baseline = record['profile'], record['inputs'], record['baseline']
    identity = record['identity']
    score = result['percentage']
    entry = plan['description']['units'][key]
    description = digest((pilot or plan)['description'])
    if not pilot and 'extension_retry' in plan and identity['description'] != description:
        from . import auto_reindex
        if not (prior := auto_reindex.original(view, plan, item, identity)):
            return
        description = digest(prior[1]['description'])
    if (digest([identity, inputs, baseline]) != evidence['context'] or identity['source'] != source
            or identity['description'] != description
            or identity['profile'] != old['fingerprint'] or identity['judge'] != old['judge_sha256']
            or any(old[k] != profile[k] for k in ('program', 'program_sha256', 'identity', 'kit', 'language'))
            or old['spec'] != plan.get('experiments', {}).get(key, profile['spec'])
            or entry['source'] != source or old['unit_name'] != entry['name'] or not entry['bodies'].get(sid)
            or type(score) not in (int, float) or not 0 <= score <= 100 or evidence['percentage'] != score):
        return
    missing = ()
    if result['state'] == 'compile_failed':
        diagnostic = result['diagnostics']
        missing = tuple(sorted({p for p in _MISSING.findall(diagnostic)
                                if not p.startswith('/') and '..' not in p.split('/')}))
        if not missing and not _DECLARATION.search(' '.join(diagnostic.split())):
            return
    elif (result['state'] != 'different' or baseline['state'] != 'different'
          or (not guidance and score <= baseline['percentage'])):
        return
    deps = _dependencies(inputs, source, baseline, result)
    return Saved(body, evidence, reference, inputs, deps, missing, score, result, pilot is not None)


def _attempts(view, plan, item, job):
    if not job or job['status'] != 'parked' or job['symbol'] != item['symbol']:
        return
    options = [(e, False) for run in job['runs'] for e in run['evidence'] if isinstance(e, dict)]
    ref = (job.get('reference') or {}).get('evidence')
    if isinstance(ref, dict):
        options.append((ref, True))
    # Keep distinct compiler outputs, including alternatives with different
    # dependency sets. A spelling that produced the same object adds no replay.
    # The reports already bound the population. Never search the cache.
    measured = [(e, r) for e, r in options if e.get('state') == 'different'
                and type(e.get('percentage')) in (int, float) and e['percentage'] > job['baseline_percentage']]
    failed = [pair for pair in reversed(options) if pair[0].get('state') == 'compile_failed']
    seen = set()
    for evidence, reference in sorted(measured, key=lambda x: -x[0]['percentage']) + failed:
        kind = ('reference' if reference else 'worker') if evidence['state'] == 'different' else 'failure'
        if sum(k[0] == kind for k in seen) >= (3 if kind == 'worker' else 1):
            continue
        try:
            candidate = _read(view, plan, item, evidence, reference)
        except _INVALID:
            continue
        if candidate:
            identity = (kind, candidate.report.get('object_sha256'),
                        digest(candidate.dependencies))
            if identity not in seen:
                seen.add(identity)
                yield candidate


def _pinned(view, plan, item):
    sid, key = item['symbol'], item['unit']
    seed = plan.get('seeds', {}).get(sid)
    if not seed or not getattr(view, 'extended_queue', False) or getattr(view, 'pool_unit', None):
        return
    if not _HASH.fullmatch(seed):
        return
    parent = copy(view)
    parent.extended_queue = False
    root = auto_plan.folder(parent)
    path = auto_plan.folder(view)/'seeds'/seed
    if not all(_regular(p) for p in (root/'plan.json', root/'run.json', path)):
        return
    pilot, prior = auto.read(root/'plan.json'), auto.read(root/'run.json')
    job = prior['finished'][sid]
    if (plan['parent'] != digest([pilot, prior]) or prior['checked'] != ['pilot', 'remainder']
            or pilot['profile'] != plan['profile'] or item not in pilot['pilot']+pilot['remainder']
            or plan['units'][key] != pilot['units'][key]
            or pilot['description']['units'][key] != plan['description']['units'][key]
            or job['symbol'] != sid or job['status'] != 'parked' or job['retained'] not in ('worker', 'reference')
            or job['strongest']['candidate'] != seed or job['strongest']['state'] != 'different'):
        return
    candidate = _read(view, plan, item, job['strongest'], job['retained'] == 'reference', pilot=pilot)
    if candidate and candidate.body == path.read_bytes():
        return candidate


def candidates(view, plan, state, item):
    """Return unique checked alternatives for a fresh local build, strongest first."""
    sid = item['symbol']
    found = {}
    for job in auto_retries.reports(state, sid):
        try:
            for candidate in _attempts(view, plan, item, job):
                found.setdefault(candidate.evidence['candidate'], candidate)
        except _INVALID:
            continue
    try:
        if seed := _pinned(view, plan, item):
            found.setdefault(seed.evidence['candidate'], seed)
    except _INVALID:
        pass
    return sorted(found.values(), key=lambda c: (c.report['state'] == 'compile_failed', -c.percentage))
