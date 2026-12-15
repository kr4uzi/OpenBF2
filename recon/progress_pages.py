"""Generate the README block, inventory and per-binary reports from public counts."""
from . import progress_project as project, progress_svg as svg, progress_units as units


def count(n):
    return 'Unavailable' if n is None else f'{n:,}'


def link(program, name):
    return f'{program}-{name}.svg'


def populations(inventory, records):
    """Account for editor targets separately from retail and from _r references."""
    if not any('editor_path' in row for row in inventory.values()):
        return []
    lines = ['| Target set | Binaries measured | Verified bytes | Executable bytes | Verified share | Windows object estimate |',
             '| --- | ---: | ---: | ---: | ---: | ---: |']
    for label, editor in [('Retail', False), ('Editor and plugins', True)]:
        group = {key: row for key, row in inventory.items() if ('editor_path' in row) == editor}
        if not group:
            continue
        counts = project.totals(group, records)
        objects = units.totals(group, records)['objects']
        lines.append(f"| {label} | {len(group.keys() & records.keys())} / {len(group)} | "
                     f"{counts['rebuilt']:,} | {counts['total']:,} | "
                     f"{svg.percent(counts['rebuilt'], counts['total'])} | {objects:,} |")
    return lines + ['', 'The `_r` reference builds contribute no targets, bytes or objects to these totals.', '']


def overview(inventory, records, images, pages):
    counts = project.totals(inventory, records)
    samples = project.timeline(records)
    stamp = samples[-1]['day']
    pages['progress.svg'] = project.status(inventory, records, counts, stamp)
    file_counts = units.totals(inventory, records)
    pages['progress_units.svg'] = units.chart(file_counts, inventory)
    pages['progress_chart.svg'] = project.history(samples, counts['total'])
    pages['progress_map.svg'] = project.executable_map(inventory, records)
    pages['progress_image.svg'] = project.linked_images(inventory, images)
    pct = svg.percent(counts['rebuilt'], counts['total'])
    functions = f"Function measurements cover **{len(records)} of {len(inventory)} binaries**. "
    if 'partial' in file_counts:
        functions += f"**{counts['functions']:,} of {counts['symbols']:,} measured function symbols** match exactly. "
    if 'partial' in file_counts and file_counts['scopes']:
        unit_text = (f"**Complete translation units** · {file_counts['complete']:,} of "
                     f"{file_counts['scopes']:,} known file scopes.")
    else:
        unit_text = (f"The matcher has confirmed **{file_counts['complete']:,} of {file_counts['scopes']:,} "
                     "known file scopes** as complete." if file_counts['scopes'] else 'No file scopes are known.')
    if file_counts['known'] < len(inventory):
        unit_text += ' The project-wide translation unit total is unknown.'
    if 'partial' in file_counts:
        unit_text += '\n\n'+units.partial_note(file_counts, records)
    return '\n'.join([
        '## Reconstruction progress', '',
        f"As of {stamp}, the matcher has verified **{pct}** of the executable bytes across **{len(inventory)} binaries** "
        f"({counts['rebuilt']:,} of {counts['total']:,}). "
        f"Source matches account for {counts['exact']:,} bytes and verified libraries for {counts['library']:,} bytes.",
        '',
        functions+f"The remaining {counts['unmeasured']:,} executable bytes are unmeasured. "
        "The percentage is a lower bound. Each target counts separately, including shared code.",
        '',
        *populations(inventory, records),
        '[![Verified rebuild and source coverage](docs/progress/progress.svg)](docs/progress/README.md)', '',
        unit_text, '',
        '[![Translation unit verdicts and unknown counts](docs/progress/progress_units.svg)](docs/progress/README.md#translation-units)', '',
        '![Exact source and source compared over time](docs/progress/progress_chart.svg)', '',
        '[![Executable coverage by binary and address](docs/progress/progress_map.svg)](docs/progress/README.md)', '',
        '![Linked image comparisons by platform](docs/progress/progress_image.svg)', '',
        f'[All {len(inventory)} binary reports](docs/progress/README.md) · [Measurement rules](docs/progress.md) · '
        '[Public counts](docs/progress/data.json)',
    ])


def index(inventory, records, images):
    size = sum(r['code_section_bytes'] for r in inventory.values())
    lines = ['# Reconstruction dashboards', '',
             f'**{len(inventory)} binaries** · {len(records)} with function measurements · '
             f'{len(images)} with linked-image comparisons · {size:,} executable section bytes', '',
             *populations(inventory, records),
             'Select a binary to see its measurements, original identity and open checks. '
             'A dash means the comparison is unavailable. The project bar uses executable section bytes. Individual function percentages use unique function bytes.', '',
             '[Measurement rules and commands](../progress.md) · [Public counts](data.json) · [Project](../../README.md)']
    counts = units.totals(inventory, records)
    lines += ['', '## Translation units', '', '![Unit verdicts and inventory](progress_units.svg)', '',
              f"The {counts['estimated']} Windows binaries report {counts['objects']:,} C/C++ objects. "
              f"These estimates stay outside the completion ratio. "
              f"Unit counts are unknown for {counts['unknown']} binaries."]
    columns = ['Binary', 'File bytes', 'Executable bytes']
    if 'partial' in counts:
        lines += ['', units.partial_note(counts, records)]
        columns.append('Exact function symbols')
    columns += ['Exact function bytes', 'Translation units', 'Raw image agreement']
    references = [row['reference'] for row in inventory.values() if 'reference' in row]
    if references:
        lines += ['', f"The [`_r` builds](../../targets/editor-units.json) provide reference evidence for "
                  f"{len(references)} retail binaries. Source identities remain unresolved for all "
                  f"{sum(r['unresolved'] for r in references):,} reference objects."]
    for platform in dict.fromkeys(r['platform'] for r in inventory.values()):
        lines += ['', '## '+platform, '', '| '+' | '.join(columns)+' |', '| --- |'+' ---: |'*(len(columns)-1)]
        for program, r in inventory.items():
            if r['platform'] != platform:
                continue
            code = image = functions = '—'
            if program in records:
                b = records[program]['match']['bytes']
                code = f"{b['exact']:,} / {b['total']:,} ({svg.percent(b['exact'], b['total'])})"
                f = records[program]['match']['functions']
                functions = f"{f['exact']:,} / {f['total']:,}"
            if program in images:
                info = images[program]
                image = svg.percent(info['equal'], max(info['size'], r['size']))
            description = units.caption(r, records.get(program))
            cells = [f"[{r['label']}]({program}.md)", f"{r['size']:,}", f"{r['code_section_bytes']:,}"]
            if 'partial' in counts:
                cells.append(functions)
            lines.append('| '+' | '.join([*cells, code, description, image])+' |')
    return '\n'.join(lines)+'\n'


def measured(row, record, pages):
    program = row['program']
    m = record['match']
    b, f = m['bytes'], m['functions']
    pages[link(program, 'coverage')] = svg.coverage(row, record)
    pages[link(program, 'map')] = svg.heatmap(row, record)
    pages[link(program, 'history')] = svg.history(row, record)
    out = [f'![Production progress]({link(program, "coverage")})', '']
    if m['input'] == 'no-source':
        out += ['The matcher established this baseline with no production objects or mapped sources.', '']
    out += ['| Production measure | Exact | Inexact | Library | Remaining | Total |',
            '| --- | ---: | ---: | ---: | ---: | ---: |']
    for title, group in [('Unique function bytes', b), ('Function symbols', f)]:
        out.append('| '+title+' | '+' | '.join(count(group[k]) for k in ('exact', 'near', 'library', 'todo', 'total'))+' |')
    out += ['', f"**Joint check** · {m['joint']['state'].capitalize()} with {m['joint']['uncovered']:,} uncovered units."]
    if m['vtables']:
        out += ['', f"**Type inventory** · {m['vtables']['total']:,} distinct table addresses. "
                "Whole-program totals for proven layouts, virtual tables and thunks are unavailable."]
    out += ['', '## Executable map', '', f'![Function density and exact byte coverage]({link(program, "map")})', '',
            'Each cell covers approximately 1/256 of the unique function bytes in address order. '
            'Blue intensity shows the density of symbol starts on a logarithmic scale. '
            'The strip at the bottom of each cell shows its share of exact, inexact and verified library bytes.',
            '', '## History', '', f'![Daily exact byte coverage]({link(program, "history")})', '']
    compiler = record['compiler']
    if compiler:
        pages[link(program, 'compiler')] = svg.calibration(compiler)
        status = 'passed' if compiler['production_validated'] else 'has yet to pass'
        out += ['## Compiler calibration', '', f'![Compiler probe results]({link(program, "compiler")})', '',
                f"[Discovery](../dice.md) considered {compiler['settings']} settings. "
                f"Only setting {compiler['experiment']} went to the independent holdout. It {status} validation. "
                "The required probes belong to the discovery set. These results are excluded from production coverage.", '']
    return out


def generate(inventory, records, images):
    pages = {'README.md': index(inventory, records, images)}
    for program, row in inventory.items():
        out = [f"# {row['label']} · {row['platform']}", '',
               '[All binaries](README.md) · [Measurement rules](../progress.md)', '']
        if 'editor_path' in row:
            out += [f"Editor target `{program}` · installer path `{row['editor_path']}`", '']
        if program in records:
            out.extend(measured(row, records[program], pages))
        else:
            out += ['## Production coverage', '', '**Unmeasured.** '+(row['blocker'] or 'No matcher snapshot is recorded.'), '']
        out.extend(units.detail(row, records.get(program)))
        out += ['## Linked image', '']
        if program in images:
            image = images[program]
            pages[link(program, 'image')] = svg.image_agreement(row, image)
            out += [f'![Raw linked image comparison]({link(program, "image")})', '',
                    '| Original section | Equal bytes | File bytes | Agreement |',
                    '| --- | ---: | ---: | ---: |']
            for part in image['sections']:
                out.append(f"| {part['name']} | {part['equal']:,} | {part['total']:,} | "
                           f"{svg.percent(part['equal'], part['total'])} |")
            if image['size'] > row['size']:
                out.append(f"| Extra rebuilt bytes | 0 | {image['size']-row['size']:,} | 0.00% |")
            out += ['', f"Rebuilt file digest `{image['sha256']}`", '']
        else:
            out += ['No rebuilt linked image has been compared with this original.', '']
        out += ['## Original inventory', '', '| Measure | Value |', '| --- | ---: |',
                f"| File format | {row['bits']}-bit {row['format']} {row['kind']} |",
                f"| File bytes | {row['size']:,} |", f"| Executable sections | {row['code_sections']:,} |",
                f"| Executable section bytes | {row['code_section_bytes']:,} |",
                f"| Function symbols | {count(row['function_symbols_total'])} |",
                f"| Unique sized function starts | {count(row['functions'])} |",
                f"| Unique function bytes | {count(row['unique_code_bytes'])} |",
                '', f"Original SHA-256 `{row['sha256']}`", '']
        pages[program+'.md'] = '\n'.join(out)
    return pages, overview(inventory, records, images, pages)
