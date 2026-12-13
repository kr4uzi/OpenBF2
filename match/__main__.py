import argparse
import json
import sys
from . import ELF, Unusable, compare


def main(argv=None):
    parser = argparse.ArgumentParser(prog='match')
    sub = parser.add_subparsers(dest='command', required=True).add_parser('function')
    sub.add_argument('--program', required=True)
    sub.add_argument('--object', required=True)
    sub.add_argument('--file-record', type=int, metavar='N',
                     help='program STT_FILE symbol-table index (unit_index from the symbol stage)')
    selection = sub.add_mutually_exclusive_group(required=True)
    selection.add_argument('--name')
    selection.add_argument('--all', action='store_true')
    sub.add_argument('--json', action='store_true')
    args = parser.parse_args(argv)
    try:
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
    except (Unusable, OSError, ValueError) as error:
        print('match: '+str(error).replace('\n', ' ').replace('\r', ' '), file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
