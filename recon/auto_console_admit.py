"""Screen a fresh console projection for ordinary owner replay.

The generated methods are weak definitions. Their comparisons can be part
of an owner's evidence, but they cannot stand in for the owner's body slots.
Nothing here imports a private source, credits progress or authorizes a push.
"""
from collections import Counter
from hashlib import sha256

from . import (auto, auto_console_inventory, auto_discover, auto_extend, auto_owners,
               auto_partial, auto_plan, auto_publish, auto_slots, build, comparison, type_check)
from .config import ReconError


def _require(condition):
    if not condition:
        raise ReconError('inconsistent console comparison')


def _inputs(image, owner, profile, data, rows, judge, report):
    key, name = owner['unit'], owner['file']
    row = rows[key]
    source = '/checkout/src/'+name
    _require(judge.p is image and build.record_key(judge.record) == key and judge.record.name == name
             and report['unit'] == dict(table=judge.record.table, index=judge.record.index, name=name)
             and profile['program'] == auto_plan.PROGRAM and profile['judge_sha256'] == build.judge_hash()
             and sha256(image.data).hexdigest() == profile['program_sha256'] == report['program_sha256']
             and row['unit'] == key and row['status'] == 'built' and row['kind'] == 'source'
             and row['identity'] == dict(profile['identity'], options=profile['spec'])
             and sha256(judge.o.data).hexdigest() == row['sha256'] == report['object_sha256']
             and row['dependencies'][source] == dict(path=source, sha256=sha256(data).hexdigest()))
    comparison.style(data.decode(), header=True)


def _evidence(owner, selected, judge, report):
    """Intersect the selected hooks, their emission sites and the unit judge's facts."""
    wanted = {}
    seen = set()
    for row in selected:
        n = row['number']
        _require(n not in seen and owner['classes'][n] == row)
        seen.add(n)
        for hook, sid in row['hooks'].items():
            _require(sid not in wanted)
            wanted[sid] = (owner['namespace'], owner['anonymous'], n, hook), row['sizes'][hook]
    _require(wanted)
    layout = {f"{r['symbol_table']}:{r['symbol_index']}": r for r in judge.layout
              if r['emitted_index'] == judge.record.index and r['binding'] == 'weak'
              and r['unit_basis'] in ('anchored', 'bounded') and not r['unit_candidates']}
    facts = type_check.unit_facts(judge, report, None)
    counts = Counter(facts['facts'])
    kept = Counter((r['symbol']['table'], r['symbol']['index'], r['state'])
                   for r in report['weak_symbols'])
    weak, ordinary = {}, {}
    for index, symbol in judge.pairs.items():
        if symbol.kind != 2 or not symbol.size:
            continue
        sid = build.record_key(symbol)
        if (not type_check.supported(facts, sid) or counts['binding '+sid] != 1
                or counts['checks function '+sid] != 1 or judge.function_states.get(index) != 'exact'):
            continue
        if sid in wanted:
            label, size = wanted[sid]
            site = layout.get(sid)
            if (symbol.binding == 2 and site and (site['name'], site['address']) == (symbol.name, symbol.value)
                    and auto_console_inventory._parse(symbol.name) == label and symbol.size == size
                    and kept[symbol.table, symbol.index, 'exact'] == 1):
                weak[sid] = size
        elif symbol.binding in (0, 1) and (symbol.table, symbol.index) in judge.owned:
            # The judge separates startup code from ordinary definitions.
            ordinary[sid] = symbol.size
    ordinary = {sid: ordinary[sid] for row in report['checks']
                if row['check'] == 'functions' and 'function' in row
                and (original := row['function']['original'])
                and (sid := f"{original['table']}:{original['index']}") in ordinary}
    return wanted, weak, ordinary, facts


def _queue(config, key):
    """Look up only this owner. An unrelated queue cannot supply a missing body."""
    view = auto_discover.owner_view(config, key)
    folder = auto_plan.folder(view)
    if not (folder/'run.json').exists():
        view = auto_extend.extended(config)
        folder = auto_plan.folder(view)
        if not (folder/'run.json').exists() or key not in auto.read(folder/'plan.json')['units']:
            return None
    state = auto.read(folder/'run.json')
    if not state.get('snapshot') or {'pending', 'paused', 'active', 'pending_type'} & state.keys():
        return None
    plan, items, rows = auto_publish._queue(view, folder, state)
    group = {item['symbol']: item for item in items if item['unit'] == key}
    if group:
        return auto_owners.Owner(view, state, plan, key, group, {s: rows[s] for s in group})


def _check_queue(queue, image, profile, data, rows, report, ordinary):
    """Require the same marked source and object, then use the normal body checks."""
    key = queue.key
    _require(key not in queue.plan.get('experiments', {}) and not queue.plan.get('destructor_family')
             and all(queue.plan['profile'][k] == profile[k] for k in (
                 'program', 'program_sha256', 'kit', 'language', 'identity', 'judge_sha256', 'spec')))
    marked, slots, rejected = auto_slots.map_slots(data.decode(), {
        s: item['prototype'] for s, item in queue.items.items()})
    _require(not rejected and slots == queue.plan['description']['units'][key]['bodies']
             and slots.keys() & ordinary.keys())
    path = build.tree_path(auto_plan.folder(queue.view)/'current', queue.path)
    _require(path.read_bytes() == marked.encode()
             and all(row['object_sha256'] == report['object_sha256'] for row in queue.rows.values()))
    queue.clean(marked.encode())
    judge, replay, results, complete = auto_owners.compare(image, rows, key, queue.items)
    _require(replay == report and not auto_owners._lost(queue.rows, results)
             and (complete or auto_partial.classify(judge, replay, results) is not None)
             and all(results[s]['state'] == 'exact' for s, r in queue.rows.items() if r['state'] == 'exact'))


def preflight(config, image, owner, profile, data, selected, rows, judge, report, *, coverage=None):
    """Return bounded diagnostics only. A positive result still requires joint replay."""
    blockers = []
    result = dict(status='blocked', scope='private', requires='standard_owner_replay', blockers=blockers)
    key = owner['unit']
    try:
        _inputs(image, owner, profile, data, rows, judge, report)
        wanted, weak, ordinary, facts = _evidence(owner, selected, judge, report)
    except (ReconError, KeyError, TypeError, ValueError):
        blockers.append(dict(code='inconsistent_comparison'))
        return result
    result.update(selected_hooks=len(wanted), weak_functions=len(weak), weak_bytes=sum(weak.values()),
                  weak_symbols=sorted(weak)[:3], ordinary_functions=len(ordinary),
                  ordinary_bytes=sum(ordinary.values()), ordinary_symbols=sorted(ordinary)[:3],
                  anchor_kind='function' if image.functions.get(owner['anchor']) else 'data')
    if not weak:
        blockers.append(dict(code='no_bound_weak_methods'))
    if not ordinary:
        blockers.append(dict(code='ordinary_owner_slot_required'))
    if facts['binding_conflicts']:
        blockers.append(dict(code='binding_conflicts', count=len(facts['binding_conflicts'])))
    size = len(owner['classes'])
    needed = dict(constructors=size, active=size, dispatch=size, unresolved_layouts=0)
    if len(selected) != size or not isinstance(coverage, dict) or any(
            type(coverage.get(k)) is not int or coverage[k] != n for k, n in needed.items()):
        blockers.append(dict(code='incomplete_generation', selected=len(selected), total=size))
    if key in auto_discover.RESERVED:
        blockers.append(dict(code='reserved_owner'))
    differences = auto_partial.weak_differences(report)
    if differences:
        try:
            missing = sorted(set(differences) - auto_partial.providers(config.root, image))
            if missing:
                blockers.append(dict(code='missing_weak_providers', count=len(missing), symbols=missing[:3]))
        except auto_owners.ERRORS:
            blockers.append(dict(code='provider_evidence_unavailable'))
    try:
        queue = _queue(config, key)
        if queue is None:
            blockers.append(dict(code='registration_required'))
        elif not blockers:
            _check_queue(queue, image, profile, data, rows, report, ordinary)
    except auto_owners.ERRORS:
        blockers.append(dict(code='owner_checkpoint_mismatch'))
    if not blockers:
        result['status'] = 'eligible'
    return result
