"""Independently replay source admissions and upgrades before installation."""
from collections import Counter
from copy import deepcopy
from functools import cache
from hashlib import sha256
from itertools import zip_longest
import json
import os
from pathlib import Path

from match import ELF, all as whole
from . import (assessment, auto, auto_completion, auto_coverage, auto_headers, auto_owner_issues, auto_owners as owners,
               auto_owner_cache, auto_partial, auto_reconcile, auto_registry_batch, auto_serialization, auto_source_quality,
               build, calibration, comparison, headers, journal, ownership_profile)
from .auto_owner_measurement import Measurement
from .auto_owners import PROGRAM, MAPPING, RUNTIME, require, hashes
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest, dumps, file_hash


def pending(root):
    intents = [p for p, r in headers._receipts(root) if not r['applied'] and 'owners' in r]
    require(len(intents) <= 1, 'multiple pending owner integrations')
    return intents[0] if intents else None


def _guard(root, intent):
    headers.refuse_pending_header(root, resume=intent)
    require(not (root/'state/journal.json').exists() and not any(
        auto.read(p).get('pending') for p in (root/'state/loops').glob('*.json')), 'unfinished integration')
    require(headers._inventory(root)[0].keys() == {PROGRAM}, 'expected one supported production target')
    journal.refuse_dirty(root)


def _live(root):
    inputs = comparison.source_inputs(root)
    return {n: headers._path(root, n).read_bytes() for n in [*inputs, MAPPING]}


def _backup(root, sha):
    return headers._path(root, 'state/owners/preimages/'+sha)


def restore(root, current, proof):
    """Recreate preimages in memory. Only this exact blocked transaction may resume."""
    baseline = current.copy()
    for name, after in proof['outputs'].items():
        before = proof['before'].get(name)
        require(name == MAPPING or name.startswith('src/'), 'unexpected output path')
        require(journal.content(headers._path(root, name)) in (before, after), 'foreign edit '+name)
        if before is None:
            baseline.pop(name, None)
        elif sha256(current[name]).hexdigest() != before:
            baseline[name] = _backup(root, before).read_bytes()
    require(hashes(baseline) == proof['before'], 'changed production inputs or preimages')
    return baseline


def install(root, prior, baseline, outputs, proof):
    name = 'results/headers/owners-'+digest(proof)+'.json'
    path = headers._path(root, name)
    _guard(root, prior)
    if prior:
        require(prior == path and auto.read(prior) == proof and
                restore(root, _live(root), proof) == baseline, 'different pending owner evidence')
    else:
        require(not path.exists() and _live(root) == baseline, 'changed production preimages')
        for key in outputs.keys() & baseline.keys():
            atomic_bytes(_backup(root, proof['before'][key]), baseline[key])
        journal.generated_json(root, name, proof)
    for key in [*sorted(outputs.keys()-{MAPPING}), MAPPING]:
        target = headers._path(root, key)
        prior_hash = journal.content(target)
        if prior_hash != proof['outputs'][key]:
            require(prior_hash == proof['before'].get(key), 'changed output '+key)
            journal.generated(root, key, outputs[key])
        require(journal.content(target) == proof['outputs'][key], 'write failed '+key)
    require(_live(root) == baseline | outputs and auto.read(path) == proof, 'changed tree during installation')
    from . import auto_commit
    auto_commit.accepted(root, name, dict(proof, applied=True))
    return name


def _registered(config, *, scheduling_drafts=None):
    registration, inputs, _ = ownership_profile.declaration(config)
    require(auto.read(config.root/ownership_profile.PATH) == registration, 'changed profile registration')
    doc = json.loads(inputs[registration['study']['discovery']['path']])
    paths = {key: 'src/'+name.removeprefix(ownership_profile.ROOT) for key, name in doc['units'].items()}
    if scheduling_drafts is None:
        # Production comparisons and standalone policies always rediscover.
        enrolled = ownership_profile.enrolled(config)
    else:
        # Ranking already has a fresh discovery for this exact queue selection.
        # Recheck each measured enrollment here. Admissions, retries and later
        # production checks must never inherit these scheduling decisions.
        from . import auto_discover
        enrolled = {}
        if any((auto_discover.pool(config)/'units').glob('*/baseline.json')):
            enrolled = {key: plan['units'][key] for key, (plan, _) in scheduling_drafts.items()
                        if auto_discover.reproducible(config, key, plan)}
    require(paths.keys().isdisjoint(enrolled), 'overlapping discovery and enrollment')
    return paths | enrolled


def _priority(owner, live):
    from .auto_schedule import completion, gap_rank
    # The compiler can name the same header via multiple include paths.
    changed = set()
    for dep in owner.dependencies.values():
        if dep != 'kit':
            path = dep['path'].removeprefix('/checkout/')
            if path != owner.path and live.get(path) != dep['sha256']:
                changed.add(path)
    rows = list(getattr(owner, 'rows', {}).values())
    hint = getattr(owner, 'state', {}).get('unit_counts', {}).get(owner.key)
    work = completion(rows, hint=hint) if rows else {}
    return (work.get('remaining', 0), work.get('unverified', 0), gap_rank(work),
            len(changed), -(owner.exact+1)/(len(owner.items)+2), len(owners.project(owner.dependencies)), owner.key)


def _foreign_mappings(detail, desc):
    """A retry hint only. Joint evidence is always recomputed from fresh objects."""
    keys = {entry['owner'] for trial in detail.get('trials', ())
            for entry in trial.get('foreign_literals', ())}
    keys.update(t[field] for t in detail.get('trials', ()) for field in ('missing_provider', 'requires_joint_owner')
                if t.get(field))
    return {key: digest(desc['units'][key]) for key in keys & desc['units'].keys()}


def _dependency_inputs(paths, live):
    # A new header of the same name earlier on the include path can change
    # the compiler's choice even if the previously included file is unchanged.
    names = {p.rsplit('/', 1)[-1] for p in paths}
    return {p: pin for p, pin in live.items() if p.rsplit('/', 1)[-1] in names}


def _observed(detail, desc, live):
    paths = {detail['source'], *detail.get('headers', ()), *detail.get('reused', ())}
    for key in detail.get('foreign_mappings', {}):
        if source := desc['units'].get(key, {}).get('source'):
            paths.add(source)
    return _dependency_inputs(paths, live)


def _rejection(owner, detail, desc, live, root):
    """Track the inputs introduced by production reconciliation and the attempted repairs."""
    data = dict(detail, foreign_mappings=_foreign_mappings(detail, desc))
    data['observed_inputs'] = _observed(data, desc, hashes(live))
    if any('object_sha256' in t for t in detail.get('trials', ())):
        data['build_mappings'] = {key: digest(desc['units'].get(key)) for key in (owner.key, RUNTIME)}
    weak = {symbol for t in detail.get('trials', ()) for symbol in t.get('weak_differences', ())}
    if weak:
        data['weak_providers'] = sorted(weak & auto_partial.providers(root))
    return data


def _unchanged(path, desc, root, live, providers=None):
    try:
        detail = auto.read(path)
        if 'observed_inputs' in detail and detail['observed_inputs'] != _observed(detail, desc, live):
            return False
        if any(pin != digest(desc['units'].get(key)) for key, pin in detail.get('build_mappings', {}).items()):
            return False
        if 'dependency_mismatch' in detail:
            mismatch = detail['dependency_mismatch']
            if mismatch['inputs'] != _dependency_inputs(mismatch['paths'], live):
                return False
        if 'weak_providers' in detail:
            weak = {symbol for t in detail['trials'] for symbol in t.get('weak_differences', ())}
            if sorted(weak & (providers or auto_partial.providers)(root)) != detail['weak_providers']:
                return False
        # Legacy trials had no mapping pins. Retry when a provider is now present.
        elif (root and detail.get('missing_weak')
              and (providers or auto_partial.providers)(root).intersection(detail['missing_weak'])):
            return False
        if detail.get('joint_inputs') and detail['joint_inputs'] != digest(desc):
            return False
        return _foreign_mappings(detail, desc) == detail.get('foreign_mappings', {})
    except (AttributeError, KeyError, TypeError, ValueError):
        return False


def _production(rows, before, after, accepted, partials=None):
    def exact(report):
        return Counter((r['unit'], r['address'], r['name'], r['size'])
                       for r in report['ledger'] if r['state'] == 'exact')
    def complete(report):
        return {r['unit'] for r in report['units'] if r['verdict'] == 'complete'}
    partials = partials or {}
    require(not exact(before)-exact(after) and complete(before) | (accepted.keys()-partials.keys()) <= complete(after)
            and not complete(after) & partials.keys(),
            'joint build lost verified functions or complete units')
    require(all(not r.get('invalid_claim') and r.get('state') not in ('overlapping', 'different') for group in
                ('gaps', 'weak_symbols', 'contributions', 'appended_symbols')
                for r in after['joint'][group]), 'conflicting joint object evidence')
    measured = Counter((r['unit'], int(r['address'], 16), r['size'])
                       for r in after['ledger'] if r['state'] == 'exact')
    required = Counter((k, i['address'], i['size']) for k, owner in accepted.items() for sid, i in owner.items.items()
                       if sid not in partials.get(k, {}))
    require(not required-measured, 'joint build did not retain every new body')
    require(not any(measured[k, i['address'], i['size']] for k, owner in accepted.items()
                    for sid, i in owner.items.items() if sid in partials.get(k, {})),
            'joint build credited an unresolved slot')
    return dict(functions=after['functions_exact'], code_bytes=after['code_bytes_exact'],
                complete=after['units_complete'], objects={k: r['sha256'] for k, r in rows.items()})


def _joint_proof(key, provider, rows, current):
    """Bind a conditional unit to this full measurement and both fresh objects."""
    proofs = [p for p in current['joint']['discarded'] if whole.key(*p['unit']) == key]
    complete = {r['unit'] for r in current['units'] if r['verdict'] == 'complete'}
    require(provider and {key, provider} <= complete and len(proofs) == 1
            and whole.key(*proofs[0]['owner']) == provider
            and proofs[0]['object_sha256'] == rows[key]['sha256']
            and proofs[0]['owner_sha256'] == rows[provider]['sha256'],
            'incomplete production comparison '+key)
    return proofs[0]


def preserve_joint(unit, replacements, expected):
    """A later body or header edit can invalidate a different file's proof."""
    if unit.program != PROGRAM:
        return
    required = set()
    for _, record in headers.accepted_units(unit.config.root):
        if record['program'] == PROGRAM and 'joint_discard' in record:
            required.update([record['unit'], whole.key(*record['joint_discard']['owner'])])
    if not required:
        return
    desc = auto.read(unit.description)
    files = {p: headers._path(unit.config.root, p).read_bytes() for p in unit.inputs}
    require(hashes(files) == unit.inputs and digest(desc) == unit.description_hash,
            'changed production inputs before joint comparison')
    with calibration.workspace(unit.config) as tmp:
        rows = owners.compile_tree(unit.config, Path(tmp), files | replacements, desc, unit.profile, desc['units'])
        require(all(rows[k]['sha256'] == sha for k, sha in expected.items()),
                'joint replay did not reproduce the proposed objects')
        current = whole.measure(unit.original, list(rows.values()))
        require(required <= {r['unit'] for r in current['units'] if r['verdict'] == 'complete'},
                'edit lost a jointly verified unit')
    unit.check_inputs()


def _body_check(image, by_id, rows, key, record, *, measurement=None):
    slots = record.get('bodies', {})
    require(slots, 'missing mapped bodies '+key)
    items = {s: dict(address=by_id[s].value, size=by_id[s].size) for s in slots}
    shared = {} if measurement is None else dict(measurement=measurement)
    judge, report, results, complete = owners.compare(image, rows, key, items, **shared)
    pending = provider = None
    if 'partial' in record:
        pending = auto_partial.classify(judge, report, results)
    elif not complete:
        provider = owners.joint_request(judge, report, results, auto_coverage.foreign_literals(judge, report))
    return judge, (results, complete, pending, provider, 'runtime' in report)


def _body_checks(data, rows, records):
    """Check proposed objects without any access to saved receipts."""
    image = ELF(data)
    by_id = {build.record_key(s): s for s in image.symtab if s.kind == 2}
    measurement = Measurement(image)
    return {key: _body_check(image, by_id, rows, key, record, measurement=measurement)[1]
            for key, record in records.items()}


def _records(config, image, desc, rows, accepted, profile, files, trials, current, checked=None):
    """Check every registered body again on fresh objects, including the old tree's consumers."""
    records = []
    obligations = [(p, r, r['after']) for p, r in headers.accepted_units(config.root)]
    for path in (config.root/'results/functions').glob('*.json'):
        receipt = auto.read(path)
        obligations.append((path, receipt['identity'], receipt['after']))
    require(all(i['program'] == PROGRAM and i['program_sha256'] == profile['program_sha256']
                and i['unit'] in rows and (i['unit'] not in accepted or 'partial' in i) for _, i, _ in obligations),
            'removed or changed production identity')
    by_id = {build.record_key(s): s for s in image.symtab if s.kind == 2}
    measurement = None
    for key, record in sorted(desc['units'].items()):
        if key == RUNTIME:
            continue
        row = rows[key]
        if checked is not None and key in checked and (
                key not in accepted or not owners._lost(accepted[key].rows, checked[key][0])):
            facts = checked[key]
            judge = None
        else:
            # A possible literal relocation needs the actual unit judge to
            # compare the freshly rebuilt frozen input with this object.
            if measurement is None:
                measurement = Measurement(image)
            judge, facts = _body_check(image, by_id, rows, key, record, measurement=measurement)
            if checked is not None:
                checked[key] = facts
        results, complete, pending, provider, runtime = facts
        proof = None
        if 'partial' in record:
            require(not complete and pending == record['partial']
                    and auto_partial.validate_marks(files[record['source']].decode(), key, record['bodies'], pending),
                    'unverified partial owner or marker mismatch '+key)
        elif not complete:
            proof = _joint_proof(key, provider, rows, current)
        moves = []
        if key in accepted:
            expected = {accepted[key].path, *trials[key]['headers'], *trials[key]['reused']}
            lost, moves = owners.check_history(config, image, accepted[key], profile, judge, results, complete)
            chosen = trials[key]['trials'][trials[key].get('selected_trial', -1)]
            require(row['sha256'] == chosen['object_sha256']
                    and provider == chosen.get('requires_joint_owner')
                    and owners.project(row['dependencies']) == expected
                    and not lost and moves == chosen.get('relocated_literals', []),
                    'independent owner replay differs '+key)
        exact = sorted(s for s, result in results.items() if result['state'] == 'exact')
        require(exact, 'no verified body '+key)
        sid = exact[0]
        after = dict(results[sid], dependencies=row['dependencies'], object_sha256=row['sha256'],
                     source_sha256=sha256(files[record['source']]).hexdigest())
        for path, identity, prior in obligations:
            if key == identity['unit']:
                require(not assessment.regressions(prior, after), 'lost verified facts from '+path.name)
                if 'partial' in identity:
                    require(set(identity['exact_symbols']) <= set(exact), 'lost verified partial body '+key)
        receipt = dict(program=PROGRAM, program_sha256=profile['program_sha256'], unit=key, symbol=sid,
                       name=by_id[sid].name, profile=profile['fingerprint'], source=record['source'],
                       description=digest(desc), judge=profile['judge_sha256'],
                       assessment=file_hash(assessment.__file__), comparison=file_hash(comparison.__file__),
                       options=profile['spec'], toolchain=profile['identity'], experiment=profile['experiment'],
                       compiler_sha256=profile['compiler_sha256'], after=headers._summary(after))
        if 'partial' in record:
            receipt.update(partial=record['partial'], exact_symbols=exact)
        if moves:
            receipt['relocated_literals'] = moves
        if proof:
            receipt['joint_discard'] = proof
        if runtime:
            receipt.update(runtime=dict(unit=RUNTIME, object_sha256=rows[RUNTIME]['sha256']),
                           runtime_proof=after['runtime'])
        records.append(receipt)
    return records


def _before(data, manifest):
    """Read the same original bytes in a separate process, without the host configuration."""
    return whole.measure(ELF(data), manifest)


def _phase(config, name):
    if observe := getattr(config, 'automatic_phase', None):
        observe(name)


def _measure_pair(config, image, before, after, records, files=None, desc=None, *, previous=None):
    from . import progress_match

    def proposed():
        return progress_match.proposal(PROGRAM, image, list(after.values()), files, desc)

    # Local processes: at most the connections of one build host, whatever the number of hosts.
    workers = min(4, getattr(config, 'compile_workers', 1))
    if workers < 2:
        return previous if previous is not None else whole.measure(image, before), proposed(), {}
    from concurrent.futures import ProcessPoolExecutor
    from concurrent.futures.process import BrokenProcessPool
    from multiprocessing import get_context
    # These are independent reads of two staged trees. Spawn rather
    # than inheriting open compiler channels or the coordinator lock.
    try:
        baseline = int(previous is None)
        # Compiler connections bound the independent groups. On larger
        # coordinators the two whole-program checks can occupy separate cores.
        cpus = getattr(os, 'process_cpu_count', os.cpu_count)() or workers
        width = min(len(records), workers, max(workers, cpus)-1-baseline)
        if not width and not baseline:
            return previous, proposed(), {}
        with ProcessPoolExecutor(width+baseline, mp_context=get_context('spawn')) as pool:
            old = pool.submit(_before, image.data, before) if baseline else None
            keys = sorted(records, key=lambda k: -len(records[k]['bodies']))
            checks = [pool.submit(_body_checks, image.data, after,
                                  {k: records[k] for k in keys[i::width]}) for i in range(width)]
            current = proposed()
            checked = {k: facts for job in checks for k, facts in job.result().items()}
            return old.result() if old else previous, current, checked
    except BrokenProcessPool as error:
        raise ReconError('owner: production comparison process failed') from error


def _snapshot(image, rows, files, desc):
    """Bind the baseline to actual compiler outputs, excluding temporary paths."""
    from . import progress_match
    for key, row in rows.items():
        require(key == row['unit'] and file_hash(row['object']) == row['sha256'],
                'changed production object during comparison '+key)
    return progress_match._key(PROGRAM, sha256(image.data).hexdigest(), rows.values(), hashes(files), digest(desc))


def _reuse(snapshot, image, before, after, baseline, old, desc, accepted):
    """Only independent single-object checks can survive adding other objects."""
    if not snapshot:
        return None, {}
    files = {k: v for k, v in baseline.items() if k != MAPPING}
    if snapshot['key'] != _snapshot(image, before, files, old):
        return None, {}
    # owners.compare reads exactly the selected object and, when needed,
    # the runtime. Never reuse a new binding, a changed mapping or an upgrade.
    def same(k):
        def status(row):
            return 'built' if row['status'] == 'cached' else row['status']

        return (k in before and k in after and old['units'][k] == desc['units'][k]
                and status(before[k]) == status(after[k])
                and all(before[k][f] == after[k][f] for f in
                        ('kind', 'sha256', 'identity', 'option_set'))
                and before[k].get('dependencies') == after[k].get('dependencies'))

    checked = {}
    if same(RUNTIME):
        for key, facts in snapshot['checks'].items():
            if key not in accepted and same(key):
                checked[key] = deepcopy(facts)
    return snapshot['previous'], checked


def _remember(snapshot, key, current, checked):
    # _production consumes only exact rows (including aliases) and complete
    # units from the preimage. Never cache a proposed verdict for a new tree.
    previous = dict(ledger=[r for r in current['ledger'] if r['state'] == 'exact'],
                    units=[r for r in current['units'] if r['verdict'] == 'complete'])
    snapshot.update(key=key, previous=deepcopy(previous), checks=deepcopy(checked))


def _unstable_difference(first, repeat):
    """Private byte diagnostics only. Neither object can be admitted."""
    objects = []
    sections = []
    for row in (first, repeat):
        obj = ELF.read(row['object'])
        require(sha256(obj.data).hexdigest() == row['sha256'], 'changed unstable replay object')
        # Bound hashing even for overlapping file ranges and large section tables.
        if len(obj.sections) > 8192 or sum(s.size for s in obj.sections if s.kind != 8) > 64*1024*1024:
            return dict(omitted='section limit')
        objects.append(obj)
        entries, names = {}, Counter()
        for index, section in enumerate(obj.sections[1:], 1):
            names[section.name] += 1
            pin = None if section.kind == 8 else sha256(obj.bytes(index, 0, section.size)).hexdigest()
            entries[section.name, names[section.name]] = dict(size=section.size, sha256=pin)
        sections.append(entries)
    left, right = sections
    keys = left.keys() | right.keys()
    changed = [k for k in keys if left.get(k) != right.get(k)]
    changed.sort(key=lambda k: (k[0] not in ('.text', '.rel.text', '.symtab', '.strtab'), k))
    sample = [dict(name=k[0][:80], occurrence=k[1], first=left.get(k), repeat=right.get(k)) for k in changed[:12]]
    renamed = anonymous = 0
    for a, b in zip_longest(*(obj.symtab for obj in objects)):
        if a is not None and b is not None and a.name != b.name:
            renamed += 1
            anonymous += int('_GLOBAL__N_' in a.name and '_GLOBAL__N_' in b.name)
    return dict(text_changed=any(k[0] == '.text' for k in changed) if ('.text', 1) in keys else None,
                changed_sections=len(changed), sections=sample, renamed_symbols=renamed,
                renamed_anonymous_symbols=anonymous)


def replay(config, image, baseline, files, desc, accepted, profile, trials):
    """Check for include shadowing, changed objects, lost facts and joint attribution changes."""
    old = build.validate_description(json.loads(baseline[MAPPING]))
    upgrading = accepted.keys() & old['units'].keys()
    partials = {k: r['partial'] for k, r in desc['units'].items() if 'partial' in r}
    for key in upgrading:
        record = old['units'][key]
        require('partial' in record and auto_partial.improves(record['partial'], partials.get(key)),
                'no verified progress on partial file '+key)
    with calibration.workspace(config) as tmp:
        objects = getattr(config, 'production_objects', None)
        sources = {k: v for k, v in baseline.items() if k != MAPPING}
        if objects is None:
            _phase(config, 'rebuilding existing production sources')
            before = owners.compile_tree(config, Path(tmp)/'before', sources, old, profile, old['units'])
            _phase(config, 'rebuilding proposed production sources')
            after = owners.compile_tree(config, Path(tmp)/'after', files, desc, profile, desc['units'])
        else:
            before = objects.compile(config, Path(tmp)/'before', sources, old, profile, baseline=True)
            after = objects.compile(config, Path(tmp)/'after', files, desc, profile, force=accepted)
        require(all(row['sha256'] == after[k]['sha256'] for k, row in before.items() if k not in upgrading),
                'production object changed under new headers')
        for key in upgrading:
            prior = old['units'][key]
            judge, report, results, _ = owners.compare(image, before, key, accepted[key].items)
            require(auto_partial.classify(judge, report, results) == prior['partial']
                    and any(r['unit'] == key and r.get('partial') == prior['partial']
                            and r['after']['source_sha256'] == sha256(baseline[prior['source']]).hexdigest()
                            and r['after']['object_sha256'] == before[key]['sha256']
                            for _, r in headers.accepted_units(config.root)), 'missing partial preimage '+key)
        adding_partial = partials.keys() & accepted.keys()
        for key in adding_partial:
            trial = trials[key]
            if after[key]['sha256'] != trial['trials'][trial['selected_trial']]['object_sha256']:
                # A compiler can vary anonymous namespace names. Check a
                # second fresh build of the identical marked source before
                # deciding whether the queue should move on. Neither object
                # is admissible when their hashes disagree.
                again = owners.compile_tree(config, Path(tmp)/'repeat', files, desc, profile, {key, RUNTIME})
                require(again[key]['dependencies'] == after[key]['dependencies'],
                        'changed dependencies on partial replay '+key)
                if again[key]['sha256'] != after[key]['sha256']:
                    trial['unstable_difference'] = _unstable_difference(after[key], again[key])
                    trial['unstable_objects'] = [after[key]['sha256'], again[key]['sha256']]
                    raise ReconError('owner: different partial objects from identical inputs')
                raise ReconError('owner: independent partial replay differs '+key)
        snapshot = getattr(config, 'production_replay', None)
        previous, checked = _reuse(snapshot, image, before, after, baseline, old, desc, accepted)
        work = {k: r for k, r in desc['units'].items() if k != RUNTIME and k not in checked}
        _phase(config, 'comparing both production builds' if previous is None else
               f'comparing proposed production build with {len(checked)} unchanged unit checks')
        previous, current, fresh = _measure_pair(config, image, list(before.values()), after,
                                                 work, files, desc, previous=previous)
        checked.update(fresh)
        # Check the joint result first for partials. Conflicting weak copies
        # can prevent an existing file from proving its discarded definitions.
        counts = _production(after, previous, current, accepted, partials) if adding_partial else None
        _phase(config, 'checking prior matches and new function bindings')
        units = _records(config, image, desc, after, accepted, profile, files, trials, current, checked)
        counts = counts or _production(after, previous, current, accepted, partials)
        if objects is not None:
            objects.remember(after, files, desc, profile)
        if snapshot is not None:
            _remember(snapshot, _snapshot(image, after, files, desc), current, checked)
        if getattr(config, 'attribution_run', None):
            from . import auto_attribution_production
            auto_attribution_production.preimage(config, image, baseline, previous)
        return units, counts


def _reserve_completion(config, ready, desc, units):
    """Offer one uninstalled, fully marked file a first whole-file comparison.

    Only consider the already filtered queue. A newly finished set of slots
    takes precedence over a file that was exact at baseline. The provider
    grouping step below can still use the full batch for an indivisible set.
    """
    if len(ready) <= units:
        return ready
    from . import auto_plan, auto_published, auto_weak
    first = next((i for i, (o, _) in enumerate(ready) if not _console_ready(o)), len(ready))
    if first >= units:
        return ready
    covered = None
    winner, best = None, (False, 0)
    for index, (owner, _) in enumerate(ready[first:], first):
        rows = getattr(owner, 'rows', {})
        if (not rows or owner.exact != len(rows) or owner.key in desc['units']
                or owner.plan.get('destructor_family') or owner.plan.get('console_family')
                or owner.plan.get('provisional_owner') or not owner.state.get('snapshot')):
            continue
        if covered is None:
            covered = auto_published.covered(config, owner.plan['profile'])
        size = auto_weak._bytes(owner, {}, covered)
        if not size:
            continue
        # The installed queue may still mark the old worker job as parked
        # after a local comparison succeeded. Use measured rows for both ends.
        base = auto.read(auto_plan.folder(owner.view)/'baseline.json')
        require(digest(base) == owner.state['baseline'], 'changed completion baseline')
        gained = any(sid not in covered and base['results'][sid]['state'] != 'exact' for sid in rows)
        if (gained, size) > best:
            winner, best = index, (gained, size)
    if winner is None or winner == first:
        return ready
    return ready[:first] + [ready[winner]] + ready[first:winner] + ready[winner+1:]


def _select(config, candidates, scope, baseline, desc, units, unit, limit, pending_proof, *, checks=None):
    if pending_proof:
        keys = pending_proof['owners']
        require(not unit or [unit] == list(keys), 'another owner integration is pending')
        require(len(pending_proof['order']) == len(keys) and set(pending_proof['order']) == keys.keys(),
                'changed pending owner order')
        require(all(k in candidates and candidates[k].checkpoint == v for k, v in keys.items()),
                'pending queue checkpoint changed')
        return [(candidates[k], None) for k in pending_proof['order']], {}
    if unit:
        require(unit in candidates, 'unknown owner '+unit)
        if unit in desc['units'] and 'partial' not in desc['units'][unit]:
            path = candidates[unit].path
            require(desc['units'][unit].get('source') == path and path in baseline, 'inconsistent mapped owner')
            return [], {unit: 'already mapped'}
        return [(candidates[unit], None)], {}
    requested = auto_coverage.providers(config)
    for key, paths in getattr(config, 'weak_providers', {}).items():
        requested[key] = sorted(set(requested.get(key, ())).union(paths))
    ready, waiting, _ = _pool(config, candidates, scope, hashes(baseline), desc, limit, requested, checks=checks)
    from . import auto_weak
    ready = _reserve_completion(config, ready, desc, units)
    if len(ready) > units:
        from . import auto_promotion_repair, auto_weak_window
        reserved = next((o.key for o, _ in ready if not _console_ready(o)), None)
        remaining = {o.key: auto_weak_window.remaining(config, o) for o, _ in ready}

        def proximity(entry):
            # A fresh repair that cleared the last known gap merits a new
            # measurement. Keep the existing order within each group.
            owner = entry[0]
            count = remaining[owner.key]
            incomplete = bool(getattr(owner, 'rows', {})) and owner.exact < len(owner.rows)
            return (not _console_ready(owner), incomplete, 0 if count == 0 else 1 if count is None else 2,
                    count or 0)

        ready = sorted(ready, key=proximity)
        last = ready[units-1][0]
        if not _console_ready(last) and last.key != reserved:
            ready = auto_promotion_repair.reserve(ready, desc, units, remaining)
        ready = auto_promotion_repair.balance(ready, desc, units, remaining, requested, reserved)
    return auto_weak.together(config, ready, units)[:units], waiting


def _rules():
    from . import auto_startup, auto_storage
    policy = [file_hash(m.__file__) for m in (owners, auto_headers, auto_completion, auto_coverage,
                                              comparison, auto_startup)]
    storage = file_hash(auto_storage.__file__)
    return policy, storage, auto_owner_issues.previous(auto_owner_issues.ordinary_rules(policy), storage)


def _keys(candidate, live, limit, policy, storage, parked, *, partial=False):
    from . import auto_storage
    key = candidate.key
    # An unrelated new owner does not change the available header closure.
    dependencies = owners.project(candidate.dependencies)
    pins = {p: live[p] for p in dependencies if p in live}
    if parked:
        pins['parked_storage'] = digest(parked)
    # An independently checked local input table can introduce a new
    # dependency even when the original candidate did not include it.
    pins[auto_storage.INPUT] = live.get(auto_storage.INPUT)
    pins['storage'] = storage
    if candidate.plan.get('console_family'):
        from . import auto_binding_streams
        conversions = file_hash(auto_binding_streams.__file__)
        # This version adds only the separately pinned complete-module proposal.
        # Preserve the conversion key of subsets and applied partial receipts.
        if conversions == '0be9ccf22891e2a16c4a6ff23ec6a0a99d3ebe2dd87712c48eae77cea465dc9f':
            conversions = 'a368d4c92baa1f2bafa008773fe6e45d223b6ad26a31d692054bdd947060b47b'
        pins['conversions'] = conversions
        if candidate.plan.get('console_interval'):
            from . import auto_binding_owner
            pins['console_interval'] = auto_binding_owner.rules(candidate.plan)
        if (not partial and candidate.plan['console_family'] == key and 'console_subset' not in candidate.plan
                and candidate.exact == len(candidate.items)):
            from . import auto_binding_module
            pins['console_module'] = digest([file_hash(auto_binding_module.__file__),
                                             candidate.plan.get('revision'), candidate.plan.get('reference')])
    pins.update(auto_reconcile.pins(dependencies, live))
    if candidate.path in auto_serialization.PAIRS:
        pins[auto_serialization.DEBUG] = live.get(auto_serialization.DEBUG, sha256(b'').hexdigest())
    if candidate.path in auto_serialization.PAIRS or auto_serialization.STREAM in pins:
        pins['serialization'] = file_hash(auto_serialization.__file__)
    if candidate.path.startswith('src/Game/GameEvents/'):
        from . import auto_type_events
        pins['reader'] = file_hash(auto_type_events.__file__)
    rules = policy if candidate.plan.get('destructor_family') else auto_owner_issues.ordinary_rules(policy)
    rules = auto_owner_cache.order_rules(candidate, live, rules)
    current = None
    if not partial and 'description' in candidate.plan:
        current = auto_owner_cache.inputs(candidate, live, RUNTIME, pins, rules, limit)
        if headers._path(candidate.view.root, 'state/owners/blocked/'+current.stamp+'.json').is_file():
            return current, current
        if equivalent := auto_owner_cache.unaffected(candidate, current, rules, limit):
            return current, equivalent
    # Existing partial receipts and pending transactions must retain their
    # original identifiers. Probe old rejections before scheduling work.
    checkpoint = candidate.checkpoint
    if isinstance(checkpoint, dict) and 'results' in checkpoint:
        checkpoint = {k: v for k, v in checkpoint.items() if k != 'snapshot'}
    stamp = digest([key, checkpoint, pins, rules, limit])
    if auto_owner_issues.weak_binding(candidate, stamp):
        from . import auto_weak_inline
        rule = file_hash(auto_weak_inline.__file__)
        if partial or not auto_owner_cache.prior_repair(candidate, stamp, 'binding', rule):
            pins['weak_inline'] = rule
            stamp = digest([key, checkpoint, pins, rules, limit])
    from . import auto_owner_slice
    if auto_owner_slice.applicable(candidate, stamp):
        rule = file_hash(auto_owner_slice.__file__)
        if partial or not auto_owner_cache.prior_repair(candidate, stamp, 'weak-members', rule):
            pins['weak_members'] = rule
            stamp = digest([key, checkpoint, pins, rules, limit])
    legacy = auto_owner_cache.Key(checkpoint, pins, stamp)
    return current or legacy, legacy


def _inputs(candidate, live, limit, policy, storage, parked):
    """Repair consumers must read the same active rejection as owner selection."""
    current, old = _keys(candidate, live, limit, policy, storage, parked)
    if current.stamp != old.stamp and headers._path(candidate.view.root, 'state/owners/blocked/'+old.stamp+'.json').is_file():
        return old
    return current


def _partial_key(*args):
    # Partial owner receipts predate private rejection reuse.
    _, published = _keys(*args, partial=True)
    return published.stamp


def _partial_inputs(accepted, live, desc, limit):
    from . import auto_storage
    policy, storage, _ = _rules()
    return {k: _partial_key(o, live, limit, policy, storage, auto_storage.parked(o))
            for k, o in accepted.items() if 'partial' in desc['units'][k]}


class _SelectionChecks:
    """Share only selection evidence between disjoint parts of one owner batch."""

    def __init__(self):
        self.providers = cache(auto_partial.providers)
        self.observations = []
        self.applied = None

    def partials(self, root, desc):
        if self.applied is None:
            self.applied = set()
            if any('partial' in r for r in desc['units'].values()):
                for _, proof in headers._receipts(root):
                    if proof['applied']:
                        self.applied.update(proof.get('partial_inputs', {}).values())
        return self.applied


def _pool(config, candidates, scope, live, desc, limit, requested, *, defer=True, checks=None):
    """Use the same current rejection keys for local priority and the advisory ledger."""
    from . import auto_storage
    waiting = {}
    ready = []
    checks = checks or _SelectionChecks()
    observations = checks.observations
    policy, storage, prior = _rules()
    # All candidates see the same receipt snapshot during selection.
    # The next selection, including after each installation, reads it anew.
    providers = checks.providers
    applied = checks.partials(config.root, desc)
    for key, candidate in candidates.items():
        record = desc['units'].get(key, {})
        if key in desc['units'] and 'partial' not in record:
            continue
        if key not in scope or key in candidate.plan.get('experiments', {}):
            waiting[key] = 'outside validated discovery settings'
            continue
        parked = auto_storage.parked(candidate)
        # A parked data-only comparison needs an independent unit build.
        # It is eligible for a trial, never credited as an exact queue body.
        if not candidate.exact and not parked:
            waiting[key] = 'no exact queue body'
            continue
        args = candidate, live, limit, policy, storage, parked
        if 'partial' in record and _partial_key(*args) in applied:
            waiting[key] = 'waiting for new partial file evidence'
            continue
        current, (checkpoint, pins, legacy) = _keys(*args)
        path = headers._path(config.root, 'state/owners/blocked/'+current.stamp+'.json')
        direct = path if current.stamp == legacy else headers._path(config.root, 'state/owners/blocked/'+legacy+'.json')
        cached = direct
        if prior and not candidate.plan.get('destructor_family') and not cached.exists():
            rules, old = prior
            old_stamp = digest([key, checkpoint, dict(pins, storage=old), rules, limit])
            cached = headers._path(config.root, 'state/owners/blocked/'+old_stamp+'.json')
        if cached.is_file() and _unchanged(cached, desc, config.root, live, providers):
            trial = auto_owner_issues.observation(config.root, cached, candidate)
            if trial:
                observations.append((candidate, cached.stem, trial))
            if (cached == direct or trial and not auto_storage.applicable(candidate.path, trial)
                    or not trial and auto_owner_issues.baseline_failed(cached, candidate)):
                waiting[key] = 'unchanged blocked trial '+cached.stem
                continue
        ready.append((candidate, path))
    # Finish files with every mapped body ready before exploring their
    # possible providers. Neither ranking nor coverage establishes a match.
    from .auto_schedule import provider_yield
    ready.sort(key=lambda entry: (bool(getattr(entry[0], 'rows', {})) and entry[0].exact < len(entry[0].rows),
                                   not requested.get(entry[0].key), -provider_yield(config, entry[0].key),
                                   -len(requested.get(entry[0].key, ())), _priority(entry[0], live)))
    groups, priorities = auto_owner_issues.groups(config, observations, ready, installed=desc['units'])
    # Keep complete owners first. Among other eligible files, give the
    # first local trial to the largest set of recurring dependencies.
    if priorities:
        ready.sort(key=lambda entry: (entry[0].exact < len(entry[0].rows),
                                      -priorities.get(entry[0].key, (0, 0))[0],
                                      -priorities.get(entry[0].key, (0, 0))[1]))
    # A generated console family only gets compiler trials. Put it ahead
    # of broader searches once an ordinary mapped body is independently exact.
    ready.sort(key=lambda entry: not _console_ready(entry[0]))
    if defer:
        from . import auto_weak_window
        ready = auto_weak_window.coalesce(config, ready, waiting, live, desc, requested, providers)
    return ready, waiting, groups


def _console_ready(owner):
    return bool(owner.plan.get('console_family') and owner.exact)


def _shared(config, candidates, baseline, desc, limit, *, checks=None):
    """Try generated console files and consumers of checked shared declarations first."""
    live = hashes(baseline)
    local = {k: o for k, o in candidates.items() if k not in desc['units'] and o.exact
             and (_console_ready(o) or auto_reconcile.shared_header(o.dependencies, live))}
    if not local:
        return [], {}
    # The registered scope is checked again for every selected owner before
    # compilation. An advisory global storage search is unnecessary here.
    ready, waiting, _ = _pool(config, local, local, live, desc, limit, {}, defer=False, checks=checks)
    return ready, waiting


def _preselect(config, candidates, baseline, desc, units, limit, *, fill):
    """Keep the shared queue first. Without a registered lead, leave ordinary routing alone."""
    checks = _SelectionChecks()
    ready, waiting = _shared(config, candidates, baseline, desc, limit, checks=checks)
    if not ready:
        return [], waiting, None, 0
    scope = _registered(config)
    selected = [(o, p) for o, p in ready if scope.get(o.key) == o.path][:units]
    prefix = len(selected)
    if fill and 0 < prefix < units:
        # Every shared candidate has already had its rejection keys checked.
        # Rank the rest at the actual remaining width, including provider groups.
        seen = waiting.keys() | {o.key for o, _ in ready}
        others = {k: o for k, o in candidates.items() if k not in seen and scope.get(k) == o.path
                  and (k not in desc['units'] or 'partial' in desc['units'][k])}
        if others:
            checks.observations = [t for t in checks.observations if scope.get(t[0].key) == t[0].path]
            more, deferred = _select(config, others, scope, baseline, desc, units-prefix,
                                     None, limit, None, checks=checks)
            selected.extend(more)
            waiting.update(deferred)
    return selected, waiting, scope, prefix


_REJECTIONS = (
    'owner: different partial objects from identical inputs',
    'owner: joint build lost verified functions or complete units',
    'owner: conflicting joint object evidence',
    'owner: joint build did not retain every new body',
    'owner: joint build credited an unresolved slot',
)


def _replay_batch(config, image, baseline, live, desc, accepted, profile, details, first, *, registry=()):
    """On a joint conflict make one independent attempt at the first staged file."""
    from . import auto_diagnostics
    live = auto_diagnostics.refresh(config, baseline, live, desc)
    key = next(iter(accepted))
    if registry and not auto_registry_batch.preserved(config, image, live, desc, accepted, profile, details, registry):
        # A pending transaction must reproduce its entire recorded group.
        require(first and len(accepted) > 1, 'changed pending identifier registry comparison')
    else:
        try:
            records, counts = replay(config, image, baseline, live, desc, accepted, profile, details)
        except ReconError as error:
            if (not first or len(accepted) < 2 or str(error) not in _REJECTIONS
                    or details[key].get('unstable_objects')):
                raise
        else:
            return live, desc, accepted, records, counts
    live, desc = first
    live = auto_diagnostics.refresh(config, baseline, live, desc)
    for other in accepted.keys()-{key}:
        details[other].update(status='deferred', reason='separate partial replay')
    accepted = {key: accepted[key]}
    records, counts = replay(config, image, baseline, live, desc, accepted, profile, details)
    return live, desc, accepted, records, counts


def run(config, units=1, *, unit=None, limit=1, publish=False, study=None, shared_only=False, shared_first=False):
    """Called under the run lock. A dry run still compiles and compares, but never installs."""
    result = dict(status='blocked', owners={}, accepted=[])
    try:
        require(type(units) is int and units > 0 and type(limit) is int and limit > 0, 'invalid promotion bounds')
        root = config.root
        intent = pending(root)
        require(not intent or publish, 'resume pending owner publication with --apply')
        proof = auto.read(intent) if intent else None
        if proof:
            limit = proof['limit']
            require(type(limit) is int and limit > 0, 'invalid pending owner trial limit')
        _guard(root, intent)
        baseline = _live(root)
        if proof:
            baseline = restore(root, baseline, proof)
        desc = build.validate_description(json.loads(baseline[MAPPING]))
        live = {k: v for k, v in baseline.items() if k != MAPPING}
        queue = list(owners.candidates(config))
        from . import auto_binding_owner, auto_receiver
        queue = [auto_receiver.prefer(o, proof) if getattr(o, 'plan', {}).get('console_subset') else o
                 for o in queue]
        queue = [auto_binding_owner.specialize(o) for o in queue]
        candidates = {o.key: o for o in queue}
        require(len(candidates) == len(queue), 'duplicate owner queue')
        prefix = 0
        if shared_only or shared_first:
            require(not (shared_only and shared_first), 'conflicting owner priorities')
            require(not unit and not proof, 'cannot preselect a pending or named owner')
            selected, result['deferred'], scope, prefix = _preselect(
                config, candidates, baseline, desc, units, limit, fill=shared_first)
        else:
            scope = _registered(config)
            selected, result['deferred'] = _select(config, candidates, scope, baseline, desc, units, unit, limit, proof)
        if not selected:
            return dict(result, status='current', reason='no new eligible owners')
        study = study or ownership_profile.run(config, 4)
        require(study['status'] == 'validated', study.get('reason', 'validated compiler study required'))
        profile = ownership_profile.select(config, study['winner'], selected[0][0].key)
        image = ELF.read(config.original(PROGRAM))
        require(profile['status'] == 'validated' and profile['program'] == PROGRAM
                and sha256(image.data).hexdigest() == profile['program_sha256'], 'wrong production profile')
        accepted = {}
        # New partials and improvements may share a full replay. Recovery
        # must reproduce exactly the recorded group and order.
        group = bool(prefix or proof and len(proof['order']) > 1)
        staged_names = set()
        registry = set()
        first = None
        first_trial = None
        recorded = 0
        previews = {}
        width = 1 if proof or unit else min(4, getattr(config, 'compile_workers', 1))
        for index, (owner, blocked) in enumerate(selected):
            key = owner.key
            # A staged header invalidates every later preview. Finish the
            # priority group before spending compiles on ordinary owners.
            end = prefix if index < prefix else len(selected)
            if width > 1 and not accepted and not previews and index+1 < end:
                from . import auto_owner_batch
                batch = [o for o, _ in selected[index:min(index+width, end)]]
                _phase(config, 'comparing '+str(len(batch))+' independent owners')
                previews = auto_owner_batch.screen(config, image, batch, live, desc, profile, scope, limit, publish)
                require(_live(root) == baseline, 'changed production inputs')
            _phase(config, 'comparing '+owner.path)
            detail = result['owners'][key] = dict(source=owner.path, exact=owner.exact, total=len(owner.rows))
            try:
                owner.verify()
                prior_desc = desc
                if key in previews:
                    changes, desc = previews.pop(key).consume(config, owner, detail)
                else:
                    changes, desc = owners.attempt(config, image, owner, live, desc, profile, scope, limit, detail,
                                                  retain=publish and not proof, allow_partial=True)
            except owners.ERRORS as error:
                detail.update(status='blocked', reason=str(error))
                deterministic = (isinstance(error, auto_source_quality.Rejected)
                                 or str(error) == 'no complete, regression-free owner'
                                 or str(error).startswith('owner: header conflicts')
                                 or isinstance(error, comparison.CompileError)
                                 and str(error).startswith(key+' compiler exit 1 ')
                                 and ': error:' in str(error))
                if (isinstance(error, owners.DependencyMismatch) and publish and not proof
                        and blocked and not accepted):
                    owner.verify()
                    require(_live(root) == baseline, 'changed production inputs')
                    paths = sorted(error.expected | error.actual)
                    detail['dependency_mismatch'] = dict(
                        missing=sorted(error.expected - error.actual),
                        unexpected=sorted(error.actual - error.expected),
                        object_sha256=error.object_sha256, paths=paths,
                        inputs=_dependency_inputs(paths, hashes(live)))
                    deterministic = True
                if first and isinstance(error, owners.DependencyMismatch) and not proof:
                    # The changed include search is private to this batch.
                    detail.update(status='deferred', reason='separate partial replay')
                    break
                if (group or first) and not deterministic:
                    raise
                # After staging any owner the mappings and include search can
                # differ from the production snapshot used for selection.
                if publish and not proof and blocked and deterministic and not accepted:
                    atomic_json(blocked, _rejection(owner, detail, desc, live, root))
                    recorded += 1
                continue
            partial = 'partial' in desc['units'][key]
            # A partial upgrade can replace its own marked source. Only an
            # identifier extension with a fresh consumer check may change a
            # previously staged header. Keep all other overlaps separate.
            if accepted and (partial != bool(first) or first and (
                    (changes.keys() & live.keys()) - {owner.path}
                    or any(Path(p).name in staged_names for p in changes))):
                recheck = partial and first and auto_registry_batch.affected(
                    baseline, live, changes, owner, accepted, result['owners'], staged_names)
                if not recheck:
                    desc = prior_desc
                    detail.update(status='deferred', reason='separate partial replay')
                    break
                registry.update(recheck)
            # The next proposal must see every staged include, even if its own source is unrelated.
            previews.clear()
            detail.update(status='staged')
            live.update(changes)
            accepted[key] = owner
            if partial:
                if not first_trial:
                    first_trial = owner, blocked, prior_desc
                staged_names.update(Path(p).name for p in (*changes, *detail['reused']))
                if not first:
                    first = (live.copy(), desc)
        if proof:
            require(list(accepted) == proof['order'], 'changed pending owner group')
        if not accepted and recorded == len(selected):
            result['local_rejections'] = True
        require(accepted, 'no complete owners passed')
        try:
            live, desc, accepted, records, counts = _replay_batch(
                config, image, baseline, live, desc, accepted, profile, result['owners'], first if not proof else None,
                registry=registry)
        except ReconError as error:
            # Only a reproducible comparison failure on one isolated new
            # candidate can be deferred. Transport and integrity errors stop.
            # The first candidate either failed its separate replay or
            # produced two different objects from identical inputs.
            if publish and not proof and first_trial and first_trial[1] and str(error) in _REJECTIONS:
                owner, blocked, prior_desc = first_trial
                detail = result['owners'][owner.key]
                if detail.get('unstable_objects'):
                    owner.verify()
                    require(_live(root) == baseline, 'changed production inputs')
                else:
                    detail['joint_inputs'] = digest(prior_desc)
                detail.update(status='blocked', reason=str(error))
                atomic_json(blocked, _rejection(owner, detail, prior_desc, baseline, root))
                if recorded == len(result['owners'])-1:
                    result['local_rejections'] = True
            raise
        outputs = {p: data for p, data in live.items() if baseline.get(p) != data}
        outputs[MAPPING] = dumps(desc).encode()
        result.update(joint=counts, accepted=list(accepted),
                      partial_units=[k for k in accepted if 'partial' in desc['units'][k]])
        evidence = dict(version=2, applied=False, selection=ownership_profile.PATH, limit=limit,
                        owners={k: o.checkpoint for k, o in accepted.items()}, order=list(accepted),
                        before=hashes(baseline), outputs=hashes(outputs), units=records, joint=counts)
        if result['partial_units']:
            evidence['partial_inputs'] = _partial_inputs(accepted, hashes(live), desc, limit)
        # Check the same receipt conditions as automatic delivery before
        # writing any source. A dry run must exercise these checks too.
        from . import auto_commit
        auto_commit._partial_outputs(evidence, evidence['before'], evidence['outputs'])
        for owner in accepted.values():
            owner.verify()
        require(_registered(config) == scope and file_hash(config.original(PROGRAM)) == profile['program_sha256']
                and all(file_hash(headers._path(root, name)) == pin for name, pin in profile['pins'].items())
                and build.judge_hash() == profile['judge_sha256'], 'changed production proof inputs')
        if publish:
            result['receipt'] = install(root, intent, baseline, outputs, evidence)
        else:
            require(_live(root) == baseline, 'changed production inputs')
        outcome = 'published' if publish else 'verified'
        for key in accepted:
            result['owners'][key]['status'] = outcome
        result['status'] = outcome if len(accepted) == len(selected) else 'partial'
    except owners.ERRORS as error:
        result.update(status='blocked', reason=str(error))
    return result
