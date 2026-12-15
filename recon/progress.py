"""Refresh independent measurements or reproduce the public dashboard offline."""
from datetime import date, datetime, timezone
import json
import re

from . import progress_images
from .util import atomic_bytes, digest


DATA = 'docs/progress/data.json'
START, END = '<!-- progress:start -->', '<!-- progress:end -->'


def commands(parser):
    parser.add_argument('--measure', metavar='PROGRAM', help='refresh one production measurement from local inputs')
    parser.add_argument('--manifest', metavar='FILE', help='production build manifest for --measure')
    parser.add_argument('--image', nargs=2, metavar=('PROGRAM', 'FILE'), help='compare raw bytes of a rebuilt linked file')
    parser.add_argument('--check', action='store_true', help='compare generated files without writing them')


def require(condition, message='inconsistent progress data'):
    if not condition:
        raise ValueError(message)


def fields(data, keys):
    require(isinstance(data, dict) and set(data) == set(keys.split()))


def number(n):
    return type(n) is int and n >= 0


def counters(group, keys):
    fields(group, keys)
    require(all(map(number, group.values())))


def check_compiler(compiler):
    if compiler is None:
        return
    fields(compiler, 'experiment settings discovery required holdout status production_validated evidence_sha256')
    require(re.fullmatch('[0-9a-f]{64}', compiler['evidence_sha256']) and
            number(compiler['settings']) and re.fullmatch('[0-9]+', compiler['experiment']))
    for key in ('discovery', 'required', 'holdout'):
        row = compiler[key]
        counters(row, 'symbols exact code_bytes exact_bytes')
        require(row['exact'] <= row['symbols'] and row['exact_bytes'] <= row['code_bytes'])
    require(compiler['status'] in ('validated', 'measured') and number(compiler['production_validated'])
            and compiler['production_validated'] == int(compiler['status'] == 'validated'))
    if compiler['production_validated']:
        require(all(compiler[k]['exact'] == compiler[k]['symbols'] > 0 for k in ('required', 'holdout')))


def point(record):
    m = record['match']
    return dict(day=record['day'], exact=m['bytes']['exact'], near=m['bytes']['near'],
                functions=m['functions']['exact'], units=m['units']['complete'])


def validate(row, record):
    fields(record, 'day judge match compiler history')
    m = record['match']
    # Older public snapshots lack the intersection of unit verdicts and
    # exact functions. Preserve those readings until the program is measured.
    optional = ' partial_units' if 'partial_units' in m else ''
    fields(m, 'program_sha256 authority input heatmap regions functions units bytes joint vtables'+optional)
    require(m['program_sha256'] == row['sha256'] and not row['blocker'],
            'measurement differs from the checked target inventory')
    require(re.fullmatch('[0-9a-f]{64}', record['judge']) and m['authority'] == 'match.all'
            and m['input'] in ('no-source', 'manifest'))
    for key in ('functions', 'bytes', 'units'):
        group = m[key]
        names = 'complete different unverified failed no_source library' if key == 'units' else 'exact near todo library'
        counters(group, 'total '+names)
        require(sum(group.values()) == 2*group['total'])
    require(m['functions']['total'] == row['function_symbols_total'] and m['bytes']['total'] == row['unique_code_bytes'])
    if 'partial_units' in m:
        partial = m['partial_units']
        require(number(partial) and partial <= m['functions']['exact']
                and partial <= m['units']['different'] + m['units']['unverified'])
    if m['input'] == 'no-source':
        require(m['units']['no_source'] == m['units']['total'] and
                all(m[k]['todo'] == m[k]['total'] for k in ('functions', 'bytes')))
    fields(m['joint'], 'state uncovered')
    require(m['joint']['state'] in ('open', 'partial', 'closed') and number(m['joint']['uncovered']))
    if m['vtables'] is not None:
        fields(m['vtables'], 'total exact')
        require(number(m['vtables']['total']) and m['vtables']['exact'] is None)
    require(len(m['heatmap']) == 256)
    for bin_ in m['heatmap']:
        counters(bin_, 'total symbols exact near todo library')
        require(sum(bin_.values())-bin_['symbols'] == 2*bin_['total'])
    for key, amount in dict(m['bytes'], symbols=m['functions']['total']).items():
        require(sum(cell[key] for cell in m['heatmap']) == amount)
    if m['regions'] is not None:
        require(len(m['regions']) == 128)
        for cell in m['regions']:
            counters(cell, 'total exact near library todo unattributed')
            require(sum(cell.values()) == 2*cell['total'])
        size = row['code_section_bytes']
        expected = dict(m['bytes'], total=size, unattributed=size-m['bytes']['total'])
        for key, amount in expected.items():
            require(sum(cell[key] for cell in m['regions']) == amount)
    check_compiler(record['compiler'])
    prior = ''
    for sample in record['history']:
        fields(sample, 'day exact near functions units')
        require(date.fromisoformat(sample['day']).isoformat() == sample['day'] > prior)
        prior = sample['day']
        for key, scope in [('exact', 'bytes'), ('functions', 'functions'), ('units', 'units')]:
            require(number(sample[key]) and sample[key] <= m[scope]['total'])
        require(sample['near'] is None or (number(sample['near']) and
                sample['exact'] + sample['near'] <= m['bytes']['total']))
    require(record['history'] and record['history'][-1] == point(record))


def refresh(config, row, previous, manifest, today):
    from . import build, progress_match, progress_studies

    if row['blocker']:
        raise ValueError(row['program']+' '+row['blocker'])
    m = progress_match.measure(config, row['program'], manifest)
    compiler = progress_studies.collect(config, row['program'])
    retained = []
    if compiler is None and previous and previous['compiler'] is not None:
        compiler = previous['compiler']
        retained.append('compiler')
    record = dict(day=today, judge=build.judge_hash(), match=m, compiler=compiler)
    history = list(previous['history']) if previous else []
    if history and history[-1]['day'] == today:
        history.pop()
    record['history'] = history+[point(record)]
    validate(row, record)
    return record, retained


def encode(records, images):
    """Keep address bins on one line each for reviewable diffs."""
    data = dict(version=3, records=records, images=images, checksum=digest([records, images]))
    text = json.dumps(data, sort_keys=True, indent=2)
    def cell(match):
        return json.dumps(json.loads(match[0]), sort_keys=True)
    return re.sub(r'\{\s*"exact": \d+,\s*"library": \d+,\s*"near": \d+,(?:\s*"symbols": \d+,)?'
                  r'\s*"todo": \d+,\s*"total": \d+(?:,\s*"unattributed": \d+)?\s*\}', cell, text)+'\n'


def read(config, inventory):
    path = config.root/DATA
    if not path.exists():
        return {}, {}
    data = json.loads(path.read_bytes())
    fields(data, 'version checksum records images')
    records, images = data['records'], data['images']
    require(type(data['version']) is int and data['version'] in (1, 2, 3) and isinstance(records, dict) and records.keys() <= inventory.keys()
            and isinstance(images, dict) and images.keys() <= inventory.keys()
            and data['checksum'] == digest([records, images]), 'invalid dashboard snapshot')
    for program, record in records.items():
        if data['version'] == 1:
            # Preserve historical measurements while dropping all class-level samples.
            fields(record, 'day judge match studies history')
            record['compiler'] = record.pop('studies')['compiler']
        if data['version'] < 3:
            # Function totals alone cannot reconstruct addresses or prior inexact counts.
            record['match'].setdefault('regions', None)
            for point_ in record['history']:
                point_['near'] = record['match']['bytes']['near'] if point_['day'] == record['day'] else None
        validate(inventory[program], record)
    for program, item in images.items():
        row = inventory[program]
        if data['version'] < 3:
            fields(item, 'original sha256 size equal day')
            item['sections'] = [dict(name='Other file bytes', total=row['size'], equal=item['equal'])]
        progress_images.validate(row, item)
    return records, images


def replace(text, content):
    require(text.count(START) == text.count(END) == 1 and text.index(START) < text.index(END),
            'expected a single progress block in README.md')
    return text.split(START)[0]+START+'\n'+content.strip()+'\n'+END+text.split(END)[1]


def run(config, args, *, publish=None):
    from . import progress_inventory, progress_pages

    require(args.measure or not args.manifest, '--manifest requires --measure')
    inventory = {row['program']: row for row in progress_inventory.inventory(config)}
    retained = []
    try:
        records, images = read(config, inventory)
        if args.image:
            program, rebuilt = args.image
            require(program in inventory, 'unknown image target')
            today = datetime.now(timezone.utc).date().isoformat()
            if args.check and program in images:
                today = images[program]['day']
            images[program] = progress_images.compare_image(
                config.original(program), config.path(rebuilt), inventory[program], today)
        if args.measure:
            require(args.measure in inventory, 'unknown reconstruction target')
            previous = records.get(args.measure)
            today = datetime.now(timezone.utc).date().isoformat()
            if args.check and previous:
                today = previous['day']
            records[args.measure], retained = refresh(config, inventory[args.measure], previous,
                                                      args.manifest, today)
        require(records, 'missing baseline, run recon progress --measure PROGRAM')
    except (KeyError, IndexError, TypeError, AttributeError) as error:
        raise ValueError('malformed dashboard snapshot') from error
    pages, readme = progress_pages.generate(inventory, records, images)
    files = {'docs/progress/'+name: text for name, text in pages.items()}
    files[DATA] = encode(records, images)
    files['README.md'] = replace((config.root/'README.md').read_bytes().decode(), readme)
    changed = []
    for name, text in files.items():
        path = config.root/name
        require(path.resolve() == path and not path.is_symlink() and path.is_relative_to(config.root),
                'linked dashboard output')
        if not path.exists() or path.read_bytes() != text.encode():
            changed.append(name)
    if not args.check and publish is not None:
        publish({name: files[name].encode() for name in changed})
    elif not args.check:
        for name in changed:
            atomic_bytes(config.root/name, files[name].encode())
    return dict(mode='check' if args.check else 'render', targets=len(inventory), measured=len(records),
                files=len(files), changed=changed, retained_studies=retained)
