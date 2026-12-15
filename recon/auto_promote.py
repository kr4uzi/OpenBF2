"""Rebuild and install complete owners, with one replayable intent per batch."""
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path

from match import ELF, all as whole
from . import (assessment, auto, auto_completion, auto_coverage, auto_headers, auto_owner_issues, auto_owners as owners,
               auto_reconcile, auto_serialization, build, calibration, comparison, headers, journal, ownership_profile)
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


def _registered(config):
    registration, inputs, _ = ownership_profile.declaration(config)
    require(auto.read(config.root/ownership_profile.PATH) == registration, 'changed profile registration')
    doc = json.loads(inputs[registration['study']['discovery']['path']])
    paths = {key: 'src/'+name.removeprefix(ownership_profile.ROOT) for key, name in doc['units'].items()}
    enrolled = ownership_profile.enrolled(config)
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
    return {key: digest(desc['units'][key]) for key in keys & desc['units'].keys()}


def _unchanged(path, desc):
    try:
        detail = auto.read(path)
        # Legacy trials had no mapping pins. Retry when a provider is now present.
        return _foreign_mappings(detail, desc) == detail.get('foreign_mappings', {})
    except (AttributeError, KeyError, TypeError, ValueError):
        return False


def _production(rows, before, after, accepted):
    def exact(report):
        return Counter((r['unit'], r['address'], r['name'], r['size'])
                       for r in report['ledger'] if r['state'] == 'exact')
    def complete(report):
        return {r['unit'] for r in report['units'] if r['verdict'] == 'complete'}
    require(not exact(before)-exact(after) and complete(before) | accepted.keys() <= complete(after),
            'joint build lost verified functions or complete units')
    require(all(not r.get('invalid_claim') and r.get('state') not in ('overlapping', 'different') for group in
                ('gaps', 'weak_symbols', 'contributions', 'appended_symbols')
                for r in after['joint'][group]), 'conflicting joint object evidence')
    measured = Counter((r['unit'], int(r['address'], 16), r['size'])
                       for r in after['ledger'] if r['state'] == 'exact')
    required = Counter((k, i['address'], i['size']) for k, owner in accepted.items() for i in owner.items.values())
    require(not required-measured, 'joint build did not retain every new body')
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


def _records(config, image, desc, rows, accepted, profile, files, trials, current):
    """Check every registered body again on fresh objects, including the old tree's consumers."""
    records = []
    obligations = [(p, r, r['after']) for p, r in headers.accepted_units(config.root)]
    for path in (config.root/'results/functions').glob('*.json'):
        receipt = auto.read(path)
        obligations.append((path, receipt['identity'], receipt['after']))
    require(all(i['program'] == PROGRAM and i['program_sha256'] == profile['program_sha256']
                and i['unit'] in rows and i['unit'] not in accepted for _, i, _ in obligations),
            'removed or changed production identity')
    by_id = {build.record_key(s): s for s in image.symtab if s.kind == 2}
    for key, record in sorted(desc['units'].items()):
        if key == RUNTIME:
            continue
        slots = record.get('bodies', {})
        require(slots, 'missing mapped bodies '+key)
        items = {s: dict(address=by_id[s].value, size=by_id[s].size) for s in slots}
        row = rows[key]
        judge, report, results, complete = owners.compare(image, rows, key, items)
        provider = proof = None
        if not complete:
            provider = owners.joint_request(judge, report, results, auto_coverage.foreign_literals(judge, report))
            proof = _joint_proof(key, provider, rows, current)
        moves = []
        if key in accepted:
            expected = {accepted[key].path, *trials[key]['headers'], *trials[key]['reused']}
            lost, moves = owners.check_history(config, image, accepted[key], profile, judge, results, complete)
            require(row['sha256'] == trials[key]['trials'][-1]['object_sha256']
                    and provider == trials[key]['trials'][-1].get('requires_joint_owner')
                    and owners.project(row['dependencies']) == expected
                    and not lost and moves == trials[key]['trials'][-1].get('relocated_literals', []),
                    'independent owner replay differs '+key)
        sid = min(results)
        after = dict(results[sid], dependencies=row['dependencies'], object_sha256=row['sha256'],
                     source_sha256=sha256(files[record['source']]).hexdigest())
        for path, identity, prior in obligations:
            if key == identity['unit']:
                require(not assessment.regressions(prior, after), 'lost verified facts from '+path.name)
        receipt = dict(program=PROGRAM, program_sha256=profile['program_sha256'], unit=key, symbol=sid,
                       name=by_id[sid].name, profile=profile['fingerprint'], source=record['source'],
                       description=digest(desc), judge=profile['judge_sha256'],
                       assessment=file_hash(assessment.__file__), comparison=file_hash(comparison.__file__),
                       options=profile['spec'], toolchain=profile['identity'], experiment=profile['experiment'],
                       compiler_sha256=profile['compiler_sha256'], after=headers._summary(after))
        if moves:
            receipt['relocated_literals'] = moves
        if proof:
            receipt['joint_discard'] = proof
        if 'runtime' in report:
            receipt.update(runtime=dict(unit=RUNTIME, object_sha256=rows[RUNTIME]['sha256']),
                           runtime_proof=after['runtime'])
        records.append(receipt)
    return records


def replay(config, image, baseline, files, desc, accepted, profile, trials):
    """Check for include shadowing, changed objects, lost facts and joint attribution changes."""
    old = build.validate_description(json.loads(baseline[MAPPING]))
    with calibration.workspace(config) as tmp:
        before = owners.compile_tree(config, Path(tmp)/'before', {k: v for k, v in baseline.items() if k != MAPPING},
                                     old, profile, old['units'])
        after = owners.compile_tree(config, Path(tmp)/'after', files, desc, profile, desc['units'])
        require(all(row['sha256'] == after[k]['sha256'] for k, row in before.items()),
                'production object changed under new headers')
        previous = whole.measure(image, list(before.values()))
        current = whole.measure(image, list(after.values()))
        units = _records(config, image, desc, after, accepted, profile, files, trials, current)
        return units, _production(after, previous, current, accepted)


def _select(config, candidates, scope, baseline, desc, units, unit, limit, pending_proof):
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
        if unit in desc['units']:
            path = candidates[unit].path
            require(desc['units'][unit].get('source') == path and path in baseline, 'inconsistent mapped owner')
            return [], {unit: 'already mapped'}
        return [(candidates[unit], None)], {}
    ready, waiting, _ = _pool(config, candidates, scope, hashes(baseline), desc, limit,
                              auto_coverage.providers(config))
    return ready[:units], waiting


def _rules():
    from . import auto_startup, auto_storage
    policy = [file_hash(m.__file__) for m in (owners, auto_headers, auto_completion, auto_coverage,
                                              comparison, auto_startup)]
    storage = file_hash(auto_storage.__file__)
    return policy, storage, auto_owner_issues.previous(auto_owner_issues.ordinary_rules(policy), storage)


def _pool(config, candidates, scope, live, desc, limit, requested):
    """Use the same current rejection keys for local priority and the advisory ledger."""
    from . import auto_storage
    waiting = {}
    ready = []
    observations = []
    policy, storage, prior = _rules()
    for key, candidate in candidates.items():
        if key in desc['units']:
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
        # An unrelated new owner does not change the available header closure.
        dependencies = owners.project(candidate.dependencies)
        pins = {p: live[p] for p in dependencies if p in live}
        if parked:
            pins['parked_storage'] = digest(parked)
        # An independently checked local input table can introduce a new
        # dependency even when the original candidate did not include it.
        pins[auto_storage.INPUT] = live.get(auto_storage.INPUT)
        pins['storage'] = storage
        pins.update(auto_reconcile.pins(dependencies, live))
        if candidate.path in auto_serialization.PAIRS:
            pins[auto_serialization.DEBUG] = live.get(auto_serialization.DEBUG, sha256(b'').hexdigest())
        if candidate.path in auto_serialization.PAIRS or auto_serialization.STREAM in pins:
            pins['serialization'] = file_hash(auto_serialization.__file__)
        # The queue snapshot also covers unrelated source files. Memoize
        # this owner's actual compiler results, including its dependencies.
        # Pending publication above still requires the complete checkpoint.
        checkpoint = candidate.checkpoint
        if isinstance(checkpoint, dict) and 'results' in checkpoint:
            checkpoint = {k: v for k, v in checkpoint.items() if k != 'snapshot'}
        rules = policy if candidate.plan.get('destructor_family') else auto_owner_issues.ordinary_rules(policy)
        stamp = digest([key, checkpoint, pins, rules, limit])
        path = headers._path(config.root, 'state/owners/blocked/'+stamp+'.json')
        cached = path
        if prior and not candidate.plan.get('destructor_family') and not path.exists():
            rules, old = prior
            old_stamp = digest([key, checkpoint, dict(pins, storage=old), rules, limit])
            cached = headers._path(config.root, 'state/owners/blocked/'+old_stamp+'.json')
        if cached.is_file() and _unchanged(cached, desc):
            trial = auto_owner_issues.observation(config.root, cached, candidate)
            if trial:
                observations.append((candidate, cached.stem, trial))
            if (cached == path or trial and not auto_storage.applicable(candidate.path, trial)
                    or not trial and auto_owner_issues.baseline_failed(cached, candidate)):
                waiting[key] = 'unchanged blocked trial '+cached.stem
                continue
        ready.append((candidate, path))
    # Finish files with every mapped body ready before exploring their
    # possible providers. Neither ranking nor coverage establishes a match.
    ready.sort(key=lambda entry: (bool(getattr(entry[0], 'rows', {})) and entry[0].exact < len(entry[0].rows),
                                   entry[0].key not in requested, _priority(entry[0], live)))
    groups, priorities = auto_owner_issues.groups(config, observations, ready)
    # Keep complete owners first. Among other eligible files, give the
    # first local trial to the largest set of recurring dependencies.
    if priorities:
        ready.sort(key=lambda entry: (entry[0].exact < len(entry[0].rows),
                                      -priorities.get(entry[0].key, 0)))
    return ready, waiting, groups


def run(config, units=1, *, unit=None, limit=1, publish=False, study=None):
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
        scope = _registered(config)
        queue = list(owners.candidates(config))
        candidates = {o.key: o for o in queue}
        require(len(candidates) == len(queue), 'duplicate owner queue')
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
        recorded = 0
        for owner, blocked in selected:
            key = owner.key
            detail = result['owners'][key] = dict(source=owner.path, exact=owner.exact, total=len(owner.rows))
            try:
                owner.verify()
                changes, desc = owners.attempt(config, image, owner, live, desc, profile, scope, limit, detail,
                                              retain=publish and not proof)
            except owners.ERRORS as error:
                detail.update(status='blocked', reason=str(error))
                deterministic = (str(error) == 'no complete, regression-free owner'
                                 or str(error).startswith('owner: header conflicts')
                                 or isinstance(error, comparison.CompileError)
                                 and str(error).startswith(key+' compiler exit 1 ')
                                 and ': error:' in str(error))
                # After staging any owner the mappings and include search can
                # differ from the production snapshot used for selection.
                if publish and not proof and blocked and deterministic and not accepted:
                    atomic_json(blocked, dict(detail, foreign_mappings=_foreign_mappings(detail, desc)))
                    recorded += 1
                continue
            detail.update(status='staged')
            live.update(changes)
            accepted[key] = owner
        if not accepted and recorded == len(selected):
            result['local_rejections'] = True
        require(accepted, 'no complete owners passed')
        outputs = {p: data for p, data in live.items() if baseline.get(p) != data}
        outputs[MAPPING] = dumps(desc).encode()
        records, counts = replay(config, image, baseline, live, desc, accepted, profile, result['owners'])
        result.update(joint=counts, accepted=list(accepted))
        evidence = dict(version=2, applied=False, selection=ownership_profile.PATH, limit=limit,
                        owners={k: o.checkpoint for k, o in accepted.items()}, order=list(accepted),
                        before=hashes(baseline), outputs=hashes(outputs), units=records, joint=counts)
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
