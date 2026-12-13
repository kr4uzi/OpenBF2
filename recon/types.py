"""Bounded type reconstruction in isolated snapshots, with no publication."""
from hashlib import sha256
import json
from types import SimpleNamespace

from match import ELF
from . import build, calibration, profiles, type_allocations, type_header, type_layout, type_signatures
from .type_evidence import TypeEvidence
from .util import atomic_bytes, atomic_json, digest


def commands(parser):
    actions = parser.add_subparsers(dest='operation', required=True)
    inspect = actions.add_parser('inspect', help='read a named ia32 vtable, prototypes and layout evidence')
    inspect.add_argument('program')
    inspect.add_argument('table')
    for name in ('propose', 'check'):
        action = actions.add_parser(name)
        action.add_argument('plan')
        if name == 'check':
            action.add_argument('--site', help='reviewed raw call to migrate after checking the header')
    return actions


def inspect(config, program, name):
    image = ELF.read(config.original(program))
    table = TypeEvidence(image).describe(name)
    layout = type_layout.infer(image, table)
    layout['allocations'] = type_allocations.observe(image, table, layout)
    return dict(program=program, original=sha256(image.data).hexdigest(), table=table,
                signatures=type_signatures.signatures(config, program, image, table),
                layout=layout)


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


def proposal(config, path):
    plan = request(config, path)
    calibration.fields(plan, 'version snapshot table unit header')
    if (type(plan['version']) is not int or plan['version'] != 1
            or not all(calibration.text(plan[k]) for k in ('unit', 'table', 'header'))):
        raise ValueError('invalid type plan')
    doc, axes = profiles.component(config, plan['snapshot'])
    if (axes or doc['language'] != 'c++' or len(doc['includes']) != 1
            or plan['unit'] not in doc['units'] or not plan['header'].endswith(('.h', '.hpp'))):
        raise ValueError('expected a fixed C++ snapshot, one include root, owning unit and header')
    prefix = doc['includes'][0]+'/'
    sources = {}
    for name, expected in doc['pins'].items():
        if not name.startswith(prefix):
            raise ValueError('source outside include root '+name)
        data = build.tree_path(config.root, name).read_bytes()
        if sha256(data).hexdigest() != expected:
            raise ValueError('changed source '+name)
        sources[name[len(prefix):]] = data.decode()
    header = plan['header']
    if header not in sources:
        raise ValueError('header missing from snapshot')
    evidence = inspect(config, doc['program'], plan['table'])
    if evidence['original'] != doc['program_sha256']:
        raise ValueError('original differs from snapshot')
    source = doc['units'][plan['unit']][len(prefix):]
    text, body, interface = type_header.generate(sources[header], sources[source], evidence)
    proposed = {**sources, header: text, source: body}
    record = dict(plan=plan, evidence=evidence, interface=interface,
                  before={p: doc['pins'][prefix+p] for p in (header, source)},
                  after={p: sha256(proposed[p].encode()).hexdigest() for p in (header, source)},
                  status='candidate', scope='isolated', judge=build.judge_hash())
    folder = build.tree_path(config.root, 'state/types/'+digest(record))
    if folder.resolve() != folder:
        raise ValueError('linked type output')
    atomic_json(folder/'proposal.json', record)
    atomic_bytes(folder/'proposal.h', text.encode())
    atomic_bytes(folder/'definition.cpp', body.encode())
    return SimpleNamespace(config=config, plan=plan, doc=doc, prefix=prefix, folder=folder,
                           evidence=evidence, interface=interface, sources=sources, proposed=proposed)


def run(config, args):
    if args.operation == 'inspect':
        return inspect(config, args.program, args.table)
    item = proposal(config, args.plan)
    result = dict(status='candidate', scope='isolated', folder=str(item.folder.relative_to(config.root)),
                  table=item.interface['table'], declarations=len(item.interface['declarations']),
                  fields=len(item.interface['fields']), inline=item.interface['inline'])
    if args.operation == 'check':
        from . import type_check
        site = request(config, args.site) if args.site is not None else None
        result.update(type_check.run(item, site))
    return result
