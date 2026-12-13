"""Joint evidence and cross-unit closure using only hand-made ELF images."""
import contextlib
import copy
import io
import hashlib
import json
from pathlib import Path
import tempfile
import unittest

from match import ELF, Unusable
from match.__main__ import main
from match.ownership import check_boundaries
from match.unit import compare_unit
from match_fixtures import Writer


def fixture(*, middle=False, data=False, claims=None, weak=False, changed=False):
    kind = 1 if data else 2
    flags = 3 if data else 6
    section = '.data' if data else '.text'
    p = Writer(2)
    ps = p.section(section, b'\xc3'*10, flags=flags, address=0x1000)
    records = {}
    files = ['a.cpp', 'middle.cpp', 'b.cpp'] if middle else ['a.cpp', 'b.cpp']
    for file in files:
        records[file] = p.symbol(file, kind=4, binding=0, section=0xfff1)
        for name, pos in ([('a_first', 1), ('a_last', 2)] if file == 'a.cpp' else
                          [('b_first', 7), ('b_last', 8)] if file == 'b.cpp' else []):
            p.symbol(name, 0x1000+pos, 1, binding=0, kind=kind, section=ps)
    globals_ = [('leading', 0), ('g0', 3), ('g1', 4), ('g2', 5), ('g3', 6), ('trailing', 9)]
    for name, pos in globals_:
        p.symbol(name, 0x1000+pos, 1, kind=kind, section=ps)
    if weak:
        ws = p.section('.weak', b'\xc3', flags=flags, address=0x2000)
        p.symbol('_ZTV1W' if data else 'weak_function', 0x2000, 1, binding=2, kind=kind, section=ws)
    p = ELF(p.build())
    claims = claims or ({'a.cpp': ['leading', 'g0'], 'middle.cpp': ['g1', 'g2'], 'b.cpp': ['g3', 'trailing']}
                        if middle else {'a.cpp': ['leading', 'g0', 'g1'], 'b.cpp': ['g2', 'g3', 'trailing']})
    reports = {}
    objects = {}
    for file in files:
        o = Writer(1)
        o.symbol(file, kind=4, binding=0, section=0xfff1)
        names = claims.get(file, [])
        syms = [s for s in p.symtab if s.kind == kind and (s.name in names or s.scope == p.file_record(records[file]).scope)]
        syms.sort(key=lambda s: s.value)
        os = o.section(section, b'\xc3'*len(syms), flags=flags)
        for n, s in enumerate(syms):
            o.symbol(s.name, n, 1, binding=s.binding, kind=kind, section=os)
        if weak:
            ws = o.section('.weak', b'\xcc' if changed else b'\xc3', flags=flags)
            o.symbol('_ZTV1W' if data else 'weak_function', 0, 1, binding=2, kind=kind, section=ws)
        objects[file] = ELF(o.build())
        reports[file], _ = compare_unit(p, objects[file], file_record=records[file])
    return p, reports, objects, records


class BoundariesTests(unittest.TestCase):
    def test_prefix_suffix_both_neighbours_and_edge_claims(self):
        for data in (False, True):
            with self.subTest(data=data):
                p, reports, objects, records = fixture(data=data)
                self.assertTrue(all(r['state'] == 'complete' for r in reports.values()), reports)
                self.assertTrue(all(r['counts']['boundary'] for r in reports.values()))
                self.assertTrue(all(r['condition'] for r in reports.values()))
                r, code = check_boundaries(p, list(reports.values()), all_units=True, objects={records[f]: o for f, o in objects.items()})
                self.assertEqual((r['state'], code), ('closed', 0), r)
                self.assertEqual({c['side'] for r in reports.values() for c in r['claims']}, {'before', 'after'})

    def test_hole_or_wrong_end_is_different(self):
        for names in (['leading', 'g0', 'g2'], ['leading', 'g1']):
            for data in (False, True):
                p, reports, objects, records = fixture(data=data, claims={'a.cpp': names, 'b.cpp': ['g3', 'trailing']})
                a = reports['a.cpp']
                self.assertEqual(a['state'], 'incomplete')
                self.assertTrue(any(r['state'] == 'different' and 'misplaced' in r.get('reason', '') for r in a['checks']), a)
                self.assertEqual(check_boundaries(p, list(reports.values()))[1], 1)

    def test_defined_symbol_outside_adjoining_gap_is_misplaced(self):
        for data in (False, True):
            _, reports, _, _ = fixture(data=data, claims={'a.cpp': ['leading', 'trailing'], 'b.cpp': []})
            self.assertTrue(any(r['name'] == 'trailing' and r['state'] == 'different' for r in reports['a.cpp']['checks']))

    def test_unit_without_private_symbols_claims_one_interior_run(self):
        for data in (False, True):
            p, reports, objects, records = fixture(middle=True, data=data)
            self.assertTrue(all(r['state'] == 'complete' for r in reports.values()), reports)
            self.assertEqual(reports['middle.cpp']['claims'][0]['side'], 'inside')
            self.assertEqual(check_boundaries(p, list(reports.values()), all_units=True, objects={records[f]: o for f, o in objects.items()})[1], 0)
            p, reports, objects, records = fixture(middle=True, data=data, claims={
                'a.cpp': ['leading', 'g0'], 'middle.cpp': ['g1', 'g3'], 'b.cpp': ['trailing']})
            self.assertEqual(reports['middle.cpp']['state'], 'incomplete')

    def test_double_claim_and_unclaimed_entry_are_named(self):
        for data in (False, True):
            p, reports, objects, records = fixture(data=data, claims={
                'a.cpp': ['leading', 'g0', 'g1', 'g2'], 'b.cpp': ['g2', 'g3', 'trailing']})
            r, code = check_boundaries(p, list(reports.values()))
            self.assertEqual(code, 1)
            self.assertIn('g2', [n for g in r['gaps'] for n in g['overlapping']])
            p, reports, objects, records = fixture(data=data, claims={
                'a.cpp': ['leading', 'g0'], 'b.cpp': ['g2', 'g3', 'trailing']})
            self.assertTrue(all(r['state'] == 'complete' for r in reports.values()))
            r, code = check_boundaries(p, list(reports.values()))
            self.assertEqual(code, 1)
            self.assertIn('g1', [n for g in r['gaps'] for n in g['unclaimed']])

    def test_open_end_only_fails_with_all_units(self):
        p, reports, objects, records = fixture()
        r, code = check_boundaries(p, [reports['a.cpp']])
        self.assertEqual(code, 0)
        self.assertIn('open end', [g['state'] for g in r['gaps']])
        self.assertEqual(check_boundaries(p, [reports['a.cpp']], all_units=True, objects={records['a.cpp']: objects['a.cpp']})[1], 1)
        p, reports, objects, records = fixture(middle=True)
        r, code = check_boundaries(p, [reports['a.cpp'], reports['b.cpp']])
        self.assertEqual(code, 1, r)
        self.assertIn('g1', [name for g in r['gaps'] for name in g['unclaimed']])
        p, reports, objects, records = fixture(middle=True, claims={
            'a.cpp': ['leading', 'g0'], 'middle.cpp': ['g2'], 'b.cpp': ['g3', 'trailing']})
        # The absent right neighbour cannot excuse a hole between tested runs.
        r, code = check_boundaries(p, [reports['a.cpp'], reports['middle.cpp']])
        self.assertEqual(code, 1, r)

    def test_anchorless_runs_must_follow_unit_order(self):
        p, reports, objects, records = fixture(middle=True, claims={
            'a.cpp': ['leading'], 'middle.cpp': ['g0', 'g1'], 'b.cpp': ['g2', 'g3', 'trailing']})
        # Hand-edited reports can each describe a contiguous run and still
        # disagree with the link order. Refuse that partition as open.
        r = copy.deepcopy(reports['middle.cpp'])
        a = copy.deepcopy(reports['a.cpp'])
        # An invalid after-side run is retained and causes a failure.
        c = next(c for c in a['claims'] if c['side'] == 'after')
        c['claimed'] = c['left'][2:]; c['left'] = c['left'][:2]; c['valid'] = False
        self.assertEqual(check_boundaries(p, [a, r, reports['b.cpp']])[1], 1)

    def test_undecided_weak_content_is_always_compared(self):
        for data in (False, True):
            _, reports, _, _ = fixture(data=data, weak=True)
            self.assertTrue(all(r['state'] == 'complete' for r in reports.values()), reports)
            _, reports, _, _ = fixture(data=data, weak=True, changed=True)
            for r in reports.values():
                self.assertEqual(r['state'], 'incomplete')
                self.assertTrue(any(x['state'] == 'unverified' and 'undecided ownership' in x.get('reason', '') for x in r['checks']), r)
                self.assertTrue(any(x['state'] == 'different' for x in r['header_copies']), r)

    def test_kept_weak_joint_check_requires_one_exact_defining_report(self):
        for data in (False, True):
            p, exact, exact_objects, records = fixture(data=data, weak=True)
            _, changed, changed_objects, _ = fixture(data=data, weak=True, changed=True)
            r, code = check_boundaries(p, list(changed.values()), all_units=True, objects={records[f]: o for f, o in changed_objects.items()})
            self.assertEqual(code, 1, r)
            self.assertEqual(r['weak_symbols'][0]['state'], 'different')
            self.assertTrue(all(x['weak_symbols'][0]['state'] == 'different' for x in changed.values()))
            r, code = check_boundaries(p, [exact['a.cpp'], changed['b.cpp']], all_units=True, objects={records['a.cpp']: exact_objects['a.cpp'], records['b.cpp']: changed_objects['b.cpp']})
            self.assertEqual(code, 1, r)
            self.assertEqual(r['weak_symbols'][0]['state'], 'closed')

    def test_object_digest_and_weak_symbol_evidence_are_validated(self):
        p, reports, objects, records = fixture(weak=True)
        a = reports['a.cpp']
        self.assertEqual(a['object_sha256'], hashlib.sha256(objects['a.cpp'].data).hexdigest())
        options = {records[f]: o for f, o in objects.items()}
        self.assertTrue(check_boundaries(p, list(reports.values()), objects=options)[0]['objects_checked'])
        for mutate in (lambda r: r.update(object_sha256='0'*64),
                       lambda r: r.pop('weak_symbols'),
                       lambda r: r['weak_symbols'][0]['symbol'].update(name='invented'),
                       lambda r: r['weak_symbols'][0].update(state='missing'),
                       lambda r: r['weak_symbols'].append(r['weak_symbols'][0])):
            r = copy.deepcopy(a); mutate(r)
            if r.get('object_sha256') == '0'*64:
                with self.assertRaises(Unusable):
                    check_boundaries(p, [r], objects={records['a.cpp']: objects['a.cpp']})
            else:
                result, code = check_boundaries(p, [r], objects={records['a.cpp']: objects['a.cpp']})
                self.assertEqual(code, 1, result)
                self.assertEqual(result['reports'][0]['reason'], 'stale report')
        with self.assertRaises(Unusable):
            check_boundaries(p, list(reports.values()), objects={})

    def test_bad_provenance_unknown_gap_omission_and_duplicate_report_unusable(self):
        p, reports, objects, records = fixture()
        a = reports['a.cpp']
        for mutate in (lambda r: r.update(program_sha256='bad'), lambda r: r.update(claims=[]),
                       lambda r: r['claims'][0]['gap'].update(section=999),
                       lambda r: r['claims'][0].update(side='bad')):
            broken = copy.deepcopy(a); mutate(broken)
            with self.assertRaises(Unusable):
                check_boundaries(p, [broken])
        with self.assertRaises(Unusable): check_boundaries(p, [a, a])
        with self.assertRaises(Unusable): check_boundaries(p, [])

    def test_conflicting_extents_cannot_hide_unclaimed_globals(self):
        p, _, objects, records = fixture()
        # Two overlapping private hulls cannot settle ownership or form a gap.
        next(s for s in p.symtab if s.name == 'b_first').value = 0x1001
        next(s for s in p.symtab if s.name == 'a_last').value = 0x1006
        result, code = compare_unit(p, objects['a.cpp'], file_record=records['a.cpp'])
        self.assertEqual(code, 1)
        self.assertTrue(any(r['check'] == 'extent' for r in result['checks']))
        self.assertEqual(check_boundaries(p, [result], all_units=True,
                         objects={records['a.cpp']: objects['a.cpp']})[1], 1)

    def test_cli_report_roundtrip_and_exit_codes(self):
        p, reports, objects, records = fixture()
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); (root/'p').write_bytes(p.data)
            (root/'o').write_bytes(objects['a.cpp'].data)
            args = ['unit', '--program', str(root/'p'), '--object', str(root/'o'),
                    '--file-record', str(records['a.cpp']), '--json', '--report', str(root/'a.json')]
            with contextlib.redirect_stdout(io.StringIO()): self.assertEqual(main(args), 0)
            (root/'b.json').write_text(json.dumps(reports['b.cpp']))
            args = ['boundaries', '--program', str(root/'p'), str(root/'a.json')]
            with contextlib.redirect_stdout(io.StringIO()) as output:
                self.assertEqual(main(args), 0)
                self.assertIn('boundaries: closed, 2 open ends', output.getvalue())
                self.assertIn('Reports were not checked against objects.', output.getvalue())
                self.assertEqual(main(args+['--all-units']), 2)
                self.assertEqual(main(args+[str(root/'b.json'), '--all-units']), 2)
                (root/'b.o').write_bytes(objects['b.cpp'].data)
                self.assertEqual(main(args+[str(root/'b.json'), '--all-units',
                    '--object', str(records['a.cpp'])+'='+str(root/'o'),
                    '--object', str(records['b.cpp'])+'='+str(root/'b.o')]), 0)
            with contextlib.redirect_stdout(io.StringIO()) as output:
                self.assertEqual(main(args+['--object', str(records['a.cpp'])+'='+str(root/'o')]), 0)
                self.assertNotIn('not checked', output.getvalue())
            (root/'o').write_bytes(objects['b.cpp'].data)
            with contextlib.redirect_stderr(io.StringIO()) as output:
                self.assertEqual(main(args+['--object', str(records['a.cpp'])+'='+str(root/'o')]), 2)
                self.assertIn('object digest', output.getvalue())
            (root/'a.json').write_text('{}')
            with contextlib.redirect_stderr(io.StringIO()): self.assertEqual(main(args), 2)
