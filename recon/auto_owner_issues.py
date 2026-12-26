"""Shared prerequisites for local unit comparisons. No worker or publication decisions."""
from collections import Counter, defaultdict
from functools import lru_cache
from hashlib import sha256
import re

from match import ELF, Unusable
from . import auto, auto_plan, auto_storage, build, calibration, comparison, headers
from .config import ReconError
from .util import digest


_ERRORS = (OSError, LookupError, AttributeError, TypeError, ValueError, RecursionError, ReconError, Unusable)
_HASH = re.compile(r'[0-9a-f]{64}')
_SUPPORTED = (auto_storage.AXES, auto_storage.SQUADS, auto_storage.ZERO, '_ZSt8__ioinit')


def baseline_failed(path, owner):
    """The new initialization proposals only run after the original source compiled."""
    try:
        detail = auto.read(path)
        return (detail['source'] == owner.path and detail['status'] == 'blocked' and not detail.get('trials')
                and detail['reason'].startswith(owner.key+' compiler exit 1 ') and ': error:' in detail['reason'])
    except _ERRORS:
        return False


def observation(root, path, owner):
    """Only the best recorded trial can describe outstanding work on a rejected file."""
    try:
        if path.stat().st_size > 256*1024:
            return
        detail = auto.read(path)
        if (detail['source'] != owner.path or detail['status'] != 'blocked'
                or detail['reason'] != 'no complete, regression-free owner'
                or detail['total'] != len(owner.rows) or detail['exact'] != owner.exact):
            return
        trials = detail['trials']
        if trials[0]['kind'] != 'source':
            return
        best = trials[0]
        if 'retained' in detail:
            base = detail['retained']
            if not re.fullmatch(r'state/owners/trials/[0-9a-f]{64}/', base):
                return
            record = headers._path(root, base+'trial.json')
            if record.stat().st_size > 256*1024:
                return
            saved = auto.read(record)
            files, best, checkpoint = saved['files'], saved['comparison'], saved['checkpoint']
            if (record.parent.name != digest([checkpoint, files, best]) or owner.path not in files
                    or checkpoint != owner.checkpoint or comparison.source_inputs(record.parent) != files
                    or not any({k: v for k, v in t.items() if k not in ('kind', 'reason', 'parent')} == best
                               for t in trials[1:])):
                return
        if (best['state'] == 'incomplete' and best['regressions'] == [] and _HASH.fullmatch(best['object_sha256'])
                and isinstance(best['tasks'], list) and len(best['tasks']) <= 64):
            return best
    except _ERRORS:
        return


@lru_cache(maxsize=1)
def _index(data):
    image = ELF(data)
    symbols = {}
    for s in image.symtab:
        if s.kind == 1 and s.scope and not s.binding and not s.visibility:
            key = s.scope, s.name
            symbols[key] = None if key in symbols else s
    return image, symbols


def _local(image, symbols, owner, name):
    """Match a single file-local object in the original, never a generic initializer name or offset."""
    kind = 'startup' if name == '_ZSt8__ioinit' else 'data'
    if not re.fullmatch(r'_Z[A-Za-z0-9_]{1,188}', name):
        return
    scope = tuple(map(int, owner.key.split(':')))
    symbol = symbols.get((scope, name))
    if (not symbol or image.file_record(scope[1]).name != owner.path.rsplit('/', 1)[-1]
            or not 0 < symbol.size <= 4096 or image.relocated(symbol.value, symbol.size)):
        return
    section, offset = image.at(symbol.value, symbol.size)
    data = image.section(section)
    if (symbol.section != section or data.flags != 3
            or (data.name, data.kind) not in (('.bss', 8), ('.data', 1))):
        return
    pin = sha256(image.bytes(section, offset, symbol.size)).hexdigest() if data.kind == 1 else None
    return (kind, name, data.name, symbol.size, pin), build.record_key(symbol)


def groups(config, observations, ready, *, installed=None):
    """Rank only independently eligible local trials with a current, named dependency."""
    if not observations:
        return [], {}
    try:
        data = config.original(auto_plan.PROGRAM).read_bytes()
        program = sha256(data).hexdigest()
        image, symbols = _index(data)
    except _ERRORS:
        return [], {}
    groups, spans = {}, defaultdict(list)
    for owner, stamp, trial in observations:
        profile = owner.plan['profile']
        if profile['program'] != auto_plan.PROGRAM or profile['program_sha256'] != program:
            continue
        try:
            record = (installed or {}).get(owner.key, {})
            # Only measured private matches that would add coverage count.
            for item in owner.plan['pilot']+owner.plan['remainder']:
                sid = item['symbol']
                addr, size = item.get('address'), item.get('size')
                if (item['unit'] == owner.key and owner.rows[sid]['state'] == 'exact'
                        and not (sid in record.get('bodies', {}) and sid not in record.get('partial', {}))
                        and type(addr) is int and addr >= 0 and type(size) is int and size > 0):
                    spans[owner.key].append((addr, size))
            tasks = trial['tasks']
            names = Counter(t['name'] for t in tasks)
            entries = [(_local(image, symbols, owner, task['name']), task) for task in tasks
                       if task['state'] == 'missing' and task['kind'] in ('startup', 'data')
                       and names[task['name']] == 1 and isinstance(task.get('evidence'), dict)]
        except _ERRORS:
            continue
        for local, task in entries:
            if not local:
                continue
            dependency, symbol = local
            kind, name, section, size, pin = dependency
            if (task['kind'] != kind or task['evidence'].get('symbol') != symbol
                    or task['evidence'].get('check') != section[1:]):
                continue
            identity = digest([profile, dependency])
            group = groups.setdefault(identity, dict(id=identity, kind=kind, label=name, section=section,
                                                     size=size, data_sha256=pin, members=[]))
            group['members'].append(dict(unit=owner.key, source=owner.path, symbol=symbol,
                                         receipt=stamp, object_sha256=trial['object_sha256']))
    order = {owner.key: n for n, (owner, _) in enumerate(ready)}
    observed = {owner.key for owner, _, _ in observations}
    impact = defaultdict(set)
    for group in groups.values():
        members = group['members']
        members.sort(key=lambda row: row['unit'])
        units = {row['unit'] for row in members}
        group['impact'] = len(units)
        group['blocked_bytes'] = calibration.unique_bytes(span for k in units for span in spans[k])
        group['next'] = 'rebuild the local definition and verify the complete file'
        group['owner'] = None
        if group['label'] not in _SUPPORTED:
            group['next'] = 'identify a checked local declaration'
            continue
        group['owner'] = min(units.intersection(order), key=order.get, default=None)
        # An eligible file with the same original dependency may be worth
        # checking next. This does not count it as blocked or grant a retry.
        if not group['owner'] and len(units) > 1:
            for owner, _ in ready:
                if owner.key in observed:
                    continue
                try:
                    local = _local(image, symbols, owner, group['label'])
                    if (local and digest([owner.plan['profile'], local[0]]) == group['id']
                            and not any('binding '+local[1] in row['facts'] for row in owner.rows.values())):
                        group['owner'] = owner.key
                        break
                except _ERRORS:
                    continue
        if group['owner'] and len(units) > 1:
            impact[group['owner']].update(units)
    weights = {k: (calibration.unique_bytes(span for unit in units for span in spans[unit]), len(units))
               for k, units in impact.items()}
    return sorted(groups.values(), key=lambda g: (-g['blocked_bytes'], -g['impact'], g['id'])), weights


# Reuse older rejections only for this specific change to startup and data
# proposals. Changes to any of the other checked inputs still invalidate them.
_RULES = '4cadcf79a1fd9bfc92f54ca1209816853961c0aa0d87bcfca074104a39338f5c'
_PRIOR = ('0ff3e72eb2df8310ea916734c49a6ed2281836a9b3475d939ec8d59c290a29a1',
          '6248b873acd43647dd10dd27ee437a6091833a58156f2055eb9c7f33213f92a9',
          'a6c4c64d6597098313c1b1afebacd5c4e1b5811f8b6ab097598ffad671ff435a')


def ordinary_rules(policy):
    """Keep measured outcomes when a change affects only previously aborted trials."""
    # This proposal changes only diagnosed weak member bindings. The
    # affected rejection keys get a separate pin in auto_promote._inputs.
    if len(policy) > 2 and policy[2] == 'a69365e373bffb868e80a30ffde4d67aa73af44da3e4e26959280c6fac43c381':
        policy = [*policy[:2], '6caac711430c4a4f8ed613c6480b601968566b04949b9fc9da514504f8f57ee7', *policy[3:]]
    # Skipping edits to borrowed headers changes only proposals which would
    # have failed the write guard. That error never created a rejection.
    # Likewise, a dependency set mismatch previously aborted the trial
    # before it could create a receipt or contribute a production file.
    # Provisional units have no earlier trials. Existing units with a
    # supported member projection carry a separate rule pin in _inputs.
    # Console-only stream alternatives have a separate input pin.
    if policy[0] in ('5c4aa3fcfd3cd56b4451f82de166669b2add961359059a87e886a82d59b593f5',
                     'bbf2d445a2c5cd69597901f8abcc0118975bbd673b85f527892d245150c27b7e',
                     'e16c832181dcd67a986a73d36a4e8ad3e2ddd427a530c5adfe4ca195d7ea6f63',
                     'cc3b2b133896413202d58384f69405a12e719e48b6d86018159da5166e2a086c'):
        return ['271e096c81bb9dcc5a5119b7851fce1a0acef6837687f0356d0143b8286751fd', *policy[1:]]
    if policy[0] == '417b7fa423dc62c13a0a0d11ef775ecc660dc52dd5e4055e06e54dac6b0ac6a5':
        return ['88c3c7c7c9cf6fc7a28eab039d1d0e8dd7b03442669791a7535933f4240595e7', *policy[1:]]
    return policy


def weak_binding(owner, stamp):
    """Reopen only a rejected source trial with a new, applicable member proposal."""
    from . import auto_weak_inline
    try:
        root = owner.view.root
        path = headers._path(root, 'state/owners/blocked/'+stamp+'.json')
        if not path.is_file() or path.stat().st_size > 256*1024:
            return False
        detail = auto.read(path)
        if (detail.get('source') != owner.path or detail.get('status') != 'blocked'
                or not detail.get('missing_weak') or not detail.get('trials')):
            return False
        names = [t['name'] for t in detail['trials'][0]['tasks']
                 if t['kind'] == 'binding' and t['state'] == 'different' and t['reason'] == 'symbol binding differs']
        if not names:
            return False
        sibling = (owner.path[:-4]+'.h').casefold()
        header, = [name for name in owner.state['files'] if name.casefold() == sibling]
        tree = auto_plan.folder(owner.view)/'current'
        inputs = []
        for name in (owner.path, header):
            source = build.tree_path(tree, name)
            if source.resolve() != source or source.stat().st_size > 1024*1024:
                return False
            data = source.read_bytes()
            if sha256(data).hexdigest() != owner.state['files'][name]:
                return False
            inputs.append(data.decode())
        return any(auto_weak_inline.move(*inputs, name) for name in names[:64])
    except _ERRORS:
        return False


def previous(policy, storage):
    if digest([policy[0], policy[2], policy[-1], storage]) == _RULES:
        return [_PRIOR[0], policy[1], _PRIOR[1], *policy[3:-1]], _PRIOR[2]


def collect(policy, queues):
    """Limit the inventory to the same production scope and stable, measured queue rows."""
    from . import auto_advance, auto_owners, auto_promote
    if policy.scope is None or not (policy.config.root/'state/owners/blocked').is_dir():
        return []
    candidates = {}
    for q in queues:
        if q.interrupted or q.replay or not q.state.get('snapshot'):
            continue
        for key, path in q.plan['units'].items():
            if key in policy.mapped or policy.scope.get(key) != path:
                continue
            items = {r['symbol']: r for r in q.plan['pilot']+q.plan['remainder'] if r['unit'] == key}
            if items:
                rows = {symbol: q.rows[symbol] for symbol in items}
                candidates[key] = auto_owners.Owner(q.view, q.state, q.plan, key, items, rows)
    return auto_promote._pool(policy.config, candidates, policy.scope, policy.live, dict(units=policy.mapped | getattr(policy, 'partial', {})),
                              auto_advance.COMPLETION_TRIALS, policy.providers)[2]
