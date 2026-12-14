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
from . import (auto, auto_extend, auto_plan, auto_profiles, auto_slots, build, calibration, comparison,
               component_corpus, header_drafts, source, type_inventory)
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest


# These file records are reserved from worker training for independent validation.
RESERVED = frozenset(auto_profiles.UNITS) | frozenset(component_corpus.UNITS)
PREFIX = 'Code/BF2/'


def owner_view(config, unit):
    view = copy(config)
    view.pool_unit = unit
    return view


def pool(config):
    root = build.tree_path(config.root, 'state/auto-pool')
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


def discover(config):
    """Read pinned inputs once per invocation. No builds or worker requests."""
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
    units = owners(image, set(plan['units']) | RESERVED, rows)
    revision, files = type_inventory.headers(config, sources=units.values())
    # Reuse existing compatible header definitions, including their own dependencies.
    pinned = {k[4:]: (parent/'baseline'/k).read_bytes() for k in plan['files']
              if k.startswith('src/') and not k.endswith('.cpp')}
    if any(sha256(data).hexdigest() != plan['files']['src/'+k] for k, data in pinned.items()):
        raise ReconError('changed pinned header')
    files.update(pinned)
    graph = type_inventory.graph(files)
    population = auto_plan.population(config, dict(program_sha256=profile['program_sha256'], units=units), image)
    inventory = dict(revision=revision, parent=digest(plan), units={}, skipped={})
    drafts, cache = {}, {}
    spans = [(i['address'], i['size']) for i in plan['pilot']+plan['remainder']]
    for key, path in sorted(units.items()):
        pool_ = population[key]
        selected = {s: item['prototype'] for s, item in pool_.items()
                    if rows.get((item['address'], item['prototype'])) == {PREFIX+path}}
        try:
            if not selected:
                raise ValueError('no independent indexed address and signature')
            text = adapt(files[path].decode('utf-8-sig'))
            marked, slots, rejected = auto_slots.map_slots(text, selected)
            if not slots:
                raise ValueError(next(iter(rejected.values()), 'no mapped body'))
            inputs = dependencies(path, graph)
            values = {'src/'+path: marked.encode()}
            for name in inputs:
                if name == path:
                    continue
                if name not in pinned and name not in cache:
                    cache[name] = header_drafts._convert(name, files[name], graph)
                data = pinned.get(name)
                if data is None:
                    data, _, issues = cache[name]
                    if issues:
                        raise ValueError(name+' '+issues[0])
                values['src/'+name] = data
            items = [pool_[s] for s in slots]
            proposed = spans+[(i['address'], i['size']) for i in items]
            if calibration.unique_bytes(proposed) != sum(n for _, n in proposed):
                raise ValueError('overlapping definition')
        except (ValueError, ReconError, RecursionError) as error:
            inventory['skipped'][key] = dict(path=path, reason=str(error)[:300])
            continue
        spans = proposed
        hashes = {k: sha256(v).hexdigest() for k, v in values.items()}
        inventory['units'][key] = dict(path=path, bodies=len(items), dependencies=len(inputs)-1,
                                       source_bytes=len(files[path]), source_sha256=graph['sha256'][path])
        code = 'src/'+path
        entry = dict(kind='source', name=Path(path).name, source=code, option_set='candidate', bodies=slots)
        desc = dict(version=1, defaults={}, option_sets=dict(candidate=profile['spec']), units={key: entry})
        build.validate_description(desc)
        draft = dict(version=3, parent=inventory['parent'], revision=revision, profile=profile,
                     description=desc, units={key: code}, files=hashes, pilot=[], remainder=items,
                     excluded=rejected, seeds={}, hints={}, reference=graph['sha256'][path])
        drafts[key] = draft, values
    inventory['summary'] = dict(candidates=len(drafts), functions=sum(
        u['bodies'] for u in inventory['units'].values()), skipped=len(inventory['skipped']))
    inventory['order'] = sorted(drafts, key=lambda k: (
        len(drafts[k][1]), inventory['units'][k]['source_bytes'], k))
    return inventory, drafts, image


def prepare(config, plan, files, image):
    """Freeze one owner. Preserve failed compiles separately from infrastructure errors."""
    root = auto_plan.folder(config)
    tree = root/'baseline'
    record = root/'plan.json'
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
    auto.checkpoint(view, plan, image, state, rows)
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
            if (auto_plan.folder(owner_view(config, key))/'plan.json').exists() and (
                    catalog['units'].get(key) != prior['units'][key]
                    or auto.read(auto_plan.folder(owner_view(config, key))/'plan.json') != drafts[key][0]):
                raise ReconError('changed enrolled source '+key)
    atomic_json(path, catalog)
    return catalog, drafts, image


def run(config, units, limit=0):
    """Bound owner admissions independently from the number of model-capable jobs."""
    if type(units) is not int or units < 1 or type(limit) is not int or limit < 0:
        raise ReconError('expected a positive source limit and a nonnegative job limit')
    catalog, drafts, image = refresh(config)
    admitted, dispatched, stopped = [], 0, None
    for key in catalog['order']:
        view = owner_view(config, key)
        root = auto_plan.folder(view)
        if auto.paused(view):
            stopped = 'pause file'
            break
        if (root/'blocked.json').exists():
            continue
        enrolled = (root/'baseline.json').exists()
        if enrolled and (root/'run.json').exists():
            summary = auto.status(view)
            batch = summary.get('refilled')
            replay = batch and batch['phase'] not in summary['checked']
            if summary['checked'] and (not limit or not (replay or summary['remainder']['pending'])):
                continue
        plan, files = drafts[key]
        admitted.append(key)
        log('Checking owner', key, plan['units'][key], flush=True)
        outcome = prepare(view, plan, files, image)
        if outcome.get('status') != 'blocked':
            rows, state = auto.initialize(view, plan)
            if not state.get('checked'):
                if not state.get('snapshot'):
                    rows = auto.checkpoint(view, plan, image, state, rows)
                state['checked'] = ['baseline']
                atomic_json(root/'run.json', state)
            if limit:
                before = len(state['finished'])
                groups = auto_extend.batches(root, plan, auto.read(root/'baseline.json'), state)
                summary = auto.process(view, plan, image, rows, state, groups, limit-dispatched)
                dispatched += len(state['finished'])-before
                stopped = summary.get('stopped')
        if len(admitted) == units or stopped or limit and dispatched == limit:
            break
    result = dict(status(config), selected=admitted, dispatched=dispatched)
    if stopped:
        result['stopped'] = stopped
    return result
