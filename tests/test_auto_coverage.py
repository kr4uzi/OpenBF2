"""Unplaced literal observations use the actual unit judge and invented ELF inputs."""
from copy import deepcopy
import unittest

from match import ELF
from match.unit import run_unit
from match_fixtures import Writer, u32
from recon.auto_coverage import foreign_literals


def fixture(fault=''):
    p, o = Writer(2), Writer(1)
    p.section('.text', b'\xc3'*96, flags=6, address=0x1000)
    p.symbol('consumer.cpp', kind=4, binding=0, section=0xfff1)
    p.symbol('consumer', 0x1000, 1, binding=0)
    if fault != 'own':
        p.symbol('keeper.cpp', kind=4, binding=0, section=0xfff1)
    p.symbol('left', 0x1020, 1, binding=0)
    if fault != 'ambiguous':
        p.symbol('right', 0x1040, 1, binding=0)
    kept = p.symbol('copy', 0x1030, 1 if fault != 'same size' else 6, binding=2)
    if fault == 'alias':
        p.symbol('other', 0x1030, 1, binding=2)
    o.symbol('consumer.cpp', kind=4, binding=0, section=0xfff1)
    o.section('.text', b'\xc3', flags=6)
    o.symbol('consumer', 0, 1, binding=0)
    literal = o.section('.rodata.str1.1', b'sample\0', flags=50, entry=1)
    anchor = o.symbol('', kind=3, binding=0, section=literal)
    code = b'\xb8'+u32(1 if fault == 'interior' else 0)+b'\xc3'
    source = o.section('.text' if fault == 'non-linkonce' else '.gnu.linkonce.t.copy', code, flags=6)
    o.symbol('copy', 0, len(code), binding=2, section=source)
    o.relocation(source, [(1, anchor, 2 if fault == 'relative' else 1)])
    if fault == 'unpaired reference':
        extra = o.section('.rodata', u32(0), flags=2)
        o.relocation(extra, [(0, anchor, 1)])
    if fault == 'named literal':
        o.symbol('named', 0, 7, section=literal, kind=1)
    judge, report, code = run_unit(ELF(p.build()), ELF(o.build()), 1)
    return judge, report, code, kept


class AutoCoverage(unittest.TestCase):
    def test_only_a_diagnostic(self):
        judge, report, code, kept = fixture()
        self.assertEqual(code, 1)
        saved = deepcopy(report)
        self.assertEqual(foreign_literals(judge, report), [
            dict(section=2, offset=0, size=7, contributor='6:4', symbol='3:'+str(kept),
                 owner='3:3', candidate_size=6, linked_size=1, relocations=[1])])
        self.assertEqual(report, saved)
        self.assertEqual(report['state'], 'incomplete')

    def test_uncertain_ownership_unsupported_uses_and_aliases(self):
        for fault in ('ambiguous', 'alias', 'own', 'non-linkonce', 'relative', 'interior',
                      'unpaired reference', 'same size', 'named literal'):
            with self.subTest(fault=fault):
                judge, report, _, _ = fixture(fault)
                self.assertEqual(foreign_literals(judge, report), [])

    def test_unrelated_or_changed_report(self):
        judge, report, _, _ = fixture()
        for key in ('program_sha256', 'object_sha256', 'contributions', 'checks', 'header_copies', 'unit'):
            with self.subTest(key=key):
                self.assertEqual(foreign_literals(judge, dict(report, **{key: None})), [])
