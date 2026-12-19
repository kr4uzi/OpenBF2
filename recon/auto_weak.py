"""Schedule measured weak copies as leads for blocked production consumers.

The queue object only affects ranking. Partial admission still requires a provider
in accepted receipts and a fresh joint comparison.
"""
from collections import defaultdict
import json
import re

from . import auto_owner_issues, auto_owners, auto_partial, auto_plan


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


def _requests(root, consumers):
    """Use a current retained trial or a source trial matching the isolated object."""
    folder = root/'state/owners/blocked'
    if folder.resolve() != folder or not folder.is_dir():
        return
    files = []
    for path in folder.glob('*.json'):
        try:
            if _HASH.fullmatch(path.stem) and not path.is_symlink() and path.is_file():
                stat = path.stat()
                if stat.st_nlink == 1:
                    files.append((stat.st_mtime_ns, path))
        except OSError:
            continue
    seen = set()
    budget = 32 * 1024 * 1024
    for _, path in sorted(files, reverse=True)[:2048]:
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
            if not trial or not trial['exact'] or 'partial' not in trial:
                continue
            if 'retained' not in detail and trial['object_sha256'] != next(iter(owner.rows.values()))['object_sha256']:
                continue
            missing = set(detail['missing_weak']).intersection(trial['weak_differences'])
            seen.add(owner.key)
            yield owner.path, missing
        except (OSError, ValueError, AttributeError, KeyError, TypeError, RecursionError):
            continue


def plan(config, queues, policy, image):
    """Map a potential provider unit to distinct waiting consumer paths."""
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
    waiting = defaultdict(set)
    for path, missing in _requests(config.root, consumers):
        for sid in missing:
            waiting[sid].add(path)
    if not waiting:
        return {}
    # A provider may have been accepted since the rejection was written.
    for sid in auto_partial.accepted(config.root, symbols):
        waiting.pop(sid, None)
    leads = defaultdict(set)
    for owner in owners:
        facts = next(iter(owner.rows.values()))['facts']
        for sid in auto_partial.bound(facts, symbols):
            for path in waiting.get(sid, ()):
                if path != owner.path:
                    leads[owner.key].add(path)
    return {key: sorted(paths) for key, paths in sorted(leads.items())}
