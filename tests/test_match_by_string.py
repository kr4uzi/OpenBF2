"""The numbered objects __PRETTY_FUNCTION__.<n>, which the judge identifies by the bytes of their strings, and the
mark which a function keeps in the ledger of the corpus when it is exact only by them."""
import csv
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from match import ELF, plain
from match.function import Judge
from match.unit import run_unit
from match_fixtures import Writer, u32
from recon import bulk

RECORD = 1
NAME = '__PRETTY_FUNCTION__'


def fixture(ours=b'first\0', *, number=7, size=None, addend=0, direct=False, flags=2, relocated=False, name=NAME,
            theirs=(b'first\0', b'other\0'), operand=0, scopes=('a.c', 'a.c')):
    """(program, object) of a function f of a.c, which reads the string at 0x2000+operand. The program's strings
    have the numbers 100 and up and follow each other from 0x2000, each in the file of scopes."""
    p, o = Writer(2), Writer(1)
    pt = p.section('.text', b'\xb8'+u32(0x2000+operand)+b'\xc3', flags=6, address=0x1000)
    pd = p.section('.rodata', b''.join(theirs), flags=flags, address=0x2000)
    ot = o.section('.text', b'\xb8'+u32(addend)+b'\xc3', flags=6)
    od = o.section('.rodata', ours, flags=flags)
    for file in ('a.c', 'b.c'):
        p.symbol(file, kind=4, binding=0, section=0xfff1)
        for n, (text, scope) in enumerate(zip(theirs, scopes)):
            if scope == file:
                p.symbol(f'{name}.{100+n}', 0x2000+sum(map(len, theirs[:n])), len(text), binding=0, kind=1, section=pd)
        if file == 'a.c':
            p.symbol('f', 0x1000, 6, section=pt)
    o.symbol('a.c', kind=4, binding=0, section=0xfff1)
    anchor = o.symbol('', kind=3, binding=0, section=od)
    string = o.symbol(f'{name}.{number}', 0, len(ours) if size is None else size, binding=0, kind=1, section=od)
    o.symbol('f', 0, 6, section=ot)
    o.relocation(ot, [(1, string if direct else anchor, 1)])
    if relocated:
        o.relocation(od, [(0, anchor, 1)])
    return ELF(p.build()), ELF(o.build())


def compare(*args, **options):
    return Judge(*fixture(*args, **options), RECORD).compare('f')


def record(**changes):
    return dict(dict(name=NAME+'.7', original=NAME+'.100', address=0x2000, size=6, string='first'), **changes)


class Function(unittest.TestCase):
    def both(self, state, *args, **options):
        """The state through the section and through the symbol itself; neither may list a refused string."""
        for direct in (False, True):
            with self.subTest(direct=direct, args=args, **options):
                row = compare(*args, direct=direct, **options)
                self.assertEqual(row['state'], state, row)
                self.assertNotIn('by_string', row)

    def test_equal_bytes_are_accepted_under_another_number_and_listed(self):
        for direct in (False, True):
            with self.subTest(direct=direct):
                row = compare(direct=direct)
                self.assertEqual((row['state'], row['percentage'], row['by_string']), ('exact', 100.0, [record()]))

    def test_an_equal_number_is_accepted_without_a_mark(self):
        self.both('exact', number=100)

    def test_an_equal_number_does_not_replace_the_string(self):
        self.both('different', b'other\0', number=100)
        row = compare(b'other\0', number=100, operand=6)
        self.assertEqual((row['state'], row['by_string']), ('exact', [record(
            name=NAME+'.100', original=NAME+'.101', address=0x2006, string='other')]))

    def test_a_changed_byte_is_refused(self):
        self.both('different', b'firsu\0')
        self.both('different', theirs=(b'First\0', b'other\0'))

    def test_the_string_of_another_function_is_refused(self):
        self.both('different', operand=6)

    def test_another_length_is_refused(self):
        for text in (b'firs\0', b'first1\0', b'\0'):
            self.both('different', text)
        # The symbol's own size counts, with the NUL as its last byte.
        self.both('different', size=5)
        self.both('different', b'first\0\0')

    def test_an_operand_off_by_one_is_refused(self):
        self.both('different', operand=1)
        self.both('different', addend=1)
        self.assertEqual(compare(addend=1, operand=1)['state'], 'exact')

    def test_two_equal_strings_in_the_file_are_unverified(self):
        self.both('unverified', theirs=(b'first\0', b'first\0'))
        self.both('unverified', number=100, theirs=(b'first\0', b'first\0'))

    def test_an_equal_string_of_another_file_is_no_match(self):
        self.both('different', scopes=('b.c', 'a.c'))
        row = compare(theirs=(b'first\0', b'first\0'), scopes=('a.c', 'b.c'))
        self.assertEqual((row['state'], row['by_string']), ('exact', [record()]))

    def test_writable_or_relocated_strings_are_refused(self):
        self.both('different', flags=3)
        self.both('different', relocated=True)

    def test_other_numbered_names_keep_the_rule_of_the_exact_name(self):
        for name in ('value', '__FUNCTION__', '_ZZ1fvE19'+NAME, NAME+'.1'):
            self.both('different', name=name)
            self.both('exact', name=name, number=100)


class UnitReport(unittest.TestCase):
    def rows(self, *args, **options):
        program, candidate = fixture(*args, **options)
        _, report, _ = run_unit(program, candidate, RECORD)
        plain._plain(report, set())
        self.assertEqual(json.loads(json.dumps(report)), report)
        rows = [r for r in report['checks'] if r['name'].startswith(NAME)]
        function, = [r['function'] for r in report['checks'] if r['name'] == 'f' and 'function' in r]
        return {r['name']: r for r in rows}, function

    def test_the_unit_pairs_strings_by_their_bytes(self):
        rows, function = self.rows(theirs=(b'first\0',), scopes=('a.c',))
        self.assertEqual({n: (r['state'], r['by_string']) for n, r in rows.items()}, {NAME+'.7': ('exact', [record()])})
        self.assertEqual((function['state'], function['by_string']), ('exact', [record()]))

    def test_the_unit_does_not_pair_other_strings(self):
        rows, function = self.rows(b'firsu\0', theirs=(b'first\0',), scopes=('a.c',))
        self.assertEqual({n: r['state'] for n, r in rows.items()}, {NAME+'.7': 'extra', NAME+'.100': 'missing'})
        self.assertEqual(function['state'], 'different')

    def test_the_unit_leaves_a_string_with_two_equals_unverified(self):
        rows, function = self.rows(theirs=(b'first\0', b'first\0'))
        self.assertEqual(rows[NAME+'.7']['state'], 'unverified')
        self.assertEqual(function['state'], 'unverified')
        self.assertNotIn('by_string', function)


class Ledger(unittest.TestCase):
    def publish(self, **options):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        program, candidate = fixture(**options)
        (root/'program').write_bytes(program.data)
        (root/'unit.o').write_bytes(candidate.data)
        (root/bulk.RESULTS).mkdir(parents=True)
        corpus = SimpleNamespace(config=SimpleNamespace(root=root, original=lambda name: root/'program'),
                                 profile={}, stale={})
        units = {'reference:33:1': dict(origin='reference', record='33:1', name='src/a.c')}
        builds = {'reference:33:1': dict(status='ok', folder=root, object_sha256='hash')}
        row = Judge(program, candidate, RECORD).compare('f')
        summary = bulk.publish(corpus, units, builds, {'reference:33:1': [['f', 0x1000, 6, row['state'],
                                                                           row['percentage']]]})
        with (root/bulk.RESULTS/'functions.csv').open(newline='') as stream:
            rows = list(csv.DictReader(stream))
        return [(r['name'], r['by_string']) for r in rows], (
            summary['functions_exact'], summary['functions_exact_by_string'], summary['code_bytes_exact_by_string'])

    def test_the_ledger_marks_a_function_which_only_its_string_proves(self):
        self.assertEqual(self.publish(), ([('f', 'first')], (1, 1, 6)))

    def test_a_function_which_its_names_prove_has_no_mark(self):
        self.assertEqual(self.publish(number=100), ([('f', '')], (1, 0, 0)))


if __name__ == '__main__':
    unittest.main()
