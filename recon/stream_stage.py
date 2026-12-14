"""Rebuild only the stream candidate with worker include paths, outside production."""
from hashlib import sha256
from pathlib import Path
from types import SimpleNamespace

from match import ELF
from match.unit import run_unit
from . import build, calibration, comparison, profiles, stream_source, stream_tree, stream_units, type_check
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest, file_hash


ROOT = 'cache/calibration-inputs/stream-profile/'
FILES = {stream_source.STREAM: stream_tree.CPP, stream_source.UTILITY: stream_tree.UTILITY}
RUNTIME = comparison._RUNTIME_UNIT
DEPENDENCIES = {
    stream_source.STREAM: set(stream_tree.PINS) - {stream_tree.UTILITY},
    stream_source.UTILITY: {stream_tree.UTILITY, stream_tree.BASE, stream_tree.STREAM},
}


def selected(config, pilot):
    """Require both file records to select the same, freshly replayed study."""
    path = config.root/profiles._STREAM_PLAN
    study = profiles.prepare(config, profiles.plan(path), path=path)
    _, decision = profiles.ranking(study)
    if not decision:
        raise ReconError('finish stream profile discovery before staging')
    number = decision['winner']
    validation = profiles.locked(study, decision, create=False)
    if not validation:
        raise ReconError('missing independent stream validation')
    profile = None
    for key, name in FILES.items():
        choice = profiles.select(config, path, number, key, pilot=pilot)
        if (choice['unit_name'] != Path(name).name or choice['fingerprint'] != digest([study.key, validation])
                or not pilot and choice['status'] != 'validated'
                or profile and choice != dict(profile, unit_name=choice['unit_name'])):
            raise ReconError('inconsistent stream profile or owner '+key)
        profile = choice
    evidence = calibration.evidence(study.discovery, number)
    if digest(evidence) != decision['evidence'][number]:
        raise ReconError('changed discovery evidence')
    original = {k: evidence['builds'][k]['sha256'] for k in FILES}
    return study.discovery.program, profile, original, validation['holdout']


def sources(config, profile):
    raw = {}
    for name, expected in stream_tree.PINS.items():
        if profile['pins'].get(ROOT+name) != expected:
            raise ReconError('unexpected stream input '+name)
        raw[name] = build.tree_path(config.root, ROOT+name).read_bytes().decode()
    return {'src/'+name: body.encode() for name, body in stream_tree.candidate(raw).items()}


def description(config, spec):
    units = {k: dict(name=Path(n).name, kind='source', source='src/'+n, option_set='streams')
             for k, n in FILES.items()}
    units[RUNTIME] = dict(name='crtstuff.c', kind='library', source='', option_set='streams',
                          input=stream_units.runtime_input(config))
    return dict(version=1, defaults={}, option_sets={'streams': spec}, units=units)


def verify(manifest, profile, expected, hashes):
    if manifest['program_sha256'] != profile['program_sha256']:
        raise ReconError('changed stream executable')
    rows = {r['unit']: r for r in manifest['units']}
    if len(rows) != len(manifest['units']) or rows.keys() != FILES.keys() | {RUNTIME}:
        raise ReconError('unexpected stream build population')
    if hashes.keys() != {'src/'+name for name in stream_tree.PINS}:
        raise ReconError('unexpected staged file set')
    for key, row in rows.items():
        library = key == RUNTIME
        if row['status'] != ('library' if library else 'built'):
            raise ReconError('stream build failed '+key+' '+row.get('reason', row['status']))
        if (row['kind'] != ('library' if library else 'source') or row['option_set'] != 'streams'
                or row['identity'] != dict(profile['identity'], options=profile['spec'])):
            raise ReconError('changed stream compiler or settings '+key)
        wanted = stream_units.CRT_SHA if library else expected[key]
        if row['sha256'] != wanted or file_hash(row['object']) != wanted:
            raise ReconError('stream object differs from pinned input or discovery '+key)
        if not library:
            project = {path: info for path, info in row['dependencies'].items()
                       if info != 'kit' or path.startswith('/checkout/')}
            required = {'/checkout/src/'+name: dict(path='/checkout/src/'+name, sha256=hashes['src/'+name])
                        for name in DEPENDENCIES[key]}
            if project != required:
                raise ReconError('unexpected stream dependency set '+key)
    return rows


def run(config, *, pilot):
    image, profile, expected, holdout = selected(config, pilot)
    files = sources(config, profile)
    hashes = {k: sha256(v).hexdigest() for k, v in files.items()}
    desc = description(config, profile['spec'])
    population = stream_units.population(image)
    results = {}
    with calibration.workspace(config) as temp:
        work = Path(temp)
        tree = work/'tree'
        for name, data in files.items():
            atomic_bytes(tree/name, data)
        atomic_json(work/'build.json', desc)
        isolated = SimpleNamespace(root=tree, original=config.original, kit_config=config)
        manifest = build.build(isolated, profile['program'], units=list(desc['units']),
                               description=work/'build.json', cache=work/'build')
        rows = verify(manifest, profile, expected, hashes)
        provider = ELF.read(rows[RUNTIME]['object'])
        runtime = (int(RUNTIME.split(':')[1]), provider)
        for key in FILES:
            obj = ELF.read(rows[key]['object'])
            judge, report, code = run_unit(image, obj, int(key.split(':')[1]), runtime=runtime)
            proof = stream_units.runtime_proof(image, runtime, report)
            facts = type_check.unit_facts(judge, report, None)
            summary = stream_units.summarize(population[key], report, facts)
            if (code or summary['state'] != 'complete' or summary['pending'] or facts['binding_conflicts']
                    or report['object_sha256'] != expected[key] or proof['object_sha256'] != stream_units.CRT_SHA):
                raise ReconError('incomplete staged comparison '+key)
            results[key] = dict(summary, object_sha256=expected[key], dependencies=rows[key]['dependencies'],
                                facts=facts['facts'], runtime=proof)
    if (build.judge_hash() != profile['judge_sha256']
            or file_hash(config.original(profile['program'])) != profile['program_sha256']):
        raise ReconError('changed stream judge or original')
    folder = build.tree_path(config.root, 'state/stream-stage/'+digest([profile['fingerprint'], hashes, desc]))
    if folder.resolve() != folder:
        raise ReconError('linked stream staging folder')
    if any(hashes.get(k) != v for k, v in comparison.source_inputs(folder).items()):
        raise ReconError('changed staged tree')
    for name, data in files.items():
        atomic_bytes(folder/name, data)
    atomic_json(folder/'build.json', desc)
    result = dict(status='measured', scope='isolated', pilot=pilot, profile=profile['status'],
                  holdout=holdout, folder=str(folder.relative_to(config.root)), sources=hashes,
                  units={k: {n: row[n] for n in ('state', 'supported', 'supported_bytes', 'relocations',
                                                 'object_sha256')} for k, row in results.items()})
    atomic_json(folder/'report.json', dict(result, selection=profile, units=results))
    return result
