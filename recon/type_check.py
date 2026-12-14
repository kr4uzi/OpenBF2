"""Rebuild all pinned units and compare type proposals without issuing receipts."""
from contextlib import closing
from copy import copy
from hashlib import sha256
from pathlib import Path

from match import ELF
from match.unit import run_unit
from . import assessment, build, calibration, disasm, type_calls, type_signatures
from .util import atomic_bytes, atomic_json, digest, file_hash


def _objects(search, result):
    objects = {}
    for unit, row in result['builds'].items():
        if 'failure' in row:
            continue
        folder = search.config.root/'cache/calibration'/search.fingerprint/unit.replace(':', '-')
        path = next((p for p in folder.glob('*/unit.o') if file_hash(p) == row['sha256']), None)
        if path is None:
            raise ValueError('missing object for '+unit)
        obj = ELF.read(path)
        if sha256(obj.data).hexdigest() != row['sha256']:
            raise ValueError('changed object for '+unit)
        objects[unit] = obj
    return objects


def measure(item, baseline, sources, folder, *, companion=None):
    return measure_units(item, baseline, sources, folder, () if companion is None else (companion,))


def measure_units(item, baseline, sources, folder, companions):
    """Keep the pinned files and command, permitting explicitly named additional file records."""
    units = baseline.doc['units'].copy()
    extra = set()
    for unit, path in companions:
        if unit in units or path in item.sources or path in extra:
            raise ValueError('companion would replace an existing input')
        units[unit] = item.prefix+path
        extra.add(path)
    if sources.keys() != item.sources.keys() | extra:
        raise ValueError('snapshot membership changed')
    search = copy(baseline)
    pins = {item.prefix+n: sha256(t.encode()).hexdigest() for n, t in sources.items()}
    search.doc = dict(baseline.doc, pins=pins, units=units)
    if extra:
        search.records = calibration.records_for(search.program, search.doc)
    search.inputs = dict(baseline.inputs, manifest=search.doc)
    search.fingerprint = digest(search.inputs)
    option = calibration.spec(search, search.doc)
    with calibration.workspace(item.config) as temporary:
        work = Path(temporary)
        calibration.snapshot(baseline, work/'tree')
        for name, text in sources.items():
            if name in extra or text != item.sources[name]:
                path = build.tree_path(work/'tree', item.prefix+name)
                if name in extra:
                    path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(text.encode())
        result = calibration.measure(search, work, option)
    atomic_json(folder/'measurement.json', dict(inputs=search.inputs, result=result,
                                                fingerprint=digest([search.fingerprint, result])))
    if result['status'] == 'blocked' or result['builds'].keys() != search.doc['units'].keys():
        failures = [u for u, b in result['builds'].items() if 'failure' in b]
        raise ValueError('incomplete compilation '+', '.join(failures)+' (see measurement.json)')
    for row in result['builds'].values():
        for name, entry in row['dependencies'].items():
            if name.startswith('/checkout/') and pins.get(name.removeprefix('/checkout/')) != entry['sha256']:
                raise ValueError('dependency outside pinned inputs '+name)
    return result, _objects(search, result)


def type_names(evidence):
    names = [evidence['table']['name']]
    for node in evidence['table']['hierarchy'].values():
        names.extend((node['name'], '_ZTS'+node['name'][4:]))
    return names


def facts(program, obj, unit, evidence):
    judge, report, _ = run_unit(program, obj, int(unit.split(':')[1]))
    return unit_facts(judge, report, evidence)


def unit_facts(judge, report, evidence):
    """Keep the fact set tied to the same comparison as the saved unit report."""
    pending = assessment._unsettled(judge, report)
    names = type_names(evidence) if evidence is not None else None
    types, functions, binding = {}, {}, []
    for group in ('checks', 'header_copies'):
        for row in report[group]:
            if row['check'] == 'types' and (names is None or row['name'] in names):
                types.setdefault(row['name'], []).append(dict(group=group, state=row['state'],
                                                               reason=row.get('reason')))
            if 'function' in row:
                original = row['function']['original']
                pair = original['table'], original['index']
                functions['%s:%s' % pair] = dict(name=row['name'], state=row['state'], pending=pending.get(pair))
            if row.get('reason') == 'symbol binding differs':
                binding.append(row['name'])
    return dict(unit_state=report['state'], facts=assessment._facts(judge, report, pending),
                types=types, functions=functions, binding_conflicts=binding)


def supported(unit, symbol):
    row = unit['functions'].get(symbol)
    return bool(row and row['state'] == 'exact' and not row['pending']
                and row['name'] not in unit['binding_conflicts'])


def type_checks(evidence, unit):
    """Keep class data, method bindings and layout witnesses separate."""
    table, layout = evidence['table'], evidence['layout']
    names = type_names(evidence)
    open_types = [n for n in names if n in unit['binding_conflicts'] or
                  [r['state'] for r in unit['types'].get(n, [])] != ['exact']]
    thunks = {t['symbol'] for g in table['groups'] for s in g['slots']
              for t in s['targets'] if 'this_adjustment' in t}
    vptrs = [w for w in layout['vptr_writes'] if w['variant'] == 'C1' and supported(unit, w['symbol'])]
    missing = {g['subobject_offset'] for g in table['groups']} - {w['offset'] for w in vptrs}
    fields = {}
    for field in layout['fields']:
        reads = [r['symbol'] for r in field['evidence'] if 'getter' in r]
        writes = [r['symbol'] for r in field['evidence'] if r.get('variant') == 'C1']
        setters = [r['symbol'] for r in field['evidence'] if 'setter' in r]
        fields[str(field['offset'])] = dict(getters=reads, constructors=writes, setters=setters,
            corroborated=any(r != w and supported(unit, r) and supported(unit, w)
                             for r in reads for w in writes+setters))
    methods = {s['symbol']: dict(name=n, **{k: unit['functions'].get(s['symbol'], {}).get(k)
                                           for k in ('state', 'pending')})
               for n, s in evidence['signatures'].items() if s['symbol']}
    lifetime = {w['symbol']: dict(variant=w['variant'], supported=supported(unit, w['symbol']))
                for w in layout['vptr_writes']}
    allocations = [dict(site, agrees=site['size'] == layout['minimum_size'],
                        factory_supported=supported(unit, site['symbol']))
                   for site in layout['allocations']]
    return dict(types=unit['types'], open_types=open_types, unconfirmed_vptr_offsets=sorted(missing),
                lifetime=lifetime, allocations=allocations,
                methods=methods, open_methods=sorted(s for s in methods if not supported(unit, s)),
                thunks=len(thunks), open_thunks=sorted(s for s in thunks if not supported(unit, s)),
                fields=fields, binding_conflicts=unit['binding_conflicts'])


def compare(item, program, before, after, *, observer=None):
    observe = observer or facts
    old, objects = before
    new, changed = after
    header = '/checkout/'+item.prefix+item.plan['header']
    headers = {header}
    if hasattr(item, 'proposed'):
        headers.update('/checkout/'+item.prefix+path for path, value in item.proposed.items()
                       if path.endswith(('.h', '.hpp')) and value != item.sources[path])
    reports, checked, failures = {}, {}, []
    if not (item.doc['units'].keys() == objects.keys() == changed.keys()
            == old['builds'].keys() == new['builds'].keys()):
        raise ValueError('changed unit set')
    if old['checks'].keys() != new['checks'].keys() or old['spec'] != new['spec']:
        raise ValueError('changed compiler settings or function set')
    lost = sorted(k for k, r in old['checks'].items()
                  if r['state'] == 'exact' and new['checks'][k]['state'] != 'exact')
    if lost:
        failures.append('lost probe matches')
    for unit, candidate in changed.items():
        a, b = old['builds'][unit], new['builds'][unit]
        was_used, used = header in a['dependencies'], header in b['dependencies']
        if was_used and not used or unit == item.plan['unit'] and not used:
            failures.append('missing header dependency '+unit)
        if (headers-{header}) & (a['dependencies'].keys()-b['dependencies'].keys()):
            failures.append('missing additional header dependency '+unit)
        original = observe(program, objects[unit], unit, item.evidence)
        if unit == item.plan['unit']:
            prior = type_checks(item.evidence, original)
        current = original if a['sha256'] == b['sha256'] else observe(program, candidate, unit, item.evidence)
        checked[unit] = current
        losses = assessment.regressions(original, current)
        if losses:
            failures.append('lost unit facts '+unit)
        reports[unit] = dict(before=a['sha256'], after=b['sha256'], consumed=used, previously_used=was_used,
                             headers=sorted(headers & b['dependencies'].keys()),
                             unit_state=current['unit_state'], lost_facts=losses, facts=digest(current['facts']))
    if any(not any(h in r['headers'] for r in reports.values()) for h in headers):
        failures.append('unused proposed header')
    details = type_checks(item.evidence, checked[item.plan['unit']])
    for name in ('open_types', 'unconfirmed_vptr_offsets', 'open_thunks'):
        if details[name]:
            failures.append(name)
    if any(not row['corroborated'] for row in details['fields'].values()):
        failures.append('unconfirmed fields')
    if any(not row['agrees'] for row in details['allocations']):
        failures.append('conflicting allocation size')
    return dict(units=reports, lost=lost, failures=failures, type_checks=details, prior_type_checks=prior,
                before=old['scores']['probes'], after=new['scores']['probes']), checked


def baseline(item, search, folder):
    before = measure(item, search, item.sources, folder)
    saved = calibration.evidence(search, '1')
    if saved and (saved['builds'] != before[0]['builds'] or saved['checks'] != before[0]['checks']):
        raise ValueError('baseline differs from recorded calibration')
    return before


def validate(item, folder):
    search = calibration.prepare(item.config, item.doc, [])
    before = baseline(item, search, folder/'before')
    after = measure(item, search, item.proposed, folder/'after')
    result, units = compare(item, search.program, before, after)
    result.update(scope='isolated', baseline=search.fingerprint, proposal=item.folder.name)
    atomic_json(folder/'comparison.json', result)
    return search, after, units, result


def review_site(item, site):
    """Require the pinned implementation of a specifically identified free function."""
    calibration.fields(site, 'unit caller adapter')
    unit, caller, adapter = site['unit'], site['caller'], site['adapter']
    type_calls._slot(item.interface, adapter)
    if (not calibration.text(unit) or not calibration.text(caller)
            or item.doc['units'].get(unit) != item.prefix+adapter['path']
            or adapter['path'] not in item.proposed
            or sha256(item.proposed[adapter['path']].encode()).hexdigest() != adapter['sha256']):
        raise ValueError('expected a pinned adapter in the caller unit')


def verify_caller(item, search, units, site):
    unit, caller, adapter = site['unit'], site['caller'], site['adapter']
    if not supported(units[item.plan['unit']], adapter['symbol']):
        raise ValueError('unverified virtual method')
    if not supported(units[unit], caller):
        raise ValueError('unverified raw caller')
    target = assessment.resolve(search.program, unit, caller)
    slot = item.interface['slots'][adapter['index']]
    receiver = item.interface['owner']+(' const*' if slot['const'] else '*')
    args = receiver+(', '+slot['parameters'] if slot['parameters'] else '')
    db = disasm.open_index(item.config, item.doc['program'], expected_sha=item.doc['program_sha256'])
    if db is None:
        raise ValueError('missing disassembly index for caller')
    with closing(db):
        if type_signatures._prototype(db, target) != adapter['function']+'('+args+')':
            raise ValueError('caller prototype differs from reviewed adapter')


def migrate(item, search, after, units, result, folder, site):
    verify_caller(item, search, units, site)
    revised, review = type_calls.migrate(item.proposed, item.interface, site['adapter'])
    named = measure(item, search, revised, folder/'named')
    comparison, checked = compare(item, search.program, after, named)
    if not supported(checked[site['unit']], site['caller']):
        comparison['failures'].append('unverified named caller')
    if not supported(checked[item.plan['unit']], review['symbol']):
        comparison['failures'].append('unverified named target')
    if not comparison['units'][site['unit']]['consumed']:
        comparison['failures'].append('caller did not consume proposed header')
    result['migration'] = dict(site=site, review=review, comparison=comparison)
    if comparison['failures']:
        result['failures'].append('named call comparison failed')
    else:
        atomic_bytes(folder/'named.cpp', revised[review['path']].encode())


def run(item, site=None):
    from . import type_ledger
    if site is not None:
        review_site(item, site)
    folder = item.folder/'checks'/digest(site)
    if folder.resolve() != folder:
        raise ValueError('linked check output')
    atomic_json(folder/'report.json', dict(status='incomplete', proposal=item.folder.name, site=site))
    search, after, units, result = validate(item, folder)
    if site is not None and not result['failures']:
        migrate(item, search, after, units, result, folder, site)
    result['status'] = 'blocked' if result['failures'] else 'measured'
    ledger = type_ledger.persist(item, search, after[0], units, proposal=item.folder.name,
                                 failures=result['failures'])
    result.update(ledger)
    atomic_json(folder/'report.json', result)
    return dict(ledger, status=result['status'], report=str((folder/'report.json').relative_to(item.config.root)),
                failures=result['failures'], units=len(units), probes=result['after'],
                open_methods=result['type_checks']['open_methods'],
                consumed=[u for u, row in result['units'].items() if row['consumed']],
                open_fields=[n for n, field in result['type_checks']['fields'].items() if not field['corroborated']])
