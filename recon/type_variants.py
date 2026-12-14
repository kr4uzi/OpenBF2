"""Build isolated alternative placements of existing virtual declarations and bodies."""
from collections import Counter, defaultdict
import posixpath
import re

from . import source, type_declarations, type_header, type_inventory, type_reconcile
from .comparison import style
from .config import ReconError
from .type_signatures import qualified


def _methods(item, decl, comparison, skipped):
    """Join a declaration back to a unique primary implementation by symbol and signature."""
    table = item.evidence['table']
    owner = decl['name']
    if (comparison['owner'] != owner or qualified(table['name']) != owner or
            comparison['table'] != table['table'] or decl.get('path', item.plan['header']) != item.plan['header']):
        raise ValueError('inconsistent declaration or table identity')
    group, = [g for g in comparison['groups'] if g['offset'] == 0]
    primary, = [g for g in table['groups'] if g['subobject_offset'] == 0]
    slots = group['slots']
    if len(slots) != len(primary['slots']):
        raise ValueError('primary slot count differs')
    rows = defaultdict(list)
    for index, (row, raw) in enumerate(zip(slots, primary['slots'])):
        if (row['index'] != index or raw['index'] != index or row['targets'] != raw['targets']):
            raise ValueError('primary slot identity differs')
        if row.get('owner') == owner:
            rows[row['method']].append(row)
    counts = Counter(m['name'] for m in decl['virtuals'])
    for method in decl['virtuals']:
        name = method['name']
        if name.startswith('~'):
            continue
        choices = rows[name]
        if counts[name] != 1 or len(choices) != 1:
            skipped.append(dict(method=name, operation='identify', reason='missing or ambiguous primary method'))
            continue
        row, = choices
        match = row.get('implementation')
        if (not row.get('implementation_agrees') or not match or not type_reconcile._same(row, match)
                or match['spelling'] != method['parameters'] or len(row['targets']) != 1
                or any(match[k] != method[k] for k in ('line', 'access', 'return_type', 'pure', 'standalone'))):
            skipped.append(dict(method=name, operation='identify', reason='implementation signature differs'))
            continue
        target, = row['targets']
        sig = item.evidence['signatures'][target['name']]
        if (sig['state'] != 'resolved' or sig.get('aliases') or sig.get('destructor')
                or sig['symbol'] != target['symbol'] or row['symbol'] != sig['symbol']
                or sig['owner'] != owner or sig['method'] != name or sig['const'] != method['const']):
            raise ValueError('primary method evidence differs for '+name)
        yield method, row['index'], sig.get('weak') is True


def _order(header, methods, changes):
    """Permute only the original line positions of eligible methods within each access level."""
    lines = header.splitlines(keepends=True)
    original = lines.copy()
    by_access = defaultdict(list)
    for method, index, _ in methods:
        if method['standalone']:
            by_access[method['access']].append((index, method['line'], method['name']))
        else:
            changes['skipped'].append(dict(operation='order', method=method['name'],
                                           reason='not a standalone declaration'))
    for entries in by_access.values():
        locations = sorted(line for _, line, _ in entries)
        for dest, (index, line, name) in zip(locations, sorted(entries)):
            if dest != line:
                lines[dest-1] = original[line-1]
                changes['order'].append(dict(method=name, slot=index, from_line=line, to_line=dest))
    return ''.join(lines)


def _after_class(header, decl):
    """Find the terminating semicolon, skipping any nested type or inline body."""
    code = source.masked(header)
    offset = sum(map(len, header.splitlines(keepends=True)[:decl['line']-1]))
    name = re.escape(decl['name'].split('::')[-1])
    head = re.match(r'\s*(?:class|struct)\s+'+name+r'\b[^{};]*\{', code[offset:])
    if head:
        depth = 1
        for pos in range(offset+head.end(), len(code)):
            depth += (code[pos] == '{') - (code[pos] == '}')
            if not depth:
                match = re.match(r'\s*;', code[pos+1:])
                if match:
                    return pos+1+match.end()
                break
    raise ValueError('cannot place definitions after this class')


def _extract(implementation, owner, method):
    """The common mover handles only uncomplicated definitions without nested blocks."""
    name = method['name']
    locations = source.definitions(implementation).get(owner+'::'+name, [])
    if len(locations) != 1:
        raise ValueError('missing or ambiguous out-of-line definition')
    cls = owner.split('::')[-1]
    bodies, remaining = type_header._inline(implementation, cls, [name])
    body, = bodies
    original = body.removeprefix('inline ')
    if implementation.count(original) != 1 or implementation.count('\n', 0, implementation.index(original))+1 != locations[0][0]:
        raise ValueError('definition location differs')
    pattern = (r'([\w: *&]+?)\s+'+re.escape(cls+'::'+name)+
               r'\s*\(([^()]*)\)\s*(const\s*)?\{')
    match = re.match(pattern, source.masked(original))
    if not match or re.search(r'\binline\b', match[1]):
        raise ValueError('already inline or unsupported definition')
    params = type_reconcile._params(match[2], owner, set())
    if (params is None or params != type_reconcile._params(method['parameters'], owner, set())
            or bool(match[3]) != method['const'] or ' '.join(match[1].split()) != method['return_type']):
        raise ValueError('out-of-line signature differs')
    style(body)
    return body, remaining


def _constant_headers(files, header, unit, bodies):
    """Carry over direct includes providing scalar constants referenced by moved bodies."""
    names = set(re.findall(r'\b[A-Z][A-Za-z0-9]*_\w+\b', source.masked('\n'.join(bodies))))
    if not names:
        return []
    graph = type_inventory.graph({p: text.encode() for p, text in files.items()})
    visible = set(type_inventory.closure(graph, header))
    providers = defaultdict(list)
    for path in sorted(set(graph['edges'][unit]) - visible):
        if not path.endswith(('.h', '.hpp')):
            continue
        for name in re.findall(r'(?m)^\s*const\s+(?:unsigned\s+)?(?:int|long|short|float|double|bool)'
                               r'\s+(\w+)\s*=', source.masked(files[path])):
            if name in names:
                providers[name].append(path)
    selected = sorted({rows[0] for rows in providers.values() if len(rows) == 1})
    for path in selected:
        if (not re.fullmatch(r'[A-Za-z0-9_./+-]+', path) or header in type_inventory.closure(graph, path)
                or not re.search(r'(?m)^\s*#ifndef\s+\w+', source.masked(files[path]))):
            raise ValueError('unsafe inline dependency '+path)
        style(files[path], header=True)
    return selected


def _inline(header, implementation, decl, methods, changes, files, path, unit):
    owner = decl['name']
    existing = source.definitions(header)
    bodies = []
    for method, _, weak in sorted(methods, key=lambda item: item[1]):
        if not weak:
            continue
        name = method['name']
        try:
            if (owner+'::'+name in existing or not method['standalone'] or method['pure']):
                raise ValueError('already defined, non-standalone or pure virtual')
            body, remaining = _extract(implementation, owner, method)
        except (ValueError, ReconError) as error:
            changes['skipped'].append(dict(operation='inline', method=name, reason=str(error)))
            continue
        bodies.append(body)
        changes['inline'].append(name)
        implementation = remaining
    if bodies:
        pos = _after_class(header, decl)
        header = header[:pos]+'\n\n'+'\n\n'.join(bodies)+header[pos:]
        includes = _constant_headers(files, path, unit, bodies)
        if includes:
            anchor = re.search(r'(?m)^[ \t]*#include\s+', source.masked(header))
            if not anchor:
                raise ValueError('no include position for inline dependencies')
            directives = ''.join('#include "'+posixpath.relpath(p, posixpath.dirname(path))+'"\n'
                                 for p in includes)
            header = header[:anchor.start()]+directives+header[anchor.start():]
            changes['includes'] = includes
        definitions = source.definitions(header)
        if any(len(definitions.get(owner+'::'+name, [])) != 1 for name in changes['inline']):
            raise ValueError('inline placement changed definition scope')
    return header, implementation


def generate(item, declaration, reconciliation, converted, variant):
    """Return a new source dictionary and observations. Only a build can test each hypothesis."""
    if variant not in ('converted', 'order', 'inline', 'order-inline'):
        raise ValueError('unknown declaration variant')
    proposed = converted.copy()
    changes = dict(variant=variant, order=[], inline=[], skipped=[])
    if variant == 'converted':
        return proposed, changes
    header = item.plan['header']
    path = item.doc['units'][item.plan['unit']]
    if not path.startswith(item.prefix):
        raise ValueError('implementation outside snapshot')
    unit = path[len(item.prefix):]
    current = type_declarations.analyze(proposed[header])
    rows = [d for d in current['declarations'] if d['name'] == declaration['name']]
    if (len(rows) != 1 or rows[0]['issues'] or
            any(rows[0][k] != declaration[k] for k in ('line', 'bases', 'virtuals'))):
        raise ValueError('ambiguous, unsupported or changed declaration')
    methods = list(_methods(item, declaration, reconciliation, changes['skipped']))
    if variant in ('order', 'order-inline'):
        proposed[header] = _order(proposed[header], methods, changes)
    if variant in ('inline', 'order-inline'):
        proposed[header], proposed[unit] = _inline(proposed[header], proposed[unit],
                                                   declaration, methods, changes, converted, header, unit)
    style(proposed[header], header=True)
    return proposed, changes
