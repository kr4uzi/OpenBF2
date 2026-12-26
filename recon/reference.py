"""Read-only reference checkout and conservative source hints."""
from .output import status as print
import subprocess
from . import programs
from .config import ReconError


def git(root, *args):
    proc = subprocess.run([programs.path('git'), '-C', str(root), *args], capture_output=True, text=True)
    if proc.returncode:
        raise ReconError(f"git {' '.join(args)}: {proc.stderr.strip()}")
    return proc.stdout.strip()


def setup(config, update=False):
    commit = config.data['reference']['commit']
    if not commit:
        raise ReconError('reference.commit: missing')
    wanted = git(config.root, 'rev-parse', '--verify', commit + '^{commit}')
    registered = git(config.root, 'worktree', 'list', '--porcelain')
    ref = config.reference
    if ref == config.root or config.root not in ref.parents:
        raise ReconError('reference.path: must be a subdirectory of the root')
    if ref.exists():
        if not (ref / '.git').is_file():
            raise ReconError(f'reference.path: {ref} is not a linked worktree')
        if f'worktree {ref}\n' not in registered + '\n':
            raise ReconError(f'reference.path: {ref} is not a worktree of this repository')
        actual = git(ref, 'rev-parse', 'HEAD')
        if actual != wanted:
            if not update:
                raise ReconError(f'reference commit is {actual}; configured {wanted}; use --update')
            if git(ref, 'status', '--porcelain'):
                raise ReconError(f'reference {ref} has changes; refusing update')
            git(ref, 'checkout', '--detach', wanted)
    else:
        git(config.root, 'worktree', 'add', '--detach', str(ref), wanted)
    print(f'reference: {wanted} at {ref}')

import csv
import json
from .output import status as print
from pathlib import Path
import re
from .source import definitions, locate
from .util import digest, file_hash


REQUIRED = ('srv/ledger.csv', 'client/bodies.csv', 'rend/attribution.csv')
ALIASES = {'bf2': 'bf2-linux-ia32', 'BF2.exe': 'bf2-client', 'Bf2_w32ded.exe': 'bf2-w32ded',
           'libaidll.so': 'aidll-linux-ia32', 'RendDX9.dll': 'rend-dx9'}


def table_paths(config):
    folder = config.reference / 'docs' / 'tracks'
    for name in REQUIRED:
        if not (folder / name).is_file():
            raise ReconError(f'reference index: missing input {folder / name}; run setup --only ref')
    return sorted(set([folder / n for n in REQUIRED] + list(folder.glob('*/ledger.csv'))))


def entries(config):
    base = config.reference
    result = set()
    checked = set()
    base_resolved = base.resolve()
    for path in table_paths(config):
        with path.open(newline='', encoding='utf-8') as stream:
            reader = csv.DictReader(stream)
            required = {'address', 'our_definition'} if path.name == 'attribution.csv' else {'image', 'address', 'symbol', 'file'}
            if not required.issubset(reader.fieldnames or []):
                raise ReconError(f'reference table {path}: missing columns {sorted(required - set(reader.fieldnames or []))}')
            for row in reader:
                address = row['address']
                try:
                    address = f'0x{int(address, 16):x}'
                except ValueError as error:
                    raise ReconError(f'reference table {path}: invalid address {address}') from error
                if path.name == 'attribution.csv':
                    program = 'rend-dx9'
                    explicit = row['our_definition']
                    match = re.match(r'([^\s:]+):\d+\s+(.+)', explicit)
                    symbol = match.group(2) if match else ''
                    try:
                        evidence = json.loads(row['evidence'])
                    except (ValueError, KeyError) as error:
                        raise ReconError(f'reference table {path}: invalid evidence') from error
                    files = [match.group(1)] if match else []
                    probable = evidence.get('probable_file', '')
                    if probable and probable != '(unknown)':
                        files.append(probable)
                else:
                    program = ALIASES.get(row['image'], row['image'])
                    symbol = row['symbol']
                    files = row['file'].split('|') if row['file'] else []
                for file in files:
                    if file not in checked:
                        candidate = (base / file).resolve()
                        if base_resolved not in candidate.parents:
                            raise ReconError(f'reference table {path}: file escapes reference: {file}')
                        checked.add(file)
                    result.add((program, address, symbol, file, str(path.relative_to(base))))
    return sorted(result)


def index_inputs(config):
    if (config.reference / '.git').exists():
        actual = git(config.reference, 'rev-parse', 'HEAD')
        wanted = git(config.root, 'rev-parse', '--verify', config.data['reference']['commit'] + '^{commit}')
        if actual != wanted:
            raise ReconError(f'reference checkout is {actual}; configured {wanted}; run setup --only ref --update')
    rows = entries(config)
    files = sorted({r[3] for r in rows})
    return {'commit': config.data['reference']['commit'],
            'tables': {str(p.relative_to(config.reference)): file_hash(p) for p in table_paths(config)},
            'sources': {f: file_hash(config.reference / f) if (config.reference / f).is_file() else 'missing' for f in files}}


def build_index(config, state):
    rows = entries(config)
    sources = {}
    output = []
    for program, address, symbol, file, evidence in rows:
        if file not in sources:
            path = config.reference / file
            sources[file] = definitions(path.read_text(encoding='utf-8', errors='replace')) if path.is_file() else {}
        start, end = locate(sources[file], symbol)
        output.append((program, address, symbol, file, start, end, evidence))
    with state.transaction():
        state.db.execute('DELETE FROM reference_entries')
        state.db.executemany('INSERT OR IGNORE INTO reference_entries VALUES(?,?,?,?,?,?,?)', output)
    counts = [dict(r) for r in state.db.execute('SELECT program, COUNT(DISTINCT address) AS with_file, '
                                              'COUNT(DISTINCT CASE WHEN start IS NOT NULL THEN address END) AS with_body '
                                              'FROM reference_entries GROUP BY program ORDER BY program')]
    # The index itself is disposable; the source tables remain its complete input.
    return counts


def ensure_index(config, state):
    inputs = digest(index_inputs(config))
    if not state.stage_finished('reference', inputs):
        state.stage_start('reference', inputs)
        try:
            counts = build_index(config, state)
        except Exception as error:
            state.stage_end('reference', 'failed', str(error))
            raise
        state.stage_end('reference', detail=json.dumps(counts, sort_keys=True))


def query(config, state, value, program=None):
    if not value.strip():
        raise ReconError('ref: query must not be empty')
    ensure_index(config, state)
    try:
        address = f'0x{int(value, 16):x}'
    except ValueError:
        address = ''
    sql = 'SELECT * FROM reference_entries WHERE (address=? OR symbol=? OR instr(symbol,?)>0)'
    args = [address, value, value]
    if program:
        sql += ' AND program=?'
        args.append(ALIASES.get(program, program))
    rows = state.db.execute(sql + ' ORDER BY program,address,file,symbol', args).fetchall()
    print('hint, unverified')
    if not rows:
        print(f'no reference entry for {value}')
    for row in rows:
        heading = f"{row['program']} {row['address']} {row['symbol']}: {row['file']}"
        if row['start'] is None:
            detail = 'definition not located' if (config.reference / row['file']).is_file() else 'source file missing; definition not located'
            print(heading + f' ({detail})')
        else:
            print(heading + f":{row['start']}-{row['end']}")
            lines = (config.reference / row['file']).read_text(encoding='utf-8', errors='replace').splitlines()
            print('\n'.join(lines[row['start'] - 1:row['end']]))
    return bool(rows)
