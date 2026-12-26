"""One compiler-only console batch per supervised pass. Receipts never authorize publication."""
from hashlib import sha256
from pathlib import Path
import re

from match import ELF, Unusable

from . import auto, auto_console as console, auto_console_inventory, build, comparison
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest, file_hash


# A 64-property object can exceed the unit checker's data work bound.
WIDTH = 32


def batches(owners):
    """Prefer whole files, then the largest remaining disjoint groups of properties."""
    pending = []
    for key, owner in owners.items():
        rows = console.eligible(owner)
        for offset in range(0, len(rows), WIDTH):
            selected = rows[offset:offset+WIDTH]
            weight = sum(sum(row['sizes'].values()) for row in selected)
            pending.append((len(selected) != len(owner['classes']), -weight, key, offset, selected))
    return [(key, offset, rows) for _, _, key, offset, rows in sorted(pending)]


def _path(config, relative):
    path = build.tree_path(config.root, 'state/auto-console/'+relative)
    if path.resolve() != path:
        raise ReconError('linked console receipt')
    return path


# Previous automatic receipts used the same compiler, scorer and admission
# checks. Reuse them only if fresh expansion reproduces all input bytes.
_PREVIOUS = {
    'auto_console_enroll.py': '164c9b7c13c6a7eec70a3fd776f3c586c8cf8830b249210d25d701c611eb5ec8',
    'auto_console_dispatch.py': '97d40c6e97dcff94ff35ac99c10349d31a07d8701df3325fbb7cb33591cedba3',
    'auto_console_queue.py': '4fe740864c00de6fe1f4204ed5d99afaa3c4b48f5e9ac17d8ce1b7d6eb0309c3',
}


def _key(config, profile, owner, offset, selected, *, previous=False):
    modules = Path(__file__).parent.glob('auto_console*.py')
    rules = {path.name: file_hash(path) for path in modules}
    if previous:
        rules.update(_PREVIOUS)
    return digest([rules, config.data['reference']['commit'], profile, owner['unit'], owner['anchor'],
                   len(owner['classes']), offset, selected])


def _prior(config, key, owner, offset, selected):
    path = _path(config, 'queue/'+key+'.json')
    if not path.exists():
        return
    record = auto.read(path)
    if not isinstance(record, dict) or record.pop('checksum', None) != digest(record) or record.get('key') != key:
        raise ReconError('invalid console queue receipt')
    if record.get('status') == 'compile_failed':
        return record
    receipt = record.get('receipt')
    if not isinstance(receipt, str) or not re.fullmatch('[a-f0-9]{64}', receipt):
        raise ReconError('invalid console measurement id')
    report = auto.read(_path(config, receipt+'/measurement.json'))
    if (digest(report) != receipt or report['status'] != 'measured' or report['scope'] != 'private'
            or report['unit'] != owner['unit'] or report['offset'] != offset
            or report['classes'] != len(selected)
            or report['source_sha256'] != file_hash(_path(config, receipt+'/'+owner['file']))):
        raise ReconError('changed console measurement')
    return dict(report, receipt=receipt, scheduled=record.get('scheduled'))


def _save(config, key, record):
    record = dict(record, key=key, scheduled=_pass(config))
    atomic_json(_path(config, 'queue/'+key+'.json'), dict(record, checksum=digest(record)))


def _pass(config):
    run, number = getattr(config, 'attribution_run', None), getattr(config, 'attribution_pass', None)
    return [run, number] if run and number else None


def summary(records, total):
    """Count only measured, non-overlapping hook sets within this partition."""
    matches = {}
    failed = measured = classes = 0
    for report in records:
        if report['status'] == 'compile_failed':
            failed += 1
            continue
        if matches.keys() & report['matches'].keys():
            raise ReconError('repeated console hook in different batches')
        matches.update(report['matches'])
        measured += 1
        classes += report['classes']
    return dict(scope='private', batches=total, measured=measured, failed=failed, classes=classes,
                remaining=total-len(records), exact_functions=len(matches), exact_bytes=sum(matches.values()))


def scan(config, owners, profile):
    jobs = batches(owners)
    records, pending = [], []
    for unit, offset, selected in jobs:
        owner = owners[unit]
        key = _key(config, profile, owner, offset, selected)
        previous = _prior(config, key, owner, offset, selected)
        if previous:
            records.append(previous)
        else:
            pending.append((key, owner, offset, selected))
    return records, pending


def _reuse(config, image, profile, owner, offset, selected):
    key = _key(config, profile, owner, offset, selected, previous=True)
    prior = _prior(config, key, owner, offset, selected)
    if not prior or prior['status'] != 'measured':
        return
    receipt = prior.pop('receipt')
    prior.pop('scheduled')
    source = console._SOURCES[owner['anchor']]
    revision, headers = console.type_inventory.headers(config, sources=[source, 'Core/ModuleRegistry.cpp'])
    try:
        data, details = console.expand(config, image, owner, selected, headers)
    except (ValueError, KeyError):
        return
    properties = [{k: row[k] for k in ('number', 'name', 'result', 'hooks')} for row in selected]
    if (prior.get('reference') == revision == config.data['reference']['commit']
            and prior.get('program_sha256') == profile['program_sha256'] and prior.get('profile') == digest(profile)
            and prior.get('properties') == properties and prior.get('source_sha256') == sha256(data).hexdigest()
            and all(prior.get(k) == v for k, v in details.items()) and digest(prior) == receipt):
        return prior


def run(config):
    image = ELF.read(config.original(console.PROGRAM))
    profile = console.compiler_profile(config, image)
    owners = auto_console_inventory.inventory(config, image)
    records, pending = scan(config, owners, profile)
    total = len(records)+len(pending)
    if not pending:
        return dict(status='idle', **summary(records, total))
    if (current := _pass(config)) and any(r.get('scheduled') == current for r in records):
        return dict(status='recovered', **summary(records, total))
    from . import auto_advance
    if auto_advance._paused(config):
        return dict(status='paused', **summary(records, total))
    key, owner, offset, selected = pending[0]
    unit = owner['unit']
    log('Checking console properties', unit, offset, len(selected), flush=True)
    try:
        previous = _reuse(config, image, profile, owner, offset, selected)
        report = previous or console.compile_batch(config, image, owner, profile, selected, offset)
    except (comparison.CompileError, Unusable) as error:
        # A compiler rejection is stable for these inputs. SSH failures, pauses
        # and lost proofs must never consume a batch.
        report = dict(status='compile_failed', reason=str(error)[:384])
        _save(config, key, report)
        last = report
    else:
        last = dict(status='measured', receipt=digest(report))
        _save(config, key, last)
        last.update(reused=bool(previous), coverage=report['coverage'], admission=report['admission'],
                    methods=report['exact_functions'], bytes=report['exact_bytes'])
    result = dict(last, unit=unit, offset=offset, count=len(selected), **summary(records+[report], total))
    log('Console batch', unit, last['status'], result['remaining'], 'remaining', flush=True)
    return result
