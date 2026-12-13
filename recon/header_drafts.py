"""Bounded, unverified C++98 header drafts from the pinned local Git tree.

Resolve classes by report['classes'][name]['path']. Only headers with status
'draft' have bytes under report['folder']/tree. Dependency completeness
covers project headers only. External includes, compilation and independent
matching still require separate checks.
"""
from collections import Counter, defaultdict
from hashlib import sha256
import re
import unicodedata

from match import ELF
from . import comparison, type_catalog, type_declarations, type_inventory, type_reconcile
from .config import ReconError
from .util import atomic_bytes, digest, dumps, file_hash


def _components(edges):
    """Iterative Kosaraju traversal. Each dependency component precedes its users."""
    reverse = defaultdict(list)
    for node, deps in sorted(edges.items()):
        for child in deps:
            reverse[child].append(node)
    visited, order = set(), []
    for root in sorted(edges):
        stack = [(root, False)]
        while stack:
            node, done = stack.pop()
            if done:
                order.append(node)
            elif node not in visited:
                visited.add(node)
                stack.append((node, True))
                stack.extend((child, False) for child in reversed(edges[node]))
    components = []
    while order:
        root = order.pop()
        if root not in visited:
            continue
        stack, group = [root], []
        while stack:
            node = stack.pop()
            if node in visited:
                visited.remove(node)
                group.append(node)
                stack.extend(reverse[node])
        components.append(sorted(group))
    return reversed(components)


def _ancestors(record, roots):
    """Retain divergences between linked direct bases and declaration hints."""
    declarations, tables = record['declarations'], record['tables']
    known = declarations.keys() | tables.keys()
    classes, todo = {}, list(roots)
    while todo:
        name = todo.pop()
        if name in classes:
            continue
        choices = declarations.get(name, [])
        linked = [b['name'] for b in tables.get(name, {}).get('bases', [])]
        issues, declared, path = [], [], None
        if len(choices) == 1:
            row, = choices
            path = row['path']
            declared = [type_reconcile._lookup(name, b['name'], known) for b in row['bases']]
            if name in tables and declared != linked:
                issues.append('declared and linked base names or order differ')
            if any(b['virtual'] for b in row['bases']):
                issues.append('virtual base requires review')
        else:
            issues.append('ambiguous declaration' if choices else 'missing declaration')
        bases = sorted(set(linked+declared))
        classes[name] = dict(path=path, bases=bases, issues=issues)
        todo.extend(bases)
    return classes


def _convert(path, data, graph):
    """Reparse the actual pinned bytes and reject unhandled constructs."""
    issues = ['unresolved include '+name for name in graph['unresolved'][path]]
    try:
        parsed = type_declarations.analyze(data.decode('utf-8-sig'))
        issues.extend(parsed['issues'])
        converted = parsed['converted']
        comparison.style(converted, header=True)
        if not issues:
            check = type_declarations.analyze(converted)
            if check['changes'] or check['issues']:
                issues.append('conversion needs further edits')
    except (ValueError, ReconError, RecursionError) as error:
        issues.append(str(error))
    if issues:
        return None, [], issues
    edits = [dict(line=e['line'], kind=e['kind']) for e in parsed['changes']]
    return converted.encode(), edits, []


def _plan(record, files, roots, limit):
    graph = record['graph']
    classes = _ancestors(record, roots)
    base_paths, problems = defaultdict(set), defaultdict(list)
    for owner, item in classes.items():
        path = item['path']
        if not path:
            for row in record['declarations'].get(owner, []):
                problems[row['path']].append('ambiguous declaration of '+owner)
            continue
        problems[path].extend(item['issues'])
        for base in item['bases']:
            dependency = classes[base]['path']
            if not dependency:
                problems[path].append('unresolved base '+base)
            elif dependency != path:
                base_paths[path].add(dependency)
    reachable = type_inventory.closure(graph, [r['path'] for r in classes.values() if r['path']])
    if len({unicodedata.normalize('NFC', p).casefold() for p in reachable}) != len(reachable):
        raise ValueError('case or normalization collision in header paths')
    edges = {p: sorted(set(graph['edges'][p]) | base_paths[p]) for p in reachable}
    headers, output, order, cycles = {}, {}, [], []
    capped = False
    for group in _components(edges):
        cyclic = len(group) > 1 or group[0] in edges[group[0]]
        if cyclic:
            cycles.append(group)
        order.extend(group)
        pending = {}
        for path in group:
            data, edits, issues = _convert(path, files[path], graph)
            issues.extend(problems[path])
            headers[path] = dict(reference=graph['sha256'][path], dependencies=edges[path],
                                 external=graph['external'][path], edits=edits, issues=issues,
                                 status='blocked' if issues else 'pending', sha256=None)
            if not issues:
                pending[path] = data
        # Preserve a prefix of the same order at every limit, including when
        # the remaining space is too small to contain an entire component.
        if len(output)+len(pending) > limit:
            capped = True
        if not capped:
            for path, data in pending.items():
                output[path] = data
                headers[path].update(status='draft', sha256=sha256(data).hexdigest())
        for path in group:
            row = headers[path]
            opened = [dep for dep in edges[path] if not headers[dep].get('dependency_complete')]
            row.update(open_dependencies=opened,
                       dependency_complete=row['status'] == 'draft' and not opened and not cyclic)
    unresolved = [dict(kind='class', name=name, issues=r['issues'])
                  for name, r in sorted(classes.items()) if r['issues']]
    unresolved.extend(dict(kind='header', path=p, issues=headers[p]['issues'])
                      for p in order if headers[p]['issues'])
    counts = Counter(r['status'] for r in headers.values())
    summary = dict(classes=len(classes), headers=len(headers), draft=counts['draft'], blocked=counts['blocked'],
                   pending=counts['pending'], cycles=len(cycles), unresolved=len(unresolved),
                   bytes=sum(map(len, output.values())))
    report = dict(version=1, scope='draft', revision=record['revision'], program=record['program'],
                  original=record['original'], prefix=record['prefix'], roots=roots, limit=limit,
                  classes=classes, order=order, cycles=cycles, headers=headers, unresolved=unresolved,
                  summary=summary)
    return report, output


def _save(config, report, output):
    identity = digest(report)
    folder = type_catalog.directory(config, 'drafts/'+identity)
    report.update(identity=identity, folder=folder.relative_to(config.root).as_posix())
    tree = folder/'tree'
    if tree.is_symlink() or tree.exists() and not tree.is_dir():
        raise ValueError('invalid draft tree')
    for entry in tree.rglob('*'):
        if entry.is_symlink() or not entry.is_dir() and entry.relative_to(tree).as_posix() not in output:
            raise ValueError('unexpected draft input')
    entries = [(tree/path, data) for path, data in output.items()]
    entries.append((folder/'report.json', dumps(report).encode()))
    for path, data in entries:
        if (path.is_symlink() or path.resolve() != path or
                path.exists() and (not path.is_file() or file_hash(path) != sha256(data).hexdigest())):
            raise ValueError('changed or linked draft output')
    for path, data in entries:
        if not path.exists():
            atomic_bytes(path, data)
    return report


def generate(config, program, roots, limit=64, *, catalog=None):
    """Materialize at most limit headers in ignored state, never in production."""
    if (type(limit) is not int or not 1 <= limit <= 256 or
            not isinstance(roots, (list, tuple)) or not 1 <= len(roots) <= 128 or
            any(not isinstance(n, str) or not re.fullmatch(r'[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*', n)
                for n in roots)):
        raise ValueError('expected 1-128 class names and a draft limit of 1-256')
    revision, files = type_inventory.headers(config)
    original = config.original(program)
    if catalog is None:
        catalog = type_catalog.index(revision, files, program, ELF.read(original))
    else:
        if (digest(catalog.record) != catalog.identity or
                catalog.record['graph'] != type_inventory.graph(files)):
            raise ValueError('changed draft catalog or reference headers')
    record = catalog.record
    if (record['revision'] != revision or record['program'] != program or record['prefix'] != 'Code/BF2'
            or record['original'] != file_hash(original)):
        raise ValueError('draft catalog does not match pinned inputs')
    report, output = _plan(record, files, sorted(set(roots)), limit)
    return _save(config, report, output)
