from .output import status as print
import argparse
import json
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
        sub = commands.add_parser(name)
        if name == 'status':
            sub.add_argument('--json', action='store_true')
    analysis = commands.add_parser('analysis', help='inspect or prepare private program and worker evidence')
    modes = analysis.add_subparsers(dest='scope', required=True)
    for scope in ('programs', 'queue'):
        sub = modes.add_parser(scope, help='inventory only unless --limit or --all is supplied')
        bounds = sub.add_mutually_exclusive_group()
        bounds.add_argument('--limit', type=int, help='maximum new analysis requests')
        bounds.add_argument('--all', action='store_true', help='prepare every missing selected entry')
        if scope == 'programs':
            sub.add_argument('--program', action='append', help='program ID, repeatable')
        else:
            sub.add_argument('--symbol', action='append', default=[], help='eligible symbol ID, repeatable')
    setup_parser = commands.add_parser('setup')
    setup_parser.add_argument('--only', required=True, choices=['ref', 'toolchains', 'originals'])
    setup_parser.add_argument('--check', action='store_true', help='verify originals without writing or downloading')
    setup_parser.add_argument('--offline', action='store_true', help='use local media and cached archives only')
    setup_parser.add_argument('--update', action='store_true')
    setup_parser.add_argument('--name', help='toolchain name or original input group (linux, windows, editor)')
    setup_parser.add_argument('--resolve', action='store_true')
    extract = commands.add_parser('extract')
    extract.add_argument('name')
    extract.add_argument('--list', dest='list_only', action='store_true')
    extract.add_argument('--all', dest='all_files', action='store_true')
    extract.add_argument('--out')
    extract.add_argument('--check', action='store_true')
    extract.add_argument('--write-lock', action='store_true')
    for name in ('describe', 'build'):
        sub = commands.add_parser(name)
        sub.add_argument('program')
        if name == 'build':
            sub.add_argument('--unit', action='append', default=[])
            sub.add_argument('--manifest')
    mc = commands.add_parser('matchcheck')
    mc.add_argument('name', choices=['gcc336-i386', 'gcc424-i386'])
    from . import progress
    progress.commands(commands.add_parser('progress', help='render or verify the public matching dashboard'))
    retail = commands.add_parser('retail', help='infer provisional Windows method ranges from linked originals')
    retail.add_argument('program', choices=['bf2-w32ded'])
    study = retail.add_mutually_exclusive_group()
    study.add_argument('--check-hints', action='store_true', help='compare previous hints only after discovery')
    study.add_argument('--event-holdout', action='store_true', help='evaluate virtual slots on eight unseen classes')
    study.add_argument('--event-review', action='store_true', help='repeat on the same classes after reviewing misses')
    study.add_argument('--stream-holdout', action='store_true', help='evaluate primary and secondary stream tables')
    study.add_argument('--stream-review', action='store_true', help='repeat after reviewing stream query methods')
    from . import seed
    seed.commands(commands.add_parser('seed', help='compare indexed bodies using isolated reference header trials'))
    from . import types
    type_actions = types.commands(commands.add_parser('types', help='inspect and test ia32 type proposals'))
    search = commands.add_parser('flagsearch', help='measure bounded, pinned compiler experiments')
    search.add_argument('profile')
    search.add_argument('--limit', type=int, required=True)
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
    disasm = commands.add_parser('disasm')
    disasm.add_argument('program')
    disasm.add_argument('--function', action='append', default=[])
    disasm.add_argument('--report', action='store_true')
    for name in ('inventory', 'symbols', 'workitems'):
        sub = commands.add_parser(name)
        sub.add_argument('--json', action='store_true')
        if name == 'workitems':
            sub.add_argument('--packet-sizes', action='store_true')
        if name == 'inventory':
            sub.add_argument('--remove-missing', action='store_true')
            sub.add_argument('--update', action='store_true', help='replace the checked inventory reference')
    auto = commands.add_parser('auto', help='prepare, run or inspect the isolated function queue')
    auto.add_argument('action', choices=['prepare', 'run', 'status', 'verify', 'continue', 'recheck',
                                         'discover', 'schedule', 'evidence', 'expand', 'repair', 'profiles', 'eligible', 'publish',
                                         'bootstrap', 'advance', 'promote', 'supervise', 'windows', 'targets',
                                         'globals', 'templates', 'console', 'similarity', 'efficiency', 'attribution', 'ledger', 'blockers', 'bulk'])
    auto.add_argument('--program', help='one registered PE target, or a paired diagnostic for windows')
    auto.add_argument('--passes', type=int, help='maximum supervisor passes, default until idle or stopped')
    auto.add_argument('--retries', type=int, help='supervisor retries per pass for transient build-host failures')
    auto.add_argument('--resume', action='store_true', help='require the same unfinished supervisor, including a blocked run')
    auto.add_argument('--compile', action='store_true', help='build fresh Windows comparison objects')
    auto.add_argument('--windows', action='store_true', help='also check shared production sources against Windows')
    auto.add_argument('--pilot', action='store_true', help='stop after the frozen pilot')
    auto.add_argument('--limit', type=int, help='function, repair or compiler experiment bound')
    auto.add_argument('--dashboard', action='store_true', help='show and save the private console dashboard')
    auto.add_argument('--offset', type=int, help='skip this many eligible console bindings before the compiler experiment')
    auto.add_argument('--units', type=int, help='maximum number of source files to examine during expansion or promotion')
    auto.add_argument('--apply', action='store_true', help='install verified production changes')
    auto.add_argument('--plan', action='store_true', help='print what the bulk stage would ask, from its last measurement')
    auto.add_argument('--unit', help='isolated owner to inspect, recheck, publish or promote')
    auto.add_argument('--profile', help='registered compiler study or production profile')
    auto.add_argument('--experiment', help='selected production experiment number')
    auto.add_argument('--symbol', action='append', help='show evidence or restrict publication for a symbol, repeatable')
    auto.add_argument('--sessions', nargs=2, metavar=('TIER', 'COUNT'), help='serve the next bulk jobs of a tier by agent sessions')
    worker = commands.add_parser('worker')
    model = commands.add_parser('model')
    model_actions = model.add_subparsers(dest='model_action', required=True)
    model_check = model_actions.add_parser('check')
    model_check.add_argument('name')
    worker_actions = worker.add_subparsers(dest='worker_action', required=True)
    worker_check = worker_actions.add_parser('check')
    worker_check.add_argument('model', nargs='?')
    solve = worker_actions.add_parser('solve', help='run or resume one measured function')
    solve.add_argument('task', help='JSON task defining one profile, file record and symbol')
    solve.add_argument('--pilot', action='store_true', help='measure only, allow a candidate profile')
    solve.add_argument('--both', action='store_true', help='pilot the chat and agent independently')
    header = worker_actions.add_parser('header', help='check and publish a reviewed header request')
    header.add_argument('request')
    worker_run = worker_actions.add_parser('run')
    worker_run.add_argument('--tier', required=True)
    worker_run.add_argument('--model', required=True)
    worker_run.add_argument('--job', required=True)
    worker_run.add_argument('--trial', action='store_true', help='keep worker receipts only in disposable state')
    trial = worker_actions.add_parser('trial')
    trial.add_argument('--tier', required=True)
    trial.add_argument('--model')
    trial.add_argument('--functions', type=int)
    trial.add_argument('--real-packets', action='store_true')
    run = commands.add_parser('run')
    run.add_argument('--test-mode', action='store_true', help=argparse.SUPPRESS)
    # Accept root on either side of the command without replacing the global value.
    for sub in commands.choices.values():
        sub.add_argument('--root', default=argparse.SUPPRESS, help=argparse.SUPPRESS)
    for group in (type_actions, actions, worker_actions, model_actions):
        for sub in group.choices.values():
            sub.add_argument('--root', default=argparse.SUPPRESS, help=argparse.SUPPRESS)
    return p


def main(argv=None):
    args = parser().parse_args(argv)
    try:
        config = Config(args.root)
        if args.command == 'config':
            print(dumps(config.data), end='')
        elif args.command == 'analysis':
            from . import rea_programs, rea_queue
            if args.limit is not None and args.limit < 1:
                raise ReconError('expected a positive analysis limit')
            limit = (sys.maxsize if args.all else args.limit or 0)

            def cancelled():
                return (config.root/'state/analysis/pause').exists()

            with command_signals():
                if args.scope == 'programs':
                    # Independent projects can be prepared during a run. Each
                    # query holds its own image lock, never the worker lock.
                    result = rea_programs.run(config, programs=args.program, limit=limit, cancel=cancelled)
                else:
                    with run_lock(config.root, required=bool(limit)):
                        result = rea_queue.queue(config, symbols=args.symbol, limit=limit, cancel=cancelled)
            print(dumps(result), end='')
            return int(result['status'] != 'ok')
        elif args.command == 'auto':
            from . import (auto, auto_bootstrap, auto_discover, auto_extend, auto_profiles,
                           auto_publish, auto_repair, ownership_profile)
            selected = args.profile or ownership_profile.PATH
            if (args.action != 'run' and args.pilot
                    or args.dashboard and (args.action != 'console' or args.unit or args.limit)
                    or args.offset is not None and (args.action != 'console' or not args.limit or args.offset < 0)
                    or args.program is not None and (args.action not in ('targets', 'windows') or not args.program)
                    or args.compile and (args.action not in ('windows', 'targets')
                                         or args.action == 'windows' and args.program)
                    or (args.windows or args.resume) and args.action != 'supervise'
                    or args.passes is not None and (args.action != 'supervise' or args.passes < 1)
                    or args.retries is not None and (args.action != 'supervise' or args.retries < 0)
                    or args.limit is not None and args.action not in (
                        'run', 'continue', 'expand', 'advance', 'repair', 'profiles', 'promote', 'supervise', 'templates', 'console')
                    or args.limit is not None and args.limit < 1
                    or args.units is not None and (args.action not in ('expand', 'advance', 'promote', 'supervise', 'targets') or args.units < 1)
                    or args.apply and args.action not in ('bootstrap', 'advance', 'promote', 'supervise', 'bulk')
                    or args.plan and (args.action != 'bulk' or args.apply or args.sessions)
                    or args.sessions and (args.action != 'bulk' or args.apply or not args.sessions[1].isdigit()
                                          or int(args.sessions[1]) < 1)
                    or args.action not in ('eligible', 'publish', 'evidence', 'attribution') and args.symbol
                    or args.unit is not None and (not args.unit or args.action not in (
                        'eligible', 'publish', 'recheck', 'promote', 'console'))
                    or args.unit and args.units is not None
                    or args.action not in ('eligible', 'publish', 'bootstrap', 'profiles') and args.profile is not None
                    or args.action not in ('eligible', 'publish', 'bootstrap') and args.experiment is not None
                    or args.action == 'profiles' and selected not in (auto_profiles.PATH, ownership_profile.PATH)):
                raise ReconError('incompatible automatic action or nonpositive bound')
            view = auto_discover.owner_view(config, args.unit) if args.unit else auto_extend.extended(config)
            def production(execute):
                if not args.apply and args.action != 'publish':
                    return execute()
                from . import auto_dashboard
                return auto_dashboard.run(config, execute)

            if args.action == 'status':
                from . import auto_supervise
                result = auto.status(config)
                if supervisor := auto_supervise.status(config):
                    result['supervisor'] = supervisor
                if (auto.auto_plan.folder(view)/'baseline.json').exists():
                    result['continuation'] = auto.status(view)
                if pool := auto_discover.status(config):
                    result['pool'] = pool
                if 'continuation' in result:
                    result['isolated_totals'] = auto_discover.totals(result['continuation'], pool)
            elif args.action == 'similarity':
                from . import auto_similarity_notes
                result = auto_similarity_notes.report(config)
            elif args.action == 'efficiency':
                from . import auto_efficiency
                result = auto_efficiency.report(config)
            elif args.action == 'attribution':
                from . import auto_attribution
                result = auto_attribution.report(config, symbols=args.symbol)
            elif args.action == 'console':
                if args.dashboard:
                    from . import experimental
                    with command_signals():
                        print(experimental.dashboard(config), end='')
                    return 0
                from . import auto_console, remote
                with command_signals(), run_lock(config.root, required=bool(args.limit)):
                    with remote.pool(config, 1 if args.limit else 0):
                        result = auto_console.run(config, args.unit, args.limit, offset=args.offset or 0)
                if not args.unit:
                    result['dashboard_command'] = 'python3 -m recon auto console --dashboard'
            elif args.action in ('discover', 'schedule', 'ledger', 'blockers'):
                with command_signals(), run_lock(config.root):
                    if args.action in ('ledger', 'blockers'):
                        result = auto_discover.preview(config, ledger=args.action == 'ledger',
                                                       blockers=args.action == 'blockers')
                    else:
                        result = (auto_discover.preview(config) if args.action == 'schedule'
                                  else auto_discover.refresh(config)[0])
            elif args.action == 'bulk' and args.plan:
                # A read of the last measurement, also while a supervisor holds the run lock.
                from . import bulk_plan
                with command_signals():
                    result = bulk_plan.report(config)
            elif args.action in ('publish', 'eligible'):
                publish = args.action == 'publish'
                with command_signals(), run_lock(config.root, required=publish):
                    result = production(lambda: auto_publish.run(
                        view, publish=publish, profile=selected, experiment=args.experiment or '1', symbols=args.symbol))
            else:
                with command_signals(), run_lock(config.root):
                    if args.action == 'globals':
                        from . import auto_globals
                        result = auto_globals.diagnose(config)
                    elif args.action == 'templates':
                        from . import auto_templates
                        result = auto_templates.run(config, args.limit or 1)
                    elif args.action == 'windows':
                        from . import auto_windows
                        result = (auto_windows.additional(config, args.program, save=True) if args.program
                                  else auto_windows.run(config, compile=args.compile))
                    elif args.action == 'targets':
                        from . import auto_targets
                        result = auto_targets.run(config, [args.program] if args.program else (),
                                                  units=args.units or 1, compile=args.compile)
                    elif args.action == 'bulk' and args.sessions:
                        from . import bulk_agent
                        result = bulk_agent.operate(config, args.sessions[0], int(args.sessions[1]))
                    elif args.action == 'bulk':
                        from . import bulk, remote
                        size = config.data.get('run', {}).get('compile_workers', 0)
                        with remote.pool(config, size):
                            config.compile_workers = remote.connections(config, size)
                            snapshot, result = bulk.measure(config)
                            if args.apply:
                                from . import bulk_install
                                result['installed'] = bulk_install.install(config, snapshot)
                                result['installed'].update(bulk_install.compile_installed(config, snapshot))
                    elif args.action == 'supervise':
                        from . import auto_supervise
                        result = auto_supervise.run(config, args.units or 1, args.limit or 0, passes=args.passes,
                                                    retries=1 if args.retries is None else args.retries,
                                                    publish=args.apply, windows=args.windows, resume=args.resume)
                    elif args.action == 'evidence':
                        from . import auto_evidence
                        result = auto_evidence.run(config, args.symbol)
                    elif args.action == 'advance':
                        from . import auto_advance
                        result = production(lambda: auto_advance.run(
                            config, args.units or 1, args.limit or 0, publish=args.apply))
                    elif args.action == 'promote':
                        from . import auto_promote
                        result = production(lambda: auto_promote.run(
                            config, args.units or 1, unit=args.unit, limit=args.limit or 1, publish=args.apply))
                    elif args.action == 'bootstrap':
                        result = production(lambda: auto_bootstrap.run(
                            view, profile=selected, experiment=args.experiment or '1', publish=args.apply))
                    elif args.action == 'profiles':
                        study = auto_profiles if selected == auto_profiles.PATH else ownership_profile
                        result = study.run(config, args.limit or 1)
                    elif args.action == 'expand':
                        result = auto_discover.run(config, args.units or 1, args.limit or 0)
                    elif args.action == 'repair':
                        result = auto_repair.run(config, args.limit or 1)
                    elif args.action == 'recheck' and args.unit:
                        result = auto_discover.recheck(config, args.unit)
                    elif args.action in ('continue', 'recheck'):
                        result = auto_extend.run(config, limit=args.limit, verify=args.action == 'recheck')
                    elif args.action == 'prepare':
                        auto.auto_plan.prepare(config)
                        result = auto.status(config)
                    else:
                        result = auto.run(config, limit=args.limit, pilot=args.pilot, verify=args.action == 'verify')
            print(dumps(result), end='')
            if args.action == 'efficiency':
                # The reported stop reason describes the supervisor, not this read.
                return 0
            return int('stopped' in result or result.get('status') == 'blocked'
                       or args.action in ('windows', 'targets') and result['status'] != 'measured'
                       or args.action == 'publish' and (result['blocked'] > 0 or not result['candidates']))
        elif args.command == 'extract':
            from . import extract
            with command_signals(), run_lock(config.root):
                extract.run(config, args.name, list_only=args.list_only, all_files=args.all_files,
                            out=args.out, check=args.check, write_lock=args.write_lock)
        elif args.command in ('describe', 'build'):
            from . import build
            with command_signals():
                result = (build.describe(config, args.program) if args.command == 'describe' else
                          build.build(config, args.program, units=args.unit, manifest=args.manifest))
            if args.command == 'build':
                for row in result['units']:
                    print(row['unit']+': '+row['status'])
                return int(any(r['status'] == 'failed' for r in result['units']))
            print(args.program+': build description written')
        elif args.command == 'setup':
            if args.only == 'originals':
                from . import originals_setup
                if args.resolve or args.update:
                    raise ReconError('--resolve and --update do not apply to original inputs')
                with command_signals():
                    if args.check:
                        return originals_setup.run(config, name=args.name, check=True)
                    with run_lock(config.root):
                        return originals_setup.run(config, name=args.name, offline=args.offline)
            if args.check or args.offline:
                raise ReconError('--check and --offline require setup --only originals')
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
        elif args.command == 'progress':
            from . import progress
            if args.check and not (args.measure or args.image):
                result = progress.run(config, args)
            else:
                with command_signals(), run_lock(config.root):
                    result = progress.run(config, args)
            print(dumps(result), end='')
            return int(args.check and bool(result['changed']))
        elif args.command == 'retail':
            from . import retail
            with command_signals(), run_lock(config.root):
                if args.stream_holdout or args.stream_review:
                    from . import retail_streams
                    result = retail_streams.run(config, review=args.stream_review)
                elif args.event_holdout or args.event_review:
                    from . import retail_holdout
                    result = retail_holdout.run(config, review=args.event_review)
                else:
                    result = retail.run(config, check_hints=args.check_hints)
            print(dumps(result), end='')
            return int(result['status'] != 'provisional')
        elif args.command == 'seed':
            from . import seed
            with command_signals(), run_lock(config.root):
                result = seed.run(config, args)
            print(dumps(result), end='')
            return int(result['status'] == 'blocked')
        elif args.command == 'types':
            from . import types
            with command_signals(), run_lock(config.root):
                result = types.run(config, args)
            print(dumps(result), end='')
            return 1 if result.get('status') == 'blocked' else 0
        elif args.command == 'flagsearch':
            from . import profiles
            with command_signals(), run_lock(config.root):
                result = profiles.flagsearch(config, config.path(args.profile), args.limit)
            print(dumps(result), end='')
            return 2 if result['status'] == 'blocked' else 0
        elif args.command == 'matchcheck':
            from . import matchcheck
            with command_signals(), run_lock(config.root):
                return matchcheck.run(config, args.name)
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
        elif args.command == 'disasm':
            from . import disasm
            with command_signals():
                result = disasm.export(config, args.program)
                if args.function:
                    connection = disasm.open_index(config, args.program)
                    try:
                        for name in args.function:
                            function = disasm.read_function(connection, name)
                            if function is None:
                                raise ReconError('disasm: function not found: '+name)
                            print(function['prototype']+'\n'+function['listing']['text'])
                    finally:
                        connection.close()
            if args.report or not args.function:
                print(disasm.report_text(result), end='')
            return 2 if result['failures'] else 0
        elif args.command == 'workitems':
            from . import workitems
            with command_signals(), run_lock(config.root):
                result = workitems.workitems(config, packet_sizes=args.packet_sizes)
            print(dumps(result) if args.json else workitems.markdown(result), end='')
        elif args.command in ('inventory', 'symbols'):
            from . import inventory, symbols
            failed = False
            with command_signals(), run_lock(config.root):
                try:
                    result = inventory.inventory(config, update=args.update, remove_missing=args.remove_missing) if args.command == 'inventory' else symbols.symbols(config)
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
                for root in result['not_checked_here']:
                    print('not checked here: '+root)
                for difference in result['accepted_differences']:
                    print('accepted reference difference: '+difference)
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
        elif args.command == 'model':
            from .http_chat import check
            with command_signals():
                result = check(config, args.name)
            print(dumps(result), end='')
            return 0 if result['status'] in ('completed', 'budget') else 2
        elif args.command == 'worker':
            from . import workers
            if args.worker_action in ('solve', 'header'):
                from . import headers, loop
                with command_signals(), run_lock(config.root):
                    if args.worker_action == 'header':
                        result = headers.apply_header(config, args.request)
                    else:
                        task = json.loads(config.path(args.task).read_bytes())
                        result = loop.solve(config, task, pilot=args.pilot, both=args.both)
                print(dumps(result), end='')
                return int(result['status'] in ('parked', 'budget'))
            if args.worker_action == 'check':
                report = workers.check(config, args.model)
                print(dumps(report), end='')
                return 0 if all(m['exists'] for m in report.values()) else 2
            if args.worker_action == 'trial':
                with command_signals(), run_lock(config.root):
                    result = workers.trial(config, args.tier, args.model, args.functions, real_packets=args.real_packets)
                print('kind  requests/runs  compare calls  seconds  tokens')
                print(f'{result["kind"]}  {result["runs"]}  {result["compare_calls"]}  {result["seconds"]:.3f}  {result["tokens"] if result["tokens"] is not None else "unknown"}')
                if result['status'] == 'budget':
                    print(result['reason'])
                return 0 if result['status'] in ('completed', 'budget') else 2
            with command_signals(), run_lock(config.root):
                result = workers.run(config, args.tier, args.model, args.job, trial=args.trial)
            print(dumps(result), end='')
            return 0 if result['status'] in ('completed', 'budget', 'exact') else 2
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
                    from .workers import worker_status
                    status['programs_by_step'] = config.program_groups()
                    status.update(worker_status(config))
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
