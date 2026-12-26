"""Reproduce the pool's saved selections in a separately remeasured queue."""
from copy import copy
from pathlib import Path
import re
import shutil
import tempfile

from . import (auto, auto_boundary, auto_declaration_retry, auto_dependency_retry,
               auto_discover, auto_extend, auto_fragments, auto_header_retry,
               auto_include_retry, auto_iterator, auto_plan, auto_reindex, auto_source_retry)
from .config import ReconError
from .util import atomic_json, digest


_RETRIES = {auto_declaration_retry.SUFFIX: 'declaration_retry',
            auto_source_retry.SUFFIX: 'source_retry',
            **dict.fromkeys(auto_dependency_retry.SUFFIXES, 'dependency_retry'),
            auto_reindex.SUFFIX: 'extension_retry',
            auto_iterator.SUFFIX: 'iterator_retry', auto_header_retry.SUFFIX: 'header_retry',
            auto_include_retry.SUFFIX: 'include_retry', auto_boundary.SUFFIX: 'boundary_retry'}


def _require(ok, message):
    if not ok:
        raise ReconError('queue migration: '+message)


def _view(config, root):
    view = copy(config)
    view.queue_root = root
    _require(auto_discover.pool(view) == root/'auto-pool'
             and auto_plan.folder(auto_extend.extended(view)) == root/'auto-next', 'unexpected queue root')
    return view


def _pins(previous, current, record):
    """Retry evidence comes from the original queue, including its failure or untouched run."""
    old, new = (digest(auto.read(root/'plan.json')) for root in (previous, current))
    _require(record['plan'] == old and ('state' in record) != ('failure' in record),
             'changed retry parent '+previous.name)
    key, name = ('state', 'run.json') if 'state' in record else ('failure', 'blocked.json')
    before, after = (auto.read(root/name) for root in (previous, current))
    _require(record[key] == digest(before), 'changed retry evidence '+previous.name)
    if key == 'failure':
        _require(before['plan'] == old and after == dict(before, plan=new),
                 'changed compiler failure '+previous.name)
    return dict(record, plan=new, **{key: digest(after)})


def _replace(folder, plan, revised):
    """Relink the staged measurements. Never rewrite a historical check in place."""
    old, new = digest(plan), digest(revised)
    if (folder/'blocked.json').exists():
        blocked = auto.read(folder/'blocked.json')
        _require(blocked['plan'] == old and not (folder/'baseline.json').exists()
                 and not (folder/'run.json').exists(), 'invalid blocked retry '+folder.name)
        atomic_json(folder/'blocked.json', dict(blocked, plan=new))
    else:
        baseline = auto.read(folder/'baseline.json')
        _require(baseline['plan'] == old, 'invalid retry baseline '+folder.name)
        updated = dict(baseline, plan=new)
        if (folder/'run.json').exists():
            state = auto.read(folder/'run.json')
            _require(state['baseline'] == digest(baseline), 'invalid retry state '+folder.name)
            if state.get('snapshot'):
                results = auto.latest(folder, baseline, state)
                check = dict(plan=new, results=results)
                state['snapshot'] = digest(check)
                path = folder/'checks'/(state['snapshot']+'.json')
                _require(not path.exists() or auto.read(path) == check, 'changed retry checkpoint '+folder.name)
                atomic_json(path, check)
            atomic_json(folder/'run.json', dict(state, baseline=digest(updated)))
        atomic_json(folder/'baseline.json', updated)
    atomic_json(folder/'plan.json', revised)


def _selection(previous, current, draft, values):
    """Reconstruct the original untrimmed draft before trusting its omitted method set."""
    old, new = (auto.read(root/'plan.json') for root in (previous, current))
    original = dict(draft, profile=old['profile'], parent=old['parent'])
    for field in _RETRIES.values():
        if field in old:
            original[field] = old[field]
    receipt = auto.read(previous/auto_fragments.RECEIPT)
    selected, inputs = auto_fragments.restore(previous, original, values)
    _require(selected == old and auto.read(current/auto_fragments.RECEIPT) == receipt,
             'changed original method selection '+previous.name)
    atomic_json(current/auto_fragments.RECEIPT, dict(receipt, draft=digest(draft), selected=digest(new)))
    _require(auto_fragments.restore(current, draft, values) == (new, inputs),
             'changed migrated method selection '+previous.name)


def _selections(config, prior, staged, selections):
    # Discovery normally consumes these selections before returning its drafts.
    # Replay in an empty private pool with just the prerequisites for their retries.
    with tempfile.TemporaryDirectory(dir=staged) as tmp:
        scratch = Path(tmp)
        for name in ('baseline.json', 'plan.json'):
            atomic_json(scratch/'auto-next'/name, auto.read(staged/'auto-next'/name))
        shutil.copytree(staged/'auto-next/baseline', scratch/'auto-next/baseline', symlinks=True)
        for name, unit in selections.items():
            if name == unit:
                continue
            pool = scratch/'auto-pool/units'
            parents = [unit]
            if name.endswith(auto_dependency_retry.SUFFIXES):
                position = auto_dependency_retry.SUFFIXES.index(name[len(unit):])
                parents.extend(unit+suffix for suffix in auto_dependency_retry.SUFFIXES[:position])
                parents.extend(unit+suffix for suffix in auto_dependency_retry.PARENTS if suffix)
            if name in (unit+auto_declaration_retry.SUFFIX, unit+auto_source_retry.SUFFIX):
                parents.append(unit+auto_include_retry.SUFFIX)
            if name == unit+auto_source_retry.SUFFIX:
                parents.extend((unit+auto_header_retry.SUFFIX, unit+auto_declaration_retry.SUFFIX))
            for parent in parents:
                source = staged/'auto-pool/units'/parent
                if source.is_dir() and not (pool/parent).exists():
                    shutil.copytree(source, pool/parent, symlinks=True)
            if name == unit+auto_boundary.SUFFIX:
                receipt = auto_boundary.RECEIPT
                atomic_json(pool/name/receipt, auto.read(staged/'auto-pool/units'/name/receipt))
        _, drafts, _ = auto_discover.discover(_view(config, scratch))
        for name, unit in selections.items():
            _require(unit in drafts, 'lost method draft '+name)
            _selection(prior/'auto-pool/units'/name, staged/'auto-pool/units'/name, *drafts[unit])


def migrate(config, prior, staged):
    """Rebind retry plans, prove the same selections, then refresh scheduling from those plans."""
    _require(staged.resolve() == staged and prior.resolve() == prior and staged != prior,
             'expected separate private queues')
    oldpool = prior/'auto-pool'
    view = _view(config, staged)
    pool = auto_discover.pool(view)
    names = {path.parent.name for path in (oldpool/'units').glob('*/plan.json')}
    _require(names == {path.parent.name for path in (pool/'units').glob('*/plan.json')},
             'changed pool population')
    if not (oldpool/'catalog.json').exists() and not names:
        return {}
    previous, current = (auto.read(root/'auto-next/plan.json') for root in (prior, staged))
    catalog = auto.read(oldpool/'catalog.json')
    _require(catalog['parent'] == digest(previous), 'changed catalog parent')
    parent = digest(current)
    changes, selections = {}, {}
    for name in sorted(names, key=lambda n: (n.endswith(auto_reindex.SUFFIX),
                                             n.endswith(auto_dependency_retry.SUFFIXES),
                                             n.endswith(auto_source_retry.SUFFIX),
                                             n.endswith(auto_declaration_retry.SUFFIX), n)):
        unit, sep, suffix = name.partition('-')
        field = _RETRIES.get(sep+suffix)
        _require(re.fullmatch(r'[1-9]\d*:[1-9]\d*', unit, re.ASCII) and unit in catalog['units']
                 and (not sep or field and unit in names), 'unexpected owner '+name)
        source, target = (root/'units'/name for root in (oldpool, pool))
        _require(source.resolve() == source and target.resolve() == target, 'linked queue '+name)
        old, plan = (auto.read(root/'plan.json') for root in (source, target))
        _require(old['units'].keys() == {unit} and old['parent'] == catalog['parent']
                 and old['profile'] == previous['profile']
                 and plan == dict(old, parent=parent, profile=current['profile'])
                 and set(old).intersection(_RETRIES.values()) == ({field} if field else set()),
                 'changed enrollment '+name)
        if field:
            parent_name = unit
            if field == 'declaration_retry':
                parent_name = old[field]['parent']
                _require(parent_name in (unit, unit+auto_include_retry.SUFFIX) and parent_name in names,
                         'unexpected declaration retry parent')
            elif field == 'source_retry':
                parent_name = old[field]['parent']
                _require(parent_name in names and parent_name in
                         (unit, unit+auto_include_retry.SUFFIX, unit+auto_header_retry.SUFFIX,
                          unit+auto_declaration_retry.SUFFIX), 'unexpected source retry parent')
            elif field == 'dependency_retry':
                parent_name = old[field]['parent']
                stage = auto_dependency_retry.SUFFIXES.index(sep+suffix)+1
                _require(parent_name in names and old[field]['stage'] == stage and auto_dependency_retry.predecessor(
                    unit, stage, parent_name, auto.read(source.with_name(parent_name)/'plan.json')),
                         'unexpected dependency retry parent')
            elif field == 'extension_retry':
                parent_name = old[field]['parent']
                choices = {unit} | {unit+s for s in _RETRIES if s != auto_reindex.SUFFIX}
                _require(parent_name in names and parent_name in choices, 'unexpected expansion parent')
            pins = _pins(source.with_name(parent_name), target.with_name(parent_name), old[field])
            revised = dict(plan, **{field: pins})
            if field == 'boundary_retry':
                for root in (source, target):
                    _require(auto.read(root/auto_boundary.RECEIPT) == old[field],
                             'changed boundary selection '+name)
                atomic_json(target/auto_boundary.RECEIPT, pins)
            _replace(target, plan, revised)
            changes[name] = dict(before=digest(old), after=digest(revised))
        if (source/auto_fragments.RECEIPT).is_file():
            selections[name] = unit
    if selections:
        _selections(config, prior, staged, selections)
    atomic_json(pool/'catalog.json', dict(catalog, parent=parent))
    auto_discover.refresh(view)
    return changes
