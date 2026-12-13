"""Deterministic ELF symbol and local file-scope lists, without inferred extents."""
from collections import Counter, defaultdict
import hashlib
import json
import sys

from match.layout import assign_layout as shared_assign_layout
from match.elf import Unusable

from .output import status
from .config import ReconError
from .identify import ELFFile
from .inventory import csv_bytes, read_binary
from .journal import generated, generated_json
from match.padding import filler_only
from .state import invalidate_stage

LOGIC_VERSION = 6
SYMBOL_FIELDS = ('address', 'size', 'binding', 'section', 'name', 'alias', 'unit', 'unit_index', 'unit_table', 'unit_basis', 'unit_candidates', 'emitted_in', 'emitted_index')
UNIT_FIELDS = ('index', 'table', 'file', 'local_functions', 'code_bytes', 'segments', 'address_start', 'address_end', 'local', 'global', 'weak', 'record', 'anchored', 'bounded', 'ambiguous')
GAP_FIELDS = ('section', 'start', 'end', 'size', 'class')
OUTPUT_FILES = ('symbols.csv', 'units.csv', 'symbols.json', 'gaps.csv')
MAX_OVERLAPS = 1000000
MAX_EMITTED_NAME_BYTES = 16 * 1024 * 1024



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
    try:
        return shared_assign_layout(rows, units, data_anchors, max_names=MAX_EMITTED_NAME_BYTES)
    except Unusable as error:
        raise ReconError(str(error)) from error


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
