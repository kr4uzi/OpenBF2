"""Advisory counts from the checked, per-image procedure index.

Callers and callees are distinct external neighbours, including inter-function
jumps and named import targets. Indirect is a site count. These three counts
are lower bounds when the underlying samples are truncated. No edge or cached
observation grants match credit.
"""
from hashlib import sha256

from . import rea_index, rea_queue
from .config import ReconError
from .util import digest


def _counts(core, item):
    sid = item['symbol']
    if core['symbol'] != sid or core['unit'] != item['unit']:
        raise ValueError('different indexed target')
    counts = core['counts']
    truncated = False
    for group in ('incoming', 'outgoing', 'unresolved', 'accesses'):
        n = counts[group]
        if type(n) is not int or n < 0 or len(core[group]) != min(n, rea_index.LIMIT):
            raise ValueError('inconsistent procedure counts')
        truncated |= n > rea_index.LIMIT
    callers = {e['symbol'] for e in core['incoming']} - {sid}
    callees = {e['symbol'] for e in core['outgoing'] if 'symbol' in e} - {sid}
    imports = {e['name'] for e in core['outgoing'] if e['kind'] in ('call PLT', 'jump PLT')
               and e['name'] not in ('', '?')}
    indirect = sum(e['kind'] in ('indirect call', 'indirect jump') for e in core['unresolved'])
    return dict(callers=len(callers), callees=len(callees)+len(imports), indirect=indirect,
                unresolved=counts['unresolved'], accesses=counts['accesses'], truncated=truncated)


def signals(config, profile, items, *, direct=None):
    """Read-only batch lookup. A stale procedure observation leaves valid ELF edges intact."""
    result, edges = {}, {}
    if direct is not None:
        direct.clear()
    try:
        pins = rea_index._pins(config, profile)
        for item in rea_queue._items(items):
            try:
                path = rea_index._path(config, profile, item)
                row = rea_index._read(path, pins, item)
                if row is None:
                    continue
                counts = _counts(row['core'], item)
                observed = row.get('pseudocode')
                counts['ghidra'] = bool(observed and rea_index.observation(config, profile, item) == observed)
                if not counts['truncated']:
                    edges[item['symbol']] = frozenset(
                        e['symbol'] for e in row['core']['outgoing'] if 'symbol' in e and e['symbol'] != item['symbol'])
                result[item['symbol']] = counts
            except rea_index.ERRORS:
                continue
        if rea_index._pins(config, profile) == pins:
            if direct is not None:
                direct.update(edges)
            return result
    except rea_index.ERRORS:
        pass
    return {}


def _pending(config, profile, population):
    """Match the index builder's cache pins. Missing edges take priority over refreshing hints."""
    pins = rea_index._pins(config, profile)
    revision = rea_index._revision(config)
    try:
        live = rea_index._production(config)
        headers = digest({p: sha256(data).hexdigest() for p, data in live.items()})
    except rea_index.ERRORS:
        headers = None
    missing, observations, declarations = [], [], []
    for item in population:
        try:
            row = rea_index._read(rea_index._path(config, profile, item), pins, item)
            if not row:
                missing.append(item)
            elif row['analysis_sha256'] != rea_index._analysis(config, profile, item):
                observations.append(item)
            elif row['revision'] != revision or row['headers_sha256'] != headers:
                declarations.append(item)
        except rea_index.ERRORS:
            missing.append(item)
    if pins != rea_index._pins(config, profile):
        raise ValueError('changed graph inputs')
    return missing + observations + declarations


def prepare(config, profile, items, *, limit=1024):
    """Bound refreshes under run_lock. Existing up-to-date rows cost no slots."""
    if type(limit) is not int or not 0 <= limit <= 1024:
        raise ReconError('expected a graph index limit from 0 to 1024')
    population = rea_queue._items(items)
    if not population or not limit:
        return dict(status='empty', requested=len(population), selected=0, deferred=len(population), indexed=0)
    try:
        pending = _pending(config, profile, population)
    except rea_index.ERRORS:
        return dict(status='unavailable', requested=len(population), selected=0, deferred=len(population), indexed=0)
    selected = pending[:limit]
    report = rea_index.build(config, profile, selected) if selected else {}
    reused = len(population) - len(pending)
    return dict(report, requested=len(population), selected=len(selected), deferred=len(pending)-len(selected),
                indexed=reused+report.get('indexed', 0), reused=reused+report.get('reused', 0))
