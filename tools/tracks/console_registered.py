#!/usr/bin/env python3
"""[CHOSEN, not recovered] Compare compiled dedicated registrations with the ELF.

The executable dumps metadata from real static constructors, without game startup.
The generated ELF table supplies original TU/list ownership and argument shapes.
Duplicates retain their multiplicity. Inactive and null-object bindings still count.
"""
import argparse
import collections
import csv
import os
from pathlib import Path
import platform
import re
import subprocess

EXCLUDED = {'game.lockFps', 'game.allowToggleFullscreen'}
FIELDS = 'list_tag object member access category kind min max dynamic arguments'.split()


def type_name(value):
    # The ELF shape tracer strips qualification/whitespace, preserving distinct
    # scalar spellings. Reuse that rule rather than assuming aliases are equal.
    return re.sub(r'\b(?:\w+::)+', '', value).replace(' ', '')


def expected(row):
    shape = dict(part.split('=', 1) for part in row['binary_shape'].split('; ') if '=' in part)
    obj, member = row['console_name'].split('.', 1)
    return (row['source_list_tag'], obj, member, row['original_access'],
            row['original_category'], shape['kind'], shape['min'], shape['max'], shape['dynamic'],
            ';'.join(type_name(shape['arg' + str(i)]) for i in range(1, int(shape['max']) + 1)))


def actual(row):
    return (row['list_tag'], row['object'], row['member'],
            *(row[k] for k in ('access', 'category', 'kind', 'min', 'max', 'dynamic')),
            ';'.join(type_name(t) for t in row['arguments'].split(';')))


def compare(rows, manifest):
    wanted = collections.defaultdict(collections.Counter)
    owners = collections.defaultdict(set)
    # Original insertion receivers independently identify a list even when a
    # handwritten source constructor calls an inherited argument helper.
    tags = collections.defaultdict(set)
    def list_key(row):
        match = re.match(r'list (0x[0-9a-f]+)\b', row['list_evidence'])
        return row['tu'], match[1] if match else ''
    for row in rows:
        if row['source_list_tag']:
            tags[list_key(row)].add(row['source_list_tag'])
    for row in rows:
        row = dict(row)
        if not row['source_list_tag'] and len(tags[list_key(row)]) == 1:
            row['source_list_tag'] = next(iter(tags[list_key(row)]))
        if row['console_name'] in EXCLUDED:
            continue
        if not row['source_list_tag']:
            raise ValueError('unresolved ELF/source list: ' + row['console_name'])
        wanted[row['tu']][expected(row)] += 1
        owners[row['source_list_tag']].add(row['tu'])
    observed = collections.defaultdict(collections.Counter)
    for row in manifest:
        if (row['object'] + '.' + row['member']).lower() in {s.lower() for s in EXCLUDED}:
            continue
        tus = owners.get(row['list_tag'], set())
        if len(tus) != 1:
            raise ValueError('ambiguous compiled list ownership: ' + row['list_tag'])
        observed[next(iter(tus))][actual(row)] += 1
    counts, errors = {}, []
    for tu in sorted(wanted.keys() | observed.keys()):
        missing, extra = wanted[tu] - observed[tu], observed[tu] - wanted[tu]
        counts[tu] = (sum(wanted[tu].values()), sum(observed[tu].values()),
                      sum(missing.values()), sum(extra.values()))
        errors += [f'{tu}: {kind} {count} {key}' for kind, diff in (('missing', missing), ('extra', extra))
                   for key, count in sorted(diff.items())]
    return counts, errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bindings', type=Path, default=Path('docs/tracks/bf2/console-bindings.csv'))
    parser.add_argument('--manifest', type=Path, required=True)
    parser.add_argument('--executable', type=Path)
    args = parser.parse_args()
    rows = list(csv.DictReader(args.bindings.open()))
    if args.executable:
        tags = sorted({r['source_list_tag'] for r in rows if r['source_list_tag']})
        command = [str(args.executable.resolve()), '+port', '16890', '+noSound', '1', *tags]
        directory = args.executable.resolve().parent
        env = dict(os.environ, DYLD_LIBRARY_PATH=str(directory / 'bin_macos'))
        if platform.system() == 'Darwin':
            command = ['/usr/bin/sandbox-exec', '-D', 'REFERENCE=' + os.path.expanduser('~/Applications'),
                       '-f', 'Code/Tests/macos_stage1a/offline.sb', *command]
        result = subprocess.run(command, env=env, capture_output=True, text=True)
        if result.returncode:
            print(result.stderr, end='')
            return result.returncode
        args.manifest.write_text('\t'.join(FIELDS) + '\n' + result.stdout)
    manifest = list(csv.DictReader(args.manifest.open(), delimiter='\t'))
    counts, errors = compare(rows, manifest)
    print('original TU | ELF | compiled dedicated | missing | extra')
    for tu, count in counts.items():
        print(tu + ' | ' + ' | '.join(map(str, count)))
    for error in errors:
        print(error)
    return bool(errors)


if __name__ == '__main__':
    raise SystemExit(main())
