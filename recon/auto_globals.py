"""Read-only leads for unverified linked globals. No proof or publication authority."""
from collections import defaultdict
from contextlib import closing
from copy import deepcopy
from functools import lru_cache
from hashlib import sha256
import json
import re
import sqlite3
from types import SimpleNamespace

from match import ELF, Unusable
from match.ownership import Ownership
from . import (auto, auto_analysis, auto_data, auto_plan, auto_published, auto_repair, auto_storage,
               build, comparison, disasm, headers, progress_match)
from .auto_data import _require
from .config import ReconError
from .util import digest, dumps


PROGRAM = auto_plan.PROGRAM
_INVALID = (OSError, ValueError, LookupError, TypeError, AttributeError, RecursionError, ReconError, Unusable)
_UNIT = re.compile(r'[1-9]\d{0,8}:[1-9]\d{0,8}', re.ASCII)
_SOURCE = re.compile(r'src/(?:[\w-]+/)*[\w-]+\.cpp', re.ASCII)


def _queues(root):
    root = root/'state'
    main = root/'auto-next' if (root/'auto-next/run.json').is_file() else root/'auto'
    if (main/'run.json').is_file():
        yield main
    pool = root/'auto-pool/units'
    if pool.is_dir() and pool.resolve() == pool:
        from . import auto_boundary, auto_declaration_retry, auto_header_retry, auto_include_retry, auto_iterator
        from . import auto_dependency_retry, auto_reindex, auto_source_retry
        suffixes = (auto_boundary.SUFFIX, auto_header_retry.SUFFIX, auto_include_retry.SUFFIX,
                    auto_iterator.SUFFIX, auto_declaration_retry.SUFFIX, auto_source_retry.SUFFIX,
                    *auto_dependency_retry.SUFFIXES, auto_reindex.SUFFIX)
        for path in sorted(pool.iterdir()):
            key, dash, suffix = path.name.partition('-')
            if not _UNIT.fullmatch(key) or dash and dash+suffix not in suffixes:
                continue
            if not dash and any((pool/(key+s)).exists() for s in suffixes):
                continue
            if dash+suffix != auto_reindex.SUFFIX and (pool/(key+auto_reindex.SUFFIX)).exists():
                continue
            if (path/'run.json').is_file():
                yield path


@lru_cache(maxsize=1)
def _image(data):
    return ELF(data)


@lru_cache(maxsize=128)
def _replay(image, obj, unit, items):
    # Cache only a pure comparison. Recheck all files and receipts on every observation.
    try:
        return auto_data.inspect_unit(image, ELF(obj), unit, json.loads(items))
    except ReconError as exc:
        # lru_cache ignores exceptions. Repeated deterministic rejections of
        # identical bytes must not rebuild the entire unit on every poll.
        return str(exc)


def _operands(row):
    return sorted((v['symbol'], v['offset']) for v in row['references'])


def _retained(root, callers):
    """Annotate a reproduced observation, never import a lead from a private trial."""
    trials = root/'state/owners/trials'
    if trials.resolve() != trials:
        return
    for path in sorted(trials.glob('*/trial.json'))[:512]:
        try:
            if path.resolve() != path or path.stat().st_size > 256*1024:
                continue
            saved = auto.read(path)
            files, checkpoint, trial = saved['files'], saved['checkpoint'], saved['comparison']
            if (trial.get('regressions') != [] or not trial.get('unresolved_storage')
                    or path.parent.name != digest([checkpoint, files, trial])):
                continue
            for sid, other in trial['unresolved_storage']['callers'].items():
                row = callers.get(sid)
                if (not row or row['checkpoint'] != checkpoint or row['source'] not in files
                        or not all(row[k] == other[k] for k in
                                   ('unit', 'name', 'address', 'size', 'state', 'percentage'))
                        or trial['object_sha256'] != other['object_sha256']):
                    continue
                if _operands(row) == _operands(other) and comparison.source_inputs(path.parent) == files:
                    row.setdefault('retained_trials', []).append(path.parent.name)
        except _INVALID:
            continue


def _consumers(config, folder, image, sha, judge):
    from . import auto_issue_tasks
    _require(folder.resolve() == folder, 'linked queue')
    plan, base, state = (auto.read(folder/(name+'.json')) for name in ('plan', 'baseline', 'run'))
    profile = plan['profile']
    _require(profile['program'] == PROGRAM and profile['judge_sha256'] == judge
             and profile['program_sha256'] == sha and digest(plan) == base['plan']
             and digest(base) == state['baseline'] and not state.get('pending'), 'changed or pending queue')
    items = {item['symbol']: item for item in plan['pilot']+plan['remainder']}
    rows = auto.latest(folder, base, state)
    tickets = auto_storage.parked(SimpleNamespace(state=state, items=items, rows=rows))
    pending = {k: row for k, row in rows.items() if row['state'] == 'unverified' and row['percentage'] == 100}
    local = auto_issue_tasks.pending(plan, state, items, rows) if state.get('type_trials') else {}
    if not pending and not tickets and not local:
        return
    inputs = comparison.source_inputs(folder/'current')
    _require(inputs == state['files'], 'changed source tree')

    def observations(symbols):
        groups = defaultdict(list)
        for sid in sorted(symbols):
            task = items[sid]
            unit = task['unit']
            _require(_UNIT.fullmatch(unit) and _SOURCE.fullmatch(plan['units'][unit]), 'invalid consumer')
            if sid in tickets:
                _, row = auto_repair.saved(config, profile, task, tickets[sid])
                # The worker UI appends this to a duplicate proposal AFTER assessment.
                row['diagnostics'] = row['diagnostics'].removesuffix(
                    '\nIdentical source already measured. Try a different expression or request a declaration.')
            else:
                before = rows[sid]
                _require(before['source_sha256'] == inputs[plan['units'][unit]]
                         and build.dependency_hashes(folder/'current', before['dependencies']) == before['dependencies'],
                         'changed consumer dependencies')
                row = local.get(sid, before)
            groups[unit, row['object_sha256']].append((task, row))
        return groups.items()

    # Keep alternative objects independent of unrelated worker receipts.
    from itertools import chain
    groups = chain.from_iterable(observations(s) for s in (local.keys()-tickets.keys(), pending.keys() | tickets.keys()))
    for (unit, _), group in groups:
        obj = auto_data._cached(config.root, unit, group[0][1])
        outcome = _replay(image, obj.data, unit, dumps(group))
        if isinstance(outcome, str):
            raise ReconError(outcome)
        callers, variables = deepcopy(outcome)
        checkpoint = dict(plan=base['plan'], snapshot=state.get('snapshot'),
                          results=digest({k: rows[k] for k, task in items.items() if task['unit'] == unit}))
        for sid, row in callers.items():
            evidence = 'parked' if sid in tickets else 'local' if sid in local else 'current'
            row.update(source=plan['units'][unit], evidence=evidence,
                       checkpoint=checkpoint)
        _require(auto.read(folder/'run.json') == state and inputs == comparison.source_inputs(folder/'current'),
                 'queue changed during replay')
        yield callers, variables


def _code(image, fn):
    if not (fn.kind == 2 and fn.size and fn.section and fn.section < len(image.sections)):
        return b''
    section = image.section(fn.section)
    if section.kind != 1 or section.flags != 6:
        return b''
    return image.bytes(fn.section, fn.value-section.address, fn.size)


def _initializer(image, target, owners):
    """The compiler's named local wrapper is an association, not a store to the BSS object."""
    names = [s for s in image.symtab if s.name == '_GLOBAL__I_'+target.name]
    if len(names) != 1:
        return
    wrapper = names[0]
    if (not wrapper.scope or wrapper.binding or wrapper.visibility or wrapper.size != 31
            or '%d:%d' % wrapper.scope not in owners):
        return
    code = _code(image, wrapper)
    if (code[:23] != bytes.fromhex('55 b8 ffff0000 89e5 83ec08 89442404 c70424 01000000 e8')
            or code[27:] != bytes.fromhex('89ec 5d c3') or image.relocated(wrapper.value, wrapper.size)):
        return
    dest = wrapper.value+27+int.from_bytes(code[23:27], 'little', signed=True)
    targets = [s for s in image.symtab if s.value == dest and s.kind == 2]
    if len(targets) != 1:
        return
    init = targets[0]
    if (init.name != '_Z41__static_initialization_and_destruction_0ii' or init.binding or init.visibility
            or init.scope != wrapper.scope or not _code(image, init)
            or any(s.kind == 2 and s is not wrapper and s.value < wrapper.value+wrapper.size
                   and s.value+max(1, s.size) > wrapper.value for s in image.symtab)):
        return
    ctors = [(i, s) for i, s in enumerate(image.sections) if s.name == '.ctors']
    if len(ctors) != 1:
        return
    index, section = ctors[0]
    if (section.kind != 1 or section.flags != 3 or section.address % 4 or section.size % 4
            or section.size < 12 or image.at(section.address, section.size) != (index, 0)):
        return
    table = image.bytes(index, 0, section.size)
    slots = [i for i in range(4, len(table)-4, 4) if table[i:i+4] == wrapper.value.to_bytes(4, 'little')]
    if (table[:4] == b'\xff'*4 and table[-4:] == bytes(4) and len(slots) == 1
            and not image.relocated(section.address, section.size)):
        return dict(unit='%d:%d' % wrapper.scope, wrapper=build.record_key(wrapper),
                    initializer=build.record_key(init), ctor_offset=slots[0])


def _stores(image, db, addresses):
    """Check a small whitelist of direct IA32 stores at indexed instruction boundaries."""
    stores = defaultdict(list)
    operands = {a.to_bytes(4, 'little'): k for k, a in addresses.items()}
    probe = re.compile(b'(?:\xa3|\x89[\x05\x0d\x15\x1d\x25\x2d\x35\x3d]|\xc7\x05)(?:'
                       + b'|'.join(map(re.escape, operands))+b')')
    for fn in image.symtab:
        code = _code(image, fn)
        if not code or not probe.search(code):
            continue
        rows = db.execute('SELECT id FROM functions WHERE address=? AND coverage=1', (fn.value,)).fetchall()
        if len(rows) != 1:
            continue
        row = disasm.read_function(db, rows[0][0])
        if ((row['symbol_table'], row['symbol_index'], row['name'], row['address'], row['size'])
                != (fn.table, fn.index, fn.name, fn.value, fn.size)):
            continue
        pos, found = 0, []
        for inst in row['listing']['instructions']:
            data = bytes.fromhex(inst['bytes'])
            if not data or inst['offset'] != pos or code[pos:pos+len(data)] != data:
                break
            if ((len(data) == 5 and data[0] == 0xa3)
                    or (len(data) == 6 and data[0] == 0x89 and data[1] & 0xc7 == 5)
                    or (len(data) == 10 and data[:2] == b'\xc7\x05')):
                target = operands.get(data[1:5] if len(data) == 5 else data[2:6])
                if target and not image.relocated(fn.value+pos, len(data)):
                    found.append((target, pos))
            pos += len(data)
        if pos == len(code):
            for target, offset in found:
                stores[target].append(dict(symbol=build.record_key(fn), name=fn.name, offset=offset))
    return stores


def _production(config, image, profile):
    """A checked manifest pins object contents. Acceptance additionally needs a current joint receipt."""
    _, rows, base = progress_match._inputs(config.root, PROGRAM, image, profile['program_sha256'], None)
    objects = {}
    hashes = {}
    for row in rows:
        if row['object']:
            obj = ELF.read(base/row['object'])
            _require(sha256(obj.data).hexdigest() == row['sha256'], 'changed production object')
            objects[row['unit']] = obj
            hashes[row['unit']] = row['sha256']
            if row['kind'] == 'source':
                identity = row['identity'].copy()
                profile = dict(profile, spec=identity.pop('options'), identity=identity)
    covered = set(auto_published.covered(config, profile).values())
    if not covered:
        return objects, set()
    description = digest(build.validate_description(auto.read(build.description_path(config, PROGRAM))))
    complete = {r['unit'] for _, r in headers.accepted_units(config.root)
                if r.get('description') == description and r.get('unit') in covered
                and r['after'].get('unit_state') == 'complete'
                and r['after']['object_sha256'] == hashes[r['unit']]}
    return objects, complete


def _definition(obj, candidate, linked):
    if (candidate.kind, candidate.binding, candidate.visibility, candidate.size) != (1, 1, 0, linked.size):
        return False
    if not 0 < candidate.section < len(obj.sections) or not linked.size:
        return False
    section = obj.section(candidate.section)
    return (section.kind == 8 and section.flags == 3 and section.alignment >= 4
            and candidate.value % 4 == 0 and candidate.value+candidate.size <= section.size
            and not obj.relocations.get(candidate.section) and not any(
                other is not candidate and other.section == candidate.section and other.kind != 3
                and other.value < candidate.value+candidate.size and other.value+max(other.size, 1) > candidate.value
                for other in obj.symbols))


def _placements(variable, target, symbols, objects, accepted):
    """Return minimum contiguous runs, respecting the judge's endpoint rules.

    Consider *all* gap members. A name from a startup wrapper does not
    establish that sibling definitions came from the same translation unit.
    """
    units = sorted(variable['possible_units'], key=lambda k: int(k.split(':')[1]))
    names = variable['gap_symbols']
    position = names.index(target)
    claims = {}
    conflicts = []
    for index, sid in enumerate(names):
        linked = symbols[sid]
        for key, obj in objects.items():
            definitions = [s for s in obj.symbols if s.name == linked.name and s.section and s.binding]
            if not definitions:
                continue
            if (len(definitions) != 1 or key not in units or key not in accepted or index in claims
                    or not _definition(obj, definitions[0], linked)):
                conflicts.append(dict(symbol=sid, unit=key))
            else:
                claims[index] = key
    for key in sorted(set(claims.values())):
        positions = sorted(n for n, owner in claims.items() if owner == key)
        side = Ownership.side(variable, tuple(map(int, key.split(':'))))
        if not Ownership.valid(side, positions, len(names)):
            conflicts.append(dict(symbol=names[positions[0]], unit=key))
    if list(claims.values()) != sorted(claims.values(), key=units.index):
        conflicts.append(dict(symbol=target, reason='conflicting definition order'))
    candidates = []
    if not conflicts and position not in claims:
        for i, key in enumerate(units):
            if key in objects or any((j < position) != (units.index(k) < i) for j, k in claims.items()):
                continue
            side = Ownership.side(variable, tuple(map(int, key.split(':'))))
            lo = 0 if side == 'after' else position
            hi = len(names) if side == 'before' else position+1
            if not any(n in claims for n in range(lo, hi)) and Ownership.valid(side, list(range(lo, hi)), len(names)):
                candidates.append(dict(unit=key, required_symbols=names[lo:hi]))
    return dict(candidates=candidates, claims={names[n]: k for n, k in claims.items()}, conflicts=conflicts)


def _associate(image, variables, objects, accepted):
    symbols = {build.record_key(s): s for s in image.symtab}
    for sid, variable in variables.items():
        variable.update(_placements(variable, sid, symbols, objects, accepted))
        variable['members'] = {}
        for member in variable['gap_symbols']:
            target = symbols[member]
            init = _initializer(image, target, variable['possible_units'])
            variable['members'][member] = dict(name=target.name, address=target.value, size=target.size,
                                                initializer=init)
        init = variable['members'][sid]['initializer']
        variable['initializer'] = init
        if init:
            variable['candidates'].sort(key=lambda r: r['unit'] != init['unit'])


@auto_analysis.batch()
def diagnose(config, *, stores=True):
    """Replay current and parked candidates. Missing evidence cannot create a provider."""
    folders = list(_queues(config.root))
    report = dict(scope='scheduling only', callers={}, globals={}, production_objects={}, blockers=[],
                  limitation='A named initializer or write does not prove allocation. Defining objects and joint '
                             'verification are required. Only direct absolute stores are listed.')
    if not folders:
        report['blockers'].append('no saved automatic queues')
        return report
    image = _image(config.original(PROGRAM).read_bytes())
    report['program_sha256'] = sha = sha256(image.data).hexdigest()
    judge = build.judge_hash()
    for folder in folders:
        try:
            for callers, variables in _consumers(config, folder, image, sha, judge):
                _require(not callers.keys() & report['callers'].keys()
                         and all(report['globals'].get(k, v) == v for k, v in variables.items()),
                         'conflicting ownership evidence')
                report['callers'].update(callers)
                report['globals'].update(variables)
        except _INVALID as exc:
            report['blockers'].append(folder.name+': '+(str(exc) if isinstance(exc, ReconError)
                                                       else 'unavailable queue or comparison object'))
    if not report['globals']:
        return report
    verified = False
    try:
        objects, accepted = _production(config, image, dict(program=PROGRAM, program_sha256=sha, judge_sha256=judge))
        report['production_objects'] = {k: dict(sha256=sha256(obj.data).hexdigest(), covered=k in accepted)
                                        for k, obj in objects.items()}
        verified = True
    except _INVALID:
        report['blockers'].append('production manifest or inputs unavailable or changed')
        objects, accepted = {}, set()
    _associate(image, report['globals'], objects, accepted)
    if not verified:
        for variable in report['globals'].values():
            variable['candidates'] = []
    if stores:
        _retained(config.root, report['callers'])
        try:
            db = disasm.open_index(config, PROGRAM, expected_sha=sha)
            _require(db is not None, 'missing disassembly')
            with closing(db):
                found = _stores(image, db, {k: v['address'] for k, v in report['globals'].items()})
            for k, v in report['globals'].items():
                v['direct_stores'] = found[k]
        except (*_INVALID, sqlite3.Error):
            report['blockers'].append('verified disassembly unavailable')
    return report


def prerequisites(report):
    """Map possible work items to dependent sources. Never select the first owner as a fact."""
    waiting = defaultdict(set)
    for caller in report['callers'].values():
        for ref in caller['references']:
            variable = report['globals'][ref['symbol']]
            for candidate in variable['candidates']:
                if candidate['unit'] != caller['unit']:
                    waiting[candidate['unit']].add(caller['source'])
    return {key: sorted(names) for key, names in waiting.items()}


def providers(config):
    try:
        report = diagnose(config, stores=False)
        return {k: pending for k, sources in prerequisites(report).items()
                if (pending := [name for name in sources if not (config.root/name).exists()])}
    except _INVALID:
        return {}
