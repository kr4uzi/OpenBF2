"""Index the pinned headers and named linked tables. Never publish reference text."""
from collections import Counter, defaultdict
from hashlib import sha256
from types import SimpleNamespace

from match import ELF
from . import build, type_declarations, type_inventory
from .type_evidence import TypeEvidence
from .type_signatures import qualified
from .util import atomic_json, digest


def directory(config, suffix):
    path = build.tree_path(config.root, 'state/types/'+suffix)
    if path.resolve() != path:
        raise ValueError('linked type output directory')
    return path


def declarations(files):
    analyses, candidates, problems = {}, defaultdict(list), {}
    for path, data in sorted(files.items()):
        try:
            analysis = type_declarations.analyze(data.decode('utf-8-sig'))
        except (UnicodeError, ValueError, RecursionError) as error:
            problems[path] = [str(error)]
            continue
        analyses[path] = analysis
        for row in analysis['declarations']:
            candidates[row['name']].append(dict(row, path=path))
        if analysis['issues']:
            problems[path] = analysis['issues']
    return analyses, dict(candidates), problems


def linked(reader):
    """Associate only unambiguous, simple C++ names with supported complete tables."""
    tables, problems = {}, {}
    for name in sorted(reader.objects):
        if not name.startswith('_ZTV') or name.startswith('_ZTVN10__cxxabiv1'):
            continue
        try:
            owner = qualified(name)
            table = reader.describe(name)
            node = table['hierarchy'][table['type']]
            if qualified(node['name']) != owner:
                raise ValueError('class identity differs from type information')
            bases = [dict(name=qualified(table['hierarchy'][b['type']]['name']),
                          offset=b['offset'], public=b['public']) for b in node['bases']]
            groups = [dict(offset=g['subobject_offset'], slots=len(g['slots'])) for g in table['groups']]
            tables[owner] = dict(name=name, symbol=table['table'], bases=bases, groups=groups)
        except ValueError as error:
            problems[name] = str(error)
    return tables, problems


def index(revision, files, program, image):
    graph = type_inventory.graph(files)
    analyses, candidates, problems = declarations(files)
    tables, unsupported = linked(TypeEvidence(image))
    queue = []
    for owner, rows in sorted(candidates.items()):
        for row in rows:
            if row['issues']:
                queue.append(dict(kind='declaration', name=owner, path=row['path'], reasons=row['issues']))
        if len(rows) != 1:
            queue.append(dict(kind='duplicate', name=owner, paths=[r['path'] for r in rows]))
        elif rows[0]['virtuals'] and owner not in tables:
            queue.append(dict(kind='no supported table', name=owner, path=rows[0]['path']))
    for owner, row in tables.items():
        choices = candidates.get(owner, [])
        if not choices:
            queue.append(dict(kind='no declaration', name=owner, table=row['symbol']))
        elif len(choices) == 1:
            row['header'] = choices[0]['path']
    for path, reasons in sorted(problems.items()):
        queue.append(dict(kind='header', path=path, reasons=reasons))
    for path, names in graph['unresolved'].items():
        if names:
            queue.append(dict(kind='include', path=path, names=names))
    for name, reason in unsupported.items():
        queue.append(dict(kind='unsupported table', table=name, reason=reason))
    conversions = {path: row['changes'] for path, row in analyses.items() if row['changes']}
    summary = dict(headers=len(files), parsed=len(analyses), include_edges=sum(map(len, graph['edges'].values())),
                   unresolved_includes=sum(map(len, graph['unresolved'].values())),
                   converted_headers=len(conversions), declarations=sum(map(len, candidates.values())),
                   unique_classes=sum(len(rows) == 1 for rows in candidates.values()),
                   supported_table_layouts=len(tables), unique_pairs=sum('header' in row for row in tables.values()),
                   queue=dict(Counter(r['kind'] for r in queue)))
    record = dict(version=1, scope='inventory', revision=revision, prefix='Code/BF2', program=program,
                  original=sha256(image.data).hexdigest(), graph=graph, declarations=candidates,
                  tables=tables, conversions=conversions, queue=queue, summary=summary)
    return SimpleNamespace(record=record, analyses=analyses, classes={
        name: rows[0] for name, rows in candidates.items() if len(rows) == 1})


def collect(config, program, image=None):
    revision, files = type_inventory.headers(config)
    result = index(revision, files, program, image or ELF.read(config.original(program)))
    result.identity = digest(result.record)
    result.folder = directory(config, 'catalog/'+result.identity)
    atomic_json(result.folder/'index.json', result.record)
    atomic_json(result.folder/'queue.json', result.record['queue'])
    return result


def run(config, program):
    catalog = collect(config, program)
    return dict(catalog.record['summary'], status='indexed', revision=catalog.record['revision'],
                catalog=str((catalog.folder/'index.json').relative_to(config.root)))
