"""Private translation-unit backlog from original symbols and current compiler receipts.

An original address orders definitions within one file. It cannot prove a
source body or establish which of several missing definitions will fix code
generation. A position probe is a scheduling hint only.
"""
from collections import Counter, defaultdict
from hashlib import sha256
import json
import re

from . import (auto_class_inventory, auto_data, auto_evidence, auto_plan, build,
               calibration, disasm, type_signatures)
from .config import ReconError
from .util import atomic_json, digest


PATH = auto_evidence.FOLDER+'/predecessors.json'


def _positions(q):
    if (not q.state.get('positions') or q.interrupted or q.replay
            or getattr(q.view, 'publication_pilot', False)):
        return {}
    from . import auto_emission
    return auto_emission.positions(q)


def demand(q):
    """Prioritize already admissible offers only. Do not release a parked job."""
    positions = _positions(q)
    if not positions:
        return {}
    targets = defaultdict(list)
    items = [i for i in q.plan['pilot']+q.plan['remainder']
             if type(i.get('address')) is int and type(i.get('size')) is int and i['size'] > 0]
    for item in items:
        key, sid = item['unit'], item['symbol']
        if (sid in positions and sid not in q.policy.covered and q.rows[sid]['state'] == 'different'
                and key not in q.plan.get('experiments', {}) and q.policy.scope is not None
                and q.policy.scope.get(key) == q.plan['units'][key]):
            targets[key].append(item)
    return {i['symbol']: size for i in items
            if i['unit'] in targets and i['symbol'] not in positions
            and i['symbol'] not in q.policy.covered and q.rows[i['symbol']]['state'] == 'different'
            and (size := _behind(i, targets[i['unit']]))}


def _behind(row, targets):
    end = row['address']+row['size']
    return calibration.unique_bytes([(i['address'], i['size']) for i in targets if i['address'] >= end])


def _prototype(db, row):
    """The disassembly index supplies the prototype, never an inferred return type."""
    if db is None:
        return
    rows = db.execute('SELECT metadata FROM functions WHERE name=? AND address=? AND coverage=1',
                      (row['name'], row['address'])).fetchall()
    if len(rows) == 1:
        item = json.loads(rows[0][0])
        prototype = item.get('prototype')
        if (item.get('alias') == 'false' and isinstance(prototype, str) and 0 < len(prototype) <= 1024
                and all(str(item.get(k)) == str(row[k]) for k in (
                    'name', 'address', 'size', 'binding', 'unit_table', 'unit_index', 'symbol_table', 'symbol_index'))):
            return prototype


def _identity(name, prototype):
    """Use a simple scoped ABI name AND its indexed signature. Never join overloads by class alone."""
    try:
        auto_class_inventory._method(name, prototype)
        parts, suffix = type_signatures._names(name[3:])
    except ValueError:
        return ('unresolved' if not prototype else 'ordinary'), None, None
    if parts and re.match(r'(?:C[12]|D[012])E', suffix):
        variant = suffix[:2]
        return ('constructor' if variant[0] == 'C' else 'destructor'), variant, suffix[2:]
    return 'ordinary', None, None


def _declarations(q, source):
    """A same-stem header may offer a signature hint. Keep only the location and pin."""
    path = source[:-4]+'.h'
    pin = q.state['files'].get(path)
    if not pin:
        return {}
    try:
        file = build.tree_path(q.root/'current', path)
        if file.resolve() != file or file.stat().st_size > 1024*1024:
            return {}
        raw = file.read_bytes()
        if sha256(raw).hexdigest() != pin:
            return {}
        headers, _ = auto_class_inventory._headers({path.removeprefix('src/'): raw})
        return {name: (path, pin, places[0].get('methods', []))
                for name, places in headers.items() if len(places) == 1}
    except (OSError, ValueError, RecursionError, ReconError):
        return {}


def _hint(name, prototype, headers):
    try:
        parsed = auto_class_inventory._method(name, prototype)
        owner = parsed['owner']
        if owner not in headers:
            return
        path, pin, methods = headers[owner]
        known = set(headers) | set(re.findall(r'\w+(?:::\w+)+', parsed['parameters']))
        sig = auto_class_inventory._signature(owner, dict(parsed, name=parsed['method']), known)
        if sig:
            matches = [m for m in methods if auto_class_inventory._signature(owner, m, known) == sig]
            if len(matches) == 1:
                return dict(path=path, sha256=pin, line=matches[0]['line'])
    except (ValueError, RecursionError):
        return


def tasks(key, layout, rows, facts, emitted, positions, covered, db, headers):
    """One task per ordinary definition or ABI family, retaining all observed variants."""
    groups = defaultdict(list)
    targets = []
    for r in layout:
        sid = f"{r['symbol_table']}:{r['symbol_index']}"
        if (sid in positions and sid not in covered and sid in rows and rows[sid]['state'] == 'different'):
            targets.append(dict(symbol=sid, address=r['address'], size=r['size'], position=positions[sid]))
        prototype = _prototype(db, r)
        kind, variant, suffix = _identity(r['name'], prototype)
        group = (kind, prototype, suffix) if variant else (kind, sid)
        if covered.get(sid) == key or ('binding '+sid in facts and 'checks function '+sid in facts):
            status = 'verified'
        elif sid in rows:
            status = 'slotted'
        elif 'binding '+sid in facts or 'checks function '+sid in facts:
            status = 'unmarked'
        elif emitted is None:
            status = 'unknown'
        elif r['name'] in emitted:
            status = 'unmarked'
        else:
            status = 'missing'
        groups[group].append(dict(symbol=sid, address=r['address'], size=r['size'], name=r['name'],
                                  variant=variant, status=status, prototype=prototype))
    backlog = []
    for group, members in groups.items():
        pending = [m for m in members if m['status'] != 'verified']
        if not pending or len({m['variant'] for m in members}) != len(members):
            continue
        first = min(pending, key=lambda m: m['address'])
        waiting = [i for i in targets if i['symbol'] not in {m['symbol'] for m in members}
                   and first['address']+first['size'] <= i['address']]
        if not waiting and all(m['status'] == 'slotted' for m in pending):
            continue
        declaration = _hint(first['name'], first['prototype'], headers)
        if group[0] == 'unresolved':
            action = 'resolve prototype'
        elif group[0] != 'ordinary':
            action = 'compare variant family'
        elif first['status'] == 'slotted':
            action = 'resolve queued predecessor'
        elif first['status'] == 'missing':
            action = 'recover definition' if declaration else 'resolve declaration'
        else:
            action = 'inspect unmarked emission' if emitted is not None else 'recheck object'
        backlog.append(dict(unit=key, kind=group[0], action=action, members=members,
                            declaration_hint=declaration, before=[i['symbol'] for i in waiting],
                            waiting_bytes=_behind(first, waiting)))
    return backlog, targets


def _prefixes(obj, layout, targets):
    """Distinguish a displaced body from missing code. Never infer ownership of extra copies."""
    if not targets:
        return
    by_id = {f"{r['symbol_table']}:{r['symbol_index']}": r for r in layout}
    definitions = sorted((s.value, s.name) for s in obj.symtab if s.kind == 2 and s.binding == 1
                         and s.size and s.section and obj.section(s.section).name == '.text')
    for target in targets:
        entry = by_id[target['symbol']]
        offsets = [offset for offset, name in definitions if name == entry['name']]
        if len(offsets) != 1:
            continue
        earlier = [name for offset, name in definitions if offset < offsets[0]]
        expected = [r['name'] for r in layout if r['address'] < target['address']]
        shared = set(earlier).intersection(expected)
        target['extra_before'] = sorted((Counter(earlier)-Counter(expected)).elements())
        target['different_order'] = [n for n in earlier if n in shared] != [n for n in expected if n in shared]


def _units(queues):
    for q in queues:
        if q.interrupted or q.replay or not q.state.get('snapshot'):
            continue
        for key, path in q.plan['units'].items():
            if (not path.endswith('.cpp') or key in q.plan.get('experiments', {})
                    or q.plan.get('provisional_owner') or q.plan.get('console_family')):
                continue
            rows = {i['symbol']: q.rows[i['symbol']] for i in q.plan['pilot']+q.plan['remainder'] if i['unit'] == key}
            if not rows:
                continue
            first = next(iter(rows.values()))
            if (not first.get('object_sha256') or not isinstance(first.get('dependencies'), dict)
                    or not first.get('source_sha256') or first['source_sha256'] != q.state['files'].get(path)
                    or f"unit {key} {q.plan['profile']['program_sha256']}" not in first.get('facts', ())
                    or any(any(r.get(k) != first[k] for k in ('object_sha256', 'source_sha256', 'facts', 'dependencies'))
                           for r in rows.values())):
                continue
            yield q, key, path, rows, first


def record(config, profile, layout, queues):
    """Reuse the inventory's checked layout. Always regenerate this advisory list from current receipts."""
    by_unit = defaultdict(list)
    starts = Counter(r['address'] for r in layout)
    for r in layout:
        if (r['binding'] == 'global' and r['unit_index'] and not r['unit_candidates']
                and r['section'] == '.text' and r['size'] and starts[r['address']] == 1):
            by_unit[f"{r['unit_table']}:{r['unit_index']}"].append(r)
    for entries in by_unit.values():
        entries.sort(key=lambda i: i['address'])
    units, backlog, kinds, missing_objects = {}, [], Counter(), []
    db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=profile['program_sha256'])
    try:
        for q, key, path, rows, first in _units(queues):
            if key not in by_unit or q.plan['profile'] != profile:
                continue
            try:
                obj = auto_data._cached(config.root, key, first)
                emitted = set(obj.functions)
            except auto_data.MissingReceipt:
                missing_objects.append(key)
                emitted = None
            except (OSError, ValueError, ReconError):
                emitted = None
            work, waiting = tasks(key, by_unit[key], rows, set(first['facts']), emitted, _positions(q),
                                  q.policy.covered, db, _declarations(q, path))
            if emitted is not None:
                _prefixes(obj, by_unit[key], waiting)
            units[key] = dict(source=path, checkpoint=q.state['snapshot'], object_sha256=first['object_sha256'],
                              targets=waiting)
            backlog.extend(work)
            kinds.update(i['kind'] for i in work)
    finally:
        if db is not None:
            db.close()
    backlog.sort(key=lambda i: (-i['waiting_bytes'], i['unit'], i['members'][0]['address']))
    counts = dict(units=len(units), tasks=len(backlog), kinds=dict(kinds), missing_objects=sorted(missing_objects),
                  missing=sum(m['status'] == 'missing' for i in backlog for m in i['members']),
                  waiting=sum(len(v['targets']) for v in units.values()),
                  predecessors=sum(bool(i['before']) for i in backlog))
    doc = dict(version=1, program=profile['program'], program_sha256=profile['program_sha256'],
               profile=digest(profile), units=units, tasks=backlog, summary=counts)
    checksum = digest(doc)
    atomic_json(auto_evidence._path(config, PATH), dict(doc, checksum=checksum))
    return dict(path=PATH, checksum=checksum, **counts)
