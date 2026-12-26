"""Prepare new production owners from frozen queue snapshots. No live source writes here."""
from dataclasses import dataclass
from hashlib import sha256
from itertools import chain, islice
import json
from pathlib import Path
import re
from types import SimpleNamespace

from match import ELF, Unusable
from match.unit import run_unit
from . import (assessment, auto_build, auto, auto_completion, auto_discover, auto_extend, auto_headers,
               auto_partial, auto_plan, auto_publish, auto_reconcile, auto_slots, auto_startup, auto_storage, build, calibration, comparison, headers,
               stream_stage, stream_units, type_check)
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest, file_hash


PROGRAM = auto_plan.PROGRAM
MAPPING = 'targets/'+PROGRAM+'/build.json'
RUNTIME = stream_stage.RUNTIME
ERRORS = (ReconError, Unusable, OSError, ValueError, KeyError)


def require(ok, message):
    if not ok:
        raise ReconError('owner: '+message)


def hashes(files):
    return {k: sha256(v).hexdigest() for k, v in files.items()}


def project(dependencies):
    return {v['path'].removeprefix('/checkout/') for v in dependencies.values() if v != 'kit'}


@dataclass
class Owner:
    view: object
    state: dict
    plan: dict
    key: str
    items: dict
    rows: dict

    @property
    def path(self):
        return self.plan['units'][self.key]

    @property
    def exact(self):
        return sum(r['state'] == 'exact' for r in self.rows.values())

    @property
    def dependencies(self):
        return next(iter(self.rows.values()))['dependencies']

    @property
    def checkpoint(self):
        return dict(plan=digest(self.plan), snapshot=self.state['snapshot'], results=digest(self.rows))

    def verify(self):
        require(not auto.paused(self.view), 'pause file')
        folder = auto_plan.folder(self.view)
        require(auto.read(folder/'run.json') == self.state, 'queue changed during comparison')
        plan, _, rows = auto_publish._queue(self.view, folder, self.state)
        require(plan == self.plan and self.rows == {s: rows[s] for s in self.items},
                'different queue checkpoint')

    def proposal(self, live, desc, profile, scope):
        path = self.path
        require(self.key in scope and scope[self.key] == path, 'outside validated discovery paths')
        require(self.key not in self.plan.get('experiments', {}) and all(
            profile[k] == self.plan['profile'][k] for k in
            ('program', 'program_sha256', 'kit', 'language', 'identity', 'judge_sha256', 'spec')),
            'experimental settings or profile drift')
        prior = desc['units'].get(self.key)
        if prior is not None:
            require('partial' in prior and prior['source'] == path and path in live and
                    auto_partial.validate_marks(live[path].decode(), self.key, prior['bodies'], prior['partial']),
                    'missing or changed partial file')
            live = {p: v for p, v in live.items() if p != path}
        require(path.casefold() not in {p.casefold() for p in live}, 'source or mapping already present')
        require(re.fullmatch(r'src/(?:[\w-]+/)*[\w-]+\.cpp', path, re.ASCII), 'unsupported source path')
        record = self.plan['description']['units'][self.key]
        require(record['kind'] == 'source' and record['source'] == path and record['name'] == Path(path).name
                and record['bodies'].keys() == self.items.keys()
                and self.plan['description']['option_sets'][record['option_set']] == profile['spec'],
                'inconsistent isolated mapping')
        tree = auto_plan.folder(self.view)/'current'
        deps = self.dependencies
        require(path in project(deps) and build.dependency_hashes(tree, deps) == deps
                and len({r['object_sha256'] for r in self.rows.values()}) == 1
                and all(r['dependencies'] == deps and r['source_sha256'] == self.state['files'][path]
                        for r in self.rows.values()), 'inconsistent queue object or dependencies')
        files = {p: build.tree_path(tree, p).read_bytes() for p in project(deps)}
        require(hashes(files).items() <= self.state['files'].items(), 'changed isolated input')
        files, production, overlay = auto_reconcile.prepare(
            path, files, live, config=self.view, dedicated='-DDEDICATED=1' in profile['spec']['options'])
        needed = files.keys()-{path}
        require(not overlay['conflicts'], 'header conflicts '+str(overlay['conflicts'])[:1024])
        changes = overlay['changes']
        from . import auto_stream_header
        require(not auto_stream_header.joint_required(live, changes),
                'header conflicts in Core/Debug.h: stream return type requires joint consumer replay')
        changes[path] = self.clean(files[path])
        # A later partial upgrade can still start from the older private method.
        # Re-prove the diagnostic and account for its header in the compiler scan.
        from . import auto_camera_diagnostic
        if prior and path == auto_camera_diagnostic.PATH:
            changes[path], extra = auto_camera_diagnostic.upgrade(self.view, changes[path], live)
            production = production | extra
        auto_headers._includes(path, changes[path].decode(), live.keys() | files.keys(), needed | production)
        sets = desc['option_sets'].copy()
        option = next((k for k, spec in sets.items() if spec == profile['spec']), None)
        if not option:
            option = 'game-'+digest(profile['spec'])[:12]
            require(option not in sets, 'conflicting option set')
            sets[option] = profile['spec']
        new = dict(kind='source', source=path, name=record['name'], option_set=option, bodies=record['bodies'])
        if prior is not None:
            require(all(prior.get(k) == v for k, v in new.items()), 'changed partial file mapping')
        mapping = dict(desc, option_sets=sets, units=desc['units'] | {self.key: new})
        return changes, build.validate_description(mapping), sorted(production | set(overlay['reused']))

    def clean(self, data):
        """Remove unreviewed annotations and derive every slot from the marked prototype again."""
        text = data.decode()
        original = self.plan['description']['units'][self.key]['bodies']
        for slot in original.values():
            text = text.replace('/* recon:'+slot+' */ ', '').replace(' /* end:'+slot+' */', '')
        plain = auto_headers._clean(text.encode())
        plain = re.sub(r'\{\n\n', '{\n', plain)
        plain = re.sub(r'\n\n(?=[ \t]*\})', '\n', plain)
        comparison.style(plain, header=True)
        marked, slots, rejected = auto_slots.map_slots(
            plain, {s: i['prototype'] for s, i in self.items.items()},
            destructor=self.plan.get('destructor_family', {}).get('D1'))
        require(not rejected and slots == original and all(
            auto_slots.declarations(marked, slot, '') == auto_slots.declarations(data.decode(), slot, '')
            for slot in slots.values()), 'changed body mapping')
        if 'BF_ASSERT(' not in marked:
            return marked.encode()
        from . import auto_assert_lines, auto_diagnostic_family
        data = auto_assert_lines.annotate(self.view, self.path, marked.encode())
        return auto_diagnostic_family.annotate(self.view, self.path, data)


def queues(config):
    yield auto_extend.extended(config)
    for key in auto_discover.status(config).get('owners', {}):
        yield auto_discover.owner_view(config, key)


def candidates(config):
    for view in queues(config):
        folder = auto_plan.folder(view)
        if not (folder/'run.json').exists():
            continue
        state = auto.read(folder/'run.json')
        if not state.get('snapshot') or {'pending', 'paused', 'active', 'pending_type'} & state.keys():
            continue
        plan, items, rows = auto_publish._queue(view, folder, state)
        for key in plan['units']:
            group = {r['symbol']: r for r in items if r['unit'] == key}
            if group:
                yield Owner(view, state, plan, key, group, {s: rows[s] for s in group})


def compile_tree(config, work, files, desc, profile, keys):
    """Use a new object directory on every call, including the independent replay."""
    for key in keys:
        record = desc['units'][key]
        option = record.get('option_set', desc['defaults'].get(build.language(record['name'])))
        require(desc['option_sets'].get(option) == profile['spec'], 'unregistered build settings '+key)
        if key == RUNTIME:
            require(record['kind'] == 'library' and record['name'] == 'crtstuff.c'
                    and not record['source'] and not record.get('member')
                    and record['input'] == stream_units.runtime_input(config), 'unexpected runtime provider')
        else:
            require(record['kind'] == 'source' and record['source'] in files
                    and record['name'] == Path(record['source']).name, 'unexpected source input '+key)
    tree = work/'tree'
    for name, data in files.items():
        atomic_bytes(build.tree_path(tree, name), data)
    atomic_json(work/'build.json', desc)
    isolated = SimpleNamespace(root=tree, original=config.original, kit_config=config)
    manifest = auto_build.compile_units(isolated, PROGRAM, units=sorted(keys), description=work/'build.json',
                           manifest=work/'manifest.json', cache=work/'objects')
    rows = {r['unit']: r for r in manifest['units']}
    require(len(rows) == len(manifest['units']) and rows.keys() == set(keys)
            and manifest['program_sha256'] == profile['program_sha256']
            and build.judge_hash() == profile['judge_sha256'], 'different program, judge or population')
    for key, row in rows.items():
        library = key == RUNTIME
        if row['status'] == 'failed':
            log = Path(row['log']).read_text(errors='replace')[:1024] if 'log' in row else ''
            raise comparison.CompileError(key+' '+row['reason']+' '+log)
        require(row['status'] == ('library' if library else 'built')
                and row['kind'] == ('library' if library else 'source')
                and row['identity'] == dict(profile['identity'], options=profile['spec'])
                and file_hash(row['object']) == row['sha256'], 'unverified compiler or object '+key)
        if library:
            require(row['sha256'] == stream_units.CRT_SHA and
                    desc['units'][key]['input'] == stream_units.runtime_input(config), 'changed runtime provider')
        else:
            deps = row['dependencies']
            require(build.dependency_hashes(tree, deps) == deps and
                    desc['units'][key]['source'] in project(deps), 'changed build dependencies '+key)
    require(comparison.source_inputs(tree) == hashes(files), 'changed staging inputs')
    return rows


def compare(image, rows, key, items, *, measurement=None):
    if measurement is None:
        from . import auto_analysis
        measurement = auto_analysis.for_image(image)
    row = rows[key]
    obj = ELF.read(row['object'])
    runtime = None
    if key in stream_stage.FILES or key in comparison._EXTRA_RUNTIME_UNITS or any(
            s.name == stream_units.HANDLE and not s.section for s in obj.symtab):
        provider = ELF.read(rows[RUNTIME]['object'])
        if hasattr(measurement, 'provider'):
            provider = measurement.provider(provider)
        runtime = int(RUNTIME.split(':')[1]), provider
    shared = {} if measurement is None else dict(_measurement=measurement)
    judge, report, code = run_unit(image, obj, int(key.split(':')[1]), runtime=runtime, **shared)
    require(build.record_key(judge.record) == key and report['object_sha256'] == row['sha256'],
            'wrong compared owner')
    facts = type_check.unit_facts(judge, report, None)
    layout = {(r['symbol_table'], r['symbol_index']): r for r in judge.layout}
    results = {}
    for sid, item in items.items():
        original = layout.get(tuple(map(int, sid.split(':'))), {})
        if original.get('unit_basis') == 'ambiguous' and len(json.loads(original['unit_candidates'])) > 1:
            from . import auto_gaps
            target = auto_gaps.checked_target(image, judge, key, sid, original)
        else:
            target = assessment.resolve(image, key, sid, layout=layout)
        require(target.binding in (0, 1) and (target.value, target.size) == (item['address'], item['size']),
                'wrong function identity '+sid)
        results[sid] = assessment.from_report(image, obj, target, judge, report, runtime=runtime)
    complete = (not code and report['state'] == 'complete' and not facts['binding_conflicts']
                and all(r['state'] == 'exact' and type_check.supported(facts, s) for s, r in results.items()))
    return judge, report, results, complete


def joint_request(judge, report, results, literals):
    """Select a bounded replay. This is never sufficient for installation."""
    if len(literals) != 1 or not results or report['state'] != 'incomplete':
        return None
    failed = [r for r in report['checks'] if r['state'] not in ('exact', 'boundary')]
    if (any(r['state'] != 'unverified' for r in failed) or
            [r['check'] for r in failed if r['check'] != 'extent'] != ['coverage']):
        return None
    facts = type_check.unit_facts(judge, report, None)
    if not facts['binding_conflicts'] and all(
            r['state'] == 'exact' and type_check.supported(facts, s) for s, r in results.items()):
        return literals[0]['owner']


def _lost(before, results, moves=()):
    """Compare the same facts, translating only independently proved object labels."""
    def label(offset, size):
        return 'checks rodata '+json.dumps(dict(name=f'.rodata.str1.1+0x{offset:x}', size=size), sort_keys=True)

    names = {label(m['before'], m['size']): label(m['after'], m['size']) for m in moves}
    lost = set()
    for sid, result in results.items():
        prior = before[sid]
        if names:
            prior = dict(prior, facts=[names.get(f, f) for f in prior['facts']])
        lost.update(assessment.regressions(prior, result))
    return sorted(lost)


def check_history(config, image, owner, profile, judge, results, complete):
    """Rebuild the frozen input if only mergeable string offsets appear to have moved."""
    from . import auto_coverage
    lost = _lost(owner.rows, results)
    if not complete or not lost or not all(f.startswith('checks rodata ') for f in lost):
        return lost, []
    tree = auto_plan.folder(owner.view)/'current'
    files = {p: build.tree_path(tree, p).read_bytes() for p in project(owner.dependencies)}
    require(hashes(files).items() <= owner.state['files'].items(), 'changed literal replay input')
    desc = owner.plan['description']
    keys = {owner.key}
    if RUNTIME in desc['units']:
        keys.add(RUNTIME)
    with calibration.workspace(config) as tmp:
        rows = compile_tree(config, Path(tmp), files, desc, profile, keys)
        row = rows[owner.key]
        require(row['dependencies'] == owner.dependencies and
                all(row['sha256'] == r['object_sha256'] for r in owner.rows.values()),
                'literal replay did not reproduce the queue object')
        prior, _, baseline, _ = compare(image, rows, owner.key, owner.items)
        require(all(r['facts'] == owner.rows[s]['facts'] for s, r in baseline.items()),
                'literal replay did not reproduce the queue facts')
        moves = auto_coverage.relocated_literals(prior, judge)
    return _lost(owner.rows, results, moves), moves


class DependencyMismatch(ReconError):
    """Two independent builds agree with each other but not the proposed inputs."""

    def __init__(self, expected, actual, object_sha256):
        super().__init__('owner: different project dependency set')
        self.expected = expected
        self.actual = actual
        self.object_sha256 = object_sha256


def trial(config, image, owner, files, desc, profile, expected):
    from . import auto_source_quality
    auto_source_quality.marked(files[owner.path])
    with calibration.workspace(config) as tmp:
        rows = compile_tree(config, Path(tmp), files, desc, profile, {owner.key, RUNTIME})
        row = rows[owner.key]
        actual = project(row['dependencies'])
        if actual != expected:
            # Never classify a changing manifest or a failed confirmation as
            # an ordinary candidate error, even if the compiler emits a diagnostic.
            with calibration.workspace(config) as fresh:
                try:
                    repeat = compile_tree(config, Path(fresh), files, desc, profile, {owner.key, RUNTIME})[owner.key]
                except comparison.CompileError as error:
                    raise ReconError(str(error)) from error
                require(row['dependencies'] == repeat['dependencies'] and row['sha256'] == repeat['sha256'],
                        'unstable dependency comparison')
            raise DependencyMismatch(expected, actual, row['sha256'])
        evaluate = getattr(config, 'evaluate_owner', None)
        verdict = evaluate(owner, rows, desc['units'].keys()) if evaluate else None
        if verdict is None:
            verdict = _assess(image, owner, rows, desc['units'], config=config, profile=profile)
        detail, report, passed = verdict
        if passed and 'runtime' in report:
            desc['units'][owner.key]['runtime'] = RUNTIME
        return verdict


def _assess(image, owner, rows, scope, *, config=None, profile=None, measurement=None):
    """Only plain results cross the process boundary. A literal replay needs the compiler."""
    from . import auto_coverage
    row = rows[owner.key]
    options = {} if measurement is None else dict(measurement=measurement)
    judge, report, results, complete = compare(image, rows, owner.key, owner.items, **options)
    if config is None and complete and _lost(owner.rows, results):
        return None
    lost, moves = check_history(config, image, owner, profile, judge, results, complete)
    detail = dict(state=report['state'], counts=report['counts'], object_sha256=row['sha256'],
                  exact=sum(r['state'] == 'exact' for r in results.values()), regressions=lost[:5],
                  tasks=auto_completion.tasks(report))
    if moves:
        detail['relocated_literals'] = moves
    # Keep individual gains visible even if an unrelated contribution blocks installation.
    detail['new_matches'] = {s: owner.items[s]['size'] for s, r in results.items()
                             if r['state'] == 'exact' and owner.rows[s]['state'] != 'exact'}
    if not complete:
        partial = auto_partial.classify(judge, report, results)
        if (not lost and partial is not None and not owner.plan.get('destructor_family')
                and all(s not in partial for s, r in owner.rows.items() if r['state'] == 'exact')):
            detail.update(partial=partial, uses_runtime='runtime' in report,
                          weak_differences=auto_partial.weak_differences(report))
        detail['foreign_literals'] = auto_coverage.foreign_literals(judge, report)
        runtime = (int(RUNTIME.split(':')[1]), ELF.read(rows[RUNTIME]['object'])) if 'runtime' in report else None
        storage = auto_coverage.storage(judge, report, owner.items, results, runtime)
        if storage:
            detail['unresolved_storage'] = storage
        provider = joint_request(judge, report, results, detail['foreign_literals'])
        if provider and not lost:
            if provider in scope:
                detail['requires_joint_owner'] = provider
            else:
                detail['missing_provider'] = provider
    return detail, report, not lost and (complete or 'requires_joint_owner' in detail)


def _retain(config, owner, files, detail):
    """Keep a private, content-addressed trial for further work. Never use it as evidence."""
    key = digest([owner.checkpoint, hashes(files), detail])
    base = 'state/owners/trials/'+key+'/'
    for name, data in files.items():
        atomic_bytes(headers._path(config.root, base+name), data)
    atomic_json(headers._path(config.root, base+'trial.json'),
                dict(checkpoint=owner.checkpoint, files=hashes(files), comparison=detail))
    return base


def _proposals(owner, files, report, image):
    for retry in auto_storage.retries(owner, files):
        # The declared source dependencies and startup are independent of
        # the parked body. Rebuild both together under the same trial limit.
        options = auto_completion.proposals(owner.path, files | retry['changes'], report, image=image)
        first = next(options, {})
        if first.get('reused') and first['changes'].keys() == {owner.path}:
            retry.update(changes=first['changes'], reused=first['reused'],
                         reason=retry['reason']+' '+first['reason'])
        yield retry
    yield from auto_completion.proposals(owner.path, files, report, image=image)


def _rank(detail):
    # Removing an extra compiler-emitted definition need not add an exact check.
    counts = detail['counts']
    gaps = sum(counts.get(k, 0) for k in ('different', 'missing', 'extra', 'unverified'))
    return detail['exact'], counts['exact'], -gaps


def _alternatives(owner, image, live, changes, expected, report, parent, limit, *, missing=()):
    from . import auto_type_events
    files = live | changes

    def applicable():
        # Moving a definition inline needs both the source and its header.
        # Skip the entire proposal before seeding other trials if that
        # header is only borrowed. Unknown paths still fail the guard below.
        reused = {p for p in expected - changes.keys() if p in live and p.endswith('.h')}
        for option in _proposals(owner, files, report, image):
            outside = option['changes'].keys() - changes.keys()
            if outside and outside <= reused:
                continue
            yield option

    options = applicable()
    first = next(options, None)
    if first:
        options = chain((first,), options)
    # Check the shared initialization and linkage hypotheses together with
    # the ordinary storage repair. Keep that repair as an independent fallback.
    seed = first if first and first['kind'] in ('data', 'startup', 'storage', 'combined') else {}
    edits = seed.get('changes', {})
    extra = auto_startup.propose(image, owner.path, files | edits, changes, report)
    if extra:
        combined = dict(seed, kind='initialization', changes=edits | extra,
                        reason='Recheck file-local initialization and original symbol linkage.')
        options = chain((combined,), options)
    # Keep the independent startup trial if the source spelling fails. The
    # alternative is usable only if the reader itself newly matches.
    if owner.path.startswith('src/Game/GameEvents/'):
        staged = edits | (extra or {})
        text = staged.get(owner.path, files[owner.path]).decode()
        reader = auto_type_events.repair_reader(image, owner.path, text, report)
        if reader:
            sid, source = reader
            trial = dict(seed, kind='scalar-reader', reader=sid, changes=staged | {owner.path: source.encode()},
                         reason='Check separate scalar temporaries at the linked stream reads.')
            options = chain((trial,), options)
    if missing:
        # All group trials share the ordinary completion allowance.
        from . import auto_owner_slice
        options = chain(auto_owner_slice.alternatives(owner, image, changes, files, expected, report, missing),
                        options)
    if missing and owner.plan.get('console_family'):
        from . import auto_binding_streams
        options = chain(auto_binding_streams.proposals(owner, image, changes[owner.path], set(missing)), options)
    for proposal in islice(options, limit+1):
        edits = proposal['changes'].copy()
        additional = set(proposal.get('reused', [])) - expected
        require(additional <= live.keys() and additional <= {auto_completion._INPUT},
                'unverified extra dependency')
        require(edits.keys() <= changes.keys(), 'repair outside new source or staged headers')
        for name, data in edits.items():
            if name == owner.path:
                edits[name] = owner.clean(data)
                auto_headers._includes(name, edits[name].decode(), files.keys(), expected | additional)
            else:
                comparison.style(data.decode(), header=True)
        note = dict(kind=proposal['kind'], reason=proposal['reason'])
        if proposal['kind'] == 'scalar-reader':
            note['reader'] = proposal['reader']
        if parent:
            note['parent'] = parent
        yield changes | edits, expected | additional, note


def attempt(config, image, owner, live, desc, profile, scope, limit, result, *, retain=False, allow_partial=False):
    """Rebuild from the checkpoint on every replay. Saved trials are never trusted inputs."""
    changes, mapping, reused = owner.proposal(live, desc, profile, scope)
    result.update(reused=reused, headers=sorted(changes.keys()-{owner.path}), trials=[])
    expected = changes.keys() | set(reused)
    best, report, passed = trial(config, image, owner, live | changes, mapping, profile, expected)
    trials = result['trials']
    trials.append(dict(kind='source', **best))
    if passed:
        return changes, mapping
    previous = desc['units'].get(owner.key, {}).get('partial')
    partials = []
    providers = None

    def consider(detail, edits, dependencies):
        nonlocal providers
        if not allow_partial or 'partial' not in detail or not auto_partial.improves(previous, detail['partial']):
            return
        if detail['weak_differences']:
            if providers is None:
                providers = auto_partial.providers(config.root)
            missing = set(detail['weak_differences']) - providers
            if missing:
                result['missing_weak'] = sorted(set(result.get('missing_weak', [])) | missing)
                return
        partials.append((_rank(detail), len(trials)-1, edits, dependencies))

    consider(best, changes, expected)
    missing = result.get('missing_weak') if previous is None else None
    pending = [_alternatives(owner, image, live, changes, expected, report, 0, limit, missing=missing)]
    seen = {digest(hashes(changes))}
    retained = None
    # An improvement gets first use of the remaining build budget. Fall back to
    # its parent's next proposal if the new report has no more supported edits.
    while pending and len(trials) <= limit:
        require(not auto.paused(owner.view), 'pause file')
        candidate = next(pending[-1], None)
        if candidate is None:
            pending.pop()
            continue
        edits, dependencies, note = candidate
        stamp = digest(hashes(edits))
        if stamp in seen:
            continue
        seen.add(stamp)
        try:
            detail, report, passed = trial(config, image, owner, live | edits, mapping, profile, dependencies)
        except comparison.CompileError as error:
            trials.append(dict(note, state='failed', error=str(error)))
            continue
        trials.append(dict(note, **detail))
        if note['kind'] == 'scalar-reader' and note['reader'] not in detail['new_matches']:
            continue
        if passed:
            result['reused'] = sorted(set(reused) | (dependencies - expected))
            return edits, mapping
        consider(detail, edits, dependencies)
        if (not detail['regressions'] and _rank(detail) > _rank(best)
                and best['new_matches'].keys() <= detail['new_matches'].keys()):
            best = detail
            retained = {name: (edits if name in edits else live)[name] for name in dependencies}
            pending.append(_alternatives(owner, image, live, edits, dependencies, report, len(trials)-1, limit))
    if partials:
        # Prefer a complete unit on every attempt. For a partial admission
        # retain the best checked object, which need not be the last attempt.
        _, index, edits, dependencies = max(partials, key=lambda entry: entry[0])
        chosen = trials[index]
        record = mapping['units'][owner.key]
        record['partial'] = chosen['partial']
        if chosen['uses_runtime']:
            record['runtime'] = RUNTIME
        annotated = auto_partial.mark(edits[owner.path].decode(), owner.key, record['bodies'], chosen['partial'])
        result.update(selected_trial=index, reused=sorted(set(reused) | (dependencies - expected)))
        return edits | {owner.path: annotated.encode()}, mapping
    if retain and retained:
        if hasattr(config, 'defer_retained_owner'):
            config.defer_retained_owner(retained, best)
        else:
            result['retained'] = _retain(config, owner, retained, best)
    raise ReconError('no complete, regression-free owner')
