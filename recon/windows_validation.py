"""Cross-examine proposed PE ranges with disjoint witnesses from shared objects.

No witness selects an input to match.windows. Confidence describes the
placement, not the bytes or the compiler profile.
"""
from collections import Counter, defaultdict
from pathlib import Path
import re

from match.coff import COFF
from . import retail_dispatch, windows_witness as witness
from .retail_event import require


def _identity(name, linux):
    """Cross-check the full ordinary owner path, not the last component."""
    parsed = re.fullmatch(r'\?(\w+)((?:@\w+)+)@@[AQU]([AB])E.+', name, re.ASCII)
    if not parsed:
        return False
    components = list(reversed(parsed[2][1:].split('@')))+[parsed[1]]
    prefix = ''.join(str(len(word))+word for word in components)
    return linux.startswith(('_ZNK' if parsed[3] == 'B' else '_ZN')+prefix+'E')


def _objects(units, data):
    objects, definitions = {}, defaultdict(list)
    for unit, source in units.items():
        raw = data.get(Path(source).stem+'.obj')
        if raw is None:
            continue
        try:
            obj = COFF(raw)
        except ValueError:
            continue
        objects[unit] = obj
        for name, functions in obj.functions.items():
            definitions[name].extend(functions)
    overloads = Counter(name.partition('@@')[0] for name in definitions if '@@' in name and '@@W' not in name)
    unique = {name: rows[0] for name, rows in definitions.items()
              if len(rows) == 1 and rows[0].external and not rows[0].error
              and overloads[name.partition('@@')[0]] <= 1}
    return objects, unique


def _predictions(pe, objects, functions, fields, fixups):
    """This step has no access to any Linux labels or proposed PE locations."""
    tables, inbound = defaultdict(list), defaultdict(list)
    for obj in objects.values():
        for name, choices in witness.projections(pe, obj, functions, fields):
            tables[name].extend(choices)
    for fn in functions.values():
        edge = witness.caller(pe, fn, fixups)
        if edge and edge['target'] in functions:
            inbound[edge['target']].append(edge)
    evidence = defaultdict(list)
    callers = Counter(e['rva'] for edges in inbound.values() for e in edges)
    callees = defaultdict(set)
    for name, edges in inbound.items():
        for edge in edges:
            callees[edge['target_rva']].add(name)
    ambiguous = {name for name, hits in tables.items() if len(hits) > 1}
    for name, choices in tables.items():
        if len(choices) == 1:
            evidence[name].append(dict(kind='other virtual slots', **choices[0]))
    for name, edges in inbound.items():
        if (len({e['target_rva'] for e in edges}) != 1 or any(
                callers[e['rva']] != 1 or len(callees[e['target_rva']]) != 1 for e in edges)):
            ambiguous.add(name)
            ambiguous.update(e['caller'] for e in edges)
            continue
        if len(edges) < 2:
            continue
        target = edges[0]['target_rva']
        evidence[name].append(dict(kind='named callers', rva=target, edges=edges))
        for edge in edges:
            evidence[edge['caller']].append(dict(kind='direct call', **edge))
    return evidence, ambiguous


def _boundary(pe, entry, fixups, targets):
    require(entry > 0 and not entry % 16, 'unaligned entry')
    raw = next((data[entry-start:entry-start+1024] for start, data in pe.code
                if start <= entry < start+len(data)), b'')
    size, cleanup, calls = witness.flow(raw)
    require(not any(rva in targets for rva in range(entry+1, entry+size)), 'interior address target')
    for off, target in calls.items():
        require(not 0 <= target < size, 'direct call into proposed body')
        pe.read_range(entry+target, 1, executable=True)
        require(not any(field in fixups for field in range(entry+off-3, entry+off+4)),
                'base fixup overlaps relative call')
    return dict(size=size, cleanup=cleanup, calls=len(calls))


def _accept(claim, boundary, witnesses):
    require(claim['size'] == boundary['size'], 'extent disagreement')
    require(all(w['rva'] == claim['rva'] for w in witnesses), 'independent address disagreement')


def _controls(claim, boundary, witnesses, alternatives):
    """Run the same acceptance rules on perturbed extents and swapped addresses."""
    counts = Counter()
    trials = [('wrong_length', dict(claim, size=claim['size']+1))]
    if witnesses:
        trials.extend(('same_spelling', dict(claim, rva=other)) for other in alternatives)
    for kind, changed in trials:
        try:
            _accept(changed, boundary, witnesses)
        except ValueError:
            counts[kind] += 1
        else:
            raise ValueError('negative control unexpectedly accepted')
    return counts


def check(pe, claims, tasks, units, data):
    """Return a separate advisory report. Never delete, alter or upgrade a match."""
    objects, functions = _objects(units, data)
    labels = Counter(row['name'] for row in claims.values())
    entries = Counter(row['rva'] for row in claims.values())
    try:
        fixups = retail_dispatch.highlow(pe)
    except ValueError as error:
        return dict(summary=dict(status='unavailable', reason=str(error), claims=len(claims)), rows={})
    fields = witness.pointers(pe, fixups)
    targets = Counter(fields.values())
    evidence, ambiguous = _predictions(pe, objects, functions, fields, fixups)
    interior = set(targets) | set(pe.exports.values()) | set(entries)
    rows, controls = {}, Counter()
    for sid, claim in claims.items():
        name, entry, size = claim['name'], claim['rva'], claim['size']
        proposed = evidence.get(name, [])
        row = rows[sid] = dict(name=name, rva=entry, size=size, witnesses=proposed, confidence='none')
        try:
            task = tasks[sid]
            require(labels[name] == entries[entry] == 1 and name not in ambiguous, 'ambiguous name or entry')
            require(_identity(name, task['linux_name']) and task['linux_name'] == claim['linux_name'],
                    'owner or method spelling disagreement')
            obj = objects.get(task['unit'])
            require(obj and name in obj.functions and name in functions, 'missing or ambiguous COFF definition')
            require(targets[entry] <= 1, 'shared relocated entry')
            require(not any(h['rva'] < entry < h['rva']+h['size'] for h in claims.values()),
                    'entry inside proposed procedure')
            boundary = row['boundary'] = _boundary(pe, entry, fixups, interior)
            _accept(claim, boundary, proposed)
            fn = functions[name]
            row['coff_basis'] = fn.basis
            try:
                end, cleanup, _ = witness.flow(fn.code)
            except ValueError:
                row['coff_cleanup'] = None
            else:
                require(end == len(fn.code) and cleanup == boundary['cleanup'], 'COFF return disagreement')
                row['coff_cleanup'] = cleanup
            stem = name.split('@')[0]
            others = [h['rva'] for h in claims.values()
                      if h['name'] != name and h['name'].split('@')[0] == stem]
            controls.update(_controls(claim, boundary, proposed, others))
            if proposed:
                row.update(state='corroborated', confidence='high' if row['coff_cleanup'] is not None else 'medium')
            else:
                row.update(state='boundary_only', confidence='low')
        except ValueError as error:
            row.update(state='rejected', reason=str(error))
    states = Counter(r['state'] for r in rows.values())
    summary = dict(status='observed' if rows else 'empty', claims=len(rows),
                   corroborated=states['corroborated'], boundary_only=states['boundary_only'],
                   rejected=states['rejected'], controls_rejected=dict(controls),
                   confidence=dict(Counter(row['confidence'] for row in rows.values())))
    return dict(summary=summary, rows=rows)
