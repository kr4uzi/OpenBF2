"""Use indexed source to propose a run adjoining an original file anchor.

The layout stays ambiguous. Only a fresh unit comparison can establish that
the compiled definitions actually form an admissible claim in that gap.
"""
from collections import Counter, defaultdict
import json
from pathlib import PurePosixPath

from match import Unusable
from match.ownership import identity
from . import build


def candidate(row, unit, filename):
    """Require the same unambiguous file spelling and record inside the gap."""
    if (row.get('unit_basis') != 'ambiguous' or row['unit_index'] or row['binding'] != 'global'
            or not row['size'] or not filename.endswith('.cpp')):
        return False
    files = [r for r in json.loads(row['unit_candidates']) if r['file'].casefold() == filename.casefold()]
    return (len(files) == 1 and files[0]['file'] == filename
            and f"{files[0]['table']}:{files[0]['index']}" == unit)


def proposals(image, units, entries, indexed, prefix):
    """A single address, prototype and source path can nominate a local trial."""
    paths = {prefix+name: key for key, name in units.items()}
    spellings = Counter(name.casefold() for name in units.values())
    starts = Counter(s.value for s in image.symtab if s.kind == 2 and s.section)
    offered = defaultdict(dict)
    for sid, (row, prototype) in entries.items():
        sites = indexed.get((row['address'], prototype))
        if not sites or len(sites) != 1:
            continue
        path, = sites
        key = paths.get(path)
        if (not key or spellings[units[key].casefold()] != 1 or starts[row['address']] != 1
                or not candidate(row, key, PurePosixPath(path).name)):
            continue
        symbols = image.functions.get(row['name'], ())
        if len(symbols) != 1 or build.record_key(symbols[0]) != sid:
            continue
        offered[key][sid] = dict(unit=key, symbol=sid, address=row['address'],
                                 prototype=prototype, size=row['size'])
    return offered


def adjoining(ownership, unit, symbols):
    """An interior run can have several plausible files. Require a local anchor."""
    key = tuple(map(int, unit.split(':')))
    ids = {tuple(map(int, sid.split(':'))) for sid in symbols}
    return {f"{entry['table']}:{entry['index']}" for claim in ownership.claim(key, ids)
            if claim['valid'] and claim['side'] in ('before', 'after') for entry in claim['claimed']}


def checked_target(image, judge, unit, sid, row):
    """Re-establish placement from the object, independent of the source hint."""
    ident = row['symbol_table'], row['symbol_index']
    targets = image.functions.get(row['name'], ())
    definitions = judge.o.functions.get(row['name'], ())
    claims = [claim for claim in judge.claims
              if any((e['table'], e['index']) == ident for e in claim['claimed'])]
    if (image.kind != 2 or judge.p is not image or build.record_key(judge.record) != unit
            or judge.key != identity(judge.record) or not candidate(row, unit, judge.record.name)
            or ident not in judge.owned or len(claims) != 1 or not claims[0]['valid']
            or claims[0]['side'] not in ('before', 'after')
            or len(targets) != 1 or len(definitions) != 1):
        raise Unusable('unconfirmed provisional file boundary '+sid)
    target, definition = targets[0], definitions[0]
    if (build.record_key(target) != sid or identity(target) != ident
            or (target.value, target.size) != (row['address'], row['size'])
            or target.binding != 1 or definition.binding != 1
            or not 0 < target.section < len(image.sections)
            or image.section(target.section).kind == 8 or image.section(target.section).flags & 6 != 6
            or judge.pairs.get(definition.index) != target):
        raise Unusable('unconfirmed provisional binding '+sid)
    return target
