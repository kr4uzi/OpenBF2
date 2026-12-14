"""Install the initial complete stream owners into an empty production tree.

The dry preflight needs no compiler. Only a validated production selection
can publish, under run_lock. A pending header receipt protects the entire
initial set, including the build description, until all bytes are in place.
"""
from hashlib import sha256
from pathlib import Path
from types import SimpleNamespace

from match import ELF
from match.unit import run_unit
from . import (assessment, auto_build, auto, auto_plan, auto_publish, auto_slots, build, calibration,
               comparison, headers, journal, stream_stage, stream_tree, stream_units, type_check)
from .config import ReconError
from .util import atomic_bytes, digest, dumps


RECEIPT = 'results/headers/stream-bootstrap.json'


def _require(ok, reason):
    if not ok:
        raise ReconError('bootstrap: '+reason)


def _hashes(files):
    return {name: sha256(data).hexdigest() for name, data in files.items()}


def _proposal(config, folder, state):
    plan, items, rows = auto_publish._queue(config, folder, state)
    # Use the fixed, reduced declarations and reviewed release assertion,
    # never the broad reference headers in a queue's working tree.
    raw = {n: build.tree_path(config.root, stream_stage.ROOT+n).read_bytes().decode()
           for n in stream_tree.PINS}
    files = {'src/'+n: text.encode() for n, text in stream_tree.candidate(raw).items()}
    desc = stream_stage.description(config, plan['profile']['spec'])
    selected = {}
    for key, name in stream_stage.FILES.items():
        source = 'src/'+name
        group = [i for i in items if i['unit'] == key]
        _require(group and plan['units'][key] == source and key not in plan.get('experiments', {}),
                 'missing registered source or unsupported override '+key)
        text, slots, rejected = auto_slots.map_slots(files[source].decode(),
            {i['symbol']: i['prototype'] for i in group})
        files[source] = text.encode()
        desc['units'][key]['bodies'] = slots
        _require(not rejected and slots and files[source] == (folder/'current'/source).read_bytes(),
                 'unexpected stream body selection '+key)
        required = {'/checkout/src/'+n for n in stream_stage.DEPENDENCIES[key]}
        for item in group:
            row = rows[item['symbol']]
            _require(row['unit_state'] == 'complete' and row['state'] == 'exact'
                     and row['source_sha256'] == state['files'][source]
                     and {n for n in row['dependencies'] if n.startswith('/checkout/')} == required
                     and build.dependency_hashes(folder/'current', row['dependencies']) == row['dependencies'],
                     'incomplete or stale checkpoint '+key)
        selected[key] = group
    _require(all(record == plan['description']['units'].get(key) for key, record in desc['units'].items()),
             'changed source or runtime selection')
    return plan, rows, selected, files, build.validate_description(desc)


class _Staged(comparison.Unit):
    """Use production profile selection and runtime checks on a private tree."""
    def __init__(self, config, task, tree):
        self.tree = tree
        super().__init__(config, task)

    @property
    def source_root(self):
        return self.tree

    def description_path(self):
        return self.tree/'targets'/self.program/'build.json'


def _replay(config, work, profile, experiment, proposal, description):
    plan, saved, selected, files, desc = proposal
    tree = work/'tree'
    for name, data in files.items():
        atomic_bytes(tree/name, data)
    atomic_bytes(tree/description, dumps(desc).encode())
    guards, expected = {}, {}
    for key, items in selected.items():
        symbol = items[0]['symbol']
        task = dict(profile=profile, experiment=experiment, unit=key, symbol=symbol)
        owner = guards[key] = _Staged(config, task, tree)
        choice = owner.profile
        _require(choice['status'] == 'validated' and owner.runtime and all(
            choice[k] == plan['profile'][k] for k in
            ('program', 'program_sha256', 'judge_sha256', 'spec', 'language', 'kit', 'identity')),
            'wrong production profile or provider')
        _require(all(any(p.endswith('/'+n) and h == pin for p, h in choice['pins'].items())
                     for n, pin in stream_tree.PINS.items()), 'unregistered stream sources')
        expected[key] = saved[symbol]['object_sha256']
    _require(len({g.profile['fingerprint'] for g in guards.values()}) == 1, 'inconsistent profile selections')
    isolated = SimpleNamespace(root=tree, original=config.original, kit_config=config)
    manifest = auto_build.compile_units(isolated, auto_plan.PROGRAM, units=list(desc['units']), description=tree/description,
                           manifest=work/'manifest.json', cache=work/'objects')
    builds = stream_stage.verify(manifest, choice, expected, _hashes(files))
    population = stream_units.population(owner.original)
    records = []
    for key, guard in guards.items():
        entry = builds[key]
        obj = ELF.read(entry['object'])
        judge, report, code = run_unit(guard.original, obj, int(key.split(':')[1]), runtime=guard.runtime)
        facts = type_check.unit_facts(judge, report, None)
        summary = stream_units.summarize(population[key], report, facts)
        _require(not code and summary['state'] == 'complete' and not summary['pending']
                 and not facts['binding_conflicts'] and report['object_sha256'] == expected[key],
                 'incomplete fresh owner '+key)
        layout = {(r['symbol_table'], r['symbol_index']): r for r in judge.layout}
        for item in selected[key]:
            sid = item['symbol']
            original = assessment.resolve(guard.original, key, sid, layout=layout)
            measured = assessment.from_report(guard.original, obj, original, judge, report, runtime=guard.runtime)
            # Reduced declarations intentionally replace broader queue headers.
            # Everything else, including all facts, provider and object, must agree.
            after = dict(measured, dependencies=entry['dependencies'], object_sha256=entry['sha256'],
                         source_sha256=guard.inputs[guard.source])
            _require((item['address'], item['size']) == (original.value, original.size)
                     and dict(after, dependencies=saved[sid]['dependencies']) == saved[sid],
                     'fresh comparison differs from checkpoint '+sid)
            if sid == guard.task['symbol']:
                guard.check_baseline(after)
                records.append(dict(guard.identity, options=guard.profile['spec'], toolchain=guard.profile['identity'],
                                    experiment=experiment, after=headers._summary(after), runtime_proof=after['runtime']))
    for guard in guards.values():
        guard.check_inputs()
    return records


def _guard(root, hashes):
    _require(not (root/'state/journal.json').exists() and not any(
        auto.read(p).get('pending') for p in (root/'state/loops').glob('*.json')), 'unfinished integration')
    path = headers._path(root, RECEIPT)
    _require(not any((root/'results/functions').glob('*.json'))
             and all(p == path for p, _ in headers._receipts(root)), 'existing production receipts')
    prior = auto.read(path) if path.is_file() else None
    present = comparison.source_inputs(root)
    for mapping in (root/'targets').glob('*/build.json'):
        present[mapping.relative_to(root).as_posix()] = journal.content(mapping)
    _require(not present or prior and present.items() <= hashes.items(), 'existing production sources or mappings')
    for name in hashes:
        headers._path(root, name)
    if prior:
        _require(prior.get('bootstrap') == hashes and (not prior['applied'] or present == hashes),
                 'changed bootstrap inputs')
    return prior


def run(config, *, profile, experiment, publish=False):
    """A repeated publication replays all proofs before completing a pending write."""
    units = {}
    try:
        folder = auto_plan.folder(config)
        state = auto.read(folder/'run.json')
        _require(state.get('snapshot') and not {'active', 'pending', 'pending_type'}.intersection(state),
                 'complete the queue checkpoint first')
        proposal = _proposal(config, folder, state)
        plan, _, _, files, desc = proposal
        units = {key: 'src/'+name for key, name in stream_stage.FILES.items()}
        description = 'targets/'+auto_plan.PROGRAM+'/build.json'
        outputs = files | {description: dumps(desc).encode()}
        hashes = _hashes(outputs)
        prior = _guard(config.root, hashes)
        _require(build.tree_path(config.root, profile).is_file() and experiment, 'missing production profile')
        if not publish:
            return dict(status='proposed', units=units, files=len(files),
                        reason='Requires production profile validation and fresh complete unit comparisons.')
        journal.refuse_dirty(config.root)
        with calibration.workspace(config) as temp:
            records = _replay(config, Path(temp), profile, experiment, proposal, description)
        evidence = dict(version=2, bootstrap=hashes, plan=digest(plan), checkpoint=state['snapshot'],
                        selection=profile, units=records, applied=False)
        _require(auto.read(folder/'run.json') == state and _proposal(config, folder, state) == proposal,
                 'queue changed during replay')
        journal.refuse_dirty(config.root)
        _require(_guard(config.root, hashes) == prior, 'production inputs changed during replay')
        if prior:
            _require(dict(prior, applied=False) == evidence, 'different pending or published proof')
            if prior['applied']:
                return dict(status='current', units=units, receipt=RECEIPT, reason='')
        else:
            journal.generated_json(config.root, RECEIPT, evidence)
        # Mapping last. Every earlier interruption leaves a blocking intent.
        for name, data in outputs.items():
            path = headers._path(config.root, name)
            if not path.exists():
                journal.generated(config.root, name, data)
            _require(journal.content(path) == hashes[name], 'changed output '+name)
        _require(_guard(config.root, hashes) == evidence and all(
            journal.content(config.root/k) == h for k, h in hashes.items()), 'changed production tree')
        from . import auto_commit
        auto_commit.accepted(config.root, RECEIPT, dict(evidence, applied=True))
        return dict(status='published', units=units, receipt=RECEIPT, reason='')
    except (ReconError, OSError, ValueError, KeyError) as error:
        return dict(status='blocked', units=units, reason=str(error))
