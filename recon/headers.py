"""Apply one reviewed header under the coordinator run lock.

apply_header(config, path) reads {header, before_sha256, proposal, units}.
The digest is null for a new header. The proposed file is under state/.
Each {program, profile, experiment, unit, symbol} selects one mapped source
and an original function to check. Every mapped source must be supplied.
Neither a worker suggestion nor the existence of a request applies a change.
"""
import hashlib
import json
import re

from . import assessment, build, comparison, journal
from .config import ReconError
from .util import digest, dumps, file_hash


def _require(condition, message):
    if not condition:
        raise ReconError('header: '+message)


def _path(root, name):
    path = build.tree_path(root, name)
    _require(path.resolve() == path and (not path.exists() or
             path.is_file() and path.stat().st_nlink == 1), 'expected a regular file without links')
    return path


def _inventory(root):
    """Scan descriptions, not old dependency files. A new header may shadow an include."""
    files, units = {}, {}
    for path in sorted((root/'targets').glob('*/build.json')):
        program = path.parent.name
        data = _path(root, path.relative_to(root).as_posix()).read_bytes()
        files[program] = hashlib.sha256(data).hexdigest()
        description = build.validate_description(json.loads(data))
        for key, row in description['units'].items():
            if row['kind'] == 'source' and row['source']:
                units[program, key] = row['source']
    return files, units


def _selection(rows):
    _require(isinstance(rows, list) and rows, 'supply every mapped source unit')
    selected = {}
    for row in rows:
        _require(isinstance(row, dict) and set(row) == {'program', 'profile', 'experiment', 'unit', 'symbol'}
                 and all(isinstance(v, str) and v for v in row.values()), 'invalid unit selection')
        key = row['program'], row['unit']
        _require(key not in selected, 'duplicate unit selection')
        selected[key] = row
    return selected


def _summary(result):
    _require(result['unit_state'] in ('complete', 'incomplete') and result['state'] in ('exact', 'different'),
             'unverified comparison: '+result.get('diagnostics', '')[:512])
    return dict(state=result['state'], unit_state=result['unit_state'], object_sha256=result['object_sha256'],
                source_sha256=result['source_sha256'], dependencies=result['dependencies'],
                facts_sha256=digest(result['facts']), facts=result['facts'])


def _receipts(root):
    for path in sorted((root/'results/headers').glob('*.json')):
        receipt = json.loads(_path(root, path.relative_to(root).as_posix()).read_bytes())
        _require(isinstance(receipt, dict) and receipt.get('version') == 2 and
                 isinstance(receipt.get('applied'), bool) and isinstance(receipt.get('units'), list)
                 and receipt['units'], 'invalid header receipt '+path.name)
        yield path, receipt


def accepted_units(root):
    """Preserve facts established by every completed edit, even after later edits."""
    for path, receipt in _receipts(root):
        if receipt['applied']:
            for row in receipt['units']:
                after = row.get('after') if isinstance(row, dict) else None
                _require(isinstance(after, dict) and isinstance(after.get('facts'), list)
                         and after.get('facts_sha256') == digest(after['facts']),
                         'invalid header facts in '+path.name)
                yield path, row


def refuse_pending_header(root, *, resume=None):
    for path, receipt in _receipts(root):
        _require(receipt['applied'] or path == resume, 'pending header integration '+path.name)


def apply_header(config, path):
    """Caller holds journal.run_lock. Replay after interruption rechecks the current tree."""
    root = config.root
    request = config.path(path)
    doc = json.loads(request.read_bytes())
    _require(isinstance(doc, dict) and set(doc) == {'header', 'before_sha256', 'proposal', 'units'},
             'expected header, before_sha256, proposal and units')
    name, expected = doc['header'], doc['before_sha256']
    header = _path(root, name)
    _require(name.startswith(('src/', 'include/')) and header.suffix.lower() in ('.h', '.hh', '.hpp', '.hxx', '.inl'),
             'expected a header under src/ or include/')
    _require(expected is None or isinstance(expected, str) and re.fullmatch('[0-9a-f]{64}', expected),
             'expected a preimage SHA-256 or null')
    proposal = _path(root, doc['proposal'])
    _require(doc['proposal'].startswith('state/') and proposal.is_file() and proposal.stat().st_size <= 1024*1024,
             'expected a proposed header under state/ of at most 1 MiB')
    content = proposal.read_bytes()
    comparison.style(content.decode('utf-8'), header=True)
    after_hash = hashlib.sha256(content).hexdigest()
    _require(expected != after_hash, 'proposal would not change the header')
    key = digest([doc, after_hash])
    receipt_name = 'results/headers/'+key+'.json'
    receipt = _path(root, receipt_name)
    current = journal.content(header)
    replay = current == after_hash and receipt.is_file()
    _require(current == expected or replay, 'header preimage changed')
    _require(not (root/'state/journal.json').exists(), 'another integration is unfinished')
    refuse_pending_header(root, resume=receipt)
    for session in (root/'state/loops').glob('*.json'):
        _require(not json.loads(session.read_bytes()).get('pending'), 'pending function integration '+session.name)
    journal.refuse_dirty(root)
    files, sources = _inventory(root)
    selected = _selection(doc['units'])
    _require(selected.keys() == sources.keys(), 'select exactly all mapped source units')
    # Removing a source mapping must not silently remove its verified facts
    # from the set of units checked on a shared edit.
    for path, row in accepted_units(root):
        _require((row['program'], row['unit']) in sources, 'missing source mapping for '+path.name)
    for path in (root/'results/functions').glob('*.json'):
        row = json.loads(path.read_bytes())['identity']
        _require((row['program'], row['unit']) in sources, 'missing source mapping for '+path.name)
    guards, records = {}, []
    used = False
    for identity, task in sorted(selected.items()):
        unit = comparison.Unit(config, task)
        profile = unit.profile
        _require((unit.program, unit.unit) == identity and unit.source == sources[identity] and
                 profile['status'] == 'validated', 'expected a validated profile for the mapped source')
        if current is not None:
            _require(not any(header.samefile(root/p) for p in profile['pins']),
                     'proposed edit would invalidate a pinned calibration input')
        scope = (unit.program, task['profile'], task['experiment'])
        guard = guards.setdefault(scope, unit)
        _require(guard.profile['fingerprint'] == profile['fingerprint'] and guard.inputs == unit.inputs,
                 'changed inputs during rebuild')
        record = dict(unit.identity, options=profile['spec'], toolchain=profile['identity'],
                      compiler_sha256=profile['compiler_sha256'], experiment=task['experiment'])
        if not replay:
            before = unit.measure()
            unit.check_baseline(before)
            record['before'] = _summary(before)
        after = unit.measure() if replay else unit.measure({name: content})
        if replay:
            unit.check_baseline(after)
        record['after'] = _summary(after)
        consumed = any(isinstance(d, dict) and d['path'] == '/checkout/'+name and d['sha256'] == after_hash
                       for d in after['dependencies'].values())
        used |= consumed
        if not replay:
            lost = assessment.regressions(before, after)
            if lost:
                raise ReconError(f'header: regression in {unit.program} {unit.unit}: '+lost[0][:512])
            _require(before['source_sha256'] == after['source_sha256'], 'source changed during rebuild')
            _require(consumed or record['before'] == record['after'], 'unrelated unit changed during rebuild')
        records.append(record)
    _require(used, 'no mapped unit used the proposed header')
    from .auto_promote import PROGRAM, preserve_joint
    production = next((u for u in guards.values() if u.program == PROGRAM), None)
    if production:
        expected = {r['unit']: r['after']['object_sha256'] for r in records if r['program'] == PROGRAM}
        preserve_joint(production, {name: content}, expected)
    evidence = dict(version=2, header=name, before_sha256=expected, after_sha256=after_hash,
                    descriptions=files, units=records)
    for guard in guards.values():
        guard.check_inputs()
    _require(_inventory(root)[0] == files and json.loads(request.read_bytes()) == doc
             and file_hash(_path(root, doc['proposal'])) == after_hash, 'request or build mapping changed')
    journal.refuse_dirty(root)
    if receipt.exists():
        saved = json.loads(receipt.read_bytes())
        applied = saved.pop('applied')
        check = saved
        if replay:
            saved_units = []
            for row in saved['units']:
                _require(isinstance(row, dict) and 'before' in row, 'invalid receipt unit')
                saved_units.append({k: v for k, v in row.items() if k != 'before'})
            check = dict(saved, units=saved_units)
        _require(check == evidence, 'stale comparison receipt')
        evidence = saved
    else:
        _require(not replay, 'missing comparison receipt')
        # Record the proposed bytes before touching the tree. A pending
        # receipt blocks other integrations until this request is replayed.
        applied = False
        journal.generated(root, receipt_name, dumps(dict(evidence, applied=False)).encode())
    _require(journal.content(_path(root, name)) == current, 'foreign header edit')
    if not replay:
        journal.generated(root, name, content)
    if not applied:
        _require(journal.content(_path(root, name)) == after_hash, 'header changed before receipt')
        journal.generated(root, receipt_name, dumps(dict(evidence, applied=True)).encode())
    return dict(status='already-applied' if replay else 'applied', header=name, after_sha256=after_hash,
                receipt=receipt_name, units=len(records))
