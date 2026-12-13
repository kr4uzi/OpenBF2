"""Project-wide receipts across the complete executable-section inventory."""
from collections import defaultdict
from datetime import date
from math import ceil

from .progress_svg import BLUE, GOLD, INK, LILAC, MINT, MUTED, SUB, Panel, day, percent


CATEGORIES = (
    ('exact', 'Exact source', MINT),
    ('library', 'Verified libraries', LILAC),
    ('near', 'Inexact source', GOLD),
    ('todo', 'Unmatched functions', '#4f88bc'),
    ('unattributed', 'Outside functions', '#e58890'),
    ('unmeasured', 'Unmeasured binaries', '#39495c'),
)
COLORS = {key: color for key, _, color in CATEGORIES}


def totals(inventory, records):
    """Unmeasured sections stay in the denominator and have their own category."""
    counts = dict.fromkeys(COLORS, 0)
    counts.update(total=0, functions=0, symbols=0, complete=0, units=0)
    for program, row in inventory.items():
        size = row['code_section_bytes']
        counts['total'] += size
        if program not in records:
            counts['unmeasured'] += size
            continue
        match = records[program]['match']
        for key in ('exact', 'library', 'near', 'todo'):
            counts[key] += match['bytes'][key]
        counts['unattributed'] += size - match['bytes']['total']
        counts['functions'] += match['functions']['exact']
        counts['symbols'] += match['functions']['total']
        counts['complete'] += match['units']['complete']
        counts['units'] += match['units']['total']
    if min(counts.values()) < 0 or sum(counts[k] for k in COLORS) != counts['total']:
        raise ValueError('inconsistent project coverage')
    counts['rebuilt'] = counts['exact'] + counts['library']
    counts['compared'] = counts['exact'] + counts['near']
    return counts


def timeline(records):
    """Merge dated per-program readings, carrying each forward from its first sample."""
    changes = defaultdict(dict)
    for name, record in records.items():
        for sample in record['history']:
            changes[sample['day']][name] = sample
    current = {}
    readings = []
    for stamp, replacements in sorted(changes.items()):
        current.update(replacements)
        exact = sum(s['exact'] for s in current.values())
        compared = (exact + sum(s['near'] for s in current.values())
                    if all(s['near'] is not None for s in current.values()) else None)
        readings.append(dict(day=stamp, exact=exact, compared=compared))
    return readings


def stack(panel, x, y, width, h, counts):
    """Give every byte its proportional width, including very small intervals."""
    if counts['total']:
        for key, label, color in CATEGORIES:
            n = counts.get(key, 0)
            if n:
                w = width*n/counts['total']
                panel.box(x, y, w, h, color, title=f'{label} · {n:,} bytes')
                x += w


def status(inventory, records, counts, stamp):
    n, total = counts['rebuilt'], counts['total']
    panel = Panel(529, 'OpenBF2 project rebuild progress',
                  f'{n:,} of {total:,} executable section bytes verified across {len(inventory)} binaries. '
                  f"{counts['unmeasured']:,} bytes have no measurement.")
    panel.header('OpenBF2   /   Rebuild progress', day(stamp))
    panel.label(38, 103, 'Verified rebuild', 31, INK, 650)
    panel.label(1040, 106, percent(n, total), 48, MINT, 700, end=True)
    panel.bar(40, 127, 1000, 16, n, total, MINT)
    stack(panel, 40, 201, 1000, 16, counts)
    panel.label(40, 174, f'{n:,} of {total:,} executable bytes · exact source and verified libraries', 19, MUTED)
    for i, (key, label, color) in enumerate(CATEGORIES):
        x, y = 40+(i % 3)*347, 261+(i//3)*35
        panel.box(x, y-13, 13, 13, color, 3)
        panel.label(x+21, y, label, 16, MUTED)
        panel.label(x+303, y, f'{counts[key]:,}', 17, INK, 600, mono=True, end=True)
    panel.box(40, 320, 1000, 1)
    panel.label(40, 361, 'Source compared', 22, INK, 650)
    panel.label(1040, 361, percent(counts['compared'], total), 24, GOLD, 650, end=True)
    panel.bar(40, 379, 1000, 12, counts['compared'], total, GOLD)
    panel.label(40, 420, f"{counts['compared']:,} bytes in exact or inexact functions from production source", 17, MUTED)
    stats = [(40, 'Binaries measured', f'{len(records)} / {len(inventory)}'),
             (388, 'Exact symbols in measured files', f"{counts['functions']:,} / {counts['symbols']:,}"),
             (735, 'Complete units in measured files', f"{counts['complete']:,} / {counts['units']:,}")]
    for x, label, value in stats:
        panel.label(x, 461, label, 17, MUTED)
        panel.label(x, 496, value, 25, INK, 650, mono=True)
    return panel.render()


def history(samples, total):
    panel = Panel(300, 'OpenBF2 project progress over time',
                  f"{len(samples)} dates with recorded results. Latest exact source {samples[-1]['exact']:,} bytes.")
    panel.header('OpenBF2   /   Progress over time', 'Share of all executable bytes')
    series = [('compared', 'Source compared', GOLD), ('exact', 'Exact source', MINT)]
    times = [date.fromisoformat(s['day']).toordinal() for s in samples]
    span = times[-1]-times[0]
    peak = max(s['compared'] or s['exact'] for s in samples)
    upper = min(100, max(1, ceil(110*peak/total)))
    for i in range(3):
        y = 94+i*66
        panel.label(99, y+5, f'{upper*(2-i)/2:g}%', 15, MUTED, mono=True, end=True)
        panel.box(118, y, 580, 1)
    for j, (key, label, color) in enumerate(series):
        x0, y0 = 756, 101+j*92
        panel.box(x0, y0-14, 15, 15, color, 3)
        panel.label(x0+25, y0, label, 18, MUTED)
        panel.label(x0, y0+41, percent(samples[-1][key], total), 32, INK, 650)
        points = []
        for t, sample in zip(times, samples):
            if sample[key] is None:
                continue
            x = 118+580*(t-times[0])/span if span else 408
            y = 226-13200*sample[key]/(total*upper)
            points.append(f'{x:.3f},{y:.3f}')
            panel.parts.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{6-j*2}" fill="{color}">'
                               f'<title>{day(sample["day"])} · {sample[key]:,} bytes</title></circle>')
        if len(points) > 1:
            coords = ' '.join(points)
            panel.parts.append(f'<polyline points="{coords}" fill="none" stroke="{color}" stroke-width="{4-j*2}"/>')
    if span:
        panel.label(118, 265, day(samples[0]['day']), 16, MUTED, mono=True)
        panel.label(698, 265, day(samples[-1]['day']), 16, MUTED, end=True, mono=True)
    else:
        panel.label(445, 143, 'First reading', 17, MUTED)
        panel.label(462, 265, day(samples[0]['day']), 16, MUTED, end=True, mono=True)
    return panel.render()


def platforms(inventory):
    groups = defaultdict(dict)
    for program, row in inventory.items():
        groups[row['platform']][program] = row
    return groups


def executable_map(inventory, records):
    groups = platforms(inventory)
    panel = Panel(198+len(inventory)*29+len(groups)*49, 'Executable map by binary',
                  'Each strip represents one binary from low to high address, in executable sections only. '
                  'Gray marks unmeasured binaries. Dashes mean no match evidence.', BLUE)
    panel.header('OpenBF2   /   Executable map', 'Low to high address per file')
    for x, (key, label, color) in zip((40, 190, 378, 540, 730, 896), CATEGORIES, strict=True):
        panel.box(x, 77, 13, 13, color, 3)
        panel.label(x+20, 89, {'todo': 'Unmatched', 'unattributed': 'Other bytes',
                              'unmeasured': 'Unmeasured'}.get(key, label), 16, MUTED)
    y = 113
    for platform, programs in groups.items():
        panel.box(40, y, 1000, 1)
        panel.label(40, y+30, platform, 19, BLUE, 650)
        for x, text in [(805, 'Code bytes'), (926, 'Exact fns'), (1040, 'Rebuilt')]:
            panel.label(x, y+30, text, 15, MUTED, end=True)
        y += 49
        for program, row in programs.items():
            panel.label(40, y+14, row['label'], 16, INK)
            size = row['code_section_bytes']
            panel.label(805, y+14, f'{size:,}', 16, MUTED, end=True, mono=True)
            funcs = rebuilt = '—'
            x = 301
            if program in records:
                m = records[program]['match']
                funcs = f"{m['functions']['exact']:,}"
                rebuilt = percent(m['bytes']['exact']+m['bytes']['library'], size)
                if m['regions'] is None:
                    panel.label(x, y+14, 'Address map unavailable', 15, SUB)
                else:
                    for cell in m['regions']:
                        w = 381*cell['total']/size
                        stack(panel, x, y, w, 17, cell)
                        x += w
            else:
                panel.box(x, y, 381, 17, COLORS['unmeasured'], 3)
            panel.label(926, y+14, funcs, 16, INK, end=True, mono=True)
            panel.label(1040, y+14, rebuilt, 16, INK, end=True, mono=True)
            y += 29
    panel.label(40, y+25, 'Each strip spans one file’s executable sections. Other bytes fall outside function ranges.', 16, MUTED)
    panel.label(40, y+53, 'Exact functions count symbols. A dash means no measurement is available.', 16, MUTED)
    return panel.render()


def linked_images(inventory, images):
    groups = platforms(inventory)
    matched = sum(i['equal'] for i in images.values())
    compared = sum(max(item['size'], inventory[p]['size']) for p, item in images.items())
    total = sum(r['size'] for r in inventory.values())
    panel = Panel(234+len(groups)*39, 'OpenBF2 linked image agreement',
                  f'{len(images)} of {len(inventory)} binaries compared. {matched:,} equal bytes across '
                  f'{compared:,} compared offsets.', LILAC)
    panel.header('OpenBF2   /   Linked images', f'{len(images)} of {len(inventory)} files compared')
    panel.label(40, 103, 'Raw byte agreement', 27, INK, 650)
    panel.label(1040, 103, percent(matched, compared) if compared else 'Unmeasured', 30, LILAC, 650, end=True)
    caption = (f'{matched:,} equal bytes at {compared:,} offsets in the compared files' if compared else
               f'{total:,} original file bytes · awaiting the first rebuilt linked file')
    panel.label(40, 139, caption, 18, MUTED)
    for x, label in [(40, 'Platform'), (598, 'Original bytes'), (819, 'Files compared'), (1040, 'Raw agreement')]:
        panel.label(x, 183, label, 16, MUTED, end=x != 40)
    panel.box(40, 196, 1000, 1)
    for i, (name, rows) in enumerate(groups.items()):
        y = 226+i*39
        subset = rows.keys() & images.keys()
        n = sum(images[p]['equal'] for p in subset)
        d = sum(max(images[p]['size'], rows[p]['size']) for p in subset)
        panel.label(40, y, name, 18, INK)
        for x, value in [(598, f"{sum(r['size'] for r in rows.values()):,}"),
                         (819, f'{len(subset)} / {len(rows)}'), (1040, percent(n, d))]:
            panel.label(x, y, value, 18, INK, end=True, mono=True)
    return panel.render()
