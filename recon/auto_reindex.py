"""Re-measure additional pinned methods without abandoning the measured owner or its jobs."""
from copy import copy, deepcopy
from hashlib import sha256
from pathlib import Path
import re
import tempfile

from match import Unusable
from . import (auto, auto_fragments, auto_plan, auto_publish, auto_slots,
               auto_source_retry, build, comparison)
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest, file_hash


SUFFIX = '-expanded'


def _require(condition, message):
    if not condition:
        raise ReconError('expanded owner: '+message)


def predecessor(child, plan):
    """Resolve only a pinned sibling. No arbitrary previous plan is a valid source of evidence."""
    record = (plan or {}).get('extension_retry', {})
    name = record.get('parent', '')
    _require(re.fullmatch(r'[1-9]\d*:[1-9]\d*(?:-[a-z0-9]+)?', name, re.ASCII)
             and child.name == name.partition('-')[0]+SUFFIX and child.resolve() == child,
             'invalid prior queue')
    parent = child.with_name(name)
    _require(all((parent/f).resolve() == parent/f for f in ('plan.json', 'run.json')),
             'linked prior queue')
    old, state = auto.read(parent/'plan.json'), auto.read(parent/'run.json')
    _require(record['plan'] == digest(old) and record['state'] == digest(state)
             and 'extension_retry' not in old and old['profile'] == plan['profile']
             and old['units'] == plan['units'] and not old['pilot'] and not plan['pilot']
             and old['remainder'] == plan['remainder'][:len(old['remainder'])],
             'changed prior queue')
    return parent, old, state


def original(view, plan, item, identity):
    if 'extension_retry' in plan:
        parent, old, state = predecessor(auto_plan.folder(view), plan)
        if item in old['remainder'] and identity['description'] == digest(old['description']):
            return parent, old, state


def strip_extra(data, plan, key):
    slots = plan['description']['units'][key]['bodies']
    return _plain(data, {k: slots[k] for k in plan['extension_retry']['added']}).encode()


def _plain(data, slots):
    text = data.decode()
    for marker in slots.values():
        left, right = '/* recon:'+marker+' */ ', ' /* end:'+marker+' */'
        if text.count(left) != 1 or text.count(right) != 1 or text.index(left) >= text.index(right):
            raise ValueError('inconsistent earlier markers')
        text = text.replace(left, '').replace(right, '')
    return text


def _mark(raw, old, targets, additions):
    """Make only marker edits and complete isolated method insertions at spare source lines."""
    text = _plain(raw, old)
    if additions:
        lines = text.split('\n')
        for start, body in additions:
            end = start+len(body)
            if end > len(lines):
                lines.extend(['']*(end-len(lines)))
            if any(lines[start:end]):
                raise ValueError('overlapping method projection')
            lines[start:end] = body
        text = '\n'.join(lines)
    marked, slots, rejected = auto_slots.map_slots(text, targets)
    if (rejected or not old.items() <= slots.items()
            or not auto_source_retry._retains(raw.decode(), marked, old)):
        raise ValueError('different earlier method')
    if not additions and _plain(marked.encode(), {k: v for k, v in slots.items() if k not in old}) != raw.decode():
        raise ValueError('changed text outside new markers')
    return marked.encode(), slots


def _extra(plan, expanded):
    if (not expanded or plan.get('pilot') or plan.get('seeds') or len(plan['units']) != 1
            or any(k in plan for k in ('experiments', 'provisional_owner', 'console_family',
                                       'destructor_family', 'extension_retry', 'split_source'))):
        return []
    supplement, _ = expanded
    if (any(supplement.get(k) != plan.get(k) for k in
            ('version', 'units', 'parent', 'profile', 'revision', 'reference'))
            or not supplement.get('reference_spelling')
            or any(k in supplement for k in ('experiments', 'provisional_owner', 'destructor_family', 'split_source'))
            or any(i not in supplement['remainder'] for i in plan['remainder'])):
        return []
    return [i for i in supplement['remainder'] if i not in plan['remainder']]


def _project(plan, baseline, expanded, parent, state, *, selected=None, omit=()):
    key, = plan['units']
    path = plan['units'][key]
    original = plan['description']['units'][key]['bodies']
    extra = _extra(plan, expanded)
    if not extra:
        raise ValueError('no additional methods')
    supplement, inputs = expanded
    wanted = {i['symbol']: i['prototype'] for i in extra if i['symbol'] not in omit
              and (selected is None or i['symbol'] in selected)}
    current = (parent/'current'/path).read_bytes()
    _require(sha256(current).hexdigest() == state['files'][path], 'changed parent candidate')
    blocks, spans = [], {}
    if 'fragments' in plan:
        # A previous compiler projection may have discarded these bodies.
        # Paste only whole reference methods at their own unoccupied lines.
        body = _plain(inputs[path], supplement['description']['units'][key]['bodies'])
        marked, slots, _, spans = auto_fragments.extract(path, body.encode(), wanted, preserve_lines=True)
        lines = _plain(marked.encode(), slots).split('\n')
        occupied = [_plain(data, original).split('\n') for data in (baseline[path], current)]
        spans = {sid: span for sid, span in spans.items()
                 if all(not any(source[span[0]-1:span[1]-1]) for source in occupied)}
        blocks = sorted((start-1, lines[start-1:end-1]) for start, end in spans.values())
        keep = set(spans)
    else:
        keep = set(wanted)
        for raw in (baseline[path], current):
            _, slots, _ = auto_slots.map_slots(_plain(raw, original), wanted)
            keep.intersection_update(slots)
    if not keep or selected is not None and keep != set(selected):
        raise ValueError('no reproducible additional method')
    items = plan['remainder']+[i for i in extra if i['symbol'] in keep]
    targets = {i['symbol']: i['prototype'] for i in items}
    if len(targets) != len(items) or any(i['unit'] != key for i in items):
        raise ValueError('ambiguous expanded population')
    marked, slots = _mark(baseline[path], original, targets, blocks)
    working, active = _mark(current, original, targets, blocks)
    if active != slots:
        raise ValueError('different current slots')
    record = dict(plan=digest(plan), state=digest(state), parent=parent.name, added=sorted(keep))
    revised = deepcopy({k: v for k, v in plan.items() if not k.endswith('_retry')})
    revised.update(extension_retry=record, remainder=items)
    revised['files'][path] = sha256(marked).hexdigest()
    revised['description']['units'][key]['bodies'] = slots
    for sid in keep:
        revised['excluded'].pop(sid, None)
    if spans:
        revised['fragments'].update(spans)
    build.validate_description(revised['description'])
    return revised, baseline | {path: marked}, working


def restore(parent, key, draft, values, expanded):
    """Recreate the activation from the pinned draft and the untouched previous checkpoint."""
    root = parent.with_name(key+SUFFIX)
    _require(root.resolve() == root and (root/'plan.json').is_file(), 'missing enrollment '+key)
    saved = auto.read(root/'plan.json')
    state = auto.read(parent/'run.json')
    _require(auto.read(parent/'plan.json') == draft, 'changed earlier plan '+key)
    try:
        proposal, inputs, _ = _project(draft, values, expanded, parent, state,
                                       selected=saved['extension_retry']['added'])
    except (ValueError, KeyError, RecursionError) as error:
        raise ReconError('cannot reproduce expanded enrollment '+key) from error
    _require(saved == proposal, 'changed expanded proposal '+key)
    return proposal, inputs


def _preserved(before, rows, history, *, unchanged):
    current = {sid: rows[sid] for sid in before}
    try:
        auto.preserved(before, current, history)
    except ReconError as error:
        raise ValueError(str(error)) from error
    for sid, row in before.items():
        after = current[sid]
        if unchanged and any(row.get(k) != after.get(k) for k in
                             ('object_sha256', 'state', 'percentage', 'facts', 'unit_state')):
            raise ValueError('marker-only rebuild changed object or verdict')
        if (row['state'] == 'different' and after['state'] != 'exact'
                and (after['state'] != 'different' or (after.get('percentage') or 0) < (row.get('percentage') or 0))):
            raise ValueError('lost earlier score')


def _trial(queue, key, baseline, expanded, image, target):
    from . import auto_efficiency, auto_migrate
    parent, plan = queue.root, queue.plan
    _require(not any(p.is_symlink() for p in parent.rglob('*')), 'linked prior queue')
    state, before, previous = auto_migrate._old(parent, plan)
    _require(state == queue.state and auto.read(parent/'plan.json') == plan
             and plan['files'] == {n: sha256(v).hexdigest() for n, v in baseline.items()},
             'changed earlier queue')
    path = plan['units'][key]
    view = copy(queue.view)
    view.selecting_methods = True
    omit = set()
    for _ in range(5):
        proposal, inputs, working = _project(plan, baseline, expanded, parent, state, omit=omit)
        items = proposal['remainder']
        added = proposal['extension_retry']['added']
        if 'fragments' in plan:
            from . import auto_boundary
            slots = proposal['fragments'].keys()
            contiguous = auto_fragments.owned_run(auto_boundary._ownership(image), key, slots)
            if contiguous != slots:
                if not plan['fragments'].keys() < contiguous:
                    raise ValueError('noncontiguous expanded ownership')
                omit.update(slots-contiguous)
                continue
        counts = {}
        try:
            rows = auto_plan.measure(view, proposal, image, parent/'baseline', items, assisted=True,
                                     replacements={path: inputs[path]})
            latest = auto_plan.measure(view, proposal, image, parent/'current', items, assisted=True,
                                       replacements={path: working}, unit_counts=counts)
        except comparison.CompileError as error:
            failed = auto_fragments.failed_methods(proposal, str(error)) if 'fragments' in proposal else set()
            if not failed or not failed < set(added):
                raise
            omit.update(failed)
            continue
        break
    else:
        raise ValueError('expanded compiler selection exhausted')
    unchanged = 'fragments' not in plan
    _preserved(before, rows, {}, unchanged=unchanged)
    _preserved(previous, latest, state['finished'], unchanged=unchanged)
    _preserved({sid: rows[sid] for sid in added}, latest, {}, unchanged=False)
    if not any(latest[sid]['state'] in ('exact', 'different') for sid in added):
        raise ValueError('no additional comparable method')
    base = dict(plan=digest(proposal), results=rows)
    check = dict(plan=digest(proposal), results=latest)
    updated = dict(state, files=state['files'] | {path: sha256(working).hexdigest()},
                   baseline=digest(base), snapshot=digest(check), unit_counts=counts)
    # Install only after both comparisons. A crash leaves the previous queue active.
    with tempfile.TemporaryDirectory(dir=target.parent.parent) as tmp:
        staged = Path(tmp)/key
        for name, data in inputs.items():
            atomic_bytes(build.tree_path(staged/'baseline', name), data)
        for name in updated['files']:
            data = working if name == path else build.tree_path(parent/'current', name).read_bytes()
            atomic_bytes(build.tree_path(staged/'current', name), data)
        atomic_json(staged/'current/targets'/auto_plan.PROGRAM/'build.json', proposal['description'])
        atomic_json(staged/'plan.json', proposal)
        atomic_json(staged/'baseline.json', base)
        atomic_json(staged/'checks'/(digest(check)+'.json'), check)
        atomic_json(staged/'run.json', updated)
        auto_efficiency.extend_sessions(parent, staged, plan, proposal, state)
        _require(auto_publish._queue(view, staged, updated)[2] == latest
                 and comparison.source_inputs(staged/'baseline') == proposal['files']
                 and auto_migrate._old(parent, plan) == (state, before, previous)
                 and auto.read(parent/'plan.json') == plan and not auto.paused(queue.view)
                 and not target.exists() and not target.is_symlink(), 'changed activation inputs')
        staged.rename(target)
    exact = [i for i in items if i['symbol'] in added and latest[i['symbol']]['state'] == 'exact']
    return dict(status='measured', scope='private', methods=len(added), retained=len(before),
                histories=len(state['finished']), exact=len(exact), exact_bytes=sum(i['size'] for i in exact))


def advance(config, image, drafts, measured, policy, limit):
    """Spend only spare file admissions on new methods, never a worker reservation."""
    from . import auto_discover
    if limit <= 0 or getattr(policy, 'owners', None) is not None or getattr(policy, 'scope', None) is None:
        return {}
    offered = getattr(config, '_spelling_offers', {})
    candidates = []
    for key in offered.keys() & measured.keys():
        queue = measured[key]
        if (key in auto_discover.RESERVED or key in policy.mapped or key in policy.partial
                or queue.interrupted or queue.replay or auto.paused(queue.view)
                or queue.plan['profile'] != policy.profile or policy.scope.get(key) != queue.plan['units'][key]
                or not queue.state.get('snapshot') or 'baseline' not in queue.state.get('checked', [])):
            continue
        extra = _extra(queue.plan, offered[key])
        if not extra:
            continue
        stamp = digest([file_hash(__file__), queue.plan, queue.state, offered[key][0]])
        record = auto_discover.pool(config)/'expansions'/(stamp+'.json')
        _require(record.resolve() == record, 'linked expansion receipt')
        if not record.exists():
            candidates.append((-sum(i['size'] for i in extra), key, record))
    trials = {}
    for _, key, record in sorted(candidates)[:limit]:
        queue = measured[key]
        if auto.paused(queue.view):
            break
        target = queue.root.with_name(key+SUFFIX)
        try:
            result = _trial(queue, key, drafts[key][1], offered[key], image, target)
        except (ValueError, RecursionError, Unusable, comparison.CompileError) as error:
            if isinstance(error, comparison.CompileError) and 'build_host:' in str(error):
                raise
            result = dict(status='rejected', scope='private', reason=str(error)[:384])
            atomic_json(record, result)
        trials[key] = result
    return trials
