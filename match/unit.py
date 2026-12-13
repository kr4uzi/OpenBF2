"""Unit completeness from symbol evidence and compared allocated contributions."""
from collections import Counter, defaultdict
import json
import re

from .elf import Unusable
from .function import Judge, MAX_DATA_BYTES, MAX_FIELDS
from .layout import derive, derive_objects
from .padding import filler_only
from .ownership import Ownership, identity, public

VERDICTS = ('exact', 'different', 'missing', 'extra', 'unverified', 'boundary')
MAX_REPORT = 16*1024*1024
MAX_ROWS = 100000
STARTUP = re.compile(r'(?:_GLOBAL_[.$_].*|(?:_Z\d+)?__static_initialization_and_destruction_.*|(?:_Z\d+)?__tcf_\d+.*|_?GLOBAL__sub_[ID]_.*)')
TYPE_DATA = ('_ZTV', '_ZTI', '_ZTS', '_ZTT', '_ZTC')
ARRAYS = ('.ctors', '.dtors', '.init_array', '.fini_array')


def defined(image, kind):
    return [s for s in image.symtab if s.kind == kind and s.name and
            (0 < s.section < len(image.sections) or s.section == 0xfff2)]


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
    def __init__(self, program, candidate, file_record):
        self.p, self.o = program, candidate
        if len({s.table for s in program.symtab}) != 1 or len({s.table for s in candidate.symtab}) != 1:
            raise Unusable('unit requires one static symbol table per input')
        self.record = program.file_record(file_record)
        files = [s for s in candidate.symtab if s.kind == 4]
        if len(files) != 1 or files[0].name != self.record.name:
            raise Unusable('unit requires one candidate file record matching the selected program record')
        self.layout, self.units, self.layout_summary = derive(program)
        self.object_layout = derive_objects(program)
        self.object_owners = {(r["symbol_table"], r["symbol_index"]): r for r in self.object_layout}
        self.key = self.record.scope
        self.rows, self.headers = [], []
        self.report_bytes = 0
        self.covered = defaultdict(list)
        self.program_covered = defaultdict(list)
        self.pairs, self.foreign = {}, set()
        self.foreign_objects = set()
        self.used_bytes = self.used_fields = 0
        self.judge = UnitJudge(program, candidate, file_record, symbol_pairs=self.pairs)
        self.ownership = Ownership(program)
        for e in self.ownership.unplaced:
            self.add('extent', e['name'], 'unverified', 'program global has no certain extent or usable adjoining gap')
        definitions = set()
        for s in candidate.symtab:
            if s.binding != 1 or s.kind not in (1, 2) or not s.section:
                continue
            matches = [p for p in defined(program, s.kind) if p.name == s.name and p.binding in (1, 2)]
            if len(matches) == 1:
                definitions.add(identity(matches[0]))
        self.claims = self.ownership.claim(self.key, definitions)
        self.owned = {k for k, v in self.ownership.certain.items() if v == self.key}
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
        for original in own:
            matches = [s for s in candidates if s.index not in used and s.name == original.name and
                       (s.binding == 0) == (original.binding == 0)]
            if not matches and STARTUP.fullmatch(original.name):
                left = sorted([s for s in own if family(s) == family(original)], key=lambda s: (s.section, s.value))
                right = sorted([s for s in candidates if family(s) == family(original)], key=lambda s: (s.section, s.value))
                if len(left) == len(right):
                    matches = [right[left.index(original)]]
            if len(matches) != 1:
                self.add('startup' if STARTUP.fullmatch(original.name) else 'headers' if original.binding == 2 else 'functions', original.name,
                         'missing' if not matches else 'unverified', 'no unique candidate function')
                continue
            s = matches[0]
            self.pairs[s.index] = original
            used.add(s.index)
        layout_by_symbol = {(r['symbol_table'], r['symbol_index']): r for r in self.layout}
        for s in candidates:
            if s.index in used:
                continue
            if s.binding != 2:
                exists = any(p.name == s.name and p.binding in (1, 2) for p in defined(self.p, 2))
                self.add('functions', s.name, 'different' if exists else 'extra',
                         'misplaced function: claim is not an adjoining prefix, suffix or contiguous run' if exists else
                         'no program function for candidate definition')
                continue
            matches = [p for p in defined(self.p, 2) if p.name == s.name and p.binding in (1, 2)]
            if len(matches) != 1:
                self.add('headers', s.name, 'unverified', 'no unique kept header copy')
                continue
            original = matches[0]
            self.pairs[s.index] = original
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

    def charge(self):
        self.used_bytes += self.judge.data_bytes
        self.used_fields += self.judge.fields
        if self.used_bytes > MAX_DATA_BYTES or self.used_fields > MAX_FIELDS:
            raise Unusable('unit data work bound exceeded')

    def resolve_object(self, s):
        matches = [p for p in defined(self.p, 1) if p.name == s.name and
                   (p.binding == 0 and p.scope == self.key if s.binding == 0 else p.binding in (1, 2))]
        unique = {(p.section, p.value, p.size): p for p in matches}
        return next(iter(unique.values())) if len(unique) == 1 else None

    def data_objects(self):
        objects = defined(self.o, 1)
        paired = set()
        for s in objects:
            p = self.resolve_object(s)
            check = 'types' if s.name.startswith(TYPE_DATA) else 'bss' if s.section == 0xfff2 or self.o.section(s.section).kind == 8 else 'data'
            if p is None:
                ambiguous = any(p.name == s.name and (p.binding == 0 and p.scope == self.key if s.binding == 0 else p.binding in (1, 2)) for p in defined(self.p, 1))
                state = 'unverified' if ambiguous or s.binding == 2 else 'extra'
                self.add(check, s.name, state, 'no unique program object')
                self.account(s)
                continue
            self.pairs[s.index] = p
            paired.add((p.table, p.index))
        for p in defined(self.p, 1):
            evidence = self.object_owners.get((p.table, p.index))
            if evidence is not None and self.owner(evidence) == self.key and (p.table, p.index) not in paired:
                self.add('types' if p.name.startswith(TYPE_DATA) else 'data', p.name, 'missing', 'program object of this unit absent from candidate')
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
            if evidence and s.binding == 2:
                if evidence['unit_basis'] in ('record', 'anchored', 'bounded'):
                    foreign = self.owner(evidence) != self.key
                else:
                    undecided = True
                    self.undecided_objects.add(s.index)
            elif evidence and self.owner(evidence) != self.key and s.section != 0xfff2:
                self.add(check, s.name, 'different', 'misplaced object: claim is not an adjoining prefix, suffix or contiguous run')
            elif s.binding != 2 and identity(p) not in self.owned:
                self.add(check, s.name, 'different', 'misplaced object outside certain extent and adjoining gaps')
            state, reason = 'exact', ''
            ranges = []
            alignment = s.value if sec is None else min(max(1, sec.alignment), (s.value & -s.value) if s.value else max(1, sec.alignment))
            if (sec is not None and sec.flags & 0x400) or ps.flags & 0x400:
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
                ranges = self.judge.result['data_ranges']
            if foreign:
                self.foreign_objects.add(s.index)
            if undecided and state != 'exact':
                self.add(check, s.name, state, reason, header=True, size=s.size, data_ranges=ranges)
                state, reason = 'unverified', 'kept weak data differs with undecided ownership'
            self.add(check, s.name, state, reason, header=foreign, size=s.size, alignment=alignment, data_ranges=ranges)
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
            self.charge()
            check = 'startup' if STARTUP.fullmatch(s.name) else 'headers' if s.binding == 2 else 'functions'
            state, reason = row['state'], row.get('reason', '')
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
            for rel in self.o.relocations.get(s.section, []):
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
        for s in defined(self.o, 1):
            p = self.pairs.get(s.index)
            if p and s.section != 0xfff2:
                bases[s.section].add(p.value-s.value)
        return bases

    def anonymous_data(self):
        bases = self.reference_bases()
        for i, s in enumerate(self.o.sections):
            if not s.flags & 2 or s.flags & 4 or not s.size or s.flags & 16 or s.name in ARRAYS:
                continue
            gaps = list(span_gaps(0, s.size, self.covered[i]))
            if not gaps:
                continue
            if len(bases[i]) != 1:
                continue
            base = next(iter(bases[i]))
            try:
                pi, po = self.p.at(base, s.size)
            except Unusable:
                self.add('data', s.name, 'different', 'referenced contribution lies outside program', size=s.size)
                self.covered[i].append((0, s.size))
                continue
            # An extent is proved by named end anchors or by adjacent record
            # contributions/section boundaries. A reference alone proves no end.
            ps = self.p.section(pi)
            anchors = [x for x in defined(self.o, 1) if x.section == i and x.index in self.pairs]
            end_known = any(x.value+x.size == s.size for x in anchors)
            boundary = base+s.size == ps.address+ps.size or any(x.scope and x.scope != self.key and x.section == pi and x.value == base+s.size for x in self.p.symtab)
            whole = end_known or boundary
            if not whole:
                continue
            if any(x.section == pi and x.scope and x.scope != self.key and x.value < base+s.size and x.value+x.size > base for x in self.p.symtab if x.kind in (1, 2)):
                self.add('data', s.name, 'unverified', 'contribution overlaps another file record', size=s.size)
                continue
            self.reset_data()
            previous = self.judge.contributions.get(i)
            # The located extent supplies identity while every byte/field is
            # checked. Publish it to function comparisons only on success.
            self.judge.contributions[i] = (base, s.size)
            if (s.flags & 1) != (ps.flags & 1):
                state, reason = 'different', 'data section permissions differ'
            elif s.kind == 8:
                state, reason = ('exact', '') if ps.kind == 8 else ('different', 'BSS contribution is initialized')
            else:
                try:
                    state, reason = self.judge.compare_range(i, 0, base, s.size, True)
                    state = {'equal': 'exact', 'unresolved': 'unverified'}.get(state, state)
                except Unusable as error:
                    state, reason = 'unverified', str(error)
                self.charge()
            self.add('data', s.name, state, reason, size=s.size, extent='whole contribution')
            self.covered[i].append((0, s.size))
            if state != 'exact':
                if previous is None:
                    self.judge.contributions.pop(i, None)
                else:
                    self.judge.contributions[i] = previous

    def mergeable(self):
        for i, sec in enumerate(self.o.sections):
            if not sec.flags & 2 or not sec.flags & 16 or not sec.size:
                continue
            if sec.kind == 8 or sec.flags & 32 and sec.entry != 1:
                continue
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
            for start, end in entries:
                found, failed, unresolved = False, False, False
                foreign_only = True
                # All referencing places must land on this same entry, including
                # interior offsets; one equal use cannot conceal a redirected use.
                for f in defined(self.o, 2)+defined(self.o, 1):
                    p = self.pairs.get(f.index)
                    if p is None:
                        continue
                    for rel in self.o.relocations.get(f.section, []):
                        if rel.symbol.section != i or rel.kind not in (1, 2) or not f.value <= rel.offset <= f.value+f.size-4:
                            continue
                        a = int.from_bytes(self.o.bytes(f.section, rel.offset, 4), 'little', signed=True)
                        offset = rel.symbol.value+a+(4 if rel.kind == 2 else 0)
                        if not start <= offset < end:
                            continue
                        found = True
                        foreign_only &= f.index in self.foreign or f.index in self.foreign_objects
                        self.reset_data()
                        if rel.offset-f.value+4 > p.size:
                            failed = True
                            continue
                        try:
                            old = self.p.bytes(p.section, p.value-self.p.section(p.section).address+rel.offset-f.value, 4)
                            field = self.judge.field(rel, f.section, old, p.value+rel.offset-f.value, (), 0)
                        except Unusable:
                            unresolved = True
                            continue
                        failed |= field['state'] == 'different'
                        unresolved |= field['state'] != 'equal'
                        self.charge()
                state = 'different' if failed else 'unverified' if unresolved or not found else 'exact'
                self.add('rodata', sec.name+f'+0x{start:x}', state, '' if found else 'mergeable entry has no verified referencing place', size=end-start, header=found and foreign_only)
                self.covered[i].append((start, end))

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
                    matches = [self.pairs[f.index] for f in defined(self.o, 2)
                               if f.section == rel.symbol.section and f.value == rel.symbol.value+addend and f.index in self.pairs]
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
        own_addresses = {r['address'] for r in self.layout if self.owner(r) == self.key}
        for section, counts in expected.items():
            for address, count in counts.items():
                if address in own_addresses and seen[section][address] < count:
                    self.add('startup', section, 'missing', 'unit array entries absent from candidate', address=address, count=count-seen[section][address])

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
        for r in self.layout:
            if self.owner(r) == self.key:
                assigned[r['section']].append(r)
        for name, rows in assigned.items():
            for sec, ps in enumerate(self.p.sections):
                if ps.name != name:
                    continue
                start = min(r['address'] for r in rows)
                end = max(r['address']+r['size'] for r in rows)
                foreign = [(r['address'], r['address']+r['size']) for r in self.layout if r['section'] == name and self.owner(r) != self.key]
                for lo, hi in span_gaps(start, end, self.program_covered[sec]):
                    if any(a < hi and b > lo for a, b in foreign):
                        self.add('coverage', name+f'+0x{lo-ps.address:x}', 'unverified', 'unit code extent crosses another or undecided function', size=hi-lo)
                    else:
                        state = 'exact' if filler_only(self.p.bytes(sec, lo-ps.address, hi-lo)) else 'unverified'
                        self.add('coverage', name+f'+0x{lo-ps.address:x}', state, 'program padding' if state == 'exact' else 'uncovered program code', size=hi-lo)

    def run(self):
        self.pair_functions()
        self.data_objects()
        self.anonymous_data()
        self.function_checks()
        self.mergeable()
        self.startup_arrays()
        self.leftovers()
        counts = {v: sum(r['state'] == v for r in self.rows) for v in VERDICTS}
        complete = not any(counts[v] for v in VERDICTS[1:-1])
        result = dict(state='complete' if complete else 'incomplete',
                      counts=counts, checks=self.rows, header_copies=self.headers,
                      program_sha256=self.ownership.digest,
                      unit=public(dict(table=self.key[0], index=self.key[1], name=self.record.name)),
                      claims=public(self.claims),
                      condition=('Complete, provided neighbouring units claim the listed boundary entries.' if complete else
                                 'Neighbouring units must also claim the listed boundary entries.') if counts['boundary'] else '',
                      header_note='Copies kept elsewhere are header findings and do not fail this unit.')
        if len(json.dumps(result, ensure_ascii=True, indent=2).encode()) > MAX_REPORT:
            raise Unusable('unit report byte bound exceeded')
        return result, 0 if result['state'] == 'complete' else 1


def compare_unit(program, candidate, *, file_record):
    return Unit(program, candidate, file_record).run()


def render(result, *, nonexact=False):
    lines = [result['state']+'; '+', '.join(f'{k} {v}' for k, v in result['counts'].items())]
    if result.get('condition'):
        lines[0] += '; '+result['condition']
    def show(row, prefix=''):
        lines.append(prefix+f"{row['check']} {row['name']}: {row['state']}"+
                     (f"; size {row['size']}" if 'size' in row else '')+
                     ('; '+row['reason'] if row.get('reason') else ''))
        if row['state'] == 'boundary':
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
