"""Bounded mechanical header trials, never publication or a source of match verdicts."""
from hashlib import sha256
from pathlib import Path
from types import SimpleNamespace

from . import (calibration, comparison, type_catalog, type_check, type_family, type_inventory, type_ledger,
               type_probe, type_reconcile, type_variants, types)
from .config import ReconError
from .type_signatures import qualified
from .util import atomic_bytes, atomic_json, digest, file_hash


VARIANTS = ('converted', 'order', 'inline', 'order-inline')
ERRORS = (ValueError, OSError, ReconError)


def validate(plan, revision, limit):
    calibration.fields(plan, 'version revision snapshot targets')
    if (type(limit) is not int or not 1 <= limit <= 64 or type(plan['version']) is not int
            or plan['version'] != 1 or not revision or revision != plan['revision']
            or not isinstance(plan['targets'], list) or not 1 <= len(plan['targets']) <= 64):
        raise ValueError('expected version 1, configured revision, 1-64 targets and limit 1-64')
    seen = set()
    for row in plan['targets']:
        calibration.fields(row, 'class unit imports variants', ('bases',))
        if (not all(calibration.text(row[k]) for k in ('class', 'unit')) or row['class'] in seen
                or not calibration.strings(row['imports']) or len(set(row['imports'])) != len(row['imports'])
                or not calibration.strings(row['variants']) or not row['variants']
                or len(set(row['variants'])) != len(row['variants']) or set(row['variants']) - set(VARIANTS)):
            raise ValueError('invalid or duplicate type target, import or variant')
        type_family.validate(row)
        seen.add(row['class'])


def projection(sources, declaration, evidence):
    """Resolve ancestors against the pinned headers the compiler will actually see."""
    header = declaration['path']
    files = {p: v.encode() for p, v in sources.items() if p.endswith(type_inventory.SUFFIXES)}
    reachable = type_inventory.closure(type_inventory.graph(files), header)
    _, candidates, _ = type_catalog.declarations({p: files[p] for p in reachable})
    classes = {name: rows[0] for name, rows in candidates.items() if len(rows) == 1}
    classes[declaration['name']] = declaration
    parents = {qualified(n['name']) for n in evidence['table']['hierarchy'].values()}
    used = sorted({classes[name]['path'] for name in parents if name in classes})
    return type_reconcile.compare(declaration, classes, evidence), used


def positions(reconciliation):
    return [dict(offset=g['offset'], interface=g['interface'], observed=g['observed'], matched=g['matched'],
                 issues=g['issues'], unresolved=[s['index'] for s in g['slots'] if not s['agrees']])
            for g in reconciliation['groups']]


def prepare(context, target):
    catalog, doc = context.catalog, context.doc
    name = target['class']
    table = catalog.record['tables'].get(name)
    if not table or not table.get('header') or name not in catalog.classes:
        raise ValueError('requires a unique reference declaration and supported linked table for '+name)
    if target['unit'] not in doc['units']:
        raise ValueError('owner outside pinned snapshot '+target['unit'])
    declaration, header = catalog.classes[name], table['header']
    graph = catalog.record['graph']
    closure = type_inventory.closure(graph, header)
    paths = [header, *target['imports']]
    if header in target['imports'] or set(paths)-set(closure):
        raise ValueError('additional imports must be dependencies of '+header)
    converted = context.sources.copy()
    inputs = {}
    for path in paths:
        if path not in converted or path not in catalog.analyses or not path.endswith(('.h', '.hpp')):
            raise ValueError('missing pinned or readable header '+path)
        analysis = catalog.analyses[path]
        if analysis['issues'] or graph['unresolved'][path]:
            raise ValueError('unresolved header '+path+' '+', '.join(analysis['issues']+graph['unresolved'][path]))
        text = analysis['converted']
        comparison.style(text, header=True)
        inputs[path] = dict(reference=graph['sha256'][path], edits=analysis['changes'],
                            converted=sha256(text.encode()).hexdigest())
        converted[path] = text
    evidence = types.inspect(context.config, doc['program'], table['name'])
    if evidence['original'] != doc['program_sha256'] or evidence['table']['table'] != table['symbol']:
        raise ValueError('original or class identity changed')
    reconciliation, projected = projection(converted, declaration, evidence)
    plan = dict(version=1, snapshot=context.plan['snapshot'], header=header, unit=target['unit'],
                table=table['name'], revision=context.plan['revision'], imports=target['imports'])
    item = SimpleNamespace(config=context.config, plan=plan, doc=doc, prefix=context.prefix,
                           sources=context.sources, evidence=evidence, interface={'partial': True})
    record = dict(plan=plan, reference=inputs, reachable=closure, projected=projected,
                  evidence=evidence, reconciliation=reconciliation)
    parents = type_family.prepare(context, item, target.get('bases'), projection)
    if parents:
        record['bases'] = [p.record for p in parents]
    return SimpleNamespace(item=item, record=record, declaration=declaration, converted=converted, parents=parents)


def layout_report(case, probe):
    """Treat comments as hints. Compare the compiled declaration with independent witnesses."""
    layout = case.item.evidence['layout']
    offsets = probe['offsets']
    conflicts = []
    if probe['size'] < layout['minimum_size']:
        conflicts.append('compiled size below observed minimum')
    if any(row['size'] != probe['size'] for row in layout['allocations']):
        conflicts.append('compiled size differs from observed allocation')
    annotations = {f['name']: f['offset'] for f in case.declaration['fields'] if f['offset'] is not None}
    for name, offset in annotations.items():
        if name in offsets and offsets[name] != offset:
            conflicts.append('compiled offset differs from annotation '+name)
    fields = []
    for row in case.record['reconciliation']['fields']:
        actual = offsets.get(row['field'])
        fields.append(dict(name=row['field'], observed=row['offset'], compiled=actual,
                           agrees=row['agrees'] and actual == row['offset']))
    covered = {f['name'] for f in fields if f['agrees']}
    return dict(probe=probe, fields=fields, annotations=annotations, conflicts=conflicts,
                without_witness=sorted(offsets.keys()-covered),
                minimum=layout['minimum_size'], allocations=layout['allocations'])


def observe_once():
    """Reuse the independent unit assessment only for identical unit and object bytes."""
    cache = {}

    def observe(program, obj, unit, evidence):
        key = (unit, sha256(obj.data).hexdigest())
        if key not in cache:
            cache[key] = type_check.facts(program, obj, unit, None)
        facts = cache[key]
        names = type_check.type_names(evidence)
        return dict(facts, types={k: v for k, v in facts['types'].items() if k in names})

    return observe


def compare(context, case, variant, folder):
    item = case.item
    proposal, edits = type_variants.generate(item, case.declaration, case.record['reconciliation'],
                                             case.converted, variant)
    header = item.plan['header']
    _, declarations, issues = type_catalog.declarations({header: proposal[header].encode()})
    if issues or len(declarations.get(case.declaration['name'], [])) != 1:
        raise ValueError('candidate no longer has a supported class declaration')
    projected, dependencies = projection(proposal, declarations[case.declaration['name']][0], item.evidence)
    paths = set(case.record['reference']) | {p for p in proposal if proposal[p] != item.sources[p]}
    changes = {}
    for path in sorted(paths):
        data = proposal[path].encode()
        changes[path] = dict(before=item.doc['pins'][item.prefix+path], after=sha256(data).hexdigest())
        candidate = folder/'candidate'/path
        if candidate.resolve() != candidate or not candidate.is_relative_to(folder/'candidate'):
            raise ValueError('invalid candidate path')
        atomic_bytes(candidate, data)
    proposal_id = digest([context.identity, case.record, edits, changes])
    atomic_json(folder/'proposal.json', dict(edits=edits, changes=changes, proposal=proposal_id,
                                             reconciliation=projected, dependencies=dependencies))
    item.proposed = proposal
    search = context.search
    if context.before is None:
        context.before = type_check.baseline(item, search, context.folder/'before')
    after = context.before if proposal == item.sources else type_check.measure(item, search, proposal, folder/'after')
    result, units = type_check.compare(item, search.program, context.before, after, observer=context.observe)
    checks = result['type_checks']
    deps = after[0]['builds'][item.plan['unit']]['dependencies']
    required = set(case.record['reference']) | set(dependencies) | set(edits.get('includes', []))
    for path in sorted(required):
        if deps.get('/checkout/'+item.prefix+path, {}).get('sha256') != sha256(proposal[path].encode()).hexdigest():
            result['failures'].append('missing owner dependency '+path)
    if case.layout.get('error'):
        result['failures'].append(case.layout['error'])
    else:
        result['failures'].extend(case.layout['conflicts'])
    result.update(scope='isolated', baseline=search.fingerprint, proposal=proposal_id)
    atomic_json(folder/'comparison.json', result)
    ledger = type_ledger.persist(item, search, after[0], units, proposal=proposal_id, failures=result['failures'])
    lost = {unit: r['lost_facts'] for unit, r in result['units'].items() if r['lost_facts']}
    review = list(result['failures'])
    if checks['open_methods']:
        review.append('unconfirmed methods')
    if not item.evidence['layout']['allocations']:
        review.append('no allocation witness for full size')
    if not case.layout.get('error'):
        if case.layout['probe']['missing'] or any(not f['agrees'] for f in case.layout['fields']):
            review.append('unresolved member offsets')
        if case.layout['without_witness']:
            review.append('members without independent layout evidence')
    for group in positions(projected):
        if group['issues'] or group['unresolved']:
            review.append('unresolved declaration order at +'+str(group['offset']))
    if edits['skipped']:
        review.append('skipped declaration edits')
    review.extend(projected['issues'])
    if case.parents:
        family = type_family.compare(context, case, after, proposal_id, folder, checks,
                                     ledger['table_supported'], diagnostic, positions)
        ledger['family'] = family
        for base in family['bases']:
            problems = base['failures'] + base['issues']
            if not base['table_supported']:
                problems.append('unconfirmed ancestor table')
            problems.extend('unconfirmed target '+r['target'] for r in base['links'] if not r['target_supported'])
            problems.extend('unconfirmed thunk '+r['symbol'] for r in base['links'] if not r['thunk_supported'])
            review.extend(base['owner']+' '+issue for issue in problems)
    return dict(ledger, template=positions(case.record['reconciliation']), candidate=positions(projected),
                status='measured', failures=result['failures'], review=review, lost=result['lost'],
                lost_facts=lost, before=result['before'], after=result['after'], edits=edits,
                unchanged=proposal == item.sources, units=len(units), proposal=proposal_id,
                open_methods=checks['open_methods'], open_thunks=checks['open_thunks'],
                open_fields=[k for k, f in checks['fields'].items() if not f['corroborated']])


def diagnostic(case, search, folder):
    try:
        probe = type_probe.probe(case.item, search, case.converted, case.declaration, folder)
        return layout_report(case, probe)
    except ERRORS as error:
        return dict(error=str(error))


def save(folder, row):
    files = {p.relative_to(folder).as_posix(): file_hash(p) for p in folder.rglob('*')
             if p.is_file() and p != folder/'result.json'}
    record = dict(row=row, files=files, trial=folder.parts[-3:])
    atomic_json(folder/'result.json', dict(record, checksum=digest(record)))


def load(config, folder):
    path = folder/'result.json'
    if not path.exists():
        return None
    doc = types.request(config, path.relative_to(config.root).as_posix())
    checksum = doc.pop('checksum', None)
    if path.is_symlink() or checksum != digest(doc) or doc.get('trial') != list(folder.parts[-3:]):
        raise ValueError('changed trial record '+str(path))
    for name, expected in doc['files'].items():
        source = folder/name
        if (source.resolve() != source or not source.is_relative_to(folder)
                or not source.is_file() or file_hash(source) != expected):
            raise ValueError('changed trial artifact '+name)
    row = doc['row']
    records = [row, *row.get('family', {}).get('bases', [])] if row['status'] == 'measured' else []
    for record in records:
        ledger = config.root/'state/types/ledger'/(record['ledger_sha256']+'.json')
        if (ledger.resolve() != ledger or ledger.relative_to(config.root).as_posix() != record['ledger']
                or file_hash(ledger) != record['ledger_sha256']):
            raise ValueError('changed trial ledger')
    return row


def shortlist(rows):
    """Keep non-regressing table candidates with the most corroboration for investigation."""
    choices = {}
    incomplete = {'open_types', 'unconfirmed_vptr_offsets', 'open_thunks', 'unconfirmed fields'}
    for row in rows:
        if (not row.get('table_supported') or row['lost'] or row['lost_facts']
                or set(row['failures']) - incomplete):
            continue
        if any(not base['table_supported'] or set(base['failures']) - incomplete
               for base in row.get('family', {}).get('bases', [])):
            continue
        score = (row['supported_fields'], row['supported_methods'], row['supported_thunks'],
                 row['after']['exact'])
        current = choices.get(row['owner'])
        if current is None or score > current[0]:
            current = choices[row['owner']] = (score, [])
        if score == current[0]:
            current[1].append(row['variant'])
    return {name: variants for name, (_, variants) in choices.items()}


def summarize(context, rows, new, reused):
    queue = [dict(owner=r['owner'], variant=r['variant'], reasons=r['review'], path=r.get('path'))
             for r in rows if r.get('review')]
    measured = [r for r in rows if r['status'] == 'measured']
    pending = sum(r['status'] == 'pending' for r in rows)
    status = 'partial' if pending or queue else 'measured'
    if not measured and not pending:
        status = 'blocked'
    summary = dict(status=status, scope='isolated', new=new, reused=reused, pending=pending,
                   measured=len(measured), blocked=len(rows)-len(measured)-pending, review=len(queue),
                   shortlist=shortlist(measured),
                   report=(context.folder/'report.json').relative_to(context.config.root).as_posix())
    families = []
    for row in measured:
        if 'family' in row:
            family = row['family']
            families.append(dict(owner=row['owner'], variant=row['variant'],
                                 thunks=family['thunks'], supported_thunks=family['thunks']-len(family['open_thunks']),
                                 methods=family['methods'], supported_methods=family['methods']-len(family['open_methods'])))
    if families:
        summary['families'] = families
    atomic_json(context.folder/'queue.json', queue)
    atomic_json(context.folder/'report.json', dict(summary=summary, trials=rows, inputs=context.inputs))
    return summary


def execute(context, limit, retry):
    rows, new, reused = [], 0, 0
    for target in context.plan['targets']:
        owner = target['class']
        try:
            case = prepare(context, target)
        except ERRORS as error:
            rows.extend(dict(owner=owner, variant=v, status='blocked', review=[str(error)])
                        for v in target['variants'])
            continue
        path = context.suffix+'/'+digest(case.record)
        root = type_catalog.directory(context.config, path)
        case.layout = None
        for variant in target['variants']:
            folder = type_catalog.directory(context.config, path+'/'+variant)
            row = load(context.config, folder)
            failed = row is not None and (
                row['status'] == 'blocked' or row['layout'].get('error') or
                any(b['layout'].get('error') for b in row.get('family', {}).get('bases', [])))
            if row is not None and not (retry and failed):
                reused += 1
            elif new >= limit:
                if row is None:
                    row = dict(status='pending')
                else:
                    reused += 1
            else:
                new += 1
                if case.layout is None:
                    atomic_json(root/'source.json', case.record)
                    case.layout = diagnostic(case, context.search, type_catalog.directory(context.config, path+'/layout'))
                try:
                    row = compare(context, case, variant, folder)
                except ERRORS as error:
                    row = dict(status='blocked', review=[str(error)])
                row['layout'] = case.layout
                save(folder, row)
            rows.append(dict(row, owner=owner, variant=variant, path=folder.relative_to(context.config.root).as_posix()))
    return summarize(context, rows, new, reused)


def run(config, path, limit, retry=False):
    plan = types.request(config, path)
    validate(plan, config.data['reference']['commit'], limit)
    doc, prefix, sources = types.inputs(config, plan['snapshot'])
    search = calibration.prepare(config, doc, [])
    catalog = type_catalog.collect(config, doc['program'], search.program)
    modules = Path(__file__).parent
    files = [*modules.glob('type*.py'), modules/'source.py', modules/'comparison.py', modules/'assessment.py']
    code = {p.name: file_hash(p) for p in files}
    inputs = dict(plan=plan, catalog=catalog.identity, baseline=search.fingerprint, code=code)
    identity = digest(inputs)
    suffix = 'batches/'+identity
    folder = type_catalog.directory(config, suffix)
    context = SimpleNamespace(config=config, plan=plan, doc=doc, prefix=prefix, sources=sources, search=search,
                              inputs=inputs, catalog=catalog, identity=identity, suffix=suffix, folder=folder,
                              observe=observe_once(), before=None)
    return execute(context, limit, retry)
