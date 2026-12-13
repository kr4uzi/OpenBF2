"""Rehearse indexed method bodies with measured, potentially incomplete type drafts."""
from contextlib import closing
from hashlib import sha256
from types import SimpleNamespace

from . import (assessment, calibration, disasm, header_drafts, reference, seed_bodies, type_batch,
               type_catalog, type_check, type_variants, types)
from .config import ReconError
from .state import State
from .util import atomic_bytes, atomic_json, digest, file_hash


def commands(parser):
    parser.add_argument('plan', help='pinned type batch plan')
    parser.add_argument('--headers', type=int, default=64, help='maximum draft headers (1–256)')
    parser.add_argument('--trials', type=int, required=True, help='maximum new header variants (1–64)')
    parser.add_argument('--functions', type=int, required=True, help='maximum body comparisons (1–64)')


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha(text):
    return sha256(text.encode()).hexdigest()


def partial(config, row):
    """Keep open properties individually addressable, including for unselected variants."""
    ledger = types.request(config, row['ledger'])
    require(ledger['scope'] == 'isolated' and digest(ledger) == row['ledger_sha256']
            and ledger['owner'] == row['owner'], 'changed participant ledger')
    p = ledger['properties']
    layout = row['layout']
    probe = layout.get('probe', {})
    unresolved = dict(
        types=p['open_types'], bases=[edge for edge in p['bases'] if not edge['corroborated']],
        fields=[f['offset'] for f in p['fields'] if not f['corroborated']],
        offsets=layout.get('without_witness', []), missing=probe.get('missing', []),
        size=p['size']['conflicting'] or not any(
            a['factory_supported'] and a['size'] == probe.get('size') for a in p['size']['allocations']),
        disagreements=[f for f in layout.get('fields', []) if not f['agrees']],
        conflicts=layout.get('conflicts', []),
        lifetime=[k for k, v in p['lifetime'].items() if not v['supported']],
        thunks=[dict(offset=g['offset'], slot=index)
                for g in p['groups'] for index, slot in enumerate(g['slots'])
                if slot.get('thunk_supported') is False],
        methods=p['open_methods'], slots=p['open_slots'], ambiguities=p['ambiguities'],
        vptr_offsets=[g['offset'] for g in p['groups'] if not g['constructor_supported']],
        virtual_targets=[dict(offset=g['offset'], slot=index)
                         for g in p['groups'] for index, slot in enumerate(g['slots'])
                         if not slot['target_supported']],
        limitations=p['limitations'], failures=ledger['header']['failures'])
    return dict(owner=row['owner'], ledger=row['ledger'], ledger_sha256=row['ledger_sha256'],
                compiled_size=probe.get('size'), table_supported=p['table_supported'],
                bases=len(p['bases']), fields=len(p['fields']), unresolved=unresolved)


def validated_trial(context, target, row, drafts):
    """Reproduce the declaration edits from the emitted drafts and check the actual build inputs."""
    config, search = context.config, context.search
    case = type_batch.prepare(context, target)
    item = case.item
    path = context.batch/digest(case.record)/row['variant']
    require(path == config.root/row['path'] and path.resolve() == path, 'unexpected trial path')
    saved = type_batch.load(config, path)
    require(saved and row == dict(saved, owner=target['class'], variant=row['variant'], path=row['path']),
            'trial record changed')
    require(drafts['classes'][target['class']]['path'] == item.plan['header'], 'ambiguous draft header')
    for name, pins in case.record['reference'].items():
        header = drafts['headers'][name]
        require(header['status'] == 'draft', 'draft unavailable for '+name)
        draft = config.root/drafts['folder']/'tree'/name
        require(draft.resolve() == draft and header['reference'] == pins['reference']
                and file_hash(draft) == header['sha256'] == pins['converted'], 'changed header draft '+name)
        case.converted[name] = draft.read_bytes().decode()
    proposed, edits = type_variants.generate(item, case.declaration, case.record['reconciliation'],
                                             case.converted, row['variant'])
    proposal = types.request(config, path/'proposal.json')
    changes = {p: dict(before=item.doc['pins'][item.prefix+p], after=sha(t))
               for p, t in proposed.items() if p in case.record['reference'] or t != item.sources[p]}
    require(edits == proposal['edits'] and changes == proposal['changes']
            and row['proposal'] == proposal['proposal'] == digest([context.batch.name, case.record, edits, changes]),
            'candidate does not reproduce the measured proposal')
    folder = context.batch/'before' if row['unchanged'] else path/'after'
    measured = types.request(config, folder/'measurement.json')
    inputs, result = measured['inputs'], measured['result']
    manifest = dict(search.doc, pins={item.prefix+n: sha(t) for n, t in proposed.items()})
    fingerprint = digest(inputs)
    require(inputs == dict(search.inputs, manifest=manifest) and measured['fingerprint'] == digest([fingerprint, result])
            and row['after'] == result['scores']['probes'], 'candidate inputs changed')
    objects = type_check._objects(SimpleNamespace(config=config, fingerprint=fingerprint), result)
    require(objects.keys() == item.doc['units'].keys(), 'incomplete trial objects')
    ledger = types.request(config, row['ledger'])
    require(ledger['proposal'] == row['proposal'] and ledger['baseline'] == search.fingerprint
            and ledger['header']['sha256'] == sha(proposed[item.plan['header']])
            and all(ledger['objects'][k]['sha256'] == r['sha256']
                    and ledger['objects'][k]['dependencies'] == digest(r['dependencies'])
                    for k, r in result['builds'].items()), 'trial ledger differs from build')
    scores, checks = calibration.gates(search, objects)
    require(checks == result['checks'] and scores == result['scores'], 'trial does not replay')
    item.proposed = proposed
    return case, (result, objects)


def check_body(context, candidate, meta, text, folder):
    """Compare one seed in isolation. Preserve the distinction between a probe and settled binding."""
    case, before = candidate
    item, search = case.item, context.search
    proposed = dict(item.proposed)
    name = meta['destination']
    proposed[name] = text
    symbol, unit = meta['symbol'], meta['unit']
    body = seed_bodies.span(text, meta['method'].partition('(')[0])[-1]
    require(sha(body) == meta['body_sha256'], 'changed candidate body')
    atomic_bytes(folder/'body.cpp', body.encode())
    atomic_bytes(folder/('candidate.h' if name.endswith(('.h', '.hpp')) else 'candidate.cpp'), text.encode())
    prior = before[0]['checks'][symbol]
    if proposed == item.proposed:
        after = before
    else:
        after = type_check.measure(item, search, proposed, folder)
    result, objects = after
    require(result['builds'][unit]['dependencies']['/checkout/'+item.prefix+name]['sha256'] == sha(text),
            'owner did not consume candidate body')
    require(result['spec'] == before[0]['spec'] and result['checks'].keys() == before[0]['checks'].keys(),
            'settings or probe identity changed')
    check = result['checks'][symbol]
    lost = [k for k, r in before[0]['checks'].items()
            if r['state'] == 'exact' and result['checks'][k]['state'] != 'exact']
    changes = {}
    for key, obj in objects.items():
        if result['builds'][key]['sha256'] != before[0]['builds'][key]['sha256']:
            old = context.observe(search.program, before[1][key], key, item.evidence)
            new = context.observe(search.program, obj, key, item.evidence)
            losses = assessment.regressions(old, new)
            if losses:
                changes[key] = losses
    facts = context.observe(search.program, objects[unit], unit, item.evidence)
    settled = type_check.supported(facts, symbol)
    require(file_hash(context.config.original(item.doc['program'])) == item.doc['program_sha256'],
            'original changed during comparison')
    return dict(status='measured', before=prior['state'], before_percentage=prior.get('percentage'),
                state=check['state'], first_difference=check.get('first_differing_offset'),
                percentage=check.get('percentage'), settled=settled, object_sha256=result['builds'][unit]['sha256'],
                lost_probes=sorted(lost), lost_facts=changes, regression=bool(lost or changes))


def schedule(groups, limit):
    """Give each class a turn before using a second method of the same class."""
    for i in range(max(map(len, groups), default=0)):
        for group in groups:
            if not limit:
                return
            if i < len(group):
                yield group[i]
                limit -= 1


def collect(context, state, db, drafts, batch):
    symbols = {f'{s.table}:{s.index}': s for s in context.search.program.symtab if s.kind == 2}
    proposals, groups = [], []
    targets = {r['class']: r for r in context.plan['targets']}
    shortlist = batch['summary']['shortlist']
    for trial in batch['trials']:
        owner, variant = trial['owner'], trial['variant']
        info = dict(owner=owner, variant=variant, status=trial['status'], review=trial.get('review', []))
        proposals.append(info)
        if trial['status'] != 'measured':
            continue
        family = trial.get('family', {})
        info['participants'] = [partial(context.config, r) for r in [trial, *family.get('bases', [])]]
        if family:
            info['dispatch'] = {k: family[k] for k in ('open_methods', 'open_thunks', 'inherited_methods',
                                                       'inherited_thunks')}
        choices = shortlist.get(owner, [])
        if choices != [variant]:
            info['deferred'] = 'tied variants' if variant in choices else 'outside non-regressing shortlist'
            continue
        header = drafts['classes'][owner]['path']
        imports = [header, *targets[owner]['imports']]
        missing = [name for name in imports if drafts['headers'].get(name, {}).get('status') != 'draft']
        if missing:
            info['unavailable_drafts'] = missing
            continue
        candidate = validated_trial(context, targets[owner], trial, drafts)
        case, before = candidate
        methods, issues, matched = seed_bodies.options(context.config, state, db, case, case.item.proposed,
                                                      context.search, symbols, before[0]['checks'])
        info.update(available=[m['symbol'] for m, _ in methods], unresolved_bodies=issues, exact_probes=matched)
        groups.append([(candidate, dict(m, owner=owner, variant=variant,
                                       ledger=trial['ledger_sha256'], proposal=trial['proposal']), text)
                       for m, text in methods])
    return proposals, groups


def run(config, args):
    require(1 <= args.functions <= 64 and 1 <= args.headers <= 256, 'invalid function or header limit')
    plan = types.request(config, args.plan)
    type_batch.validate(plan, config.data['reference']['commit'], args.trials)
    doc, prefix, sources = types.inputs(config, plan['snapshot'])
    program = doc['program']
    require((config.reference/'.git').is_file(), 'run recon setup --only ref first')
    require(not reference.git(config.reference, 'status', '--porcelain'), 'reference has local changes')
    names = [node['class'] for t in plan['targets'] for node in [t, *t.get('bases', [])]]
    with closing(State(config.root)) as state:
        reference.ensure_index(config, state)
        catalog = type_catalog.collect(config, program)
        drafts = header_drafts.generate(config, program, names, args.headers, catalog=catalog)
        summary = type_batch.run(config, args.plan, args.trials)
        batch = types.request(config, summary['report'])
        search = calibration.prepare(config, doc, [])
        inputs = batch['inputs']
        directory = (config.root/summary['report']).parent
        require(inputs['plan'] == plan and inputs['catalog'] == catalog.identity
                and inputs['baseline'] == search.fingerprint and directory.name == digest(inputs),
                'type batch differs from current inputs')
        context = SimpleNamespace(config=config, search=search, batch=directory, plan=plan, catalog=catalog,
                                  doc=doc, prefix=prefix, sources=sources, observe=type_batch.observe_once())
        db = disasm.open_index(config, program, expected_sha=doc['program_sha256'])
        require(db is not None, 'missing pinned disassembly index')
        with closing(db):
            proposals, groups = collect(context, state, db, drafts, batch)
    selected = list(schedule(groups, args.functions))
    identity = digest([directory.name, drafts['identity'], proposals, [m for _, m, _ in selected],
                       file_hash(__file__), file_hash(seed_bodies.__file__)])
    root = type_catalog.directory(config, 'seeds/'+identity)
    report = root/'report.json'
    summary = dict(scope='isolated', status='incomplete', program=program, revision=plan['revision'],
                   drafts=drafts['summary'], draft_report=drafts['folder']+'/report.json',
                   batch=summary['report'], variants=batch['summary']['measured'],
                   selected=len(selected), measured=0, exact_probes=0, settled=0, regressions=0,
                   report=report.relative_to(config.root).as_posix())
    results = []
    payload = dict(summary=summary, proposals=proposals, functions=results)
    atomic_json(report, payload)
    for candidate, meta, text in selected:
        folder = type_catalog.directory(config, 'seeds/'+identity+'/'+digest(meta))
        try:
            outcome = check_body(context, candidate, meta, text, folder)
        except (ValueError, ReconError) as error:
            outcome = dict(status='blocked', reason=str(error))
        else:
            summary['measured'] += 1
            summary['exact_probes'] += int(outcome['state'] == 'exact')
            summary['settled'] += int(outcome['state'] == 'exact' and outcome['settled'] and not outcome['regression'])
            summary['regressions'] += int(outcome['regression'])
        results.append(dict(meta, **outcome, folder=folder.relative_to(config.root).as_posix()))
        atomic_json(report, payload)
    summary['status'] = 'partial' if summary['measured'] else 'blocked'
    atomic_json(report, payload)
    return summary
