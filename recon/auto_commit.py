"""Collect only the installed output of a verified automatic publication."""
from contextlib import contextmanager
from contextvars import ContextVar
from hashlib import sha256
import json
import re
import sys

from . import build, comparison, journal, progress
from .auto_plan import PROGRAM
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest, file_hash


INTENT = 'state/auto-publication.json'
MAPPING = 'targets/'+PROGRAM+'/build.json'
_ACTIVE = ContextVar('automatic_publication', default=None)


def require(ok, message):
    if not ok:
        raise ReconError('publication: '+message)


def _file(root, name):
    path = build.tree_path(root, name)
    require(path.resolve() == path and not path.is_symlink(), 'linked path '+name)
    return path


def _inputs(root):
    inputs = comparison.source_inputs(root)
    path = _file(root, MAPPING)
    if path.is_file():
        inputs[MAPPING] = file_hash(path)
    return inputs


def _outside(root):
    text = _file(root, 'README.md').read_bytes().decode()
    return digest(progress.replace(text, ''))


def _pages(root):
    folder = _file(root, 'docs/progress')
    names = ['README.md', *(p.relative_to(root).as_posix() for p in folder.iterdir() if p.is_file())]
    return {name: file_hash(_file(root, name)) for name in names}


def _partial_outputs(proof, inputs, outputs):
    """A partial owner can deliver proved bodies without a complete-unit claim."""
    from . import auto_published
    rows = proof['units']
    pending = [r for r in rows if 'partial' in r or 'exact_symbols' in r
               or r['after'].get('unit_state') == 'incomplete' and 'joint_discard' not in r]
    if not pending:
        return
    try:
        keys = {r['unit'] for r in rows}
        joint = proof['joint']
        require(len(keys) == len(rows) and proof['owners'].keys() <= keys
                and type(joint['complete']) is int and joint['complete'] == len(rows)-len(pending)
                and keys <= joint['objects'].keys(), 'inconsistent partial owner totals')
        live = inputs | outputs
        seen = {r['symbol'] for r in rows if r not in pending}
        count = len(seen)
        for row in pending:
            exact = auto_published.partial_symbols(row)
            symbols = exact | row['partial'].keys()
            after = row['after']
            require(seen.isdisjoint(symbols) and row['source'].startswith('src/')
                    and all(re.fullmatch('[0-9a-f]{64}', pin) for pin in
                            (row['description'], row['program_sha256'], after['source_sha256'], after['object_sha256']))
                    and row['description'] == outputs[MAPPING] and after['source_sha256'] == live[row['source']]
                    and after['object_sha256'] == joint['objects'][row['unit']],
                    'inconsistent partial owner inputs')
            seen.update(symbols)
            count += len(exact)
        require(type(joint['functions']) is int and joint['functions'] >= count,
                'inconsistent partial function count')
    except (KeyError, ValueError, TypeError, AttributeError) as error:
        raise ReconError('publication: invalid partial owner evidence') from error


def _outputs(name, proof, inputs):
    """Replay the ordered source hashes, including successive edits to one file."""
    if re.fullmatch(r'results/functions/[0-9a-f]{64}\.json', name):
        identity, after = proof['identity'], proof['after']
        source = identity['source']
        require(identity['program'] == PROGRAM and source.startswith('src/')
                and proof['profile']['status'] == 'validated' and after['state'] == 'exact'
                and inputs.get(source) == proof['before'], 'inconsistent function receipt '+name)
        return {source: after['source_sha256']}
    require(proof['version'] == 2 and proof['applied'] is True and proof['units'] and all(
        r['program'] == PROGRAM and r['after']['state'] == 'exact' for r in proof['units']),
        'incomplete owner proof '+name)
    if name == 'results/headers/stream-bootstrap.json':
        require(not inputs and all('partial' not in r and 'exact_symbols' not in r for r in proof['units']),
                'unexpected initial production files')
        outputs = proof['bootstrap']
    else:
        expected = 'results/headers/owners-'+digest(dict(proof, applied=False))+'.json'
        require(name == expected and proof['owners'] and proof['before'] == inputs,
                'inconsistent owner receipt '+name)
        outputs = proof['outputs']
        _partial_outputs(proof, inputs, outputs)
    require(MAPPING in outputs and all(k == MAPPING or k.startswith('src/') for k in outputs),
            'unexpected owner outputs')
    return outputs


def delivered_owners(root, delivery, *, incomplete=False):
    """Recover accounting from a recorded push, even if the installing pass stopped.

    Only read newly added owner receipts in this commit. A changed source path
    alone could just be an edit to a previously installed body. This result
    supplies no match evidence and cannot release the publication pilot.
    """
    from . import publish_git
    commit = delivery.get('commit')
    if (delivery.get('status') not in ('passed', 'pushed') or not isinstance(commit, str)
            or not re.fullmatch(r'[0-9a-f]{40}(?:[0-9a-f]{24})?', commit)):
        return []
    try:
        sources = set(delivery['sources'])
        if not sources:
            return []
        paths = publish_git._git(root, 'diff-tree', '--no-commit-id', '--name-only', '-z', '-r',
                                 '--diff-filter=A', commit, '--', 'results/headers').split(b'\0')
        owners = []
        for raw in paths:
            name = raw.decode('utf-8')
            if not re.fullmatch(r'results/headers/owners-[0-9a-f]{64}\.json', name):
                continue
            proof = json.loads(publish_git._git(root, 'cat-file', 'blob', commit+':'+name))
            outputs = _outputs(name, proof, proof['before'])
            files = {p for p in outputs if p.startswith('src/')}
            if not files or not files <= sources or not isinstance(proof['owners'], dict):
                return []
            partial = {row['unit'] for row in proof['units'] if 'partial' in row}
            for key in proof['owners']:
                if not re.fullmatch(r'[1-9]\d*:[1-9]\d*', key):
                    return []
                if (key in partial) == incomplete:
                    owners.append(key)
        return owners
    except (ReconError, OSError, ValueError, AttributeError, KeyError, TypeError, RecursionError):
        # Older installations can lack the local commit. Keep the durable counts.
        return []


@contextmanager
def observe(batch):
    token = _ACTIVE.set(batch)
    try:
        yield
    finally:
        _ACTIVE.reset(token)


def accepted(root, name, proof):
    """Called at the final acceptance write, never for a draft or a pending receipt."""
    batch = _ACTIVE.get()
    if batch is not None:
        require(root == batch.root, 'unexpected checkout')
        proofs = batch.record['proofs']
        stamp = [name, digest(proof)]
        # Record the expected receipt first. The ordinary publication recovery
        # finishes its durable write before a Git commit can be prepared.
        if not proofs or proofs[-1] != stamp:
            proofs.append(stamp)
            batch.save()
    journal.generated_json(root, name, proof)


class Batch:
    def __init__(self, root, path, record, pending=()):
        self.root, self.path, self.record = root, path, record
        self.pending = pending

    def save(self):
        atomic_json(self.path, dict(self.record, checksum=digest(self.record)))

    def rendered(self, files):
        # Capture the actual renderer output before its first write. The
        # dashboard's normal recovery can regenerate a partially written set.
        self.record.setdefault('rendered', {}).update(
            {name: sha256(data).hexdigest() for name, data in files.items()})
        self.save()

    def files(self):
        record = self.record
        root = self.root
        expected = record['before'].copy()
        files = {}
        for name, checksum in record['proofs']:
            path = _file(root, name)
            require(file_hash(path) == checksum, 'changed receipt '+name)
            proof = json.loads(path.read_bytes())
            require(digest(proof) == checksum, 'invalid receipt '+name)
            expected.update(_outputs(name, proof, expected))
            files[name] = checksum
        require(expected == _inputs(root), 'production inputs differ from accepted receipts')
        changes = {k: v for k, v in expected.items() if record['before'].get(k) != v}
        if not any(k.startswith('src/') for k in changes):
            require(not files, 'accepted receipts without a source change')
            return {}
        files.update(changes)
        for name, checksum in files.items():
            require(journal.owned_hashes(root, name) == [checksum], 'unowned output '+name)
        require('rendered' in record, 'missing production progress refresh')
        require(_outside(root) == record['outside'], 'README edits outside generated progress')
        rendered = record['rendered']
        require(_pages(root) == record['pages'] | rendered, 'changed progress outputs')
        files.update({k: v for k, v in rendered.items() if record['pages'].get(k) != v})
        return files

    def finish(self):
        from . import publish_git
        record = self.record
        files = self.files()
        if 'files' in record:
            require(files == record['files'], 'changed acceptance evidence during recovery')
        else:
            if not files:
                self.path.unlink()
                return None
            record['files'] = files
            self.save()
        args = self.root, record['remote'], record['branch'], record['parent']
        if 'commit' not in record:
            record['commit'] = publish_git.create(*args, record['files'], pending=self.pending)
            self.save()
        commit = record['commit']
        publish_git.deliver(*args, commit, record['files'], pending=self.pending)
        if self.pending and self.pending[-1] == record['parent']:
            from . import auto_update
            auto_update.delivered(self.root, self.pending)
        self.path.unlink()
        sources = sorted(k for k in record['files'] if k.startswith('src/'))
        log('Published', commit, *sources, file=sys.stderr, flush=True)
        return dict(status='pushed', commit=commit, sources=sources)


def begin(config):
    """Complete an interrupted delivery before admitting any more worker jobs."""
    root = config.root
    destination = getattr(config, 'local', {}).get('publication')
    path = _file(root, INTENT)
    if not destination:
        require(not path.exists(), 'restore local publication settings to finish pending work')
        return None, None
    from . import auto_update, publish_git
    pending = auto_update.pending(config)
    recovered = None
    if path.exists():
        record = json.loads(path.read_bytes())
        require(isinstance(record, dict) and record.pop('checksum', None) == digest(record)
                and record.get('version') == 1 and destination.items() <= record.items(),
                'invalid intent or changed destination')
        batch = Batch(root, path, record, pending)
        if 'files' in record:
            recovered = batch.finish()
        else:
            require(publish_git.base(root, **destination, pending=pending) == record['parent'],
                    'changed parent during recovery')
            return batch, None
    parent = publish_git.base(root, **destination, pending=pending)
    # Never treat an earlier edit as part of a new proof. Unrelated paths
    # outside the production inputs and generated reports are left alone.
    scope = ['src', 'include', 'third_party', MAPPING, 'README.md', 'docs/progress',
             'results/functions', 'results/headers']
    publish_git.clean(root, scope)
    batch = Batch(root, path, dict(version=1, parent=parent, **destination, proofs=[],
                                    before=_inputs(root), pages=_pages(root), outside=_outside(root)), pending)
    batch.save()
    return batch, recovered
