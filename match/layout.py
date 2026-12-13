"""Shared file-record and code-layout evidence, independent of the engine."""
from bisect import bisect_right
from collections import Counter, defaultdict
import json
from .elf import Unusable


def assign_layout(rows, units, data_anchors, *, max_names=16*1024*1024, section_name='.text'):
    """Attribute only what the file scopes and contiguous code layout establish."""
    keys = {(u['table'], u['index']): u for u in units}
    order = {key: n for n, key in enumerate(keys)}
    anchors = sorted((r for r in rows if r['section'] == section_name and r['unit_basis'] == 'record'),
                     key=lambda r: (r['address'], order[(r['unit_table'], r['unit_index'])], r['name']))
    def owner(row):
        return row['unit_table'], row['unit_index']
    checks = {kind: dict(pairs=0, disagreements=0, overlaps=0) for kind in ('code', 'data')}
    segments = Counter()
    previous = None
    for row in anchors:
        key = owner(row)
        if key != previous:
            segments[key] += 1
        previous = key
    for a, b in zip(anchors, anchors[1:]):
        checks['code']['pairs'] += 1
        checks['code']['disagreements'] += order[owner(a)] > order[owner(b)]
        checks['code']['overlaps'] += a['address'] + a['size'] > b['address']
    blocked = set()
    # Data sections provide independent order evidence, never code boundaries.
    for section in sorted({k[2] for k in data_anchors}):
        spans = sorted((min(v), max(v), (t, i)) for (t, i, sec), v in data_anchors.items() if sec == section)
        for a, b in zip(spans, spans[1:]):
            checks['data']['pairs'] += 1
            checks['data']['disagreements'] += order[a[2]] >= order[b[2]]
            checks['data']['overlaps'] += a[1] > b[0]
            if a[1] > b[0] or order[a[2]] >= order[b[2]]:
                blocked.add(frozenset((a[2], b[2])))
    text = [r for r in rows if r['section'] == section_name]
    # Equal-address anchors are one group: conflicting owners cannot establish a boundary.
    groups = []
    for row in anchors:
        if groups and groups[-1][0]['address'] == row['address']:
            groups[-1].append(row)
        else:
            groups.append([row])
    starts = [g[0]['address'] for g in groups]
    gaps = defaultdict(list)
    ambiguity_bytes = 0
    def ambiguous(group, candidates):
        nonlocal ambiguity_bytes
        value = json.dumps([dict(table=k[0], index=k[1], file=keys[k]['file']) for k in candidates], separators=(',', ':'))
        ambiguity_bytes += len(value.encode())*len(group)
        if ambiguity_bytes > max_names:
            raise Unusable('symbols: layout candidate names exceed emitted name bound')
        for row in group:
            row['unit_basis'] = 'ambiguous'
            row['unit_candidates'] = value
    for row in text:
        if row['unit_basis'] == 'record':
            continue
        n = bisect_right(starts, row['address'])-1
        gaps[n].append(row)
    for n, group in gaps.items():
        left = groups[n] if n >= 0 else None
        right = groups[n+1] if n+1 < len(groups) else None
        candidates = []
        if left and right:
            owners = {owner(r) for r in left+right}
            lo, hi = min(order[k] for k in owners), max(order[k] for k in owners)
            candidates = list(keys)[lo:hi+1]
            if len(owners) == 1:
                for row in group:
                    assign(row, keys[next(iter(owners))], 'anchored')
                continue
            left_key, right_key = owner(left[-1]), owner(right[0])
            start = max(r['address']+r['size'] for r in left)
            end = right[0]['address']
            sequence = sorted([*left, *group, *right], key=lambda r: r['address'])
            changes = sorted(set(b['address'] for a, b in zip(sequence, sequence[1:])
                                 if a['binding'] == 'weak' and b['binding'] != 'weak'
                                 and start <= b['address'] <= end))
            bindings_at = defaultdict(set)
            for row in sequence:
                bindings_at[row['address']].add(row['binding'] == 'weak')
            mixed_aliases = any(len(v) > 1 for address, v in bindings_at.items()
                                if start <= address <= end)
            if (len({owner(r) for r in left}) == len({owner(r) for r in right}) == 1 and
                    not mixed_aliases and len(changes) == 1 and order[left_key]+1 == order[right_key] and
                    frozenset((left_key, right_key)) not in blocked):
                boundary = changes[-1]
                for row in group:
                    assign(row, keys[left_key if row['address'] < boundary else right_key], 'bounded')
                continue
        elif left:
            candidates = list(keys)[min(order[owner(r)] for r in left):]
        elif right:
            candidates = list(keys)[:max(order[owner(r)] for r in right)+1]
        else:
            candidates = list(keys)
        ambiguous(group, candidates)
    assigned_rows = defaultdict(list)
    ambiguous_counts = Counter()
    candidate_cache = {}
    for row in rows:
        key = (row['unit_table'], row['unit_index']) if row['unit_index'] != '' else (row['symbol_table'], row['emitted_index'])
        if key in keys:
            assigned_rows[key].append(row)
        if row['unit_candidates']:
            value = row['unit_candidates']
            if value not in candidate_cache:
                candidate_cache[value] = [(c['table'], c['index']) for c in json.loads(value)]
            ambiguous_counts.update(candidate_cache[value])
    for unit in units:
        key = (unit['table'], unit['index'])
        assigned = assigned_rows[key]
        unit.update(segments=segments[key],
                    address_start=min((r['address'] for r in assigned), default='') if segments[key] == 1 else '',
                    address_end=max((r['address']+r['size'] for r in assigned), default='') if segments[key] == 1 else '')
        for field in ('local', 'global', 'weak'):
            unit[field] = sum(r['binding'] == field for r in assigned)
        for field in ('record', 'anchored', 'bounded', 'ambiguous'):
            unit[field] = sum(r['unit_basis'] == field for r in assigned)
        # Ambiguities count once for each candidate unit, but never become assignments.
        unit['ambiguous'] = ambiguous_counts[key]
        unit['code_bytes'] = sum(r['size'] for r in assigned)
    return dict(anchored_units=sum(u['segments'] > 0 for u in units), order_cross_checks=checks,
                segmented_records=[dict(table=u['table'], index=u['index'], file=u['file'], segments=u['segments'])
                                   for u in units if u['segments'] > 1],
                header_copies=sum(bool(r['emitted_in']) for r in rows))


def assign(row, unit, basis):
    row['unit_basis'] = basis
    if row['binding'] == 'weak':
        row.update(emitted_in=unit['file'], emitted_index=unit['index'])
    else:
        row.update(unit=unit['file'], unit_index=unit['index'], unit_table=unit['table'])



def derive(program):
    """Derive layout from the linked symbol table alone; never read a ledger."""
    rows, units, data = [], [], defaultdict(list)
    for s in program.symtab:
        if s.kind == 4:
            units.append(dict(table=s.table, index=s.index, file=s.name))
        if s.kind == 1 and s.binding == 0 and s.scope is not None:
            data[(*s.scope, s.section)].append(s.value)
        if s.kind != 2 or not 0 < s.section < len(program.sections):
            continue
        rows.append(dict(address=s.value, size=s.size, name=s.name,
            section=program.section(s.section).name, symbol_index=s.index, symbol_table=s.table,
            binding={0: 'local', 1: 'global', 2: 'weak'}.get(s.binding, 'other'),
            unit_basis='record' if s.scope is not None else '', unit_candidates='',
            unit=s.file, unit_table=s.scope[0] if s.scope else '',
            unit_index=s.scope[1] if s.scope else '', emitted_in='', emitted_index=''))
    rows.sort(key=lambda r: (r['address'], r['name'], r['section'], r['binding']))
    summary = assign_layout(rows, units, data)
    return rows, units, summary


def derive_objects(program):
    """Apply the same conservative boundary evidence independently per data section.

    No code boundary is transplanted to data. This result is not published as
    function ownership by the symbol stage.
    """
    units = [dict(table=s.table, index=s.index, file=s.name) for s in program.symtab if s.kind == 4]
    result = []
    symbols = defaultdict(list)
    for s in program.symtab:
        if s.kind == 1 and s.name:
            symbols[s.section].append(s)
    for index, section in enumerate(program.sections):
        if not section.flags & 2 or section.flags & 4:
            continue
        rows = []
        for s in symbols[index]:
            rows.append(dict(address=s.value, size=s.size, name=s.name, section=section.name,
                symbol_index=s.index, symbol_table=s.table,
                binding={0: 'local', 1: 'global', 2: 'weak'}.get(s.binding, 'other'),
                unit_basis='record' if s.scope is not None else '', unit_candidates='',
                unit=s.file, unit_table=s.scope[0] if s.scope else '',
                unit_index=s.scope[1] if s.scope else '', emitted_in='', emitted_index=''))
        if rows:
            assign_layout(rows, [dict(u) for u in units], {}, section_name=section.name)
            result.extend(rows)
    return result
