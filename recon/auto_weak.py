"""Schedule measured weak copies as leads for blocked production consumers.

The queue object only affects ranking. Partial admission still requires a provider
in accepted receipts and a fresh joint comparison.
"""
from collections import Counter, defaultdict
from hashlib import sha256
import json
from math import fsum
import re

from . import auto_owner_issues, auto_owners, auto_partial, auto_plan, calibration
from .config import ReconError


_HASH = re.compile(r'[a-f0-9]{64}')


def _measured(queues, policy, symbols):
    """Only use a single consistent measured object for each eligible unit."""
    for queue in queues:
        if queue.interrupted or queue.replay or queue.plan['profile'] != policy.profile:
            continue
        grouped = defaultdict(dict)
        for item in queue.plan['pilot']+queue.plan['remainder']:
            grouped[item['unit']][item['symbol']] = item
        for key, items in grouped.items():
            path = queue.plan['units'][key]
            if (policy.scope.get(key) != path or key in policy.mapped or key in queue.plan.get('experiments', {})
                    or policy.owners is not None and key not in policy.owners):
                continue
            rows = {sid: queue.rows[sid] for sid in items}
            first = next(iter(rows.values()))
            if (not _HASH.fullmatch(first.get('object_sha256') or '')
                    or not _HASH.fullmatch(first.get('source_sha256') or '')
                    or first['source_sha256'] != queue.state.get('files', {}).get(path)
                    or f'unit {key} {symbols.program}' not in first.get('facts', ())
                    or any(any(row.get(k) != first[k] for k in ('object_sha256', 'source_sha256', 'facts'))
                           for row in rows.values())):
                continue
            yield auto_owners.Owner(queue.view, queue.state, queue.plan, key, items, rows)


def _records(folder, consumers, policy):
    """Prefer current input stamps over scanning unrelated and superseded failures."""
    if hasattr(policy, 'live') and all('description' in o.plan for o in consumers.values()):
        from . import auto_advance, auto_promote, auto_storage
        rules, storage, _ = auto_promote._rules()
        for owner in consumers.values():
            try:
                _, _, stamp = auto_promote._inputs(owner, policy.live, auto_advance.COMPLETION_TRIALS,
                                                    rules, storage, auto_storage.parked(owner))
                yield folder/(stamp+'.json'), owner.path
            except (OSError, ValueError, AttributeError, KeyError, TypeError, RecursionError, ReconError):
                continue
    else:
        for path in folder.glob('*.json'):
            yield path, None


def _family_demand(detail, best, missing, accepted):
    """Prefer a smaller provider set demonstrated by one whole family comparison.

    The retained object ranks all unit checks, including startup and data.
    A different trial may preserve the same ordinary slots with fewer weak
    differences. Only narrow scheduling leads, never combine trial results.
    """
    if (len(missing) < 2 or not isinstance(best.get('new_matches'), dict)
            or missing != set(best['weak_differences']) - accepted):
        return missing
    for trial in detail['trials'][1:]:
        stamp = trial.get('object_sha256')
        if (trial.get('kind') != 'inline-family' or trial.get('state') != 'incomplete'
                or trial.get('regressions') != [] or trial.get('exact') != best['exact']
                or trial.get('partial') != best['partial']
                or trial.get('new_matches') != best['new_matches']
                or not isinstance(stamp, str) or not _HASH.fullmatch(stamp) or stamp == best['object_sha256']
                or not isinstance(trial.get('weak_differences'), list)):
            continue
        needed = set(trial['weak_differences']) - accepted
        if needed and needed < missing:
            return needed
    return missing


def _requests(root, consumers, policy, accepted, known):
    """Use a current retained trial or a source trial matching the isolated object."""
    folder = root/'state/owners/blocked'
    if folder.resolve() != folder or not folder.is_dir():
        return
    files = []
    for path, expected in _records(folder, consumers, policy):
        try:
            if _HASH.fullmatch(path.stem) and not path.is_symlink() and path.is_file():
                stat = path.stat()
                if stat.st_nlink == 1:
                    files.append((stat.st_mtime_ns, path, expected))
        except OSError:
            continue
    seen = set()
    budget = 32 * 1024 * 1024
    for _, path, expected in sorted(files, reverse=True)[:2048]:
        try:
            size = path.stat().st_size
            if size > min(budget, 256*1024):
                continue
            budget -= size
            with path.open('rb') as stream:
                data = stream.read(size+1)
            if len(data) != size:
                continue
            detail = json.loads(data)
            owner = consumers.get(detail['source'])
            if (not owner or owner.key in seen or not isinstance(detail.get('missing_weak'), list)
                    or detail['reason'] != 'no complete, regression-free owner'):
                continue
            trial = auto_owner_issues.observation(root, path, owner)
            if (not trial or not trial['exact'] or not isinstance(trial.get('partial'), dict)
                    or expected and expected != owner.path):
                continue
            # A reconciled production build can legitimately have different headers.
            # Only trust it with both the current cache key and all production pins.
            pinned = False
            if expected:
                from . import auto_promote
                desc = dict(units=policy.mapped | getattr(policy, 'partial', {}))
                if not auto_promote._unchanged(path, desc, root, policy.live, lambda _: accepted):
                    continue
                pinned = (set(detail.get('build_mappings', {})) == {owner.key, auto_promote.RUNTIME}
                          and 'observed_inputs' in detail and 'weak_providers' in detail)
            if (not pinned and 'retained' not in detail
                    and trial['object_sha256'] != next(iter(owner.rows.values()))['object_sha256']):
                continue
            if not isinstance(trial.get('weak_differences'), list):
                continue
            missing = set(detail['missing_weak']).intersection(trial['weak_differences'])
            seen.add(owner.key)
            if missing and missing <= known:
                if pinned:
                    policy.weak_origins[owner.path] = path, sha256(data).digest()
                    missing = _family_demand(detail, trial, missing, accepted)
                yield owner.path, missing, trial['partial']
        except (OSError, ValueError, AttributeError, KeyError, TypeError, RecursionError):
            continue


def _bytes(owner, partial, covered):
    """Count only measured, uncovered ordinary slots preserved by this trial."""
    spans = []
    for sid, item in owner.items.items():
        start, size = item.get('address'), item.get('size')
        if (owner.rows[sid]['state'] == 'exact' and sid not in partial and sid not in covered
                and type(start) is int and start >= 0 and type(size) is int and size > 0):
            spans.append((start, size))
    return calibration.unique_bytes(spans)


def _bound_bytes(image, consumers, requests, accepted, covered):
    """Estimate additional uncovered weak code, splitting shared copies between claimants."""
    offered = {}
    for path, missing, partial in requests:
        owner = consumers[path]
        if not (missing - accepted and _bytes(owner, partial, covered)):
            continue
        facts = Counter(next(iter(owner.rows.values()))['facts'])
        offered[path] = {sid for fact in facts if fact.startswith('binding ')
                         and (sid := fact[8:]) not in missing and sid not in owner.items
                         and sid not in accepted and sid not in covered and sid not in partial
                         and facts[fact] == 1
                         and facts['checks function '+sid] + facts['header_copies function '+sid] == 1}
    demand = Counter(sid for group in offered.values() for sid in group)
    if not demand:
        return {}
    # A name alone cannot establish a byte range. Reject ambiguous aliases,
    # nested extents and symbols outside the original executable section.
    functions = sorted((s for s in image.symtab if s.kind == 2 and s.size and 0 < s.section < len(image.sections)),
                       key=lambda s: s.value)
    size = {}
    end = 0
    for n, symbol in enumerate(functions):
        start = symbol.value
        previous, end = end, max(end, start+symbol.size)
        sid = f'{symbol.table}:{symbol.index}'
        if (sid not in demand or symbol.binding != 2 or symbol.visibility or not symbol.name
                or previous > start or n+1 < len(functions) and functions[n+1].value < end
                or len(image.functions.get(symbol.name, ())) != 1):
            continue
        section = image.section(symbol.section)
        if (section.name == '.text' and section.kind == 1 and section.flags & 6 == 6
                and section.address <= start < end <= section.address+section.size):
            size[sid] = symbol.size/demand[sid]
    return {path: fsum(size.get(sid, 0) for sid in ids) for path, ids in offered.items()}


def plan(config, queues, policy, image):
    """Map potential providers to waiting files. Scores are advisory and last one pass."""
    config.weak_groups = []
    if policy is None:
        return {}
    policy.weak_yields = {}
    policy.weak_bound_bytes = {}
    policy.weak_tasks = []
    policy.weak_origins = {}
    policy.weak_members = {}
    policy.weak_snapshots = {}
    if (getattr(policy, 'scope', None) is None or policy.profile.get('program') != auto_plan.PROGRAM
            or image is None):
        return {}
    symbols = auto_partial.WeakSymbols(image)
    if symbols.program != policy.profile['program_sha256']:
        return {}
    if isinstance(queues, dict):
        queues = queues.values()
    owners = list(_measured(queues, policy, symbols))
    consumers = {o.path: o for o in owners if o.exact}
    if not consumers:
        return {}
    accepted = auto_partial.accepted(config.root, symbols)
    known = symbols.functions | {sid for sid, *_ in symbols.objects.values()}
    requests = list(_requests(config.root, consumers, policy, accepted, known))
    from . import auto_weak_window
    auto_weak_window.prepare(config, policy, consumers, accepted, requests)
    if not requests:
        return {}
    covered = getattr(policy, 'covered', {})
    additional = _bound_bytes(image, consumers, requests, accepted, covered)
    waiting = defaultdict(set)
    shares = {}
    for path, missing, partial in requests:
        owner = consumers[path]
        outstanding = missing - accepted
        size = _bytes(owner, partial, covered) + additional.get(path, 0)
        if additional.get(path):
            policy.weak_bound_bytes[owner.key] = additional[path]
        # One consumer's available bytes are divided over distinct outstanding
        # symbols. A provider with multiple copies of a symbol gets one share.
        shares[path] = size / max(1, len(outstanding))
        if shares[path] and outstanding:
            policy.weak_yields[owner.key] = shares[path]
        for sid in outstanding:
            waiting[sid].add(path)
    leads = {}
    suppliers = defaultdict(set)
    offers = defaultdict(set)
    measured = {}
    for owner in owners:
        facts = next(iter(owner.rows.values()))['facts']
        offered = set(auto_partial.bound(facts, symbols)).intersection(waiting)
        demand = [path for sid in offered for path in waiting[sid] if path != owner.path]
        for sid in offered:
            if any(path != owner.path for path in waiting[sid]):
                offers[sid].add(owner.key)
        if owner.exact and demand:
            measured[owner.key] = next(iter(owner.rows.values()))['object_sha256']
            for sid in offered:
                suppliers[sid].add(owner.key)
        if demand:
            leads[owner.key] = sorted(set(demand))
            score = fsum(shares[path] for path in demand)
            if score:
                policy.weak_yields[owner.key] = policy.weak_yields.get(owner.key, 0) + score
    for path, missing, _ in requests:
        outstanding = missing - accepted
        if not shares[path] or not 1 < len(outstanding) <= 64:
            continue
        required = {sid: suppliers[sid] - {consumers[path].key} for sid in outstanding}
        if all(required.values()):
            config.weak_groups.append((shares[path]*len(required), path, required, measured))
    from . import auto_weak_tasks
    auto_weak_tasks.route(policy, image, consumers, owners, waiting, shares, offers, leads)
    auto_weak_window.routed(config, policy)
    return dict(sorted(leads.items()))


def _compatible(owners):
    """Reject inconsistent inputs and possible include shadowing before joint replay."""
    paths, names = {}, {}
    for owner in owners:
        if not owner.exact:
            return False
        for entry in owner.dependencies.values():
            if entry == 'kit' or not entry['path'].startswith('/checkout/'):
                continue
            path, stamp = entry['path'], entry['sha256']
            base = path.rsplit('/', 1)[-1].casefold()
            if names.setdefault(base, path) != path or paths.setdefault(path, stamp) != stamp:
                return False
    return True


def _cover(required, ready, measured, width):
    """Find a short complete provider set. Never admit a waiting or changed owner."""
    available = {key: obj for key, obj in ready.items() if key in measured and
                 all(r.get('object_sha256') == measured[key] for r in obj.rows.values())}
    options = {sid: candidates & available.keys() for sid, candidates in required.items()}
    if not all(options.values()):
        return ()
    rank = {key: n for n, key in enumerate(available)}
    tried = set()
    best = ()

    def extend(group, missing):
        nonlocal best
        if not missing:
            if not best or len(group) < len(best):
                best = group
            return
        if len(group) >= width or best and len(group)+1 >= len(best):
            return
        scarce = min(missing, key=lambda sid: (len(options[sid]), sid))
        for key in sorted(options[scarce], key=lambda k: (-sum(k in options[s] for s in missing), rank[k])):
            if len(tried) >= 128:
                return
            selected = (*group, key)
            frozen = frozenset(selected)
            if frozen in tried:
                continue
            tried.add(frozen)
            if _compatible(available[k] for k in selected):
                extend(selected, {s for s in missing if key not in options[s]})

    extend((), set(required))
    return best


def together(config, ready, units):
    """Schedule related providers in one normal production trial and joint build.

    A consumer cannot use its suppliers until their accepted receipts exist.
    Grouping only reorders eligible work. Every file retains its own gates.
    """
    groups = getattr(config, 'weak_groups', ())
    if not groups or units < 2:
        return ready
    available = {o.key: o for o, _ in ready}
    for _, _, required, measured in sorted(groups, key=lambda g: (-g[0], g[1]))[:32]:
        group = _cover(required, available, measured, min(units, 4))
        if group:
            order = {key: i for i, key in enumerate(group)}
            return sorted(ready, key=lambda item: order.get(item[0].key, len(order)))
    return ready
