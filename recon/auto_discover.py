"""Find additional isolated C++ owners from linked addresses and pinned source blobs."""
from collections import defaultdict
from contextlib import closing
from copy import copy
from hashlib import sha256
from pathlib import Path
import re
import sqlite3
import unicodedata

from match import ELF, Unusable
from . import (auto, auto_evidence, auto_extend, auto_issues, auto_plan, auto_profiles, auto_repair, auto_schedule, auto_slots, build,
               calibration, comparison, component_corpus, header_drafts, source, type_inventory)
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest


# These file records are reserved from worker training for independent validation.
RESERVED = frozenset(auto_profiles.UNITS) | frozenset(component_corpus.UNITS)
PREFIX = 'Code/BF2/'


def owner_view(config, unit, plan=None):
    from . import auto_boundary, auto_header_retry, auto_include_retry, auto_iterator
    view = copy(config)
    view.pool_unit = unit
    view.iterator_retry = view.header_retry = view.boundary_retry = view.include_retry = None
    base = auto_plan.folder(view)
    view.iterator_retry = auto_iterator.retry(base, unit)
    view.header_retry = auto_header_retry.retry(base, unit)
    view.boundary_retry = auto_boundary.retry(base, unit)
    sibling = base.with_name(unit+auto_include_retry.SUFFIX)
    view.include_retry = sibling.exists() or sibling.is_symlink() or 'include_retry' in (plan or {})
    if sum(map(bool, (view.header_retry, view.iterator_retry, view.boundary_retry, view.include_retry))) > 1:
        raise ReconError('ambiguous compiler retry '+unit)
    return view


def pool(config):
    root = build.tree_path(getattr(config, 'queue_root', config.root/'state'), 'auto-pool')
    if root.resolve() != root:
        raise ReconError('linked automatic pool')
    return root


def index(config):
    """The reference table can point at a file. It cannot grant ownership or a match."""
    path = config.root/'state/recon.db'
    if not path.is_file():
        raise ReconError('missing reference index')
    rows = defaultdict(set)
    with closing(sqlite3.connect(path.as_uri()+'?mode=ro', uri=True)) as db:
        for address, name, file in db.execute(
                'SELECT address, symbol, file FROM reference_entries WHERE program=? '
                'AND start > 0 AND end >= start', (auto_plan.PROGRAM,)):
            rows[int(address, 16), name].add(file)
    return rows


def owners(image, excluded, rows):
    records, files = defaultdict(list), defaultdict(set)
    for symbol in image.symtab:
        if symbol.kind == 4 and symbol.name.endswith('.cpp'):
            records[symbol.name].append(build.record_key(symbol))
    for paths in rows.values():
        for path in paths:
            if path.startswith(PREFIX) and path.endswith('.cpp'):
                relative = path[len(PREFIX):]
                if type_inventory._safe(relative):
                    files[Path(relative).name].add(relative)
    return {ids[0]: next(iter(files[name])) for name, ids in records.items()
            if len(ids) == 1 and ids[0] not in excluded and len(files[name]) == 1}


def indexed_paths(records, population, rows, known, excluded):
    """Resolve duplicate or differently cased filenames through independent strong definitions."""
    proposals, claims = {}, defaultdict(set)
    for key, filename in records.items():
        paths = set()
        for item in population.get(key, {}).values():
            sites = rows.get((item['address'], item['prototype']), ())
            if len(sites) != 1:
                continue
            path, = sites
            if (path.startswith(PREFIX) and path.endswith('.cpp') and type_inventory._safe(path[len(PREFIX):])
                    and Path(path).name.casefold() == filename.casefold()):
                relative = path[len(PREFIX):]
                paths.add(relative)
                claims[relative.casefold()].add(key)
        if len(paths) == 1:
            proposals[key], = paths
    occupied = {p.casefold() for p in known.values()}
    return {key: path for key, path in proposals.items()
            if key not in known and key not in excluded and path.casefold() not in occupied
            and claims[path.casefold()] == {key}}


def adapt(text):
    """Change unambiguous null literals only, leaving comments and strings intact."""
    code = source.masked(text)
    for match in reversed(list(re.finditer(r'\bnullptr\b', code))):
        text = text[:match.start()]+'0'+text[match.end():]
    comparison.style(text, header=True)
    return text


def dependencies(name, graph):
    closure = type_inventory.closure(graph, name)
    if len({unicodedata.normalize('NFC', f).casefold() for f in closure}) != len(closure):
        raise ValueError('colliding dependency paths')
    for path in closure:
        if graph['unresolved'][path]:
            raise ValueError('unresolved include in '+path)
        if name != path and path.endswith('.cpp'):
            raise ValueError('included translation unit '+path)
    return closure


def header_draft(profile, name, data, graph):
    """Use identical conversions for the isolated header survey and owner builds."""
    from . import auto_dedicated
    options = dict(linux_ia32=profile['program'] == 'bf2-linux-ia32',
                   dedicated='-DDEDICATED=1' in profile['spec']['options'])
    result = header_drafts.discovery(name, data, graph, **options)
    if result[2] and (projected := auto_dedicated.header(profile, data)):
        candidate = header_drafts.discovery(name, projected, graph, **options)
        if not candidate[2]:
            return candidate
    return result


def _values(path, marked, inputs, pinned, drafts_cache, profile, source_files, source_graph, local):
    values = {'src/'+path: marked.encode()}
    for name in inputs:
        if name == path:
            continue
        if name not in pinned and name not in drafts_cache:
            drafts_cache[name] = header_draft(profile, name, source_files[name], source_graph)
        data = local.get(name, pinned.get(name))
        if data is None:
            data, _, issues = drafts_cache[name]
            if issues:
                raise ValueError(name+' '+issues[0])
        values['src/'+name] = data
    try:
        header_drafts.check_discovery(values, drafts_cache)
    except ValueError as error:
        from . import auto_dedicated, auto_enum_projection
        if (not path.startswith('Game/Objects/') or not str(error).startswith('unresolved opaque enum use ')
                or not auto_dedicated._enabled(profile)):
            raise
        values = auto_enum_projection.project(values, drafts_cache)
    return values


def discover(config):
    """Read pinned inputs once per invocation. No builds or worker requests."""
    from . import auto_dedicated, auto_destructors, auto_storage, auto_fragments, auto_iterator, auto_header_retry
    from . import auto_boundary, auto_gaps, auto_include_retry
    parent = auto_plan.folder(auto_extend.extended(config))
    if not (parent/'baseline.json').exists():
        raise ReconError('prepare the measured continuation with auto recheck first')
    plan = auto.read(parent/'plan.json')
    profile = plan['profile']
    image = ELF.read(config.original(auto_plan.PROGRAM))
    if (auto.read(parent/'baseline.json')['plan'] != digest(plan)
            or comparison.source_inputs(parent/'baseline') != plan['files']
            or profile['status'] != 'candidate' or profile['program'] != auto_plan.PROGRAM
            or sha256(image.data).hexdigest() != profile['program_sha256']
            or profile['judge_sha256'] != build.judge_hash()):
        raise ReconError('changed source or compiler study')
    rows = index(config)
    excluded = set(plan['units']) | RESERVED
    units = owners(image, excluded, rows)
    records = {build.record_key(r): r.name for r in image.symtab if r.kind == 4 and r.name.endswith('.cpp')}
    gaps = {}
    population = auto_plan.population(config, dict(program_sha256=profile['program_sha256'], units=records), image,
                                      gaps=gaps)
    provisional = auto_gaps.proposals(image, units, gaps, rows, PREFIX)
    extra = indexed_paths(records, population, rows, units, excluded)
    units.update(extra)
    revision, files = type_inventory.headers(config, sources=units.values())
    # Reuse existing compatible header definitions, including their own dependencies.
    pinned = {k[4:]: (parent/'baseline'/k).read_bytes() for k in plan['files']
              if k.startswith('src/') and not k.endswith('.cpp')}
    if any(sha256(data).hexdigest() != plan['files']['src/'+k] for k, data in pinned.items()):
        raise ReconError('changed pinned header')
    files.update(pinned)
    files.update(auto_storage.declarations(files, pinned))
    graph = type_inventory.graph(files)
    inventory = dict(revision=revision, parent=digest(plan), units={}, skipped={})
    drafts, cache = {}, {}
    ownership = None
    inventory['methods'] = {}
    spans = [(i['address'], i['size']) for i in plan['pilot']+plan['remainder']]
    # New paths cannot take a byte range from a previously eligible file.
    for key, path in sorted(units.items(), key=lambda pair: (pair[0] in extra, pair[0])):
        spans_by_method = None
        pool_ = population[key]
        selected = {s: item['prototype'] for s, item in pool_.items()
                    if rows.get((item['address'], item['prototype'])) == {PREFIX+path}}
        trial = not selected and key in provisional
        try:
            if not selected:
                raise ValueError('no independent indexed address and signature')
            local = auto_storage.provider(files, path, selected, image)
            source_graph, source_files, drafts_cache = graph, files, cache
            try:
                raw = local.get(path, files[path])
                if key in extra and not local and auto_dedicated._enabled(profile):
                    raw = auto_iterator.trigger_iterators(path, files)
                text = adapt(raw.decode('utf-8-sig'))
            except ReconError:
                projection = auto_dedicated.project(profile, path, files, pinned) if not local else {}
                if not projection:
                    raise
                source_files, drafts_cache = files | projection, {}
                text = adapt(source_files[path].decode('utf-8-sig'))
                source_graph = auto_dedicated.dependencies(graph, projection)
            marked, slots, rejected = auto_slots.map_slots(text, selected)
            family = None
            if not slots:
                family = auto_destructors.identify(image, key, pool_, selected)
            if family:
                sid = family['D1']
                marked, slots, errors = auto_slots.map_slots(text, {sid: selected[sid]}, destructor=sid)
                if errors:
                    raise ValueError(errors[sid])
                rejected = {s: 'shares destructor body with '+sid for s in selected if s != sid}
                projection = auto_destructors.declarations(path, source_files, pinned)
                if projection:
                    # Keep this consumer's reduced aggregate out of every
                    # other owner's header cache and dependency graph.
                    source_files, drafts_cache = source_files | projection, {}
                    source_graph = type_inventory.graph(source_files)
            if not slots:
                raise ValueError(next(iter(rejected.values()), 'no mapped body'))
            inputs = dependencies(path, source_graph)
            values = _values(path, marked, inputs, pinned, drafts_cache, profile, source_files, source_graph, local)
            items = [pool_[s] for s in slots]
            proposed = spans+[(i['address'], i['size']) for i in items]
            if calibration.unique_bytes(proposed) != sum(n for _, n in proposed):
                raise ValueError('overlapping definition')
        except (ValueError, ReconError, RecursionError) as error:
            # A failed whole-file draft need not hide independent ordinary
            # definitions with a complete, separately convertible declaration.
            sibling = path[:-4]+'.h'
            try:
                if trial:
                    # Restrict gap trials to isolated definitions. A whole reference
                    # file could introduce unrelated claims into the same gap.
                    pool_ = provisional[key]
                    selected = {s: item['prototype'] for s, item in pool_.items()}
                if not selected or sibling not in files or not auto_dedicated._enabled(profile):
                    raise ValueError('no matching header or strong owner')
                inputs = dependencies(sibling, graph)
                marked, slots, rejected, spans_by_method = auto_fragments.extract(path, files[path], selected)
                try:
                    values = _values(path, marked, inputs, pinned, cache, profile, files, graph, {})
                except ValueError as usage:
                    from . import auto_enum_projection
                    if str(usage) != 'unreviewed enum use in src/'+path:
                        raise
                    omitted = auto_enum_projection.rejected_methods(path, marked, spans_by_method)
                    retained = slots.keys()-omitted.keys()
                    if not omitted or not retained:
                        raise
                    subset = {s: proto for s, proto in selected.items() if s not in omitted}
                    marked, slots, rejected, spans_by_method = auto_fragments.extract(path, files[path], subset)
                    if slots.keys() != retained:
                        raise ValueError('changed isolated enum method identity')
                    rejected.update(omitted)
                    values = _values(path, marked, inputs, pinned, cache, profile, files, graph, {})
                # The new boundary projections have no earlier queue to
                # preserve. Keep the referenced direct includes they use
                # before the compiler can discard an entire method.
                if trial and (restored := auto_include_retry._recover(
                        path, 'src/'+path, values, files, graph, pinned, cache, profile, None)):
                    added, values = restored
                    spans_by_method = {s: [n+len(added) for n in span]
                                       for s, span in spans_by_method.items()}
                if ownership is None:
                    ownership = auto_fragments.Ownership(image)
                keep = auto_fragments.owned_run(ownership, key, slots)
                if trial:
                    keep &= auto_gaps.adjoining(ownership, key, keep)
                inventory['methods'][key] = dict(source=path, projected=sorted(slots), contiguous=sorted(keep))
                if not keep:
                    raise ValueError('no contiguous run at the required file boundary')
                items = [pool_[s] for s in slots]
                proposed = spans+[(i['address'], i['size']) for i in items]
                if calibration.unique_bytes(proposed) != sum(n for _, n in proposed):
                    raise ValueError('overlapping definition')
                family = None
            except (ValueError, ReconError, RecursionError) as failure:
                inventory['skipped'][key] = dict(path=path, reason=str(error)[:300], methods=str(failure)[:180])
                continue
        spans = proposed
        # Preserve the original ELF file record in the object. The pinned
        # reference spelling still governs lookup, extraction and includes.
        output = str(Path(path).with_name(records[key]))
        code = 'src/'+output
        if output != path:
            values[code] = values.pop('src/'+path)
        hashes = {k: sha256(v).hexdigest() for k, v in values.items()}
        inventory['units'][key] = dict(path=output, bodies=len(items), dependencies=len(values)-1,
                                       source_bytes=len(files[path]), source_sha256=graph['sha256'][path])
        if output != path:
            inventory['units'][key]['reference_path'] = path
        entry = dict(kind='source', name=records[key], source=code, option_set='candidate', bodies=slots)
        desc = dict(version=1, defaults={}, option_sets=dict(candidate=profile['spec']), units={key: entry})
        build.validate_description(desc)
        draft = dict(version=3, parent=inventory['parent'], revision=revision, profile=profile,
                     description=desc, units={key: code}, files=hashes, pilot=[], remainder=items,
                     excluded=rejected, seeds={}, hints={}, reference=graph['sha256'][path])
        if trial:
            draft['provisional_owner'] = key
            inventory['units'][key]['provisional_owner'] = True
        if spans_by_method:
            draft['fragments'] = spans_by_method
            if keep != slots.keys():
                draft, values = auto_fragments.reduce_methods(draft, values, slots.keys()-keep)
            inventory['units'][key]['bodies'] = len(keep)
            draft, values = auto_fragments.restore(pool(config)/'units'/key, draft, values)
        if family:
            draft['destructor_family'] = family
        view = owner_view(config, key)
        if retry := view.iterator_retry:
            if retry[0]['iterator_retry']['plan'] != digest(draft):
                raise ReconError('changed discovery inputs for compiler retry '+key)
            draft, values[code] = retry
        if retry := view.header_retry:
            if retry[0]['header_retry']['plan'] != digest(draft):
                raise ReconError('changed discovery inputs for header retry '+key)
            draft, updates = retry
            values.update(updates)
            inventory.setdefault('header_retries', {})[key] = draft['header_retry']['changed']
        elif retry := view.boundary_retry:
            if retry[0]['boundary_retry']['plan'] != digest(draft):
                raise ReconError('changed discovery inputs for boundary retry '+key)
            draft, updates = retry
            auto_boundary.validate(image, draft)
            values.update(updates)
            inventory.setdefault('boundary_retries', {})[key] = len(draft['remainder'])
        elif not view.iterator_retry and spans_by_method:
            base = pool(config)/'units'/key
            if retry := auto_include_retry.retry(base, key, draft, values, path, files, graph, pinned, cache):
                draft, values = retry
                inventory.setdefault('include_retries', {})[key] = draft['include_retry']['added']
        if view.include_retry and 'include_retry' not in draft:
            raise ReconError('orphaned include retry '+key)
        drafts[key] = draft, values
    from . import auto_console_enroll
    auto_console_enroll.discover(config, image, records, population, rows, excluded, inventory, drafts, profile, spans)
    inventory['summary'] = dict(candidates=len(drafts), functions=sum(
        len(plan['remainder']) for plan, _ in drafts.values()), skipped=len(inventory['skipped']))
    live = comparison.source_inputs(config.root)
    evidence = auto_evidence.current(config, profile)

    def priority(key):
        candidate, _ = drafts[key]
        cost = auto_schedule.dependency_cost(candidate['units'][key], candidate['files'], live)
        hints = auto_evidence.draft_support(config, evidence, candidate)
        return (cost, -auto_evidence.LEVELS.get(hints['correspondence'], 0), -hints['linked'],
                inventory['units'][key]['source_bytes'], key)

    inventory['order'] = sorted(drafts, key=priority)
    inventory['shared_header_failures'] = auto_header_retry.groups(pool(config)/'units', inventory)
    return inventory, drafts, image


def prepare(config, plan, files, image):
    """Freeze one owner. Preserve failed compiles separately from infrastructure errors."""
    root = auto_plan.folder(config)
    tree = root/'baseline'
    record = root/'plan.json'
    if 'fragments' in plan:
        from . import auto_fragments
        auto_fragments.select(config, plan, files, image, root)
    if record.exists() and auto.read(record) != plan:
        raise ReconError('changed automatic source enrollment, preserve the prior queue')
    if tree.resolve() != tree or any(plan['files'].get(k) != v for k, v in comparison.source_inputs(tree).items()):
        raise ReconError('unexpected source file in automatic pool')
    if not record.exists():
        for name, data in files.items():
            atomic_bytes(build.tree_path(tree, name), data)
        atomic_json(record, plan)
    if comparison.source_inputs(tree) != plan['files']:
        raise ReconError('changed discovered source')
    if (root/'blocked.json').exists():
        blocked = auto.read(root/'blocked.json')
        if blocked['plan'] != digest(plan):
            raise ReconError('changed blocked enrollment')
        return blocked
    if not (root/'baseline.json').exists():
        if (root/'run.json').exists():
            raise ReconError('missing discovered baseline')
        try:
            rows = auto_plan.measure(config, plan, image, tree, plan['remainder'], assisted=True)
        except (comparison.CompileError, Unusable) as error:
            blocked = dict(plan=digest(plan), status='blocked', reason=str(error)[:4096])
            atomic_json(root/'blocked.json', blocked)
            return blocked
        atomic_json(root/'baseline.json', dict(plan=digest(plan), results=rows))
    return auto.status(config)


def reproducible(config, key, plan):
    """Check a fresh discovery draft against the measured owner. This grants no match."""
    if (key in RESERVED or set(plan['units']) != {key} or plan.get('experiments')
            or plan.get('pilot') or not plan.get('remainder')):
        return False
    root = auto_plan.folder(owner_view(config, key))
    if ((root/'blocked.json').exists() or not (root/'run.json').is_file()
            or not (root/'baseline.json').is_file()):
        return False
    for name in ('plan.json', 'baseline.json', 'run.json', 'baseline'):
        if (root/name).resolve() != root/name:
            raise ReconError('linked enrollment input '+name)
    base = auto.read(root/'baseline.json')
    state = auto.read(root/'run.json')
    if (auto.read(root/'plan.json') != plan or base['plan'] != digest(plan)
            or state['baseline'] != digest(base) or 'baseline' not in state.get('checked', [])
            or not state.get('snapshot') or comparison.source_inputs(root/'baseline') != plan['files']):
        return False
    source = plan['units'][key]
    symbols = {item['symbol'] for item in plan['remainder'] if item['unit'] == key}
    rows = base['results']
    return (len(symbols) == len(plan['remainder']) and rows.keys() == symbols
            and auto.latest(root, base, state).keys() == symbols
            and len({row['object_sha256'] for row in rows.values()}) == 1
            and all(row['source_sha256'] == plan['files'][source] for row in rows.values()))


def status(config):
    """Count distinct enrolled owners only, separate from the continuation and production."""
    root = pool(config)
    inventory = root/'catalog.json'
    if not inventory.exists():
        return {}
    catalog = auto.read(inventory)
    if len(catalog['order']) != len(catalog['units']) or set(catalog['order']) != catalog['units'].keys():
        raise ReconError('inconsistent automatic pool catalog')
    report = dict(catalog=catalog['summary'], owners={}, blocked={}, functions=0, exact=0, pending=0,
                  unverified=0, exact_bytes=0, bytes=0)
    if catalog.get('shared_header_failures'):
        report['shared_header_failures'] = catalog['shared_header_failures']
    for key in catalog['order']:
        view = owner_view(config, key)
        folder = auto_plan.folder(view)
        if (folder/'blocked.json').exists():
            report['blocked'][key] = auto.read(folder/'blocked.json')['reason'][:240]
        elif (folder/'baseline.json').exists():
            queue = auto.status(view)
            group = queue['remainder']
            report['owners'][key] = dict(path=catalog['units'][key]['path'], **group)
            if queue.get('last_dispatch'):
                report['last_dispatch'] = queue['last_dispatch']
            report['functions'] += group['size']
            for metric in ('exact', 'exact_bytes', 'bytes', 'unverified', 'pending'):
                report[metric] += group[metric]
    return report


def totals(continuation, enrolled):
    """The continuation already includes the original pilot, and the pool is disjoint."""
    groups = [continuation['pilot'], continuation['remainder'], *enrolled.get('owners', {}).values()]
    counts = {field: sum(g[field] for g in groups)
              for field in ('size', 'exact', 'exact_bytes', 'bytes', 'pending', 'unverified')}
    counts['functions'] = counts.pop('size')
    counts['parked'] = counts['functions']-counts['exact']-counts['pending']-counts['unverified']
    return dict(scope='isolated', units=continuation['units']+len(groups)-2, **counts)


def recheck(config, unit):
    """Independently replay a single enrolled owner without dispatching more work."""
    view = owner_view(config, unit)
    folder = auto_plan.folder(view)
    if not (folder/'baseline.json').exists():
        raise ReconError('missing measured owner '+unit)
    _, drafts, image = discover(config)
    if unit not in drafts:
        raise ReconError('no longer an eligible owner '+unit)
    plan, values = drafts[unit]
    if prepare(view, plan, values, image).get('status') == 'blocked':
        raise ReconError('blocked owner '+unit)
    rows, state = auto.initialize(view, plan)
    rows = auto.checkpoint(view, plan, image, state, rows)
    if not auto_schedule.compiler_only(plan):
        auto_repair.prerequisite(view, plan, image, state, rows)
    return auto.status(view)


def refresh(config):
    """Refresh selection under the run lock without enrolling or building any source."""
    catalog, drafts, image = discover(config)
    path = pool(config)/'catalog.json'
    if path.exists():
        prior = auto.read(path)
        if (prior['revision'], prior['parent']) != (catalog['revision'], catalog['parent']):
            raise ReconError('changed reference or parent queue')
        for key in prior['units']:
            owner = auto_plan.folder(owner_view(config, key, drafts[key][0] if key in drafts else None))
            if (owner/'plan.json').exists() and (
                    catalog['units'].get(key) != prior['units'][key]
                    or auto.read(owner/'plan.json') != drafts[key][0]):
                raise ReconError('changed enrolled source '+key)
    atomic_json(path, catalog)
    return catalog, drafts, image


def _queues(config, catalog, drafts, policy):
    """Rank untouched drafts and measured owners, preserving recovery before new work."""
    ranked, measured = [], {}
    for key in catalog['order']:
        view = owner_view(config, key, drafts[key][0])
        root = auto_plan.folder(view)
        if (root/'blocked.json').exists():
            continue
        plan, _ = drafts[key]
        if (root/'run.json').exists():
            state = auto.read(root/'run.json')
            if state.get('checked') or auto_schedule.INTERRUPTED.intersection(state):
                if not policy:
                    continue
                queue = measured[key] = auto_schedule.Queue(view, plan, state, policy)
                continue
        if policy:
            ranked.append((auto_schedule.draft_priority(plan, key, policy), key))
        else:
            ranked.append(((2,), key))
    auto_schedule.rank_types(measured.values())
    ranked.extend((q.priority(), key) for key, q in measured.items() if q.eligible())
    # Use the same order for preview, the scheduling ledger and admission.
    # Interrupted jobs and replays keep their priority over new builds.
    impact = {}
    if getattr(policy, 'scope', None) is not None:
        for group in catalog.get('shared_header_failures', ()):
            for key in group['retries']:
                if key not in measured:
                    impact[key] = max(impact.get(key, 0), group['functions'])
    ranked.sort(key=lambda pair: (pair[0][0], -impact.get(pair[1], 0), pair[0][1:]))
    return [key for _, key in ranked], measured


def _continuation(config, policy):
    view = auto_extend.extended(config)
    root = auto_plan.folder(view)
    return auto_schedule.Queue(view, auto.read(root/'plan.json'), auto.read(root/'run.json'), policy)


def _providers(config, queues, policy, image):
    """Share current consumer demand across local repairs, sampling and promotion."""
    from . import auto_weak
    leads = auto_weak.plan(config, queues, policy, image)
    config.weak_providers = leads
    if not leads:
        return
    for key, paths in leads.items():
        policy.providers[key] = sorted(set(policy.providers.get(key, ())).union(paths))
    for q in queues:
        if not (q.interrupted or q.replay) and q.plan['units'].keys() & leads.keys():
            q.refresh()


def _prerequisites(measured, policy):
    """Plan compiler work even for owners with no eligible paid request."""
    from . import auto_accessors, auto_issue_replay, auto_linkage, auto_returns, auto_stream_retry
    tasks = []
    for key, queue in measured.items():
        if (queue.interrupted or queue.replay or key in policy.mapped or key not in policy.scope
                or auto_schedule.compiler_only(queue.plan)):
            continue
        kinds = {row['kind'] for row in queue.blockers.values()}
        if auto_returns.pending(queue.plan, queue.rows):
            kinds.add('dispatch')
        if next(auto_accessors.pairs(queue.plan, queue.rows), None) or auto_issue_replay.reader_candidate(queue):
            kinds.add('type')
        if auto_linkage.candidate(queue):
            kinds.add('linkage')
        if auto_stream_retry.candidate(queue):
            kinds.add('stream')
        if policy.providers.get(key):
            kinds.add('provider')
        if not kinds:
            continue
        path = queue.plan['units'][key]
        providers = [k for k, sources in policy.providers.items() if path in sources]
        priority = getattr(queue.view, 'issue_priority', {})
        impact = max((priority.get(sid, 0) for sid in queue.blockers), default=0)
        tasks.append(dict(unit=key, source=path, blockers=sorted(kinds), providers=sorted(providers),
                          issue_impact=impact,
                          declarations=bool(kinds & {'type', 'dispatch', 'dependency'}),
                          storage='data' in kinds, needed_by=policy.providers.get(key, []),
                          **auto_schedule.completion(list(queue.rows.values()),
                                                     hint=queue.state.get('unit_counts', {}).get(key))))
    return sorted(tasks, key=lambda task: (-task['issue_impact'], -len(task['needed_by']), task['remaining'],
                                           auto_schedule.gap_rank(task), task['unit']))


def _repair(measured, tasks, image, limit, *, board=None):
    """Bound actual trials, not inspections. A rejected proposal is memoized by its inputs."""
    from . import auto_issue_replay, auto_stream_retry
    trials = []
    pending = [t['unit'] for t in tasks]
    by_unit = {t['unit']: t for t in tasks}
    while pending and len(trials) < limit:
        if board:
            pending.sort(key=lambda key: -max((board.priorities.get(s, 0) for s in measured[key].blockers),
                                              default=0))
        task = by_unit[pending.pop(0)]
        replay = None
        if 'linkage' in task['blockers']:
            replay = auto_repair.linkage
        elif 'stream' in task['blockers']:
            replay = auto_stream_retry.replay
        if not replay and not task['declarations'] and not task['needed_by']:
            continue
        q = measured[task['unit']]
        if auto.paused(q.view):
            break
        if replay:
            if trial := replay(q, image):
                trials.append(dict(unit=task['unit'], **trial))
            continue
        if board and (trial := board.replay(q, image)):
            trials.append(dict(unit=task['unit'], **trial))
            continue
        if trial := auto_issue_replay.replay_reader(q, image):
            trials.append(dict(unit=task['unit'], **trial))
            continue
        rows, state = auto.initialize(q.view, q.plan)
        trial = auto_repair.prerequisite(q.view, q.plan, image, state, rows, requests=True)
        if board and q.view.issue_skipped:
            board.handoff(q.view.issue_skipped, pending)
        if trial:
            q.state = state
            q.refresh()
            trials.append(dict(unit=task['unit'], **trial))
    return trials


def _graph_plans(parent, drafts):
    """The procedure index requires a static owner. Keep its bounded pass for confirmed listings."""
    return [parent, *(p for p, _ in drafts.values() if not auto_schedule.compiler_only(p))]


def preview(config, *, ledger=False, blockers=False):
    """Inspect priorities. Explicit ledger refresh may update private advisory indexes."""
    from .auto_blockers import classify
    from . import auto_targets, auto_ledger, auto_refill
    catalog, drafts, image = discover(config)
    plan = auto.read(auto_plan.folder(auto_extend.extended(config))/'plan.json')
    profile = plan['profile']
    policy = auto_schedule.Policy(config, profile, production=True)
    index = auto_ledger.index(policy, _graph_plans(plan, drafts), prepare=ledger)
    order, measured = _queues(config, catalog, drafts, policy)
    queues = [_continuation(config, policy), *measured.values()]
    _providers(config, queues, policy, image)
    auto_schedule.rank_types(queues)
    auto_refill.bind(policy, queues)
    board = auto_issues.Board(policy, queues)
    if not any(k not in measured for k in order):
        auto_refill.replenish(policy, queues)
    if blockers:
        return board.save()
    if ledger:
        policy.inventory_inputs = image, catalog
        return dict(auto_ledger.snapshot(config, policy, queues, drafts, order, index), blockers=board.save())
    deferred = {sid: why for q in queues for sid, why in q.deferred.items()}
    ready = sorted((i for q in queues for i in q.ready), key=auto_schedule.rank)
    admissions = []
    for key in order:
        if key not in measured:
            plan, _ = drafts[key]
            missing, _ = auto_schedule.dependency_cost(plan['units'][key], plan['files'], policy.live)
            hints = auto_evidence.draft_support(config, policy.evidence, plan)
            admissions.append(dict(unit=key, unresolved=missing, needed_by=policy.providers.get(key, []),
                                   **hints, **catalog['units'][key]))
    blocked = {k: dict(classify(v['reason']), path=v['path']) for k, v in catalog.get('skipped', {}).items()}
    for key in catalog['order']:
        path = auto_plan.folder(owner_view(config, key, drafts[key][0]))/'blocked.json'
        if path.exists():
            blocked[key] = dict(classify(auto.read(path)['reason']), path=catalog['units'][key]['path'])
    return dict(ready=ready, deferred=deferred, measured_pending=len(ready)+len(deferred), issues=board.summary(),
                blockers={sid: info for q in queues for sid, info in q.blockers.items()},
                blocked_files=blocked, providers=policy.providers, windows=auto_targets.plan(config)[0],
                prerequisites=_prerequisites(measured, policy),
                replay=[dict(queue=q.root.name, symbols=q.replay) for q in
                        sorted((q for q in queues if q.replay), key=auto_schedule.Queue.priority)],
                admissions=admissions)


def run(config, units, limit=0, *, continuation=False, production=False, before_workers=None,
        repair_continuation=False, _expanded=False):
    """Bound owner admissions independently from the number of model-capable jobs."""
    if type(units) is not int or units < 1 or type(limit) is not int or limit < 0:
        raise ReconError('expected a positive source limit and a nonnegative job limit')
    catalog, drafts, image = refresh(config)
    policy = None
    if (limit or repair_continuation) and (continuation or drafts):
        if continuation:
            profile = auto.read(auto_plan.folder(auto_extend.extended(config))/'plan.json')['profile']
        else:
            profile = next(iter(drafts.values()))[0]['profile']
        policy = auto_schedule.Policy(config, profile, production=production)
    ledger = production and continuation and policy is not None and hasattr(config, 'publication_pilot')
    if ledger:
        from . import auto_ledger
        parent = auto.read(auto_plan.folder(auto_extend.extended(config))/'plan.json')
        index = auto_ledger.index(policy, _graph_plans(parent, drafts), prepare=True)
    order, measured = _queues(config, catalog, drafts, policy)
    queues = [_continuation(config, policy)] if continuation and policy else []
    admitted, dispatched, stopped = [], 0, None
    # In production the file bound controls new baseline builds. Already
    # measured owners compete with the continuation for the same jobs.
    combined = production and policy is not None
    trials, selection = [], {}
    board = None
    if combined:
        recovering = any(q.interrupted or q.replay for q in [*queues, *measured.values()])
        order = [] if recovering else [k for k in order if k not in measured]
        if not recovering:
            if ledger:
                _providers(config, [*queues, *measured.values()], policy, image)
            if continuation:
                board = policy.board = auto_issues.Board(policy, [*queues, *measured.values()])
                trials.extend(board.escalate(image, units))
            if repair_continuation:
                parent = queues[0]
                local = copy(parent.view)
                local.extended_queue = False
                if trial := board.replay(parent, image):
                    repair = dict(scope='isolated', trials=[trial], accepted=int(trial['status'] == 'accepted'))
                else:
                    repair = auto_repair.run(local, 1)
                    if repair['trials']:
                        parent.state = auto.read(parent.root/'run.json')
                        parent.refresh()
                selection['continuation_repair'] = repair
                if repair['trials']:
                    board.refresh()
                board.handoff(local.issue_skipped, list(measured))
            trials.extend(_repair(measured, _prerequisites(measured, policy), image, units-len(trials), board=board))
    for key in order[:units]:
        view = owner_view(config, key, drafts[key][0])
        root = auto_plan.folder(view)
        if auto.paused(view):
            stopped = 'pause file'
            break
        plan, files = drafts[key]
        admitted.append(key)
        log('Checking owner', key, plan['units'][key], flush=True)
        outcome = prepare(view, plan, files, image)
        if outcome.get('status') == 'blocked':
            continue
        rows, state = auto.initialize(view, plan)
        if not state.get('checked'):
            if not state.get('snapshot'):
                rows = auto.checkpoint(view, plan, image, state, rows)
            state['checked'] = ['baseline']
            atomic_json(root/'run.json', state)
        trial = None if auto_schedule.compiler_only(plan) else auto_repair.prerequisite(view, plan, image, state, rows)
        if trial:
            trials.append(dict(unit=key, **trial))
        if policy:
            # The policy was built before admission. The freshly generated
            # plan and its checked baseline can qualify in this same pass.
            if (policy.scope is not None and key not in policy.scope
                    and reproducible(config, key, plan)):
                policy.scope[key] = plan['units'][key]
            queue = auto_schedule.Queue(view, plan, state, policy)
            if not combined:
                queues.append(queue)
            measured[key] = queue
    if combined:
        queues.extend(measured.values())
    if queues and not stopped:
        replays = None
        if (not (combined and recovering) and not getattr(config, 'publication_pilot', False)
                and (combined or limit)):
            from . import auto_recompile
            replays = policy.recompilations = auto_recompile.Replays(3*units)
            replays.run(queues, image)
        auto_schedule.rank_types([*measured.values(), *(queues[:1] if continuation else [])])
        if ledger and not recovering:
            from . import auto_refill
            auto_refill.bind(policy, queues)
        if board:
            board.queues = queues
            board.refresh()
            selection['issues'] = board.save()
        if ledger and not recovering:
            if limit and not config.publication_pilot and not order and not (replays and replays.pending):
                selection['refill'] = auto_refill.replenish(policy, queues)
                if selection['refill']:
                    log('Additional sibling offers', len(selection['refill']), flush=True)
                elif (not _expanded and not trials and not (replays and replays.trials)
                      and not any(q.eligible() for q in queues)
                      and not any(auto.paused(q.view) for q in queues)
                      and not selection.get('continuation_repair', {}).get('trials')):
                    from . import auto_boundary
                    if enrolled := auto_boundary.enroll(config, image, drafts, units):
                        log('Retrying unbound owners', len(enrolled), flush=True)
                        # Rebuild the scope, queue snapshots and ordering before
                        # any worker or promotion can see a retired parent.
                        return run(config, units, limit, continuation=continuation, production=production,
                                   before_workers=before_workers, repair_continuation=repair_continuation,
                                   _expanded=True)
            policy.inventory_inputs = image, catalog
            selection['ledger'] = auto_ledger.snapshot(config, policy, queues, drafts,
                                                      [k for k in order if k not in admitted], index)
        # A local production transaction must finish before the next paid
        # batch. Never change the selection of an interrupted transaction.
        local = combined and not recovering and before_workers and before_workers()
        if local or replays and replays.pending:
            selection['local_only'] = True
        else:
            if (ledger and not recovering and limit and not config.publication_pilot
                    and (service := getattr(config, 'class_service', None))):
                service.start()
            if combined and getattr(config, 'publication_pilot', False):
                from . import auto_pilot
                selection['pilot_owner'] = auto_pilot.restrict(queues, policy, config.pilot_remaining)
            if combined and recovering:
                dispatched, stopped = auto_schedule.dispatch(queues, image, limit, resume_only=True)
            else:
                dispatched, stopped = auto_schedule.dispatch(queues, image, limit)
            if board and not stopped and dispatched:
                selection['issues'] = board.save()
        if replays and replays.trials:
            selection['recompiles'] = replays.summary()
            trials.extend(replays.trials)
    result = dict(status(config), selected=admitted, dispatched=dispatched, repairs=trials,
                  **selection,
                  blockers={sid: info for q in queues for sid, info in q.blockers.items()},
                  deferred={sid: why for q in measured.values() for sid, why in q.deferred.items()})
    if continuation and policy:
        result['dispatched'] -= queues[0].dispatched
        result['continuation'] = dict(auto.status(queues[0].view), deferred=queues[0].deferred,
                                      dispatched=queues[0].dispatched)
    if stopped:
        result['stopped'] = stopped
    return result
