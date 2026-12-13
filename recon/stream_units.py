"""Measure the two stream translation units under the unmodified ia32 unit judge."""
from hashlib import sha256

from match.layout import derive
from match.unit import run_unit
from . import (assessment, build, calibration, stream_factory, stream_peers, stream_registration,
               stream_source as source, type_check)
from .util import atomic_bytes, atomic_json, digest


TARGETS = (source.STREAM, source.UTILITY)
MODULE = stream_factory.MODULE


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


def compare(item, search, before, after, scope, registration, folder):
    lost = check_controls(item, before, after)
    program = search.program
    prior, objects = before
    result, rebuilt = after
    units, summaries, changes = {}, {}, {}
    failures = ['lost probe matches'] if lost else []
    for key, obj in rebuilt.items():
        judge, report, _ = run_unit(program, obj, int(key.split(':')[1]))
        current = units[key] = type_check.unit_facts(judge, report, item.evidence)
        if key in scope:
            atomic_json(folder/(report['unit']['name']+'.json'), report)
            summary = summaries[key] = summarize(scope[key], report, current)
            if any(summary['details'][sid]['group'] != 'startup' for sid in summary['pending']):
                failures.append('unverified non-startup function '+key)
            if any(r['check'] == 'order' and r['state'] != 'exact' for r in report['checks']):
                failures.append('unverified definition order '+key)
        if key in objects:
            old = current if objects[key].data == obj.data else type_check.facts(program, objects[key], key, item.evidence)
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
                units=summaries, stream=stream, registration=counts, registration_checks=checks,
                module_candidate=MODULE, file_candidates=files, ownership='ambiguous')


def run(item):
    if item.plan.get('refinement') != 'stream-interfaces' or item.plan['unit'] != source.STREAM:
        raise ValueError('expected the stream interfaces plan')
    folder = build.tree_path(item.folder, 'stream-units')
    if folder.resolve() != folder:
        raise ValueError('linked stream output')
    path = folder/'report.json'
    atomic_json(path, dict(status='incomplete', proposal=item.folder.name))
    search = calibration.prepare(item.config, item.doc, [])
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
    result = compare(item, search, before, after, scope, registration, folder)
    result.update(scope='isolated', proposal=item.folder.name, original=item.evidence['original'],
                  population=scope, candidate=changed, judge_sha256=search.inputs['judge_sha256'])
    atomic_json(path, result)
    units = {key: {k: v for k, v in row.items() if k not in ('details', 'unplaced')}
             for key, row in result['units'].items()}
    return dict(status=result['status'], scope=result['scope'], failures=result['failures'], units=units,
                probes=result['after'], registration=result['registration'],
                report=str(path.relative_to(item.config.root)))
