"""Reproject untouched, unbound or compiler-blocked owners into private queues."""
from copy import deepcopy
from functools import lru_cache
from hashlib import sha256
import re

from match.ownership import Ownership
from . import (auto, auto_dedicated, auto_fragments, auto_header_retry, auto_slots, build,
               comparison, source, type_inventory)
from .config import ReconError
from .util import atomic_json, digest


SUFFIX = '-boundary'
RECEIPT = 'boundary-selection.json'
_FAILURE = 'Missing, ambiguous or misplaced definition, or incorrect binding.'


def _check(condition, detail):
    if not condition:
        raise ReconError('boundary retry: '+detail)


@lru_cache(maxsize=1)
def _ownership(image):
    return Ownership(image)


def _project(plan, raw, pins):
    """Reuse the pinned include directives and extract only complete, marked methods."""
    unit, = plan['units']
    path = plan['units'][unit]
    text = raw.decode()
    original = plan['description']['units'][unit]['bodies']
    selected = {i['symbol']: i['prototype'] for i in plan['remainder']}
    for marker in original.values():
        text = text.replace('/* recon:'+marker+' */ ', '').replace(' /* end:'+marker+' */', '')
    marked, bodies, rejected = auto_slots.map_slots(text, selected)
    _check(marked.encode() == raw and bodies == original and not rejected, 'changed baseline markers')
    # Carry no other global definitions into the projected translation unit.
    lines = text.splitlines()
    failed = pins.get('lines', ())
    code = source.masked(text).splitlines()
    for n in failed:
        if not 1 <= n <= len(code) or not code[n-1].strip() or code[n-1].lstrip().startswith('#'):
            raise ValueError('unlocated source failure')
    includes = []
    for n, line in enumerate(code):
        if not line.strip():
            continue
        if not re.match(r'^\s*#\s*include\b', line):
            break
        directive = re.match(r'^\s*#\s*include\s*(<[^>]+>|"[^"]+")', lines[n])
        if not directive:
            raise ValueError('unsupported include')
        includes.append('#include '+directive[1]+'\n')
    if not includes:
        raise ValueError('no include preamble')
    marked, bodies, rejected, spans = auto_fragments.extract(path, text.encode(), selected, failed_lines=failed)
    sibling = marked.splitlines(keepends=True)[0]
    if sibling not in includes:
        raise ValueError('missing sibling header')
    if pins.get('headers'):
        includes = [sibling]
    data = (''.join(includes)+marked.split('\n', 1)[1]).encode()
    if 'failure' in pins and data == raw:
        raise ValueError('unchanged failed source')
    if failed:
        # A diagnostic outside the methods must also lose its offending line.
        # Formatting alone (for instance rebuilding a namespace) is no repair.
        retained = {''.join(s.split()) for s in source.masked(data.decode()).splitlines()}
        if any(''.join(code[n-1].split()) in retained for n in failed):
            raise ValueError('failed source line still present')
    comparison.style(''.join(includes), header=True)
    draft = deepcopy(plan)
    draft['fragments'] = {s: [x+len(includes)-1 for x in span] for s, span in spans.items()}
    draft['description']['units'][unit]['bodies'] = bodies
    draft['remainder'] = [i for i in draft['remainder'] if i['symbol'] in bodies]
    draft['excluded'].update(rejected)
    draft['files'][path] = sha256(data).hexdigest()
    return draft, {path: data}


def _choose(draft, changes, keep, pins):
    offered = sorted(draft['fragments'])
    _check(keep and keep <= set(offered), 'invalid selection')
    omit = set(offered)-keep
    if omit:
        draft, changes = auto_fragments.reduce_methods(draft, changes, omit)
    draft['boundary_retry'] = dict(pins, offered=offered, keep=sorted(keep))
    build.validate_description(draft['description'])
    return draft, changes


def validate(image, draft, *, ownership=None):
    """Recheck the original ELF forecast. This never approves a candidate."""
    unit, = draft['units']
    record = draft['boundary_retry']
    if ownership is None:
        ownership = _ownership(image)
    else:
        _check(ownership.digest == sha256(image.data).hexdigest(), 'different original boundary inputs')
    keep = auto_fragments.owned_run(ownership, unit, record['offered'])
    actual = draft['fragments'].keys()
    _check(record['keep'] == sorted(keep) and actual <= keep
           and auto_fragments.owned_run(ownership, unit, actual) == actual, 'changed file boundary')


def _blocked(base, unit, plan):
    """Require a current front-end failure in code the projection can leave out."""
    if any(k in plan for k in ('include_retry', 'provisional_owner', 'console_family')):
        return
    work = ('baseline.json', 'current', 'run.json', 'checks', auto_fragments.RECEIPT)
    for name in ('baseline', 'plan.json', 'blocked.json', *work):
        path = base/name
        _check(path.resolve() == path, 'linked failed queue')
    if any((base/name).exists() for name in work):
        return
    blocked = auto.read(base/'blocked.json')
    reason = blocked.get('reason', '')
    path = plan['units'][unit]
    if (blocked.get('status') != 'blocked' or blocked.get('plan') != digest(plan)
            or not reason.startswith(tuple('queue build failed '+unit+' '+phase+' exit 1\n'
                                           for phase in ('compiler', 'dependency scan')))
            or not path.startswith('src/') or not path.endswith('.cpp') or path[:-4]+'.h' not in plan['files']
            or not all(i['unit'] == unit for i in plan['remainder'])):
        return
    lines = auto_fragments.failed_lines(plan, reason)
    headers = set(auto_header_retry._DIAGNOSTIC.findall(reason))
    if not (headers or lines) or not headers <= plan['files'].keys():
        return
    tree = base/'baseline'
    _check(auto.read(base/'plan.json') == plan and comparison.source_inputs(tree) == plan['files'],
           'changed failed enrollment')
    dependencies = plan['files'].keys()-{path}
    if headers:
        # A reported header may also be required indirectly by the sibling.
        # Resolve both closures from the same frozen bytes, never the live tree.
        from . import auto_discover
        files = {k[4:]: (tree/k).read_bytes() for k in plan['files'] if k.startswith('src/')}
        try:
            graph = type_inventory.graph(files)
            original = auto_discover.dependencies(path[4:], graph)
            retained = auto_discover.dependencies(path[4:-4]+'.h', graph)
        except ValueError:
            return
        if not {h[4:] for h in headers} <= set(original)-set(retained):
            return
        dependencies = {'src/'+name for name in retained}
    pins = dict(plan=digest(plan), failure=digest(blocked), lines=sorted(lines), headers=sorted(headers))
    return pins, dependencies


def _untouched(base, unit, plan):
    """Only retire the scheduler view of a file with no usable bindings or edits."""
    if (plan.get('version') != 3 or plan.get('pilot') or plan['units'].keys() != {unit}
            or any(k in plan for k in ('experiments', 'fragments', 'destructor_family', 'boundary_retry',
                                       'iterator_retry', 'header_retry', 'source_retry', 'extension_retry'))
            or not auto_dedicated._enabled(plan['profile'])):
        return
    if (base/'blocked.json').exists():
        return _blocked(base, unit, plan)
    if not (base/'run.json').is_file():
        return
    for name in ('baseline', 'current', 'plan.json', 'run.json', 'baseline.json', 'checks'):
        path = base/name
        _check(path.resolve() == path, 'linked original queue')
    state = auto.read(base/'run.json')
    if (state.keys()-{'baseline', 'checked', 'files', 'finished', 'snapshot', 'unit_counts'}
            or state['finished'] or state.get('checked') != ['baseline'] or not state.get('snapshot')
            or state['files'] != plan['files']):
        return
    baseline = auto.read(base/'baseline.json')
    rows = baseline['results']
    items = plan['remainder']
    if (not rows or rows.keys() != {i['symbol'] for i in items} or len(rows) != len(items)
            or not all(i['unit'] == unit for i in items)
            or not all(r['state'] == 'unverified' and r.get('diagnostics') == _FAILURE for r in rows.values())):
        return
    _check(baseline['plan'] == digest(plan) and state['baseline'] == digest(baseline)
           and auto.read(base/'plan.json') == plan and auto.latest(base, baseline, state) == rows
           and comparison.source_inputs(base/'baseline') == comparison.source_inputs(base/'current') == plan['files'],
           'changed original enrollment')
    return dict(plan=digest(plan), state=digest(state)), None


def retry(base, unit):
    """Recover the one active projection from immutable inputs, never from supplied source."""
    folder = base.with_name(base.name+SUFFIX)
    if not folder.exists() and not folder.is_symlink():
        return
    try:
        for path in (base, base/'plan.json', folder, folder/'plan.json', folder/RECEIPT):
            _check(path.resolve() == path, 'linked enrollment')
        _check((folder/RECEIPT).is_file(), 'orphaned selection')
        plan = auto.read(base/'plan.json')
        original = _untouched(base, unit, plan)
        _check(original, 'changed original queue')
        pins, _ = original
        record = auto.read(folder/RECEIPT)
        path = plan['units'][unit]
        draft, changes = _project(plan, build.tree_path(base/'baseline', path).read_bytes(), pins)
        keep = set(record['keep'])
        _check('failure' in pins or len(keep) < len(plan['remainder']), 'unchanged selection')
        draft, changes = _choose(draft, changes, keep, pins)
        _check(draft['boundary_retry'] == record, 'changed selection')
        draft, changes = auto_fragments.restore(folder, draft, changes)
        if (folder/'plan.json').exists():
            _check(auto.read(folder/'plan.json') == draft, 'changed projection plan')
        elif any((folder/name).exists() for name in ('baseline.json', 'run.json', 'blocked.json')):
            raise ReconError('boundary retry: missing projection plan')
        return draft, changes
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as error:
        raise ReconError('boundary retry: malformed inputs '+unit) from error


def enroll(config, image, drafts, limit):
    """Offer bounded, disjoint projections when ordinary admissions run low."""
    from . import auto_discover, auto_schedule
    if limit <= 0:
        return []
    root = auto_discover.pool(config)/'units'
    candidates = []
    live = None
    for unit, (plan, files) in drafts.items():
        base = build.tree_path(root, unit)
        if (base.with_name(unit+SUFFIX).exists() or (base/'pause').exists()
                or plan['units'].keys() != {unit}):
            continue
        path = plan['units'][unit]
        if build.tree_path(config.root, path).exists():
            continue
        original = _untouched(base, unit, plan)
        if not original:
            continue
        pins, dependencies = original
        _check({k: sha256(v).hexdigest() for k, v in files.items()} == plan['files'], 'changed discovery input')
        try:
            draft, changes = _project(plan, files[path], pins)
        except (ValueError, RecursionError):
            continue
        keep = auto_fragments.owned_run(_ownership(image), unit, draft['fragments'])
        if not keep or ('failure' not in pins and len(keep) == len(plan['remainder'])):
            continue
        proposal, _ = _choose(draft, changes, keep, pins)
        # Preserve the order of measured unbound files. Rank new compiler
        # proposals by the headers still needed, then by the methods recovered.
        cost = (-1, -1)
        if dependencies is not None:
            if live is None:
                live = comparison.source_inputs(config.root)
            cost = auto_schedule.dependency_cost(path, {k: plan['files'][k] for k in dependencies}, live)
        candidates.append((cost, -len(keep), unit, proposal['boundary_retry']))
    admitted = []
    for _, _, unit, selection in sorted(candidates)[:limit]:
        folder = root/(unit+SUFFIX)
        _check(folder.resolve() == folder and not folder.exists(), 'changed retry directory')
        atomic_json(folder/RECEIPT, selection)
        admitted.append(unit)
    return admitted
