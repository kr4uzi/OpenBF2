"""Compare the exact symbols and unique byte ranges of two installed builds."""
from copy import copy
from hashlib import sha256
import json

from . import auto_attribution_production as production, auto_build, auto_commit, auto_dashboard
from . import bulk, progress, progress_match
from .config import ReconError
from .util import atomic_json, digest


BASELINE = 'state/auto-source-baseline.json'


def _published(root):
    data = json.loads((root/progress.DATA).read_bytes())
    progress.require(data['checksum'] == digest([data['records'], data['images']]), 'invalid progress snapshot')
    return data['records'][bulk.PROGRAM]['match']


def _measure(config, inputs, publish=None):
    """Retain the judge rows underlying the dashboard in the same measurement."""
    sample = {}

    def capture(image, rows, intervals, match):
        symbols = production.exact_symbols(image, rows)
        progress.require(len(symbols) == match['functions']['exact'] and
                         production._length(intervals) == match['bytes']['exact'] and
                         match['input'] == 'manifest' and not match['units']['failed'],
                         'incomplete installed measurement')
        sample.update(inputs=inputs, match=match, symbols=sorted(symbols), intervals=intervals)

    view = copy(config)
    view.production_measurement = capture
    if publish is None:
        progress_match.measure(view, bulk.PROGRAM)
    else:
        progress.run(view, auto_dashboard._options(measure=bulk.PROGRAM), publish=publish)
    progress.require(inputs == auto_dashboard._inputs(config.root), 'source changed during measurement')
    progress.require(sample and sample['match'] == _published(config.root),
                     'installed measurement does not reproduce published progress')
    return sample


def remember(root, sample):
    atomic_json(auto_commit._file(root, BASELINE), dict(sample, checksum=digest(sample)))


def baseline(config):
    """A dashboard alone has totals. Replay the committed build if its symbols are missing."""
    root = config.root
    inputs = auto_dashboard._inputs(root)
    match = _published(root)
    path = auto_commit._file(root, BASELINE)
    if path.exists():
        saved = json.loads(path.read_bytes())
        if (saved.pop('checksum', None) == digest(saved) and saved['inputs'] == inputs
                and saved['match'] == match):
            return saved
    manifest = auto_build.installed(config, bulk.PROGRAM, unchanged=lambda: inputs == auto_dashboard._inputs(root))
    if any(row['status'] == 'failed' for row in manifest['units']):
        raise ReconError('published source build failed')
    sample = _measure(config, inputs)
    remember(root, sample)
    return sample


def refresh(config, observe):
    root = config.root
    before = auto_dashboard._snapshot(root)

    def publish(files):
        observe({name: sha256(data).hexdigest() for name, data in files.items()})
        auto_dashboard._publish(root, before, files)

    return _measure(config, auto_dashboard._inputs(root), publish)


def comparison(before, after):
    match = after['match']
    progress.require(before['match']['program_sha256'] == match['program_sha256'],
                     'different original during source update')
    old, new = set(before['symbols']), set(after['symbols'])
    gained = production._subtract(after['intervals'], before['intervals'])
    lost = production._subtract(before['intervals'], after['intervals'])
    return dict(exact=match['functions']['exact'], exact_bytes=match['bytes']['exact'],
                complete=match['units']['complete'], partial=match['partial_units'],
                gained=len(new-old), lost=len(old-new),
                gained_bytes=production._length(gained), lost_bytes=production._length(lost))


def message(counts):
    def amount(field, noun):
        n = counts[field]
        return f'{n:,} {noun}'+('s' if n != 1 else '')

    return (f"Installed source matches {amount('exact', 'function')} and {amount('exact_bytes', 'code byte')}\n\n"
            f"The build has {amount('complete', 'complete unit')} and {amount('partial', 'partial unit')}.\n\n"
            f"Since the previous measurement the source gained {amount('gained', 'exact function')}\n"
            f"and {amount('gained_bytes', 'exact byte')}. It lost {amount('lost', 'exact function')} "
            f"and {amount('lost_bytes', 'exact byte')}.\n")
