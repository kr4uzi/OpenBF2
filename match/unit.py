"""Unit completeness from symbol evidence and compared allocated contributions."""
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
from copy import copy
from itertools import accumulate
import json
import re
import hashlib

from .elf import Unusable, keyed
from .function import Judge, MAX_DATA_BYTES, MAX_FIELDS, numbered_string, same_strings, string_record
from .layout import derive, derive_objects
from .linker import linker_sections, appended_symbols, localized_symbols, symbol_basis, report_appended
from .padding import filler_only
from .ownership import Ownership, identity, public, entry
from .runtime import HANDLE, runtime_proof

VERDICTS = ('exact', 'different', 'missing', 'extra', 'unverified', 'boundary')
MAX_REPORT = 64*1024*1024
MAX_ROWS = 100000
STARTUP = re.compile(r'(?:_GLOBAL_[.$_].*|(?:_Z\d+)?__static_initialization_and_destruction_.*|(?:_Z\d+)?__tcf_\d+.*|_?GLOBAL__sub_[ID]_.*)')
TYPE_DATA = ('_ZTV', '_ZTI', '_ZTS', '_ZTT', '_ZTC')
ARRAYS = ('.ctors', '.dtors', '.init_array', '.fini_array')


def thread_local(section):
    return bool(section.flags & 0x400) or any(section.name == name or section.name.startswith(name+'.')
                                            for name in ('.tdata', '.tbss'))


def _definitions(image):
    """The symbols of defined() for every kind, for every kind and name and for every kind and section,
    in table order."""
    kinds, names, sections = defaultdict(list), defaultdict(list), defaultdict(list)
    for s in image.symtab:
        if s.name and (0 < s.section < len(image.sections) or s.section == 0xfff2):
            kinds[s.kind].append(s)
            names[s.kind, s.name].append(s)
            sections[s.kind, s.section].append(s)
    return tuple({key: tuple(symbols) for key, symbols in found.items()} for found in (kinds, names, sections))


def defined(image, kind):
    return list(keyed(image.lookup(_definitions)[0], kind))


def defined_named(image, kind, name):
    """The symbols of defined(image, kind) with this name, in the same order."""
    return image.lookup(_definitions)[1].get((kind, name), ())


def defined_in(image, kind, section):
    """The symbols of defined(image, kind) in this section, in the same order."""
    return image.lookup(_definitions)[2].get((kind, section), ())


class _Runs:
    """Half-open runs (start, end), asked whether one of them crosses a span."""

    def __init__(self, runs):
        runs = sorted(runs)
        self.starts = [a for a, _ in runs]
        self.reach = list(accumulate((b for _, b in runs), max))

    def cross(self, lo, hi):
        """Whether a run a, b has a < hi and b > lo: the largest end among the runs before hi passes lo."""
        n = bisect_left(self.starts, hi)
        return bool(n) and self.reach[n-1] > lo


def span_gaps(start, end, ranges):
    cursor = start
    for lo, hi in sorted(ranges):
        lo, hi = max(start, lo), min(end, hi)
        if hi <= cursor:
            continue
        if lo > cursor:
            yield cursor, lo
        cursor = max(cursor, hi)
    if cursor < end:
        yield cursor, end


class UnitJudge(Judge):
    """The function judge gains identities only after unit data has been proved."""
    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self.verified_bss = set()
        self.contributions = {}
        self.runtime = None

    def reference(self, rel, section, addend, place):
        if (self.runtime and rel.symbol.name == HANDLE and rel.kind == 1 and not addend
                and self.candidate.section(section).flags == 6 and self.candidate_function is not None
                and self.candidate_function.section == section and not self.program.relocated(place, 4)):
            return {self.runtime['symbol']['address']}
        return super().reference(rel, section, addend, place)

    def allow_writable(self, section):
        return bool(self.candidate.section(section).flags & 1)

    def uninitialised_verified(self, sym, address):
        return (sym.index, address) in self.verified_bss

    def data(self, section, offset, address, trail, depth):
        mapping = self.contributions.get(section)
        if mapping and self.candidate.section(section).flags & 1:
            base, size = mapping
            if not 0 <= offset < size:
                return 'unresolved', 'target outside verified unit contribution'
            return ('equal', '') if address == base+offset else ('different', 'unit-relative data target differs')
        return super().data(section, offset, address, trail, depth)


class Unit:
    def __init__(self, program, candidate, file_record, *, other=False, appended=(), _measurement=None):
        self.p, self.o = program, candidate
        self.other = other
        if len({s.table for s in program.symtab}) != 1 or len({s.table for s in candidate.symtab}) != 1:
            raise Unusable('unit requires one static symbol table per input')
        files = [s for s in candidate.symtab if s.kind == 4]
        self.record = program.file_record(file_record) if file_record is not None else None
        if not other and (self.record is None or len(files) != 1 or files[0].name != self.record.name):
            raise Unusable('unit requires one candidate file record matching the selected program record')
        self.excluded = set(appended)
        if _measurement is None:
            basis = symbol_basis(program, self.excluded)
            self.layout, self.units, self.layout_summary = derive(basis)
            self.object_layout = derive_objects(basis)
            self.object_owners = {(r["symbol_table"], r["symbol_index"]): r for r in self.object_layout}
        else:
            if _measurement.program is not program:
                raise Unusable('measurement belongs to another program')
            layout = _measurement.layout(self.excluded)
            self.layout, self.units, self.layout_summary = layout.functions, layout.units, layout.summary
            self.object_layout, self.object_owners = layout.data, layout.owners
        self.key = self.record.scope if self.record else None
        self.localized = localized_symbols(program, candidate, self.key)
        self.localized_comparisons = {}
        self.localized_data_rows = {}
        self.appended = []
        self.rows, self.headers = [], []
        self.section_contributions = []
        self.data_bases = {}
        self.reference_places = defaultdict(set)
        self.neighbour_sections = set()
        self.ambiguous_arrays = set()
        self.weak_comparisons = {}
        self.function_states = {}
        self.report_bytes = 0
        self.covered = defaultdict(list)
        self.program_covered = defaultdict(list)
        self.pairs, self.foreign = {}, set()
        self.foreign_objects = set()
        self.used_bytes = self.used_fields = 0
        self.judge = UnitJudge(program, candidate, file_record, symbol_pairs=self.pairs)
        if _measurement is None:
            self.ownership = Ownership(basis, linker_made=linker_sections(program, (candidate,)))
        else:
            self.ownership = _measurement.ownership(layout, _measurement.linker_sections((candidate,)))
        definitions = set()
        for s in candidate.symtab:
            if s.binding != 1 or s.kind not in (1, 2) or not s.section:
                continue
            matches = [p for p in defined_named(program, s.kind, s.name) if p.binding in (1, 2)]
            if len(matches) == 1:
                definitions.add(identity(matches[0]))
        self.claims = self.ownership.claim(self.key, definitions) if self.key else []
        self.owned = {k for k, v in self.ownership.certain.items() if v == self.key}
        self.owned.update(identity(p) for p in self.localized.values())
        for claim in self.claims:
            if claim['valid']:
                self.owned.update((e['table'], e['index']) for e in claim['claimed'])
            for e in claim['left']:
                self.add('boundary', e['name'], 'boundary', gap=claim['gap'], side=claim['side'])
        self.undecided_functions = set()
        self.undecided_objects = set()

    def add(self, check, name, state, reason='', *, header=False, **details):
        if state not in VERDICTS:
            reason = (reason+'; ' if reason else '')+state
            state = 'unverified'
        row = dict(check=check, name=name, state=state, **details)
        if reason:
            row['reason'] = reason
        row = public(row)
        self.report_bytes += len(json.dumps(row, ensure_ascii=True, indent=2).encode())+32
        if self.report_bytes > MAX_REPORT:
            raise Unusable('unit report byte bound exceeded')
        (self.headers if header else self.rows).append(row)
        if len(self.rows)+len(self.headers) > MAX_ROWS:
            raise Unusable('unit report row bound exceeded')
        return row

    def account(self, sym):
        if 0 < sym.section < len(self.o.sections):
            self.covered[sym.section].append((sym.value, sym.value+sym.size))

    def binding(self, s, p, check):
        if s.binding != p.binding and self.localized.get(s.index) is not p:
            self.add(check, s.name, 'different', 'symbol binding differs')

    def kept_weak(self, s, p, state):
        if identity(p) in self.ownership.weak:
            self.weak_comparisons[s.index] = dict(symbol=entry(p),
                state='different' if s.binding != p.binding else
                      state if state in ('exact', 'different') else 'unverified')

    def owner(self, row):
        if row['binding'] != 'weak':
            key = (row['symbol_table'], row['symbol_index'])
            return self.key if key in self.owned else self.ownership.certain.get(key)
        return ((row['symbol_table'], row['emitted_index']) if row['binding'] == 'weak'
                else (row['unit_table'], row['unit_index']))

    def pair_functions(self):
        own = []
        ps = {(s.table, s.index): s for s in self.p.symtab}
        for r in self.layout:
            if self.owner(r) == self.key:
                own.append(ps[(r['symbol_table'], r['symbol_index'])])
        candidates = defined(self.o, 2)
        own += [p for p in self.localized.values() if p.kind == 2 and p not in own]
        used = set()
        # Compiler-made identifiers include source-dependent spellings. Match by
        # family and section position, never by matching code bytes.
        def family(s):
            if '__tcf_' in s.name:
                return '__tcf'
            if '__static_initialization_and_destruction_' in s.name:
                return 'initialiser'
            if STARTUP.fullmatch(s.name):
                return 'destructor' if re.search(r'(?:_|[.$])D(?:_|[.$])', s.name) else 'constructor'
            return s.name
        if self.other:
            own = []
            for s in candidates:
                matches = [p for p in defined_named(self.p, 2, s.name) if
                           (p.binding in (1, 2) or self.localized.get(s.index) is p if s.binding else
                            self.key is not None and p.scope == self.key)]
                if len(matches) == 1 and matches[0] not in own:
                    own.append(matches[0])
        for original in own:
            named = defined_named(self.o, 2, original.name)
            matches = [s for s in named if s.index not in used and (s.binding == 0) == (original.binding == 0)]
            if not matches:
                matches = [s for s in named if s.index not in used]
            if not matches and STARTUP.fullmatch(original.name):
                left = sorted([s for s in own if family(s) == family(original)], key=lambda s: (s.section, s.value))
                right = sorted([s for s in candidates if family(s) == family(original)], key=lambda s: (s.section, s.value))
                if len(left) == len(right):
                    matches = [right[left.index(original)]]
            if len(matches) != 1:
                self.add('startup' if STARTUP.fullmatch(original.name) else 'headers' if original.binding == 2 else 'functions', original.name,
                         'missing' if not matches else 'unverified', 'no unique candidate function', symbol=entry(original))
                continue
            s = matches[0]
            self.pairs[s.index] = original
            self.binding(s, original, 'functions')
            used.add(s.index)
        layout_by_symbol = {(r['symbol_table'], r['symbol_index']): r for r in self.layout}
        for s in candidates:
            if s.index in used:
                continue
            if s.binding != 2:
                matches = [p for p in defined_named(self.p, 2, s.name) if p.binding != s.binding
                           and (p.binding != 0 or p.scope == self.key)]
                if len(matches) == 1:
                    self.pairs[s.index] = matches[0]
                    self.binding(s, matches[0], 'functions')
                    continue
                exists = any(p.binding in (1, 2) for p in defined_named(self.p, 2, s.name))
                self.add('functions', s.name, 'different' if exists else 'extra',
                         'misplaced function: claim is not an adjoining prefix, suffix or contiguous run' if exists else
                         'no program function for candidate definition')
                continue
            matches = [p for p in defined_named(self.p, 2, s.name) if p.binding in (1, 2)]
            if len(matches) != 1:
                self.add('headers', s.name, 'unverified', 'no unique kept header copy')
                continue
            original = matches[0]
            self.pairs[s.index] = original
            self.binding(s, original, 'headers')
            r = layout_by_symbol[(original.table, original.index)]
            if self.owner(r) != self.key:
                if r['unit_basis'] in ('record', 'anchored', 'bounded'):
                    self.foreign.add(s.index)
                else:
                    self.undecided_functions.add(s.index)

    def reset_data(self):
        self.judge.result = dict(data='verified', data_ranges=[])
        self.judge.fields = self.judge.data_bytes = 0
        self.judge.candidate_function = None

    def named_storage(self):
        """The references of the last data comparison which the judge established by name or by the bytes of a
        numbered string, for its row."""
        return {k: list(self.judge.result[k]) for k in ('by_name', 'by_string') if self.judge.result.get(k)}

    def charge(self):
        self.used_bytes += self.judge.data_bytes
        self.used_fields += self.judge.fields
        if self.used_bytes > MAX_DATA_BYTES or self.used_fields > MAX_FIELDS:
            raise Unusable('unit data work bound exceeded')

    def resolve_object(self, s):
        if s.index in self.localized:
            return self.localized[s.index]
        numbered = numbered_string(s)
        matches = same_strings(self.p, self.o, s, self.key) if numbered else [
            p for p in defined_named(self.p, 1, s.name) if
            (p.binding == 0 and p.scope == self.key if s.binding == 0 else p.binding in (1, 2))]
        if not matches and not numbered:
            matches = [p for p in defined_named(self.p, 1, s.name) if
                       (p.binding != 0 or p.scope == self.key)]
        unique = {(p.section, p.value, p.size): p for p in matches}
        return next(iter(unique.values())) if len(unique) == 1 else None

    def data_objects(self):
        objects = defined(self.o, 1)
        paired = set()
        for s in objects:
            p = self.resolve_object(s)
            check = 'types' if s.name.startswith(TYPE_DATA) else 'bss' if s.section == 0xfff2 or self.o.section(s.section).kind == 8 else 'data'
            if p is None:
                ambiguous = bool(same_strings(self.p, self.o, s, self.key)) if numbered_string(s) else \
                    any((p.binding == 0 and p.scope == self.key if s.binding == 0 else p.binding in (1, 2)) for p in defined_named(self.p, 1, s.name))
                state = 'unverified' if ambiguous or s.binding == 2 else 'extra'
                self.add(check, s.name, state, 'no unique program object')
                self.account(s)
                continue
            self.pairs[s.index] = p
            self.binding(s, p, check)
            paired.add((p.table, p.index))
        for p in defined(self.p, 1):
            evidence = self.object_owners.get((p.table, p.index))
            if not self.other and evidence is not None and self.owner(evidence) == self.key and (p.table, p.index) not in paired:
                self.add('types' if p.name.startswith(TYPE_DATA) else 'bss' if self.p.section(p.section).kind == 8 else 'data', p.name, 'missing', 'program object of this unit absent from candidate', symbol=entry(p))
        for s in sorted(objects, key=lambda s: 0 if s.section == 0xfff2 or self.o.section(s.section).kind == 8 else 1):
            p = self.pairs.get(s.index)
            if p is None:
                continue
            sec = self.o.section(s.section) if s.section != 0xfff2 else None
            ps = self.p.section(p.section)
            type_data = s.name.startswith(TYPE_DATA)
            check = 'types' if type_data else 'bss' if sec is None or sec.kind == 8 else 'data'
            foreign = False
            undecided = False
            evidence = self.object_owners.get((p.table, p.index))
            if evidence and s.binding == 2 and s.index not in self.localized:
                if evidence['unit_basis'] in ('record', 'anchored', 'bounded'):
                    foreign = self.owner(evidence) != self.key
                else:
                    undecided = True
                    self.undecided_objects.add(s.index)
            elif not self.other and evidence and self.owner(evidence) != self.key and s.section != 0xfff2:
                self.add(check, s.name, 'different', 'misplaced object: claim is not an adjoining prefix, suffix or contiguous run')
            elif not self.other and s.binding != 2 and identity(p) not in self.owned:
                self.add(check, s.name, 'different', 'misplaced object outside certain extent and adjoining gaps')
            state, reason = 'exact', ''
            ranges, named = [], {}
            alignment = s.value if sec is None else min(max(1, sec.alignment), (s.value & -s.value) if s.value else max(1, sec.alignment))
            if (sec is not None and thread_local(sec)) or thread_local(ps):
                state, reason = 'unverified', 'thread-local data layout is unsupported'
            elif sec is not None and (sec.flags & 1) != (ps.flags & 1):
                state, reason = 'different', 'data section permissions differ'
            elif s.size != p.size:
                state, reason = 'different', 'object size differs'
            elif p.value % max(1, alignment):
                state, reason = 'different', 'address disproves candidate alignment'
            elif not s.size:
                state, reason = 'unverified', 'zero-size object has no compared extent'
            elif sec is None or sec.kind == 8:
                if ps.kind != 8:
                    state, reason = 'different', 'uninitialised object is initialized in program'
                else:
                    self.judge.verified_bss.add((s.index, p.value))
            elif ps.kind == 8:
                state, reason = 'different', 'initialized object is uninitialised in program'
            else:
                self.reset_data()
                try:
                    state, reason = self.judge.compare_range(s.section, s.value, p.value, s.size, False)
                    state = {'equal': 'exact', 'unresolved': 'unverified'}.get(state, state)
                except Unusable as error:
                    state, reason = 'unverified', str(error)
                self.charge()
                ranges, named = self.judge.result['data_ranges'], self.named_storage()
                if numbered_string(s) and p.name != s.name:
                    named['by_string'] = [string_record(self.o, s, p)]
            if foreign:
                self.foreign_objects.add(s.index)
            self.kept_weak(s, p, state)
            if s.index in self.localized:
                self.localized_comparisons[s.index] = dict(symbol=entry(p), state=state)
            if undecided and state != 'exact':
                self.add(check, s.name, state, reason, header=True, size=s.size, data_ranges=ranges, **named)
                state, reason = 'unverified', 'kept weak data differs with undecided ownership'
            row = self.add(check, s.name, state, reason, header=foreign, size=s.size, alignment=alignment,
                           data_ranges=ranges, **named)
            if s.index in self.localized:
                self.localized_data_rows[s.index] = row
            self.account(s)
        self.data_order(objects)

    def order(self, check, name, symbols, *, across_sections=False):
        previous = {}
        for s in symbols:
            p = self.pairs.get(s.index)
            if (p is None or s.index in self.foreign or s.index in self.foreign_objects or
                    s.index in self.undecided_functions or s.index in self.undecided_objects):
                continue
            key = None if across_sections else s.section
            position = (p.section, p.value)
            if key in previous and position < previous[key]:
                self.add(check, name, 'different', 'first out-of-order name: '+s.name, first=s.name)
                return
            previous[key] = position
        self.add(check, name, 'exact')

    def data_order(self, objects):
        grouped = defaultdict(list)
        for s in objects:
            grouped[s.section].append(s)
        for section, symbols in grouped.items():
            common = section == 0xfff2
            self.order('order', 'COMMON' if common else self.o.section(section).name,
                       sorted(symbols, key=lambda s: (s.index if common else s.value, s.index)))

    def function_checks(self):
        own, headers = [], []
        for s in sorted(defined(self.o, 2), key=lambda s: (s.section, s.value, s.index)):
            original = self.pairs.get(s.index)
            self.account(s)
            if original is None:
                continue
            row = self.judge.compare(s.name)
            row.setdefault('original', dict(table=original.table, index=original.index,
                                            address=original.value))
            self.charge()
            check = 'startup' if STARTUP.fullmatch(s.name) else 'headers' if s.binding == 2 else 'functions'
            state, reason = row['state'], row.get('reason', '')
            self.kept_weak(s, original, state)
            if s.index in self.localized:
                self.localized_comparisons[s.index] = dict(symbol=entry(original), state=state)
            self.function_states[s.index] = state
            if s.index in self.undecided_functions and state != 'exact':
                self.add(check, s.name, state, reason, header=True, function=row)
                state, reason = 'unverified', 'kept weak function differs with undecided ownership'
            self.add(check, s.name, state, reason, header=s.index in self.foreign,
                     function=row)
            if row['state'] == 'exact':
                for data in row['data_ranges']:
                    if data.get('uninitialised'):
                        continue
                    for i, sec in enumerate(self.o.sections):
                        if sec.name == data['section'] and not sec.flags & (1 | 4 | 16):
                            self.covered[i].append((data['offset'], data['offset']+data['size']))
                            self.add('rodata', sec.name+f"+0x{data['offset']:x}", 'exact', 'compared referenced range', size=data['size'], inferred=data.get('inferred', False))
            self.program_covered[original.section].append((original.value, original.value+original.size))
            if s.index not in self.foreign:
                (headers if s.binding == 2 else own).append(s)
        self.order('order', 'functions', own, across_sections=True)
        self.order('order', 'headers', headers, across_sections=True)

    def reference_bases(self):
        """Obtain locations from the same relocation places, never byte searches."""
        bases = defaultdict(set)
        for s in defined(self.o, 2):
            p = self.pairs.get(s.index)
            if not p or s.index in self.foreign or s.index in self.foreign_objects:
                continue
            r = self.judge.compare(s.name)
            self.charge()
            if r['state'] not in ('exact', 'unverified'):
                continue
            # A writable anonymous operand can be the only unresolved field;
            # every plain instruction byte and every other target must agree.
            for rel in self.o.relocations_at(s.section, s.value, s.value+s.size-3):
                if not s.value <= rel.offset <= s.value+s.size-4 or rel.kind not in (1, 2):
                    continue
                target = rel.symbol
                if target.kind != 3 or not 0 < target.section < len(self.o.sections):
                    continue
                sec = self.o.section(target.section)
                if sec.flags & 4 or sec.flags & 16:
                    continue
                offset = rel.offset-s.value
                old = self.p.bytes(p.section, p.value-self.p.section(p.section).address+offset, 4)
                value = int.from_bytes(old, 'little')
                place = p.value+offset
                addend = int.from_bytes(self.o.bytes(s.section, rel.offset, 4), 'little', signed=True)
                base = ((value+(place if rel.kind == 2 else 0))-addend-target.value) & 0xffffffff
                bases[target.section].add(base)
                self.reference_places[target.section].add((s.section, rel.offset))
        for s in defined(self.o, 1):
            p = self.pairs.get(s.index)
            if p and s.section != 0xfff2:
                bases[s.section].add(p.value-s.value)
        return bases

    def array_bases(self, bases):
        for i, sec in enumerate(self.o.sections):
            if sec.name not in ARRAYS or not sec.size:
                continue
            for rel in self.o.relocations.get(i, []):
                target = self.pairs.get(rel.symbol.index)
                addend = int.from_bytes(self.o.bytes(i, rel.offset, 4), 'little', signed=True)
                if target is None and rel.symbol.kind == 3:
                    matches = [self.pairs[f.index] for f in defined_in(self.o, 2, rel.symbol.section)
                               if f.value == rel.symbol.value+addend and f.index in self.pairs]
                    if len(matches) == 1:
                        target, addend = matches[0], 0
                if target is None or rel.kind != 1:
                    continue
                value = (target.value+addend) & 0xffffffff
                locations = [ps.address+pos-rel.offset for ps in self.p.sections
                             if ps.name == sec.name and ps.kind != 8
                             for pos in range(0, ps.size-3, 4)
                             if int.from_bytes(self.p.take(ps.offset+pos, 4), 'little') == value]
                # Keep ambiguity explicit; never pick one identical entry.
                if len(locations) > 1:
                    self.ambiguous_arrays.add(i)
                bases[i].update(locations)

    def anonymous_data(self):
        bases = self.reference_bases()
        self.array_bases(bases)
        pointer = self.judge.startup_pointer(bases)
        sections = list(enumerate(self.o.sections))
        if pointer:
            sections.insert(0, sections.pop(pointer['input_section']))
        for i, s in sections:
            if not s.flags & 2 or s.flags & 4 or not s.size or s.flags & 16:
                continue
            if thread_local(s):
                continue
            anchors = sorted([x for x in defined_in(self.o, 1, i) if x.index in self.pairs],
                             key=lambda x: (x.value, x.index))
            foreign = bool(anchors) and all(x.index in self.foreign_objects for x in anchors)
            if anchors:
                first = anchors[0]
                base = self.pairs[first.index].value-first.value
                pi = self.pairs[first.index].section
                for x in anchors[1:]:
                    p = self.pairs[x.index]
                    if p.section != pi or p.value != base+x.value:
                        self.add('data', x.name, 'different', 'object spacing differs within section contribution', header=foreign)
                if bases[i] != {base}:
                    self.add('data', s.name, 'different', 'section contribution bases disagree (spacing or references)', header=foreign)
            elif len(bases[i]) == 1:
                base = next(iter(bases[i]))
            else:
                if len(bases[i]) > 1:
                    self.add('data', s.name, 'unverified' if i in self.ambiguous_arrays else 'different',
                             'section contribution reference bases disagree')
                else:
                    self.add('data', s.name, 'unverified', 'section contribution has no located base', size=s.size)
                continue
            try:
                pi, po = self.p.at(base, s.size)
            except Unusable:
                self.add('data', s.name, 'different', 'referenced contribution lies outside program', size=s.size, header=foreign)
                self.covered[i].append((0, s.size))
                continue
            ps = self.p.section(pi)
            if not self.other and not foreign and any(x.section == pi and x.scope and x.scope != self.key and identity(x) not in self.owned and identity(x) not in self.excluded and x.value < base+s.size and x.value+x.size > base for x in self.p.section_range(pi, base, base+s.size) if x.kind in (1, 2)):
                self.add('data', s.name, 'unverified', 'contribution overlaps another file record', size=s.size)
                self.data_bases[i] = (base, pi, 'unverified',
                                      'named object' if anchors else
                                      'array entry' if s.name in ARRAYS else 'reference')
                continue
            self.reset_data()
            previous = self.judge.contributions.get(i)
            self.judge.contributions[i] = (base, s.size)
            if base % max(1, s.alignment):
                state, reason = 'different', 'contribution base disproves section alignment'
            elif (s.flags & 1) != (ps.flags & 1):
                state, reason = 'different', 'data section permissions differ'
            elif s.kind == 8:
                state, reason = ('exact', '') if ps.kind == 8 else ('different', 'BSS contribution is initialized')
            elif ps.kind == 8:
                state, reason = 'different', 'initialized contribution is uninitialised in program'
            else:
                try:
                    state, reason = self.judge.compare_range(i, 0, base, s.size, True)
                    state = {'equal': 'exact', 'unresolved': 'unverified'}.get(state, state)
                except Unusable as error:
                    state, reason = 'unverified', str(error)
                self.charge()
            tentative = (state == 'exact' and not anchors and s.name not in ARRAYS
                         and len(self.reference_places[i]) < 2
                         and (s.kind == 8 or not self.o.relocations.get(i)
                              and not any(self.o.bytes(i, 0, s.size))))
            details = {}
            if state == 'exact' and pointer:
                if i == pointer['input_section']:
                    self.judge.section_end = pointer
                elif any('section_end' in f for d in self.judge.result['data_ranges']
                         for f in d.get('relocation_fields', [])):
                    details['section_end'] = pointer
            if tentative:
                self.neighbour_sections.add(i)
                details = dict(input_section=i, confirmation='neighbours required')
            details.update(self.named_storage())
            self.add('data', s.name, 'unverified' if tentative else state,
                     'zero-initialized contribution has only one reference place' if tentative else reason,
                     size=s.size, extent='whole contribution', header=foreign, **details)
            self.covered[i].append((0, s.size))
            self.data_bases[i] = (base, pi, 'unverified' if tentative else state,
                                  'named object' if anchors else
                                  'array entry' if s.name in ARRAYS else 'reference')
            if state != 'exact':
                if previous is None:
                    self.judge.contributions.pop(i, None)
                else:
                    self.judge.contributions[i] = previous

    def referencing_places(self, sections):
        """(function or object, its original, relocation, target offset) of every place which refers to one of
        the sections, per section in the order of defined(o, 2)+defined(o, 1) and of the relocations; and the
        error of the first place of a section whose bytes cannot be read, after which none of its places is
        taken."""
        places, unreadable = defaultdict(list), {}
        for f in defined(self.o, 2)+defined(self.o, 1):
            p = self.pairs.get(f.index)
            if p is None:
                continue
            for rel in self.o.relocations_at(f.section, f.value, f.value+f.size-3):
                i = rel.symbol.section
                if (i not in sections or i in unreadable or rel.kind not in (1, 2)
                        or not f.value <= rel.offset <= f.value+f.size-4):
                    continue
                try:
                    a = int.from_bytes(self.o.bytes(f.section, rel.offset, 4), 'little', signed=True)
                except Unusable as error:
                    unreadable[i] = error
                    continue
                places[i].append((f, p, rel, rel.symbol.value+a+(4 if rel.kind == 2 else 0)))
        return places, unreadable

    def mergeable(self):
        sections = [(i, sec) for i, sec in enumerate(self.o.sections)
                    if sec.flags & 2 and sec.flags & 16 and sec.size
                    and not (sec.kind == 8 or sec.flags & 32 and sec.entry != 1)]
        if not sections:
            return
        places, unreadable = self.referencing_places({i for i, _ in sections})
        for i, sec in sections:
            entries, pos = [], 0
            while pos < sec.size:
                if sec.flags & 32:
                    data = self.o.bytes(i, pos, sec.size-pos)
                    n = data.find(b'\0')
                    if n < 0:
                        raise Unusable('unterminated mergeable string')
                    size = n+1
                else:
                    size = sec.entry
                entries.append((pos, pos+size))
                pos += size
            # The entries are adjoining spans from 0, so a target offset lies in at most one of them.
            starts = [start for start, _ in entries]
            visits = defaultdict(list)
            for place in places[i]:
                n = bisect_right(starts, place[3])-1
                if n >= 0 and place[3] < entries[n][1]:
                    visits[n].append(place)
            for n, (start, end) in enumerate(entries):
                found, failed, unresolved = False, False, False
                foreign_only = True
                locations = set()
                named = []
                # All referencing places must land on this same entry, including
                # interior offsets; one equal use cannot conceal a redirected use.
                for f, p, rel, offset in visits[n]:
                    found = True
                    foreign_only &= f.index in self.foreign or f.index in self.foreign_objects
                    self.reset_data()
                    if rel.offset-f.value+4 > p.size:
                        failed = True
                        continue
                    try:
                        old = self.p.bytes(p.section, p.value-self.p.section(p.section).address+rel.offset-f.value, 4)
                        place = p.value+rel.offset-f.value
                        field = self.judge.field(rel, f.section, old, place, (), 0)
                        target = (int.from_bytes(old, 'little')+(place+4 if rel.kind == 2 else 0)) & 0xffffffff
                        locations.add(target-(offset-start))
                    except Unusable:
                        unresolved = True
                        continue
                    failed |= field['state'] == 'different'
                    unresolved |= field['state'] != 'equal'
                    named += self.named_storage().get('by_name', [])
                    self.charge()
                if i in unreadable:
                    # Every entry reads every place; the first entry meets the unreadable one first.
                    raise unreadable[i]
                state = 'different' if failed else 'unverified' if unresolved or not found else 'exact'
                self.add('rodata', sec.name+f'+0x{start:x}', state, '' if found else 'mergeable entry has no verified referencing place', size=end-start, header=found and foreign_only,
                         **(dict(by_name=named) if named else {}))
                self.covered[i].append((start, end))
                if state == 'exact':
                    for address in sorted(locations):
                        pi, _ = self.p.at(address, end-start)
                        self.record_contribution(i, pi, address, end-start, 'reference', state,
                                                 offset=start, sharing='mergeable')

    def startup_arrays(self):
        expected = defaultdict(Counter)
        for ps in self.p.sections:
            if ps.name in ARRAYS and ps.kind != 8:
                for j in range(0, ps.size-3, 4):
                    expected[ps.name][int.from_bytes(self.p.take(ps.offset+j, 4), 'little')] += 1
        seen = defaultdict(Counter)
        for i, sec in enumerate(self.o.sections):
            if sec.name not in ARRAYS or not sec.flags & 2 or not sec.size:
                continue
            rels = self.o.relocations.get(i, [])
            for pos in range(0, sec.size, 4):
                row_name = sec.name+f'+0x{pos:x}'
                fields = [r for r in rels if r.offset == pos and r.kind == 1]
                if pos+4 > sec.size or len(fields) != 1:
                    self.add('startup', row_name, 'unverified', 'array entry has no supported relocation')
                    continue
                rel = fields[0]
                addend = int.from_bytes(self.o.bytes(i, pos, 4), 'little', signed=True)
                target = self.pairs.get(rel.symbol.index)
                if target is None and rel.symbol.kind == 3:
                    matches = [self.pairs[f.index] for f in defined_in(self.o, 2, rel.symbol.section)
                               if f.value == rel.symbol.value+addend and f.index in self.pairs]
                    if len({(s.section, s.value) for s in matches}) == 1:
                        target = matches[0]
                        addend = 0
                if target is None:
                    self.add('startup', row_name, 'missing', 'array target has no compared function')
                    continue
                value = (target.value+addend) & 0xffffffff
                seen[sec.name][value] += 1
                self.add('startup', row_name, 'exact' if seen[sec.name][value] <= expected[sec.name][value] else 'missing', target=target.name)
                self.covered[i].append((pos, min(pos+4, sec.size)))
        own_addresses = ({p.value for p in self.pairs.values() if p.kind == 2} if self.other else
                         {r['address'] for r in self.layout if self.owner(r) == self.key})
        for section, counts in expected.items():
            for address, count in counts.items():
                if address in own_addresses and seen[section][address] < count:
                    self.add('startup', section, 'missing', 'unit array entries absent from candidate', address=address, count=count-seen[section][address])

    def record_contribution(self, i, pi, base, size, basis, state, *, offset=0, sharing=''):
        sec = self.o.section(i)
        symbols = [*defined_in(self.o, 1, i), *defined_in(self.o, 2, i)]
        shared = sorted([list(identity(self.pairs[s.index])) for s in symbols
                         if s.index in self.pairs])
        if not sharing and symbols and all(s.binding == 2 and s.index in self.pairs and
                                            self.pairs[s.index].binding == 2 for s in symbols):
            sharing = 'weak'
            if any(s.size != self.pairs[s.index].size for s in symbols):
                state = 'different'
        self.section_contributions.append(dict(input_section=i, input_name=sec.name,
            offset=offset, section=pi, output_section=self.p.section(pi).name,
            start=base, size=size, alignment=max(1, sec.alignment), basis=basis, state=state,
            sharing=sharing, shared_symbols=shared if sharing == 'weak' else []))
        if i in self.neighbour_sections:
            self.section_contributions[-1]['confirmation'] = 'neighbours required'

    def contributions(self):
        """Report established input spans; bytes outside them are joint evidence."""
        for i, sec in enumerate(self.o.sections):
            if not sec.flags & 2 or not sec.size or sec.flags & 16:
                continue
            if i in self.data_bases:
                base, pi, state, basis = self.data_bases[i]
                self.record_contribution(i, pi, base, sec.size, basis, state)
                continue
            if not sec.flags & 4 or thread_local(sec):
                continue
            anchors = [s for s in defined_in(self.o, 2, i) if s.index in self.pairs]
            locations = {(self.pairs[s.index].section, self.pairs[s.index].value-s.value) for s in anchors}
            if len(locations) != 1:
                self.add('coverage', sec.name, 'unverified', 'code contribution has no unique base')
                continue
            pi, base = next(iter(locations))
            ps = self.p.section(pi)
            states = [self.function_states.get(s.index, 'unverified') for s in anchors]
            state = 'exact' if all(s == 'exact' for s in states) else 'different' if 'different' in states else 'unverified'
            reason = '' if state == 'exact' else 'code contribution contains a nonexact function'
            if base < ps.address or base+sec.size > ps.address+ps.size or not ps.flags & 4:
                state, reason = 'different', 'code contribution lies outside program code'
            elif base % max(1, sec.alignment):
                state, reason = 'different', 'contribution base disproves section alignment'
            else:
                # Functions have already compared every instruction and field.
                # Compare the remaining input padding at its established place.
                ranges = [(s.value, s.value+s.size) for s in anchors]
                for lo, hi in span_gaps(0, sec.size, ranges):
                    if (not filler_only(self.o.bytes(i, lo, hi-lo)) or
                            not filler_only(self.p.bytes(pi, base-ps.address+lo, hi-lo))):
                        state, reason = 'unverified', 'unaccounted bytes inside code contribution'
            foreign = bool(anchors) and all(s.index in self.foreign for s in anchors)
            self.add('coverage', sec.name, state, reason, header=foreign, size=sec.size)
            if ps.address <= base and base+sec.size <= ps.address+ps.size:
                self.record_contribution(i, pi, base, sec.size, 'named object', state)

    def leftovers(self):
        for i, s in enumerate(self.o.sections):
            if not s.flags & 2 or not s.size:
                continue
            for start, end in span_gaps(0, s.size, self.covered[i]):
                if s.flags & 4 and s.kind != 8 and filler_only(self.o.bytes(i, start, end-start)):
                    self.add('coverage', s.name+f'+0x{start:x}', 'exact', 'padding', size=end-start)
                else:
                    self.add('coverage', s.name+f'+0x{start:x}', 'unverified', 'allocated bytes not accounted for', size=end-start)
        # All disjoint assigned code runs are checked; no inferred file size or
        # address hull crossing a foreign function becomes a claimed extent.
        assigned = defaultdict(list)
        localized_ids = {identity(p) for p in self.localized.values()}
        for r in self.layout:
            if (not self.other and self.owner(r) == self.key and
                    (r['symbol_table'], r['symbol_index']) not in localized_ids):
                assigned[r['section']].append(r)
        for name, rows in assigned.items():
            for sec, ps in enumerate(self.p.sections):
                if ps.name != name:
                    continue
                start = min(r['address'] for r in rows)
                end = max(r['address']+r['size'] for r in rows)
                foreign = _Runs((r['address'], r['address']+r['size']) for r in self.layout
                                if r['section'] == name and self.owner(r) != self.key)
                for lo, hi in span_gaps(start, end, self.program_covered[sec]):
                    if foreign.cross(lo, hi):
                        self.add('coverage', name+f'+0x{lo-ps.address:x}', 'unverified', 'unit code extent crosses another or undecided function', size=hi-lo)
                    else:
                        state = 'exact' if filler_only(self.p.bytes(sec, lo-ps.address, hi-lo)) else 'unverified'
                        self.add('coverage', name+f'+0x{lo-ps.address:x}', state, 'program padding' if state == 'exact' else 'uncovered program code', size=hi-lo)

    def appended_checks(self):
        records = [s for s in self.p.symtab if s.kind == 4]
        if not self.record or self.record is not records[-1]:
            return
        self.appended = appended_symbols(self.p, self.o, self.section_contributions)
        ids = {identity(s) for s in self.appended}
        for s in self.p.symtab:
            if identity(s) in self.excluded-ids:
                self.add('boundary', s.name, 'unverified',
                         'appended exclusion is not established by final contributions', symbol=entry(s))
        self.rows = [r for r in self.rows if not (r['state'] == 'missing' and
                     (r.get('symbol', {}).get('table'), r.get('symbol', {}).get('index')) in ids)]
        self.owned.difference_update(ids)
        if self.appended:
            # The final input can refine ownership only for its own comparison.
            self.ownership = copy(self.ownership)
            self.ownership.certain = dict(self.ownership.certain)
        for s in self.appended:
            self.ownership.certain.pop(identity(s), None)
            self.add('boundary', s.name, 'boundary', 'local symbol appended after input locals',
                     kind='appended', symbol=entry(s))

    def localized_checks(self):
        for index, row in self.localized_data_rows.items():
            if row.get('reason') != 'zero-size object has no compared extent':
                continue
            s = next(s for s in self.o.symtab if s.index == index)
            p = self.localized[index]
            if any(c['state'] == 'exact' and c['input_section'] == s.section and
                   c['section'] == p.section and c['offset'] <= s.value <= c['offset']+c['size'] and
                   c['start']+s.value-c['offset'] == p.value for c in self.section_contributions):
                row.update(state='exact', reason='zero-size localized definition located by exact contribution')
                self.localized_comparisons[index]['state'] = 'exact'

    def run(self):
        for image in (self.p, self.o):
            for s in image.symtab:
                if s.kind == 6 and s.section:
                    self.add('data', s.name, 'unverified', 'thread-local symbol layout is unsupported')
            for s in image.sections:
                if s.flags & 2 and s.size and thread_local(s):
                    self.add('data', s.name, 'unverified', 'thread-local data layout is unsupported')
        self.pair_functions()
        self.data_objects()
        self.anonymous_data()
        self.function_checks()
        self.mergeable()
        self.startup_arrays()
        self.contributions()
        for i, sec in enumerate(self.o.sections):
            if not sec.flags & 2 or not sec.size:
                continue
            spans = [(c['offset'], c['offset']+c['size']) for c in self.section_contributions
                     if c['input_section'] == i]
            for lo, hi in span_gaps(0, sec.size, spans):
                self.add('coverage', sec.name+f'+0x{lo:x}', 'unverified',
                         'allocated contribution has no established program span', size=hi-lo)
                self.section_contributions.append(dict(input_section=i, input_name=sec.name,
                    offset=lo, section=None, output_section=None, start=None, size=hi-lo,
                    alignment=max(1, sec.alignment), basis=None, state='unverified',
                    sharing='', shared_symbols=[]))
        self.appended_checks()
        self.localized_checks()
        self.leftovers()
        distant = {}
        if not self.other and all(r['state'] in ('exact', 'boundary') for r in self.rows):
            distant = self.ownership.distant_extents(self.key, self.o, self.pairs, self.section_contributions)
        for e in self.ownership.unplaced:
            proof = distant.get((e['table'], e['index']))
            if proof:
                self.add('extent', e['name'], 'boundary', 'unplaced global beyond a separate private code run',
                         symbol=e, exclusion=proof)
            else:
                self.add('extent', e['name'], 'unverified', 'program global has no certain extent or usable adjoining gap')
        counts = {v: sum(r['state'] == v for r in self.rows) for v in VERDICTS}
        complete = not any(counts[v] for v in VERDICTS[1:-1])
        result = dict(state='complete' if complete else 'incomplete',
                      counts=counts, checks=self.rows, header_copies=self.headers,
                      program_sha256=self.ownership.digest,
                      object_sha256=hashlib.sha256(self.o.data).hexdigest(),
                      weak_symbols=list(self.weak_comparisons.values()),
                      localized_symbols=list(self.localized_comparisons.values()),
                      unit=public(dict(table=self.key[0], index=self.key[1], name=self.record.name)) if self.key else None,
                      claims=public(self.claims),
                      contributions=self.section_contributions,
                      condition='Boundary entries require settlement in the joint check.' if counts['boundary'] else '',
                      header_note='Copies kept elsewhere are header findings and do not fail this unit.')
        if self.judge.runtime:
            result['runtime'] = self.judge.runtime
        if len(json.dumps(result, ensure_ascii=True, indent=2).encode()) > MAX_REPORT:
            raise Unusable('unit report byte bound exceeded')
        return result, 0 if result['state'] == 'complete' else 1


def run_unit(program, candidate, file_record, *, other=False, appended=(), runtime=None, _measurement=None):
    proof = runtime_proof(program, candidate, file_record, runtime,
                          cache=_measurement.runtime if _measurement is not None else None)
    judge = Unit(program, candidate, file_record, other=other, appended=appended, _measurement=_measurement)
    judge.judge.runtime = proof
    result, code = judge.run()
    excluded = report_appended(result)
    if excluded-set(appended):
        judge = Unit(program, candidate, file_record, other=other, appended=set(appended)|excluded,
                     _measurement=_measurement)
        judge.judge.runtime = proof
        result, code = judge.run()
    return judge, result, code


def compare_unit(program, candidate, *, file_record, appended=(), runtime=None):
    _, result, code = run_unit(program, candidate, file_record, appended=appended, runtime=runtime)
    return result, code


def compare_other(program, candidate, *, file_record=None, appended=(), _measurement=None):
    """Use the unit comparison machinery for an explicitly supplied foreign input."""
    if candidate.kind != 1:
        raise Unusable('other input requires a relocatable object')
    files = [s.name for s in candidate.symtab if s.kind == 4]
    records = [s for s in program.symtab if s.kind == 4 and s.name in files]
    if file_record is not None and files:
        record = program.file_record(file_record)
        if len(files) != 1 or record.name != files[0]:
            raise Unusable('other input file record does not match selected program record')
        records = [record]
    elif len(records) > 1:
        raise Unusable('other input has no unique program file record')
    judge, result, code = run_unit(program, candidate, records[0].index if records else None,
                                   other=True, appended=appended, _measurement=_measurement)
    if any(r['state'] != 'exact' for r in result['header_copies']):
        result['state'], code = 'incomplete', 1
    result['symbols'] = [entry(p) for p in judge.pairs.values()]
    return result, code


def render(result, *, nonexact=False):
    lines = [result['state']+'; '+', '.join(f'{k} {v}' for k, v in result['counts'].items())]
    if result.get('condition'):
        lines[0] += '; '+result['condition']
    if result.get('runtime'):
        proof = result['runtime']
        lines.append(f"runtime input {proof['unit']['index']} SHA-256: {proof['object_sha256']}")
    lines += ['program SHA-256: '+result['program_sha256'],
              'object SHA-256: '+result['object_sha256']]
    lines += [f"contribution {public(r['input_name'])} -> {public(r['output_section'])} {hex(r['start']) if r['start'] is not None else '?'}+0x{r['size']:x}; alignment {r['alignment']}; {r['basis']}; {r['state']}" for r in result['contributions']]
    lines += [f"kept weak {r['symbol']['name']}: {r['state']}" for r in result['weak_symbols']]
    def show(row, prefix=''):
        lines.append(prefix+f"{row['check']} {row['name']}: {row['state']}"+
                     (f"; size {row['size']}" if 'size' in row else '')+
                     ('; '+row['reason'] if row.get('reason') else ''))
        if row['state'] == 'boundary' and 'gap' in row:
            gap = row['gap']
            lines[-1] += f"; gap section {gap['section']} {gap['first']['name']}..{gap['last']['name']}; side {row['side']}"
        ranges = row.get('data_ranges', [])+row.get('function', {}).get('data_ranges', [])
        fields = [('code', f) for f in row.get('function', {}).get('relocation_fields', [])]
        fields += [(data['section'], dict(f, offset=data['offset']+f['offset'])) for data in ranges for f in data.get('relocation_fields', [])]
        for section, field in fields:
            lines.append(f"  {section}+0x{field['offset']:x} {field['kind']}: {field['candidate_target']} -> {field['original_target']} ({field['state']})")
    for row in result['checks']:
        if not nonexact or row['state'] != 'exact':
            show(row)
    if result['header_copies']:
        lines.append(result['header_note'])
        for row in result['header_copies']:
            if not nonexact or row['state'] != 'exact':
                show(row, 'header ')
    return '\n'.join(lines)+'\n'


class ProbeJudge(Judge):
    """Compare a function with independently anchored file-local BSS evidence.

    A partial unit cannot establish function order or whole-unit equality.
    Only fully named, independently located BSS contributions can supply
    additional object identities to the ordinary function comparison.
    """

    def compare(self, name):
        self._use_bss = False
        result = super().compare(name)
        if result['state'] != 'unverified' or result['data'] != 'unverified':
            return result
        if not hasattr(self, '_bss'):
            self._bss = {}
            try:
                unit, report, _ = run_unit(self.program, self.candidate, self.file_record)
                for span in report['contributions']:
                    self._verify_span(unit, span)
            except Unusable:
                self._bss.clear()
        self._use_bss = bool(self._bss)
        return super().compare(name) if self._use_bss else result

    def _verify_span(self, unit, span):
        section = span['input_section']
        source = self.candidate.section(section)
        if (source.kind != 8 or source.flags != 3 or span['state'] != 'exact'
                or span['basis'] != 'named object' or section in unit.neighbour_sections
                or span['offset'] or span['size'] != source.size):
            return
        start, end = span['start'], span['start']+source.size
        out = self.program.section(span['section'])
        if out.kind != 8 or out.flags != 3 or any(
                i != span['section'] and s.flags & 2 and s.size and s.address < end and s.address+s.size > start
                for i, s in enumerate(self.program.sections)):
            return
        objects = [s for s in self.candidate.symtab if s.section == section and s.kind != 3]
        original = [s for s in self.program.symtab if s.section == span['section'] and s.kind != 3
                    and s.value < end and s.value+max(1, s.size) > start]
        if len(original) != len(objects):
            return
        offset = 0
        proof = {}
        for sym in sorted(objects, key=lambda s: s.value):
            target = unit.pairs.get(sym.index)
            if (not target or sym.value != offset or not sym.size or not sym.name
                    or sym.kind != 1 or sym.binding or target.binding or target.scope != unit.key
                    or target.kind != 1 or target.name != sym.name or target.size != sym.size
                    or target.visibility != sym.visibility or target.section != span['section']
                    or target.value != start+offset or (sym.index, target.value) not in unit.judge.verified_bss
                    or [s for s in self.by_name[sym.name] if not s.binding and s.scope == unit.key] != [target]):
                return
            proof[sym.index, target.value] = dict(name=sym.name, offset=offset, size=sym.size,
                original=target.index, section=section, base=start, extent=source.size)
            offset += sym.size
        if offset == source.size:
            self._bss.update(proof)

    def uninitialised_verified(self, sym, address):
        proof = self._bss.get((sym.index, address)) if self._use_bss else None
        if proof is None:
            return False
        self.result.setdefault('bss_evidence', []).append(proof)
        return True
