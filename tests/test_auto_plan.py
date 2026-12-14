"""Offline population, evidence, CLI and frozen source checks."""
from contextlib import redirect_stderr
import io
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match.layout import derive
from match.unit import run_unit
from recon import __main__, assessment, auto_plan, auto_slots, loop
from recon.config import ReconError
from recon.util import atomic_json, file_hash
from test_assessment import key
from test_match_unit import fixture


class AutoPlanTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root)

    def test_interleave_by_numeric_owner_and_original_address_only(self):
        groups = {'2:10': [dict(symbol='a', address=5), dict(symbol='b', address=3)],
                  '2:2': [dict(symbol='c', address=8, percentage=0)],
                  '1:5': [dict(symbol='d', address=9), dict(symbol='e', address=1)]}
        for entries in (groups, dict(reversed(groups.items()))):
            self.assertEqual([r['symbol'] for r in auto_plan.interleave(entries)], list('ecbda'))

    def test_batch_projection_matches_individual_judgments(self):
        for change in ('', 'function', 'bss_size', 'missing'):
            program, candidate, index = fixture(change=change)
            program, candidate = ELF(program), ELF(candidate)
            judge, report, _ = run_unit(program, candidate, index)
            layout = {(r['symbol_table'], r['symbol_index']): r for r in derive(program)[0]}
            unit = key(program.file_record(index))
            for name in ('begin', 'middle', 'read_data', 'read_bss', 'read_string'):
                with self.subTest(change=change, name=name):
                    sid = key(program.functions[name][0])
                    target = assessment.resolve(program, unit, sid, layout=layout)
                    expected = assessment.assess(program, candidate, unit, sid, name)
                    self.assertEqual(assessment.from_report(program, candidate, target, judge, report), expected)

    def test_frozen_results_replay_or_refuse_drift(self):
        plan = dict(pilot=[], remainder=[])
        root = auto_plan.folder(self.config)
        with patch.object(auto_plan, 'freeze', return_value=(plan, None)), \
                patch.object(auto_plan, 'measure', return_value={'a': 1}) as measure:
            self.assertEqual(auto_plan.prepare(self.config), {'a': 1})
            path = root/'baseline.json'
            original = file_hash(path)
            auto_plan.prepare(self.config)
            measure.return_value = {'b': 2}
            with self.assertRaisesRegex(ReconError, 'baseline replay differs'):
                auto_plan.prepare(self.config)
            self.assertEqual(file_hash(path), original)
            path.unlink()
            atomic_json(root/'run.json', {})
            with self.assertRaisesRegex(ReconError, 'missing frozen'):
                auto_plan.prepare(self.config)

    def test_absent_index_stops_before_dispatch(self):
        with patch.object(auto_plan, 'derive', return_value=([], [], {})), \
                patch.object(auto_plan.disasm, 'open_index', return_value=None):
            with self.assertRaisesRegex(ReconError, 'missing listing'):
                auto_plan.population(self.config, dict(program_sha256='a'*64), None)

    def test_reject_linked_queue(self):
        (self.root/'state').mkdir()
        (self.root/'cache').mkdir()
        (self.root/'state/auto').symlink_to(self.root/'cache')
        with self.assertRaisesRegex(ReconError, 'linked'):
            auto_plan.folder(self.config)

    def test_nested_fields_are_limited_to_used_declarations(self):
        header = '''struct Lod {
    /* 0x04 */ std::vector<Vec3> vertices; // source
    int privateCount;
    int unrelated;
};'''
        hints = auto_slots.used_fields('{ /* p->unrelated */ return &p->vertices[0]; }', [('shape.h', header)])
        self.assertEqual(hints, '// shape.h declares std::vector<Vec3> vertices;\n')
        self.assertEqual(auto_slots.used_fields('{ return 0; }', [('shape.h', header)]), '')

    def test_no_production_access_from_queue(self):
        with self.assertRaisesRegex(ReconError, 'only run pilot'):
            loop._solve(self.config, None, None, False, False, None, queue='private')

    def test_cli_defaults_and_invalid_limits(self):
        args = __main__.parser().parse_args(['auto', 'run'])
        self.assertIsNone(args.limit)
        self.assertFalse(args.pilot)
        with patch.object(__main__, 'Config', return_value=self.config), redirect_stderr(io.StringIO()):
            for arguments in (['run', '--limit', '0'], ['verify', '--pilot'], ['prepare', '--limit', '1']):
                self.assertEqual(__main__.main(['auto', *arguments]), 2)
