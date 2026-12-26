"""References which the function judge establishes by name: judged again in one judge, carried as plain data and
counted in the rows of the corpus."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from match import ELF, plain
from match.function import Judge
from match.measurement import Measurement
from match.unit import UnitJudge, run_unit
from match_fixtures import Writer, u32
from recon import bulk_rows

RECORD = 1


def fixture():
    """A program of the files a.cpp and b.cpp, and the object of a.cpp, as (program, object). The object leaves game,
    an object of b.cpp's .bss, undefined and refers to it from every kind of row: g reads it, the local table and
    the kept weak object kept hold its address, and k reads an entry of a mergeable section which holds it; f and h
    read table and kept. The second word of kept differs, and the layout leaves its owner undecided, so that it has
    two rows."""
    p, o = Writer(2), Writer(1)
    for w in (p, o):
        w.symbol('a.cpp', kind=4, binding=0, section=0xfff1)
    code = b''.join(b'\xa1'+u32(address)+b'\xc3' for address in (0x5000, 0x4000, 0x2000, 0x3000))
    p.section('.text', code, flags=6, address=0x1000)
    o.section('.text', b''.join(b'\xa1'+u32(0)+b'\xc3' for _ in range(4)), flags=6)
    pw = p.section('.weak', u32(0x4000)+u32(7), flags=3, address=0x2000, align=4)
    ow = o.section('.weak', u32(0)+u32(9), flags=3, align=4)
    p.section('.rodata.cst4', u32(0x4000), flags=0x12, address=0x3000, align=4, entry=4)
    om = o.section('.rodata.cst4', u32(0), flags=0x12, align=4, entry=4)
    pb = p.section('.bss', kind=8, size=8, flags=3, address=0x4000, align=4)
    pd = p.section('.data', u32(0x4000), flags=3, address=0x5000, align=4)
    od = o.section('.data', u32(0), flags=3, align=4)
    p.symbol('table', 0x5000, 4, binding=0, kind=1, section=pd)
    table = o.symbol('table', 0, 4, binding=0, kind=1, section=od)
    entry = o.symbol('', kind=3, binding=0, section=om)
    p.symbol('b.cpp', kind=4, binding=0, section=0xfff1)
    for n, name in enumerate('fghk'):
        p.symbol(name, 0x1000+6*n, 6, section=1)
        o.symbol(name, 6*n, 6, section=1)
    p.symbol('kept', 0x2000, 8, binding=2, kind=1, section=pw)
    kept = o.symbol('kept', 0, 8, binding=2, kind=1, section=ow)
    p.symbol('game', 0x4000, 8, kind=1, section=pb)
    game = o.symbol('game', kind=0, section=0)
    o.relocation(1, [(1, table, 1), (7, game, 1), (13, kept, 1), (19, entry, 1)])
    for section in (ow, om, od):
        o.relocation(section, [(0, game, 1)])
    return ELF(p.build()), ELF(o.build())


def record(place):
    return dict(name='game', kind='R_386_32', place=place, address=0x4000, addend=0, size=8, section='.bss')


def named(report):
    """(part, check, name, state) of the rows of a unit report which list references established by name."""
    rows = []
    for part in ('checks', 'header_copies'):
        for row in report[part]:
            if 'by_name' in row:
                rows.append((part, row['check'], row['name'], row['state']))
            if 'by_name' in (row.get('function') or {}):
                rows.append((part, 'function', row['name'], row['function']['state']))
    return sorted(rows)


class Again(unittest.TestCase):
    def test_a_reference_judged_again_in_one_judge_keeps_its_state_and_record(self):
        program, candidate = fixture()
        for judge in (Judge(program, candidate, RECORD), UnitJudge(program, candidate, RECORD)):
            with self.subTest(judge=type(judge).__name__):
                first = judge.compare('g')
                entry = judge.compare('k')
                again = judge.compare('g')
                for result, place, ranges in ((first, 0x1007, []), (entry, 0x3000, ['.rodata.cst4']),
                                              (again, 0x1007, [])):
                    self.assertEqual((result['state'], result['data'], [r['section'] for r in result['data_ranges']]),
                                     ('exact', 'verified', ranges))
                    self.assertEqual(result['by_name'], [record(place)])
                self.assertEqual(again, first)
                self.assertIsNot(again['by_name'], first['by_name'])
                self.assertIsNot(again['by_name'][0], first['by_name'][0])


class Plain(unittest.TestCase):
    def test_a_report_with_references_established_by_name_travels_as_plain_data(self):
        program, candidate = fixture()
        _, report, _ = run_unit(program, candidate, RECORD)
        self.assertEqual(named(report), [
            ('checks', 'data', '.data', 'exact'), ('checks', 'data', '.weak', 'different'),
            ('checks', 'data', 'kept', 'unverified'), ('checks', 'data', 'table', 'exact'),
            ('checks', 'function', 'g', 'exact'), ('checks', 'function', 'k', 'exact'),
            ('checks', 'rodata', '.rodata.cst4+0x0', 'exact'), ('header_copies', 'data', 'kept', 'different')])
        kept = [row for part in ('checks', 'header_copies') for row in report[part] if row['name'] == 'kept']
        self.assertIn('undecided ownership', kept[0]['reason'])
        self.assertEqual([row['by_name'] for row in kept], [[record(0x2000)]]*2)
        plain._plain(report, set())
        value = json.loads(json.dumps(plain.source(Measurement(ELF(program.data)), ELF(candidate.data), RECORD,
                                                   set(), None)))
        plain.check(program, value, hashlib.sha256(candidate.data).hexdigest(), witness=True)
        self.assertEqual(value['report'], report)
        client = Measurement(program)
        plain.bind_source(client, candidate, RECORD, set(), None, value)
        self.assertEqual(client.source(candidate, RECORD, set(), None)[0], report)


class Corpus(unittest.TestCase):
    def test_a_function_which_the_name_establishes_is_exact_in_its_corpus_row_without_the_unit_judge(self):
        program, candidate = fixture()
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        (root/'program').write_bytes(program.data)
        (root/'unit.o').write_bytes(candidate.data)
        self.enterContext(patch.multiple(bulk_rows, _original=None, _names=None, _measurement=None))
        bulk_rows.load(root/'program')
        with patch('match.unit.run_unit', side_effect=AssertionError('unit judge')):
            rows = bulk_rows.rows(root/'unit.o', RECORD)
        self.assertEqual(rows, [[name, 0x1000+6*n, 6, 'exact', 100.0] for n, name in enumerate('fghk')])
        # Without the name the unit judge cannot establish another file's storage either.
        with patch.object(Judge, 'storage_by_name', return_value=None):
            rows = bulk_rows.rows(root/'unit.o', RECORD)
        self.assertEqual([row[3] for row in rows], ['exact', 'unverified', 'exact', 'unverified'])


if __name__ == '__main__':
    unittest.main()
