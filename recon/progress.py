"""Refresh independent measurements or reproduce the public dashboard offline."""
from datetime import date, datetime, timezone
from hashlib import sha256
import json
import re

from .util import atomic_bytes, digest


DATA = 'docs/progress/data.json'
PRIMARY = 'bf2-linux-ia32'
START, END = '<!-- progress:start -->', '<!-- progress:end -->'


def commands(parser):
    parser.add_argument('--measure', metavar='PROGRAM', help='refresh one production measurement from local inputs')
    parser.add_argument('--manifest', metavar='FILE', help='production build manifest for --measure')
    parser.add_argument('--study', metavar='REPORT', help='attach a verified isolated batch report to --measure')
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


def check_studies(data):
    fields(data, 'scope compiler study')
    require(data['scope'] == 'isolated')

    def scores(row):
        counters(row, 'symbols exact code_bytes exact_bytes')
        require(row['exact'] <= row['symbols'] and row['exact_bytes'] <= row['code_bytes'])

    study, compiler = data['study'], data['compiler']
    if study is not None:
        fields(study, 'owner variant units classes layout_bytes catalog tables supported_tables type_gates_passed '
                      'methods supported_methods thunks supported_thunks fields supported_fields probes report_sha256')
        require(re.fullmatch('[0-9a-f]{64}', study['report_sha256']) and
                re.fullmatch('[a-z-]+', study['variant']))
        for key in ('methods', 'thunks', 'tables', 'fields'):
            require(number(study[key]) and number(study['supported_'+key]) and study['supported_'+key] <= study[key])
        require(number(study['type_gates_passed']) and study['type_gates_passed'] <= study['tables']
                and number(study['units']) and len(study['classes']) == study['tables'] > 0)
        for row in study['classes']:
            fields(row, 'owner layout_bytes')
            require(re.fullmatch(r'\w+(?:::\w+)*', row['owner']) and number(row['layout_bytes']))
        require(study['classes'][0] == dict(owner=study['owner'], layout_bytes=study['layout_bytes']))
        counters(study['catalog'], 'headers named_tables unique_pairs')
        require(study['catalog']['unique_pairs'] <= study['catalog']['named_tables'])
        scores(study['probes'])
    if compiler is not None:
        fields(compiler, 'experiment settings discovery required holdout status production_validated evidence_sha256')
        require(re.fullmatch('[0-9a-f]{64}', compiler['evidence_sha256']) and
                number(compiler['settings']) and re.fullmatch('[0-9]+', compiler['experiment']))
        for key in ('discovery', 'required', 'holdout'):
            scores(compiler[key])
        require(compiler['status'] in ('validated', 'measured') and number(compiler['production_validated'])
                and compiler['production_validated'] == int(compiler['status'] == 'validated'))
        if compiler['production_validated']:
            require(all(compiler[k]['exact'] == compiler[k]['symbols'] > 0 for k in ('required', 'holdout')))


def point(record):
    m = record['match']
    return dict(day=record['day'], exact=m['bytes']['exact'], functions=m['functions']['exact'],
                units=m['units']['complete'])


def validate(row, record):
    fields(record, 'day judge match studies history')
    m = record['match']
    fields(m, 'program_sha256 authority input heatmap functions units bytes joint vtables')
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
    check_studies(record['studies'])
    prior = ''
    for sample in record['history']:
        fields(sample, 'day exact functions units')
        require(date.fromisoformat(sample['day']).isoformat() == sample['day'] > prior)
        prior = sample['day']
        for key, scope in [('exact', 'bytes'), ('functions', 'functions'), ('units', 'units')]:
            require(number(sample[key]) and sample[key] <= m[scope]['total'])
    require(record['history'] and record['history'][-1] == point(record))


def refresh(config, row, previous, manifest, study, today):
    from . import build, progress_match, progress_studies

    if row['blocker']:
        raise ValueError(row['program']+' '+row['blocker'])
    m = progress_match.measure(config, row['program'], manifest)
    studies = progress_studies.collect(config, row['program'], study)
    retained = []
    for key in ('study', 'compiler'):
        if previous and studies[key] is None and previous['studies'][key] is not None:
            studies[key] = previous['studies'][key]
            retained.append(key)
    record = dict(day=today, judge=build.judge_hash(), match=m, studies=studies)
    history = list(previous['history']) if previous else []
    if history and history[-1]['day'] == today:
        history.pop()
    record['history'] = history+[point(record)]
    validate(row, record)
    return record, retained


def compare_image(original, rebuilt, row, today):
    """Raw byte agreement at identical offsets. No ignored regions or source credit."""
    require(rebuilt.is_file() and not rebuilt.samefile(original), 'supply a separate rebuilt linked file')
    original_hash, rebuilt_hash = sha256(), sha256()
    equal, size = 0, 0
    with original.open('rb') as a, rebuilt.open('rb') as b:
        while True:
            left, right = a.read(1024*1024), b.read(1024*1024)
            if not left and not right:
                break
            original_hash.update(left)
            rebuilt_hash.update(right)
            size += len(right)
            equal += len(left) if left == right else sum(x == y for x, y in zip(left, right))
    require(original_hash.hexdigest() == row['sha256'] and size, 'wrong original or empty linked image')
    return dict(original=row['sha256'], sha256=rebuilt_hash.hexdigest(), size=size, equal=equal, day=today)


def encode(records, images):
    """Keep address bins on one line each for reviewable diffs."""
    data = dict(version=1, records=records, images=images, checksum=digest([records, images]))
    text = json.dumps(data, sort_keys=True, indent=2)
    def cell(match):
        return json.dumps(json.loads(match[0]), sort_keys=True)
    return re.sub(r'\{\s*"exact": \d+,\s*"library": \d+,\s*"near": \d+,\s*"symbols": \d+,'
                  r'\s*"todo": \d+,\s*"total": \d+\s*\}', cell, text)+'\n'


def read(config, inventory):
    path = config.root/DATA
    if not path.exists():
        return {}, {}
    data = json.loads(path.read_bytes())
    fields(data, 'version checksum records images')
    records, images = data['records'], data['images']
    require(data['version'] == 1 and isinstance(records, dict) and records.keys() <= inventory.keys()
            and isinstance(images, dict) and images.keys() <= inventory.keys()
            and data['checksum'] == digest([records, images]), 'invalid dashboard snapshot')
    for program, record in records.items():
        validate(inventory[program], record)
    for program, item in images.items():
        fields(item, 'original sha256 size equal day')
        row = inventory[program]
        require(item['original'] == row['sha256'] and re.fullmatch('[0-9a-f]{64}', item['sha256'])
                and number(item['size']) and item['size'] > 0 and number(item['equal'])
                and item['equal'] <= min(row['size'], item['size'])
                and (item['original'] == item['sha256']) == (item['equal'] == item['size'] == row['size'])
                and date.fromisoformat(item['day']).isoformat() == item['day'])
    return records, images


def replace(text, content):
    require(text.count(START) == text.count(END) == 1 and text.index(START) < text.index(END),
            'expected a single progress block in README.md')
    return text.split(START)[0]+START+'\n'+content.strip()+'\n'+END+text.split(END)[1]


def run(config, args):
    from . import progress_inventory, progress_pages

    require(args.measure or not (args.manifest or args.study), '--manifest and --study require --measure')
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
            images[program] = compare_image(config.original(program), config.path(rebuilt), inventory[program], today)
        if args.measure:
            require(args.measure in inventory, 'unknown reconstruction target')
            previous = records.get(args.measure)
            today = datetime.now(timezone.utc).date().isoformat()
            if args.check and previous:
                today = previous['day']
            records[args.measure], retained = refresh(config, inventory[args.measure], previous,
                                                      args.manifest, args.study, today)
        require(PRIMARY in records, 'missing baseline, run recon progress --measure '+PRIMARY)
    except (KeyError, IndexError, TypeError, AttributeError) as error:
        raise ValueError('malformed dashboard snapshot') from error
    pages, readme = progress_pages.generate(inventory, records, images, PRIMARY)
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
    if not args.check:
        for name in changed:
            atomic_bytes(config.root/name, files[name].encode())
    return dict(mode='check' if args.check else 'render', targets=len(inventory), measured=len(records),
                files=len(files), changed=changed, retained_studies=retained)
