"""Re-derive small, fully expanded console files for the normal owner queue.

No measurement from the console experiment is a source or a proof here. A
module may have a separate reference file for its ordinary lifecycle methods.
"""
from collections import Counter
from hashlib import sha256
from pathlib import Path

from . import auto_console as console, auto_console_inventory, auto_slots, build, calibration, type_inventory
from .config import ReconError


def proposal(owner, selected, data, details, population, index, spans):
    """Require the complete family, ordinary bodies and an independent indexed signature."""
    count = len(owner['classes'])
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
    """Only add a new file on a unique record and a matching pinned file name."""
    names = {Path(p).name for p in console._SOURCES.values()}
    counts = Counter(records.values())
    possible = {key for key, name in records.items() if key not in drafts and key not in excluded
                and name in names and counts[name] == 1 and population.get(key)}
    if not possible:
        return
    owners = auto_console_inventory.inventory(config, image, units=possible)
    for key in sorted(owners):
        owner = owners[key]
        selected = console.eligible(owner)
        if not selected or len(selected) != len(owner['classes']) or len(selected) > console.MAX_CLASSES:
            continue
        path = console._SOURCES[owner['anchor']]
        code = 'src/'+path
        if (Path(path).name != records[key] or owner['file'] != records[key] or
                any(code in plan['files'] for plan, _ in drafts.values())):
            continue
        try:
            revision, headers = type_inventory.headers(config, sources=[path, 'Core/ModuleRegistry.cpp'])
            if revision != inventory['revision']:
                raise ValueError('changed console reference')
            data, details = console.expand(config, image, owner, selected, headers)
            marked, slots, items, proposed = proposal(owner, selected, data, details, population[key], index, spans)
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
        inventory['skipped'].pop(key, None)
        inventory['units'][key] = dict(path=path, bodies=len(items), dependencies=0, source_bytes=len(headers[path]),
                                       source_sha256=reference, console_family=len(selected))
        drafts[key] = plan, {code: marked}
        spans = proposed
