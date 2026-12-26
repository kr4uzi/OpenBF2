"""Read-only body provenance. This report never establishes a match or authorizes a change."""
from collections import defaultdict
from hashlib import sha256
import json
import re

from . import (auto_headers, auto_plan, auto_published, auto_repair, auto_serialization, auto_slots,
               comparison, headers, stream_tree)
from .config import ReconError
from .util import digest


_ERRORS = (OSError, ValueError, LookupError, TypeError, AttributeError, RuntimeError, ReconError)
_HASH = re.compile('[0-9a-f]{64}')
_ID = re.compile(r'[1-9][0-9]*:[1-9][0-9]*')
_METHODS = ('reference', 'mechanical', 'repair', 'decompiler', 'worker')


def _read(root, name):
    return headers._path(root, name).read_bytes()


def _json(root, name):
    return json.loads(_read(root, name))


def _body(data, symbol):
    slot = 'slot_'+symbol.replace(':', '_')
    start, stop = (('/* '+tag+':'+slot+' */').encode() for tag in ('recon', 'end'))
    comments = {m[0].encode() for m in comparison.MASK.finditer(data.decode()) if m[0].startswith('/*')}
    if (data.count(start) != 1 or data.count(stop) != 1 or not {start, stop} <= comments
            or data.index(start) >= data.index(stop)):
        raise ValueError('missing or ambiguous body')
    return comparison.body_bytes(data.partition(start)[2].partition(stop)[0])


def _hash(body):
    return sha256(body).hexdigest()


def _clean(body):
    # Mirror Owner.clean's publication cleanup inside a single body. Do not
    # equate arbitrary token streams, rearrangements or similar disassemblies.
    plain = re.sub(r'\{\n\n', '{\n', auto_headers._clean(body))
    plain = re.sub(r'\n\n(?=[ \t]*\})', '\n', plain)
    return comparison.body_bytes(plain.encode())


def current_mapped(config, profile):
    """Only bodies covered by current production receipts, excluding unresolved slots."""
    try:
        root = config.root
        mapping = 'targets/'+auto_plan.PROGRAM+'/build.json'
        data = _read(root, mapping)
        units = json.loads(data)['units']
        sources = {u: _read(root, entry['source']) for u, entry in units.items()
                   if entry.get('bodies') and entry['source'].startswith('src/')}
        covered = auto_published.covered(config, profile)
        if not covered or data != _read(root, mapping) or any(
                src != _read(root, units[u]['source']) for u, src in sources.items()):
            return []
        rows = []
        for symbol, unit in sorted(covered.items()):
            if units[unit]['bodies'][symbol] != 'slot_'+symbol.replace(':', '_'):
                return []
            rows.append(dict(unit=unit, symbol=symbol, body_sha256=_hash(_body(sources[unit], symbol))))
        return rows
    except _ERRORS:
        return []


def _receipts(root, wanted):
    """Bind the owner input checkpoint to the installed output, including old publications."""
    records = defaultdict(list)
    folder = root/'results/headers'
    try:
        if not wanted or folder.resolve() != folder:
            return records
        paths = list(folder.glob('owners-*.json'))
    except _ERRORS:
        return records
    for path in paths:
        try:
            receipt = _json(root, 'results/headers/'+path.name)
            if receipt['applied'] is not True or path.name != 'owners-'+digest(dict(receipt, applied=False))+'.json':
                continue
            for row in receipt['units']:
                unit = row['unit']
                if unit not in wanted or unit not in receipt['owners']:
                    continue
                checkpoint = receipt['owners'][unit]
                name = row['source']
                pin = receipt['outputs'].get(name)
                if (_HASH.fullmatch(pin) and row['program'] == auto_plan.PROGRAM
                        and row['program_sha256'] == auto_serialization.PROGRAM_SHA
                        and row['after']['source_sha256'] == pin and row['after']['state'] == 'exact'):
                    records[unit, checkpoint['plan']].append((checkpoint, name, pin, row.get('exact_symbols')))
        except _ERRORS:
            continue
    return records


def _snapshot(root, folder, plan_id, pin):
    if not _HASH.fullmatch(pin):
        raise ValueError('invalid checkpoint')
    check = _json(root, folder+'/checks/'+pin+'.json')
    if digest(check) != pin or check['plan'] != plan_id:
        raise ValueError('changed checkpoint')
    return check['results']


def _candidate(config, profile, unit, symbol, record):
    """A retained, measured submission, independently of any prompt hints or seed text."""
    if record.get('status') != 'exact' or record.get('symbol') != symbol:
        return
    best = record['best']
    if best['state'] != 'exact':
        return

    def same(evidence):
        return all(evidence.get(k) == best[k] for k in ('context', 'candidate', 'report', 'state'))

    kind = record['retained']
    if kind == 'reference':
        ref = record['reference']
        if not same(ref['evidence']):
            return
        if ref.get('observation') and ref.get('rule'):
            kind = 'decompiler'
        elif not (ref.get('commit') and ref.get('sha256')):
            return
    elif kind != 'worker' or not any(same(e) for r in record['runs'] for e in r.get('evidence', ())):
        return
    context, candidate = best['context'], best['candidate']
    if not _HASH.fullmatch(context) or not _HASH.fullmatch(candidate):
        return
    base = 'state/comparisons/'+context+'/'
    for name in ('baseline.json', candidate+'/body',
                 candidate+('/comparison.json' if kind == 'worker' else '/reference.json')):
        headers._path(config.root, base+name)
    body, _ = auto_repair.saved(config, profile, dict(unit=unit, symbol=symbol), best,
                                reference=kind != 'worker')
    return kind, comparison.body_bytes(body)


def _transformed(root, plan, unit, data):
    """Distinguish rewritten stream bodies from the earlier reconstruction used for the pilot."""
    relative = plan['units'][unit].removeprefix('src/')
    if plan['version'] != 1 or relative != stream_tree.CPP:
        return set()
    original = _read(root, 'cache/calibration-inputs/stream-profile/'+relative)
    if _hash(original) != stream_tree.PINS[relative]:
        raise ValueError('changed stream input')
    prototypes = {r['symbol']: r['prototype'] for r in plan['pilot']+plan['remainder'] if r['unit'] == unit}
    marked, slots, _ = auto_slots.map_slots(original.decode(), prototypes)
    if slots != plan['description']['units'][unit]['bodies']:
        raise ValueError('different stream slots')
    return {s for s in slots if _clean(_body(marked.encode(), s)) != _clean(_body(data, s))}


def _queue(config, folder, wanted, owners, index):
    root = config.root
    plan = _json(root, folder+'/plan.json')
    profile = plan['profile']
    if profile['program'] != auto_plan.PROGRAM or profile['program_sha256'] != auto_serialization.PROGRAM_SHA:
        return
    keys = wanted.keys() & plan['units'].keys()
    if not keys:
        return
    plan_id = digest(plan)
    base = _json(root, folder+'/baseline.json')
    if base['plan'] != plan_id:
        return
    try:
        run = _json(root, folder+'/run.json')
        if run['baseline'] != digest(base):
            run = {}
    except _ERRORS:
        run = {}
    for unit in sorted(keys):
        try:
            name = plan['units'][unit]
            entry = plan['description']['units'][unit]
            if entry['source'] != name or not name.startswith('src/'):
                continue
            data = _read(root, folder+'/baseline/'+name)
            source_pin = _hash(data)
            if plan['files'][name] != source_pin:
                continue
        except _ERRORS:
            continue
        # The continuation inherited the pilot's *current* worker bodies.
        # Only the independently added units have a new reference baseline.
        initial = (plan['version'] == 1 or plan['version'] == 2 and unit in plan['receipts']
                   or plan['version'] == 3 and _HASH.fullmatch(plan.get('reference', '')))
        try:
            changed = _transformed(root, plan, unit, data)
        except _ERRORS:
            initial, changed = False, set()
        symbols = {s for s in wanted[unit] if entry['bodies'].get(s) == 'slot_'+s.replace(':', '_')}
        for symbol in symbols:
            try:
                row = base['results'][symbol]
                if initial and row['state'] == 'exact' and row['source_sha256'] == source_pin:
                    body = _body(data, symbol)
                    kind = 'mechanical' if symbol in changed else 'reference'
                    index[unit, symbol, _hash(body)][kind].add('exact-baseline')
                    clean = _clean(body)
                    if clean != body:
                        index[unit, symbol, _hash(clean)][kind].add('published-baseline')
            except _ERRORS:
                pass
            try:
                retained = _candidate(config, profile, unit, symbol, run['finished'][symbol])
                if retained:
                    kind, body = retained
                    index[unit, symbol, _hash(body)][kind].add('retained-candidate')
                    clean = _clean(body)
                    if clean != body:
                        index[unit, symbol, _hash(clean)][kind].add('published-candidate')
            except _ERRORS:
                pass

        def source_at(pin):
            if pin == source_pin:
                return data
            if not _HASH.fullmatch(pin):
                raise ValueError('invalid source pin')
            path = ('current/'+name if run.get('files', {}).get(name) == pin else 'type-stage/'+pin)
            value = _read(root, folder+'/'+path)
            if _hash(value) != pin:
                raise ValueError('changed source')
            return value

        for trial in run.get('type_trials', {}).values():
            try:
                if trial['status'] != 'accepted' or unit not in trial['owners'] or trial.get('state') != 'exact':
                    continue
                after = _snapshot(root, folder, plan_id, trial['snapshot'])
                before = (_snapshot(root, folder, plan_id, trial['before_snapshot'])
                          if 'before_snapshot' in trial else base['results'])
                for symbol in symbols:
                    if after[symbol]['state'] == 'exact' and before[symbol]['state'] != 'exact':
                        body = _body(source_at(after[symbol]['source_sha256']), symbol)
                        index[unit, symbol, _hash(_clean(body))]['repair'].add('accepted-repair')
            except _ERRORS:
                continue

        for checkpoint, path, pin, exact in owners.get((unit, plan_id), ()):
            try:
                if path != name:
                    continue
                rows = _snapshot(root, folder, plan_id, checkpoint['snapshot'])
                if digest({s: rows[s] for s in entry['bodies']}) != checkpoint['results']:
                    continue
                installed = _read(root, name)
                if _hash(installed) != pin:
                    installed = _read(root, 'state/owners/preimages/'+pin)
                if _hash(installed) != pin:
                    continue
                for symbol in symbols:
                    if rows[symbol]['state'] == 'exact' or exact is not None and symbol not in exact:
                        continue
                    # The verified owner changed this body during local completion,
                    # or the same body first passed with the production dependencies.
                    prior = source_at(rows[symbol]['source_sha256'])
                    body = _body(installed, symbol)
                    method = 'repair' if body == _clean(_body(prior, symbol)) else 'mechanical'
                    index[unit, symbol, _hash(body)][method].add('owner-completion')
            except _ERRORS:
                continue


def classify(config, production, workers):
    """Join verified output to method evidence on the complete owner, symbol and body key."""
    production = list(production)
    wanted = defaultdict(set)
    index = defaultdict(lambda: defaultdict(set))
    claims = defaultdict(set)
    for row in production:
        if (_ID.fullmatch(row['unit'] or '') and _ID.fullmatch(row['symbol'] or '')
                and _HASH.fullmatch(row.get('body_sha256') or '')):
            wanted[row['unit']].add(row['symbol'])
    # Some earlier publications predate the current queue plans. Require the
    # pair of generated bodies, not just a matching owner or one familiar method.
    keys = {(r['unit'], r['symbol'], r.get('body_sha256')) for r in production}
    for path, pair in auto_serialization.PAIRS.items():
        generated = [(f'33:{pair.owner}', f'33:{sid}', _hash(body.encode()))
                     for (sid, _), body in zip((pair.reader, pair.writer), auto_serialization._bodies(path))]
        if keys.issuperset(generated):
            for key in generated:
                index[key]['mechanical'].add('generated-pair')
    for row in workers:
        unit, symbol, method = row.get('unit'), row.get('symbol'), row.get('method')
        if (method not in _METHODS or symbol not in wanted.get(unit, ())
                or row.get('status', 'exact') != 'exact'
                or row.get('program_sha256', auto_serialization.PROGRAM_SHA) != auto_serialization.PROGRAM_SHA):
            continue
        pin = row.get('body_sha256')
        if isinstance(pin, str) and _HASH.fullmatch(pin):
            index[unit, symbol, pin][method].add('claim-candidate')
            if row.get('claim') is not None:
                claims[unit, symbol, pin, method].add(row['claim'])
    owners = _receipts(config.root, wanted)
    from . import auto_dependency_retry
    folders = ['state/auto', 'state/auto-next']
    for unit in wanted:
        folders.extend('state/auto-pool/units/'+unit+suffix for suffix in
                       ('', '-includes', '-cxx98', '-headers', '-boundary', '-declarations', '-sources',
                        *auto_dependency_retry.SUFFIXES, '-expanded'))
    for folder in folders:
        try:
            _queue(config, folder, wanted, owners, index)
        except _ERRORS:
            continue
    result = []
    for row in production:
        key = row['unit'], row['symbol'], row.get('body_sha256')
        choices = index.get(key, {})
        evidence = sorted({tag for tags in choices.values() for tag in tags})
        initial = [m for m, tags in choices.items() if tags & {'exact-baseline', 'published-baseline'}]
        if len(initial) == 1:
            method = initial[0]
        elif len(choices) == 1:
            method = next(iter(choices))
        else:
            method = 'unclassified'
            if choices:
                evidence.append('conflicting-methods')
        matches = [] if initial else sorted(claims.get((*key, method), ()))
        result.append(dict(row, method=method, evidence=evidence, claims=matches))
    return result
