"""Ambiguous layout hints can propose local comparisons, never bind a function."""
from hashlib import sha256
import json
from pathlib import Path
import sqlite3
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import Unusable
from match.unit import run_unit
from recon import (assessment, auto_discover, auto_gaps, auto_owners, auto_plan,
                   auto_symbols, build, type_inventory)
from recon.config import ReconError
from recon.util import atomic_json, digest
from test_boundaries import fixture


class GapTrials(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.image, _, self.objects, self.records = fixture()
        self.obj = self.objects['a.cpp']
        self.judge, _, _ = run_unit(self.image, self.obj, self.records['a.cpp'])
        self.row = next(r for r in self.judge.layout if r['name'] == 'g0')
        self.unit = build.record_key(self.judge.record)
        self.sid = build.record_key(self.image.functions['g0'][0])
        self.prototype = 'A::f()'
        self.index = {(self.row['address'], self.prototype): {'Code/BF2/a.cpp'}}

    def test_only_unique_paths_and_candidate_names_may_nominate_a_trial(self):
        def proposals(index, row, units):
            return auto_gaps.proposals(self.image, units, {self.sid: (row, self.prototype)},
                                       index, 'Code/BF2/')
        units = {self.unit: 'a.cpp'}
        self.assertIn(self.sid, proposals(self.index, self.row, units)[self.unit])
        self.assertFalse(proposals({}, self.row, units))
        ambiguous = {k: v | {'Code/BF2/b.cpp'} for k, v in self.index.items()}
        self.assertFalse(proposals(ambiguous, self.row, units))
        self.assertFalse(proposals(self.index, self.row, {**units, '3:12': 'A.cpp'}))
        self.assertFalse(proposals(self.index, self.row, {'3:8': 'a.cpp'}))
        names = json.loads(self.row['unit_candidates'])+[dict(table=3, index=8, file='A.cpp')]
        for change in (dict(unit_candidates=json.dumps(names)), dict(binding='weak'),
                       dict(unit_index=1), dict(unit_basis='bounded'), dict(size=0)):
            self.assertFalse(proposals(self.index, dict(self.row, **change), units))

    def test_candidate_remains_unassigned_in_inventory(self):
        catalog = dict(units={self.unit: dict(path='a.cpp', provisional_owner=True)},
                       methods={self.unit: dict(contiguous=[self.sid], projected=[self.sid])})
        scheduled = {self.unit: dict(functions=[dict(symbol=self.sid)])}
        rows, counts = auto_symbols.classify([self.row], catalog, scheduled, {})
        self.assertEqual(counts, {'provisional_owner': 1})
        self.assertIsNone(rows[self.sid]['owner'])
        self.assertEqual(rows[self.sid]['candidate'], self.unit)
        catalog['methods'][self.unit]['contiguous'] = []
        with self.assertRaises(ReconError):
            auto_symbols.classify([self.row], catalog, scheduled, {})

    def test_fresh_comparison_requires_valid_claim_and_matching_definition(self):
        with self.assertRaisesRegex(ReconError, 'ambiguous'):
            assessment.resolve(self.image, self.unit, self.sid)
        path = self.root/'candidate.o'
        path.write_bytes(self.obj.data)
        manifest = {self.unit: dict(object=path, sha256=sha256(self.obj.data).hexdigest())}
        _, _, rows, _ = auto_owners.compare(self.image, manifest, self.unit, {self.sid: self.row})
        self.assertEqual(rows[self.sid]['state'], 'exact')
        self.judge.pairs.clear()
        with self.assertRaisesRegex(Unusable, 'binding'):
            auto_gaps.checked_target(self.image, self.judge, self.unit, self.sid, self.row)

    def test_isolated_measurement_requires_opt_in_and_matching_bytes(self):
        source = 'src/a.cpp'
        cfg = SimpleNamespace(root=self.root, original=lambda _: self.root/'program')
        (self.root/'src').mkdir()
        (self.root/source).write_text('void f() {}\n')
        path = self.root/'candidate.o'
        profile = dict(program_sha256=sha256(self.image.data).hexdigest(),
                       judge_sha256=build.judge_hash(), identity={}, spec={})
        plan = dict(profile=profile, description=dict(units={self.unit: dict(kind='source')}),
                    units={self.unit: source})
        items = [dict(unit=self.unit, symbol=self.sid)]
        row = dict(status='built', identity=dict(options={}), kind='source', object=path,
                   unit=self.unit, dependencies={})
        manifest = dict(program_sha256=profile['program_sha256'], units=[row])
        self.enterContext(patch.object(auto_plan.auto_build, 'compile_units', return_value=manifest))

        def measure(data):
            path.write_bytes(data)
            row['sha256'] = sha256(data).hexdigest()
            return auto_plan.measure(cfg, plan, self.image, self.root, items)[self.sid]['state']

        with self.assertRaisesRegex(ReconError, 'ambiguous'):
            measure(self.obj.data)
        plan['provisional_owner'] = self.unit
        self.assertEqual(measure(self.obj.data), 'exact')
        symbol, = self.obj.functions['g0']
        changed = bytearray(self.obj.data)
        changed[self.obj.section(symbol.section).offset+symbol.value] = 0x90
        self.assertEqual(measure(bytes(changed)), 'different')

    def test_neither_a_hole_nor_an_interior_claim_is_eligible(self):
        for middle, file in ((False, 'a.cpp'), (True, 'middle.cpp')):
            program, _, objects, records = fixture(middle=middle, claims=None if middle else {'a.cpp': ['g1']})
            judge, _, _ = run_unit(program, objects[file], records[file])
            row = next(r for r in judge.layout if r['name'] == 'g1')
            unit, symbol = build.record_key(judge.record), build.record_key(program.functions['g1'][0])
            self.assertFalse(auto_gaps.adjoining(judge.ownership, unit, {symbol}))
            with self.assertRaisesRegex(Unusable, 'boundary'):
                auto_gaps.checked_target(program, judge, unit, symbol, row)

    def test_discovery_projects_only_the_eligible_definition_and_detects_stale_metadata(self):
        binary = self.root/'program'
        binary.write_bytes(self.image.data)
        cfg = SimpleNamespace(root=self.root, original=lambda _: binary)
        parent = self.root/'state/auto-next'
        spec = dict(kit='test', compiler='compiler', options=['-DDEDICATED=1'], includes=[])
        profile = dict(program=auto_plan.PROGRAM, status='candidate', spec=spec,
                       program_sha256=sha256(self.image.data).hexdigest(), judge_sha256=build.judge_hash())
        plan = dict(profile=profile, pilot=[], remainder=[], units={}, files={})
        atomic_json(parent/'plan.json', plan)
        atomic_json(parent/'baseline.json', dict(plan=digest(plan)))
        files = {'a.cpp': b'int A::f() { return 1; }\nint A::g() { return 2; }\n',
                 'a.h': b'struct A { int f(); int g(); };\n'}
        self.enterContext(patch.object(type_inventory, 'headers', return_value=('a'*40, files)))
        self.enterContext(patch.object(auto_discover, 'index', return_value=self.index))

        def discover(**changes):
            db = sqlite3.connect(':memory:')
            db.execute('create table functions (coverage integer, metadata text)')
            data = dict(self.row, prototype=self.prototype, alias='false')
            db.execute('insert into functions values (1,?)', (json.dumps(data | changes),))
            with patch.object(auto_plan.disasm, 'open_index', return_value=db):
                return auto_discover.discover(cfg)

        catalog, drafts, _ = discover()
        self.assertIn(self.unit, drafts, catalog['skipped'])
        draft, values = drafts[self.unit]
        self.assertEqual(draft['provisional_owner'], self.unit)
        self.assertEqual(set(draft['fragments']), {self.sid})
        self.assertIn(b'A::f()', values['src/a.cpp'])
        self.assertNotIn(b'A::g()', values['src/a.cpp'])
        drafts['3:12'] = (dict(units={'3:12': 'src/reference.cpp'}), {})
        self.assertEqual(auto_discover._graph_plans(plan, drafts), [plan, drafts['3:12'][0]])
        self.assertFalse(discover(alias='true')[1])
        with self.assertRaisesRegex(ReconError, 'inconsistent gap listing'):
            discover(address=1)
