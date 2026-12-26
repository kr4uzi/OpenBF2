"""Synthetic linked program and startup object, with no compiler or remote host."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import assessment, build, comparison, headers, profiles, stream_units
from recon.config import ReconError
from recon.util import atomic_json, file_hash
from test_stream_startup import fixture


class RuntimeComparison(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        program, crt, stream, _ = fixture()
        self.config = SimpleNamespace(root=root, original=lambda name: root/'original', path=Path)
        (root/'original').write_bytes(program.data)
        (root/'src').mkdir()
        (root/'src/MemStream.cpp').write_text('void example() {}\n')
        obj = root/'input.o'
        obj.write_bytes(stream.data)
        kit = stream_units.KIT
        expect = root/'toolchains'/kit/'expect.toml'
        expect.parent.mkdir(parents=True)
        expect.write_text('[[original]]\nname="bf2-linux-ia32"\npieces=["kit/crtbegin.o"]\n')
        spec = dict(kit=kit, compiler='g++', includes=['src'], options=['-O2'])
        self.task = dict(unit='5:6', symbol='5:7', experiment='1', profile='plan.json')
        self.profile = dict(program=stream_units.PROGRAM, program_sha256=file_hash(root/'original'),
                            status='validated', unit_name='MemStream.cpp', language='c++',
                            fingerprint='chosen', kit=kit, identity={'kit': kit}, spec=spec)
        self.path = build.description_path(self.config, self.profile['program'])
        self.row = dict(kind='library', name='crtstuff.c', source='', option_set='streams',
                        input='/kit/crtbegin.o')
        self.desc = dict(version=1, defaults={}, option_sets={'streams': spec}, units={
            '5:1': self.row, '5:6': dict(kind='source', source='src/MemStream.cpp',
                                        name='MemStream.cpp', option_set='streams')})
        atomic_json(self.path, self.desc)
        self.sha = sha256(crt.data).hexdigest()
        # The synthetic ELF's file records are in table 5 and have smaller indices.
        self.enterContext(patch.object(comparison, '_RUNTIME_UNIT', '5:1'))
        self.enterContext(patch.object(stream_units, 'TARGETS', ('5:6',)))
        self.enterContext(patch.object(stream_units, 'CRT_SHA', self.sha))
        self.provider = self.enterContext(patch.object(stream_units, 'runtime_object', return_value=(1, crt)))
        self.enterContext(patch.object(profiles, 'select', return_value=self.profile))
        row = dict(status='built', identity=dict(self.profile['identity'], options=spec),
                   object=str(obj), sha256=file_hash(obj), dependencies={})
        self.enterContext(patch.object(build, 'build', return_value=dict(
            program_sha256=self.profile['program_sha256'], units=[row])))

    def unit(self):
        return comparison.Unit(self.config, self.task)

    def test_baseline_body_header_and_fresh_replay_use_same_proof(self):
        unit = self.unit()
        self.assertEqual(unit.identity['runtime'], dict(unit='5:1', object_sha256=self.sha))
        before = unit.measure()
        self.assertEqual((before['unit_state'], before['state']), ('complete', 'exact'))
        self.assertEqual(before['runtime']['object_sha256'], self.sha)
        fact = 'runtime 5:1 '+self.sha
        self.assertIn(fact, headers._summary(before)['facts'])
        for replacement in ({unit.source: b'void example() { }'}, {'src/header.h': b''}):
            after = unit.measure(replacement)
            self.assertEqual(after['runtime'], before['runtime'])
            self.assertFalse(assessment.regressions(before, after))
        self.assertEqual(self.unit().measure(), before)
        self.assertEqual(self.provider.call_count, 2)
        del self.desc['units']['5:1']
        atomic_json(self.path, self.desc)
        with self.assertRaisesRegex(ReconError, 'stale'):
            unit.check_inputs()
        plain = self.unit().measure()
        self.assertNotIn('runtime', plain)
        self.assertEqual(plain['state'], 'different')
        self.assertIn(fact, assessment.regressions(before, plain))
        atomic_json(self.config.root/'results/functions/saved.json', dict(identity=unit.identity, after=before))
        with self.assertRaisesRegex(ReconError, 'lost verified facts'):
            self.unit().check_baseline(plain)

    def test_other_units_and_unvalidated_profile_do_not_get_runtime(self):
        with patch.object(stream_units, 'TARGETS', ('33:4509', '33:4677')):
            self.assertIsNone(self.unit().runtime)
        self.profile['status'] = 'measured'
        with self.assertRaisesRegex(ReconError, 'validated'):
            self.unit()
        self.provider.assert_not_called()

    def test_additional_owners_use_the_same_proof_and_fail_closed(self):
        self.assertEqual(comparison._EXTRA_RUNTIME_UNITS, {'33:3176', '33:3739', '33:3809'})
        with patch.object(stream_units, 'TARGETS', ()), \
                patch.object(comparison, '_EXTRA_RUNTIME_UNITS', frozenset(('5:6',))):
            aided = self.unit().measure()
            self.assertEqual((aided['state'], aided['runtime']['object_sha256']), ('exact', self.sha))
            self.desc['units']['5:6']['option_set'] = 'other'
            atomic_json(self.path, self.desc)
            with self.assertRaisesRegex(ReconError, 'mapping'):
                self.unit()
        self.provider.assert_called_once()

    def test_owner_experiment_preserves_independent_runtime_pin(self):
        self.profile['runtime_spec'] = self.profile['spec']
        spec = dict(self.profile['spec'], options=['-O2', '-msse', '-mfpmath=387'])
        self.desc['option_sets']['matrix'] = self.profile['spec'] = spec
        self.desc['units']['5:6']['option_set'] = 'matrix'
        atomic_json(self.path, self.desc)
        with patch.object(comparison, '_EXTRA_RUNTIME_UNITS', frozenset(('5:6',))):
            with self.assertRaisesRegex(ReconError, 'candidate unit'):
                self.unit()
            self.profile['status'] = 'candidate'
            unit = comparison.Unit(self.config, self.task, pilot=True)
            self.assertEqual(unit.identity['runtime']['object_sha256'], self.sha)
            self.profile['runtime_spec'] = spec
            with self.assertRaisesRegex(ReconError, 'mapping'):
                comparison.Unit(self.config, self.task, pilot=True)

    def test_non_consumers_do_not_request_the_provider(self):
        for key in ('33:1738', '33:571', '33:992', '33:34', '34:3176'):
            self.assertIsNone(comparison._runtime(self.config, None, self.profile, key, self.desc))
        foreign = dict(self.profile, program='other')
        self.assertIsNone(comparison._runtime(self.config, None, foreign, '33:3176', self.desc))
        self.provider.assert_not_called()

    def test_reject_wrong_mapping_and_provider(self):
        for change in (dict(name='different.c'), dict(input='/other/crtbegin.o'),
                       dict(member='crtbegin.o'), dict(source='src/crtstuff.c'), dict(option_set='other')):
            self.desc['units']['5:1'] = dict(self.row, **change)
            atomic_json(self.path, self.desc)
            with self.subTest(change=change), self.assertRaisesRegex(ReconError, 'mapping'):
                self.unit()
        self.provider.assert_not_called()
        self.desc['units']['5:1'] = self.row
        atomic_json(self.path, self.desc)
        with patch.object(stream_units, 'CRT_SHA', '0'*64), self.assertRaisesRegex(ReconError, 'digest'):
            self.unit()
        self.provider.return_value = (4, self.provider.return_value[1])
        with self.assertRaisesRegex(ReconError, 'runtime record'):
            self.unit()

    def test_matching_digest_alone_cannot_prove_relocation(self):
        _, broken, _, _ = fixture(addend=0)
        self.provider.return_value = (1, broken)
        with patch.object(stream_units, 'CRT_SHA', sha256(broken.data).hexdigest()):
            result = self.unit().measure()
        self.assertEqual((result['unit_state'], result['state'], result['facts']), ('unusable', 'unverified', []))
        self.assertIn('runtime evidence', result['diagnostics'])

    def test_newly_registered_runtime_still_requires_the_pinned_provider(self):
        with patch.object(stream_units, 'TARGETS', ()):
            self.desc['units']['5:6']['runtime'] = '5:1'
            atomic_json(self.path, self.desc)
            self.assertEqual(self.unit().measure()['state'], 'exact')
            self.desc['units']['5:6']['runtime'] = '5:2'
            atomic_json(self.path, self.desc)
            with self.assertRaisesRegex(ReconError, 'provider'):
                self.unit()
            self.desc['units']['5:6']['runtime'] = '5:1'
            del self.desc['units']['5:1']
            atomic_json(self.path, self.desc)
            with self.assertRaisesRegex(ReconError, 'provider'):
                self.unit()

    def test_single_pool_owner_can_prove_its_undefined_runtime_handle(self):
        from recon import auto_plan
        self.config.pool_unit = '5:6'
        original = self.unit().original
        del self.desc['units']['5:1']
        plan = dict(units={'5:6': 'src/MemStream.cpp'}, profile=self.profile, description=self.desc)
        with patch.object(auto_plan.stream_stage, 'RUNTIME', '5:1'), patch.object(stream_units, 'TARGETS', ()):
            provider = auto_plan.pool_runtime(self.config, plan, original, '5:6')
            self.assertEqual(sha256(provider[1].data).hexdigest(), self.sha)
            self.assertEqual(list(self.desc['units']), ['5:6'])
            self.assertNotIn('runtime', self.desc['units']['5:6'])
            with self.assertRaisesRegex(ReconError, 'scope'):
                auto_plan.pool_runtime(self.config, plan, original, '5:8')
            with self.assertRaisesRegex(ReconError, 'scope'):
                auto_plan.pool_runtime(self.config, dict(plan, experiments={'5:6': {}}), original, '5:6')
            with patch.object(stream_units, 'CRT_SHA', 'f'*64), self.assertRaisesRegex(ReconError, 'digest'):
                auto_plan.pool_runtime(self.config, plan, original, '5:6')

    def test_survey_consumer_uses_exact_frozen_startup_object(self):
        from recon import auto_options, auto_plan
        self.config.pool_unit = '5:6'
        original = self.unit().original
        del self.desc['units']['5:1']
        base = dict(units={'5:6': 'src/MemStream.cpp'}, profile=self.profile, description=self.desc)
        spec = auto_options.alternatives(self.profile)[0]
        trial = auto_options.variant(base, '5:6', spec)
        with patch.object(auto_plan.stream_stage, 'RUNTIME', '5:1'), patch.object(stream_units, 'TARGETS', ()):
            def provider():
                return auto_plan.pool_runtime(self.config, trial, original, '5:6', survey_base=base)
            self.assertEqual(sha256(provider()[1].data).hexdigest(), self.sha)
            with self.assertRaisesRegex(ReconError, 'scope'):
                auto_plan.pool_runtime(self.config, trial, original, '5:6')
            with patch.object(stream_units, 'CRT_SHA', 'f'*64), self.assertRaisesRegex(ReconError, 'digest'):
                provider()
            trial['description']['units']['5:6']['source'] = 'src/Other.cpp'
            with self.assertRaisesRegex(ReconError, 'scope'):
                provider()
            with self.assertRaisesRegex(ReconError, 'scope'):
                auto_options.variant(base, '5:6', dict(spec, options=['-O0']))
            self.assertNotIn('experiments', base)
