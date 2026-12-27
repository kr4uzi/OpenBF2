"""Private publication telemetry. No entry is an input to a match or a build."""
from collections import defaultdict
from contextlib import contextmanager
from contextvars import ContextVar
from functools import wraps
from hashlib import sha256
import json
import re
import time

from match.ownership import public
from . import build, comparison, progress
from .auto_plan import PROGRAM
from .util import atomic_bytes, digest


_PATH = 'state/auto-attribution/production'
_MAPPING = 'targets/'+PROGRAM+'/build.json'
_CURRENT = ContextVar('attribution_publication', default=None)
_HASH = re.compile('[a-f0-9]{64}')
_MAX = 8 * 1024 * 1024


@contextmanager
def observing():
    token = _CURRENT.set(dict(start=time.time()))
    try:
        yield
    finally:
        _CURRENT.reset(token)


def _optional(function):
    """Missing telemetry must never prevent recovery, measurement or delivery."""
    @wraps(function)
    def observe(config, *args):
        if getattr(config, 'attribution_run', None):
            try:
                function(config, *args)
            except Exception:
                pass
    return observe


def _require(ok):
    if not ok:
        raise ValueError('invalid production attribution')


def _read(path):
    _require(path.resolve() == path and path.is_file() and path.stat().st_nlink == 1)
    with path.open('rb') as stream:
        data = stream.read(_MAX+1)
    _require(len(data) <= _MAX)
    return json.loads(data)


def _write(path, value):
    _require(path.resolve() == path and not path.is_symlink())
    data = json.dumps(value, sort_keys=True, separators=(',', ':')).encode()
    _require(len(data) <= _MAX)
    atomic_bytes(path, data)


def _dashboard(root):
    data = _read(root/progress.DATA)
    _require(data['checksum'] == digest([data['records'], data['images']]))
    row = data['records'][PROGRAM]
    match = row['match']
    _require(row['judge'] == build.judge_hash() and match['authority'] == 'match.all')
    return match


def _body(data, record, sid):
    slots = record.get('bodies', {})
    slot = slots.get(sid)
    if not slot or not data or list(slots.values()).count(slot) != 1:
        return None
    start, end = (f'/* {tag}:{slot} */' for tag in ('recon', 'end'))
    text = data.decode()
    comments = {m[0] for m in comparison.MASK.finditer(text)}
    if (text.count(start) == text.count(end) == 1 and {start, end} <= comments
            and text.index(start) < text.index(end)):
        raw = text.partition(start)[2].partition(end)[0]
        try:
            return sha256(comparison.body_bytes(raw.encode())).hexdigest()
        except comparison.ReconError:
            return None


def exact_symbols(image, ledger):
    """Join the judge's public labels to symbol-table identities, never by address alone."""
    exact = defaultdict(list)
    for row in ledger:
        if row['state'] == 'exact':
            exact[int(row['address'], 16), row['size'], row['name']].append(row['unit'])
    spans = {(address, size) for address, size, _ in exact}
    original = defaultdict(list)
    for symbol in image.symtab:
        if (symbol.kind == 2 and 0 < symbol.section < len(image.sections)
                and (symbol.value, symbol.size) in spans):
            original[symbol.value, symbol.size, public(symbol.name)].append(symbol)
    result = {}
    for key, units in exact.items():
        candidates = original[key]
        # Identical labels can be resolved as a group when every alias has
        # the same exact owner. Otherwise require a unique original scope.
        if len(candidates) != len(units) or len(set(units)) != 1:
            scoped = []
            for unit in units:
                symbol, = [s for s in candidates if s.scope and '%d:%d' % s.scope == unit]
                scoped.append(symbol)
            candidates = scoped
        for unit, symbol in zip(units, candidates, strict=True):
            sid = build.record_key(symbol)
            _require(sid not in result)
            result[sid] = dict(unit=unit, address=symbol.value, size=symbol.size)
    return result


def _symbols(image, ledger, files, desc):
    result = exact_symbols(image, ledger)
    for sid, details in result.items():
        record = desc['units'].get(details['unit'], {})
        details['body_sha256'] = _body(files.get(record.get('source')), record, sid)
    return result


def _length(intervals):
    return sum(end-start for start, end in intervals)


def _subtract(current, previous):
    """Subtract two sorted, disjoint lists of half-open byte ranges."""
    result = []
    i = 0
    for start, end in current:
        while i < len(previous) and previous[i][1] <= start:
            i += 1
        while i < len(previous) and previous[i][0] < end:
            left, right = previous[i]
            if left > start:
                result.append([start, left])
            start = max(start, right)
            if start >= end:
                break
            i += 1
        if start < end:
            result.append([start, end])
    return result


def _snapshot(image, ledger, intervals, match, files, mapping):
    program = sha256(image.data).hexdigest()
    symbols = _symbols(image, ledger, files, json.loads(mapping))
    _require(program == match['program_sha256'] and len(symbols) == match['functions']['exact']
             and _length(intervals) == match['bytes']['exact'])
    sources = {p: sha256(data).hexdigest() for p, data in files.items()}
    return dict(program_sha256=program, inputs=digest([sources, sha256(mapping).hexdigest()]),
                dashboard=digest(match), symbols=symbols, intervals=intervals)


@_optional
def preimage(config, image, baseline, previous):
    """Use only the original full comparison, before any new sources are installed."""
    from . import progress_match
    state = _CURRENT.get()
    if state is None or 'before' in state or 'joint' not in previous:
        return
    match = _dashboard(config.root)
    _require(len(previous['ledger']) == match['functions']['total'])
    intervals = []
    progress_match._coverage(previous['ledger'], set(), 1, exact_ranges=intervals)
    files = {k: v for k, v in baseline.items() if k != _MAPPING}
    state['before'] = dict(_snapshot(image, previous['ledger'], intervals, match, files, baseline[_MAPPING]),
                           timestamp=state['start'])


@_optional
def capture(config, program, image, ledger, intervals, match):
    """Retain the actual rows consumed by the installed dashboard, never a queue estimate."""
    state = _CURRENT.get()
    if state is None or program != PROGRAM:
        return
    root = config.root
    mapping = root/_MAPPING
    _require(mapping.resolve() == mapping)
    files = {p: (root/p).read_bytes() for p in comparison.source_inputs(root)}
    state['after'] = _snapshot(image, ledger, intervals, match, files, mapping.read_bytes())


def _validate(root, event):
    from . import auto_dashboard
    match = _dashboard(root)
    _require(event['inputs'] == auto_dashboard._inputs(root) and event['dashboard'] == digest(match)
             and event['program_sha256'] == match['program_sha256']
             and len(event['symbols']) == match['functions']['exact']
             and _length(event['intervals']) == match['bytes']['exact'])


def _head(folder):
    path = folder/'latest.json'
    return _read(path)['head'] if path.exists() else None


def _load(folder, head):
    _require(_HASH.fullmatch(head))
    row = _read(folder/(head+'.json'))
    _require(row['version'] == 1 and digest(row) == head)
    return row


@_optional
def stage(config, inputs, measured):
    """Keep an uncounted observation until commit delivery succeeds, including on retry."""
    state = _CURRENT.get()
    if state is None or 'after' not in state:
        return
    root = config.root
    folder = root/_PATH
    current = state['after']
    _require(current['inputs'] == measured)
    _validate(root, current)
    head = _head(folder)
    previous = _load(folder, head)['event'] if head else None
    if not previous or previous['inputs'] != inputs:
        previous = state.get('before')
    baseline = added = spans = amount = None
    if previous and previous['inputs'] == inputs and previous['program_sha256'] == current['program_sha256']:
        baseline = dict(inputs=inputs, timestamp=previous['timestamp'], functions=len(previous['symbols']),
                        bytes=_length(previous['intervals']))
        added = sorted(current['symbols'].keys()-previous['symbols'].keys())
        spans = _subtract(current['intervals'], previous['intervals'])
        amount = _length(spans)
    event = dict(current, id=digest([current['program_sha256'], measured]), run=config.attribution_run,
                 new_symbols=added, new_intervals=spans, new_bytes=amount, baseline=baseline)
    event['pass'] = config.attribution_pass
    payload = dict(version=1, previous=head, event=event)
    _write(folder/'pending.json', dict(payload, checksum=digest(payload)))


@_optional
def published(config, publication):
    folder = config.root/_PATH
    pending = folder/'pending.json'
    if not pending.exists():
        return
    record = _read(pending)
    _require(record.pop('checksum') == digest(record) and record['previous'] == _head(folder))
    event = record['event']
    _validate(config.root, event)
    commit = None
    if publication:
        commit = publication['commit']
        _require(publication['status'] == 'pushed' and re.fullmatch('[a-f0-9]{40}|[a-f0-9]{64}', commit))
    else:
        _require(not getattr(config, 'local', {}).get('publication'))
    event.update(commit=commit, timestamp=time.time())
    head = digest(record)
    _write(folder/(head+'.json'), record)
    _write(folder/'latest.json', dict(head=head))
    pending.unlink()


def events(config, run=None):
    """Read only the hash-linked history of the current installed production snapshot."""
    folder = config.root/_PATH
    result, seen = [], set()
    try:
        head = _head(folder)
        while head:
            row = _load(folder, head)
            event = row['event']
            if not seen:
                _validate(config.root, event)
            identity = digest([event['program_sha256'], event['inputs']])
            _require(identity == event['id'] and identity not in seen and len(seen) < 4096)
            seen.add(identity)
            if run is None or run == event['run']:
                result.append(event)
            head = row['previous']
    except Exception:
        return []
    return result[::-1]
