"""The lookup tables of the judge give the answers of the plain scans they replace.

Each scan is written out here as it stood before its table. Hand-made tables hold the hard cases; seeded
random tables hold many more. No compiler or program is run.
"""
from collections import defaultdict
import copy
import dataclasses
import gc
import hashlib
import json
import pickle
import random
import re
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import weakref

from match import ELF, Unusable
from match import contributions, function, ownership, unit
from match.elf import Relocation, Symbol, _Tracked
from match.function import PIC, Judge, Unsupported
from match.linker import symbol_basis
from match.unit import compare_unit, defined, defined_in, defined_named, run_unit
from match_fixtures import Writer, u32

KINDS = (0, 1, 2, 3, 4, 6)
SECTIONS = (0, 1, 2, 3, 4, 0xfff1, 0xfff2)


# --- the scans as they were --------------------------------------------------------------------------

def scan_defined(image, kind):
    return [s for s in image.symtab if s.kind == kind and s.name and
            (0 < s.section < len(image.sections) or s.section == 0xfff2)]


def scan_file_record(image, index):
    records = [s for s in image.symtab if s.kind == 4 and s.index == index]
    if len(records) != 1:
        raise Unusable('file record index must identify one STT_FILE symbol in .symtab')
    return records[0]


def scan_gap_symbol(program, section, start, end):
    found = []
    for s in program.symtab:
        if s.section != section:
            continue
        value = s.value
        if s.kind == 6:
            if not program.section(section).flags & 0x400 or program.tls_address is None:
                continue
            value += program.tls_address
        if start <= value < end or s.size and value < end and value+s.size > start:
            found.append((value, s.table, s.index, s))
    return min(found, key=lambda v: v[:3])[-1] if found else None


def scan_mergeable(self):
    from match.unit import Unusable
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
            locations = set()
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
                        place = p.value+rel.offset-f.value
                        field = self.judge.field(rel, f.section, old, place, (), 0)
                        target = (int.from_bytes(old, 'little')+(place+4 if rel.kind == 2 else 0)) & 0xffffffff
                        locations.add(target-(offset-start))
                    except Unusable:
                        unresolved = True
                        continue
                    failed |= field['state'] == 'different'
                    unresolved |= field['state'] != 'equal'
                    self.charge()
            state = 'different' if failed else 'unverified' if unresolved or not found else 'exact'
            self.add('rodata', sec.name+f'+0x{start:x}', state, '' if found else 'mergeable entry has no verified referencing place', size=end-start, header=found and foreign_only)
            self.covered[i].append((start, end))
            if state == 'exact':
                for address in sorted(locations):
                    pi, _ = self.p.at(address, end-start)
                    self.record_contribution(i, pi, address, end-start, 'reference', state,
                                             offset=start, sharing='mergeable')


class ScanOwnership(ownership.Ownership):
    """Ownership as it was built by plain scans of the spans and of the remaining globals."""

    def __init__(self, program, *, linker_made=None):
        identity, entry = ownership.identity, ownership.entry
        excluded = ownership.linker_sections(program) if linker_made is None else linker_made
        if program.kind not in (2, 3) or len({s.table for s in program.symtab}) != 1:
            raise Unusable('ownership requires a linked program with one static symbol table')
        self.digest = hashlib.sha256(program.data).hexdigest()
        self.units = [s.scope for s in program.symtab if s.kind == 4]
        order = {key: n for n, key in enumerate(self.units)}
        self.certain, self.gaps, self.unplaced = {}, [], []
        self._tail = None
        self.weak = {identity(s): entry(s) for s in program.symtab
                     if s.name and s.binding == 2 and s.kind in (1, 2, 6)
                     and 0 < s.section < len(program.sections)
                     and program.section(s.section).flags & 2 and s.section not in excluded}
        sections = defaultdict(list)
        for s in program.symtab:
            if (s.name and s.kind in (1, 2) and 0 < s.section < len(program.sections)
                    and program.section(s.section).flags & 2 and s.section not in excluded):
                sections[s.section, s.kind].append(s)
        for (section, kind), symbols in sorted(sections.items()):
            locals_ = defaultdict(list)
            for s in symbols:
                if s.binding == 0 and s.scope in order:
                    locals_[s.scope].append(s)
                    self.certain[identity(s)] = s.scope
            spans = sorted((min(s.value for s in values), max(s.value+s.size for s in values), key)
                           for key, values in locals_.items())
            globals_ = sorted((s for s in symbols if s.binding == 1),
                              key=lambda s: (s.value, s.name, s.index))
            remaining = []
            in_gaps = set()
            for s in globals_:
                owners = [key for lo, hi, key in spans if lo <= s.value and s.value+s.size <= hi]
                if len(owners) == 1:
                    self.certain[identity(s)] = owners[0]
                elif not owners:
                    remaining.append(s)
            for n in range(len(spans)+1):
                left = spans[n-1] if n else None
                right = spans[n] if n < len(spans) else None
                if left and right and (left[1] > right[0] or order[left[2]] >= order[right[2]]):
                    continue
                entries = [s for s in remaining if (not left or s.value >= left[1]) and
                           (not right or s.value+s.size <= right[0])]
                if not entries:
                    continue
                lo = order[left[2]] if left else 0
                hi = order[right[2]] if right else len(self.units)-1
                gap = dict(id=dict(section=section, kind=kind, first=entry(entries[0]), last=entry(entries[-1])),
                           entries=[entry(s) for s in entries], units=[list(k) for k in self.units[lo:hi+1]],
                           before=list(left[2]) if left else None, after=list(right[2]) if right else None)
                self.gaps.append(gap)
                in_gaps.update(identity(s) for s in entries)
            unplaced = [s for s in globals_ if identity(s) not in self.certain and identity(s) not in in_gaps]
            self.unplaced.extend(entry(s) for s in unplaced)
            if (unplaced and kind == 2 and program.kind == 2 and len(spans) >= 3
                    and program.section(section).name == '.text'
                    and sum(s.name == '.text' for s in program.sections) == 1):
                self._tail = self._reversed_tail(program, section, order, spans, unplaced)


def scan_public(value):
    if isinstance(value, str):
        value = re.sub(r'(?:[A-Za-z]:[\\/]|/)[^\s|;]*', '<path>', value)
        return ''.join(ch if ch.isprintable() else f'\\x{ord(ch):02x}' if ord(ch) <= 255 else
                       f'\\u{ord(ch):04x}' if ord(ch) <= 65535 else f'\\U{ord(ch):08x}' for ch in value)
    if isinstance(value, list):
        return [scan_public(v) for v in value]
    if isinstance(value, dict):
        return {k: scan_public(v) for k, v in value.items()}
    return value


def scan_crossing(runs, lo, hi):
    return any(a < hi and b > lo for a, b in runs)


def scan_range_relocations(self, section, start, size):
    rels = []
    for r in self.candidate.relocations.get(section, []):
        if r.kind == 0:
            continue
        if r.offset < start+size and r.offset+4 > start:
            if r.offset < start or r.offset+4 > start+size:
                raise Unusable('relocation straddles compared range')
            if r.kind in PIC:
                raise Unsupported('unsupported: position-independent')
            if r.kind not in (1, 2):
                raise Unsupported('unsupported relocation kind '+str(r.kind))
            rels.append(r)
    return rels


def scan_places(image, section, start, end):
    """The relocations of a function or object from start to end-4, as the unit visited them."""
    return [r for r in image.relocations.get(section, []) if start <= r.offset <= end-4]


def scan_covering(self, section, offset):
    symbols = [s for s in self.candidate.symtab if s.section == section and
               s.kind in (0, 1, 2) and (s.name or s.size)]
    covered = [s for s in symbols if s.value <= offset < s.value+s.size or
               s.value == offset and not s.size]
    return covered or ([s for s in symbols if s.size and s.value+s.size == offset]
                       if offset == self.candidate.section(section).size else [])


def scan_preceding(self, section, offset):
    s = self.candidate.section(section)
    if offset == s.size:
        return []
    symbols = [sym for sym in self.candidate.symtab if sym.section == section and
               sym.kind in (0, 1, 2) and (sym.name or sym.size)]
    previous = [sym for sym in symbols if sym.name and sym.size and sym.value+sym.size <= offset]
    if not previous:
        return []
    end = max(sym.value+sym.size for sym in previous)
    next_start = min((sym.value for sym in symbols if sym.value >= end), default=s.size)
    if offset == end or (end < offset < next_start and next_start-end < s.alignment and
                        s.kind != 8 and not any(self.candidate.bytes(section, end, next_start-end))):
        return [sym for sym in previous if sym.value+sym.size == end]
    return []


# --- images ------------------------------------------------------------------------------------------

def linked():
    """A linked image with code, data, a thread-local section and a section without symbols."""
    p = Writer(2)
    p.section('.text', b'\x90'*0x100, flags=6, address=0x1000)
    p.section('.data', bytes(0x40), flags=3, address=0x4000, align=4)
    p.section('.tdata', bytes(0x20), flags=0x403, address=0x5000, align=4)
    p.section('.rodata', bytes(0x10), address=0x6000)
    p.symbol('one.cpp', kind=4, binding=0, section=0xfff1)
    return ELF(p.build())


def random_symbols(rng, image, count):
    names = ['', 'a', 'b', 'c', 'dup', 'x.cpp', 'y.cpp']
    table = image.symtab[0].table
    symbols = []
    for n in range(count):
        symbols.append(Symbol(rng.choice(names), rng.randrange(0x0ff0, 0x6020), rng.choice((0, 0, 1, 4, 8, 0x30)),
                              rng.choice((0, 1, 2)), rng.choice(KINDS), rng.choice(SECTIONS), table,
                              rng.choice((n, n, rng.randrange(count))), visibility=rng.choice((0, 2))))
    return symbols


def hard_symbols(image):
    """Two symbols of one name, two at one address, size 0, one reaching into a range from before it,
    undefined, absolute, common and thread-local symbols; section 4 has none."""
    t = image.symtab[0].table
    return [Symbol('', 0, 0, 0, 0, 0, t, 0),
            Symbol('one.cpp', 0, 0, 0, 4, 0xfff1, t, 1),
            Symbol('dup', 0x1000, 8, 1, 2, 1, t, 2), Symbol('dup', 0x1010, 8, 0, 2, 1, t, 3),
            Symbol('same', 0x1020, 4, 1, 2, 1, t, 4), Symbol('alias', 0x1020, 4, 2, 2, 1, t, 5),
            Symbol('empty', 0x1030, 0, 0, 0, 1, t, 6), Symbol('wide', 0x1038, 0x20, 1, 2, 1, t, 7),
            Symbol('undefined', 0, 0, 1, 0, 0, t, 8), Symbol('absolute', 0x1040, 4, 1, 1, 0xfff1, t, 9),
            Symbol('common', 4, 16, 1, 1, 0xfff2, t, 10), Symbol('tls', 0x8, 4, 1, 6, 3, t, 11),
            Symbol('tls_empty', 0x10, 0, 0, 6, 3, t, 12), Symbol('two.cpp', 0, 0, 0, 4, 0xfff1, t, 13),
            Symbol('two.cpp', 0, 0, 0, 4, 0xfff1, t, 13), Symbol('data', 0x4000, 4, 0, 1, 2, t, 14)]


def tables():
    """The hand-made table, an empty one and seeded random ones, each on an image of its own."""
    image = linked()
    image.symtab = hard_symbols(image)
    yield 'hard', image
    empty = linked()
    empty.symtab = []
    yield 'empty', empty
    rng = random.Random(20261225)
    for case in range(2000):
        image = linked()
        image.symtab = random_symbols(rng, image, rng.randrange(0, 40))
        image.tls_address = rng.choice((None, 0x5000))
        yield case, image


class SymbolTables(unittest.TestCase):
    def test_defined_equals_the_scan(self):
        for case, image in tables():
            names = {s.name for s in image.symtab} | {'missing'}
            for kind in KINDS+(5,):
                expected = scan_defined(image, kind)
                self.assertEqual(defined(image, kind), expected, (case, kind))
                self.assertEqual(defined(image, [kind]), scan_defined(image, [kind]), (case, kind))
                for name in names:
                    self.assertEqual(list(defined_named(image, kind, name)),
                                     [s for s in expected if s.name == name], (case, kind, name))
                for section in SECTIONS+(5,):
                    self.assertEqual(list(defined_in(image, kind, section)),
                                     [s for s in expected if s.section == section], (case, kind, section))

    def test_file_record_equals_the_scan(self):
        for case, image in tables():
            for index in [*{s.index for s in image.symtab}, -1, 999, 1.0, True, '1', [], [1], {}]:
                try:
                    expected = scan_file_record(image, index)
                except Unusable as error:
                    with self.assertRaisesRegex(Unusable, '^'+str(error)+'$'):
                        image.file_record(index)
                else:
                    self.assertIs(image.file_record(index), expected, (case, index))

    def test_section_symbols_equal_the_scan(self):
        for case, image in tables():
            for section in SECTIONS+(5, 0xff00, [1]):
                self.assertEqual(list(image.section_symbols(section)),
                                 [s for s in image.symtab if s.section == section], (case, section))

    def test_section_range_holds_every_symbol_in_or_into_the_range(self):
        rng = random.Random(1789)
        for case, image in tables():
            for _ in range(8):
                section = rng.choice((1, 2, 3, 4, 0xfff1))
                start = rng.randrange(0x0fe0, 0x6040)
                end = start+rng.choice((0, 1, 2, 4, 8, 0x40))
                found = list(image.section_range(section, start, end))
                symbols = [s for s in image.symtab if s.section == section]
                inside = [s for s in symbols if start <= s.value < end or s.value < end and s.value+s.size > start]
                self.assertTrue(all(any(s is f for f in found) for s in inside), (case, section, start, end))
                if any(s.kind == 6 for s in symbols):
                    self.assertEqual(found, symbols, (case, section))
                else:
                    self.assertEqual(found, [s for s in sorted(symbols, key=lambda s: s.value) if any(s is f for f in found)])

    def test_gap_symbol_equals_the_scan(self):
        rng = random.Random(4711)
        for case, image in tables():
            for _ in range(8):
                section = rng.choice((1, 2, 3, 4))
                start = rng.randrange(0x0fe0, 0x6040)
                end = start+rng.choice((1, 2, 4, 8, 0x40))
                expected = scan_gap_symbol(image, section, start, end)
                self.assertIs(contributions.gap_symbol(image, section, start, end), expected,
                              (case, section, hex(start), hex(end)))

    def test_gap_symbol_hard_ranges(self):
        image = linked()
        image.symtab = hard_symbols(image)
        image.tls_address = 0x5000
        for section, start, end, name in ((1, 0x1004, 0x1008, 'dup'), (1, 0x1020, 0x1024, 'same'),
                                          (1, 0x1030, 0x1031, 'empty'), (1, 0x1050, 0x1054, 'wide'),
                                          (1, 0x1060, 0x1100, None), (3, 0x500a, 0x500c, 'tls'),
                                          (3, 0x5010, 0x5011, 'tls_empty'), (4, 0x6000, 0x6010, None),
                                          (0xfff1, 0x1040, 0x1044, 'absolute')):
            found = contributions.gap_symbol(image, section, start, end)
            self.assertEqual(found.name if found else None, name, (section, hex(start)))
            self.assertIs(found, scan_gap_symbol(image, section, start, end))
        image.tls_address = None
        self.assertIsNone(contributions.gap_symbol(image, 3, 0x500a, 0x500c))
        # A section index which cannot be hashed equals no symbol's section, as in the scan.
        self.assertIsNone(contributions.gap_symbol(image, [1], 0x1000, 0x1004))
        self.assertIsNone(scan_gap_symbol(image, [1], 0x1000, 0x1004))

    def test_a_returned_list_is_the_callers_own(self):
        image = linked()
        image.symtab = hard_symbols(image)
        first = defined(image, 2)
        expected = list(first)
        first.append(first[0])
        first.sort(key=lambda s: -s.value)
        del first[1:]
        self.assertEqual(defined(image, 2), expected)
        self.assertIsInstance(image.section_symbols(1), tuple)

    def test_a_copy_with_another_list_and_a_grown_list_get_their_own_tables(self):
        image = linked()
        image.symtab = hard_symbols(image)
        self.assertEqual([s.name for s in defined(image, 2)], ['dup', 'dup', 'same', 'alias', 'wide'])
        basis = symbol_basis(image, {(image.symtab[0].table, 2)})
        self.assertEqual([s.name for s in defined(basis, 2)], ['dup', 'same', 'alias', 'wide'])
        self.assertEqual([s.name for s in defined(image, 2)], ['dup', 'dup', 'same', 'alias', 'wide'])
        self.assertIsNone(contributions.gap_symbol(image, 4, 0x6000, 0x6010))
        image.symtab.append(Symbol('late', 0x6004, 4, 1, 1, 4, image.symtab[0].table, 15))
        self.assertEqual(contributions.gap_symbol(image, 4, 0x6000, 0x6010).name, 'late')
        self.assertEqual(image.file_record(1).name, 'one.cpp')
        with self.assertRaisesRegex(Unusable, 'identify one STT_FILE'):
            image.file_record(13)


def answers(image):
    """Every answer of the symbol tables for one image, as plain lists."""
    found = {}
    for kind in KINDS:
        found['defined', kind] = defined(image, kind)
        for name in ('', 'dup', 'same', 'wide', 'moved', 'one.cpp'):
            found['named', kind, name] = list(defined_named(image, kind, name))
        for section in SECTIONS:
            found['in', kind, section] = list(defined_in(image, kind, section))
    for section in SECTIONS:
        found['section', section] = list(image.section_symbols(section))
        for start, end in ((0x1000, 0x1008), (0x1030, 0x1031), (0x1050, 0x1054), (0x4000, 0x4004), (0x5008, 0x500c)):
            found['range', section, start] = {id(s) for s in image.section_range(section, start, end)}
            found['gap', section, start] = id(contributions.gap_symbol(image, section, start, end))
    for index in (1, 13, 14, 20):
        found['record', index] = outcome(image.file_record, index)
    found['files'] = list(image.lookup(function._file_names))
    return found


def scanned(image):
    """The same answers from the plain scans."""
    found = {}
    for kind in KINDS:
        found['defined', kind] = scan_defined(image, kind)
        for name in ('', 'dup', 'same', 'wide', 'moved', 'one.cpp'):
            found['named', kind, name] = [s for s in scan_defined(image, kind) if s.name == name]
        for section in SECTIONS:
            found['in', kind, section] = [s for s in scan_defined(image, kind) if s.section == section]
    for section in SECTIONS:
        symbols = [s for s in image.symtab if s.section == section]
        found['section', section] = symbols
        for start, end in ((0x1000, 0x1008), (0x1030, 0x1031), (0x1050, 0x1054), (0x4000, 0x4004), (0x5008, 0x500c)):
            # Every symbol which starts in the range or reaches into it, and nothing outside the section.
            inside = {id(s) for s in symbols if start <= s.value < end or s.value < end and s.value+s.size > start}
            found['range', section, start] = inside
            found['gap', section, start] = id(scan_gap_symbol(image, section, start, end))
    for index in (1, 13, 14, 20):
        found['record', index] = outcome(scan_file_record, image, index)
    found['files'] = [s.name for s in image.symtab if s.kind == 4]
    return found


class ChangedFields(unittest.TestCase):
    def assertAnswersAreScans(self, image, label):
        found, expected = answers(image), scanned(image)
        for key, value in expected.items():
            if key[0] == 'range':
                self.assertLessEqual(value, found[key], (label, key))
                self.assertLessEqual(found[key], {id(s) for s in image.symtab if s.section == key[1]}, (label, key))
            else:
                self.assertEqual(found[key], value, (label, key))

    def test_a_symbol_field_assigned_again_gives_new_tables(self):
        changes = [('section', 2, 4), ('section', 7, 2), ('value', 7, 0x4000), ('size', 4, 0x40), ('kind', 6, 2),
                   ('kind', 11, 1), ('name', 4, 'moved'), ('name', 2, ''), ('index', 13, 20), ('kind', 1, 0),
                   ('section', 14, 0), ('value', 11, 0x1050), ('section', 11, 1)]
        image = linked()
        image.symtab = hard_symbols(image)
        image.tls_address = 0x5000
        self.assertAnswersAreScans(image, 'as read')
        for field, position, value in changes:
            setattr(image.symtab[position], field, value)
            self.assertAnswersAreScans(image, (field, position, value))

    def test_a_relocation_offset_assigned_again_gives_new_tables(self):
        image = linked()
        symbol = image.symtab[0]
        image.relocations = {1: [Relocation(8, 1, symbol), Relocation(0, 2, symbol), Relocation(20, 1, symbol)]}
        self.assertEqual([r.offset for r in image.relocations_at(1, 0, 16)], [8, 0])
        image.relocations[1][2].offset = 4
        image.relocations[1][0].offset = 40
        for start, end in ((0, 16), (4, 5), (0, 64), (9, 41)):
            self.assertEqual(image.relocations_at(1, start, end+3), scan_places(image, 1, start, end+4), (start, end))

    def test_a_marker_moved_after_a_unit_was_judged(self):
        """A program judged once, then a local marker without type moved to another section and judged again."""
        p, o = Writer(2), Writer(1)
        pt = p.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
        pd = p.section('.data', bytes(4), flags=3, address=0x4000)
        p.symbol('0.cpp', kind=4, binding=0, section=0xfff1)
        p.symbol('f0', 0x1000, 1, binding=0, section=pt)
        p.symbol('__init_array_end', 0x4000, 0, binding=0, kind=0, section=pd)
        ot = o.section('.text', b'\xc3', flags=6)
        o.symbol('0.cpp', kind=4, binding=0, section=0xfff1)
        o.symbol('f0', 0, 1, binding=0, section=ot)
        program, obj = ELF(p.build()), ELF(o.build())
        first = compare_unit(program, obj, file_record=1)[0]
        self.assertTrue(program.__dict__.get('_tables'))
        marker = program.symtab[-1]
        for section in (0xfff1, 1):
            marker.section, marker.value = section, 0x1002
            self.assertEqual(program.lookup(unit._definitions), unit._definitions(program), section)
            self.assertAnswersAreScans(program, section)
            self.assertEqual(compare_unit(program, obj, file_record=1)[0]['state'], first['state'])

    def test_reading_and_copying_change_no_field(self):
        image = linked()
        image.symtab = hard_symbols(image)
        defined(image, 2)
        tables = image.__dict__['_tables']
        before = _Tracked.changes
        symbol = image.symtab[2]
        ELF(linked().data)
        copy.copy(symbol)
        copy.deepcopy(symbol)
        pickle.loads(pickle.dumps(symbol))
        dataclasses.replace(symbol, value=1)
        Symbol('new', 1, 2, 1, 2, 1, 8, 99)
        self.assertEqual(_Tracked.changes, before)
        defined(image, 2)
        self.assertIs(image.__dict__['_tables'], tables)
        symbol.value = symbol.value
        self.assertEqual(_Tracked.changes, before+1)
        defined(image, 2)
        self.assertIsNot(image.__dict__['_tables'], tables)


def random_relocations(rng, image):
    """Relocation lists in any order, with repeated offsets and fields of every kind."""
    lists = {}
    for section in rng.sample((1, 2, 3, 4), rng.randrange(0, 4)):
        rels = [Relocation(rng.randrange(0, 0x60), rng.choice((0, 1, 1, 2, 2, 3, 5, 9)),
                           rng.choice(image.symtab) if image.symtab else None)
                for _ in range(rng.randrange(0, 24))]
        if rng.random() < 0.5:
            rels.sort(key=lambda r: r.offset)
        lists[section] = rels
    return lists


def outcome(call, *args):
    try:
        return call(*args)
    except Unusable as error:
        return type(error), str(error)


class RelocationTables(unittest.TestCase):
    def test_ranges_equal_the_scans(self):
        rng = random.Random(31337)
        seen = defaultdict(int)
        for case, image in tables():
            image.relocations = random_relocations(rng, image)
            fake = SimpleNamespace(candidate=image)
            for _ in range(6):
                section = rng.choice((1, 2, 3, 4, 7))
                start = rng.randrange(-4, 0x64)
                size = rng.choice((0, 1, 3, 4, 5, 8, 16, 0x40))
                expected = outcome(scan_range_relocations, fake, section, start, size)
                self.assertEqual(outcome(Judge.range_relocations, fake, section, start, size), expected,
                                 (case, section, start, size))
                seen[expected[1] if isinstance(expected, tuple) else bool(expected)] += 1
                self.assertEqual(image.relocations_at(section, start, start+size-3),
                                 scan_places(image, section, start, start+size), (case, section, start, size))
        self.assertTrue(all(seen[k] for k in (True, False, 'relocation straddles compared range',
                                               'unsupported: position-independent',
                                               'unsupported relocation kind 5')), seen)

    def test_a_replaced_or_grown_list_is_sorted_again(self):
        image = linked()
        symbol = image.symtab[0]
        image.relocations = {1: [Relocation(8, 1, symbol), Relocation(0, 2, symbol)]}
        self.assertEqual([r.offset for r in image.relocations_at(1, 0, 16)], [8, 0])
        image.relocations[1].insert(0, Relocation(4, 1, symbol))
        self.assertEqual([r.offset for r in image.relocations_at(1, 0, 16)], [4, 8, 0])
        image.relocations[1] = [Relocation(12, 1, symbol)]
        self.assertEqual([r.offset for r in image.relocations_at(1, 0, 16)], [12])
        found = image.relocations_at(1, 0, 16)
        found.clear()
        self.assertEqual(len(image.relocations_at(1, 0, 16)), 1)
        self.assertEqual(image.relocations_at(2, 0, 16), [])


class CandidateSymbols(unittest.TestCase):
    def test_covering_and_preceding_equal_the_scans(self):
        rng = random.Random(2468)
        seen = defaultdict(int)
        for case in range(2000):
            image = linked()
            table = image.symtab[0].table
            image.symtab = [Symbol(rng.choice(('', 'a', 'b')), rng.randrange(0, 0x48), rng.choice((0, 0, 1, 4, 8)),
                                   rng.choice((0, 1, 2)), rng.choice(KINDS), rng.choice((1, 2, 3, 4, 0xfff1)), table, n)
                            for n in range(rng.randrange(0, 30))]
            if rng.random() < 0.3:
                data = bytearray(image.data)
                section = image.section(2)
                data[section.offset+rng.randrange(section.size)] = 1
                image.data = bytes(data)
            fake = SimpleNamespace(candidate=image)
            for _ in range(6):
                section = rng.choice((1, 2, 3, 4))
                size = image.section(section).size
                offset = rng.choice((0, size, size-1, rng.randrange(0, size+1)))
                for new, old in ((Judge.covering, scan_covering), (Judge.preceding, scan_preceding)):
                    expected = outcome(old, fake, section, offset)
                    self.assertEqual(outcome(new, fake, section, offset), expected, (case, new.__name__, section, offset))
                    seen[new.__name__, bool(expected)] += 1
        self.assertTrue(all(seen[k] for k in [(n, b) for n in ('covering', 'preceding') for b in (True, False)]), seen)


def owned_program(rng):
    """A linked image whose file records own local runs, with globals inside, between and across them."""
    image = linked()
    table = image.symtab[0].table
    symbols, records = [], []
    for n in range(rng.randrange(0, 40)):
        kind = rng.choice((1, 2, 2, 2, 4, 4, 0, 6))
        if kind == 4:
            symbols.append(Symbol(f'u{n}.cpp', 0, 0, 0, 4, 0xfff1, table, n, scope=(table, n)))
            records.append((table, n))
            continue
        scope = rng.choice(records+[None]) if records else None
        section = rng.choice((1, 1, 1, 2, 3, 4, 0, 0xfff2))
        base = (0, 0x1000, 0x4000, 0x5000, 0x6000)[section] if section < 5 else 0
        symbols.append(Symbol(rng.choice(('', 'a', 'b', 'c', 'd', 'e')), base+rng.randrange(0, 0x40),
                              rng.choice((0, 1, 4, 8, 0x10, 0x30)), rng.choice((0, 0, 1, 1, 2)), kind,
                              section, table, n, scope=scope))
    image.symtab = symbols
    return image


class OwnershipSpans(unittest.TestCase):
    def test_holders_equal_the_scan(self):
        rng = random.Random(5150)
        for case in range(3000):
            spans = []
            for key in range(rng.randrange(0, 10)):
                lo = rng.randrange(0, 40)
                spans.append((lo, lo+rng.choice((0, 1, 4, 10, 30)), (1, key)))
            spans.sort()
            holders = ownership._Holders(spans)
            for _ in range(8):
                start = rng.randrange(-2, 72)
                end = start+rng.choice((0, 1, 3, 8, 20))
                owners = [key for lo, hi, key in spans if lo <= start and end <= hi]
                self.assertEqual(holders.owners(start, end), owners if len(owners) < 2 else None,
                                 (case, spans, start, end))

    def test_ownership_equals_the_scan(self):
        rng = random.Random(8086)
        gaps = 0
        for case in range(2000):
            program = owned_program(rng)
            try:
                expected = ScanOwnership(program, linker_made=set())
            except Unusable as error:
                with self.assertRaisesRegex(Unusable, '^'+str(error)+'$'):
                    ownership.Ownership(program, linker_made=set())
                continue
            found = ownership.Ownership(program, linker_made=set())
            for name in ('digest', 'units', 'certain', 'gaps', 'unplaced', 'weak', '_tail'):
                a, b = getattr(found, name), getattr(expected, name)
                # Dictionaries in insertion order, gaps and entries in list order.
                self.assertEqual(list(a.items()) if isinstance(a, dict) else a,
                                 list(b.items()) if isinstance(b, dict) else b, (case, name))
            gaps += len(expected.gaps)
        self.assertGreater(gaps, 500)

    def test_public_equals_the_scan(self):
        rng = random.Random(1010)
        alphabet = 'ab /:C\\;|\t\n\x00\x7f\x85\xa0\u2028\u0378\U0001f600\U000e0001'
        for case in range(3000):
            text = ''.join(rng.choice(alphabet) for _ in range(rng.randrange(0, 12)))
            value = rng.choice((text, [text, 1], dict(name=text, other=[text]), 7))
            self.assertEqual(ownership.public(value), scan_public(value), (case, value))


class Runs(unittest.TestCase):
    def test_crossing_equals_the_scan(self):
        rng = random.Random(77)
        for case in range(3000):
            runs = []
            for _ in range(rng.randrange(0, 12)):
                a = rng.randrange(0, 64)
                runs.append((a, a+rng.choice((0, 0, 1, 2, 5, 20))))
            table = unit._Runs(runs)
            for _ in range(6):
                lo = rng.randrange(-2, 70)
                hi = lo+rng.choice((0, 1, 2, 3, 8, 30))
                self.assertEqual(table.cross(lo, hi), scan_crossing(runs, lo, hi), (case, runs, lo, hi))


# --- units ---------------------------------------------------------------------------------------------

def mergeable_pair(rng, *, unreadable=False):
    """A program and an object whose functions refer to entries of mergeable strings and constants."""
    p, o = Writer(2), Writer(1)
    count = rng.randrange(1, 6)
    code = b''.join(b'\xa1'+u32(0)+b'\xc3' for _ in range(count))
    strings = b''.join(rng.choice((b'a', b'bc', b'', b'def'))+b'\0' for _ in range(rng.randrange(1, 6)))
    constants = b''.join(u32(rng.randrange(4)) for _ in range(rng.randrange(1, 5)))
    pt = p.section('.text', code+bytes(16), flags=6, address=0x1000)
    p.section('.rodata', strings+bytes(4-len(strings) % 4)+constants, address=0x6000, align=4)
    ot = o.section('.text', code, flags=6)
    os_ = o.section('.rodata.str1.1', strings, flags=2 | 16 | 32, entry=1)
    oc = o.section('.rodata.cst4', constants, flags=2 | 16, entry=4, align=4)
    p.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
    o.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
    for n in range(count):
        p.symbol(f'f{n}', 0x1000+6*n, 6, binding=0, section=pt)
        o.symbol(f'f{n}', 6*n, 6, binding=0, section=ot)
    p.symbol('other.cpp', kind=4, binding=0, section=0xfff1)
    p.symbol('tail', 0x1000+len(code), 16, binding=0, section=pt)
    s_sym = o.symbol('', kind=3, binding=0, section=os_)
    c_sym = o.symbol('', kind=3, binding=0, section=oc)
    fields, text = [], bytearray(code)
    program = bytearray(code+bytes(16))
    base = 0x6000+len(strings)+(4-len(strings) % 4)
    for n in range(count):
        if rng.random() < 0.2:
            continue
        constant = rng.random() < 0.5
        offset = rng.randrange(len(constants) if constant else len(strings))
        text[6*n+1:6*n+5] = u32(offset)
        fields.append((6*n+1, c_sym if constant else s_sym, 1))
        target = (base if constant else 0x6000)+offset+rng.choice((0, 0, 0, 1))
        program[6*n+1:6*n+5] = u32(target)
    o.sections[ot]['data'] = bytes(text)
    p.sections[pt]['data'] = bytes(program)
    o.relocation(ot, fields)
    if unreadable:
        ob = o.section('.bss', kind=8, size=8, flags=3, align=4)
        pb = p.section('.bss', kind=8, size=8, flags=3, address=0x7000, align=4)
        o.symbol('holder', 0, 8, binding=0, kind=1, section=ob)
        p.symbols.insert(2, ('holder', 0x7000, 8, 0, 1, pb))
        o.relocation(ob, [(0, s_sym, 1)])
    return ELF(p.build()), ELF(o.build())


def report(program, obj, method, steps=None):
    """The report, or the exception; steps collects the functions on the way to an exception."""
    with patch.object(unit.Unit, 'mergeable', method):
        try:
            return json.dumps(compare_unit(program, obj, file_record=1), sort_keys=True)
        except Unusable as error:
            frame = error.__traceback__
            while frame is not None and steps is not None:
                steps.add(frame.tb_frame.f_code.co_name)
                frame = frame.tb_next
            return 'Unusable: '+str(error)


class Mergeable(unittest.TestCase):
    def test_reports_equal_the_scan(self):
        rng = random.Random(1225)
        states = defaultdict(int)
        for case in range(2000):
            program, obj = mergeable_pair(rng)
            expected = report(program, obj, scan_mergeable)
            self.assertEqual(report(program, obj, unit.Unit.mergeable), expected, case)
            for row in json.loads(expected)[0]['checks'] if not expected.startswith('Unusable') else ():
                if row['check'] == 'rodata':
                    states[row['state']] += 1
        self.assertTrue(states['exact'] and states['different'] and states['unverified'], states)

    def test_unreadable_place_and_work_bound_end_the_unit_as_before(self):
        rng = random.Random(9)
        seen, steps = set(), set()
        for case in range(120):
            program, obj = mergeable_pair(rng, unreadable=case % 2 == 0)
            for bound in range(0, 18):
                with patch('match.unit.MAX_FIELDS', bound):
                    expected = report(program, obj, scan_mergeable)
                    found = set()
                    self.assertEqual(report(program, obj, unit.Unit.mergeable, found), expected, (case, bound))
                if expected.startswith('Unusable'):
                    seen.add(expected)
                    steps |= found
        self.assertIn('Unusable: ELF: range outside file-backed section', seen)
        self.assertIn('Unusable: unit data work bound exceeded', seen)
        # The bound ended some units while the entries were judged.
        self.assertIn('mergeable', steps)
        self.assertIn('charge', steps)


class Lifetime(unittest.TestCase):
    def test_tables_die_with_their_images(self):
        program, obj = mergeable_pair(random.Random(3))
        judge, result, _ = run_unit(program, obj, 1)
        contributions.gap_symbol(program, 1, 0x1000, 0x1004)
        self.assertTrue(program.__dict__.get('_tables') and obj.__dict__.get('_tables')
                        and obj.__dict__.get('_relocation_tables'))
        # Every table holds symbols or relocations of its image: a table kept anywhere else would keep them.
        symbols = [weakref.ref(s) for image in (program, obj) for s in image.symbols]
        symbols += [weakref.ref(r) for rels in obj.relocations.values() for r in rels]
        images = [weakref.ref(program), weakref.ref(obj)]
        del judge, result, program, obj
        gc.collect()
        self.assertEqual([r() for r in images], [None, None])
        self.assertEqual(sum(r() is not None for r in symbols), 0)


if __name__ == '__main__':
    unittest.main()
