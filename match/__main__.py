import argparse
import json
import sys
from pathlib import Path
from .unit import compare_unit, render
from .ownership import check_boundaries
from . import ELF, Unusable, compare


def main(argv=None):
    parser = argparse.ArgumentParser(prog='match')
    commands = parser.add_subparsers(dest='command', required=True)
    all_parser = commands.add_parser('all')
    all_parser.add_argument('--program', required=True)
    all_parser.add_argument('--manifest', required=True)
    all_parser.add_argument('--ledger')
    all_parser.add_argument('--units')
    all_parser.add_argument('--progress')
    all_parser.add_argument('--check', action='store_true')
    all_parser.add_argument('--json', action='store_true')
    sub = commands.add_parser('function')
    sub.add_argument('--program', required=True)
    sub.add_argument('--object', required=True)
    evidence = sub.add_mutually_exclusive_group()
    evidence.add_argument('--pdb', help='matching PE32 symbol database')
    evidence.add_argument('--hints', help='provisional PE32 location hints for diagnostics only')
    sub.add_argument('--file-record', type=int, metavar='N',
                     help='program STT_FILE symbol-table index (unit_index from the symbol stage)')
    selection = sub.add_mutually_exclusive_group(required=True)
    selection.add_argument('--name')
    selection.add_argument('--all', action='store_true')
    sub.add_argument('--json', action='store_true')
    unit = commands.add_parser('unit')
    unit.add_argument('--program', required=True)
    unit.add_argument('--object', required=True)
    unit.add_argument('--file-record', type=int, required=True, metavar='N')
    unit.add_argument('--runtime', metavar='UNIT=FILE', help='startup object with its original file-record index')
    unit.add_argument('--json', action='store_true')
    unit.add_argument('--report', metavar='FILE')
    boundaries = commands.add_parser('boundaries')
    boundaries.add_argument('--program', required=True)
    boundaries.add_argument('--all-units', action='store_true')
    boundaries.add_argument('--json', action='store_true')
    boundaries.add_argument('--object', action='append', default=[], metavar='UNIT=FILE',
                            help='object judged for a report, keyed by program file-record index')
    boundaries.add_argument('--other', action='append', default=[], metavar='OBJECT',
                            help='explicit non-unit relocatable input to locate and compare')
    boundaries.add_argument('reports', nargs='+')
    args = parser.parse_args(argv)
    try:
        if args.command == 'all':
            if args.check and (not args.ledger or not args.units):
                raise Unusable('--check requires --ledger and --units')
            from .all import run
            return run(args)
        if args.command == 'boundaries':
            reports = []
            total = 0
            for file in args.reports:
                with Path(file).open('rb') as stream:
                    data = stream.read(16*1024*1024+1)
                if len(data) > 16*1024*1024:
                    raise Unusable('boundary report byte bound exceeded')
                total += len(data)
                if total > 256*1024*1024:
                    raise Unusable('boundary reports total byte bound exceeded')
                reports.append(json.loads(data))
            objects = {} if args.object else None
            for value in args.object:
                unit, separator, file = value.partition('=')
                if not separator or not unit.isdecimal() or int(unit) in objects:
                    raise Unusable('object requires a distinct UNIT=FILE (file-record index)')
                objects[int(unit)] = ELF.read(file)
            result, code = check_boundaries(ELF.read(args.program), reports, all_units=args.all_units, objects=objects,
                                            others=[ELF.read(file) for file in args.other])
            if args.json:
                print(json.dumps(result, sort_keys=True, indent=2))
            else:
                suffix = f", {result['open_ends']} open ends" if result['open_ends'] else ''
                print('boundaries: '+result['state']+suffix)
                if not result['objects_checked']:
                    print('Reports were not checked against objects.')
                made = result['linker_made']
                print(f"linker-made: {made['count']}; "+', '.join(made['names']))
                for row in result['appended_symbols']:
                    print(f"appended {row['symbol']['name']}: {row['state']}")
                for row in result['gaps']:
                    gap = row['gap']
                    print(f"section {gap['section']} {gap['first']['name']}..{gap['last']['name']}: {row['state']}; "
                          f"unclaimed {', '.join(row['unclaimed'])}; overlapping {', '.join(row['overlapping'])}"+
                          ('; invalid claim order' if row['invalid_claim'] else ''))
                for row in result['contributions']:
                    if 'section' in row:
                        print(f"section {row['name']} 0x{row['start']:x}..0x{row['end']:x}: {row['state']}"+
                              ('; '+row['reason'] if row.get('reason') else '')+
                              ('; first symbol '+row['symbol'] if 'symbol' in row else ''))
                    else:
                        print(f"{row.get('input_name', 'other '+str(row.get('other', '?')))}: {row['state']}; {row['reason']}")
                for row in result['coverage']:
                    label = (f"file record {row['index']} {row['name']}" if 'index' in row else
                             'symbol '+row['symbol']['name'])
                    print(f"{label}: {row['state']}; {row['reason']}")
                for row in result['reports']:
                    print(f"report {row.get('unit', '')}: {row['state']}; {row['reason']}")
                for proof in result['discarded']:
                    print(f"discarded {proof['symbol']['name']} in {proof['unit']}, kept by {proof['owner']}, "
                          f"{proof['literal']['size']} shared string bytes, {len(proof['extents'])} extent exclusions")
                for row in result['weak_symbols']:
                    print(f"kept weak {row['symbol']['name']}: {row['state']}")
            return code
        if args.command == 'unit':
            runtime = None
            if args.runtime is not None:
                index, separator, file = args.runtime.partition('=')
                if not separator or not index.isdecimal() or int(index) == args.file_record or not file:
                    raise Unusable('runtime requires a distinct UNIT=FILE (file-record index)')
                runtime = int(index), ELF.read(file)
            result, code = compare_unit(ELF.read(args.program), ELF.read(args.object),
                                        file_record=args.file_record, runtime=runtime)
            report = render(result)
            if args.report:
                inputs = [args.program, args.object] + ([file] if runtime else [])
                if Path(args.report).resolve() in [Path(i).resolve() for i in inputs]:
                    raise Unusable('report must not replace an input')
                Path(args.report).write_text(json.dumps(result, sort_keys=True, indent=2)+'\n' if args.json else report,
                                            encoding='utf-8', newline='\n')
            print(json.dumps(result, sort_keys=True, indent=2) if args.json else report, end='\n' if args.json else '')
            return code
        with Path(args.program).open('rb') as stream:
            windows = stream.read(2) == b'MZ'
        if windows:
            from .coff import COFF
            from .elf import MAX_FILE
            from .pe import PE
            from .windows import MAX_HINTS, compare as compare_windows, render as render_windows
            if args.file_record is not None:
                raise Unusable('--file-record requires ELF')
            inputs = {}
            for key, path, bound in [('pdb', args.pdb, MAX_FILE), ('hints', args.hints, MAX_HINTS)]:
                if path is not None:
                    with Path(path).open('rb') as stream:
                        inputs[key] = stream.read(bound+1)
            rows, code = compare_windows(PE.read(args.program), COFF.read(args.object),
                                         name=args.name, all_functions=args.all, **inputs)
            print(json.dumps(rows, sort_keys=True, indent=2) if args.json else '\n'.join(render_windows(rows)))
            return code
        if args.pdb is not None or args.hints is not None:
            raise Unusable('--pdb and --hints require a PE32 image')
        rows, code = compare(ELF.read(args.program), ELF.read(args.object), name=args.name,
                             all_functions=args.all, file_record=args.file_record)
        if args.json:
            print(json.dumps(rows, sort_keys=True, indent=2))
        else:
            for r in rows:
                print(f"{r['name']}: {r['state']} {r['percentage']:.2f}%; sizes {r['original_size']}/{r['candidate_size']}; "
                      f"plain differences {r['differing_plain_bytes']}; first {r['first_differing_offset']}; "
                      f"relocation differences {len(r['differing_relocations'])}"+
                      ('; '+r['reason'] if 'reason' in r else ''))
                for f in r['differing_relocations']:
                    print(f"  +0x{f['offset']:x} {f['kind']}: {f['candidate_target']} -> {f['original_target']} ({f['state']})")
                for data in r['data_ranges']:
                    for f in data.get('relocation_fields', []):
                        if f['state'] != 'equal':
                            print(f"  data {data['section']}+0x{data['offset']+f['offset']:x} {f['kind']}: "
                                  f"{f['candidate_target']} -> {f['original_target']} ({f['state']})")
        return code
    except (Unusable, OSError, ValueError, RecursionError) as error:
        print('match: '+str(error).replace('\n', ' ').replace('\r', ' '), file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
