"""Standalone dashboard graphics. No runtime, linked styles or external fonts."""
from datetime import date
from html import escape
from math import log1p


WIDTH = 1080
INK, MUTED, SUB = '#f1f6fa', '#abc0cf', '#8da7bc'
PAPER, LINE = '#101c29', '#2b4052'
MINT, BLUE, GOLD, LILAC = '#53dfb6', '#74bafc', '#ffbf69', '#baa5ff'
FONT = 'Inter, -apple-system, BlinkMacSystemFont, Segoe UI, Arial, sans-serif'
MONO = 'ui-monospace, Menlo, Consolas, monospace'


def percent(n, total):
    if not total:
        return '—'
    if 0 < n * 10000 < total:
        return '<0.01%'
    if n != total and n * 10000 > 9999 * total:
        return '>99.99%'
    return f'{100*n/total:.2f}%'


def day(value):
    d = date.fromisoformat(value)
    return f'{d.day:02d} ' + 'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec'.split()[d.month-1] + f' {d.year}'


class Panel:
    def __init__(self, height, title, desc, accent=MINT):
        self.parts = [
            f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {WIDTH} {height}" '
            f'width="{WIDTH}" height="{height}" role="img" aria-labelledby="heading description">',
            f'<title id="heading">{escape(title)}</title>',
            f'<desc id="description">{escape(desc)}</desc>',
            f'<rect width="{WIDTH}" height="{height}" rx="18" fill="{PAPER}"/>',
        ]
        self.accent = accent

    def label(self, x, y, content, size=18, color=INK, weight=500, *, end=False, mono=False, space=0):
        anchor = 'end' if end else 'start'
        self.parts.append(f'<text x="{x}" y="{y}" font-family="{MONO if mono else FONT}" font-size="{size}" '
                          f'font-weight="{weight}" fill="{color}" text-anchor="{anchor}" '
                          f'letter-spacing="{space}">{escape(str(content))}</text>')

    def box(self, x, y, w, h, color=LINE, radius=0, title=None):
        if w <= 0 or h <= 0:
            return
        rect = f'<rect x="{x:g}" y="{y:g}" width="{w:g}" height="{h:g}" rx="{radius}" fill="{color}"'
        self.parts.append(rect+'/>' if title is None else rect+'><title>'+escape(title)+'</title></rect>')

    def header(self, name, caption):
        for i, h in enumerate((9, 15, 21)):
            self.box(38+i*7, 49-h, 4, h, self.accent, 1)
        self.label(69, 47, name.upper(), 16, self.accent, 700, space=1.7)
        self.label(1040, 47, caption, 16, MUTED, 500, end=True, mono=True)

    def bar(self, x, y, w, h, n, total, color):
        self.box(x, y, w, h, LINE, h//2)
        if total and n:
            self.box(x, y, w*n/total, h, color, h//2)

    def render(self):
        return '\n'.join(self.parts+['</svg>', ''])


def coverage(row, record):
    m = record['match']
    b, f, u = m['bytes'], m['functions'], m['units']
    ratio = percent(b['exact'], b['total'])
    title = f"{row['label']} · {row['platform']}"
    panel = Panel(340, title+' production progress',
                  f"{b['exact']:,} of {b['total']:,} unique code bytes exact. "
                  f"{f['exact']:,} of {f['total']:,} function symbols and "
                  f"{u['complete']:,} of {u['total']:,} units complete.")
    panel.header('Production   /   '+title, day(record['day']))
    panel.label(36, 132, ratio, 69, INK, 700, space=-2)
    panel.label(1040, 101, 'EXACT CODE BYTES', 15, MUTED, 700, space=1.2, end=True)
    panel.label(1040, 139, f"{b['exact']:,} / {b['total']:,}", 29, INK, 600, end=True, mono=True)
    panel.bar(40, 163, 1000, 18, b['exact'], b['total'], MINT)
    for index in range(1, 10):
        panel.box(39+index*100, 163, 2, 18, PAPER)
    for tick in range(0, 101, 25):
        panel.label(40+tick*10, 207, f'{tick}%', 14, SUB, end=tick == 100, mono=True)
    panel.box(40, 226, 1000, 1)
    stats = [('Function symbols', f"{f['exact']:,} / {f['total']:,}"),
             ('Complete units', f"{u['complete']:,} / {u['total']:,}"),
             ('Library bytes', f"{b['library']:,}"),
             ('Joint check', m['joint']['state'].capitalize())]
    for i, (caption, value) in enumerate(stats):
        x = (40, 320, 575, 836)[i]
        if i:
            panel.box(x-29, 248, 1, 63)
        panel.label(x, 266, caption, 17, MUTED)
        panel.label(x, 303, value, 25, INK, 600, mono=i < 3)
    return panel.render()


def study(record):
    data = record['studies']
    trial, compiler = data['study'], data['compiler']
    if not trial and not compiler:
        return None
    sections = []
    if trial:
        sections.append(('Class reconstruction', [
            ('Virtual tables', trial['supported_tables'], trial['tables']),
            ('Adjustment thunks', trial['supported_thunks'], trial['thunks']),
            ('Normal method targets', trial['supported_methods'], trial['methods']),
            ('Corroborated field ranges', trial['supported_fields'], trial['fields']),
            ('Classes passing type checks', trial['type_gates_passed'], trial['tables']),
        ]))
    measurements = []
    if compiler:
        for key, label in [('discovery', 'Compiler discovery'), ('required', 'Required probes'),
                           ('holdout', 'Independent holdout')]:
            group = compiler[key]
            measurements.append((label, group['exact'], group['symbols']))
    if trial:
        p = trial['probes']
        measurements.extend([('Study functions', p['exact'], p['symbols']),
                             ('Study code bytes', p['exact_bytes'], p['code_bytes'])])
    sections.append(('Compiler and source studies', measurements))
    name = trial['owner'].split('::')[-1]+' family' if trial else 'Compiler calibration'
    summary = '. '.join(f'{label} {n} of {total}' for _, rows in sections for label, n, total in rows)
    panel = Panel(394, name+' isolated experiments', summary, GOLD)
    panel.header('Experimental   /   '+name, 'Excluded from production')
    if len(sections) > 1:
        panel.box(539, 78, 1, 277)
    for i, (heading, rows) in enumerate(sections):
        x, w = 40+i*530, 470 if len(sections) > 1 else 1000
        color = BLUE if heading.startswith('Class') else GOLD
        panel.label(x, 98, heading, 24, INK, 650)
        for j, (label, value, total) in enumerate(rows):
            y = 141+j*50
            panel.label(x, y, label, 18, MUTED)
            panel.label(x+w, y, f'{value:,} / {total:,}', 17, INK, 600, end=True, mono=True)
            panel.bar(x, y+12, w, 7, value, total, color)
    return panel.render()


def heatmap(row, record):
    cells = record['match']['heatmap']
    high = max(c['symbols'] for c in cells)
    palette = ('#1e3449', '#284560', '#345a7a', '#417298', '#5089b6', '#66a5d8', '#85c4f5')
    panel = Panel(407, 'Function map for '+row['program'],
                  'Low to high addresses, read left to right and then down. Blue shows symbol density. '
                  'Green marks exact code bytes, yellow inexact matches and purple library bytes.', BLUE)
    panel.header('Executable map   /   '+row['label'], '256 regions  ·  address order')
    panel.label(40, 91, 'Fewer symbols', 16, MUTED)
    for i, color in enumerate(palette):
        panel.box(176+i*28, 76, 25, 16, color, 3)
    panel.label(389, 91, f'More symbols  ·  up to {high:,}', 16, MUTED)
    for x, name, color in [(689, 'Exact', MINT), (793, 'Inexact', GOLD), (923, 'Library', LILAC)]:
        panel.box(x, 77, 14, 14, color, 3)
        panel.label(x+23, 91, name, 16, MUTED)
    for i, cell in enumerate(cells):
        x, y = 40+31.4*(i % 32), 120+28*(i//32)
        shade = round((len(palette)-1)*log1p(cell['symbols'])/log1p(max(1, high)))
        detail = (f"Region {i+1} · {cell['symbols']:,} symbol starts · "
                  f"{cell['exact']:,} of {cell['total']:,} bytes exact")
        panel.box(x, y, 27, 23, palette[shade], 3, detail)
        for key, color in [('exact', MINT), ('near', GOLD), ('library', LILAC)]:
            if cell[key]:
                w = 27 * cell[key] / cell['total']
                panel.box(x, y+15, w, 8, color)
                x += w
    panel.label(40, 378, 'Low address', 16, MUTED)
    panel.label(679, 378, 'Read across each row, then down', 16, SUB, end=True)
    panel.label(1040, 378, 'High address', 16, MUTED, end=True)
    return panel.render()


def history(row, record):
    samples = record['history']
    total = record['match']['bytes']['total']
    first, last = samples[0], samples[-1]
    dates = [date.fromisoformat(s['day']).toordinal() for s in samples]
    days = dates[-1]-dates[0]
    panel = Panel(300, 'Exact code history for '+row['program'],
                  f"{len(samples)} recorded dates. Latest coverage {percent(last['exact'], total)}.")
    panel.header('Exact code history', 'Unique bytes   /   '+row['platform'])
    upper = min(100, max(1, round(max(100*s['exact']/total for s in samples)*1.1+0.5)))
    for i in range(3):
        y = 93+i*67
        panel.label(100, y+5, f'{upper*(2-i)/2:g}%', 15, MUTED, mono=True, end=True)
        panel.box(118, y, 580, 1)
    points = [(118+580*(d-dates[0])/days if days else 408,
               227-134*(100*s['exact']/total)/upper) for d, s in zip(dates, samples)]
    if days:
        coords = ' '.join(f'{x:.3f},{y:.3f}' for x, y in points)
        panel.parts.append(f'<polyline points="{coords}" fill="none" stroke="{MINT}" stroke-width="3"/>')
        panel.label(118, 266, day(first['day']), 16, MUTED, mono=True)
        panel.label(698, 266, day(last['day']), 16, MUTED, end=True, mono=True)
    else:
        panel.label(461, 266, day(first['day']), 16, MUTED, end=True, mono=True)
        y = points[0][1]
        panel.label(352, 148 if y > 176 else 209, 'First reading', 18, INK)
        panel.box(407, 158 if y > 176 else y+9, 2, y-167 if y > 176 else 184-y, SUB)
    for (x, y), sample in zip(points, samples):
        panel.parts.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="5" fill="{MINT}">'
                           f'<title>{day(sample["day"])} · {sample["exact"]:,} bytes</title></circle>')
    panel.box(747, 82, 1, 184)
    panel.label(786, 110, 'LATEST', 15, MUTED, 700, space=1.5)
    panel.label(784, 168, percent(last['exact'], total), 45, INK, 700)
    change = last['exact']-first['exact']
    panel.label(786, 211, f'{change:+,} bytes' if days else 'Baseline recorded', 19, MINT)
    panel.label(786, 245, f'{len(samples)} measured days' if days else '1 measured day', 16, MUTED)
    return panel.render()


def image_agreement(row, image):
    total = max(row['size'], image['size'])
    label = f"{image['equal']:,} of {total:,} bytes at the same offset"
    panel = Panel(202, 'Raw linked file agreement', label, LILAC)
    panel.header('Linked image   /   '+row['label'], day(image['day']))
    panel.label(38, 118, percent(image['equal'], total), 44, INK, 700)
    panel.label(1040, 114, label, 20, MUTED, end=True)
    panel.bar(40, 146, 1000, 16, image['equal'], total, LILAC)
    return panel.render()
