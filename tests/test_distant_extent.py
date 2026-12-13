"""A reversed final file anchor cannot establish ownership of the intervening globals."""
import unittest

from match import ELF
from match.ownership import check_boundaries
from match.unit import compare_unit, compare_other
from match_fixtures import Writer


def fixture(*, owner='middle', fault='', zero=False, claim=False, weak=False, data=False):
    p, o = Writer(2), Writer(1)
    p.section('.text', b'\xc3'*64, flags=7 if fault == 'output flags' else 6, address=0x1000)
    if data:
        p.section('.data', bytes(64), flags=3, address=0x2000)
    records = {}
    # The first file record has the final address. The last two anchors
    # therefore cannot bound a normal claimable ownership gap.
    for name, offset in [('end', 48), ('middle', 0), ('empty', None), ('separator', 16)]:
        records[name] = p.symbol(name+'.cpp', binding=0, kind=4, section=0xfff1)
        if offset is None:
            continue
        size = 0 if name == 'separator' and fault in ('zero separator', 'two markers') else 1
        if name == 'middle' and fault == 'overlap':
            size = 17
        p.symbol(name, 0x1000+offset, size, binding=0)
        if name == 'separator' and fault == 'two markers':
            p.symbol('marker', 0x1012, 0, binding=0)
        if data:
            p.symbol(name+'_data', 0x2000+offset, 1, kind=1, binding=0, section=2)
        if name == 'middle' and fault == 'segmented':
            p.symbol('later', 0x1018, 1, binding=0)
    if fault == 'interior reversal':
        p.symbol('another.cpp', binding=0, kind=4, section=0xfff1)
        p.symbol('later', 0x1038, 1, binding=0)
    tail = p.symbol('orphan', 0x1020, 0 if zero else 1)
    if data:
        p.symbol('data_orphan', 0x2020, 1, kind=1, section=2)
    o.symbol(owner+'.cpp', binding=0, kind=4, section=0xfff1)
    if owner != 'empty':
        flags = 7 if fault == 'input flags' else 6
        o.section('.text', b'\x90' if fault == 'different' else b'\xc3', flags=flags)
        o.symbol(owner, 0, 1, binding=0)
    if claim:
        index = o.section('.text.late', b'\xc3', flags=6)
        o.symbol('orphan', 0, 1, section=index)
    if fault == 'duplicate':
        o.section('.text', b'', flags=6)
    if fault == 'ambiguous output':
        p.section('.shadow', b'\xc3', flags=6, address=0x1000)
    if fault == 'split':
        p.symbol('fragment', 0x1008, 1)
        section = o.section('.text.fragment', b'\xc3', flags=6)
        o.symbol('fragment', 0, 1, section=section)
    if fault == 'named alias':
        o.symbol('orphan', 0, 0, kind=0, section=1)
    if weak:
        p.symbol('inline_fn', 0x1020 if fault == 'weak alias' else 0x1008, 1, binding=2)
        section = o.section('.gnu.linkonce.t.inline_fn', b'\xc3', flags=6)
        o.symbol('inline_fn', 0, 1, section=section, binding=2)
    return ELF(p.build()), ELF(o.build()), records[owner], tail


def extent(report, name='orphan'):
    row, = [r for r in report['checks'] if r['check'] == 'extent' and r['name'] == name]
    return row


class DistantExtentTests(unittest.TestCase):
    def test_conditional_unit_never_settles_the_global(self):
        for zero, weak in ((False, False), (True, False), (False, True)):
            with self.subTest(zero=zero, weak=weak):
                p, o, record, tail = fixture(zero=zero, weak=weak)
                report, code = compare_unit(p, o, file_record=record)
                self.assertEqual((code, report['state']), (0, 'complete'))
                self.assertEqual(extent(report)['state'], 'boundary')
                self.assertEqual(extent(report)['symbol']['index'], tail)
                self.assertFalse(any(e['index'] == tail for c in report['claims'] for e in c['claimed']))
                whole, code = check_boundaries(p, [report], objects={record: o}, all_units=True)
                self.assertEqual((code, whole['state']), (1, 'open'))
                rows = [r for r in whole['coverage'] if r.get('symbol', {}).get('index') == tail]
                self.assertEqual([r['state'] for r in rows], ['open'])

    def test_endpoints_anchorless_and_other_objects_stay_unverified(self):
        for owner in ('separator', 'end', 'empty'):
            with self.subTest(owner=owner):
                p, o, record, _ = fixture(owner=owner)
                report, code = compare_unit(p, o, file_record=record)
                self.assertEqual((code, extent(report)['state']), (1, 'unverified'))
        p, o, record, _ = fixture()
        report, code = compare_other(p, o, file_record=record)
        self.assertEqual((code, extent(report)['state']), (1, 'unverified'))

    def test_inexact_or_ambiguous_placement_cannot_exclude_a_global(self):
        for fault in ('different', 'duplicate', 'segmented', 'overlap', 'interior reversal',
                      'input flags', 'output flags', 'zero separator', 'weak alias',
                      'two markers', 'ambiguous output', 'split', 'named alias'):
            with self.subTest(fault=fault):
                p, o, record, _ = fixture(fault=fault, weak=fault == 'weak alias')
                report, code = compare_unit(p, o, file_record=record)
                self.assertEqual((code, extent(report)['state']), (1, 'unverified'))

    def test_candidate_definition_and_data_are_never_excused(self):
        p, o, record, _ = fixture(claim=True)
        report, code = compare_unit(p, o, file_record=record)
        self.assertEqual((code, extent(report)['state']), (1, 'unverified'))
        self.assertTrue(any(r['check'] == 'functions' and r['state'] == 'different'
                            and r['name'] == 'orphan' for r in report['checks']))
        p, o, record, _ = fixture(data=True)
        report, code = compare_unit(p, o, file_record=record)
        self.assertEqual((code, extent(report, 'data_orphan')['state']), (1, 'unverified'))
