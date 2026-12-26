"""Refresh ordinary production evidence after an applying command under run_lock."""
from hashlib import sha256
import json
from types import SimpleNamespace

from . import (auto_attribution_production as attribution, auto_build, auto_commit, build,
               comparison, headers, progress, progress_match)
from .auto_plan import PROGRAM
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest, file_hash


INTENT = 'state/auto-dashboard.json'
ERRORS = (ReconError, OSError, ValueError, KeyError, TypeError, RuntimeError)


def _inputs(root):
    mapping = root/'targets'/PROGRAM/'build.json'
    progress.require(mapping.resolve() == mapping, 'linked production mapping')
    return digest([comparison.source_inputs(root), file_hash(mapping) if mapping.exists() else None])


def _options(*, check=False, measure=None):
    return SimpleNamespace(check=check, measure=measure, manifest=None, image=None)


def _hash(name, data):
    if name == 'README.md':
        # Outside the generated block the text belongs to the user.
        text = data.decode()
        progress.replace(text, '')
        data = text.split(progress.START)[1].split(progress.END)[0].encode()
    return sha256(data).hexdigest()


def _current(root, name):
    path = root/name
    progress.require(path.resolve() == path and path.is_relative_to(root), 'linked dashboard output')
    progress.require(not path.exists() or path.is_file(), 'expected a regular dashboard file')
    return _hash(name, path.read_bytes()) if path.exists() else None


def _snapshot(root):
    folder = root/'docs/progress'
    progress.require(folder.resolve() == folder, 'linked dashboard directory')
    files = ['README.md', *(p.relative_to(root).as_posix() for p in folder.glob('*'))]
    return {name: _current(root, name) for name in files if not (root/name).is_dir()}


def _publish(root, before, files):
    # With data.json first, any interrupted render can be reproduced offline.
    for name in sorted(files, key=lambda key: key != progress.DATA):
        data = files[name]
        progress.require(_current(root, name) == before.get(name), 'edited dashboard file '+name)
        if name == 'README.md':
            progress.require(progress.replace((root/name).read_bytes().decode(), '') == progress.replace(data.decode(), ''),
                             'README.md changed while rendering')
        atomic_bytes(root/name, data)


def _preflight(config, path):
    root = config.root
    progress.require(path.resolve() == path, 'linked dashboard intent')
    before = _snapshot(root)
    inputs = _inputs(root)
    recovered = None
    if path.exists():
        pending = json.loads(path.read_bytes())
        progress.require(isinstance(pending, dict) and pending.pop('checksum', None) == digest(pending)
                         and isinstance(pending.get('inputs'), str), 'invalid dashboard intent')
        inputs = pending['inputs']
        if 'outputs' in pending:
            # Never write bytes or paths supplied by private state. Re-render
            # from the committed public data and require the planned hashes.
            outputs, previous = pending['outputs'], pending['previous']
            progress.require(isinstance(outputs, dict) and isinstance(previous, dict)
                             and isinstance(pending.get('measured'), str), 'invalid dashboard outputs')
            progress.require(all(before.get(k) in (previous.get(k), v) for k, v in outputs.items()),
                             'edited dashboard file during interrupted refresh')
            if before.get(progress.DATA) == outputs.get(progress.DATA, previous.get(progress.DATA)):
                def finish(files):
                    remaining = {k: v for k, v in outputs.items() if before.get(k) != v}
                    progress.require({k: _hash(k, v) for k, v in files.items()} == remaining,
                                     'interrupted dashboard no longer reproducible')
                    _publish(root, before, files)

                report = progress.run(config, _options(), publish=finish)
                inputs = pending['measured']
                recovered = dict(status='recovered', program=PROGRAM, changed=report['changed'])
                before = _snapshot(root)
    dirty = progress.run(config, _options(check=True))['changed']
    progress.require(not dirty, 'edited or stale dashboard files '+', '.join(dirty))
    progress.require(before == _snapshot(root), 'dashboard changed during preflight')
    _save(path, dict(inputs=inputs))
    return inputs, before, recovered


def _save(path, pending):
    atomic_json(path, dict(pending, checksum=digest(pending)))


def _refresh(config, path, inputs, before, measured, batch=None):
    root = config.root
    headers.refuse_pending_header(root)
    progress.require(not any(json.loads(p.read_bytes()).get('pending') for p in (root/'state/loops').glob('*.json')),
                     'finish pending function integration before measuring')
    progress.require(before == _snapshot(root), 'dashboard edited during production update')
    if getattr(config, 'compile_workers', 1) > 1:
        manifest = auto_build.installed(config, PROGRAM, unchanged=lambda: measured == _inputs(root))
    else:
        manifest = build.build(config, PROGRAM)
    failed = [unit['unit'] for unit in manifest['units'] if unit['status'] == 'failed']
    progress.require(not failed, 'production build failed for '+', '.join(failed))

    def publish(files):
        progress.require(measured == _inputs(root), 'production inputs changed during measurement')
        progress.require(before == _snapshot(root), 'dashboard edited during measurement')
        outputs = {k: _hash(k, v) for k, v in files.items()}
        if batch is not None:
            batch.rendered(files)
        _save(path, dict(inputs=inputs, measured=measured, previous=before, outputs=outputs))
        _publish(root, before, files)
        progress.require(_snapshot(root) == {**before, **outputs}, 'dashboard edited during publication')
        progress.require(measured == _inputs(root), 'production inputs changed during publication')

    report = progress.run(config, _options(measure=PROGRAM), publish=publish)
    return dict(status='refreshed', program=PROGRAM, changed=report['changed'],
                retained_studies=report['retained_studies'])


def _blocked(result, error):
    result['status'] = 'blocked'
    result['dashboard'] = dict(status='blocked', program=PROGRAM, reason=str(error),
                               action='Resolve the error, review recon progress --check and retry the applying command.')
    return result


@progress_match.publication()
@attribution.observing()
def run(config, execute):
    """Keep the original input digest across interrupted or failed publications."""
    path = config.root/INTENT
    try:
        batch, recovered = auto_commit.begin(config)
    except ERRORS as error:
        return dict(status='blocked', publication=dict(status='blocked', reason=str(error)))
    if recovered:
        attribution.published(config, recovered)
    try:
        inputs, before, report = _preflight(config, path)
    except ERRORS as error:
        return _blocked({}, error)

    with auto_commit.observe(batch):
        result = execute()  # The caller owns production recovery and errors.
    if recovered:
        result['publication'] = recovered
    try:
        measured = _inputs(config.root)
        if inputs != measured:
            if observe := getattr(config, 'automatic_phase', None):
                observe('measuring installed sources for the dashboard')
            report = _refresh(config, path, inputs, before, measured, batch)
            attribution.stage(config, inputs, measured)
        if report:
            result['dashboard'] = report
        path.unlink()
    except ERRORS as error:
        return _blocked(result, error)
    if batch is not None:
        try:
            if report and (observe := getattr(config, 'automatic_phase', None)):
                observe('publishing verified source and progress')
            if published := batch.finish():
                result['publication'] = published
                attribution.published(config, published)
        except ERRORS as error:
            result.update(status='blocked', publication=dict(status='blocked', reason=str(error)))
    elif report:
        attribution.published(config, None)
    return result
