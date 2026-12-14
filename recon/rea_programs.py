"""Pinned program inventory and resumable, serial Ghidra checkpoint preparation."""
from collections import Counter, defaultdict
from hashlib import sha256
import json
from pathlib import Path
import re
import struct
import subprocess
import sys

from . import build, extract, inventory, rea
from .config import ReconError
from .output import status
from .util import atomic_json, file_hash


_SHA = re.compile('[0-9a-f]{64}')
_PEER = re.compile(r'[a-zA-Z0-9_]+_r\.(?:dll|exe)', re.I)
_TYPES = {'windows': ('PE', 32, 332), 'editor': ('PE', 32, 332),
          'linux_ia32': ('ELF', 32, 3), 'linux_amd64': ('ELF', 64, 62)}
_INVALID = (OSError, ValueError, TypeError, KeyError, AttributeError, IndexError, OverflowError,
            RecursionError, struct.error, ReconError)


def _require(test, reason):
    if not test:
        raise ReconError('analysis: '+reason)


def checkpoint(root, sha):
    """Return one verified stock checkpoint. An interrupted import without a manifest is pending."""
    _require(isinstance(sha, str) and _SHA.fullmatch(sha), 'invalid checkpoint identity')
    try:
        folder = build.tree_path(Path(root).resolve(), 'cache/analysis/'+sha)
        _require(folder.resolve() == folder, 'linked checkpoint directory')
        if not folder.exists():
            return None
        records = []
        for profile in sorted(folder.iterdir()):
            if not _SHA.fullmatch(profile.name):
                continue
            marker = profile/'current.json'
            _require(marker.resolve() == marker, 'linked checkpoint manifest')
            if not marker.exists():
                continue
            _require(marker.is_file() and marker.stat().st_size <= 64*1024, 'invalid checkpoint manifest')
            data = json.loads(marker.read_bytes())
            source = data['source']
            _require(data['version'] == 2 and data['target_sha256'] == sha and _SHA.fullmatch(data['base_profile_digest'])
                     and source['kind'] == 'initial-analysis' and _SHA.fullmatch(source['sha256'])
                     and re.fullmatch(r'program-[0-9a-f-]+\.gzf', source['file']), 'invalid checkpoint metadata')
            archive = profile/source['file']
            _require(archive.resolve() == archive and archive.is_file() and archive.stat().st_nlink == 1
                     and archive.stat().st_size > 0 and file_hash(archive) == source['sha256'],
                     'missing or changed checkpoint archive')
            records.append(dict(version=2, target_sha256=sha, profile=profile.name,
                                base_profile_digest=data['base_profile_digest'],
                                source=dict(file=source['file'], kind=source['kind'], sha256=source['sha256'],
                                            size=archive.stat().st_size)))
        _require(len(records) <= 1, 'ambiguous checkpoint profiles')
        return records[0] if records else None
    except ReconError:
        raise
    except _INVALID:
        raise ReconError('analysis: unreadable checkpoint') from None


def _fallback(root, size, sha):
    """Only a byte-identical regular file in the local originals cache can stand in."""
    cache = root/'cache/originals'
    if cache.resolve() != cache or not cache.is_dir():
        return
    for path in sorted(cache.rglob('*')):
        try:
            if (path.is_file() and path.resolve() == path and path.stat().st_size == size
                    and file_hash(path) == sha):
                return path
        except OSError:
            continue


def _resolve(config, row, peer):
    try:
        if peer:
            folder = config.original_folder('editor')
            path = folder/row['file'] if folder is not None else None
        else:
            path = config.original(row['program'])
    except (OSError, ReconError):
        # An editor lookup can reject a changed existing file. Do not hide
        # that mismatch by substituting another copy from the originals cache.
        try:
            folder = config.original_folder(row['root'])
        except (OSError, ReconError, AttributeError):
            folder = None
        path = folder/row['file'] if folder is not None else None
        if path is not None and (path.exists() or path.is_symlink()):
            row.update(state='mismatch', reason='configured input failed validation')
            return
    if path is None or not (path.exists() or path.is_symlink()):
        path = _fallback(config.root, row['size'], row['sha256'])
        if path is None:
            row.update(state='missing', reason='pinned original unavailable')
            return
        row['input'] = 'cache'
    else:
        row['input'] = 'configured'
    if path.is_symlink() or not path.is_file() or path.stat().st_size != row['size']:
        row.update(state='mismatch', reason='unexpected input type or size')
        return
    data = inventory.read_binary(path)
    if data is None:
        row.update(state='unsupported', reason='expected an ELF or PE image')
        return
    if sha256(data).hexdigest() != row['sha256']:
        row.update(state='mismatch', reason='input digest differs from pin')
        return
    meta = inventory.metadata(data)
    if (tuple(meta.get(k) for k in ('format', 'bits', 'machine')) != _TYPES[row['root']]
            or not meta.get('code_section_bytes')):
        row.update(state='unsupported', reason='incompatible executable format or no code')
        return
    row['state'] = 'pending'
    return path


def _pin(config, row, spec, reference, locks, peer):
    root, name = spec['root'], spec['file']
    row.update(root=root, file=name, group='editor-reference' if peer else 'editor' if root == 'editor' else 'retail')
    if root not in _TYPES:
        row.update(state='unsupported', reason='unsupported program root')
        return
    fmt, bits, machine = _TYPES[root]
    row.update(format=fmt, bits=bits)
    pins = locks.get(root, {})
    if peer:
        size, sha = pins[name]
    else:
        entries = reference[root, inventory.name_key(config.data.get('inventory', {}), root, name)]
        if len(entries) != 1:
            row.update(state='unpinned', reason='missing or ambiguous inventory identity')
            return
        entry = entries[0]
        if entry['class'] != 'reconstruct':
            row['group'] = 'auxiliary'
        size, sha = int(entry['size']), entry['sha256']
        if _SHA.fullmatch(sha):
            row.update(size=size, sha256=sha)
        if (entry['format'] != fmt or entry['bits'] != str(bits) or not int(entry['code_sections'])
                or entry['resource_only'] == 'true'):
            row.update(state='unsupported', reason='not a supported code image')
            return
        settings = config.data.get('inventory', {})
        matches = [pair for filename, pair in (pins or {}).items()
                   if inventory.name_key(settings, root, filename) == inventory.name_key(settings, root, name)]
        if pins is None or ((root == 'editor' or matches) and matches != [(size, sha)]):
            row.update(state='mismatch', reason='source lock and inventory disagree')
            return
        identity = build.tree_path(config.root, 'targets/'+row['program']+'/identify.json')
        if identity.exists() or identity.is_symlink():
            _require(identity.resolve() == identity and identity.is_file(), 'invalid identification report')
            report = json.loads(identity.read_bytes())
            expected = dict(program=row['program'], format=fmt, bits=bits, machine=machine, size=size, sha256=sha)
            if not all(report.get(k) == value for k, value in expected.items()):
                row.update(state='mismatch', reason='identification and inventory disagree')
                return
    if not _SHA.fullmatch(sha) or not 0 < size <= inventory.MAX_BINARY_SIZE:
        row.update(state='unpinned', reason='invalid file size or digest pin')
        return
    row.update(size=size, sha256=sha)
    return _resolve(config, row, peer)


def images(config, programs=None):
    """Yield a public-safe descriptor plus a private verified local path or None."""
    reference = defaultdict(list)
    for entry in inventory.read_reference(config) or ():
        root = entry['root']
        key = inventory.name_key(config.data.get('inventory', {}), root, entry['file'])
        reference[root, key].append(entry)
    locks = {}
    for root, source in (('editor', 'editor'), ('windows', 'patch150')):
        lock = config.root/'targets/sources'/(source+'.lock')
        if lock.exists():
            try:
                locks[root] = extract.read_lock(lock)
            except _INVALID:
                locks[root] = None
    configured = config.data.get('programs', {})
    peers = {'editor-reference-'+name.lower(): dict(root='editor', file=name)
             for name in locks.get('editor') or {} if _PEER.fullmatch(name)}
    _require(not peers.keys() & configured.keys(), 'ambiguous editor reference ID')
    population = configured | peers
    if isinstance(programs, str):
        programs = [programs]
    selected = list(dict.fromkeys(programs)) if programs is not None else list(population)
    _require(selected and all(name in population for name in selected), 'unknown or empty program selection')
    for program in selected:
        row = dict(program=program, group='auxiliary', sha256=None)
        try:
            path = _pin(config, row, population[program], reference, locks, program in peers)
        except _INVALID:
            row.update(state='mismatch', reason='invalid input or identity metadata')
            path = None
        yield row, path


def _prepare(config, path, row):
    sha = row['sha256']
    args = ['list-procedures', str(path), '--filter-output', 'operation,subject,provider,evidence_id', '--no-retain']
    result = rea.query(config, path, sha, args)
    _require(result['operation'] == 'list_procedures' and result['provider']['id'] == 'ghidra'
             and result['subject']['identity']['sha256'] == sha
             and re.fullmatch('ev_[0-9a-f]{64}', result['evidence_id']) and file_hash(path) == sha,
             'wrong analysis result')
    saved = checkpoint(config.root, sha)
    _require(saved is not None, 'no persistent checkpoint')
    row.update(state='prepared', checkpoint=saved, evidence_id=result['evidence_id'])


def _failures(marker):
    """Scheduling only. Failed imports must not starve later programs across invocations."""
    if not marker.exists():
        return 0
    try:
        if marker.resolve() == marker and marker.is_file() and marker.stat().st_size <= 128:
            count = json.loads(marker.read_bytes())
            if type(count) is int and 0 <= count <= 10**9:
                return count
    except _INVALID:
        pass
    return 0


def run(config, *, programs=None, limit=0, cancel=None):
    """Attempt at most limit distinct pending images. Inventory mode never starts REA."""
    _require(type(limit) is int and limit >= 0, 'expected a nonnegative analysis limit')
    rows, unique, pending = [], {}, []
    for row, path in images(config, programs):
        rows.append(row)
        if path is None:
            continue
        sha = row['sha256']
        if sha in unique:
            row.update(state='duplicate', duplicate_of=unique[sha]['program'])
            continue
        unique[sha] = row
        try:
            saved = checkpoint(config.root, sha)
        except ReconError as exc:
            row.update(state='invalid-cache', reason=str(exc))
            continue
        if saved is not None:
            row.update(state='cached', checkpoint=saved)
        else:
            marker = config.root/'cache/analysis'/sha/'.preparation-failures.json'
            pending.append((row, path, marker, _failures(marker) if limit else 0))
    if programs is None:
        pending.sort(key=lambda entry: (entry[3], entry[0]['size'], entry[0]['program']))
    attempted = 0
    cancelled = False
    for row, path, marker, failures in pending:
        if attempted >= limit:
            break
        if cancel is not None and cancel():
            cancelled = True
            break
        with rea._analysis_lock:
            try:
                saved = checkpoint(config.root, row['sha256'])
                if saved is not None:
                    row.update(state='cached', checkpoint=saved)
                    continue
                attempted += 1
                status('Preparing Ghidra checkpoint', row['program'], file=sys.stderr, flush=True)
                _prepare(config, path, row)
            except subprocess.TimeoutExpired:
                row.update(state='failed', reason='analysis timed out')
            except ReconError as exc:
                reason = str(exc) if str(exc).startswith(('analysis: ', 'configure rea.')) else 'analysis command failed'
                row.update(state='failed', reason=reason)
            except _INVALID:
                row.update(state='failed', reason='analysis or checkpoint verification failed')
            if row['state'] == 'failed':
                try:
                    if marker.resolve() == marker:
                        atomic_json(marker, failures+1)
                except OSError:
                    row['retry_order_saved'] = False
            status('Ghidra checkpoint', row['program'], row['state'], row.get('reason', ''), file=sys.stderr, flush=True)
    for row in rows:
        if 'duplicate_of' in row:
            row['result'] = unique[row['sha256']]['state']
    counts = Counter(r['state'] for r in rows)
    partial = counts.keys()-{'pending', 'cached', 'prepared', 'duplicate'}
    return dict(status='cancelled' if cancelled else 'partial' if partial else 'ok', cancelled=cancelled,
                counts=dict(counts), attempted=attempted, distinct=len(unique), rows=rows)
