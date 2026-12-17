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
from . import comparison, source, type_catalog, type_declarations, type_inventory, type_reconcile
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


_CALL_ARG = r'(?:const +)?(?:int|char|void|bool) *\*?'
_CALLBACK = re.compile(r'(?:void|int|bool) +\( *\* *[a-zA-Z_]\w* *\) *\( *(?:'
                       +_CALL_ARG+r'(?: *, *'+_CALL_ARG+r')*)? *\) *;')
_ARRAY = re.compile(r'char +[a-zA-Z_]\w* *\[ *([A-Z_]\w*) *\+ *1 *\] *;')
_PRIMITIVES = re.compile(r'(?:bool|char|short|int|float|double|unsigned int) +[A-Za-z_]\w*'
                         r'(?: *, *[A-Za-z_]\w*)+; *(?:};)?', re.ASCII)
_NAME = r'[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*'
_ARG = rf'(?:const +)?{_NAME}\*?'
_MAP_TYPE = rf'{_NAME}(?:< *{_ARG}(?: *, *{_ARG})? *>)?\*?'
_MAP = re.compile(rf'std::map< *{_MAP_TYPE} *, *{_MAP_TYPE}(?: *, *{_NAME})? *> +[A-Za-z_]\w* *;')


def _issues(text, parsed, syntax_only):
    """Discovery needs no layout inference for ordinary C++98 callback and array fields."""
    if not syntax_only:
        return parsed['issues']
    code = source.masked(text)
    lines = code.split('\n')
    remaining = []
    for issue in parsed['issues']:
        match = re.fullmatch(r'line (\d+) unsupported (macro or function pointer|field or macro) member', issue)
        if match:
            line = lines[int(match[1])-1].strip()
            if match[2].startswith('macro') and _CALLBACK.fullmatch(line):
                continue
            if match[2].startswith('field') and _PRIMITIVES.fullmatch(line):
                continue
            if match[2].startswith('field') and '>>' not in line and _MAP.fullmatch(line):
                continue
            if (match[2].startswith('field') and (array := _ARRAY.fullmatch(line))
                    and re.search(r'\benum\s*\{\s*'+array[1]+r'\s*=\s*[1-9]\d{0,3}\s*\}\s*;', code)):
                continue
        remaining.append(issue)
    return remaining


def _convert(path, data, graph, *, syntax_only=False):
    """Reparse the actual pinned bytes and reject unhandled constructs."""
    issues = ['unresolved include '+name for name in graph['unresolved'][path]]
    try:
        text = data.decode('utf-8-sig')
        parsed = type_declarations.analyze(text)
        issues.extend(_issues(text, parsed, syntax_only))
        converted = parsed['converted']
        comparison.style(converted, header=True)
        if not issues:
            check = type_declarations.analyze(converted)
            if check['changes'] or _issues(converted, check, syntax_only):
                issues.append('conversion needs further edits')
    except (ValueError, ReconError, RecursionError) as error:
        issues.append(str(error))
    if issues:
        return None, [], issues
    edits = [dict(line=e['line'], kind=e['kind']) for e in parsed['changes']]
    return converted.encode(), edits, []


_OPAQUE = re.compile(r'(?m)^[ \t]*enum[ \t]+([A-Za-z_]\w*)[ \t]*:[ \t]*int[ \t]*;[ \t]*$')
_TEMPLATE = re.compile(r'\btemplate\s*<\s*(class)\s+([A-Za-z_]\w*)\s*>\s*inline\s+\2\s*\*?\s*\w+\s*\(')


# These headers use local declaration lists. Pin the whole file, including
# every invocation, so no unrelated macro or token-pasting rule is interpreted.
_CONTRACTS = {
    'cafa97c44a5f4601de45ad91ad81a4277a0e1189a42291cbc62a453756df2dc9': ('BF2_NETWORKABLE_CONTRACT',),
    '4c9fe030212dc9679c0a861417141ebc766917b4da4767cc5d25a3c964f56fb5': ('BF2_TEMPLATE_LEAF', 'BF2_TEMPLATE_LEAF_IBASE'),
    'f0a45ab5261ab0805bd0d937dc5ea1f0f3443e958b642596ccb91aee26547847': ('BF2_COMP_TEMPLATE_CONTRACT',),
}
_SERVER = 'b3b3410e454defde7bc27f55b3785112424223645879fc033f457b6e8b557303'


def contracts(data):
    """Expand only reviewed class declaration lists, preserving virtual order."""
    keys = _CONTRACTS.get(sha256(data).hexdigest())
    if not keys:
        return data
    text = data.decode('utf-8-sig')
    for name in keys:
        define = re.search(r'^#define '+name+r'(\(cls\))? +\\\n((?:.*\\\n)*.*)\n', text, re.M)
        if not define:
            return data
        declarations = ' '.join(define[2].replace('\\\n', ' ').split())
        text = text[:define.start()]+text[define.end():]
        call = re.compile(r'\b'+name+(r'\((\w+)\)' if define[1] else '')+r'(?=;)')
        replacements = list(call.finditer(source.masked(text)))
        if not replacements:
            return data
        for site in reversed(replacements):
            value = re.sub(r'\bcls\b', site[1], declarations) if define[1] else declarations
            text = text[:site.start()]+value+text[site.end():]
    return text.encode()


def _server_interface(path, data):
    """Keep telemetry, the complete interface and wire helpers in the network draft.

    The concrete implementation needs a newer atomic type. Any consumer that
    requires its layout or methods must stay blocked at the compiler.
    """
    if path != 'IO/Network/ProtocolLayer/NetServer.h' or sha256(data).hexdigest() != _SERVER:
        return data
    data = data.replace(b'#if !defined(_WIN32)\n#include <atomic>\n#endif\n', b'')
    return re.sub(rb'^class NetServer : public INetServer\n.*?^};', b'class NetServer;', data,
                  flags=re.M | re.S)


def discovery(path, data, graph, *, dedicated=False, linux_ia32=False):
    """Fallback for skipped private drafts. The caller must check_discovery on the assembled unit."""
    original = _convert(path, data, graph)
    if not original[2] or graph['unresolved'][path]:
        return original
    try:
        if linux_ia32 is True and dedicated is True:
            expanded = contracts(data)
            narrowed = _server_interface(path, expanded)
            if narrowed != data:
                kind = 'forward-declaration' if narrowed != expanded else 'declaration-list'
                result, more, issues = _retry(path, narrowed.decode('utf-8-sig'), graph, dedicated)
                if not issues:
                    return result, [dict(kind=kind, line=1)]+more, []
        text = data.decode('utf-8-sig')
        try:
            result = _retry(path, text, graph, dedicated)
            if not result[2]:
                return result
        except ReconError:
            pass
        if linux_ia32 is True:
            from . import header_platform
            changed, edits = header_platform.reduce(path, text, dedicated=dedicated)
            if edits:
                result, more, issues = _retry(path, changed, graph, dedicated)
                if not issues:
                    return result, edits+more, []
    except (ValueError, ReconError, RecursionError):
        pass
    return original


def _retry(path, text, graph, dedicated):
    from . import auto_headers
    edits = []
    if dedicated is True and '!DEDICATED' in text:
        clean = auto_headers._clean(text.encode())
        reduced = auto_headers._reduce(clean, True, False)
        if reduced != clean:
            edits.extend(dict(kind='inactive-client', line=i)
                         for i, line in enumerate(clean.splitlines(), 1)
                         if auto_headers._CLIENT.fullmatch(line))
            text = reduced
    if 'enum' in text or 'template' in text:
        code = source.masked(text)
        changes = [(m.start(1), m.end(1), 'typename', 'template-parameter')
                   for m in _TEMPLATE.finditer(code)]
        for m in _OPAQUE.finditer(code):
            start, end = m.end(1), code.index(';', m.end(1))+1
            if text[start:end] == code[start:end]:
                changes.append((start, end, ' {};', 'opaque-enum'))
        for start, end, value, kind in sorted(changes, reverse=True):
            edit = dict(line=code.count('\n', 0, start)+1, kind=kind)
            if kind == 'opaque-enum':
                edit['name'] = code[:start].split()[-1]
            edits.append(edit)
            text = text[:start]+value+text[end:]
    result, more, issues = _convert(path, text.encode(), graph, syntax_only=True)
    return result, sorted(edits+more, key=lambda e: e['line']), issues


def check_discovery(values, cache):
    """Only use empty named enum drafts for isolated parameter declarations.

    No values, representation or signedness are inferred. Reject even a possible
    second declaration in another namespace, or any use in an implementation.
    """
    names = set()
    for key, data in values.items():
        item = cache.get(key.removeprefix('src/'))
        if item and item[0] == data:
            names.update(e['name'] for e in item[1] if e['kind'] == 'opaque-enum')
    for name in sorted(names):
        word = re.compile(r'\b'+name+r'\b')
        parameter = re.compile(r'[(,]\s*'+name+r'(?:\s+[a-zA-Z_]\w*)?\s*(?=[,)])')
        stream = re.compile(r'std::(?:ostream& +operator<<\(std::ostream&, *'+name+
                            r'|istream& +operator>>\(std::istream&, *'+name+r'&)\);')
        definitions = 0
        for key, data in values.items():
            if name.encode() not in data:
                continue
            for line in source.masked(data.decode('utf-8-sig')).splitlines():
                if not word.search(line):
                    continue
                if key.endswith('.h') and re.fullmatch(r'\s*enum\s+'+name+r' \{\};\s*', line):
                    definitions += 1
                elif key.endswith('.h') and stream.fullmatch(line.strip()):
                    continue
                elif (not key.endswith('.h') or not re.fullmatch(
                        r'[\w: *&]+\([\w: ,*&]+\)\s*(?:const\s*)?(?:=\s*0\s*)?;', line.strip())
                      or word.search(parameter.sub('', line))):
                    raise ValueError('unresolved opaque enum use '+name)
        if definitions != 1:
            raise ValueError('ambiguous opaque enum '+name)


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
