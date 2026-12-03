#!/usr/bin/env python3
"""[CHOSEN, not recovered] Compare compiled dedicated registrations with the ELF.

The executable dumps metadata from real static constructors, without game startup.
The generated ELF table supplies original TU/list ownership and argument shapes.
Duplicates retain their multiplicity. Inactive and null-object bindings still count.
"""
import argparse
import bisect
import collections
import csv
import os
from pathlib import Path
import platform
import re
import subprocess

EXCLUDED = {'game.lockFps', 'game.allowToggleFullscreen'}
FIELDS = 'list_tag object member access category kind min max dynamic arguments'.split()


def moves(sequence):
    """Minimum removals/reinsertions to sort unique registration ranks (n - LIS)."""
    tails = []
    for value in sequence:
        index = bisect.bisect_left(tails, value)
        if index == len(tails):
            tails.append(value)
        else:
            tails[index] = value
    return len(sequence) - len(tails)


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


def compare_order(rows, manifest):
    """Compare each original list in instance-address order, retaining duplicates.

    Source TUs can be split across files, so executable order is authoritative.
    Separate lists in one original TU have independent insertion orders.
    """
    groups = collections.defaultdict(list)
    tags = collections.defaultdict(set)
    for row in rows:
        key = (row['tu'], re.match(r'list (0x[0-9a-f]+)\b', row['list_evidence'])[1])
        groups[key].append(row)
        if row['source_list_tag']:
            tags[key].add(row['source_list_tag'])
    observed = collections.defaultdict(list)
    for row in manifest:
        name = row['object'] + '.' + row['member']
        if name.lower() not in {s.lower() for s in EXCLUDED}:
            observed[row['list_tag']].append(name)
    counts, errors = {}, []
    for key, bindings in sorted(groups.items()):
        if len(tags[key]) != 1:
            raise ValueError('ambiguous ELF/source list: ' + repr(key))
        tag = next(iter(tags[key]))
        wanted = [r['console_name'] for r in sorted(bindings, key=lambda r: int(r['instance'], 16))
                  if r['console_name'] not in EXCLUDED]
        actual_names = observed[tag]
        # Console object spelling is case-insensitive; member spelling is not.
        normal = lambda name: (name.split('.', 1)[0].lower(), name.split('.', 1)[1])
        mismatches = sum(normal(a) != normal(b) for a, b in zip(wanted, actual_names))
        mismatches += abs(len(wanted) - len(actual_names))
        # Equal spellings retain occurrence order; missing/extra rows are
        # reported by compare() and cannot be assigned an invented ELF rank.
        ranks = collections.defaultdict(collections.deque)
        for index, name in enumerate(wanted):
            ranks[normal(name)].append(index)
        sequence = []
        for name in actual_names:
            if ranks[normal(name)]:
                sequence.append(ranks[normal(name)].popleft())
        counts[key] = (len(wanted), len(actual_names), mismatches, moves(sequence))
        if mismatches:
            errors.append(f'{key[0]} {key[1]} ({tag}): {mismatches} order positions differ; '
                          f'ELF={wanted!r}; compiled={actual_names!r}')
    return counts, errors


def compare_source_order(rows):
    """Static fallback: prove only ordering within each reconstructed source file.

    This cannot establish link order between files or execute static constructors.
    Rows without a unique source declaration remain explicitly unverified.
    """
    groups = collections.defaultdict(list)
    for row in rows:
        if row['console_name'] not in EXCLUDED:
            address = re.match(r'list (0x[0-9a-f]+)\b', row.get('list_evidence', ''))
            groups[row['tu'], address[1] if address else '', row['file']].append(row)
    counts = collections.defaultdict(lambda: [0, 0, 0, 0])
    errors = []
    for (tu, address, path), bindings in sorted(groups.items()):
        counts[tu][0] += len(bindings)
        bindings = [dict(r) for r in bindings]
        for row in bindings:
            # Legacy handwritten locators name the class definition. Order is
            # determined by the unique variable declaration, never that class.
            if row.get('macro', '').startswith('handwritten '):
                cls = row['macro'].split(' ', 1)[1]
                raw = Path(path).read_text()
                sites = list(re.finditer(r'\b' + re.escape(cls)
                    + r'(?:<[^;{}]+>)?\s+\w+\s*(?:\([^;{}]*\))?\s*;', raw))
                lines = [str(raw.count('\n', 0, site.start()) + 1) for site in sites]
                row['line'] = row['line'] if row['line'] in lines else lines[0] if len(lines) == 1 else ''
        declarations = [r.get('line', '') for r in bindings]
        if not path or any(not d.isdecimal() for d in declarations) or len(set(declarations)) != len(declarations):
            counts[tu][2] += len(bindings)
            continue
        original = [r['instance'] for r in sorted(bindings, key=lambda r: int(r['instance'], 16))]
        source = [r['instance'] for r in sorted(bindings, key=lambda r: int(r['line']))]
        differences = sum(a != b for a, b in zip(original, source))
        counts[tu][1] += differences
        ranks = {value: index for index, value in enumerate(original)}
        counts[tu][3] += moves([ranks[value] for value in source])
        if differences:
            errors.append(f'{tu} ({path}): {differences} within-file order positions differ')
    return dict(sorted(counts.items())), errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bindings', type=Path, default=Path('docs/tracks/bf2/console-bindings.csv'))
    parser.add_argument('--manifest', type=Path)
    parser.add_argument('--executable', type=Path)
    parser.add_argument('--source-order', action='store_true',
                        help='static within-file comparison only; cross-file order remains unverified')
    args = parser.parse_args()
    rows = list(csv.DictReader(args.bindings.open()))
    if args.source_order:
        counts, errors = compare_source_order(rows)
        print('original TU | ELF bindings | within-file order differences | unverified bindings | n - LIS')
        for tu, count in counts.items():
            print(tu + ' | ' + ' | '.join(map(str, count)))
        for error in errors:
            print(error)
        return bool(errors)
    if args.manifest is None:
        parser.error('--manifest is required unless --source-order is used')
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
    orders, order_errors = compare_order(rows, manifest)
    print('original TU | list | ELF | compiled dedicated | order differences | n - LIS')
    for (tu, address), count in orders.items():
        print(tu + ' | ' + address + ' | ' + ' | '.join(map(str, count)))
    for error in order_errors:
        print(error)
    errors += order_errors
    return bool(errors)


if __name__ == '__main__':
    raise SystemExit(main())
