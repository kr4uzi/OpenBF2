"""Freeze a reproducible, isolated queue before measuring any worker outputs."""
from collections import defaultdict
from contextlib import closing
from hashlib import sha256
from itertools import zip_longest
import json
import re
from pathlib import Path
from types import SimpleNamespace

from match import ELF
from match.layout import derive
from match.unit import run_unit
from . import (assessment, auto_build, auto_slots, build, calibration, comparison, disasm, profiles,
               stream_stage, stream_tree, stream_units)
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest


PROGRAM = 'bf2-linux-ia32'
STUDY = 'targets/'+PROGRAM+'/stream-profile.json'
EXPERIMENT = '1'
PILOT = 100


def folder(config):
    name = 'state/auto-next' if getattr(config, 'extended_queue', False) else 'state/auto'
    unit = getattr(config, 'pool_unit', None)
    if unit is not None:
        if not re.fullmatch(r'[1-9]\d*:[1-9]\d*', unit, re.ASCII):
            raise ReconError('invalid automatic owner')
        name = 'state/auto-pool/units/'+unit
        if getattr(config, 'extension_retry', None):
            from . import auto_reindex
            name += auto_reindex.SUFFIX
        elif stage := getattr(config, 'dependency_retry', None):
            from . import auto_dependency_retry
            if type(stage) is not int or not 1 <= stage <= len(auto_dependency_retry.SUFFIXES):
                raise ReconError('invalid dependency retry stage '+unit)
            name += auto_dependency_retry.SUFFIXES[stage-1]
        elif getattr(config, 'source_retry', None):
            from . import auto_source_retry
            name += auto_source_retry.SUFFIX
        elif getattr(config, 'declaration_retry', None):
            from . import auto_declaration_retry
            name += auto_declaration_retry.SUFFIX
        elif getattr(config, 'iterator_retry', None):
            from . import auto_iterator
            name += auto_iterator.SUFFIX
        elif getattr(config, 'header_retry', None):
            from . import auto_header_retry
            name += auto_header_retry.SUFFIX
        elif getattr(config, 'boundary_retry', None):
            from . import auto_boundary
            name += auto_boundary.SUFFIX
        elif getattr(config, 'include_retry', None):
            from . import auto_include_retry
            name += auto_include_retry.SUFFIX
    if hasattr(config, 'queue_root'):
        path = build.tree_path(config.queue_root, name.removeprefix('state/'))
    else:
        path = build.tree_path(config.root, name)
    if path.resolve() != path:
        raise ReconError('linked automatic queue folder')
    return path


def interleave(groups):
    """Take one definition per owner in turn, in original address order."""
    owners = sorted(groups, key=lambda u: tuple(map(int, u.split(':'))))
    ordered = [sorted(groups[u], key=lambda r: (r['address'], r['symbol'])) for u in owners]
    return [r for batch in zip_longest(*ordered) for r in batch if r]


def sources(config, doc):
    prefix = doc['includes'][0]+'/'
    files = {}
    for path, expected in doc['pins'].items():
        if not path.startswith(prefix):
            raise ReconError('source outside study include root')
        content = build.tree_path(config.root, path).read_bytes()
        if sha256(content).hexdigest() != expected:
            raise ReconError('changed study input '+path)
        files[path[len(prefix):]] = content.decode()
    streams = stream_tree.candidate(files)
    for name in (stream_tree.CPP, stream_tree.UTILITY):
        files[name] = streams[name]
    debug = files[stream_tree.DEBUG]
    offset = debug.rindex('#endif')
    files[stream_tree.DEBUG] = (debug[:offset]+'namespace dice { namespace hfe { '
        'static const bool assertionsEnabled = false; } }\n'+stream_tree.ASSERT_MACRO+'\n\n'+debug[offset:])
    return {'src/'+k: v for k, v in files.items()}


def population(config, doc, image, *, gaps=None):
    rows = derive(image)[0]
    owners = {(r['symbol_table'], r['symbol_index']): r for r in rows}
    indexed = defaultdict(dict)
    db = disasm.open_index(config, PROGRAM, expected_sha=doc['program_sha256'])
    if db is None:
        raise ReconError('missing listing, run recon disasm '+PROGRAM)
    with closing(db):
        for metadata, in db.execute('SELECT metadata FROM functions WHERE coverage=1'):
            row = json.loads(metadata)
            if (gaps is not None and row.get('unit_basis') == 'ambiguous'
                    and row['binding'] == 'global' and row['alias'] == 'false' and row['size']
                    and isinstance(row.get('prototype'), str) and row['prototype']):
                key = row['symbol_table'], row['symbol_index']
                true = owners.get(key)
                sid = '%d:%d' % key
                if (not true or sid in gaps or any(str(row[k]) != str(true[k]) for k in (
                        'name', 'address', 'size', 'binding', 'unit_table', 'unit_index',
                        'unit', 'unit_basis', 'unit_candidates'))):
                    raise ReconError('inconsistent gap listing '+sid)
                gaps[sid] = true, row['prototype']
                continue
            unit = f"{row['unit_table']}:{row['unit_index']}"
            if (unit not in doc['units'] or row['binding'] not in ('global', 'local')
                    or row['alias'] != 'false' or not row['size']):
                continue
            key = row['symbol_table'], row['symbol_index']
            true = owners.get(key)
            symbol = '%d:%d' % key
            if (not true or symbol in indexed[unit] or any(str(row[k]) != str(true[k]) for k in
                    ('name', 'address', 'size', 'binding', 'unit_table', 'unit_index', 'unit'))):
                raise ReconError('inconsistent function listing '+symbol)
            indexed[unit][symbol] = dict(unit=unit, symbol=symbol, prototype=row['prototype'],
                                        address=row['address'], size=row['size'])
    return indexed


def freeze(config):
    study = profiles.plan(config.root/STUDY)
    doc, axes = profiles.component(config, study['discovery'])
    search = calibration.prepare(config, doc, axes)
    evidence = calibration.evidence(search, EXPERIMENT)
    if doc['program'] != PROGRAM or not evidence or evidence['status'] != 'measured':
        raise ReconError('missing candidate compiler experiment')
    if evidence['spec'] != calibration.spec(search, doc, next(iter(search.choices))):
        raise ReconError('unexpected first experiment settings')
    spec = dict(evidence['spec'], includes=study['worker_includes'])
    profile = dict(status='candidate', spec=spec, identity=search.inputs['identity'],
                   judge_sha256=search.inputs['judge_sha256'], fingerprint=digest([search.fingerprint, spec]),
                   **{k: doc[k] for k in ('program', 'program_sha256', 'kit', 'language')})
    files = sources(config, doc)
    indexed = population(config, doc, search.program)
    units, groups, missing = {}, {}, {}
    desc = stream_stage.description(config, spec)
    for unit, name in doc['units'].items():
        source = units[unit] = 'src/'+name.removeprefix(doc['includes'][0]+'/')
        pool = indexed[unit]
        files[source], slots, rejected = auto_slots.map_slots(
            files[source], {k: r['prototype'] for k, r in pool.items()})
        missing.update(rejected)
        groups[unit] = [pool[s] for s in slots]
        desc['units'][unit] = dict(kind='source', source=source, name=search.records[unit],
                                   option_set='streams', bodies=slots)
    build.validate_description(desc)
    queue = interleave(groups)
    spans = [(i['address'], i['size']) for i in queue]
    if calibration.unique_bytes(spans) != sum(n for _, n in spans):
        raise ReconError('overlapping queue definitions')
    if len(queue) < PILOT or len(set(units.values())) != len(units):
        raise ReconError('insufficient independent definitions')
    hashes = {name: sha256(text.encode()).hexdigest() for name, text in files.items()}
    plan = dict(version=1, profile=profile, files=hashes, units=units, description=desc,
                pilot=queue[:PILOT], remainder=queue[PILOT:], excluded=missing)
    root = folder(config)
    path = root/'plan.json'
    if path.exists() and json.loads(path.read_bytes()) != plan:
        raise ReconError('automatic queue inputs changed, preserve and archive the prior run')
    baseline = root/'baseline'
    if baseline.resolve() != baseline:
        raise ReconError('linked automatic baseline folder')
    if not path.exists():
        if any(hashes.get(name) != value for name, value in comparison.source_inputs(baseline).items()):
            raise ReconError('unexpected existing baseline input')
        for name, text in files.items():
            atomic_bytes(build.tree_path(baseline, name), text.encode())
    if comparison.source_inputs(baseline) != hashes:
        raise ReconError('changed frozen source tree')
    if not path.exists():
        atomic_json(path, plan)
    return plan, search.program


def pool_runtime(config, plan, image, key, *, survey_base=None):
    """Bind the kit's startup object to one measured pool owner, without changing its frozen inputs."""
    if survey_base is not None:
        # The study compiles the consumer under alternate settings. Its
        # crtbegin.o is a pinned kit input, copied verbatim in every trial.
        # Prove the entire change before using the frozen provider mapping.
        from . import auto_options
        spec = plan.get('experiments', {}).get(key)
        if spec is None or auto_options.variant(survey_base, key, spec) != plan:
            raise ReconError('changed compiler survey runtime scope')
        plan = survey_base
    if (getattr(config, 'pool_unit', None) != key or set(plan['units']) != {key}
            or plan.get('experiments') or plan['profile']['program'] != PROGRAM):
        raise ReconError('unexpected discovered runtime scope')
    desc = plan['description']
    entry = desc['units'][key]
    if set(desc['units']) != {key} or entry.get('runtime') or entry['kind'] != 'source':
        raise ReconError('unexpected discovered runtime mapping')
    runtime = stream_stage.RUNTIME
    mapping = dict(desc, units={
        key: dict(entry, runtime=runtime),
        runtime: dict(name='crtstuff.c', kind='library', source='', option_set=entry['option_set'],
                      input=stream_units.runtime_input(config))})
    provider = comparison._runtime(config, image, plan['profile'], key, build.validate_description(mapping))
    if not provider:
        raise ReconError('missing discovered startup provider')
    return provider


def _compiler_message(stream, *, selecting=False):
    """Keep the first actual diagnostic through both shorter downstream excerpts."""
    raw = stream.read(256 * 1024)
    if selecting:
        # Fragment selection needs the full sequence of source locations.
        return raw.decode(errors='replace')
    error = re.search(rb'(?m)^.*?(?<!\w)(?:fatal )?error:', raw)
    # A long include stack can hide even the first diagnostic. Keep any
    # continuation lines, including identifiers wrapped by older compilers.
    start = error.start() if error else 0
    return raw[start:start+4096].decode(errors='replace')


def measure(config, plan, image, tree, selected, *, assisted=False, replacements=None, unit_counts=None,
            measurement=None, cache=None, survey_base=None):
    """Build each owner once, retaining ordinary comparison evidence for each body."""
    profile, desc = plan['profile'], plan['description']
    runtime_id = stream_stage.RUNTIME
    owners = {r['unit'] for r in selected}
    providers = set(stream_stage.FILES)
    if assisted:
        providers.update(comparison._EXTRA_RUNTIME_UNITS)
    if owners.intersection(providers):
        owners.add(runtime_id)
    original = comparison.source_inputs(tree)
    replacements = replacements or {}
    if replacements.keys() - original.keys():
        raise ReconError('unexpected additional source')
    hashes = original | {k: sha256(v).hexdigest() for k, v in replacements.items()}
    with calibration.workspace(config) as temp:
        work = Path(temp)
        for name in hashes:
            content = replacements[name] if name in replacements else (tree/name).read_bytes()
            atomic_bytes(work/'tree'/name, content)
        if comparison.source_inputs(work/'tree') != hashes:
            raise ReconError('source changed during queue snapshot')
        atomic_json(work/'build.json', desc)
        isolated = SimpleNamespace(root=work/'tree', original=config.original, kit_config=config)
        manifest = auto_build.compile_units(isolated, PROGRAM, units=list(owners), description=work/'build.json',
                                            manifest=work/'manifest.json',
                                            cache=cache or config.root/'cache/comparison'/PROGRAM/'objects')
    if (manifest['program_sha256'] != profile['program_sha256'] or build.judge_hash() != profile['judge_sha256']
            or len(manifest['units']) != len(owners) or {r['unit'] for r in manifest['units']} != owners):
        raise ReconError('changed queue program, judge or owners')
    rows = {row['unit']: row for row in manifest['units']}
    for key, row in rows.items():
        allowed = ('library',) if key == runtime_id else ('cached', 'built')
        identity = dict(profile['identity'], options=plan.get('experiments', {}).get(key, profile['spec']))
        if row['status'] == 'failed' and row['identity'] == identity and row.get('reason', '').startswith(
                ('compiler exit ', 'dependency scan exit ')):
            with Path(row['log']).open('rb') as stream:
                message = _compiler_message(stream, selecting=getattr(config, 'selecting_methods', False))
            raise comparison.CompileError('queue build failed '+key+' '+row['reason']+'\n'+message)
        if (row['status'] not in allowed or row['kind'] != desc['units'][key]['kind']
                or row['identity'] != identity):
            raise ReconError('queue build failed '+key+' '+row.get('reason', row['status']))
        for path, info in row.get('dependencies', {}).items():
            if info == 'kit' and not path.startswith('/checkout/'):
                continue
            name = path.removeprefix('/checkout/')
            if name not in hashes or info != dict(path=path, sha256=hashes[name]):
                raise ReconError('changed project dependency '+path)
    if measurement is None:
        from . import auto_analysis
        measurement = auto_analysis.for_image(image)
    functions = measurement.base.functions if measurement is not None else derive(image)[0]
    layout = {(r['symbol_table'], r['symbol_index']): r for r in functions}
    results = {}
    for key in sorted(owners-{runtime_id}):
        row = rows[key]
        obj = ELF.read(row['object'])
        if sha256(obj.data).hexdigest() != row['sha256']:
            raise ReconError('changed queue object')
        runtime = None
        if key in providers:
            lib = ELF.read(rows[runtime_id]['object'])
            if sha256(lib.data).hexdigest() != stream_units.CRT_SHA:
                raise ReconError('changed linked runtime')
            runtime = (int(runtime_id.split(':')[1]), lib)
        elif (assisted and getattr(config, 'pool_unit', None) == key
              and any(s.name == stream_units.HANDLE and not s.section for s in obj.symtab)):
            # Discovery cannot know whether an object needs this input
            # before compilation. Production resolves the same undefined symbol.
            runtime = pool_runtime(config, plan, image, key, survey_base=survey_base)
        if measurement is not None and runtime is not None:
            # Canonicalize only after the actual provider has passed all kit
            # and program checks. Consumer eligibility is still per object.
            previous = getattr(measurement, 'queue_provider', None)
            if previous and previous[0] == runtime[0] and previous[1].data == runtime[1].data:
                runtime = previous
            else:
                measurement.queue_provider = runtime
        shared = {} if measurement is None else dict(_measurement=measurement)
        judge, report, _ = run_unit(image, obj, int(key.split(':')[1]), runtime=runtime, **shared)
        # Scheduling hints must stay out of replayable function assessments.
        if unit_counts is not None:
            unit_counts[key] = dict(object_sha256=row['sha256'], counts=report['counts'])
        if runtime and getattr(config, 'pool_unit', None) == key:
            stream_units.runtime_proof(image, runtime, report)
        for item in selected:
            if item['unit'] != key:
                continue
            sid = item['symbol']
            if plan.get('provisional_owner') == key:
                from . import auto_gaps
                target = auto_gaps.checked_target(image, judge, key, sid, layout[tuple(map(int, sid.split(':')))])
            else:
                target = assessment.resolve(image, key, sid, layout=layout)
            result = assessment.from_report(image, obj, target, judge, report, runtime=runtime)
            results[sid] = dict(result, dependencies=row['dependencies'], object_sha256=row['sha256'],
                                source_sha256=hashes[plan['units'][key]])
    if original != comparison.source_inputs(tree):
        raise ReconError('source changed during queue comparison')
    return results


def prepare(config):
    plan, image = freeze(config)
    root = folder(config)
    results = measure(config, plan, image, root/'baseline', plan['pilot']+plan['remainder'])
    path = root/'baseline.json'
    record = dict(plan=digest(plan), results=results)
    if path.exists():
        if json.loads(path.read_bytes()) != record:
            raise ReconError('baseline replay differs, retained the frozen run')
    elif (root/'run.json').exists():
        raise ReconError('missing frozen results for an existing run')
    else:
        atomic_json(path, record)
    return results
