"""Unit verdicts for known file scopes and separate evidence for other binaries."""
from .progress_svg import BLUE, GOLD, INK, LILAC, MINT, MUTED, SUB, Panel


_VERDICTS = (
    ('complete', 'Complete', MINT),
    ('unresolved', 'Unresolved', GOLD),
    ('library', 'Library', LILAC),
    ('no_source', 'No source', BLUE),
    ('unmeasured', 'Unmeasured', '#506681'),
)


def scopes(row, record):
    """Count file records per original, independently of available comparisons."""
    count = row.get('file_records')
    if record:
        measured = record['match']['units']['total']
        if count is not None and measured != count:
            raise ValueError('unit verdicts and ELF file record count differ')
        return measured
    return count


def totals(inventory, records):
    """Keep populations with different counting rules in different totals."""
    result = dict.fromkeys((key for key, _, _ in _VERDICTS), 0)
    result.update(scopes=0, known=0, estimated=0, objects=0, unknown=0)
    for name, row in inventory.items():
        record = records.get(name)
        count = scopes(row, record)
        if count is None:
            if row.get('c_cpp_objects') is None:
                result['unknown'] += 1
            else:
                result['estimated'] += 1
                result['objects'] += row['c_cpp_objects']
            continue
        result['known'] += 1
        result['scopes'] += count
        if record:
            match = record['match']
            verdicts = match['units']
            for key in ('complete', 'library', 'no_source'):
                result[key] += verdicts.get(key, 0)
            result['unresolved'] += sum(verdicts.get(k, 0) for k in ('different', 'unverified', 'failed'))
            if 'partial_units' in match:
                partial = match['partial_units']
                if not 0 <= partial <= verdicts['different'] + verdicts['unverified']:
                    raise ValueError('inconsistent partial unit count')
                result['partial'] = result.get('partial', 0) + partial
                result['unresolved'] -= partial
        else:
            result['unmeasured'] += count
    if sum(result[k] for k, _, _ in _VERDICTS) + result.get('partial', 0) != result['scopes']:
        raise ValueError('inconsistent file scope totals')
    return result


def partial_note(counts, records):
    text = (f"**Measured partial units** · {counts['partial']:,}. "
            "A partial unit has at least one exact function from mapped production source. "
            "Partial units receive no completion credit.")
    if any('partial_units' not in record['match'] for record in records.values()):
        text += ' Earlier measurements without this breakdown retain their unresolved counts.'
    return text


def chart(counts, inventory=None):
    """The first bar counts scopes. The second counts binaries, including unknowns."""
    n = counts['scopes']
    files = counts['known'] + counts['estimated'] + counts['unknown']
    summary = f"{counts['complete']:,} of {n:,} known file scopes complete." if n else 'No known file scopes.'
    verdicts = _VERDICTS
    if 'partial' in counts:
        summary += f" {counts['partial']:,} measured partial units are excluded from the complete count."
        verdicts = _VERDICTS[:1] + (('partial', 'Partial', '#e58890'),) + _VERDICTS[1:]
    refs = [row['reference'] for row in (inventory or {}).values() if 'reference' in row]
    panel = Panel(502 if refs else 362, 'Translation unit coverage',
                  f"{summary} "
                  f"{counts['estimated']} binaries have only estimates from {counts['objects']:,} C/C++ objects. "
                  f"{counts['unknown']} binaries have unknown totals.", BLUE)
    panel.header('OpenBF2   /   Translation units',
                 'Project total unknown' if files != counts['known'] else f'{n:,} file scopes')
    panel.label(40, 102, 'Known file scopes', 26, INK, 650)
    panel.label(1040, 102, f"{counts['complete']:,} / {n:,} complete" if n else 'Unknown',
                24, MINT, 650, end=True)
    x = 40
    for i, (key, label, color) in enumerate(verdicts):
        value = counts[key]
        width = 1000*value/n if n else 0
        scope = 'file scope' if 'partial' in counts and value == 1 else 'file scopes'
        panel.box(x, 123, width, 16, color, title=f'{label} · {value:,} {scope}')
        x += width
        left = 40+(1025//len(verdicts))*i
        panel.box(left, 158, 13, 13, color, 3)
        panel.label(left+20, 170, label, 17, MUTED)
        panel.label(left, 202, f'{value:,}', 22, INK, 650, mono=True)
    panel.box(40, 223, 1000, 1)
    panel.label(40, 260, 'How many binaries have unit counts?', 20, INK, 650)
    panel.label(1040, 260, 'One block per binary', 17, SUB, end=True)
    evidence = [('known', 'Known', MINT), ('estimated', f"Estimates from {counts['objects']:,} C/C++ objects", GOLD),
                ('unknown', 'Unknown', '#e58890')]
    index = 0
    for left, (key, label, color) in zip((40, 300, 860), evidence):
        for _ in range(counts[key]):
            width = 1004/files
            panel.box(40+index*width, 279, width-4, 15, color, 2)
            index += 1
        panel.box(left, 316, 13, 13, color, 3)
        panel.label(left+21, 329, f"{counts[key]} · {label}", 17, MUTED)
    if refs:
        paths = sum(row['paths'] for row in refs)
        shared = sum(row['shared_paths'] or 0 for row in refs)
        unknown = sum(row['paths'] for row in refs if row['shared_paths'] is None)
        objects = sum(row['unresolved'] for row in refs)
        panel.box(40, 354, 1000, 1)
        panel.label(40, 389, f'Windows _r source paths · {len(refs)} reference builds', 20, INK, 650)
        panel.label(1040, 389, 'Excluded from target counts', 17, SUB, end=True)
        x = 40
        for amount, color in [(shared, BLUE), (paths-shared-unknown, LILAC), (unknown, '#e58890')]:
            width = 1000*amount/paths if paths else 0
            panel.box(x, 406, width, 13, color)
            x += width
        for x, value, label, color in [(40, shared, 'shared with retail', BLUE),
                                       (362, paths-shared-unknown, 'only in _r', LILAC),
                                       (718, unknown, 'unknown overlap', '#e58890')]:
            panel.box(x, 437, 13, 13, color, 3)
            panel.label(x+21, 450, f'{value:,} · {label}', 17, MUTED)
        panel.label(40, 481, f'Object identities remain unknown for {objects:,} reference C/C++ objects.', 16, MUTED)
    return panel.render()


def caption(row, record):
    count = scopes(row, record)
    if record:
        match = record['match']
        text = f"{match['units']['complete']:,} / {count:,} complete"
        if 'partial_units' in match:
            text += f", {match['partial_units']:,} partial"
        return text
    if count is not None:
        return f'{count:,} scopes, unmeasured'
    if row.get('c_cpp_objects') is not None:
        return f"{row['c_cpp_objects']:,} objects (estimate)"
    return 'Unknown'


def detail(row, record):
    out = ['## Translation units', '']
    count = scopes(row, record)
    if count is not None:
        out.append(f"The original contains **{count:,} ELF file records**. Each record defines one file scope.")
        if record:
            u = record['match']['units']
            out += ['', f"**Unit verdicts** · {u['complete']:,} complete, {u['different']:,} different, "
                    f"{u['unverified']:,} unverified, {u['failed']:,} failed, "
                    f"{u['no_source']:,} without source and {u['library']:,} library."]
            if 'partial_units' in record['match']:
                out += ['', f"**Partial units** · {record['match']['partial_units']:,}. "
                        "This subset of different and unverified units contains at least one exact "
                        "function per unit from mapped production source. "
                        "They remain outside the complete count."]
        else:
            out.append('All scopes remain unmeasured. The number of completed units is unknown.')
    elif row.get('c_cpp_objects') is not None:
        group = 'Editor' if 'editor_path' in row else 'Retail'
        out.append(f"The {group.lower()} Rich header reports **{row['c_cpp_objects']:,} C/C++ objects**. "
                   f"This gives a unit estimate. {group} source assignments and completion are unknown.")
    else:
        out.append('**Unknown.** No checked file record count or C/C++ object estimate is available.')
    if 'reference' in row:
        ref = row['reference']
        retail = '—' if ref['retail_paths'] is None else f"{ref['retail_paths']:,}"
        shared = '—' if ref['shared_paths'] is None else f"{ref['shared_paths']:,}"
        out += ['', f"Source identities remain unresolved for all {ref['unresolved']:,} editor objects. "
                "Embedded paths provide clues without adding retail units or completion credit.", '',
                '| Distinct retail source paths | Distinct `_r` source paths | Shared paths |',
                '| ---: | ---: | ---: |', f"| {retail} | {ref['paths']:,} | {shared} |"]
    return [*out, '']
