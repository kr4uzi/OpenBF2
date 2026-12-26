"""One private full-header console owner variant per pass, behind joint layout checks."""
from collections import Counter
from copy import copy
from hashlib import sha256
from pathlib import Path
import re

from match import ELF, Unusable
from . import (auto, auto_console as console, auto_console_admit, auto_console_dispatch,
               auto_console_enroll, auto_console_inventory, auto_console_module,
               auto_console_registration, auto_discover, auto_header_pool, auto_owners,
               auto_plan, auto_receiver_layout as receivers, build, comparison, type_inventory, type_probe)
from .config import ReconError
from .util import atomic_json, digest, file_hash


def _folder(parent):
    """Tie measurements to this immutable source population and the active generator."""
    rules = [file_hash(p) for p in (__file__, receivers.__file__, console.__file__,
                                   auto_console_dispatch.__file__, auto_console_enroll.__file__,
                                   auto_console_inventory.__file__, auto_console_module.__file__,
                                   auto_console_registration.__file__, auto_header_pool.__file__,
                                   type_probe.__file__)]
    key = digest([parent.checkpoint, rules, parent.view.data['reference']['commit']])
    path = build.tree_path(parent.view.root, 'state/auto-receiver/'+key)
    if path.resolve() != path:
        raise ReconError('linked receiver folder')
    return path


def _view(parent, folder, name):
    if not re.fullmatch(r'[A-Za-z_]\w*Template', name, re.ASCII):
        raise ReconError('invalid console receiver')
    view = copy(parent.view)
    view.queue_root = folder/name
    return view


def _candidate(config):
    catalog = auto_discover.pool(config)/'catalog.json'
    if not catalog.is_file():
        return
    matches = [k for k, v in auto.read(catalog)['units'].items()
               if v.get('path') == console._SOURCES[console._CONSTANT] and v.get('console_family')]
    if len(matches) == 1:
        return auto_console_admit._queue(config, matches[0])


def _eligible(parent):
    return (parent and parent.plan.get('console_family') == parent.key and not parent.plan.get('experiments')
            and parent.plan.get('console_subset', {}).get('reference') == console._SOURCES[console._CONSTANT]
            and parent.state.get('files') == parent.plan['files']
            and not parent.state.get('finished') and not parent.state.get('batch')
            and not hasattr(parent.view, 'queue_root'))


def _load(path):
    if path.is_symlink() or path.resolve() != path:
        raise ReconError('linked receiver checkpoint')
    if not path.is_file():
        return
    record = auto.read(path)
    if record.pop('checksum', None) != digest(record):
        raise ReconError('changed receiver checkpoint')
    return record


def _save(path, record):
    atomic_json(path, dict(record, checksum=digest(record)))


def _offer(parent, owner, headers, image, layout, files):
    """Retain the original subset, source location, lifecycle bodies and ordinary slot identities."""
    key = parent.key
    old = parent.plan['console_subset']
    selected = [owner['classes'][n] for n in old['numbers']]
    if (owner['anchor'] != console._CONSTANT or owner['unit'] != key
            or owner['file'] != Path(parent.path).name or old['total'] != len(owner['classes'])
            or old['hooks'] != sorted(s for row in selected for s in row['hooks'].values())
            or sha256(headers[old['reference']]).hexdigest() != parent.plan['reference']):
        raise ReconError('changed console receiver inputs')
    selected.extend(i['row'] for i in layout['bindings'])
    selected.sort(key=lambda i: i['number'])
    if len(selected) > 32:
        raise ValueError('receiver exceeds console comparison bound')
    data, details = receivers.expand(parent.view, image, owner, headers, layout, selected, files)
    index = auto_discover.index(parent.view)
    marked, slots, items, _ = auto_console_enroll.proposal(
        owner, selected, data, details, parent.items, index, [], partial=True)
    if (parent.plan['description']['units'][key]['bodies'] != slots
            or parent.plan['remainder'] != items or parent.plan['pilot']):
        raise ValueError('different receiver lifecycle mapping')
    files = files | {parent.path: marked}
    subset = dict(old, numbers=[r['number'] for r in selected],
                  hooks=sorted(s for r in selected for s in r['hooks'].values()))
    required = sorted(i['row']['hooks'][method] for i in layout['bindings']
                      for method in ('isObjectActive', 'executeObjectMethod'))
    receiver = dict(name=layout['name'], parent=parent.checkpoint, required=required)
    return dict(parent.plan, files=auto_owners.hashes(files), console_subset=subset, receiver=receiver), files


def _admissible(parent, candidate):
    """Only add a queue choice if every new access and an ordinary definition match."""
    if (candidate.key != parent.key or candidate.items != parent.items or not candidate.exact
            or candidate.plan['description'] != parent.plan['description']
            or candidate.plan['profile'] != parent.plan['profile']
            or candidate.plan['receiver']['parent'] != parent.checkpoint):
        return False
    auto.preserved(parent.rows, candidate.rows, parent.state['finished'])
    required = candidate.plan['receiver']['required']
    facts = Counter(next(iter(candidate.rows.values()))['facts'])
    return (bool(required) and len(set(required)) == len(required)
            and all(facts['binding '+sid] == facts['checks function '+sid] == 1 for sid in required))


def _trial(parent, folder, image, headers, owner, layout, files):
    view = _view(parent, folder, layout['name'])
    plan, inputs = _offer(parent, owner, headers, image, layout, files)
    observed = receivers.probe(view, plan['profile'], files, layout)
    note = dict(receiver=layout['name'], layout=observed, bindings=len(layout['bindings']))
    if auto.paused(parent.view):
        raise ReconError('pause file')
    report = auto_discover.prepare(view, plan, inputs, image)
    if report.get('status') == 'blocked':
        return dict(note, status='blocked', reason=report['reason'][:384])
    old, state = auto.initialize(view, plan)
    rows = auto.checkpoint(view, plan, image, state, old)
    replacement = auto_owners.Owner(view, state, plan, parent.key, parent.items, rows)
    replacement.verify()
    facts = Counter(next(iter(rows.values()))['facts'])
    note.update(lifecycle=replacement.exact, checkpoint=replacement.checkpoint,
                hooks=sum(facts['binding '+sid] == facts['checks function '+sid] == 1
                          for sid in plan['receiver']['required']))
    if not replacement.exact:
        detail = next(iter(rows.values()))['diagnostics']
        return dict(note, status='blocked', reason='ordinary lifecycle remains unresolved: '+detail[:288])
    try:
        if _admissible(parent, replacement):
            return dict(note, status='eligible')
    except ReconError as error:
        return dict(note, status='blocked', reason=str(error)[:384])
    return dict(note, status='blocked', reason='incomplete receiver dispatch')


def advance(config):
    """Under the coordinator lock, try one receiver without changing any frozen plan."""
    parent = _candidate(config)
    if not _eligible(parent) or auto.paused(parent.view):
        return dict(status='idle')
    folder = _folder(parent)
    path = folder/'trials.json'
    record = _load(path) or dict(parent=parent.checkpoint, trials={}, complete=False)
    if record['parent'] != parent.checkpoint:
        raise ReconError('different console receiver checkpoint')
    if record['complete']:
        return dict(status='idle', measured=len(record['trials']))
    profile, pinned = auto_header_pool._pins(config)
    image = ELF.read(config.original(console.PROGRAM))
    if (profile != parent.plan['profile'] or sha256(image.data).hexdigest() != profile['program_sha256']):
        raise ReconError('different console receiver profile')
    key = parent.key
    owner = auto_console_inventory.inventory(config, image, units=[key])[key]
    revision, headers = type_inventory.headers(config, sources=[console._SOURCES[owner['anchor']],
                                                                'Core/ModuleRegistry.cpp'])
    if revision != parent.plan['revision'] or revision != config.data['reference']['commit']:
        raise ReconError('different console receiver reference')
    candidates = list(receivers.layouts(image, owner, headers, console.eligible(owner)))
    remaining = [v for v in candidates if v['name'] not in record['trials']]
    if not remaining:
        record['complete'] = True
        _save(path, record)
        return dict(status='idle', measured=len(record['trials']))
    layout = max(remaining, key=lambda v: sum(sum(i['row']['sizes'].values()) for i in v['bindings']))
    name = layout['name']
    # Use the same dependency-checked C++98 conversion as ordinary discovery.
    revision, originals = type_inventory.headers(config)
    if revision != parent.plan['revision']:
        raise ReconError('changed receiver header revision')
    drafts, closures, skipped = auto_header_pool.inventory(profile, originals, pinned)
    try:
        if layout['path'] not in closures:
            raise ValueError(skipped.get(layout['path'], 'no receiver header closure'))
        files = {'src/'+n: drafts[n] for n in closures[layout['path']]}
        result = _trial(parent, folder, image, headers, owner, layout, files)
    except (ValueError, comparison.CompileError, Unusable) as error:
        result = dict(status='blocked', receiver=name, reason=str(error)[:384])
    parent.verify()
    record['trials'][name] = result
    record['complete'] = len(remaining) == 1
    _save(path, record)
    return result


def prefer(parent, proof=None):
    """A distinct ordinary Owner still goes through every production and publication gate."""
    if not _eligible(parent):
        return parent
    folder = _folder(parent)
    record = _load(folder/'trials.json')
    if not record or record['parent'] != parent.checkpoint:
        return parent
    requested = proof['owners'].get(parent.key) if proof else None
    if proof and requested in (None, parent.checkpoint):
        return parent
    for name, row in sorted(record['trials'].items(), key=lambda e: -e[1].get('hooks', 0)):
        if row['status'] != 'eligible' or requested and row['checkpoint'] != requested:
            continue
        view = _view(parent, folder, name)
        root = auto_plan.folder(view)
        state, plan = auto.read(root/'run.json'), auto.read(root/'plan.json')
        base = auto.read(root/'baseline.json')
        candidate = auto_owners.Owner(view, state, plan, parent.key, parent.items, auto.latest(root, base, state))
        if (candidate.checkpoint != row['checkpoint'] or state['files'] != plan['files']
                or plan['receiver']['name'] != name):
            raise ReconError('changed receiver owner checkpoint')
        candidate.verify()
        if _admissible(parent, candidate):
            return candidate
    return parent
