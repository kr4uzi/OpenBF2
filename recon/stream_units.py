"""Compare the two stream units with and without the pinned startup object."""
from hashlib import sha256
from pathlib import Path
import tomllib

from match import ELF
from match.layout import derive
from match.unit import run_unit
from . import (assessment, build, calibration, remote, stream_factory, stream_peers, stream_registration,
               stream_source as source, toolchains, type_check)
from .type_evidence import unique
from .util import atomic_bytes, atomic_json, digest


TARGETS = (source.STREAM, source.UTILITY)
MODULE = stream_factory.MODULE
PROGRAM = 'bf2-linux-ia32'
KIT = 'gcc336-i386'
CRT_SHA = 'c4f2f34f2f34f0cfcd838e71159c3b269ebd5946065678c9c6f8b186e9909b68'
INIT = '_Z41__static_initialization_and_destruction_0ii'
HANDLE = '__dso_handle'


def runtime_input(config):
    expect = tomllib.loads((config.root/'toolchains'/KIT/'expect.toml').read_text())
    piece = unique([p for s in expect['original'] if s['name'] == PROGRAM
                    for p in s['pieces'] if p.endswith('/crtbegin.o')], 'crtbegin.o')
    return '/'+piece


def runtime_object(config, image):
    """Select crtbegin.o by the kit's original program list and the linked list head."""
    start = unique([s for s in image.symtab if s.name == '__DTOR_LIST__'], 'destructor list')
    if start.file != 'crtstuff.c' or not start.scope:
        raise ValueError('unexpected runtime file record')
    piece = runtime_input(config)
    command = ['busybox', 'cp', piece, '/work/unit.o']
    with calibration.workspace(config) as work:
        if remote.enabled(config):
            proc = remote.run(config, KIT, command, work=work)
        else:
            proc = toolchains.run(config, KIT, command, work=work, checkout=False, readonly=True, capture=True)
        if proc.returncode:
            raise ValueError('could not read kit crtbegin.o')
        obj = ELF.read(Path(work)/'unit.o')
        if sha256(obj.data).hexdigest() != CRT_SHA:
            raise ValueError('unexpected crtbegin.o digest')
        return start.scope[1], obj


def runtime_proof(image, runtime, report):
    index, obj = runtime
    record = image.file_record(index)
    handle = unique([s for s in image.symtab if s.name == HANDLE], HANDLE)
    proof = report.get('runtime')
    if (not proof or proof.get('object_sha256') != sha256(obj.data).hexdigest()
            or proof.get('unit') != dict(table=record.table, index=index, name=record.name)
            or proof.get('symbol') != dict(table=handle.table, index=handle.index, name=HANDLE, address=handle.value)
            or any(proof.get(name, {}).get('state') != 'exact' for name in ('data', 'dtors'))):
        raise ValueError('missing or inconsistent runtime evidence')
    return proof


def startup(report):
    row = unique([r for r in report['checks'] if r['check'] == 'startup' and r['name'] == INIT], INIT)
    return row['function']


def population(program):
    """Count linked identities before compilation, including local startup and weak emission."""
    groups = {unit: {} for unit in TARGETS}
    for row in derive(program)[0]:
        table = row['symbol_table']
        index = row['emitted_index'] if row['binding'] == 'weak' else row['unit_index']
        unit = f'{table}:{index}'
        if unit not in groups:
            continue
        sid = f"{table}:{row['symbol_index']}"
        if sid in groups[unit] or not row['size']:
            raise ValueError('unusable stream function '+sid)
        groups[unit][sid] = row
    spans = [(r['address'], r['size']) for rows in groups.values() for r in rows.values()]
    if not all(groups.values()) or calibration.unique_bytes(spans) != sum(n for _, n in spans):
        raise ValueError('missing or overlapping stream population')
    return groups


def summarize(rows, report, facts):
    """Keep the official verdict and distinguish unsatisfied startup and whole-program checks."""
    observed = {}
    for check in report['checks']:
        if 'function' not in check:
            continue
        fn = check['function']
        origin = fn['original']
        sid = f"{origin['table']}:{origin['index']}"
        entry = rows.get(sid)
        if (sid in observed or entry is None or origin['address'] != entry['address']
                or fn['original_size'] != entry['size'] or check['name'] != entry['name']):
            raise ValueError('unexpected stream function '+sid)
        supported = (check['state'] == 'exact' and type_check.supported(facts, sid)
                     and facts['functions'][sid]['name'] == check['name'])
        observed[sid] = dict(group=check['check'], state=check['state'],
                             supported=supported, size=entry['size'],
                             plain_differences=fn['differing_plain_bytes'],
                             relocations=len(fn['relocation_fields']), unresolved=fn['differing_relocations'])
    if observed.keys() != rows.keys():
        raise ValueError('incomplete stream function population')
    matched = [r for r in observed.values() if r['supported']]
    pending = [sid for sid, r in observed.items() if not r['supported']]
    return dict(state=report['state'], counts=report['counts'], functions=len(rows), supported=len(matched),
                code_bytes=sum(r['size'] for r in rows.values()), supported_bytes=sum(r['size'] for r in matched),
                pending=pending, relocations=sum(r['relocations'] for r in observed.values()),
                plain_differences=sum(r['plain_differences'] for r in observed.values()),
                extent_boundaries=sum(r['check'] == 'extent' and r['state'] == 'boundary' for r in report['checks']),
                details=observed, unplaced=[r['name'] for r in report['checks']
                                           if r['check'] == 'extent' and r['state'] == 'unverified'])


def check_controls(item, before, after):
    prior, objects = before
    result, rebuilt = after
    if (prior['spec'] != result['spec'] or prior['checks'].keys() != result['checks'].keys()
            or objects.keys() != item.doc['units'].keys() | {MODULE}
            or rebuilt.keys() != objects.keys() | {source.UTILITY}
            or prior['builds'].keys() != objects.keys() or result['builds'].keys() != rebuilt.keys()):
        raise ValueError('changed source, probe or compiler population')
    for unit, build_row in result['builds'].items():
        if unit != source.UTILITY:
            old = prior['builds'][unit]
            if (old['identity'] != build_row['identity'] or old['source'] != build_row['source']
                    or old['dependencies'].keys() - build_row['dependencies'].keys()):
                raise ValueError('changed build or lost dependency '+unit)
        if unit in (MODULE, source.STREAM):
            paths = (source.HEADER, source.IDS)
        elif unit == source.UTILITY:
            paths = (source.PATH, 'IO/Stream/IStream.h')
        else:
            continue
        if any('/checkout/'+item.prefix+p not in build_row['dependencies'] for p in paths):
            raise ValueError('missing stream inputs '+unit)
    return sorted(k for k, r in prior['checks'].items()
                  if r['state'] == 'exact' and result['checks'][k]['state'] != 'exact')


def _paired(program, obj, index, runtime, evidence):
    """Compare the very same stream object twice. Neither result supplies the other's verdict."""
    plain, unaided, _ = run_unit(program, obj, index)
    assisted, report, _ = run_unit(program, obj, index, runtime=runtime)
    runtime_proof(program, runtime, report)
    left, right = startup(unaided), startup(report)
    if (unaided.get('runtime') or unaided['object_sha256'] != report['object_sha256']
            or left['original'] != right['original'] or left['state'] != 'different'
            or left['differing_plain_bytes'] or len(left['differing_relocations']) != 1
            or left['differing_relocations'][0]['candidate_target'] != HANDLE):
        raise ValueError('unexpected unaided stream startup comparison')
    return (type_check.unit_facts(assisted, report, evidence), report,
            type_check.unit_facts(plain, unaided, evidence), unaided)


def compare(item, search, before, after, scope, registration, folder, runtime):
    lost = check_controls(item, before, after)
    program = search.program
    prior, objects = before
    result, rebuilt = after
    units, summaries, changes, unaided = {}, {}, {}, {}
    failures = ['lost probe matches'] if lost else []
    old_stream, assisted, old_plain, plain = _paired(
        program, objects[source.STREAM], int(source.STREAM.split(':')[1]), runtime, item.evidence)
    control = dict(unit=source.STREAM, object_sha256=assisted['object_sha256'],
                   state=assisted['state'], startup=startup(assisted)['state'],
                   unaided=dict(state=plain['state'], startup=startup(plain)['state']))
    proof = assisted['runtime']
    if control['startup'] != 'exact':
        failures.append('unverified control startup')
    for key, obj in rebuilt.items():
        if key in scope:
            current, report, independent, negative = _paired(
                program, obj, int(key.split(':')[1]), runtime, item.evidence)
            if report['runtime'] != proof:
                raise ValueError('different runtime proof across stream comparisons')
            atomic_json(folder/(report['unit']['name']+'.json'), report)
            atomic_json(build.tree_path(folder, 'unaided/'+negative['unit']['name']+'.json'), negative)
            unaided[key] = summarize(scope[key], negative, independent)
            summary = summaries[key] = summarize(scope[key], report, current)
            if summary['state'] != 'complete' or summary['pending']:
                failures.append('incomplete stream unit '+key)
            if any(r['check'] == 'order' and r['state'] != 'exact' for r in report['checks']):
                failures.append('unverified definition order '+key)
            if key == source.STREAM and assessment.regressions(old_plain, independent):
                failures.append('lost unaided stream facts')
        else:
            current = type_check.facts(program, obj, key, item.evidence)
        units[key] = current
        if key in objects:
            old = old_stream if key == source.STREAM else current
            if key != source.STREAM and objects[key].data != obj.data:
                old = type_check.facts(program, objects[key], key, item.evidence)
            changes[key] = assessment.regressions(old, current)
            if changes[key]:
                failures.append('lost unit facts '+key)
    if [k for k, obj in rebuilt.items() if obj.functions.get(source.SEEK)] != [source.UTILITY]:
        failures.append('misplaced or repeated seek helper')
    entries, files = stream_factory.placement(program, registration)
    counts, checks = calibration.score(entries, program, {MODULE: rebuilt[MODULE]})
    if not stream_factory.verified(registration, checks, units[MODULE]):
        failures.append('registration comparison failed')
    for sid, row in entries.items():
        if [k for k, obj in rebuilt.items() if obj.functions.get(row['name'])] != [MODULE]:
            failures.append('missing or duplicated definition '+sid)
    stream = type_check.type_checks(item.evidence, units[source.STREAM])
    if (stream['open_types'] or stream['open_methods'] or stream['open_thunks'] or stream['binding_conflicts']
            or stream['unconfirmed_vptr_offsets'] or not all(f['corroborated'] for f in stream['fields'].values())):
        failures.append('unconfirmed stream type evidence')
    return dict(status='blocked' if failures else 'measured', failures=failures,
                before=prior['scores']['probes'], after=result['scores']['probes'],
                measurements=[digest(prior), digest(result)], lost_probes=lost, lost_facts=changes,
                units=summaries, unaided=unaided, control=control, runtime=proof,
                stream=stream, registration=counts, registration_checks=checks,
                module_candidate=MODULE, file_candidates=files, ownership='ambiguous')


def run(item):
    if (item.plan.get('refinement') != 'stream-interfaces' or item.plan['unit'] != source.STREAM
            or item.doc['kit'] != KIT or item.doc['program'] != PROGRAM):
        raise ValueError('expected the stream interfaces plan')
    folder = build.tree_path(item.folder, 'stream-units')
    if folder.resolve() != folder:
        raise ValueError('linked stream output')
    path = folder/'report.json'
    atomic_json(path, dict(status='incomplete', proposal=item.folder.name))
    search = calibration.prepare(item.config, item.doc, [])
    runtime = runtime_object(item.config, search.program)
    atomic_bytes(build.tree_path(folder, 'runtime/crtbegin.o'), runtime[1].data)
    scope = population(search.program)
    registration = stream_registration.collect(search.program)
    earlier = stream_factory.candidate(item.proposed, registration['rows'], stream_peers.declarations(item.config))
    candidate = source.candidate(earlier, search.program)
    changed = {}
    for name, text in candidate.items():
        if text != item.sources.get(name):
            atomic_bytes(build.tree_path(folder, 'candidate/'+name), text.encode())
            changed[name] = sha256(text.encode()).hexdigest()
    module = (MODULE, stream_factory.MODULE_PATH)
    before = type_check.measure(item, search, earlier, folder/'before', companion=module)
    after = type_check.measure_units(item, search, candidate, folder/'after', (module, (source.UTILITY, source.PATH)))
    result = compare(item, search, before, after, scope, registration, folder, runtime)
    if build.judge_hash() != search.inputs['judge_sha256']:
        raise ValueError('judge changed during stream comparison')
    result.update(scope='isolated', proposal=item.folder.name, original=item.evidence['original'],
                  population=scope, candidate=changed, judge_sha256=search.inputs['judge_sha256'])
    atomic_json(path, result)

    def brief(group):
        return {key: {k: v for k, v in row.items() if k not in ('details', 'unplaced')}
                for key, row in result[group].items()}

    return dict(status=result['status'], scope=result['scope'], failures=result['failures'],
                units=brief('units'), unaided=brief('unaided'), control=result['control'], runtime=result['runtime'],
                probes=result['after'], registration=result['registration'],
                report=str(path.relative_to(item.config.root)))
