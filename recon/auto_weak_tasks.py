"""Private weak-symbol work from current failed production comparisons.

An original emission site is a place to try a repair, never proof that
its source owns a definition. Only an accepted joint build supplies one.
"""
from collections import Counter, defaultdict
from pathlib import PurePosixPath

from match import Unusable
from match.layout import derive


def sites(image, scope, wanted, *, outside=None):
    """Use only distinct ordinary text extents with unambiguous original file evidence."""
    if not wanted or image.kind != 2:
        return {}
    try:
        layout, records, _ = derive(image)
    except Unusable:
        return {}
    names = Counter(r['file'] for r in records)
    paths = Counter(scope.values())
    result = {}
    end = 0
    for i, row in enumerate(layout):
        addr, size = row['address'], row['size']
        before = end
        end = max(end, addr + size)
        sid = f"{row['symbol_table']}:{row['symbol_index']}"
        if (sid not in wanted or not size or before > addr or row['binding'] != 'weak'
                or row['section'] != '.text' or row['unit_basis'] not in ('anchored', 'bounded')
                or row['unit_candidates'] or not row['emitted_index'] or names[row['emitted_in']] != 1
                or i+1 < len(layout) and layout[i+1]['address'] < end):
            continue
        key = f"{row['symbol_table']}:{row['emitted_index']}"
        path = scope.get(key)
        if (not row['name'] or not row['emitted_in'] or not row['emitted_in'].endswith('.cpp')
                or path is not None and (paths[path] != 1 or PurePosixPath(path).name != row['emitted_in'])):
            continue
        defs = image.functions.get(row['name'], ())
        if len(defs) != 1:
            continue
        symbol, = defs
        section = image.section(symbol.section)
        if (symbol.visibility or symbol.binding != 2 or symbol.kind != 2
                or (symbol.table, symbol.index) != (row['symbol_table'], row['symbol_index'])
                or section.kind != 1 or section.flags & 6 != 6
                or not section.address <= addr < end <= section.address + section.size):
            continue
        if path is not None:
            result[sid] = key, row['name']
        elif outside is not None:
            outside[sid] = key, row['name']
    return result


def _cycle(edges, source, target):
    """Never use a circular chain of tentative providers to promote work."""
    stack, seen = [target], set()
    while stack:
        key = stack.pop()
        if key == source:
            return True
        if key not in seen:
            seen.add(key)
            stack.extend(edges.get(key, ()))
    return False


def route(policy, image, consumers, owners, waiting, shares, offered, leads):
    """Add missing emission leads to normal scheduling only inside the eligible pool."""
    measured = {o.key: o for o in owners}
    drafts = getattr(policy, 'weak_drafts', {})
    eligible = (measured.keys() | drafts).difference(policy.mapped, getattr(policy, 'partial', {}))
    if policy.owners is not None:
        eligible.intersection_update(policy.owners)
    needed = {sid for sid, paths in waiting.items() if any(
        shares[path] and not offered.get(sid, set()) - {consumers[path].key} for path in paths)}
    outside = {}
    sites_by_id = sites(image, drafts | policy.scope, needed, outside=outside)
    # A differently grouped reference file can contain definitions originally
    # emitted elsewhere. It is only a lookup lead until the compiler and
    # joint production comparison accept it. Never fabricate a file record.
    lookup = outside.copy()
    if policy.owners is None:
        lookup.update((sid, site) for sid, site in sites_by_id.items() if site[0] not in eligible)
    local = defaultdict(dict)
    for sid, (_, name) in lookup.items():
        if not name.startswith(('_ZN4dice3hfe', '_ZNK4dice3hfe')):
            continue
        for path in waiting[sid]:
            owner = consumers[path]
            if not shares[path] or owner.key not in eligible or offered.get(sid, set()) - {owner.key}:
                continue
            # A registered emitter can be unavailable for private repairs.
            # Only redirect an already matched body lacking its weak binding.
            if sid in sites_by_id:
                facts = next(iter(owner.rows.values()))['facts']
                if (facts.count('checks function '+sid) != 1 or 'header_copies function '+sid in facts
                        or 'binding '+sid in facts):
                    continue
            local[path][sid] = name
    from . import auto_providers
    found = {path: auto_providers.local(image, consumers[path], names) for path, names in local.items()}
    edges = defaultdict(set)
    for k, paths in leads.items():
        for path in paths:
            edges[consumers[path].key].add(k)
    for sid, paths in sorted(waiting.items()):
        for path in sorted(paths):
            owner = consumers[path]
            if not shares[path]:
                continue
            providers = sorted(offered.get(sid, set()) - {owner.key})
            task = dict(symbol=sid, consumer=owner.key, snapshot=owner.state.get('snapshot'),
                        share=shares[path], measured=providers, action='locate provider', status='waiting')
            policy.weak_tasks.append(task)
            if providers:
                task.update(action='check measured provider', status='measured')
                continue
            if sid in found.get(path, {}):
                target, name = owner.key, found[path][sid]
                task.update(origin='measured consumer', original_emitter=lookup[sid][0])
            elif sid in sites_by_id:
                target, name = sites_by_id[sid]
            else:
                if sid in outside:
                    task.update(original_emitter=outside[sid][0],
                                reason='original emitter outside pool and no eligible consumer definition')
                continue
            task['emitter'] = target
            if target not in eligible:
                task['action'] = 'emitter unavailable'
                continue
            if target == owner.key:
                task['action'] = 'check local binding'
            elif _cycle(edges, owner.key, target):
                task['action'] = 'resolve cycle'
                continue
            else:
                edges[owner.key].add(target)
                task['action'] = 'check emitter' if target in measured else 'admit emitter'
                leads[target] = sorted(set(leads.get(target, ())) | {path})
                policy.weak_yields[target] = policy.weak_yields.get(target, 0) + shares[path]
            task['status'] = 'pending'
            if target in measured:
                task['emitter_snapshot'] = measured[target].state.get('snapshot')
                if len(getattr(measured[target], 'plan', {}).get('units', {})) > 1:
                    task.update(status='waiting', reason='requires a single-file emitter queue')
                policy.weak_members.setdefault(target, {})[sid] = name
                policy.weak_snapshots[target] = measured[target].state.get('snapshot')


def current(queue):
    """Report only on jobs attached to the exact emitter being compared."""
    key = getattr(queue.view, 'pool_unit', None)
    if not key or not queue.state.get('snapshot'):
        return []
    return [task for task in getattr(queue.policy, 'weak_tasks', ())
            if task.get('emitter') == key and task.get('emitter_snapshot') == queue.state['snapshot']
            and task['action'] in ('check local binding', 'check emitter')]


def outcome(tasks, status, reason, *, members=None, attempt=None):
    """Diagnostic evidence only. A successful local job still needs a production replay."""
    for task in tasks:
        if members is not None and task['symbol'] not in members:
            continue
        task.update(status=status, reason=reason)
        if attempt:
            task['attempt'] = attempt
        else:
            task.pop('attempt', None)


def prioritize(policy, order, measured):
    """Reorder only admission slots, preserving every measured and recovery position."""
    selected = {t['emitter'] for t in getattr(policy, 'weak_tasks', ()) if t['action'] == 'admit emitter'}
    if selected:
        fresh = iter(sorted((k for k in order if k not in measured), key=lambda k:
                            (k not in selected, -policy.weak_yields.get(k, 0))))
        order[:] = [k if k in measured else next(fresh) for k in order]


def repair_order(eligible):
    """Prioritize repairs that can clear the last outstanding bindings of one consumer."""
    queues = dict(eligible)
    if not queues:
        return []
    policy = next(iter(queues.values())).policy
    needed = defaultdict(set)
    repairs = defaultdict(set)
    shares = {}
    snapshots = getattr(policy, 'weak_snapshots', {})
    members = getattr(policy, 'weak_members', {})
    for task in getattr(policy, 'weak_tasks', ()):
        key, sid = task['consumer'], task['symbol']
        q = queues.get(key)
        if q is None or q.state['snapshot'] != task['snapshot']:
            continue
        needed[key].add(sid)
        target = task.get('emitter')
        if (task['action'] in ('check local binding', 'check emitter') and target in queues
                and queues[target].state['snapshot'] == snapshots.get(target) and sid in members.get(target, {})):
            repairs[target, key].add(sid)
            shares[key] = task['share']
    # Offer one slot per emitter. A shared definition can serve several
    # consumers, but each waiting symbol can contribute its byte share only
    # once per consumer. Compete within pairs of similarly sized jobs so
    # that a two-member repair can outrank a cheaper, low-yield singleton.
    costs = {}
    returns = defaultdict(float)
    close = defaultdict(set)
    for (target, key), possible in repairs.items():
        remaining = sum(row['state'] != 'exact' for row in queues[key].rows.values())
        work = remaining + len(needed[key])
        gaps = len(needed[key] - possible)
        if not gaps and not remaining and work <= 4:
            close[target].add(key)
        costs[target] = min(costs.get(target, (float('inf'),)), (gaps, (work - 1)//2, work))
        returns[target] += shares[key] * len(possible) / work

    def priority(pair):
        key = pair[0]
        if key not in costs:
            return (1,)
        gaps, band, work = costs[key]
        # A small shared repair can finish several measured consumers.
        # Let it compete directly on yield with one- and two-member jobs.
        if len(close[key]) > 1:
            band = 0
        return 0, gaps, band, -returns[key], work

    return sorted(queues.items(), key=priority)
