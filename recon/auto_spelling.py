"""Use equivalent demangler spellings only as locators in the pinned reference."""
from collections import defaultdict
import re

from . import auto_dedicated, auto_gaps, calibration


_STRING = re.compile(r'(?<![\w:])std::basic_string<(char|wchar_t), std::char_traits<\1>, '
                     r'std::allocator<\1>>(?!\w)')


def canonical(prototype):
    """Keep scopes, cv-qualifiers, all type arguments and word boundaries significant."""
    compact = re.sub(r'(?<=>) +(?=>)', '', prototype)
    return _STRING.sub(lambda m: 'std::string' if m[1] == 'char' else 'std::wstring', compact)


def alternatives(rows, population, gaps):
    """A second path or signature at the same address rules out a spelling fallback."""
    indexed = defaultdict(list)
    for (address, spelling), sites in rows.items():
        indexed[address].append((spelling, sites))
    result = {}

    def locate(address, prototype):
        if (not isinstance(prototype, str) or not prototype or (address, prototype) in rows
                or len(indexed.get(address, ())) != 1):
            return
        spelling, sites = indexed[address][0]
        if len(sites) == 1 and isinstance(spelling, str) and canonical(prototype) == canonical(spelling):
            result[address, prototype] = sites

    for group in population.values():
        for item in group.values():
            locate(item['address'], item['prototype'])
    for row, prototype in gaps.values():
        locate(row['address'], prototype)
    return result


def expand(parent, image, records, population, rows, units, extra, gaps, revision, files, pinned,
           projected):
    """Build a second, disjoint proposal without changing any original projection."""
    from . import auto_discover
    if not auto_dedicated._enabled(parent['profile']):
        return {}
    aliases = alternatives(rows, population, gaps)
    if not aliases:
        return {}
    combined = rows | aliases
    provisional = auto_gaps.proposals(image, {k: v for k, v in units.items() if k not in extra},
                                      gaps, combined, auto_discover.PREFIX)

    def alternative(item):
        return (item['address'], item['prototype']) in aliases

    candidates = {key: path for key, path in units.items()
                  if any(alternative(i) for group in (population, provisional)
                         for i in group.get(key, {}).values())}
    if not candidates:
        return {}
    inventory, drafts, graph, _, spans = projected
    expanded, _ = auto_discover._project(parent, image, records, population, combined, candidates,
                                          extra, provisional, revision, files, pinned,
                                          available=units, graph=graph, preserve_lines=True)
    details, proposals = expanded[:2]
    additional = {}
    for key, (plan, values) in proposals.items():
        located = sorted(i['symbol'] for i in plan['remainder'] if alternative(i))
        if not located:
            continue
        prior = drafts.get(key)
        occupied = {i['symbol'] for i in prior[0]['remainder']} if prior else set()
        if not occupied <= {i['symbol'] for i in plan['remainder']}:
            continue
        proposed = [(i['address'], i['size']) for i in plan['remainder'] if i['symbol'] not in occupied]
        if not proposed or calibration.unique_bytes(spans+proposed) != sum(s for _, s in spans+proposed):
            continue
        spans.extend(proposed)
        plan['reference_spelling'] = located
        if prior:
            # Keep the existing queue as the primary enrollment. A failed
            # build or a measured extension must pass its own replay gates.
            additional[key] = plan, values
            continue
        inventory['skipped'].pop(key, None)
        inventory['units'][key] = details['units'][key]
        if key in details['methods']:
            inventory['methods'][key] = details['methods'][key]
        drafts[key] = plan, values
    return additional
