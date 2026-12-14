"""Bounded type reconstruction in isolated snapshots, with no publication."""
from hashlib import sha256
import json
from types import SimpleNamespace

from match import ELF
from . import (build, calibration, profiles, type_allocations, type_camera, type_header,
               type_layout, type_parent_layout, type_refinements, type_signatures)
from .type_evidence import TypeEvidence
from .util import atomic_bytes, atomic_json, digest

STREAM_PLANS = ('stream', 'stream-checks', 'stream-interfaces')


def commands(parser):
    actions = parser.add_subparsers(dest='operation', required=True)
    inspect = actions.add_parser('inspect', help='read a named ia32 vtable, prototypes and layout evidence')
    inspect.add_argument('program')
    inspect.add_argument('table')
    catalog = actions.add_parser('catalog', help='index the pinned headers and linked class tables')
    catalog.add_argument('program')
    batch = actions.add_parser('batch', help='compare bounded reference header candidates without model calls')
    batch.add_argument('plan')
    batch.add_argument('--retry-blocked', action='store_true', help='retry failed generation, compilation or layout diagnostics')
    batch.add_argument('--limit', type=int, required=True, help='maximum new candidate comparisons')
    stage = actions.add_parser('stream-stage', help='rebuild the isolated stream sources with worker paths')
    stage.add_argument('--pilot', action='store_true', help='allow a measured profile in this isolated check')
    units = actions.add_parser('stream-units', help='compare stream and seek objects in the registration build')
    units.add_argument('plan')
    for name in ('propose', 'check', 'audit', 'factories'):
        action = actions.add_parser(name)
        action.add_argument('plan')
        if name == 'check':
            action.add_argument('--site', help='reviewed raw call to migrate after checking the header')
    return actions


def inspect(config, program, name, *, trace=False):
    image = ELF.read(config.original(program))
    reader = TypeEvidence(image)
    table = reader.describe(name)
    if name == type_camera.CAMERA:
        layout = type_camera.observe(config, program, image, table)
        layout['allocations'] = []
        layout['minimum_size'] = max([s['subobject_offset']+4 for s in table['groups']]+
                                     [r['offset']+r['size'] for r in layout['fields']])
    else:
        layout = type_layout.infer(image, table)
        layout['allocations'] = type_allocations.observe(image, table, layout)
        if name in type_parent_layout.TABLES:
            layout = type_parent_layout.enrich(image, table, layout)
            layout['thunks'], layout['open_slots'] = type_camera.dispatch(type_camera._Symbols(image), table)
    result = dict(program=program, original=sha256(image.data).hexdigest(), table=table,
                  signatures=type_signatures.signatures(config, program, image, table), layout=layout)
    if trace:
        from . import destructor_trace
        result['destructor'] = destructor_trace.observe(config, program, reader, table)
    return result


def unique(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError('duplicate request field')
    return result


def request(config, path):
    doc = json.loads(config.path(path).read_bytes(), object_pairs_hook=unique)
    if not isinstance(doc, dict):
        raise ValueError('expected an object')
    return doc


def inputs(config, ref):
    doc, axes = profiles.component(config, ref)
    if axes or doc['language'] != 'c++' or len(doc['includes']) != 1:
        raise ValueError('expected a fixed C++ snapshot with one include root')
    prefix = doc['includes'][0]+'/'
    sources = {}
    for name, expected in doc['pins'].items():
        if not name.startswith(prefix):
            raise ValueError('source outside include root '+name)
        data = build.tree_path(config.root, name).read_bytes()
        if sha256(data).hexdigest() != expected:
            raise ValueError('changed source '+name)
        sources[name[len(prefix):]] = data.decode()
    return doc, prefix, sources


def snapshot(config, path):
    plan = request(config, path)
    calibration.fields(plan, 'version snapshot table unit header', ('refinement',))
    if (type(plan['version']) is not int or plan['version'] != 1
            or ('refinement' in plan and plan['refinement'] not in (*STREAM_PLANS, 'camera'))
            or not all(calibration.text(plan[k]) for k in ('unit', 'table', 'header'))):
        raise ValueError('invalid type plan')
    doc, prefix, sources = inputs(config, plan['snapshot'])
    if plan['unit'] not in doc['units'] or not plan['header'].endswith(('.h', '.hpp')):
        raise ValueError('expected an owning unit and header')
    header = plan['header']
    if header not in sources:
        raise ValueError('header missing from snapshot')
    evidence = inspect(config, doc['program'], plan['table'])
    if evidence['original'] != doc['program_sha256']:
        raise ValueError('original differs from snapshot')
    return SimpleNamespace(config=config, plan=plan, doc=doc, prefix=prefix, sources=sources, evidence=evidence)


def proposal(config, path):
    item = snapshot(config, path)
    plan, doc, prefix, sources, evidence = item.plan, item.doc, item.prefix, item.sources, item.evidence
    header = plan['header']
    source = doc['units'][plan['unit']][len(prefix):]
    generate = type_refinements.camera if plan.get('refinement') == 'camera' else type_header.generate
    text, body, interface = generate(sources[header], sources[source], evidence)
    proposed = {**sources, header: text, source: body}
    paths = [header, source]
    if plan.get('refinement') in STREAM_PLANS:
        type_refinements.stream(item, proposed, interface)
        paths.append(type_refinements.IDS)
        if plan['refinement'] != 'stream':
            from . import stream_checks
            if source != stream_checks.SOURCE:
                raise ValueError('unexpected stream diagnostic unit')
            proposed[source] = stream_checks.candidate(proposed)
        if plan['refinement'] == 'stream-interfaces':
            from . import stream_interfaces
            proposed = stream_interfaces.candidate(proposed)
            paths.extend(p for p in stream_interfaces.HEADERS if p != header)
    record = dict(plan=plan, evidence=evidence, interface=interface,
                  before={p: doc['pins'][prefix+p] for p in paths},
                  after={p: sha256(proposed[p].encode()).hexdigest() for p in paths},
                  status='candidate', scope='isolated', judge=build.judge_hash())
    folder = build.tree_path(config.root, 'state/types/'+digest(record))
    if folder.resolve() != folder:
        raise ValueError('linked type output')
    atomic_json(folder/'proposal.json', record)
    atomic_bytes(folder/'proposal.h', proposed[header].encode())
    atomic_bytes(folder/'definition.cpp', proposed[source].encode())
    if type_refinements.IDS in paths:
        atomic_bytes(folder/'Ids.h', proposed[type_refinements.IDS].encode())
    for path in paths:
        if path not in (header, source, type_refinements.IDS):
            atomic_bytes(build.tree_path(folder, path), proposed[path].encode())
    return SimpleNamespace(config=config, plan=plan, doc=doc, prefix=prefix, folder=folder,
                           evidence=evidence, interface=interface, sources=sources, proposed=proposed)


def run(config, args):
    if args.operation == 'stream-stage':
        from . import stream_stage
        return stream_stage.run(config, pilot=args.pilot)
    if args.operation == 'catalog':
        from . import type_catalog
        return type_catalog.run(config, args.program)
    if args.operation == 'batch':
        from . import type_batch
        return type_batch.run(config, args.plan, args.limit, args.retry_blocked)
    if args.operation == 'inspect':
        return inspect(config, args.program, args.table, trace=True)
    if args.operation == 'audit':
        from . import type_ledger
        return type_ledger.audit(snapshot(config, args.plan))
    item = proposal(config, args.plan)
    if args.operation == 'stream-units':
        from . import stream_units
        return stream_units.run(item)
    if args.operation == 'factories':
        from . import stream_factory
        return stream_factory.run(item)
    result = dict(status='candidate', scope='isolated', folder=str(item.folder.relative_to(config.root)),
                  table=item.interface['table'], declarations=len(item.interface['declarations']),
                  fields=len(item.interface['fields']), inline=item.interface['inline'])
    if args.operation == 'check':
        from . import type_check
        site = request(config, args.site) if args.site is not None else None
        result.update(type_check.run(item, site))
    return result
