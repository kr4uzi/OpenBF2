"""Compare independent worker routes on the same withheld stream body. Only --send contacts models."""
import argparse
from copy import copy
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from recon import build, chat, comparison, journal, loop, profiles, stream_stage, stream_tree, usage, workers
from recon.config import Config, ReconError
from recon.lifetime import command_signals
from recon.util import atomic_bytes, atomic_json, digest, dumps, file_hash
from stream_pilot import declarations, mark


PROGRAM = 'bf2-linux-ia32'
UNIT = '33:4677'
SYMBOL = '33:49311'
SIGNATURE = 'IAsyncResult* MemStream::beginWrite(const void* src, unsigned int offset, unsigned int n)'


def prepare(config):
    """Compile a zero-return baseline and a separate complete control in an isolated checkout."""
    pilot = copy(config)
    pilot.original = config.original
    root = pilot.root = build.tree_path(config.root, 'cache/stream-pair')
    if root.resolve() != root:
        raise ValueError('linked pilot root')
    root.mkdir(parents=True, exist_ok=True)
    for path in ('toolchains', 'cache/toolchains', 'cache/disasm', 'cache/calibration', 'state/calibration'):
        actual, link = config.root/path, root/path
        if actual.is_dir():
            link.parent.mkdir(parents=True, exist_ok=True)
            if not link.exists():
                link.symlink_to(actual, target_is_directory=True)
            if link.resolve() != actual.resolve():
                raise ValueError('unexpected pilot input '+path)
    target = 'targets/'+PROGRAM+'/'
    profile_path = profiles._STREAM_PLAN
    paths = {target+'disasm.json', target+'dice.json', profile_path}
    registered = profiles.plan(config.root/profile_path)
    for plan in [registered, profiles.plan(config.root/target/'dice.json')]:
        for label in ('discovery', 'holdout'):
            paths.add(plan[label]['path'])
            doc, _ = profiles.component(config, plan[label])
            if plan == registered:
                paths.update(doc['pins'])
    for path in paths:
        atomic_bytes(build.tree_path(root, path), build.tree_path(config.root, path).read_bytes())
    study = profiles.prepare(config, registered, path=config.root/profile_path)
    _, choice = profiles.ranking(study)
    if not choice:
        raise ValueError('missing stream discovery results')
    validation = profiles.locked(study, choice, create=False)
    spec = dict(validation['spec'], includes=registered['worker_includes'])
    files = stream_stage.sources(config, dict(pins=study.pins))
    source = 'src/'+stream_tree.CPP
    control = files[source]
    files[source], stub = mark(control, SIGNATURE, False)
    for path, data in files.items():
        atomic_bytes(build.tree_path(root, path), data)
    desc = stream_stage.description(config, spec)
    desc['units'][UNIT]['bodies'] = {SYMBOL: 'target'}
    atomic_json(root/target/'build.json', desc)
    context = ('Inside dice::hfe::io, with <cstring>. BF_ASSERT(condition) is available. '
               'It keeps the disabled diagnostic expression for the release build.\n'
               +declarations(root, 'beginRead')+'\nReturn only the braced body of '+SIGNATURE+'.')
    task = dict(profile=profile_path, experiment=choice['winner'], unit=UNIT, symbol=SYMBOL, declarations=context)
    unit = comparison.Unit(pilot, task, pilot=True)
    if unit.body() != stub or unit.inputs.keys() != files.keys() or unit.profile['spec'] != spec:
        raise ValueError('unexpected isolated build inputs')
    baseline = unit.measure()
    reference = unit.measure({source: control})
    if (baseline['state'] != 'different' or reference['state'] != 'exact'
            or reference['unit_state'] != 'complete' or reference['percentage'] != 100):
        raise ValueError('unsupported control or baseline')
    atomic_json(root/'control.json', reference)
    function, packet = unit.packet()
    chat.bounded_text(packet, config.data['chat']['packet_bytes'], 'packet')
    atomic_bytes(root/'packet.md', packet.encode())
    return loop.Comparison(unit, baseline, function), packet


def exercise(config, compare, packet, tier, model):
    """One durable budget per tier, independent of model or source changes."""
    unit = compare.unit
    adapter = config.data['models'][model]
    handle = digest(['stream-pair', unit.profile['program_sha256'], SYMBOL, tier])
    folder = workers.job_path(config, config.root/'state/jobs'/handle)
    binding = dict(request=unit.task, model=model, both=True, context=compare.context,
                   adapter=digest(adapter), packet=digest(packet))
    if not workers.manifest_path(folder).exists():
        if folder.exists():
            raise ValueError('incomplete job folder, refusing to reset budget')
        workers.create_job(config, tier, [compare.function], identifier=handle, trial=True,
                           task=binding, packet_text=packet)
    data = workers.read_job(folder)
    if (data.get('task') != binding or data['functions'] != [compare.function]
            or not data['trial'] or data['tier'] != tier or data['status'] == 'escaped'
            or data['attempts'] != config.data['tiers'][tier]['attempts']):
        raise ValueError('saved comparison differs from current pilot')
    if adapter['kind'] == 'command' and data['runs']:
        if data.get('agent_pending') or data['status'] == 'running':
            loop.recover_agent(config, folder, data, compare)
    elif data.get('chat_pending') or not data['runs'] or data['status'] in ('running', 'interrupted', 'budget'):
        workers.run(config, tier, model, folder, compare, trial=True)
        data = workers.read_job(folder)
    workers.flush_rows(config, folder, data)
    usage.record_usage(config, folder, data)
    measured = list(loop.submissions(folder, data, compare))
    best = max(measured, key=loop.ranking, default=None)
    if best and best['state'] == 'exact':
        body = (compare.base/best['candidate']/'body').read_bytes()
        if compare.evaluate(body) != best:
            raise ValueError('changed comparison on replay')
    if data['status'] != 'budget':
        workers.finish_recovered(config, folder, data)
    return loop.report_for(folder, data, measured)


def run(config, send):
    compare, packet = prepare(config)
    unit = compare.unit
    root = unit.config.root
    route = loop.routes(config, unit.target.size, False)
    if [tier for tier, _ in route] != ['small', 'medium', 'large']:
        raise ValueError('expected three distinct function routes')
    for tier, name in route:
        settings = config.data['tiers'][tier]
        settings['attempts'] = min(3, settings['attempts'])
        model = config.data['models'][name]
        if tier == 'large':
            if model['kind'] != 'command':
                raise ValueError('expected an agent for large functions')
        elif model['kind'] != 'chat' or model.get('transport', 'http') != 'http':
            raise ValueError('expected HTTP chat for small and medium functions')
    loop.preflight(config, route)
    result = dict(scope='isolated', symbol=SYMBOL, profile=unit.profile['status'],
                  packet_sha256=file_hash(root/'packet.md'), baseline=compare.baseline['percentage'],
                  control=file_hash(root/'control.json'), routes=route, workers={})
    atomic_json(root/'preview.json', result)
    if send:
        for tier, name in route:
            result['workers'][tier] = exercise(config, compare, packet, tier, name)
            atomic_json(root/(tier+'.json'), result['workers'][tier])
        unit.check_inputs()
        atomic_json(root/'report.json', result)
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--send', action='store_true', help='submit or resume at most three attempts per tier')
    options = parser.parse_args()
    try:
        with journal.run_lock(ROOT), command_signals():
            print(dumps(run(Config(ROOT), options.send)), end='')
    except (ValueError, ReconError, OSError) as error:
        sys.exit('stream comparison failed: '+str(error))
