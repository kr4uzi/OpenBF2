"""Functions which cannot become exact under the present rule of the judge, whatever their source says.

The function judge establishes by its name a reference to uninitialised program storage which the unit's object
leaves undefined, where the conditions of match.function.Judge.storage_by_name hold, and leaves any other
reference to uninitialised data unverified; the unit judge establishes such a reference only where its own rule
says so (match.unit.UnitJudge.uninitialised_verified). A function whose comparison reaches a reference to an
uninitialised object which the unit's object does not define, and which neither rule establishes, can agree in
every byte and still never counts as exact. Unless the layout of the original gives that object to the unit's
own file record, no edit of the unit can change this: the unit would have to define an object of another file.

Membership is decided by the judge's own code: its comparison of each function finds the address which the
original's operand holds, whether it lies in uninitialised data and whether the rule establishes it; the
layout of the judge's measurement tells which file record the object belongs to. A function whose instructions
do not agree yet is judged as it would be once they agree: each of its references to a name which the object
does not define is put to the judge's comparison of a field with the original operand which the judge's own
resolution of the name gives. Nothing of that rule is repeated here, so the class follows a change of match/ by
itself. Only the functions which the planner could offer are judged: those of the unit's scores which are neither
exact nor nameless nor instances of the library. The members of each object are kept in state/bulk/capped.json
under the hash of the judge and of the object.
"""
import json

from match import ELF, Unusable
from . import build, bulk_rows
from .util import atomic_json, digest


CACHE = 'capped.json'
VERSION = 3
# Objects whose members are missing from the cache are judged in a pool of processes from this many on, or in the
# local judge processes of a pass where they are open.
POOL = 6


def members(original, candidate, record, owners, names=None):
    """{(function, original address)} of the functions of an object which the rule caps.

    original: the program, candidate: the object of the unit, record: its file record index in the original,
    owners: {(symbol table, symbol index): layout row} of the original's data objects, as the judge's
    measurement derives them. names: the functions to judge, by default every function of the object.
    """
    from match.unit import UnitJudge
    judge = UnitJudge(original, candidate, record)
    scope = original.file_record(record).scope
    # The judge's deciding function as it stands when the comparison starts. A reference which the name
    # establishes never reaches it.
    deciding = judge.uninitialised_verified
    seen = []

    def observed(sym, address):
        verified = deciding(sym, address)
        if not verified and sym.name and not sym.section:
            # A reference to an object which the unit's object does not define.
            seen.append((sym.name, address))
        return verified
    judge.uninitialised_verified = observed

    def own(name, address):
        """True if the layout gives the object at this address to the unit's own file record."""
        for p in judge.by_name.get(name, ()):
            row = owners.get((p.table, p.index)) if p.value == address else None
            if row and row.get('unit_basis') in ('record', 'anchored', 'bounded') and (
                    (row['unit_table'], row['unit_index']) == scope):
                return True
        return False
    result = set()
    defined = {s.name for s in candidate.symtab if s.kind == 2 and s.section and s.name}
    for name in sorted(defined if names is None else defined & set(names)):
        del seen[:]
        row = judge.compare(name)
        address = (row.get('original') or {}).get('address')
        if address is None:
            continue
        if not any(not own(n, a) for n, a in seen):
            _agreeing(judge, address)
        if any(not own(n, a) for n, a in seen):
            result.add((name, address))
    return result


def _agreeing(judge, address):
    """Put each reference of the function which the judge compared last to a name which the object does not define
    to the judge's comparison of a field, with the operand which the original holds once the instructions agree:
    the original address which the judge resolves the name to, at the place of the reference in the original
    function at address. The judge's deciding function sees each of them."""
    from match import Unusable
    function = judge.candidate_function
    for rel in judge.range_relocations(function.section, function.value, function.size):
        sym = rel.symbol
        if sym.kind == 3 or not sym.name or sym.section or rel.kind not in (1, 2):
            continue
        addend = int.from_bytes(judge.candidate.bytes(function.section, rel.offset, 4), 'little', signed=True)
        place = address+rel.offset-function.value
        targets = judge.reference(rel, function.section, addend, place)
        if not targets or len(targets) != 1:
            continue
        operand = (next(iter(targets))+addend-(place if rel.kind == 2 else 0)) & 0xffffffff
        try:
            judge.field(rel, function.section, operand.to_bytes(4, 'little'), place, (), 0)
        except Unusable:
            continue


def _judged(item):
    """[[function, address]] of one object, or None if it cannot be judged.

    Runs in a local judge process, which holds the original and its measurement (bulk_rows.load).
    """
    path, record, names = item
    try:
        found = members(bulk_rows._original, ELF.read(path), record, bulk_rows._measurement.base.owners, names)
    except (Unusable, ValueError, OSError):
        return None
    return sorted([name, address] for name, address in found)


def stamp(build_row, record, judge=None):
    """The key of the members of an object in the cache. judge: the hash of the judge, computed when not given."""
    return digest([VERSION, judge or build.judge_hash(), build_row.get('object_sha256'), record])


class Capped:
    """The members of the scored units of a snapshot, by unit and function name, from the cache where it holds
    them. folder: where the cache lies; None keeps it in memory.

    judging: False reads the cache only. A unit which it does not hold then has no members and is named in
    missing; this is how the plan, which judges and writes nothing, reads the class."""

    def __init__(self, snapshot, original_path, folder=None, original=None):
        self.snapshot, self.original_path, self.folder = snapshot, original_path, folder
        self._original, self._owners = original, None
        self.units = {}
        self.unjudged = set()
        self.judging, self.missing = True, set()

    def _read(self):
        if self.folder is None or not (self.folder/CACHE).is_file():
            return {}
        try:
            data = json.loads((self.folder/CACHE).read_bytes())
        except ValueError:
            return {}
        return data.get('units', {}) if data.get('version') == VERSION else {}

    def load(self, keys):
        """Fill the members of these units, judging the objects which the cache does not hold."""
        cached, missing, judge = self._read(), {}, build.judge_hash()
        for key in keys:
            if key in self.units or key in self.unjudged:
                continue
            row = self.snapshot.builds[key]
            record = int(self.snapshot.units[key]['record'].split(':')[1])
            wanted = stamp(row, record, judge)
            if key in cached and cached[key][0] == wanted:
                self._set(key, cached[key][1])
            elif not self.judging:
                self.missing.add(key)
                self.units[key] = {}
            else:
                missing[key] = (str(row['folder']/'unit.o'), record, self._offerable(key), wanted)
        if not missing:
            return
        from . import bulk
        order = sorted(missing)
        items = [missing[k][:3] for k in order]
        if bulk._shared is not None and len(items) > 1:
            # Work of another kind than the rows of an object, so never on a judge host.
            found = bulk.map_locally(_judged, items)
        elif len(items) >= POOL:
            with bulk._processes(self.original_path) as pool:
                found = list(pool.map(_judged, items))
        else:
            found = [self._local(item) for item in items]
        for key, rows in zip(order, found):
            self._set(key, rows)
            if rows is not None:
                cached[key] = [missing[key][3], rows]
        if self.folder is not None:
            live = set(self.snapshot.builds)
            atomic_json(self.folder/CACHE, dict(version=VERSION, units={k: v for k, v in sorted(cached.items())
                                                                         if k in live}))

    def _local(self, item):
        if self._original is None:
            self._original = ELF.read(self.original_path)
        if self._owners is None:
            from match.measurement import Measurement
            self._owners = Measurement(self._original).base.owners
        path, record, names = item
        try:
            found = members(self._original, ELF.read(path), record, self._owners, names)
        except (Unusable, ValueError, OSError):
            return None
        return sorted([name, address] for name, address in found)

    def _offerable(self, key):
        """The functions of a unit which the planner could offer: those of its scores which are neither exact nor
        nameless nor instances of the library. A snapshot without scores names none, so all are judged."""
        from .bulk_work import _LIBRARY
        scores = getattr(self.snapshot, 'scores', None)
        if scores is None:
            return None
        exact = self.snapshot.exact
        return sorted({name for name, address, _, _, _ in scores.get(key, ())
                       if name and address not in exact and not _LIBRARY.match(name)})

    def _set(self, key, rows):
        if rows is None:
            # An object which the judge cannot read has no members; its functions are not exact either.
            self.unjudged.add(key)
            self.units[key] = {}
        else:
            self.units[key] = {name: address for name, address in rows}

    def of(self, key):
        """{function: original address} of the members of a unit."""
        if key not in self.units:
            self.load([key])
        return self.units[key]
