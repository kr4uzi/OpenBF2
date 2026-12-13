"""Generate the README block, inventory and per-binary reports from public counts."""
from . import progress_svg as svg


def count(n):
    return 'Unavailable' if n is None else f'{n:,}'


def link(program, name):
    return f'{program}-{name}.svg'


def overview(row, record, total):
    program = row['program']
    detail = f'docs/progress/{program}.md'
    b = record['match']['bytes']
    alt = f"{row['label']} on {row['platform']} · {b['exact']:,} / {b['total']:,} unique function bytes exact"
    result = ['## Reconstruction progress', '',
              f'[![{alt}](docs/progress/{link(program, "coverage")})]({detail})',
              '', f'[All {total} binaries](docs/progress/README.md) · [History]({detail}#history) · '
              f'[Executable map]({detail}#executable-map) · [Measurement rules](docs/progress.md)']
    if record['match']['input'] == 'no-source':
        result.extend(['', 'This baseline has no production objects. Only the independent matcher can credit exact bytes.'])
    if any(record['studies'][k] for k in ('study', 'compiler')):
        result.extend(['', f'[![Isolated type and compiler measurements](docs/progress/{link(program, "study")})]'
                       f'({detail}#experimental-results)'])
    result.extend(['', '<details>', '<summary>History and executable map</summary>', '',
                   f'![Daily exact byte coverage](docs/progress/{link(program, "history")})', '',
                   f'![Symbol density and coverage in address order](docs/progress/{link(program, "map")})', '',
                   '</details>'])
    return '\n'.join(result)


def index(inventory, records, images):
    size = sum(r['code_section_bytes'] for r in inventory.values())
    lines = ['# Reconstruction dashboards', '',
             f'**{len(inventory)} binaries** · {len(records)} with function measurements · '
             f'{len(images)} with linked-image comparisons · {size:,} executable section bytes', '',
             'Select a binary to see its measurements, original identity and open checks. '
             'A dash means the comparison is unavailable. Section sizes describe the inventory only.', '',
             '[Measurement rules and commands](../progress.md) · [Public counts](data.json) · [Project](../../README.md)']
    for platform in dict.fromkeys(r['platform'] for r in inventory.values()):
        lines += ['', '## '+platform, '', '| Binary | File bytes | Executable bytes | Exact function bytes | Raw image agreement |',
                  '| --- | ---: | ---: | ---: | ---: |']
        for program, r in inventory.items():
            if r['platform'] != platform:
                continue
            code = image = '—'
            if program in records:
                b = records[program]['match']['bytes']
                code = f"{b['exact']:,} / {b['total']:,} ({svg.percent(b['exact'], b['total'])})"
            if program in images:
                info = images[program]
                image = svg.percent(info['equal'], max(info['size'], r['size']))
            lines.append(f"| [{r['label']}]({program}.md) | {r['size']:,} | {r['code_section_bytes']:,} | {code} | {image} |")
    return '\n'.join(lines)+'\n'


def experiments(data):
    study, compiler = data['study'], data['compiler']
    out = []
    if study:
        catalog = study['catalog']
        names = ', '.join(f"`{c['owner'].split('::')[-1]}` ({c['layout_bytes']:,} bytes)"
                          for c in study['classes'])
        out += [f"**{study['units']} translation units** in the [isolated parent study](../types.md#following-camera-dispatch-into-base-classes). "
                f"The compiler measured {names}. The field bar covers independently observed ranges in the child. "
                "A matching table or adjustment thunk cannot prove the method it calls.", '',
                f"Of {catalog['named_tables']:,} supported named tables, {catalog['unique_pairs']:,} had a unique declaration "
                f"in the {catalog['headers']:,}-file reference inventory. Class checks count ledgers with no recorded header failures. "
                "Every class here remains outside production.", '']
    if compiler:
        status = 'passed' if compiler['production_validated'] else 'has yet to pass'
        out += [f"**Compiler profile** · [Discovery](../dice.md#measurements) considered {compiler['settings']} settings. "
                f"Only setting {compiler['experiment']} went to the independent holdout. It {status} validation. "
                "The required probes belong to the discovery set. Overlapping study counts cannot be added together.", '']
    return out


def measured(row, record, pages):
    program = row['program']
    m = record['match']
    b, f, u = m['bytes'], m['functions'], m['units']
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
    out += ['', f"**Units** · {u['complete']:,} complete, {u['different']:,} different, {u['unverified']:,} unverified, "
            f"{u['failed']:,} failed, {u['no_source']:,} without source and {u['library']:,} library.",
            '', f"**Joint check** · {m['joint']['state'].capitalize()} with {m['joint']['uncovered']:,} uncovered units."]
    if m['vtables']:
        out += ['', f"**Type inventory** · {m['vtables']['total']:,} distinct table addresses. "
                "Whole-program totals for proven layouts, virtual tables and thunks are unavailable."]
    out += ['', '## Executable map', '', f'![Function density and exact byte coverage]({link(program, "map")})', '',
            'Each cell covers approximately 1/256 of the unique function bytes in address order. '
            'Blue intensity shows the density of symbol starts on a logarithmic scale. '
            'The strip at the bottom of each cell shows its share of exact, inexact and verified library bytes.',
            '', '## History', '', f'![Daily exact byte coverage]({link(program, "history")})', '']
    study = svg.study(record)
    if study:
        pages[link(program, 'study')] = study
        out += ['## Experimental results', '', f'![Isolated type and compiler measurements]({link(program, "study")})',
                '', *experiments(record['studies'])]
    return out


def generate(inventory, records, images, primary):
    pages = {'README.md': index(inventory, records, images)}
    for program, row in inventory.items():
        out = [f"# {row['label']} · {row['platform']}", '',
               '[All binaries](README.md) · [Measurement rules](../progress.md)', '']
        if program in records:
            out.extend(measured(row, records[program], pages))
        else:
            out += ['## Production coverage', '', '**Unmeasured.** '+(row['blocker'] or 'No matcher snapshot is recorded.'), '']
        out += ['## Linked image', '']
        if program in images:
            image = images[program]
            pages[link(program, 'image')] = svg.image_agreement(row, image)
            out += [f'![Raw linked image comparison]({link(program, "image")})', '',
                    f"Rebuilt file digest `{image['sha256']}`", '']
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
    return pages, overview(inventory[primary], records[primary], len(inventory))
