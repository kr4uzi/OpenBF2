"""Re-derive complete bindings and indexed lifecycle methods for the normal owner queue.

No measurement from the console experiment is a source or a proof here. A
module may have a separate reference file for its ordinary lifecycle methods.
"""
from collections import Counter
from hashlib import sha256
from pathlib import Path

from . import auto_console as console, auto_console_inventory, auto_slots, build, calibration, type_inventory
from . import auto_binding_subset as subset
from .config import ReconError


def proposal(owner, selected, data, details, population, index, spans, *, partial=False):
    """Require complete selected bindings, ordinary bodies and an independent indexed signature."""
    if partial:
        ids = {row['number'] for row in selected}
        hooks = [s for row in selected for s in row['hooks'].values()]
        if (len(ids) != len(selected) or len(set(hooks)) != len(hooks) or not hooks
                or any(owner['classes'].get(row['number']) != row for row in selected)):
            raise ValueError('inconsistent console subset')
    count = len(selected) if partial else len(owner['classes'])
    if (not count or len(selected) != count or count > console.MAX_CLASSES
            or details['coverage'] != dict(constructors=count, active=count, dispatch=count, unresolved_layouts=0)
            or not details['initializers'] or details['registration_blockers'] or details['unresolved_layouts']
            or b'unresolved layout' in data or not details['lifecycle']):
        raise ValueError('incomplete console family')
    items = []
    for sid, prototype in details['lifecycle'].items():
        item = population.get(sid)
        if (not item or item['prototype'] != prototype or item['unit'] != owner['unit'] or item['symbol'] != sid
                or index.get((item['address'], prototype)) != {'Code/BF2/Core/ModuleRegistry.cpp'}):
            raise ValueError('no independent module declaration')
        items.append(item)
    proposed = spans+[(i['address'], i['size']) for i in items]
    if calibration.unique_bytes(proposed) != sum(n for _, n in proposed):
        raise ValueError('overlapping console definition')
    marked, slots, rejected = auto_slots.map_slots(data.decode(), details['lifecycle'])
    if rejected or slots.keys() != details['lifecycle'].keys():
        raise ValueError('ambiguous module declaration')
    return marked.encode(), slots, items, proposed


def discover(config, image, records, population, index, excluded, inventory, drafts, profile, spans):
    """Require a unique file record, pinned reference and ordinary owner slots."""
    names = {Path(p).name for p in console._SOURCES.values()}
    names.update(original for original, _ in subset.ALIASES.values())
    counts = Counter(records.values())
    possible = {key for key, name in records.items() if key not in drafts and key not in excluded
                and name in names and counts[name] == 1 and population.get(key)}
    if not possible:
        return
    owners = auto_console_inventory.inventory(config, image, units=possible)
    for key in sorted(owners):
        owner = owners[key]
        selected = console.eligible(owner)
        if not selected:
            continue
        path = console._SOURCES[owner['anchor']]
        target = subset.destination(path, records[key])
        if not target or owner['file'] != records[key]:
            continue
        code = 'src/'+target
        if any(code.casefold() in {p.casefold() for p in plan['files']} for plan, _ in drafts.values()):
            continue
        try:
            revision, headers = type_inventory.headers(config, sources=[path, 'Core/ModuleRegistry.cpp'])
            if revision != inventory['revision']:
                raise ValueError('changed console reference')
            if target == path:
                if len(selected) != len(owner['classes']) or len(selected) > console.MAX_CLASSES:
                    continue
                data, details = console.expand(config, image, owner, selected, headers)
            else:
                selected, data, details = subset.expand(config, image, owner, headers, selected)
            marked, slots, items, proposed = proposal(owner, selected, data, details, population[key], index,
                                                       spans, partial=target != path)
        except (ValueError, KeyError, ReconError) as error:
            inventory['skipped'].setdefault(key, dict(path=path, reason=str(error)[:300]))
            continue
        entry = dict(kind='source', name=records[key], source=code, option_set='candidate', bodies=slots)
        desc = dict(version=1, defaults={}, option_sets=dict(candidate=profile['spec']), units={key: entry})
        build.validate_description(desc)
        reference = sha256(headers[path]).hexdigest()
        plan = dict(version=3, parent=inventory['parent'], revision=revision, profile=profile, description=desc,
                    units={key: code}, files={code: sha256(marked).hexdigest()}, pilot=[], remainder=items,
                    excluded={}, seeds={}, hints={}, reference=reference, console_family=key)
        if target != path:
            plan['console_subset'] = dict(reference=path, total=len(owner['classes']),
                                          numbers=[r['number'] for r in selected],
                                          hooks=sorted(s for r in selected for s in r['hooks'].values()))
        inventory['skipped'].pop(key, None)
        inventory['units'][key] = dict(path=path, bodies=len(items), dependencies=0, source_bytes=len(headers[path]),
                                       source_sha256=reference, console_family=len(selected))
        drafts[key] = plan, {code: marked}
        spans = proposed
