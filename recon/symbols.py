"""Deterministic ELF symbol and local file-scope lists, without inferred extents."""
from bisect import bisect_right
from collections import Counter, defaultdict
import hashlib
import json
import sys

from .output import status
from .config import ReconError
from .identify import ELFFile
from .inventory import csv_bytes, read_binary
from .journal import generated, generated_json
from .toolchains import padding_instruction
from .state import invalidate_stage

LOGIC_VERSION = 6
SYMBOL_FIELDS = ('address', 'size', 'binding', 'section', 'name', 'alias', 'unit', 'unit_index', 'unit_table', 'unit_basis', 'unit_candidates', 'emitted_in', 'emitted_index')
UNIT_FIELDS = ('index', 'table', 'file', 'local_functions', 'code_bytes', 'segments', 'address_start', 'address_end', 'local', 'global', 'weak', 'record', 'anchored', 'bounded', 'ambiguous')
GAP_FIELDS = ('section', 'start', 'end', 'size', 'class')
OUTPUT_FILES = ('symbols.csv', 'units.csv', 'symbols.json', 'gaps.csv')
MAX_OVERLAPS = 1000000
MAX_EMITTED_NAME_BYTES = 16 * 1024 * 1024


def filler_only(code, machine=3):
    # Strip the permitted zero suffix once, so a long NOP gap is linear.
    limit = len(code.rstrip(b'\0'))
    cursor = 0
    while cursor < limit:
        length = padding_instruction(code, cursor, machine)
        if not length:
            return False
        cursor += length
    return True


def lists(data, gap_rows=None, *, program="<input>"):
    image = ELFFile(data)
    symbols = image.symbols()
    rows, units = [], []
    emitted = 0
    def names(*values):
        nonlocal emitted
        emitted += sum(len(value.encode("utf-8")) for value in values)
        if emitted > MAX_EMITTED_NAME_BYTES:
            raise ReconError(f"symbols: {program}: emitted name bytes exceed {MAX_EMITTED_NAME_BYTES}")
    current = table = None
    data_anchors = defaultdict(list)
    counts = Counter()
    by_section = defaultdict(list)
    for symbol in symbols:
        if symbol['table'] != table:
            current, table = None, symbol['table']
        binding = symbol['binding']
        if symbol['type'] == 4:
            current = dict(index=symbol['index'], table=table, file=symbol['name'], local_functions=0, code_bytes=0)
            names(current['file'])
            units.append(current)
        if binding != 0:
            current = None
        if symbol['type'] == 1 and binding == 0 and current is not None and 0 < symbol['section'] < len(image.sections):
            data_anchors[(table, current['index'], symbol['section'])].append(symbol['value'])
        if symbol['type'] != 2 or not symbol['section']:
            continue
        idx = symbol['section']
        if not 0 < idx < len(image.sections):
            raise ReconError('symbols: function has invalid section index')
        section = image.sections[idx]
        if not section[2] & 4 or section[1] == 8:
            raise ReconError('symbols: function is outside file-backed code')
        start, size = symbol['value'] - section[3], symbol['size']
        if start < 0 or start + size > section[5]:
            raise ReconError('symbols: function range exceeds section')
        name = {0: 'local', 1: 'global', 2: 'weak'}.get(binding, f'other_{binding}')
        counts[name] += 1
        unit = current if binding == 0 else None
        if unit is not None:
            unit['local_functions'] += 1
            unit['code_bytes'] += size
        row = dict(address=symbol['value'], size=size, binding=name, section=image.section_name(section),
                   symbol_index=symbol['index'], symbol_table=table, unit_basis='record' if unit is not None else '',
                   unit_candidates='', emitted_in='', emitted_index='',
                   name=symbol['name'], alias=False, unit=unit['file'] if unit is not None else '',
                   unit_index=unit['index'] if unit is not None else '', unit_table=table if unit is not None else '')
        names(row['name'], row['unit'], row['section'])
        rows.append(row)
        by_section[idx].append(row)
    addresses = Counter(row['address'] for row in rows)
    for row in rows:
        row['alias'] = addresses[row['address']] > 1
    rows.sort(key=lambda row: (row['address'], row['name'], row['section'], row['binding'], str(row['unit_table']), str(row['unit_index'])))
    layout = assign_layout(rows, units, data_anchors)
    row_indices = {id(row): index for index, row in enumerate(rows)}
    covered = 0
    gaps, overlaps = [], []
    for idx, section in enumerate(image.sections):
        if not section[2] & 4 or section[1] == 8:
            continue
        code = image.reader.take(section[4], section[5])
        active, ranges = [], []
        for row in sorted(by_section[idx], key=lambda row: (row['address'], row['name'])):
            if not row['size']:
                continue
            start, stop = row['address'], row['address'] + row['size']
            active = [other for other in active if other['address'] + other['size'] > start]
            for other in active:
                if len(overlaps) >= MAX_OVERLAPS:
                    raise ReconError('symbols: overlap list exceeds 1000000 pairs')
                overlap = dict(section=image.section_name(section),
                    first_row=row_indices[id(other)], second_row=row_indices[id(row)],
                    first_address=other['address'], second_address=start,
                    start=start, end=min(stop, other['address'] + other['size']))
                # Include every serialized field, indentation and list separator.
                emitted += len(json.dumps(overlap, sort_keys=True, indent=2).replace('\n', '\n    ').encode()) + 6
                if emitted > MAX_EMITTED_NAME_BYTES:
                    raise ReconError(f"symbols: {program}: emitted name bytes exceed {MAX_EMITTED_NAME_BYTES}")
                overlaps.append(overlap)
            active.append(row)
            if ranges and start <= ranges[-1][1]:
                ranges[-1][1] = max(ranges[-1][1], stop)
            else:
                ranges.append([start, stop])
        cursor = section[3]
        for start, stop in ranges + [[section[3] + section[5], section[3] + section[5]]]:
            if start > cursor:
                blob = code[cursor-section[3]:start-section[3]]
                filler = filler_only(blob, image.header[1]) if image.header[1] in (3, 62) else not any(blob)
                names(image.section_name(section), image.section_name(section) if not filler else '')
                gaps.append(dict(section=image.section_name(section), start=cursor, end=start,
                                 size=start-cursor, **{'class': 'padding' if filler else 'unexplained'}))
            covered += stop - start
            cursor = stop
    with_unit = sum(row['unit_index'] != '' for row in rows)
    summary = dict(format='ELF', bits=image.bits, sha256=hashlib.sha256(data).hexdigest(),
        symbol_source='symtab' if any(s[1] == 2 for s in image.sections) else 'dynsym',
        function_symbols={key: counts[key] for key in ('local', 'global', 'weak')},
        other_bindings={key: value for key, value in sorted(counts.items()) if key.startswith('other_')},
        function_symbols_total=len(rows), zero_size_function_symbols=sum(not row['size'] for row in rows),
        unique_function_addresses=len(addresses),
        unique_sized_function_addresses=len({row['address'] for row in rows if row['size']}),
        alias_symbols=sum(row['alias'] for row in rows), code_bytes=sum(row['size'] for row in rows),
        unique_code_bytes=covered, functions_with_unit=with_unit, functions_without_unit=len(rows)-with_unit,
        file_records=len(units), overlaps=overlaps, layout=layout,
        unit_basis_totals={basis: sum((row['unit_basis'] or 'empty') == basis for row in rows)
                           for basis in ('record', 'anchored', 'bounded', 'ambiguous', 'empty')},
        unexplained_gaps=[g for g in gaps if g['class'] == 'unexplained'],
        padding_gap_sizes=dict(sorted(Counter(str(g['size']) for g in gaps if g['class'] == 'padding').items(), key=lambda p: int(p[0]))),
        gap_totals={kind: dict(count=sum(g['class'] == kind for g in gaps),
            bytes=sum(g['size'] for g in gaps if g['class'] == kind)) for kind in ('padding', 'unexplained')},
        unit_basis='Neighbouring record locals anchor .text layout. Unique weak-to-nonweak boundaries between consecutive records are bounded. Other gaps remain ambiguous. Weak copies retain header status and record emitted_in. Zero sizes are retained.')
    if gap_rows is not None:
        gap_rows.extend(gaps)
    names(*(row[k] for row in rows for k in ('unit_candidates', 'emitted_in')))
    csv_rows = [dict({k: row[k] for k in SYMBOL_FIELDS}, address=f'0x{row["address"]:0{image.bits//4}x}', alias=str(row['alias']).lower()) for row in rows]
    return csv_bytes(SYMBOL_FIELDS, csv_rows), csv_bytes(UNIT_FIELDS, units), summary


def assign_layout(rows, units, data_anchors):
    """Attribute only what the file scopes and contiguous code layout establish."""
    keys = {(u['table'], u['index']): u for u in units}
    order = {key: n for n, key in enumerate(keys)}
    anchors = sorted((r for r in rows if r['section'] == '.text' and r['unit_basis'] == 'record'),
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
    text = [r for r in rows if r['section'] == '.text']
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
        if ambiguity_bytes > MAX_EMITTED_NAME_BYTES:
            raise ReconError('symbols: layout candidate names exceed emitted name bound')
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


def selected(config, *, announce=False):
    for name in config.program_order():
        data = read_binary(config.original(name))
        if data is None or not data.startswith(b'\x7fELF'):
            if announce:
                status(f'{name}: skipped symbols (no reader for symbol lists)', file=sys.stderr)
            continue
        image = ELFFile(data)
        if any(s[1] in (2, 11) for s in image.sections):
            yield name, data
        elif announce:
            status(f'{name}: skipped symbols (no symbol table)', file=sys.stderr)


def inputs(config):
    return {'logic_version': LOGIC_VERSION, 'programs': config.data.get('programs', {}), 'program_order': config.program_order(),
            'files': {name: hashlib.sha256(data).hexdigest() for name, data in selected(config)}}


def stale_outputs(config, names):
    return sorted(p.relative_to(config.root).as_posix() for p in (config.root/'targets').glob('*/*')
                  if p.name in OUTPUT_FILES and p.parent.name not in names)


def outputs(config):
    return [f'targets/{name}/{file}' for name, _ in selected(config) for file in OUTPUT_FILES]


def outputs_exist(config):
    names = [name for name, _ in selected(config)]
    return not stale_outputs(config, names) and all((config.root/f'targets/{name}/{file}').is_file()
               for name in names for file in OUTPUT_FILES)


def symbols(config, state=None):
    names = {name for name, _ in selected(config)}
    stale = stale_outputs(config, names)
    if stale:
        raise ReconError('symbols: stale outputs for unconfigured programs or absent symbol tables:\n' + '\n'.join(stale))
    invalidate_stage(config.root, 'symbols')
    reports = {}
    for name, data in selected(config, announce=True):
        gaps = []
        functions, units, summary = lists(data, gaps, program=name)
        generated(config.root, f'targets/{name}/symbols.csv', functions)
        generated(config.root, f'targets/{name}/units.csv', units)
        generated_json(config.root, f'targets/{name}/symbols.json', summary)
        generated(config.root, f'targets/{name}/gaps.csv', csv_bytes(GAP_FIELDS, gaps))
        reports[name] = summary['function_symbols_total']
    return reports
