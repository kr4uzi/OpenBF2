import csv
import io
import json
import unittest

from recon.symbols import lists
from match_fixtures import Writer


class LayoutTests(unittest.TestCase):
    def fixture(self, *, anchorless=False, multiple=False, reversed_data=False, overlap=False):
        w = Writer(2)
        text = w.section('.text', b'\0'*80, flags=6, address=0x1000)
        data = w.section('.data', b'\0'*32, address=0x2000)
        w.symbol('a.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('a0', 0x1000, 4, binding=0, section=text)
        w.symbol('a1', 0x100a if not overlap else 0x1022, 4, binding=0, section=text)
        w.symbol('a_data', 0x2010 if reversed_data else 0x2000, 4, binding=0, kind=1, section=data)
        if anchorless:
            w.symbol('empty.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('b.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('b0', 0x101e, 4, binding=0, section=text)
        w.symbol('b_data', 0x2000 if reversed_data else 0x2010, 4, binding=0, kind=1, section=data)
        w.symbol('inside', 0x1005, 2, section=text)
        w.symbol('weak_inside', 0x1008, 1, binding=2, section=text)
        w.symbol('weak_gap', 0x100e, 2, binding=2, section=text)
        if multiple:
            w.symbol('transition', 0x1012, 1, section=text)
            w.symbol('weak_again', 0x1013, 1, binding=2, section=text)
        w.symbol('right_global', 0x1020 if overlap else 0x1014, 2, section=text)
        syms, units, summary = lists(w.build())
        return ({r['name']: r for r in csv.DictReader(io.StringIO(syms.decode()))},
                {r['file']: r for r in csv.DictReader(io.StringIO(units.decode()))}, summary)

    def test_record_anchors_and_global_inside_private_extent(self):
        r, u, s = self.fixture()
        self.assertEqual(r['a0']['unit_basis'], 'record')
        self.assertEqual((r['inside']['unit'], r['inside']['unit_basis']), ('a.cpp', 'anchored'))
        self.assertEqual(r['b0']['unit'], 'b.cpp')
        self.assertEqual(s['unit_basis_totals']['record'], 3)
        self.assertEqual(u['a.cpp']['address_start'], '4096')
        self.assertEqual(u['a.cpp']['segments'], '1')
        self.assertEqual(s['layout']['segmented_records'], [])
        self.assertEqual(s['layout']['order_cross_checks'],
                         dict(code=dict(pairs=2, disagreements=0, overlaps=0),
                              data=dict(pairs=1, disagreements=0, overlaps=0)))

    def test_weak_stays_header_with_emission_unit(self):
        r, u, s = self.fixture()
        self.assertEqual((r['weak_inside']['unit'], r['weak_inside']['emitted_in']), ('', 'a.cpp'))
        self.assertEqual(r['weak_inside']['unit_basis'], 'anchored')
        self.assertEqual(int(u['a.cpp']['weak']), 2)
        self.assertEqual(s['layout']['header_copies'], 2)

    def test_unique_weak_to_nonweak_boundary(self):
        r, u, _ = self.fixture()
        self.assertEqual((r['weak_gap']['emitted_in'], r['weak_gap']['unit_basis']), ('a.cpp', 'bounded'))
        self.assertEqual((r['right_global']['unit'], r['right_global']['unit_basis']), ('b.cpp', 'bounded'))
        self.assertEqual(u['b.cpp']['bounded'], '1')
        self.assertEqual(u['a.cpp']['global'], '1')

    def test_anchorless_record_keeps_ambiguity_and_all_candidates(self):
        r, u, _ = self.fixture(anchorless=True)
        self.assertEqual(r['right_global']['unit_basis'], 'ambiguous')
        self.assertEqual(r['right_global']['unit'], '')
        self.assertEqual([c['file'] for c in json.loads(r['right_global']['unit_candidates'])], ['a.cpp', 'empty.cpp', 'b.cpp'])
        self.assertGreater(int(u['empty.cpp']['ambiguous']), 0)
        self.assertEqual(u['empty.cpp']['segments'], '0')
        self.assertEqual((u['empty.cpp']['address_start'], u['empty.cpp']['address_end']), ('', ''))

    def test_multiple_boundaries_remain_ambiguous(self):
        r, _, _ = self.fixture(multiple=True)
        self.assertEqual(r['right_global']['unit_basis'], 'ambiguous')
        self.assertEqual(r['weak_gap']['emitted_in'], '')

    def test_data_order_cross_check_blocks_bounded_assignment(self):
        r, _, s = self.fixture(reversed_data=True)
        self.assertEqual(s['layout']['order_cross_checks']['data']['disagreements'], 1)
        self.assertEqual(r['right_global']['unit_basis'], 'ambiguous')

    def test_overlapping_private_ranges_never_establish_unique_owner(self):
        r, _, s = self.fixture(overlap=True)
        self.assertEqual(s['layout']['order_cross_checks']['code']['disagreements'], 1)
        # A global inside conflicting ranges has multiple possible owners.
        self.assertEqual(r['right_global']['unit_basis'], 'ambiguous')
        self.assertEqual([c['file'] for c in json.loads(r['right_global']['unit_candidates'])], ['a.cpp', 'b.cpp'])

    def test_interleaved_record_uses_neighbouring_anchors_and_reports_segments(self):
        w = Writer(2)
        text = w.section('.text', b'\0'*128, flags=6, address=0x1000)
        for file, addresses in [('a.cpp', (0x1010, 0x1018, 0x1060, 0x1068)),
                                ('b.cpp', (0x1030, 0x1038)), ('c.cpp', (0x1048, 0x1050))]:
            w.symbol(file, kind=4, binding=0, section=0xfff1)
            for n, address in enumerate(addresses):
                w.symbol(file+str(n), address, 2, binding=0, section=text)
        for name, address, binding in [('leading', 0x1000, 1), ('a_inside', 0x1014, 1),
                ('ab_weak', 0x1020, 2), ('ab_global', 0x1028, 1), ('b_inside', 0x1034, 1),
                ('bc_weak', 0x1040, 2), ('bc_global', 0x1044, 1), ('c_inside', 0x104c, 1),
                ('ca_weak', 0x1054, 2), ('ca_global', 0x1058, 1),
                ('a_later', 0x1064, 1), ('trailing', 0x1070, 1)]:
            w.symbol(name, address, 1, binding=binding, section=text)
        syms, units, summary = lists(w.build())
        r = {r['name']: r for r in csv.DictReader(io.StringIO(syms.decode()))}
        u = {r['file']: r for r in csv.DictReader(io.StringIO(units.decode()))}
        for name, file in [('a_inside', 'a.cpp'), ('a_later', 'a.cpp'),
                           ('b_inside', 'b.cpp'), ('c_inside', 'c.cpp')]:
            self.assertEqual((r[name]['unit'], r[name]['unit_basis']), (file, 'anchored'))
        for name, field, file in [('ab_weak', 'emitted_in', 'a.cpp'), ('ab_global', 'unit', 'b.cpp'),
                                  ('bc_weak', 'emitted_in', 'b.cpp'), ('bc_global', 'unit', 'c.cpp')]:
            self.assertEqual((r[name][field], r[name]['unit_basis']), (file, 'bounded'))
        for name in ('leading', 'trailing', 'ca_weak', 'ca_global'):
            self.assertEqual(r[name]['unit_basis'], 'ambiguous')
        self.assertEqual([c['file'] for c in json.loads(r['ca_global']['unit_candidates'])],
                         ['a.cpp', 'b.cpp', 'c.cpp'])
        self.assertEqual([u[f]['segments'] for f in ('a.cpp', 'b.cpp', 'c.cpp')], ['2', '1', '1'])
        self.assertEqual((u['a.cpp']['address_start'], u['a.cpp']['address_end']), ('', ''))
        self.assertEqual((u['b.cpp']['address_start'], u['b.cpp']['address_end']),
                         (str(0x1028), str(0x1041)))
        self.assertEqual(summary['layout']['segmented_records'],
                         [dict(table=int(u['a.cpp']['table']), index=int(u['a.cpp']['index']),
                               file='a.cpp', segments=2)])
        self.assertEqual(summary['layout']['order_cross_checks']['code'],
                         dict(pairs=7, disagreements=1, overlaps=0))


    def test_no_weak_transition_keeps_gap_ambiguous(self):
        from unittest.mock import patch
        from recon import symbols
        original = symbols.assign_layout
        def remove_weak(rows, units, data):
            for r in rows:
                if r['name'] == 'weak_gap': r['binding'] = 'global'
            return original(rows, units, data)
        with patch.object(symbols, 'assign_layout', side_effect=remove_weak):
            r, _, _ = self.fixture()
        self.assertEqual(r['right_global']['unit_basis'], 'ambiguous')

    def test_leading_trailing_and_nontext_functions_are_not_guessed(self):
        w = Writer(2)
        text = w.section('.text', b'\0'*100, flags=6, address=0x1000)
        init = w.section('.init', b'\xc3', flags=6, address=0x2000)
        w.symbol('first.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('a.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('anchor', 0x1010, 4, binding=0, section=text)
        w.symbol('last.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('leading', 0x1000, 2, section=text)
        w.symbol('tail_alias', 0x1012, 1, section=text)
        w.symbol('trailing', 0x1020, 2, section=text)
        w.symbol('init', 0x2000, 1, section=init)
        rows, _, _ = lists(w.build())
        r = {r['name']: r for r in csv.DictReader(io.StringIO(rows.decode()))}
        self.assertEqual([c['file'] for c in json.loads(r['leading']['unit_candidates'])], ['first.cpp', 'a.cpp'])
        self.assertEqual([c['file'] for c in json.loads(r['trailing']['unit_candidates'])], ['a.cpp', 'last.cpp'])
        self.assertEqual(r['tail_alias']['unit_basis'], 'ambiguous')
        self.assertEqual(r['init']['unit_basis'], '')

    def test_ambiguous_candidate_output_is_bounded(self):
        from unittest.mock import patch
        from recon import symbols
        from recon.config import ReconError
        # A low budget reaches the new candidate-list guard, independently of parsing.
        rows = [dict(address=1, size=1, section='.text', unit_index='', unit_basis='', unit_table='',
                     binding='global', symbol_table=1, emitted_index='', unit_candidates='', emitted_in='')]
        units = [dict(table=1, index=n, file='a'*100) for n in range(5)]
        with patch.object(symbols, 'MAX_EMITTED_NAME_BYTES', 10), self.assertRaisesRegex(ReconError, 'layout candidate'):
            symbols.assign_layout(rows, units, {})


    def test_weak_and_nonweak_alias_tie_cannot_define_boundary(self):
        from unittest.mock import patch
        from recon import symbols
        original = symbols.assign_layout
        def tied(rows, units, data):
            for r in rows:
                if r['name'] == 'right_global': r['address'] = 0x100e
            return original(sorted(rows, key=lambda r: (r['address'], r['name'])), units, data)
        with patch.object(symbols, 'assign_layout', side_effect=tied):
            r, _, summary = self.fixture()
        self.assertEqual(r['right_global']['unit_basis'], 'ambiguous')
        self.assertEqual(set(summary['unit_basis_totals']), {'record', 'anchored', 'bounded', 'ambiguous', 'empty'})

    def test_equal_address_anchors_with_different_owners_remain_ambiguous(self):
        from unittest.mock import patch
        from recon import symbols
        original = symbols.assign_layout
        def tied(rows, units, data):
            for r in rows:
                if r['name'] == 'b0': r['address'] = 0x100a
            return original(sorted(rows, key=lambda r: (r['address'], r['name'])), units, data)
        with patch.object(symbols, 'assign_layout', side_effect=tied):
            r, _, summary = self.fixture()
        self.assertEqual(r['inside']['unit_basis'], 'ambiguous')
        self.assertEqual([c['file'] for c in json.loads(r['inside']['unit_candidates'])], ['a.cpp', 'b.cpp'])
        self.assertEqual(summary['layout']['order_cross_checks']['code']['overlaps'], 1)
