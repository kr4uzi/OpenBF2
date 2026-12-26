"""Reproduce a displaced comparison object without changing a queue or a prior compiler result."""
from hashlib import sha256
from pathlib import Path
import re

from match import ELF, Unusable
from . import auto, auto_data, auto_plan, auto_publish, auto_schedule, build, calibration, comparison
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest, file_hash


def _check(q, image, key, items, expected):
    """Reopen both checkpoints and the real build inputs on either side of the compilation."""
    if not re.fullmatch('[a-f0-9]{64}', q.state['snapshot']):
        raise ReconError('object replay: invalid snapshot')
    tree = q.root/'current'
    names = ('plan.json', 'baseline.json', 'run.json', 'baseline', 'current',
             'checks/'+q.state['snapshot']+'.json', 'current/targets/'+auto_plan.PROGRAM+'/build.json')
    if (q.root != auto_plan.folder(q.view) or any((q.root/n).resolve() != q.root/n for n in names)
            or auto.read(q.root/'run.json') != q.state or auto.read(q.root/'baseline.json') != q.base
            or comparison.source_inputs(q.root/'baseline') != q.plan['files']):
        raise ReconError('object replay: changed queue inputs')
    plan, selected, rows = auto_publish._queue(q.view, q.root, q.state)
    source = plan['units'][key]
    record = plan['description']['units'][key]
    sid = items[0]['symbol']
    deps = expected[sid]['dependencies']
    pin = q.state['files'][source]
    name = '/checkout/'+source
    profile = plan['profile']
    if (plan != q.plan or rows != q.rows or profile != q.policy.profile
            or sha256(image.data).hexdigest() != profile['program_sha256']
            or record['kind'] != 'source' or record['source'] != source or record['name'] != Path(source).name
            or plan['description']['option_sets'][record['option_set']] != profile['spec']
            or profile['identity']['kit'] != profile['spec']['kit']
            or items != [i for i in selected if i['unit'] == key] or record['bodies'].keys() != expected.keys()
            or deps.get(name) != dict(path=name, sha256=pin) or build.dependency_hashes(tree, deps) != deps
            or not re.fullmatch('[a-f0-9]{64}', expected[sid]['object_sha256'])
            or f"unit {key} {profile['program_sha256']}" not in expected[sid]['facts']
            or any(row['source_sha256'] != pin or row['dependencies'] != deps or row['facts'] != expected[sid]['facts']
                   or row['object_sha256'] != expected[sid]['object_sha256'] for row in expected.values())):
        raise ReconError('object replay: changed owner or comparison inputs')


def _available(q, key):
    from . import auto_emission
    return (auto_emission.enabled(q.view, 'repair') and auto_emission._idle(q)
            and not q.settling and not auto_schedule.INTERRUPTED.intersection(q.state)
            and not getattr(getattr(q.policy, 'recompilations', None), 'pending', False)
            and key not in q.plan.get('experiments', {}) and key not in q.policy.mapped
            and q.policy.scope.get(key) == q.plan['units'][key]
            and (key not in q.policy.partial or q.policy.partial[key].get('source') == q.plan['units'][key])
            and (q.policy.owners is None or key in q.policy.owners))


def _pair(folder):
    receipt, obj = folder/'receipt.json', folder/'unit.o'
    if any(p.resolve() != p or not p.is_file() or p.stat().st_nlink != 1 for p in (receipt, obj)):
        return
    row = auto.read(receipt)
    if (isinstance(row, dict) and row.keys() == {'source', 'dependencies', 'sha256'}
            and isinstance(row['dependencies'], dict) and isinstance(row['source'], str)
            and re.fullmatch('[a-f0-9]{64}', row['source'])
            and any(info == dict(path=path, sha256=row['source']) for path, info in row['dependencies'].items())
            and row['sha256'] == file_hash(obj)):
        return row


def _intact(folder):
    """Check only on a miss. Incomplete pairs, malformed receipts and links require inspection."""
    if not folder.exists():
        return True
    for index, variant in enumerate(folder.iterdir()):
        if index >= 512 or variant.is_symlink():
            return False
        # Failed compiler attempts can leave just the diagnostic log.
        if any((variant/name).exists() or (variant/name).is_symlink() for name in ('unit.o', 'receipt.json')):
            if not _pair(variant):
                return False
    return True


def _difference(expected, rows):
    if rows.keys() != expected.keys():
        return 'changed comparison population'
    for sid, before in expected.items():
        after = rows[sid]
        if after['object_sha256'] != before['object_sha256']:
            return 'object digest differs, expected '+before['object_sha256']+', compiled '+after['object_sha256']
        if digest(after) != digest(before):
            changed = sorted(k for k in before.keys() | after.keys()
                             if k not in before or k not in after or before[k] != after[k])
            return 'changed comparison results for '+sid+' ('+(', '.join(changed) or 'representation')+')'


def restore(q, image, key, items, budget):
    """A missing receipt permits one private build per measured input. Return no substitute bytes."""
    if (not budget or not budget.rebuilds or image is None or not re.fullmatch(r'[1-9]\d*:[1-9]\d*', key, re.ASCII)
            or not _available(q, key)):
        return
    expected = {i['symbol']: q.rows[i['symbol']] for i in items}
    first = expected[items[0]['symbol']]
    # Include the complete source snapshot so a new include shadow invalidates a refusal.
    # Attempt counts, scheduler history and the current cache occupant cannot renew it.
    stamp = digest([q.plan['profile'], q.plan['description'], q.state['files'], key, items, expected])
    cache = q.view.root/'cache/comparison'/auto_plan.PROGRAM
    failed = cache/'replay-failures'/(stamp+'.json')
    name = key.replace(':', '-')
    folder = cache/'objects'/name
    target = folder/('replay-'+stamp)
    if failed.resolve() != failed or failed.exists() or target.resolve() != target or target.exists():
        return
    _check(q, image, key, items, expected)
    if not _intact(folder):
        log('Object replay', key, 'inspect damaged or excessive compiler cache entries', flush=True)
        return
    if not _available(q, key):
        return
    budget.rebuilds -= 1
    with calibration.workspace(q.view) as temp:
        private = Path(temp)/'objects'
        try:
            rows = auto_plan.measure(q.view, q.plan, image, q.root/'current', items, assisted=True, cache=private)
        except (comparison.CompileError, Unusable) as error:
            reason = 'could not repeat comparison: '+str(error).split('\n')[0][:192]
        else:
            reason = _difference(expected, rows)
        if not _available(q, key):
            return
        _check(q, image, key, items, expected)
        if failed.resolve() != failed or failed.exists():
            return
        if reason:
            atomic_json(failed, dict(unit=key, inputs=stamp, reason=reason))
            log('Object replay', key, reason, flush=True)
            return
        # The clean builder chose the ordinary cache key and wrote the receipt.
        # Move that pair together under a different key so later header trials cannot replace it.
        staged, = (private/name).iterdir()
        previous = folder/staged.name
        if (_pair(staged) != dict(source=first['source_sha256'], dependencies=first['dependencies'],
                                 sha256=first['object_sha256'])
                or ELF.read(staged/'unit.o').kind != 1
                or (previous/'receipt.json').exists()
                and (_pair(previous) or {}).get('source') != first['source_sha256']):
            raise ReconError('object replay: damaged compiler cache for '+key)
        if not _available(q, key) or target.resolve() != target or target.exists():
            return
        folder.mkdir(parents=True, exist_ok=True)
        staged.rename(target)
    log('Reproduced comparison object', key, first['object_sha256'], flush=True)
    return auto_data._cached(q.view.root, key, first)


def backfill(queues, image, inventory):
    """Use only spare rebuilds for missing objects already seen by the scheduling inventory."""
    missing = set(inventory.get('predecessors', {}).get('missing_objects', ()))
    if not missing or any(q.interrupted or q.replay for q in queues):
        return
    from . import auto_emission
    for q in queues:
        budget = getattr(q.policy, 'emission_budget', None)
        if not budget or not budget.rebuilds:
            return
        for key in sorted(missing.intersection(q.plan['units'])):
            if _available(q, key):
                items = [i for i in q.plan['pilot']+q.plan['remainder'] if i['unit'] == key]
                auto_emission._object(q, image, key, items, budget)
