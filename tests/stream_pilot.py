"""Isolated single-function Linux comparisons. Only --send can contact a model."""
import argparse
from copy import copy
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from recon import build, chat, comparison, journal, loop, profiles, usage, workers
from recon.config import Config, ReconError
from recon.lifetime import command_signals
from recon.util import atomic_bytes, atomic_json, digest, dumps, file_hash


SNAPSHOT = dict(path='cache/dice-abi-ordered.json',
                sha256='cd513f06417dfb3f612e6c139eb3f854c16a1134df769064a08c371f1fec64af')
UNIT = '33:4677'
SOURCE = 'IO/Stream/MemStream.cpp'
TARGETS = {'skip': ('33:51570', 'int MemStream::skip(unsigned int n)'),
           'read': ('33:13234', 'unsigned int MemStream::read(void* dest, unsigned int n)')}
SOURCE_FIRST = {
    'seek': ('33:54898', 'int MemStream::seek(SeekOrigin origin, int offset)'),
    'write': ('33:32759', 'unsigned int MemStream::write(const void* src, unsigned int n)'),
    'beginRead': ('33:55296', 'IAsyncResult* MemStream::beginRead(void* dest, unsigned int offset, unsigned int n)'),
}


def mark(data, signature, source_first):
    text = data.decode()
    if text.count(signature+'\n{') != 1:
        raise ValueError('unexpected target signature')
    start = text.index(signature+'\n{')+len(signature)+1
    end = text.index('\n}', start)+2
    original = text[start:end]
    comparison.body_bytes(original.encode())
    body = original if source_first else '{ return 0; }'
    return (text[:start]+'/* recon:target */ '+body+' /* end:target */'+text[end:]).encode(), body.encode()


def declarations(root, name):
    header = (root/'src/IO/Stream/MemStream.h').read_text()
    start = header.index('class MemStream :')
    extra = ''
    if name == 'seek':
        stream = (root/'src/IO/Stream/IStream.h').read_text()
        enum = stream.index('enum SeekOrigin\n')
        helper = stream.index('bool calcSeek(')
        extra = stream[enum:stream.index('\n};', enum)+3]+'\n'+stream[helper:stream.index(';', helper)+1]+'\n'
    if name == 'beginRead':
        result = header.index('class IAsyncResult :')
        extra = header[result:header.index('\n};', header.index('class DummySyncResult :'))+3]+'\n'
    return extra+header[start:header.index('\n};', start)+3]


def prepare(config, name, source_first=False):
    """Use the pinned full source tree. Keep job, spend and receipt state in the canonical checkout."""
    symbol, signature = (SOURCE_FIRST if source_first else TARGETS)[name]
    pilot = copy(config)
    folder = 'cache/stream-source-first/' if source_first else 'cache/stream-pilot/'
    root = pilot.root = build.tree_path(config.root, folder+name)
    pilot.original = config.original
    root.mkdir(parents=True, exist_ok=True)
    doc, axes = profiles.component(config, SNAPSHOT)
    prefix = doc['includes'][0]+'/'
    if axes or doc['units'][UNIT] != prefix+SOURCE:
        raise ValueError('unexpected pinned MemStream profile')
    target = 'targets/'+doc['program']
    for path in ('toolchains', 'cache/toolchains', 'cache/disasm', 'cache/calibration', 'state/calibration'):
        actual = config.root/path
        link = root/path
        if actual.is_dir():
            link.parent.mkdir(parents=True, exist_ok=True)
            if not link.exists():
                link.symlink_to(actual, target_is_directory=True)
            if link.resolve() != actual.resolve():
                raise ValueError('unexpected pilot input directory '+path)
    for path in (SNAPSHOT['path'], target+'/disasm.json', *doc['pins']):
        data = build.tree_path(config.root, path).read_bytes()
        atomic_bytes(build.tree_path(root, path), data)
        if path not in doc['pins']:
            continue
        if not path.startswith(prefix) or file_hash(root/path) != doc['pins'][path]:
            raise ValueError('changed snapshot file '+path)
        if path == doc['units'][UNIT]:
            data, body = mark(data, signature, source_first)
        atomic_bytes(build.tree_path(root, 'src/'+path[len(prefix):]), data)

    record = dict(name='MemStream.cpp', kind='source', source='src/'+SOURCE, bodies={symbol: 'target'})
    atomic_json(root/target/'build.json', dict(version=1, defaults={}, option_sets={}, units={UNIT: record}))
    declaration = declarations(root, name)
    task = dict(profile=SNAPSHOT['path'], experiment='1', unit=UNIT, symbol=symbol,
                declarations='Inside namespace dice::hfe::io, with <cstring> included.\n'+declaration+
                             '\nReturn only the braced body of '+signature+'.')
    unit = comparison.Unit(pilot, task, pilot=True)
    if (unit.body() != body or unit.profile['pins'] != doc['pins'] or
            set(unit.inputs) != {'src/'+p[len(prefix):] for p in doc['pins']}):
        raise ValueError('unexpected source snapshot or profile')
    baseline = unit.measure()
    allowed = ('different', 'exact') if source_first else ('different',)
    if baseline['unit_state'] == 'unusable' or baseline['state'] not in allowed:
        raise ValueError('unsupported pilot baseline')
    # Always measure the unmarked control independently of the worker.
    pinned = doc['units'][UNIT]
    original_source = build.tree_path(root, pinned).read_bytes()
    if file_hash(root/pinned) != doc['pins'][pinned]:
        raise ValueError('changed control source')
    control = unit.measure({unit.source: original_source})
    if control['source_sha256'] != doc['pins'][pinned]:
        raise ValueError('control source hash differs')
    if source_first:
        # Only the marked source file may differ. Check the entire object,
        # judge result and other dependency hashes, including every header.
        def evidence(result):
            return {**result, 'source_sha256': None, 'dependencies': {
                k: v for k, v in result['dependencies'].items() if k != '/checkout/'+unit.source}}
        if evidence(baseline) != evidence(control):
            raise ValueError('source markers changed the control measurement')
    atomic_json(root/'source-control.json', dict(symbol=symbol, profile=unit.profile['fingerprint'],
                                                result=control))
    function, packet = unit.packet()
    compare = loop.Comparison(unit, baseline, function)
    if source_first:
        from recon.worker_context import enrich
        packet = enrich(compare, packet)
    chat.bounded_text(packet, config.data['chat']['packet_bytes'], 'packet')
    atomic_bytes(root/'packet.md', packet.encode())
    return compare, packet


def run(config, name, send, *, source_first=False):
    compare, packet = prepare(config, name, source_first)
    unit = compare.unit
    root = unit.config.root
    report = dict(scope='isolated MemStream pilot', method=name, symbol=unit.task['symbol'],
                  profile=unit.profile['status'], profile_id=unit.profile['fingerprint'],
                  context=compare.context, packet_sha256=file_hash(root/'packet.md'),
                  baseline=compare.baseline['state'], baseline_percentage=compare.baseline['percentage'],
                  folder=str(root.relative_to(config.root)), published=False)
    if source_first:
        report.update(source_first=True, control_object=compare.baseline['object_sha256'])
        report['retained'], report['best'] = loop.retained(compare, [])
        report['worker_best'] = None
        if compare.baseline['state'] == 'exact':
            unit.check_inputs()
            report.update(worker=dict(status='skipped', runs=0, attempts=0, comparisons=0),
                          reason='existing source already matches the original function')
            atomic_json(root/('report.json' if send else 'preview.json'), report)
            return report
    tier = workers.tier_for(config, unit.target.size)
    settings = config.data['tiers'][tier]
    model = settings['models'][0]
    adapter = config.data['models'][model]
    if (tier not in ('small', 'medium') or adapter['kind'] != 'chat'
            or adapter.get('transport', 'http') != 'http' or not adapter['enabled']):
        raise ValueError('requires an enabled small or medium HTTP chat route')
    settings['attempts'] = min(settings['attempts'], 3)
    report.update(tier=tier, limit=settings['attempts'])
    if not send:
        atomic_json(root/'preview.json', report)
        return report

    # A fixed job id per original and symbol prevents a changed adapter,
    # packet, attempt limit or build context from silently starting over.
    handle = digest(['stream-pilot', unit.profile['program_sha256'], unit.task['symbol']])
    folder = workers.job_path(config, config.root/'state/jobs'/handle)
    binding = dict(request=unit.task, model=model, both=False, context=compare.context,
                   adapter=digest(adapter), packet=report['packet_sha256'])
    if not workers.manifest_path(folder).exists():
        if folder.exists():
            raise ValueError('incomplete job folder, refusing to reset its budget')
        loop.preflight(config, [(tier, model)])
        workers.create_job(config, tier, [compare.function], identifier=handle,
                           trial=True, task=binding, packet_text=packet)
    metadata = workers.read_job(folder)
    if (metadata.get('task') != binding or metadata['functions'] != [compare.function]
            or not metadata['trial'] or metadata['tier'] != tier or metadata['status'] == 'escaped'
            or metadata['attempts'] != settings['attempts']):
        raise ValueError('saved pilot differs from current request or inputs')
    if (metadata.get('chat_pending') or not metadata['runs'] or
            metadata['status'] in ('interrupted', 'running', 'budget')):
        workers.run(config, tier, model, folder, compare, trial=True)
        metadata = workers.read_job(folder)
    workers.flush_rows(config, folder, metadata)
    usage.record_usage(config, folder, metadata)
    measured = list(loop.submissions(folder, metadata, compare))
    best = max(measured, key=loop.ranking, default=None)
    if best and best['state'] == 'exact':
        body = (compare.base/best['candidate']/'body').read_bytes()
        if compare.evaluate(body) != best:
            raise ValueError('accepted pilot evidence changed during recheck')
    unit.check_inputs()
    if metadata['status'] != 'budget':
        workers.finish_recovered(config, folder, metadata)
    summary = loop.report_for(folder, metadata, measured)
    summary.pop('model')
    report.update(worker=summary, best=best, reason=metadata.get('reason', ''), header_request=loop.header_request(
        folder, metadata, compare.function, False))
    if source_first:
        report['worker_best'] = best
        report['retained'], report['best'] = loop.retained(compare, measured)
    atomic_json(root/'report.json', report)
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-first', action='store_true',
                        help='start from existing seek, write and beginRead bodies, skipping matches')
    parser.add_argument('--function', choices=[*TARGETS, *SOURCE_FIRST])
    parser.add_argument('--send', action='store_true', help='submit or resume the bounded HTTP pilot')
    args = parser.parse_args()
    targets = SOURCE_FIRST if args.source_first else TARGETS
    if args.function and args.function not in targets:
        parser.error('this mode allows only '+', '.join(targets))
    try:
        with journal.run_lock(ROOT), command_signals():
            config = Config(ROOT)
            for name in ([args.function] if args.function else targets):
                print(dumps(run(config, name, args.send, source_first=args.source_first)), end='', flush=True)
    except (OSError, ValueError, ReconError) as error:
        sys.exit('stream pilot failed: '+str(error))
