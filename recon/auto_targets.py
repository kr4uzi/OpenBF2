"""Schedule independent PE observations, including editor-only ABI probes.

Export names can nominate shared work. Every image keeps its own extent,
comparison, and blockers. No PE hint qualifies a production function.
"""
from collections import Counter, defaultdict
from hashlib import sha256
import json
from pathlib import Path
import re

from match import Unusable
from match.coff import COFF
from match.windows import compare
from . import (auto_windows, auto_windows_build as host, build, comparison,
               windows_exports)
from .config import ReconError
from .retail_event import require
from .util import atomic_bytes, atomic_json, digest, dumps


FIRST = 'editor-engine'
ASSIGNMENT = re.compile(r'\?\?4([A-Z][a-zA-Z0-9_]{0,79})@engine@bf2tool@dice@@QAEAAV0123@ABV0123@@Z')
RUNNING = '?IsRunning@CBF2VoipServer@BF2VoipServer@@QAE_NXZ'
ERRORS = (OSError, ValueError, Unusable, ReconError, KeyError, TypeError, AttributeError, IndexError)


def programs(config, requested=()):
    """Use the workload registry, never a suffix scan of diagnostic builds."""
    registered = {k: v for k, v in getattr(config, 'data', {}).get('programs', {}).items()
                  if v.get('step') and v['root'] in ('editor', 'windows')}
    if set(requested)-registered.keys() or len(set(requested)) != len(requested):
        raise ReconError('expected distinct registered Windows or editor programs')
    return sorted(requested or registered, key=lambda k: (k != FIRST, registered[k]['step'], k))


def candidate(name, row):
    """A partial declaration for a single public, nonvirtual operation.

    This hypothesis omits fields and bases. It is never used as a shared
    header. Neither the inferred size nor the candidate bytes select a body.
    """
    if row['state'] != 'bounded' or row['calls']:
        return None
    if name == RUNNING and row['stack_bytes'] == 0:
        # Independently measure the same source on each image. The name
        # provides the bool return type, the member layout is a hypothesis.
        return 'ProbeVoipStatus.cpp', b"""// Partial class for an isolated ABI comparison only.
namespace BF2VoipServer {
class CBF2VoipServer
{
    bool m_running;
public:
    bool IsRunning();
};

bool CBF2VoipServer::IsRunning()
{
    return m_running;
}
}
"""
    found = ASSIGNMENT.fullmatch(name)
    if not found or row['stack_bytes'] != 4:
        return None
    cls = found[1]
    text = f"""// Partial declaration for an isolated ABI comparison only.
namespace dice {{ namespace bf2tool {{ namespace engine {{
class {cls}
{{
public:
    {cls}& operator=(const {cls}&);
}};

{cls}& {cls}::operator=(const {cls}&)
{{
    return *this;
}}
}} }} }}
"""
    comparison.style(text, header=True)
    return 'Probe'+cls+'.cpp', text.encode()


def plan(config, requested=()):
    reports, blocked = {}, {}
    names = defaultdict(list)
    for program in programs(config, requested):
        try:
            report = windows_exports.identify(config, program)
        except ERRORS as error:
            blocked[program] = str(error)
            continue
        reports[program] = report
        for name, row in report['exports'].items():
            # Unqualified names such as LoadPlugin are not a shared method.
            if name.startswith('?') and row['state'] == 'bounded':
                names[name].append(program)
    entries, queue = {}, []
    for program, report in reports.items():
        counts = Counter()
        for name, row in report['exports'].items():
            if row['state'] != 'bounded':
                continue
            shared = [k for k in names.get(name, []) if k != program]
            if shared:
                counts['shared'] += 1
            if source := candidate(name, row):
                counts['probe'] += 1
                unit, data = source
                queue.append(dict(program=program, program_sha256=report['program_sha256'], name=name,
                                  rva=row['rva'], size=row['size'], shared_with=shared, source=unit,
                                  source_sha256=sha256(data).hexdigest(), dependencies=0))
        entries[program] = dict(program_sha256=report['program_sha256'], **report['summary'],
                                shared_names=counts['shared'], probes=counts['probe'])
    queue.sort(key=lambda i: (i['dependencies'], i['program'] != FIRST,
                              not i['shared_with'], i['size'], i['program'], i['name']))
    return dict(scope='provisional', programs=entries, unavailable=blocked, queue=queue), reports


def _measure(config, item, report, compile, receipt):
    program, name = item['program'], item['name']
    pe = windows_exports.original(config, program)
    require(sha256(pe.data).hexdigest() == item['program_sha256'], 'changed target image')
    unit, source = candidate(name, report['exports'][name])
    files = {unit: source}
    cached = receipt.parent/unit
    require(not receipt.is_symlink() and not cached.is_symlink(), 'linked target input')
    require(not cached.exists() or host.read_input(cached) == source, 'changed probe source')
    prior = None
    if receipt.exists():
        stored = json.loads(host.read_input(receipt), object_pairs_hook=host.unique_keys)
        prior = stored.get('compilation_sha256') if isinstance(stored, dict) else None
        require(isinstance(prior, str), 'invalid recorded probe')
    require(compile or prior, 'no recorded probe for offline replay')
    fresh = prior is None and not host.recorded(config, files, [unit], dedicated=False)
    folder, compilation, objects = host.objects(config, files, [unit], shared=True, compile=fresh,
                                                dedicated=False, compilation=prior)
    results = compilation['compiles'][0]
    require(not results['status'], 'probe compilation failed: '+str(results.get('errors')))
    obj = COFF(objects[Path(unit).stem+'.obj'])
    (row,), code = compare(pe, obj, name=name, hints=windows_exports.hints(report))
    require(row['name'] == name and code in (1, 2) and not row['verified_boundary']
            and row['state'] != 'exact', 'expected provisional comparison')
    if fresh:
        # Only the compilation can be reused. The PE reader and comparison
        # above always run against the independently pinned target.
        atomic_json(folder.parent/'current.json', dict(compilation_sha256=digest(compilation)))
    return dict(version=1, item=item, scope='provisional', compilation_sha256=digest(compilation),
                object=folder.relative_to(config.root).as_posix(), judge_sha256=build.judge_hash(),
                discovery_sha256=digest(report), result=row), source


def run(config, requested=(), *, units=1, compile=False, advance=False):
    """Compare at most units exports. A supervisor advances past prior checked inputs."""
    if type(units) is not int or not 1 <= units <= 16:
        raise ReconError('expected 1 to 16 Windows probes')
    schedule, reports = plan(config, requested)
    schedule.pop('scope')
    queue = schedule.pop('queue')
    attempted, skipped, observed, failed = 0, 0, [], []
    for item in queue:
        if attempted >= units:
            break
        report = reports[item['program']]
        # Selection context is not evidence. A single-program replay must
        # reproduce the same measurement as a multi-program run.
        item = dict(item, shared_with=[])
        stamp = digest([item, digest(report), build.judge_hash(), host.compile_command(item['source'], dedicated=False)])
        folder = build.tree_path(config.root, 'state/auto-targets/'+stamp)
        receipt = folder/'comparison.json'
        replay = advance and receipt.exists()
        try:
            require(folder.resolve() == folder, 'linked target probe')
            measured, source = _measure(config, item, report, compile, receipt)
            src = folder/item['source']
            if compile and not receipt.exists():
                require(not src.exists() or host.read_input(src) == source, 'changed probe source')
                atomic_bytes(src, source)
                atomic_json(receipt, measured)
            require(host.read_input(src) == source and host.read_input(receipt) == dumps(measured).encode(),
                    'target replay differs from recorded comparison')
            if replay:
                skipped += 1
                continue
            observed.append(dict(program=item['program'], report=receipt.relative_to(config.root).as_posix(),
                                 **measured['result']))
        except ERRORS as error:
            failed.append(dict(program=item['program'], name=item['name'], reason=str(error)))
        attempted += 1
    missing = bool(schedule['unavailable'] and not schedule['programs'])
    return dict(status='partial' if failed and observed else 'blocked' if failed or missing else 'measured' if observed else 'idle',
                scope='provisional', attempted=attempted, eligible=len(queue), skipped=skipped, rows=observed,
                failures=failed, summary=auto_windows.summary(observed), **schedule)
