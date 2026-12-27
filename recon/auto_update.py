"""Install the measured corpus between supervisor passes, under the coordinator lock."""
from copy import copy
import csv
from hashlib import sha256
import io
import json
import time

from . import auto_advance, auto_commit, auto_dashboard, bulk, bulk_install, bulk_progress, headers
from . import publish_git as git
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest, file_hash, staged_writes


RECORD = 'state/auto-source-update.json'
CORPUS = 'state/auto-source-corpus.json'
LEDGER = bulk.RESULTS+'/functions.csv'
SUMMARY = bulk.RESULTS+'/summary.json'


class Paused(Exception):
    pass


def _read(root):
    path = auto_commit._file(root, RECORD)
    if not path.exists():
        return dict(version=1)
    record = json.loads(path.read_bytes())
    git._require(record.pop('checksum', None) == digest(record) and record['version'] == 1,
                 'invalid source update checkpoint')
    return record


def _save(root, record):
    atomic_json(auto_commit._file(root, RECORD), dict(record, checksum=digest(record)))


def pending(config):
    """Only the recorded local chain for the configured destination may be ahead."""
    delivery = _read(config.root).get('delivery')
    if delivery and delivery['destination'] == getattr(config, 'local', {}).get('publication'):
        return delivery['chain']
    return ()


def delivered(root, chain):
    """An ordinary accepted child can also deliver a pending bulk update."""
    record = _read(root)
    if record.get('delivery', {}).get('chain') == chain:
        delivery = record.pop('delivery')
        _report(root, record, 'pushed', commit=chain[-1], **delivery['counts'])


def _corpus(name):
    return (name in (LEDGER, SUMMARY, bulk.RESULTS+'/joined.json', bulk.RESULTS+'/placeholders.json')
            or name.startswith(bulk.RESULTS+'/edits/') and name.endswith('.json'))


def _inputs(root):
    """Only the bulk stage's generated records may already differ from HEAD."""
    files = {}
    for name in git.changes(root):
        git._require(_corpus(name), 'review existing edits in the source update paths')
        files[name] = file_hash(auto_commit._file(root, name))
    return files


def _start(root, record, destination, parent, files):
    # The ordinary bulk pass writes accepted edits under results/. Keep their
    # preimages independently of Git until the next bulk pass can reuse them.
    backup = {n: git._read(root, n, h).decode() for n, h in files.items()}
    atomic_json(auto_commit._file(root, CORPUS), backup)
    work = record['work'] = dict(destination=destination, parent=parent, before=files, files=files.copy())
    _save(root, record)
    return work


def resume_corpus(config):
    """Reinstate accepted work only when the bulk stage needs its inputs again."""
    root = config.root
    record = _read(root)
    if not (saved := record.get('parked')):
        return
    backup = json.loads(auto_commit._file(root, CORPUS).read_bytes())
    git._require({n: sha256(data.encode()).hexdigest() for n, data in backup.items()} == saved['files']
                 and all(_corpus(n) for n in backup), 'changed saved bulk edits')
    git._require(not git._git(root, 'diff', '--name-only', '-z', saved['parent'], 'HEAD', '--', bulk.RESULTS),
                 'committed bulk inputs changed while accepted work was saved')
    current = _inputs(root)
    for name in backup.keys() & current.keys():
        git._require(current[name] == saved['files'][name] or name in (LEDGER, SUMMARY),
                     'conflicting saved bulk edit')
    with staged_writes(root/'state', (root/bulk.RESULTS,)):
        for name in sorted(backup.keys() - current.keys()):
            atomic_bytes(auto_commit._file(root, name), backup[name].encode())
    del record['parked']
    _save(root, record)


def _report(root, record, status, **fields):
    report = record['last'] = dict(status=status, **fields)
    _save(root, record)
    log('Source update', status, report.get('reason', report.get('commit', '')), flush=True)
    return report


def _rollback(root, record):
    work = record['work']
    # A second interruption can find any subset already restored. Never
    # remove an unrelated addition, or overwrite edits made after the stop.
    for name in git.changes(root, ignored=True).keys() & work['files'].keys():
        path = auto_commit._file(root, name)
        actual = file_hash(path) if path.is_file() else None
        git._require(actual in (work['before'].get(name), work['files'][name]),
                     'source update output edited during rollback')
    git.restore(root, work['parent'], work['files'])
    record['parked'] = dict(parent=work['parent'], files=work['before'])
    del record['work']


def _attached(root, record):
    work = record['work']
    commit, parent = work['commit'], work['parent']
    old = record.get('delivery', {})
    chain = old.get('chain', [])
    if old.get('destination') != work['destination'] or not chain or chain[-1] != parent:
        chain = [parent]
    record['delivery'] = dict(destination=work['destination'], chain=[*chain, commit], sending=True,
                              counts=work['counts'])
    record.pop('rejected', None)
    del record['work']
    _save(root, record)


def _send(config, record):
    root = config.root
    delivery = record['delivery']
    chain = delivery['chain']
    fields = dict(commit=chain[-1], **delivery['counts'])
    if auto_advance._paused(config):
        return _report(root, record, 'pending', reason='pause file', **fields)
    try:
        git._require(pending(config) == chain, 'source update destination changed')
        git.push(root, **delivery['destination'], parents=chain[:-1], commit=chain[-1])
    except Exception as error:
        # The next update delivers the entire chain, with no network
        # preflight on intervening passes.
        delivery['sending'] = False
        return _report(root, record, 'pending', reason=str(error), **fields)
    del record['delivery']
    return _report(root, record, 'pushed', **fields)


def recover(config, enabled, *, status='interrupted', reason='unfinished installation restored'):
    """Resolve the ref/checkout boundary before the ordinary publication preflight."""
    root = config.root
    record = _read(root)
    if work := record.get('work'):
        head = git._line(root, 'rev-parse', '--verify', 'HEAD')
        if head == work.get('commit'):
            git.sync_update(root, work['parent'], head)
            _attached(root, record)
        else:
            _rollback(root, record)
            if 'rejection' in work:
                return _report(root, record, 'rejected', reason=work['rejection'], **work['counts'])
            return _report(root, record, status, reason=reason)
    if enabled and record.get('delivery', {}).get('sending'):
        return _send(config, record)
    return record.get('last')


def _addresses(data):
    reader = csv.DictReader(io.StringIO(data.decode(), newline=''))
    git._require(reader.fieldnames and 'address' in reader.fieldnames, 'invalid bulk ledger')
    return {int(row['address'], 16) for row in reader}


def _previous(root, parent):
    if not git._git(root, 'ls-tree', parent, '--', LEDGER):
        return set(), int(git._line(root, 'log', '-1', '--format=%ct', parent))
    when = git._line(root, 'log', '-1', '--format=%ct', parent, '--', LEDGER)
    return _addresses(git._git(root, 'cat-file', 'blob', parent+':'+LEDGER)), int(when)


def _due(current, settings, previous, when):
    new = len(current-previous)
    return new > 0 and (new >= settings['bulk_publish_min_exact']
                        or (time.time()-when)/3600 >= settings['bulk_publish_hours'])


def _stamp(config, files, addresses):
    # Rebuilding can change object hashes without changing any source or
    # exact address. An accepted edit matters even with identical coverage.
    tree = bulk.folder(config, 'tree.json')
    edits = {n: h for n, h in files.items() if _corpus(n) and n not in (LEDGER, SUMMARY)}
    return digest([bulk.read(tree, {}).get('stamp'), sorted(addresses), edits])


def _attempt(config, record):
    root = config.root
    destination = config.local['publication']
    settings = config.data['run']
    parent = git.base(root, **destination, pending=pending(config))
    previous, when = _previous(root, parent)
    if 'parked' in record:
        if (record.get('last', {}).get('status') == 'rejected' and not _inputs(root)):
            return record['last']
        resume_corpus(config)
        del record['parked']
    path = auto_commit._file(root, LEDGER)
    current = _addresses(path.read_bytes()) if path.is_file() else set()
    if not _due(current, settings, previous, when):
        return record.get('last')
    git.clean(root, ['third_party'])
    headers.refuse_pending_header(root)
    git._require(not any(json.loads(p.read_bytes()).get('pending') for p in (root/'state/loops').glob('*.json')),
                 'pending function integration')
    files = _inputs(root)
    work = _start(root, record, destination, parent, files)
    stamp = _stamp(config, files, current)
    if stamp in record.get('rejected', ()):
        _rollback(root, record)
        _save(root, record)
        return record['last']

    def checkpoint(phase, snapshot=None):
        if auto_advance._paused(config):
            raise Paused('pause file')
        if snapshot is not None and not _due(snapshot.exact.keys(), settings, previous, when):
            raise ReconError('fresh corpus measurement no longer qualifies for publication')
        if announce := getattr(config, 'automatic_phase', None):
            announce(phase)

    def observe(outputs):
        existing = git.changes(root, ignored=True)
        git._require(not (outputs.keys() - work['files'].keys()) & existing.keys(),
                     'existing edits to a source update output')
        work['files'].update(outputs)
        _save(root, record)

    checkpoint('checking published measurement')
    before = bulk_progress.baseline(config)
    checkpoint('measuring bulk corpus')
    view = copy(config)
    view.bulk_outputs = observe
    result = bulk_install.apply(view, checkpoint=checkpoint)
    failed = result['installed']['failed']
    if failed:
        raise ReconError('installed build failed for '+', '.join(failed))
    checkpoint('measuring installed source and refreshing progress')
    after = bulk_progress.refresh(view, observe)
    counts = work['counts'] = bulk_progress.comparison(before, after)
    lost, maximum = counts['lost'], settings['bulk_publish_max_loss']
    if lost > maximum:
        record['rejected'] = [stamp, _stamp(config, work['files'], _addresses(path.read_bytes()))]
        reason = work['rejection'] = f'lost {lost} exact functions, maximum {maximum}'
        _save(root, record)
        _rollback(root, record)
        return _report(root, record, 'rejected', reason=reason, **counts)
    checkpoint('committing measured source')
    bulk_progress.remember(root, after)
    commit = work['commit'] = git.prepare_update(root, parent, work['files'], bulk_progress.message(counts))
    _save(root, record)
    git._require(git.base(root, **destination, pending=pending(config)) == parent, 'source update parent changed')
    checkpoint('attaching measured source')
    git.attach_update(root, destination['branch'], parent, commit)
    _attached(root, record)
    return _send(config, record)


def run(config):
    """A pass has ended. No request or production transaction may overlap this step."""
    root = config.root
    if not config.data.get('run', {}).get('bulk_publish'):
        return None
    try:
        worker = getattr(getattr(config, 'class_service', None), 'thread', None)
        if (worker and worker.is_alive() or auto_advance._paused(config) or auto_advance._resume(config)
                or any((root/name).exists() for name in (auto_commit.INTENT, auto_dashboard.INTENT, 'state/journal.json'))):
            return None
        record = _read(root)
        if 'work' in record or record.get('delivery', {}).get('sending'):
            return recover(config, True)
        with staged_writes(root/'state', tuple(root/name for name in git.SCOPE)):
            return _attempt(config, record)
    except Exception as error:
        reason = str(error) or type(error).__name__
        status = 'paused' if isinstance(error, Paused) else 'failed'
        try:
            record = _read(root)
            if 'work' in record:
                return recover(config, True, status=status, reason=reason)
            return _report(root, record, status, reason=reason)
        except Exception as failure:
            reason += ' (recovery pending: '+str(failure)+')'
            log('Source update failed', reason, flush=True)
            return dict(status='failed', reason=reason)
