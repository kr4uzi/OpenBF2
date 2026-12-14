"""Compare extracted declaration hints with linked ia32 structural observations.

This is deliberately independent of candidate compilation and scoring. In
particular a matching parameter list cannot establish a C++ return type.
"""
from collections import Counter, defaultdict
from itertools import zip_longest
import re

from .type_signatures import qualified


_NAME = r'[A-Za-z_]\w*'
_QUALIFIED = rf'(?:::)?{_NAME}(?:::{_NAME})*'
_PARAM = re.compile(
    rf'(?:(const) )?((?:unsigned|signed)(?: (?:char|short|int|long))?|{_QUALIFIED})(?=\s|[*&]|$)'
    rf'(?: (const))?((?:\s*\*)*\s*&?)\s*({_NAME})?')
_WIDTH = {'int': 4, 'unsigned int': 4, 'unsigned': 4, 'long': 4, 'unsigned long': 4,
          'float': 4, 'double': 8, 'bool': 1, 'char': 1, 'unsigned char': 1,
          'short': 2, 'unsigned short': 2}


def _lookup(owner, name, known):
    if name.startswith('::'):
        return name[2:]
    parts = owner.split('::')[:-1]
    for i in range(len(parts), -1, -1):
        candidate = '::'.join(parts[:i]+[name])
        if candidate in known:
            return candidate
    return name


def _params(text, owner, known):
    if text.strip() in ('', 'void'):
        return []
    # c++filt expands the standard abbreviation Ss on the ia32 target.
    text = text.replace('std::basic_string<char, std::char_traits<char>, std::allocator<char> >',
                        'std::string')
    result = []
    for raw in text.split(','):
        arg = ' '.join(raw.split())
        arg = re.sub(r'\s*=\s*(?:true|false|NULL|-?\d+)$', '', arg)
        match = _PARAM.fullmatch(arg)
        if not match:
            return None
        before, name, after, indirection, label = match.groups()
        if label in _WIDTH or label in ('const', 'volatile', 'long', 'signed'):
            return None
        name = {'unsigned': 'unsigned int', 'signed': 'int', 'signed int': 'int'}.get(name, name)
        name = _lookup(owner, name, known)
        suffix = indirection.replace(' ', '')
        result.append(name+(' const' if suffix and (before or after) else '')+suffix)
    return result


def _width(spelling):
    spelling = ' '.join(spelling.split())
    return 4 if spelling.endswith('*') else _WIDTH.get(spelling)


def _fields(declaration, layout, points):
    annotated = [f for f in declaration['fields'] if f['offset'] is not None]
    names = Counter(f['name'] for f in declaration['fields'])
    result = []
    for word in layout['fields']:
        offset, size = word['offset'], word['size']
        def overlaps(start, length):
            return start < offset+size and offset < start+length
        candidates = [f for f in annotated if overlaps(f['offset'], _width(f['type']) or 1)]
        field = candidates[0] if len(candidates) == 1 else None
        agrees = bool(field and names[field['name']] == 1 and field['offset'] == offset
                      and _width(field['type']) == size
                      and not any(overlaps(p, 4) for p in points))
        result.append(dict(offset=offset, size=size, getters=word['getters'],
                           field=field['name'] if field else None, annotations=candidates,
                           agrees=agrees, evidence=word['evidence']))
    return result


def _bases(decl, node, names, known):
    result = []
    for edge, source in zip_longest(node['bases'], decl['bases']):
        name = names[edge['type']] if edge else None
        agrees = bool(edge and source and not source['virtual'] and edge['public'] == source['public']
                      and _lookup(decl['name'], source['name'], known) == name)
        result.append(dict(name=name, offset=edge['offset'] if edge else None,
                           public=edge['public'] if edge else None, declared=source, agrees=agrees))
    return result


def _compatible(a, b):
    return all(a[k] == b[k] for k in ('parameters', 'const', 'return_type'))


def _ordered(chain, names, hierarchy, classes, known, secondary=None):
    """Keep the primary chain's slots. Check secondary overrides separately.

    A method overriding only a secondary base gets a new primary entry in
    declaration order. Each zero-offset ancestor can introduce additional
    linear interfaces. Its offsets are already relative to the root.
    """
    order, interfaces = {}, {}
    remaining = list(secondary or [])
    for i in reversed(range(len(chain))):
        sid = chain[i]
        owner = names[sid]
        node, decl = hierarchy[sid], classes.get(owner)
        if not decl:
            return None, ['missing declaration for '+owner]
        if decl['issues']:
            return None, [owner+' '+issue for issue in decl['issues']]
        if not all(b['agrees'] for b in _bases(decl, node, names, known)):
            return None, ['base declaration differs for '+owner]
        edges = [(b['type'], b['offset']) for b in node['bases']]
        primary = [(s, 0) for s in chain[i+1:i+2]]
        if edges[:len(primary)] != primary:
            return None, ['no unique primary chain for '+owner]
        for base, offset in edges[len(primary):]:
            if not primary or not order or not remaining or offset <= 0 or offset % 4:
                return None, ['unsupported secondary interface for '+owner]
            group = remaining.pop(0)
            if (base, offset) != (group['types'][0], group['subobject_offset']):
                return None, ['secondary identity or offset differs for '+owner]
            methods, issues = _ordered(group['types'], names, hierarchy, classes, known)
            if issues or not methods or len(methods) != len(group['slots']):
                return None, issues or ['incomplete secondary interface for '+owner]
            for slot, method in enumerate(methods):
                name = method['name']
                prior = interfaces.setdefault(name, dict(method, secondary_slot=slot, secondary_offset=offset))
                if not _compatible(prior, method) or name in order and not _compatible(order[name], method):
                    return None, ['conflicting inherited signatures for '+name]
        seen = set()
        for method in decl['virtuals']:
            name = method['name']
            params = _params(method['parameters'], owner, known)
            if name in seen or params is None:
                return None, ['unsupported or ambiguous virtual '+owner+'::'+name]
            seen.add(name)
            entry = dict(method, owner=owner, path=decl.get('path'),
                         parameters=params, spelling=method['parameters'])
            if name.startswith('~'):
                # All overriding destructors reuse the positions introduced
                # by the first virtual destructor on the primary chain.
                if (secondary is None or name != '~'+owner.split('::')[-1] or params
                        or method['const'] or method['pure'] or method['return_type']):
                    return None, ['unsupported virtual destructor for '+owner]
                for variant in ('D1', 'D0'):
                    prior = order.get(('~', variant))
                    introducer = prior['introduced_by'] if prior else owner
                    order['~', variant] = dict(entry, destructor=variant, introduced_by=introducer)
                continue
            prior = order.get(name, interfaces.get(name))
            if prior and not _compatible(prior, entry):
                # A secondary-only override does not reuse a primary slot.
                # Differing pointer return spellings require an independent
                # direct adjustment edge below. Never infer a type alias.
                if (name in order or prior['parameters'] != params or prior['const'] != method['const']
                        or not all(r['return_type'].endswith('*') for r in (prior, entry))):
                    return None, ['overload or possible covariance for '+owner+'::'+name]
                entry['open_secondary_return'] = prior
            # Replacing an inherited method leaves its insertion index intact.
            order[name] = entry
    if remaining:
        return None, ['unaccounted secondary interfaces']
    derived = names[chain[0]]
    for variant in ('D1', 'D0'):
        method = order.get(('~', variant))
        if method and method['owner'] != derived:
            order['~', variant] = dict(method, name='~'+derived.split('::')[-1], owner=derived,
                                       implicit=True, line=None, path=None)
    return list(order.values()), []


def _slot(group, slot, evidence, known):
    row = dict(index=slot['index'], byte_offset=slot['byte_offset'], targets=slot['targets'])
    if len(slot['targets']) != 1:
        return dict(row, reason='missing or ambiguous target')
    target, = slot['targets']
    sig = evidence['signatures'].get(target.get('target_name', target['name']))
    if not sig or sig['state'] != 'resolved' or sig.get('aliases'):
        return dict(row, reason='unresolved or aliased signature')
    if 'this_adjustment' in target:
        offset = group['subobject_offset']
        pairs = evidence['layout'].get('thunks')
        links = [p for p in pairs or [] if p['symbol'] == target['symbol'] and
                 p['target'] == sig['symbol'] and p['slot'] == slot['index'] and p['offset'] == offset]
        if target['this_adjustment'] != -offset or pairs is not None and len(links) != 1:
            return dict(row, reason='unconfirmed thunk pairing')
        row['adjustment_evidence'] = 'symbol and instructions' if links else 'symbol only'
    elif target['symbol'] != sig['symbol']:
        return dict(row, reason='target identity differs')
    params = _params(sig['parameters'], sig['owner'], known)
    return dict(row, symbol=sig['symbol'], owner=sig['owner'], method=sig['method'], destructor=sig.get('destructor'),
                parameters=params, const=sig['const'], prototype=sig.get('prototype'))


def _same(row, method):
    return (row.get('parameters') is not None and method['name'] == row['method']
            and method['parameters'] == row['parameters'] and method['const'] == row['const']
            and ('destructor' not in method or row['destructor'] == method['destructor']))


def compare(declaration, classes, evidence):
    """Return provisional positional agreements, distinct from named overrides."""
    table, layout = evidence['table'], evidence['layout']
    owner = qualified(table['name'])
    hierarchy = table['hierarchy']
    names = {sid: qualified(node['name']) for sid, node in hierarchy.items()}
    if (owner != declaration['name'] or owner != names[table['type']]
            or classes.get(owner, declaration) != declaration or len(set(names.values())) != len(names)
            or layout['table'] != table['table']):
        raise ValueError('inconsistent class, RTTI or layout identity')
    classes = {**classes, owner: declaration}
    known = set(names.values()) | classes.keys()
    for sig in evidence['signatures'].values():
        known.update(re.findall(r'\w+(?:::\w+)+', sig.get('parameters') or ''))
    bases = _bases(declaration, hierarchy[table['type']], names, known)
    issues = list(declaration['issues'])
    if not all(b['agrees'] for b in bases):
        issues.append('direct base order, name or access differs')
    implementations = defaultdict(list)
    for method in declaration['virtuals']:
        implementations[method['name']].append(dict(method, parameters=_params(
            method['parameters'], owner, known), spelling=method['parameters']))
    for method, rows in implementations.items():
        if len(rows) != 1:
            issues.append('overloaded or repeated virtual '+method)
    groups = []
    # Resolve the independent interfaces first. A missing or contradictory
    # secondary signature also leaves the root override set in doubt.
    for group in reversed(table['groups']):
        chain = group['types']
        offset = group['subobject_offset']
        ordered, reasons = _ordered(chain, names, hierarchy, classes, known,
                                    table['groups'][1:] if offset == 0 else None)
        if offset == 0 and ordered and any(g['issues'] or g['matched'] != g['observed'] for g in groups):
            ordered, reasons = None, ['unresolved secondary interface']
        observed = [_slot(group, slot, evidence, known) for slot in group['slots']]
        for index, method in enumerate(ordered or []):
            prior = method.get('open_secondary_return')
            if not prior:
                continue
            links = [s for g in groups if g['offset'] == prior['secondary_offset'] for s in g['slots']
                     if s['index'] == prior['secondary_slot'] and s.get('adjustment_evidence') == 'symbol and instructions']
            if (len(links) != 1 or index >= len(observed) or not _same(observed[index], method)
                    or links[0].get('symbol') != observed[index].get('symbol')):
                ordered, reasons = None, ['unconfirmed secondary override '+method['name']]
                break
            issues.append('secondary return type spellings differ for '+method['name'])
        if ordered and any(index >= len(observed) or observed[index].get('owner') != owner
                           or not _same(observed[index], method)
                           for index, method in enumerate(ordered) if method.get('destructor')
                           and (method.get('implicit') or method['introduced_by'] != owner)):
            ordered, reasons = None, ['unconfirmed inherited destructor pair for '+owner]
        slots = []
        for row in observed:
            index = row['index']
            source = ordered[index] if ordered and index < len(ordered) else None
            compatible = (source and row.get('owner') in names.values()
                          and (offset != 0 or row['owner'] == source['owner']) and _same(row, source))
            row.update(declaration=source, agrees=bool(compatible))
            if row.get('owner') == owner:
                candidates = implementations[row['method']]
                matches = [m for m in candidates if _same(row, m)]
                row.update(implementation=matches[0] if len(matches) == 1 else None,
                           implementation_agrees=len(matches) == 1)
            slots.append(row)
        if ordered is not None and len(ordered) != len(slots):
            reasons.append('virtual count differs')
        witnesses = [w for w in layout['vptr_writes'] if w['offset'] == offset
                     and w['address_point'] == group['address_point']]
        groups.append(dict(offset=offset, interface=names[chain[0]], observed=len(slots),
                           declared=len(ordered) if ordered is not None else None,
                           matched=sum(r['agrees'] for r in slots), slots=slots, issues=reasons,
                           address_point=group['address_point'], vptr_writes=witnesses))
    groups.reverse()
    fields = _fields(declaration, layout, [g['offset'] for g in groups])
    return dict(owner=owner, table=table['table'], bases=bases, groups=groups, fields=fields,
                issues=issues, limitations=[
                    'Agreement counts cover method names, parameter spellings and const at known positions.',
                    'Namespace lookup uses available class and signature names. Aliases and return types stay open.',
                    'Primary order requires one unambiguous primary chain and resolved secondary interfaces.',
                    'Base offsets come from linked RTTI. Member annotations compare offsets and scalar widths only.'])
