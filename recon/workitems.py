"""Bounded source-work groups: byte clones and conservative cross-program names."""
from collections import Counter, defaultdict
import csv
import hashlib
import io
import json
import math
import statistics

from .config import ReconError
from .identify import ELFFile
from .journal import generated
from . import symbols
from . import disasm, packets
from .workers import tier_for
from .util import file_hash

MAX_FUNCTIONS = 500000
MAX_TABLE_BYTES = 64 * 1024 * 1024
MAX_BODY_BYTES = 256 * 1024 * 1024
MAX_OUTPUT_BYTES = 128 * 1024 * 1024
OUTPUTS = ['targets/work-items.csv', 'targets/work-items.md']
FIELDS = ('item_id', 'kind', 'representative_program', 'representative_address', 'representative_name',
          'members', 'members_per_program', 'total_bytes', 'representative_size', 'tier', 'first_step',
          'program', 'address', 'name', 'size', 'binding', 'unit', 'clone_group', 'clone_role',
          'function_id', *disasm.METRICS[1:], 'packet_bytes', 'packet_full_bytes',
          'packet_exceeds_bound', 'packet_shortened', 'next_tier')


def next_tier(config, tier):
    tiers = [name for name in config.data['tiers'] if name != 'design']
    index = tiers.index(tier)
    return tiers[index+1] if index+1 < len(tiers) else 'design' if 'design' in config.data['tiers'] else 'parked'


def build(config, functions):
    """Each input row has program, address, size, name, binding, unit and body.

    unit_unique describes the original file record, including records with no
    functions. Missing or ambiguous local scopes never join by name.
    """
    if len(functions) > MAX_FUNCTIONS:
        raise ReconError('workitems: function limit exceeded')
    rows = sorted(functions, key=lambda r: (r['program'], r['address'], r['name'],
                                           r.get('unit', ''), str(r.get('unit_table', '')), str(r.get('unit_index', '')),
                                           r.get('binding', ''), r.get('section', ''), r['body']))
    if sum(len(r['body']) for r in rows) > MAX_BODY_BYTES:
        raise ReconError('workitems: body byte limit exceeded')
    parent = list(range(len(rows)))

    def root(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    def join(indices):
        first = root(indices[0])
        for i in indices[1:]:
            parent[root(i)] = first

    clones, names = defaultdict(list), defaultdict(list)
    for i, row in enumerate(rows):
        if row['size'] != len(row['body']) or row['size'] < 0:
            raise ReconError('workitems: body size differs from symbol')
        # Empty symbols have no known body, so cannot establish a clone.
        if row['size']:
            clones[(row['program'], row['body'])].append(i)
        if not row['name']:
            continue
        if row['binding'] == 'local':
            if row.get('unit') and row.get('unit_unique', False):
                names[('local', row['unit'], row['name'])].append(i)
        elif row['binding'] in ('global', 'weak'):
            names[('public', row['name'])].append(i)
    clone_ids, shared_members = {}, set()
    clone_groups = []
    for indices in clones.values():
        if len(indices) < 2:
            continue
        join(indices)
        identifier = f'clone-{len(clone_groups)+1:06d}'
        for i in indices:
            clone_ids[i] = identifier
        rep = rows[indices[0]]
        clone_groups.append(dict(id=identifier, program=rep['program'], address=f'0x{rep["address"]:x}',
            name=rep['name'], members=len(indices), size=rep['size'],
            hex=rep['body'].hex(' ') if rep['size'] <= 16 else ''))
    for indices in names.values():
        counts = Counter(rows[i]['program'] for i in indices)
        unique = [i for i in indices if counts[rows[i]['program']] == 1]
        if len(unique) > 1:
            join(unique)
            shared_members.update(unique)
    groups = defaultdict(list)
    for i in range(len(rows)):
        groups[root(i)].append(i)
    output, summaries = [], {}
    item_members = []
    detail_fields = FIELDS[FIELDS.index('function_id'):]
    for number, indices in enumerate(sorted(groups.values(), key=lambda g: g[0]), 1):
        rep = rows[indices[0]]
        cloned = any(i in clone_ids for i in indices)
        shared = any(i in shared_members for i in indices)
        kind = 'clones+shared' if cloned and shared else 'clones' if cloned else 'shared' if shared else 'single'
        steps = [config.data['programs'][rows[i]['program']].get('step') for i in indices]
        common = dict(item_id=f'item-{number:06d}', kind=kind, representative_program=rep['program'],
            representative_address=f'0x{rep["address"]:x}', representative_name=rep['name'], members=len(indices),
            members_per_program=json.dumps(dict(sorted(Counter(rows[i]['program'] for i in indices).items())), separators=(',', ':')),
            total_bytes=sum(rows[i]['size'] for i in indices), representative_size=rep['size'],
            tier=tier_for(config, rep['size']), first_step=min((s for s in steps if s is not None), default=''))
        item_members.append(indices)
        for i in indices:
            row = rows[i]
            output.append(dict(common, **{k:row.get(k, '') for k in ('program', 'name', 'size', 'binding', 'unit')},
                **{k:row.get(k, '') for k in detail_fields},
                address=f'0x{row["address"]:x}', clone_group=clone_ids.get(i, ''),
                clone_role=('representative' if i == clones[(row['program'], row['body'])][0] else 'member') if i in clone_ids else ''))

    def summary(selected):
        chosen = set(selected)
        def count(subset):
            relevant = set(subset)
            items = sum(bool(relevant.intersection(g)) for g in item_members)
            functions = len(relevant)
            result = dict(functions=functions, work_items=items, members=functions-items,
                        no_request_share=(functions-items)/functions if functions else 0,
                        bytes=sum(rows[i]['size'] for i in relevant))
            result.update(loops=sum(bool(rows[i].get('backward_jumps')) for i in relevant),
                          floating_point=sum(bool(rows[i].get('floating_point')) for i in relevant),
                          switch_tables=sum(bool(rows[i].get('switch_tables')) for i in relevant),
                          other_indirect_jumps=sum(bool(rows[i].get('other_indirect_jumps')) for i in relevant),
                          difficulty_available=sum('instructions' in rows[i] for i in relevant))
            if any('packet_bytes' in rows[i] for i in relevant):
                def distribution(key):
                    values = sorted(rows[i][key] for i in relevant if key in rows[i])
                    return dict(median=statistics.median(values), p90=values[math.ceil(.9*len(values))-1], maximum=max(values))
                result['packet_sizes'] = dict(functions=sum('packet_bytes' in rows[i] for i in relevant),
                    exceeds_bound=sum(rows[i].get('packet_exceeds_bound', False) for i in relevant),
                    emitted=distribution('packet_bytes'), full=distribution('packet_full_bytes'))
            return result
        value = count(chosen)
        tiers = defaultdict(list)
        for i in chosen:
            tiers[tier_for(config, rows[i]['size'])].append(i)
        value['tiers'] = {tier: count(indices) for tier, indices in sorted(tiers.items())}
        return value
    for program in sorted({r['program'] for r in rows}):
        summaries[program] = summary(i for i, r in enumerate(rows) if r['program'] == program)
    first = min((p['step'] for p in config.data['programs'].values() if 'step' in p), default=None)
    report = dict(programs=summaries, first_step=first,
                  first_step_summary=summary(i for i, r in enumerate(rows) if config.data['programs'][r['program']].get('step') == first and first is not None),
                  functions=len(rows), work_items=len(groups),
                  largest_clone_groups=sorted(clone_groups, key=lambda g: (-g['members'], g['id']))[:20])
    return output, report


def markdown(report):
    lines = ['# Source work items', '', 'Clone groups are hints; relative references still require comparison.', '',
             '| Program | Functions | Work items | Members | No own request | Bytes |',
             '| --- | ---: | ---: | ---: | ---: | ---: |']
    for name, value in list(report['programs'].items()) + [(f'First step ({report["first_step"]})', report['first_step_summary'])]:
        for label, s in [(name, value)] + [(name+' / '+tier, s) for tier, s in value['tiers'].items()]:
            lines.append(f'| {label} | {s["functions"]} | {s["work_items"]} | {s["members"]} | {s["no_request_share"]:.2%} | {s["bytes"]} |')
    lines += ['', '## Largest clone groups', '', '| Group | Program | Representative | Members | Size | Body (at most 16 bytes) |', '| --- | --- | --- | ---: | ---: | --- |']
    for g in report['largest_clone_groups']:
        lines.append(f'| {g["id"]} | {g["program"]} | {g["address"]} | {g["members"]} | {g["size"]} | {g["hex"]} |')
    lines += ['', '## Difficulty by tier', '',
              'Address tables and other indirect jumps are counted separately; inferred tables do not prove a switch.', '',
              '| Program / tier | Listings | Functions with a backward jump | Floating point | Address tables | Other indirect jumps |',
              '| --- | ---: | ---: | ---: | ---: | ---: |']
    for name, value in report['programs'].items():
        for tier, s in value['tiers'].items():
            lines.append(f'| {name} / {tier} | {s["difficulty_available"]} | {s["loops"]} | {s["floating_point"]} | {s["switch_tables"]} | {s["other_indirect_jumps"]} |')
    if report.get('packet_sizes_requested'):
        lines += ['', '## Packet sizes by tier', '',
                  f'Byte bound: {report["packet_byte_bound"]}. Exceeding functions carry a next-tier mark.', '',
                  '| Program / tier | Packets | Median | 90th percentile | Maximum | Exceed bound | Full median | Full 90th percentile | Full maximum |',
                  '| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |']
        for name, value in report['programs'].items():
            for tier, s in value['tiers'].items():
                p = s.get('packet_sizes')
                if p:
                    e, f = p['emitted'], p['full']
                    lines.append(f'| {name} / {tier} | {p["functions"]} | {e["median"]} | {e["p90"]} | {e["maximum"]} | {p["exceeds_bound"]} | {f["median"]} | {f["p90"]} | {f["maximum"]} |')
                else:
                    lines.append(f'| {name} / {tier} | 0 | unavailable | unavailable | unavailable | unavailable | unavailable | unavailable | unavailable |')
    return '\n'.join(lines)+'\n'


def workitems(config, state=None, *, packet_sizes=False):
    selected = list(symbols.selected(config))
    if any(not (config.root/'targets'/name/'symbols.csv').exists() for name, _ in selected):
        symbols.symbols(config)
    rows = []
    body_bytes = 0
    for program, data in selected:
        image = ELFFile(data)
        records = Counter(s['name'] for s in image.symbols() if s['type'] == 4)
        sections = {image.section_name(s): s for s in image.sections if s[2] & 4 and s[1] != 8}
        path = config.root/'targets'/program/'symbols.csv'
        if path.stat().st_size > MAX_TABLE_BYTES:
            raise ReconError('workitems: symbol table byte limit exceeded')
        table = csv.DictReader(io.StringIO(path.read_text(encoding='utf-8'), newline=''))
        if table.fieldnames != list(symbols.SYMBOL_FIELDS):
            raise ReconError('workitems: invalid symbol table header')
        source = packets.Source(config, program, expected_sha=hashlib.sha256(data).hexdigest())
        try:
            for row in table:
                if None in row or any(value is None for value in row.values()):
                    raise ReconError('workitems: invalid symbol table row')
                if len(rows) >= MAX_FUNCTIONS:
                    raise ReconError('workitems: function limit exceeded')
                address, size = int(row['address'], 0), int(row['size'])
                section = sections.get(row['section'])
                if section is None or size < 0 or address < section[3] or address+size > section[3]+section[5]:
                    raise ReconError('workitems: function range exceeds code section')
                body_bytes += size
                if body_bytes > MAX_BODY_BYTES:
                    raise ReconError('workitems: body byte limit exceeded')
                body = image.reader.take(section[4]+address-section[3], size)
                entry = dict(row, program=program, address=address, size=size, body=body,
                             unit_unique=records[row['unit']] == 1)
                entry['function_id'] = disasm.function_id(program, entry)
                if source.db is not None:
                    function = disasm.read_function(source.db, entry['function_id'])
                    if function is None:
                        raise ReconError('workitems: listing does not match symbol table; rerun disasm '+program)
                    entry.update({k: v for k, v in function['listing']['metrics'].items() if k != 'size'})
                    packet = packets.render(config, function, source.hint(entry['name']))
                    entry.update(packet_bytes=packet['bytes'], packet_full_bytes=packet['full_bytes'],
                                 packet_exceeds_bound=packet['exceeds_bound'],
                                 packet_shortened=', '.join(packet['shortened']),
                                 next_tier=next_tier(config, tier_for(config, size)) if packet['exceeds_bound'] else '')
                rows.append(entry)
        finally:
            source.close()
    output, report = build(config, rows)
    report.update(packet_sizes_requested=packet_sizes, packet_byte_bound=config.data['chat']['packet_bytes'])
    # Charge encoded CSV as it is produced, before a repeated large name can
    # expand the complete output beyond the bound.
    class BoundedCSV:
        def __init__(self):
            self.data = bytearray()
        def write(self, text):
            data = text.encode('utf-8')
            if len(self.data)+len(data) > MAX_OUTPUT_BYTES:
                raise ReconError('workitems: output byte limit exceeded')
            self.data.extend(data)
    stream = BoundedCSV()
    writer = csv.DictWriter(stream, FIELDS, lineterminator='\n')
    writer.writeheader()
    writer.writerows(output)
    blobs = [bytes(stream.data), markdown(report).encode()]
    if sum(map(len, blobs)) > MAX_OUTPUT_BYTES:
        raise ReconError('workitems: output byte limit exceeded')
    for path, blob in zip(OUTPUTS, blobs):
        generated(config.root, path, blob)
    return report


def inputs(config):
    return dict(logic_version=3, symbols=symbols.inputs(config), tiers=config.data.get('tiers', {}),
                packet_byte_bound=config.data['chat']['packet_bytes'],
                reference_hints=packets.inputs(config),
                disassembly={name: file_hash(disasm.index_path(config, name))
                             for name, _ in symbols.selected(config) if disasm.index_path(config, name).is_file()},
                tables={name: file_hash(config.root/'targets'/name/'symbols.csv')
                        for name, _ in symbols.selected(config) if (config.root/'targets'/name/'symbols.csv').is_file()})
