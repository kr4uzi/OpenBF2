from .output import status as print
import argparse
from pathlib import Path
import sqlite3
import sys
from .config import Config, ReconError
from .identify import identify, identify_program
from .journal import run_lock
from .lifetime import command_signals, CommandInterrupted
from .reference import query, setup
from .runner import Runner
from .state import State
from .stages import registered
from .util import dumps
from . import toolchains


def parser():
    p = argparse.ArgumentParser(prog='recon')
    p.add_argument('--root', default='.', help='folder containing recon.toml')
    commands = p.add_subparsers(dest='command', required=True)
    for name in ('config', 'status'):
        commands.add_parser(name)
    setup_parser = commands.add_parser('setup')
    setup_parser.add_argument('--only', required=True, choices=['ref', 'toolchains'])
    setup_parser.add_argument('--update', action='store_true')
    setup_parser.add_argument('--name')
    setup_parser.add_argument('--resolve', action='store_true')
    tc = commands.add_parser('toolchain')
    actions = tc.add_subparsers(dest='toolchain_action', required=True)
    tc_run = actions.add_parser('run')
    tc_run.add_argument('--work', help='writable work folder (default: fresh folder under cache/work/)')
    tc_run.add_argument('name')
    tc_run.add_argument('argv', nargs=argparse.REMAINDER)
    tc_prove = actions.add_parser('prove')
    tc_prove.add_argument('name')
    ref = commands.add_parser('ref')
    ref.add_argument('query')
    ref.add_argument('--program')
    ident = commands.add_parser('identify')
    ident.add_argument('file', nargs='?')
    ident.add_argument('--program')
    ident.add_argument('--json', action='store_true')
    ident.add_argument('--units', action='store_true', help='include ordered ELF unit evidence, without compiler attribution')
    for name in ('inventory', 'symbols'):
        sub = commands.add_parser(name)
        sub.add_argument('--json', action='store_true')
        if name == 'inventory':
            sub.add_argument('--update', action='store_true', help='replace the checked inventory reference')
    run = commands.add_parser('run')
    run.add_argument('--test-mode', action='store_true', help=argparse.SUPPRESS)
    # Accept root on either side of the command without replacing the global value.
    for sub in commands.choices.values():
        sub.add_argument('--root', default=argparse.SUPPRESS, help=argparse.SUPPRESS)
    for sub in actions.choices.values():
        sub.add_argument('--root', default=argparse.SUPPRESS, help=argparse.SUPPRESS)
    return p


def main(argv=None):
    args = parser().parse_args(argv)
    try:
        config = Config(args.root)
        if args.command == 'config':
            print(dumps(config.data), end='')
        elif args.command == 'setup':
            with command_signals(), run_lock(config.root):
                if args.only == 'toolchains':
                    if args.update: raise ReconError('--update is only for setup --only ref')
                    toolchains.setup(config, args.name, resolve_pending=args.resolve)
                else:
                    if args.name or args.resolve: raise ReconError('--name and --resolve are only for toolchains')
                    setup(config, args.update)
        elif args.command == 'toolchain':
            with command_signals():
                if args.toolchain_action == 'run':
                    command = args.argv[1:] if args.argv[:1] == ['--'] else args.argv
                    status = toolchains.run(config, args.name, command, work=args.work).returncode
                    return status if status >= 0 else 128-status
                with run_lock(config.root):
                    return toolchains.prove(config, args.name)
        elif args.command == 'identify':
            if bool(args.file) == bool(args.program):
                raise ReconError('identify: supply exactly one file or --program')
            if args.program:
                with run_lock(config.root):
                    result = identify_program(config, args.program, args.units)
            else:
                result = identify(config.path(args.file), args.units)
            if args.json:
                print(dumps(result), end='')
            else:
                print(f"{args.program or args.file}: {result['format']} {result['bits']}-bit")
                for key, value in sorted(result.items()):
                    print(f'{key}: {dumps(value).strip()}')
        elif args.command in ('inventory', 'symbols'):
            from . import inventory, symbols
            failed = False
            with command_signals(), run_lock(config.root):
                try:
                    result = inventory.inventory(config, update=args.update) if args.command == 'inventory' else symbols.symbols(config)
                except inventory.InventoryError as error:
                    result, failed = error.report, True
            if args.json:
                print(dumps(result), end='')
            elif args.command == 'inventory':
                print(f'inventory: {result["files"]} files; {result["unclassified"]} unclassified')
                for name in result['unconfigured_reconstruct']:
                    print('reconstruct, not configured: '+name)
                if not result['reference_exists']:
                    print('inventory reference does not exist; inventory --update creates it')
                if result['updated']:
                    print('inventory reference updated')
                for note in result['library_differences']:
                    print('library_differences (note): '+note)
                for problem in result['problems']:
                    print(problem)
            else:
                for name, count in result.items():
                    print(f'{name}: {count} function symbols')
            return 2 if failed else 0
        elif args.command == 'run':
            return Runner(config, test_mode=args.test_mode).run()
        elif args.command in ('ref', 'status'):
            with run_lock(config.root, required=args.command == 'ref') as exclusive:
                state = State(config.root)
                try:
                    if args.command == 'ref':
                        return 0 if query(config, state, args.query, args.program) else 1
                    if exclusive:
                        state.rebuild()
                        state.recover()
                    status = state.status()
                    recorded = {stage['name']: stage for stage in status['stages']}
                    ordered = []
                    for stage in registered(config):
                        ordered.append(recorded.pop(stage.name, {'name': stage.name, 'state': 'todo',
                                                               'input_hash': None, 'started': None,
                                                               'finished': None, 'detail': 'not started'}))
                    status['stages'] = ordered + [recorded[name] for name in sorted(recorded)]
                    print(dumps(status), end='')
                finally:
                    state.close()
        return 0
    except CommandInterrupted:
        return 130
    except (ReconError, OSError, sqlite3.Error, ValueError) as error:
        print(f'recon: {error}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
