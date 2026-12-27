"""Read-only production totals from fresh independent match.all evidence.

A build manifest describes cached production objects. Verify its declared inputs
and receipts locally. This does not rerun the compiler's include search or
authenticate a live kit. No experimental ledger or build participates.
"""
from collections import Counter, defaultdict
from contextlib import contextmanager
from contextvars import ContextVar
from copy import deepcopy
from hashlib import sha256
import json
import os
from pathlib import Path, PurePosixPath
import re

from match import ELF
from match import all as judge

from . import build
from .config import ReconError
from .util import digest, file_hash


_STATES = ('exact', 'near', 'todo', 'library')
_VERDICTS = ('complete', 'different', 'unverified', 'failed', 'no source', 'library')
_TREES = ('src', 'include', 'third_party')
_REPLAY = ContextVar('production_replay', default=None)


@contextmanager
def publication():
    """Keep at most one joint measurement for the lifetime of an applying command."""
    replay = {}
    token = _REPLAY.set(replay)
    try:
        yield
    finally:
        replay.clear()
        _REPLAY.reset(token)


def _key(program, original, rows, sources, mapping):
    # match.all treats absent source records as 'no source'. The staged
    # build omits those rows, the installed manifest spells them out.
    # Keep object order, unit identity, options, toolchain and dependencies.
    objects = []
    for row in rows:
        if row['status'] == 'no source' and row['kind'] == 'source' and not row['object']:
            continue
        status = 'built' if row['status'] == 'cached' else row['status']
        objects.append((row['unit'], row['kind'], status, row['sha256'], row['option_set'],
                        row['identity'], row.get('dependencies')))
    return digest([program, original, build.judge_hash(), sources, mapping, objects])


def proposal(program, image, rows, files, description):
    """Run the independent joint check on a fresh production staging tree."""
    pending = _REPLAY.get()
    if pending is None or files is None or description is None:
        return judge.measure(image, rows)
    pending.clear()
    sources = {p: sha256(data).hexdigest() for p, data in files.items()}
    key = _key(program, sha256(image.data).hexdigest(), rows, sources, digest(description))
    result = judge.measure(image, rows)
    # Keep a private copy of only the tables used by the dashboard, without
    # duplicating detailed joint diagnostics for the full executable.
    joint = {k: result['joint'][k] for k in ('state', 'other_objects', 'uncovered')}
    pending[key] = deepcopy(dict(ledger=result['ledger'], units=result['units'], joint=joint))
    return result


def _require(condition):
    if not condition:
        raise ValueError('invalid production evidence')


def _unique(pairs):
    result = dict(pairs)
    _require(len(pairs) == len(result))
    return result


def _document(path):
    _require(path.is_file() and not path.is_symlink())
    with path.open('rb') as stream:
        raw = stream.read(16*1024*1024+1)
    _require(len(raw) <= 16*1024*1024)
    return json.loads(raw, object_pairs_hook=_unique)


def _source_tree_empty(folder):
    if folder.is_symlink():
        return False
    if not folder.exists():
        return True

    def fail(error):
        raise error

    for base, dirs, files in os.walk(folder, onerror=fail):
        if files or any((Path(base)/d).is_symlink() for d in dirs):
            return False
    return True


def _object(root, cache, description, unit, row, directory):
    """Verify the ordinary recon.build command key, receipt and dependency bytes."""
    identity = row['identity']
    spec = description['option_sets'][row['option_set']]
    _require(identity['options'] == spec and identity['kit'] == spec['kit']
             and isinstance(identity['image'], str) and identity['image']
             and re.fullmatch('[0-9a-f]{64}', identity['rootfs']))
    source = unit['source']
    if unit['kind'] == 'library':
        library = unit['input']
        _require(not source and library.startswith('/') and '..' not in PurePosixPath(library).parts
                 and row['status'] == 'library')
        extract = ['ar', 'p', library, unit['member']] if unit.get('member') else ['cat', library]
        command = ['sh', '-c', 'exec "$@" > unit.o', 'extract', *extract]
        dependencies, source_hash = {}, ''
    else:
        _require(source.startswith('src/') and row['status'] in ('built', 'cached'))
        path = build.tree_path(root, source)
        _require(path.resolve() == path and path.is_file())
        source_hash = file_hash(path)
        for folder in spec['includes']:
            include = build.tree_path(root, folder)
            _require(include.resolve() == include and include.relative_to(root).parts[0] in _TREES)
        command = build.command(spec, source, unit.get('seed', ''))
        dependencies = row['dependencies']
        _require(dependencies['/checkout/'+source]['sha256'] == source_hash)
        for name, detail in dependencies.items():
            if detail == 'kit':
                _require('checkout' not in PurePosixPath(name).parts)
                continue
            _require(name.startswith('/checkout/'))
            resolved = (root/name.removeprefix('/checkout/')).resolve()
            _require(resolved.relative_to(root).parts[0] in _TREES
                     and detail['path'] == '/checkout/'+resolved.relative_to(root).as_posix())
        _require(build.dependency_hashes(root, dependencies) == dependencies)
    cache_key = digest(dict(identity=identity, command=command, source=source))
    folder = cache/row['unit'].replace(':', '-')/cache_key
    obj = folder/'unit.o'
    _require((directory/row['object']) == obj and obj.resolve() == obj and obj.is_file())
    _require(_document(folder/'receipt.json') == dict(source=source_hash, dependencies=dependencies,
                                                      sha256=row['sha256']))
    # Check the installed bytes even when reusing a joint measurement.
    _require(file_hash(obj) == row['sha256'])


def _inputs(root, program, image, original_hash, manifest):
    records = {build.record_key(s): s.name for s in image.symtab if s.kind == 4}
    _require(records)
    target = root/'targets'/program/'build.json'
    cache = root/'cache/build'/program
    path = root/manifest if manifest is not None else cache/'manifest.json'
    description = None
    if target.exists() or target.is_symlink():
        _require(target.resolve() == target)
        description = build.validate_description(_document(target))
    mapped = {k for k, u in (description or {}).get('units', {}).items()
              if k in records and (u['source'] or u['kind'] == 'library')}
    if manifest is None and not path.exists() and not path.is_symlink():
        _require(_source_tree_empty(root/'src') and not mapped)
        return 'no-source', [], path.parent

    data = _document(path)
    _require(data['program_sha256'] == original_hash and type(data['version']) is int)
    rows = judge.read_manifest(path, image)
    _require(data['units'] == rows and description is not None)
    _require(mapped <= {row['unit'] for row in rows})
    for row in rows:
        record = row['unit']
        unit = description['units'].get(record, dict(name=records[record], kind='source', source=''))
        option = unit.get('option_set', description['defaults'].get(build.language(unit['name']), ''))
        _require(row['kind'] == unit['kind'] and unit['name'] == records[record] and row['option_set'] == option)
        if row['object']:
            _object(root, cache, description, unit, row, path.parent)
        else:
            empty = unit['kind'] == 'source' and not unit['source']
            _require(not row['sha256'] and row['status'] == ('no source' if empty else 'failed'))
    return 'manifest', rows, path.parent


def _counts(rows, key, states):
    counts = Counter(row[key] for row in rows)
    _require(counts.keys() <= set(states))
    return dict(total=len(rows), **{s.replace(' ', '_'): counts[s] for s in states})


def _bins(spans, cells, labels):
    """Split consecutive (cumulative end, state) runs into equal byte bins."""
    total = spans[-1][0]
    bins = [dict.fromkeys(('total', *labels), 0) for _ in range(cells)]
    start = 0
    for end, state in spans:
        while start < end:
            index = start*cells//total
            stop = min(end, ((index+1)*total+cells-1)//cells)
            bins[index][state] += stop-start
            bins[index]['total'] += stop-start
            start = stop
    return bins


def _coverage(ledger, libraries, cells, sections=None, *, exact_ranges=None):
    """Sweep function bytes and optional half-open executable section ranges.

    A byte is exact or library-covered only by unanimous covering rows. An
    unresolved alias or mixed library/source range stays todo. Count starts
    separately, including aliases and zero-sized symbols at the next byte.
    The detail heatmap excludes padding. The separate section map includes
    every executable byte, skipping address gaps between sections.
    """
    events = defaultdict(Counter)
    starts = Counter()
    for row in ledger:
        address = int(row['address'], 16)
        state = row['state']
        if state == 'library' and row['unit'] not in libraries:
            state = 'todo'
        starts[address] += 1
        events[address][state] += 1
        events[address+row['size']][state] -= 1
    edges = Counter()
    for start, end in sections or ():
        _require(0 <= start < end)
        edges[start] += 1
        edges[end] -= 1
    active = Counter()
    spans, regions = [], []
    total = previous = section_total = inside = 0
    ranks = Counter()
    for address in sorted(events.keys() | edges.keys()):
        length = address-previous
        state = 'unattributed'
        if active:
            _require(sections is None or inside)
            state = ('todo' if 'todo' in active or ('library' in active and len(active) > 1)
                     else 'near' if 'near' in active else next(iter(active)))
            if exact_ranges is not None and state == 'exact' and length:
                if exact_ranges and exact_ranges[-1][1] == previous:
                    exact_ranges[-1][1] = address
                else:
                    exact_ranges.append([previous, address])
            total += length
            spans.append((total, state))
        if inside:
            section_total += length
            regions.append((section_total, state))
        ranks[total] += starts[address]
        inside += edges[address]
        _require(inside in (0, 1))
        active.update(events[address])
        active = +active
        previous = address
    _require(total > 0)
    heatmap = _bins(spans, cells, ('symbols', *_STATES))
    for rank, count in ranks.items():
        heatmap[min(rank*cells//total, cells-1)]['symbols'] += count
    counts = {s: sum(c[s] for c in heatmap) for s in _STATES}
    detail = dict(total=total, **counts), heatmap
    if sections is None:
        return detail
    return (*detail, _bins(regions, 128, (*_STATES, 'unattributed')))


def _tables(image):
    """Only defined, file-backed named table addresses. No score in match.all."""
    tables = set()
    for s in image.symtab:
        if not 0 < s.section < len(image.sections):
            continue
        sec = image.section(s.section)
        valid = sec.kind == 1 and sec.address <= s.value <= s.value+s.size <= sec.address+sec.size
        if s.kind == 2:
            _require(valid and sec.flags & 6 == 6)
        if (s.kind == 1 and valid and sec.flags & 2 and s.name.startswith('_ZTV')
                and s.size >= 12 and not (s.size | s.value) % 4):
            tables.add(s.value)
    return dict(total=len(tables), exact=None) if tables else None


def measure(config, program, manifest=None, cells=256):
    """Aggregate one production target. Disclose no input paths or raw rows."""
    reason = 'requires a supported linked ia32 executable with a full symbol table'
    try:
        _require(type(cells) is int and 1 <= cells <= 4096 and
                 re.fullmatch(r'[A-Za-z0-9_-][A-Za-z0-9_.-]*', program))
        original = config.original(program)
        image = ELF.read(original)
        _require(image.kind == 2 and len({s.table for s in image.symtab}) == 1)
        tables = _tables(image)
        original_hash = sha256(image.data).hexdigest()
        reason = 'requires an empty source tree or a current production build manifest and receipts'
        inputs = _inputs(config.root, program, image, original_hash, manifest)
        source, rows, directory = inputs
        reason = 'failed the independent object and joint checks'
        result = None
        pending = _REPLAY.get()
        if pending and source == 'manifest' and manifest is None:
            from .comparison import source_inputs
            mapping = file_hash(build.description_path(config, program))
            key = _key(program, original_hash, rows, source_inputs(config.root), mapping)
            result = pending.pop(key, None)
        if result is None:
            from . import progress_parallel
            result = progress_parallel.measure(config, original, image, rows, directory)
        reason = 'inputs changed during measurement'
        _require(file_hash(original) == original_hash and
                 inputs == _inputs(config.root, program, image, original_hash, manifest))
        reason = 'has no usable function coverage'
        joint = result['joint']
        _require(joint['state'] in ('partial', 'open', 'closed'))
        reports = defaultdict(list)
        for report in joint['other_objects']:
            reports[report['object_sha256']].append(report['state'])
        libraries = {r['unit'] for r in rows if r['kind'] == 'library' and r['object']
                     and reports[r['sha256']] == ['complete']}
        functions = _counts(result['ledger'], 'state', _STATES)
        units = _counts(result['units'], 'verdict', _VERDICTS)
        # The unit table counts exact ledger rows after ownership resolution.
        # A partial unit is a subset of the existing verdicts, never a new
        # verdict inferred from the source description or worker receipts.
        built = {r['unit'] for r in rows if r['kind'] == 'source' and r['object']
                 and r['status'] in ('built', 'cached')}
        partial = sum(r['unit'] in built and r['kind'] == 'source'
                      and r['verdict'] in ('different', 'unverified') and r['functions_exact'] > 0
                      for r in result['units'])
        # Match inventory's SHF_EXECINSTR rule, including executable sections
        # without function symbols and excluding SHT_NOBITS.
        sections = [(s.address, s.address+s.size) for s in image.sections
                    if s.flags & 4 and s.kind != 8 and s.size]
        tracking = manifest is None and pending is not None and getattr(config, 'attribution_run', None)
        observe = getattr(config, 'production_measurement', None)
        intervals = [] if tracking or observe else None
        coverage, heatmap, regions = _coverage(result['ledger'], libraries, cells, sections, exact_ranges=intervals)
        summary = dict(authority='match.all', input=source, program_sha256=original_hash,
                       functions=functions, units=units, partial_units=partial,
                       bytes=coverage, heatmap=heatmap, regions=regions,
                       joint=dict(state=joint['state'], uncovered=len(joint['uncovered'])), vtables=tables)
        if observe:
            observe(image, result['ledger'], intervals, summary)
        if tracking:
            from . import auto_attribution_production
            auto_attribution_production.capture(config, program, image, result['ledger'], intervals, summary)
        return summary
    except (OSError, ValueError, LookupError, TypeError, RuntimeError, ReconError):
        raise ReconError('Production measurement '+reason+'.') from None
