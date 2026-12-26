"""Find additional isolated C++ owners from linked addresses and pinned source blobs."""
from collections import defaultdict
from contextlib import closing
from copy import copy, deepcopy
from hashlib import sha256
import json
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
    from . import auto_boundary, auto_declaration_retry, auto_header_retry, auto_include_retry, auto_iterator
    from . import auto_dependency_retry, auto_reindex, auto_source_retry
    view = copy(config)
    view.pool_unit = unit
    view.iterator_retry = view.header_retry = view.boundary_retry = view.include_retry = view.declaration_retry = None
    view.source_retry = view.extension_retry = view.dependency_retry = None
    base = auto_plan.folder(view)
    view.iterator_retry = auto_iterator.retry(base, unit)
    view.header_retry = auto_header_retry.retry(base, unit)
    view.boundary_retry = auto_boundary.retry(base, unit)
    sibling = base.with_name(unit+auto_include_retry.SUFFIX)
    view.include_retry = sibling.exists() or sibling.is_symlink() or 'include_retry' in (plan or {})
    declarations = base.with_name(unit+auto_declaration_retry.SUFFIX)
    if declarations.resolve() != declarations:
        raise ReconError('linked declaration queue '+unit)
    view.declaration_retry = declarations.exists() or 'declaration_retry' in (plan or {})
    sources = base.with_name(unit+auto_source_retry.SUFFIX)
    if sources.resolve() != sources:
        raise ReconError('linked source retry '+unit)
    view.source_retry = sources.exists() or 'source_retry' in (plan or {})
    view.dependency_retry = auto_dependency_retry.active(base, plan)
    expanded = base.with_name(unit+auto_reindex.SUFFIX)
    if expanded.is_symlink():
        raise ReconError('linked expanded queue '+unit)
    view.extension_retry = expanded.exists() or 'extension_retry' in (plan or {})
    if sum(map(bool, (view.header_retry, view.iterator_retry, view.boundary_retry,
                      view.include_retry or view.declaration_retry))) > 1:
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


def _drafts(config, plan, image, records, population, rows, units, extra, provisional, revision, files, pinned,
            *, gaps=None):
    """Reuse only the pure reference conversion within one coordinator.

    Discovery has already re-read the parent, original, judge, listing,
    reference index and verified blobs. Preserve listing order because it can
    affect method selection. No queue, build, evidence or enrollment verdict
    belongs in this snapshot. Only the read-only ELF layout stays private.
    """
    inputs = (digest(plan), revision, records, units, extra, provisional, population, gaps,
              [(address, name, sorted(paths)) for (address, name), paths in rows.items()],
              [(name, sha256(data).hexdigest()) for name, data in files.items()], sorted(pinned))
    stamp = sha256(json.dumps(inputs, separators=(',', ':')).encode()).digest()
    snapshot = getattr(config, '_reference_drafts', None)
    if snapshot is not None and snapshot[0] == stamp:
        return deepcopy(snapshot[1]), snapshot[2]
    drafts, ownership = _project(plan, image, records, population, rows, units, extra, provisional,
                                 revision, files, pinned)
    from . import auto_spelling
    supplements = auto_spelling.expand(plan, image, records, population, rows, units, extra, gaps or {},
                                       revision, files, pinned, drafts)
    from . import auto_declaring_header
    ownership = auto_declaring_header.recover(plan['profile'], image, ownership, records, population, rows,
                                               units, provisional, files, pinned, drafts)
    drafts = (*drafts, supplements)
    # Detach the snapshot from both input and output aliases. Restoring a
    # fragment or editing a returned draft must never alter another pass.
    config._reference_drafts = stamp, deepcopy(drafts), ownership
    return drafts, ownership


def _project(plan, image, records, population, rows, units, extra, provisional, revision, files, pinned,
             *, available=None, graph=None, preserve_lines=False):
    from . import auto_dedicated, auto_destructors, auto_storage, auto_fragments, auto_iterator
    from . import auto_gaps, auto_include_retry
    profile = plan['profile']
    graph = graph or type_inventory.graph(files)
    inventory = dict(revision=revision, parent=digest(plan), units={}, skipped={})
    drafts, cache = {}, {}
    ownership = None
    inventory['methods'] = {}
    spans = [(i['address'], i['size']) for i in plan['pilot']+plan['remainder']]
    # New paths cannot take a byte range from a previously eligible file.
    for key, path in sorted(units.items(), key=lambda pair: (pair[0] in extra, pair[0])):
        spans_by_method = None
        pool_ = population.get(key, {})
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
                raw, private, drafts_cache, projected = files[path], files, cache, False
                expanded = False
                if ownership is None:
                    ownership = auto_fragments.Ownership(image)
                try:
                    marked, slots, rejected, spans_by_method = auto_fragments.extract(
                        path, raw, selected, preserve_lines=preserve_lines)
                except ValueError as failure:
                    if (str(failure) != 'conditional scope'
                            and not (str(failure) == 'no isolated methods' and b'#if' in raw)):
                        raise
                    projected = True
                    expanded = trial or str(failure) == 'no isolated methods'
                else:
                    # A literal guard in the method adjoining an ELF anchor can
                    # hide the entire run. Preserve any usable first extraction.
                    expanded = projected = b'#if' in raw and not auto_fragments.owned_run(ownership, key, slots)
                if projected:
                    compat = 'Platform/X87Compat.h'
                    raw = auto_dedicated.fragment_source(
                        profile, raw, pinned.get(compat) if compat in graph['edges'][path] else None)
                    private, drafts_cache = files | {path: raw}, {}
                    marked, slots, rejected, spans_by_method = auto_fragments.extract(
                        path, raw, selected, preserve_lines=True)
                    if sibling not in pinned:
                        private[sibling] = auto_dedicated.fragment_header(files[sibling])
                try:
                    values = _values(path, marked, inputs, pinned, drafts_cache, profile, private, graph, {})
                except ValueError as usage:
                    from . import auto_enum_projection
                    if str(usage) != 'unreviewed enum use in src/'+path:
                        raise
                    omitted = auto_enum_projection.rejected_methods(path, marked, spans_by_method)
                    retained = slots.keys()-omitted.keys()
                    if not omitted or not retained:
                        raise
                    subset = {s: proto for s, proto in selected.items() if s not in omitted}
                    marked, slots, rejected, spans_by_method = auto_fragments.extract(
                        path, raw, subset, preserve_lines=projected or preserve_lines)
                    if slots.keys() != retained:
                        raise ValueError('changed isolated enum method identity')
                    rejected.update(omitted)
                    values = _values(path, marked, inputs, pinned, drafts_cache, profile, private, graph, {})
                # Retain required direct includes before compiler failures can
                # remove methods. New target projections already have blank lines.
                if (trial or projected or preserve_lines) and (restored := auto_include_retry._recover(
                        path, 'src/'+path, values, private, graph, pinned, drafts_cache, profile, None,
                        expanded=expanded)):
                    added, candidate = restored
                    if projected or preserve_lines:
                        values = auto_fragments.place_includes('src/'+path, values, candidate, len(added))
                    else:
                        values = candidate
                        spans_by_method = {s: [n+len(added) for n in span]
                                           for s, span in spans_by_method.items()}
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
        if family:
            draft['destructor_family'] = family
        drafts[key] = draft, values
    from . import auto_split_sources
    options = {(key, path): symbols
               for (key, path), symbols in auto_split_sources.groups(available or units, population, rows, PREFIX).items()
               if key in inventory['skipped'] and path in files and records[key] == Path(units[key]).name}
    if options and auto_dedicated._enabled(profile):
        if ownership is None:
            ownership = auto_fragments.Ownership(image)
        auto_split_sources.recover(inventory, drafts, spans, ownership, profile, units, population,
                                   options, files, graph, pinned, cache)
    return (inventory, drafts, graph, cache, spans), ownership


def discover(config):
    """Read pinned inputs once per invocation. No builds or worker requests."""
    from . import auto_boundary, auto_fragments, auto_gaps, auto_header_retry, auto_include_retry, auto_storage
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
    from . import auto_split_sources
    secondary = {name for _, name in auto_split_sources.groups(units, population, rows, PREFIX)}
    revision, files = type_inventory.headers(config, sources=sorted(set(units.values()) | secondary))
    # Reuse existing compatible header definitions, including their own dependencies.
    pinned = {k[4:]: (parent/'baseline'/k).read_bytes() for k in plan['files']
              if k.startswith('src/') and not k.endswith('.cpp')}
    if any(sha256(data).hexdigest() != plan['files']['src/'+k] for k, data in pinned.items()):
        raise ReconError('changed pinned header')
    files.update(pinned)
    files.update(auto_storage.declarations(files, pinned))
    projected, ownership = _drafts(config, plan, image, records, population, rows, units, extra,
                                    provisional, revision, files, pinned, gaps=gaps)
    from . import auto_declaration_retry, auto_dependency_retry, auto_reindex, auto_source_retry
    declarations = auto_declaration_retry.Evidence(config, image)
    inventory, drafts, graph, cache, spans, supplements = projected
    config._spelling_offers = supplements
    # Compiler failures, changed plans and selected fragments are live inputs
    # even when every byte of the original reference projection is unchanged.
    for key, (draft, values) in drafts.items():
        path = units[key]
        code = draft['units'][key]
        fragments = 'fragments' in draft
        if fragments:
            draft, values = auto_fragments.restore(pool(config)/'units'/key, draft, values)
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
            auto_boundary.validate(image, draft, ownership=ownership)
            values.update(updates)
            inventory.setdefault('boundary_retries', {})[key] = len(draft['remainder'])
        elif not view.iterator_retry and fragments:
            base = pool(config)/'units'/key
            # Split sources already tried their direct includes at projection.
            # Only a measured declaration can justify an additional provider.
            # A dependency retry freezes its route. Newly installed providers
            # cannot insert an unrecorded stage before a checked descendant.
            if ('split_source' not in draft and (not view.dependency_retry or view.include_retry) and
                    (retry := auto_include_retry.retry(base, key, draft, values, path, files, graph, pinned, cache))):
                draft, values = retry
                inventory.setdefault('include_retries', {})[key] = draft['include_retry']['added']
            if view.include_retry and 'include_retry' not in draft:
                raise ReconError('orphaned include retry '+key)
            parent = base.with_name(key+auto_include_retry.SUFFIX) if 'include_retry' in draft else base
            if ((not view.dependency_retry or view.declaration_retry) and (retry := auto_declaration_retry.retry(
                    declarations, parent, key, draft, values, path, files, graph))):
                draft, values = retry
                inventory.setdefault('declaration_retries', {})[key] = draft['declaration_retry']['providers']
        if view.include_retry and not ('include_retry' in draft or 'declaration_retry' in draft):
            raise ReconError('orphaned include retry '+key)
        if view.declaration_retry and 'declaration_retry' not in draft:
            raise ReconError('orphaned declaration retry '+key)
        if fragments:
            prior = owner_view(config, key, draft) if ('include_retry' in draft or
                                                       'declaration_retry' in draft) else copy(view)
            prior.source_retry = prior.extension_retry = prior.dependency_retry = False
            if ((not view.dependency_retry or view.source_retry) and
                    (retry := auto_source_retry.retry(auto_plan.folder(prior), key, draft, values, path, files,
                                                      graph, pinned, cache, supplements.get(key)))):
                draft, values = retry
                prior.source_retry = True
                inventory.setdefault('source_retries', {})[key] = draft['source_retry']
                if 'provisional_owner' in draft:
                    for field in ('projected', 'contiguous'):
                        methods = inventory['methods'][key]
                        methods[field] = sorted(set(methods[field]) | draft['fragments'].keys())
            elif view.source_retry:
                raise ReconError('orphaned source retry '+key)
            if retry := auto_dependency_retry.retry(auto_plan.folder(prior), key, draft, values, path,
                                                    files, graph, pinned, cache):
                draft, values, history = retry
                inventory.setdefault('dependency_retries', {})[key] = history
        if view.dependency_retry and 'dependency_retry' not in draft:
            raise ReconError('orphaned dependency retry '+key)
        if view.extension_retry:
            view.extension_retry = False
            draft, values = auto_reindex.restore(auto_plan.folder(view), key, draft, values, supplements.get(key))
            inventory.setdefault('expanded_methods', {})[key] = draft['extension_retry']['added']
        drafts[key] = draft, values
    from . import auto_binding_boundary, auto_console_enroll
    auto_console_enroll.discover(config, image, records, population, rows, excluded, inventory, drafts, profile, spans)
    live = comparison.source_inputs(config.root)
    auto_binding_boundary.discover(config, image, records, gaps, rows, excluded, inventory, drafts, profile,
                                   spans, ownership, live)
    inventory['summary'] = dict(candidates=len(drafts), functions=sum(
        len(plan['remainder']) for plan, _ in drafts.values()), skipped=len(inventory['skipped']))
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


def _family(item):
    """Match method spelling in one namespace, ignoring only the declaring class."""
    prototype = item.get('prototype', '')
    match = auto_slots._PROTOTYPE.fullmatch(prototype.strip()) if isinstance(prototype, str) else None
    if not match:
        return
    name, args, const = match.groups()
    path = name.rsplit('::', 2)
    if len(path) == 3 and path[-1] != path[-2] and not path[-1].startswith('__'):
        return path[0], path[-1], args, const


def _supported_leaves(policy, drafts, fresh):
    """A verified sibling is a tiebreaker only for a closed graph in a new draft."""
    covered = getattr(policy, 'covered', {})
    if not fresh or not covered or not getattr(policy, 'direct', None):
        return set()
    known = {_family(i) for key, (plan, _) in drafts.items() for i in plan['remainder']
             if covered.get(i['symbol']) == key}
    known.discard(None)
    return {key for key in fresh if not auto_schedule.compiler_only(drafts[key][0])
            and any(_family(i) in known and auto_schedule.independent(policy, i['symbol'])
                    for i in drafts[key][0]['remainder'])}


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
    supported = _supported_leaves(policy, drafts, [key for _, key in ranked])
    ranked.extend((q.priority(), key) for key, q in measured.items() if q.eligible())
    # Use the same order for preview, the scheduling ledger and admission.
    # Interrupted jobs and replays keep their priority over new builds.
    impact = {}
    if getattr(policy, 'scope', None) is not None:
        for group in catalog.get('shared_header_failures', ()):
            for key in group['retries']:
                if key not in measured:
                    impact[key] = max(impact.get(key, 0), group['functions'])
    # A reproducible console projection needs only a compiler trial. Preserve
    # interrupted work and replays ahead of every fresh admission.
    ranked.sort(key=lambda pair: (pair[0][0], not drafts[pair[1]][0].get('console_family'),
                                  -impact.get(pair[1], 0), pair[1] not in supported, pair[0][1:]))
    return [key for _, key in ranked], measured


def _continuation(config, policy):
    view = auto_extend.extended(config)
    root = auto_plan.folder(view)
    return auto_schedule.Queue(view, auto.read(root/'plan.json'), auto.read(root/'run.json'), policy)


def _providers(config, queues, policy, image, order=(), measured=None, drafts=None):
    """Share current consumer demand across local repairs, sampling and promotion."""
    from . import auto_weak, auto_weak_tasks
    if policy is not None:
        policy.weak_drafts = {}
    if policy is not None and drafts:
        for key in order:
            if key in measured:
                continue
            plan = drafts[key][0]
            if (key not in RESERVED and not plan.get('experiments')
                    and not auto_schedule.compiler_only(plan) and plan.get('profile') == policy.profile
                    and set(plan['units']) == {key} and not plan.get('pilot') and plan.get('remainder')
                    and policy.scope is not None and policy.scope.get(key, plan['units'][key]) == plan['units'][key]):
                policy.weak_drafts[key] = plan['units'][key]
    leads = auto_weak.plan(config, queues, policy, image)
    config.weak_providers = leads
    config.weak_yields = getattr(policy, 'weak_yields', {})
    previous = getattr(policy, 'weak_additions', {})
    if not (leads or previous):
        return
    if drafts:
        auto_weak_tasks.prioritize(policy, order, measured)
    for key, paths in previous.items():
        remaining = set(policy.providers.pop(key, ())) - paths
        if remaining:
            policy.providers[key] = sorted(remaining)
    policy.weak_additions = {}
    for key, paths in leads.items():
        other = set(policy.providers.get(key, ()))
        policy.weak_additions[key] = set(paths) - other
        policy.providers[key] = sorted(other.union(paths))
    changed = leads.keys() | previous.keys()
    for q in queues:
        if not (q.interrupted or q.replay) and q.plan['units'].keys() & changed:
            q.refresh()


def _prerequisites(measured, policy):
    """Plan compiler work even for owners with no eligible paid request."""
    from . import auto_accessors, auto_inline_retry, auto_issue_replay, auto_linkage, auto_returns, auto_stream_retry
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
        if auto_inline_retry.candidate(queue):
            kinds.add('inline-getter')
        if policy.providers.get(key):
            kinds.add('provider')
        if not kinds:
            continue
        path = queue.plan['units'][key]
        providers = [k for k, sources in policy.providers.items() if path in sources]
        priority = getattr(queue.view, 'issue_priority', {})
        impact = max((priority.get(sid, 0) for sid in queue.blockers), default=0)
        weights = getattr(queue.view, 'issue_bytes', {})
        waiting = max((weights.get(sid, 0) for sid in queue.blockers), default=0)
        tasks.append(dict(unit=key, source=path, blockers=sorted(kinds), providers=sorted(providers),
                          issue_impact=impact, issue_bytes=waiting,
                          declarations=bool(kinds & {'type', 'dispatch', 'dependency'}),
                          storage='data' in kinds, needed_by=policy.providers.get(key, []),
                          **auto_schedule.completion(list(queue.rows.values()),
                                                     hint=queue.state.get('unit_counts', {}).get(key))))
    return sorted(tasks, key=lambda task: (-task['issue_bytes'], -task['issue_impact'], not task['needed_by'],
                                           -auto_schedule.provider_yield(policy, task['unit']),
                                           -len(task['needed_by']), task['remaining'],
                                           auto_schedule.gap_rank(task), task['unit']))


def _family_replays(measured, image, limit):
    """Measure changed class patterns before any fresh model reservation."""
    from . import auto_diagnostic_family, auto_ref_family, auto_sibling_replay, auto_weak_tasks
    trials = []
    for replay in (auto_ref_family.replay, auto_diagnostic_family.replay, auto_sibling_replay.replay):
        # Recovery queues cannot offer a repair or supply scheduling evidence.
        eligible = ((key, q) for key, q in measured.items()
                    if q.state.get('snapshot') and not q.interrupted and not q.replay)
        ordered = auto_weak_tasks.repair_order(eligible) if replay is auto_ref_family.replay else eligible
        for key, q in ordered:
            if len(trials) >= limit:
                return trials
            if (auto_schedule.compiler_only(q.plan) or key in getattr(q.policy, 'mapped', {})
                    or q.policy.owners is not None and key not in q.policy.owners):
                continue
            if replay is auto_sibling_replay.replay:
                # A useful pattern requires a newer exact body and at least one remaining target.
                prior = q.base.get('results', {})
                if not any(row.get('state') == 'exact' and prior.get(sid, {}).get('state') != 'exact'
                           for sid, row in q.rows.items()):
                    continue
            if trial := replay(q, image):
                trials.append(dict(unit=key, **trial))
    return trials


def _repair(measured, tasks, image, limit, *, board=None):
    """Bound actual trials, not inspections. A rejected proposal is memoized by its inputs."""
    from . import auto_inline_retry, auto_issue_replay, auto_stream_retry
    trials = []
    pending = [t['unit'] for t in tasks]
    by_unit = {t['unit']: t for t in tasks}
    while pending and len(trials) < limit:
        if board:
            weights = getattr(board, 'byte_priorities', {})
            pending.sort(key=lambda key: (
                -max((weights.get(s, 0) for s in measured[key].blockers), default=0),
                -max((board.priorities.get(s, 0) for s in measured[key].blockers), default=0)))
        task = by_unit[pending.pop(0)]
        replay = None
        if 'linkage' in task['blockers']:
            replay = auto_repair.linkage
        elif 'stream' in task['blockers']:
            replay = auto_stream_retry.replay
        ordinary = task['declarations'] or task['needed_by']
        if not replay and 'inline-getter' not in task['blockers'] and not ordinary:
            continue
        q = measured[task['unit']]
        if auto.paused(q.view):
            break
        if replay:
            if trial := replay(q, image):
                trials.append(dict(unit=task['unit'], **trial))
            continue
        if 'inline-getter' in task['blockers'] and (trial := auto_inline_retry.replay(q, image)):
            trials.append(dict(unit=task['unit'], **trial))
            continue
        if not ordinary:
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
    policy = auto_schedule.Policy(config, profile, production=True, drafts=drafts)
    index = auto_ledger.index(policy, _graph_plans(plan, drafts), prepare=ledger)
    order, measured = _queues(config, catalog, drafts, policy)
    queues = [_continuation(config, policy), *measured.values()]
    _providers(config, queues, policy, image, order, measured, drafts)
    auto_schedule.rank_types(queues)
    auto_refill.bind(policy, queues)
    board = auto_issues.Board(policy, queues)
    if not any(k not in measured for k in order):
        auto_refill.replenish(policy, queues, image=image)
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
                blocked_files=blocked, weak_tasks=getattr(policy, 'weak_tasks', []),
                providers=policy.providers, windows=auto_targets.plan(config)[0],
                prerequisites=_prerequisites(measured, policy),
                replay=[dict(queue=q.root.name, symbols=q.replay) for q in
                        sorted((q for q in queues if q.replay), key=auto_schedule.Queue.priority)],
                admissions=admissions)


def _top_up(config, image, drafts, order, queues, units):
    """Fill unused admission slots before the last independent work drains.

    Admission and paid dispatch have independent capacities. Even a full
    worker batch or a single speculative fallback can leave room to check
    other files. Keep interrupted or paused checkpoints intact.
    """
    from . import auto_boundary
    if len(order) >= units or not queues:
        return []
    if (any(q.interrupted or q.replay for q in queues)
            or any(auto.paused(q.view) for q in queues)
            or any(auto.paused(owner_view(config, key, drafts[key][0])) for key in order)):
        return []
    return auto_boundary.enroll(config, image, drafts, units-len(order))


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
        policy = auto_schedule.Policy(config, profile, production=production, drafts=drafts)
    ledger = production and continuation and policy is not None and hasattr(config, 'publication_pilot')
    selection = {}
    if ledger:
        from . import auto_ledger
        if not config.publication_pilot and not _expanded and getattr(config, 'attribution_pass', None):
            from . import auto_advance, auto_header_pool
            if not auto_advance._paused(config) and auto_advance._shared_ready(config):
                selection['header_probes'] = auto_header_pool.refresh(config, drafts, units)
        parent = auto.read(auto_plan.folder(auto_extend.extended(config))/'plan.json')
        index = auto_ledger.index(policy, _graph_plans(parent, drafts), prepare=True)
    order, measured = _queues(config, catalog, drafts, policy)
    queues = [_continuation(config, policy)] if continuation and policy else []
    admitted, dispatched, stopped = [], 0, None
    # In production the file bound controls new baseline builds. Already
    # measured owners compete with the continuation for the same jobs.
    combined = production and policy is not None
    trials = []
    choices = {}
    board = None
    if combined:
        recovering = any(q.interrupted or q.replay for q in [*queues, *measured.values()])
        order = [] if recovering else [k for k in order if k not in measured]
        if not recovering:
            if (ledger and not _expanded and not config.publication_pilot and len(order) < units
                    and getattr(config, '_spelling_offers', None)):
                from . import auto_advance, auto_reindex
                if not auto_advance._paused(config) and auto_advance._shared_ready(config):
                    extensions = auto_reindex.advance(config, image, drafts, measured, policy, units-len(order))
                    if extensions:
                        selection['extension_trials'] = extensions
                    if any(r['status'] == 'measured' for r in extensions.values()):
                        return dict(run(config, units, limit, continuation=continuation, production=production,
                                        before_workers=before_workers, repair_continuation=repair_continuation,
                                        _expanded=True), **selection)
            if (ledger and not _expanded and not config.publication_pilot and limit and not selection.get('extension_trials')
                    and (added := _top_up(config, image, drafts, order, [*queues, *measured.values()], units))):
                log('Admitting additional method groups', len(added), flush=True)
                return dict(run(config, units, limit, continuation=continuation, production=production,
                                before_workers=before_workers, repair_continuation=repair_continuation,
                                _expanded=True), **selection)
            if ledger:
                _providers(config, [*queues, *measured.values()], policy, image, order, measured, drafts)
                from . import auto_explore
                choices = auto_explore.select(config, policy, order, drafts, units)
                if choices:
                    selection['file_choices'] = choices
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
            if key in choices:
                auto_explore.record(config, key, choices[key], plan, None)
            continue
        rows, state = auto.initialize(view, plan)
        if not state.get('checked'):
            if not state.get('snapshot'):
                rows = auto.checkpoint(view, plan, image, state, rows)
            state['checked'] = ['baseline']
            atomic_json(root/'run.json', state)
        if key in choices:
            auto_explore.record(config, key, choices[key], plan, rows)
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
        families = []
        if ledger and not recovering and not config.publication_pilot:
            families = _family_replays(measured, image, max(0, units-len(trials)))
            from . import auto_emission
            families.extend(auto_emission.run(queues, image, min(8, 2*units)))
            from . import auto_stream_header
            families.extend(auto_stream_header.run(queues, image, 1))
            from . import auto_permute
            families.extend(auto_permute.run(queues, image, min(8, 2*units)))
            trials.extend(families)
        replays = None
        if (not (combined and recovering) and not getattr(config, 'publication_pilot', False)
                and (combined or limit)):
            from . import auto_recompile
            replays = policy.recompilations = auto_recompile.Replays(3*units, config)
            replays.run(queues, image)
        if (board and ledger and not recovering and limit and not config.publication_pilot
                and not (replays and (replays.pending or replays.trials))):
            from . import auto_specialist
            board.queues = queues
            extra = auto_specialist.run(board, image, trials, limit=min(8, 2*units))
            families.extend(extra)
            trials.extend(extra)
        settling = auto_schedule.hold_repairs(queues, families)
        auto_schedule.rank_types([*measured.values(), *(queues[:1] if continuation else [])])
        if ledger and not recovering:
            from . import auto_refill
            if (not config.publication_pilot and not trials and not (replays and replays.trials)
                    and not getattr(policy, 'owners', None)):
                from . import auto_options
                if control := auto_options.survey(list(measured.values()), image):
                    selection['compiler_observation'] = control
            auto_refill.bind(policy, queues)
        if board:
            board.queues = queues
            board.refresh()
            selection['issues'] = board.save()
        if ledger and not recovering:
            if (limit and not settling and not config.publication_pilot and not order
                    and not (replays and replays.pending)):
                selection['refill'] = auto_refill.replenish(policy, queues, image=image)
                if selection['refill']:
                    log('Additional function offers', len(selection['refill']), flush=True)
            policy.inventory_inputs = image, catalog
            selection['ledger'] = auto_ledger.snapshot(config, policy, queues, drafts,
                                                      [k for k in order if k not in admitted], index)
            if not config.publication_pilot:
                from . import auto_receipts
                auto_receipts.backfill(queues, image, selection['ledger'].get('summary', {}).get('inventory', {}))
        # A local production transaction must finish before the next paid
        # batch. Never change the selection of an interrupted transaction.
        local = combined and not recovering and before_workers and before_workers()
        # Newly measured ordinary bodies from a generated family get their
        # first owner comparison before spending a worker reservation.
        console_ready = combined and not recovering and any(
            key in measured and drafts[key][0].get('console_family')
            and any(row['state'] == 'exact' for row in measured[key].rows.values()) for key in admitted)
        if console_ready:
            selection['console_integration'] = True
        # Only already eligible independent workers may share a pass with verified private edits.
        # Class work and last-resort refill reconsider the full population after production settles.
        if (local or console_ready or replays and replays.pending
                or settling and not (limit and any(q.eligible() for q in queues))):
            selection['local_only'] = True
        else:
            if (ledger and not recovering and not settling and limit and not config.publication_pilot
                    and (service := getattr(config, 'class_service', None))):
                service.start(queues)
            if combined and getattr(config, 'publication_pilot', False):
                from . import auto_pilot
                selection['pilot_owner'] = auto_pilot.restrict(queues, policy, config.pilot_remaining)
            if combined and recovering:
                dispatched, stopped = auto_schedule.dispatch(queues, image, limit, resume_only=True)
            else:
                dispatched, stopped = auto_schedule.dispatch(queues, image, limit)
            if replays and not stopped and (not dispatched or dispatched >= limit):
                replays.flush(queues, image)
            if (board and ledger and not recovering and not stopped and not dispatched and not settling
                    and not trials and not admitted and not (replays and replays.trials)
                    and limit and not config.publication_pilot
                    and getattr(config, 'data', {}).get('run', {}).get('dependency_share_percent')
                    and (service := getattr(config, 'class_service', None))):
                from . import auto_issue_tasks
                offers = service.wait_for_offer()
                if offers and not auto.paused(queues[0].view):
                    extra = auto_issue_tasks.declarations(board, image, offers, units)
                    if extra:
                        trials.extend(extra)
                        board.refresh()
                        selection['issues'] = board.save()
            if board and not stopped and dispatched:
                selection['issues'] = board.save()
        if replays and (replays.trials or replays.deferred):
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
