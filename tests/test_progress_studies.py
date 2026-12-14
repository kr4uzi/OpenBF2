"""Verify offline study summaries using isolated evidence and invented ELF objects."""
import json
from unittest.mock import patch

from dice_fixtures import DiceCase
from recon import build, profiles, progress_studies as studies
from recon.util import atomic_json, digest, file_hash


class StudyTests(DiceCase):
    def setUp(self):
        super().setUp()
        self.config.data.pop('testing')
        self.identity.update(image='1'*64, rootfs='2'*64)
        self.target = self.root/'targets/test'

    def profile(self, failed=False):
        # DiceCase replaces the compiler and kit with a local ELF writer.
        plan = dict(version=2, anchors=self.anchors, worker_includes=['src'])
        for name in ('discovery', 'holdout'):
            path = self.root/(name+'.json')
            atomic_json(path, getattr(self, name))
            plan[name] = dict(path=path.name, sha256=file_hash(path))
        path = self.target/'dice.json'
        atomic_json(path, plan)
        if failed:
            self.objects['unit3.cpp'] = self.o3['unit3.cpp']
        result = profiles.flagsearch(self.config, path, 3)
        self.assertEqual(result['status'], 'measured' if failed else 'validated')
        return self.root/result['evidence']

    def read(self, program='test'):
        with patch.object(build, 'compile_step', side_effect=AssertionError), patch.object(
                build, 'kit_identity', side_effect=AssertionError):
            return studies.collect(self.config, program)

    def test_independent_holdout_and_rehashed_false_verdict(self):
        folder = self.profile(failed=True)
        c = self.read()
        self.assertEqual(set(c), {'experiment', 'settings', 'discovery', 'required', 'holdout',
                                  'status', 'production_validated', 'evidence_sha256'})
        self.assertEqual((c['discovery']['exact'], c['required']['exact'], c['holdout']['exact']), (54, 12, 11))
        self.assertEqual(c['production_validated'], 0)
        path = folder/'validation.json'
        doc = json.loads(path.read_bytes())
        doc['result']['status'] = 'validated'
        doc['fingerprint'] = digest([folder.name, 'validation', doc['result']])
        atomic_json(path, doc)
        self.assertIsNone(self.read())

    def test_positive_verdict_needs_current_pins_and_objects(self):
        folder = self.profile()
        self.assertEqual(self.read()['production_validated'], 1)
        src = self.root/'unit4.cpp'
        original = src.read_bytes()
        src.write_bytes(b'changed')
        self.assertIsNone(self.read())
        src.write_bytes(original)
        obj = next((self.root/'cache/calibration'/folder.name).glob('*/*/unit.o'))
        obj.write_bytes(b'changed')
        self.assertIsNone(self.read())

    def test_test_mode_and_missing_receipts_are_excluded(self):
        self.assertIsNone(self.read())
        self.profile()
        self.config.data['testing'] = dict(enabled=True)
        self.assertIsNone(self.read())

    def test_another_program_cannot_reuse_or_obscure_this_calibration(self):
        self.profile(failed=True)
        expected = self.read()
        self.assertEqual(expected['status'], 'measured')
        self.config.data['programs']['other'] = self.config.data['programs']['test']
        plan = json.loads((self.target/'dice.json').read_bytes())
        atomic_json(self.root/'targets/other/dice.json', plan)
        self.assertIsNone(self.read('other'))
        folder = self.root/'state/calibration'/('a'*64)
        atomic_json(folder/'validation.json', {})
        self.assertEqual(self.read(), expected)

    def test_stale_frozen_selection_is_excluded(self):
        folder = self.profile()
        path = folder/'selection.json'
        locked = json.loads(path.read_bytes())
        locked['winner'] = '2'
        atomic_json(path, locked)
        self.assertIsNone(self.read())

    def test_corrected_controls_are_replayed_offline(self):
        folder = self.profile()
        meta = json.loads((folder/'inputs.json').read_bytes())
        controls = [p['symbol'] for p in self.discovery['probes'] if p['symbol'] not in self.anchors][:12]
        registration = {key: meta[key] for key in ('policy_sha256', 'plan')}
        path = folder/'validation.json'
        result = json.loads(path.read_bytes())['result']
        result['controls'] = dict.fromkeys(controls, 'exact')

        def store():
            atomic_json(path, dict(result=result, fingerprint=digest([folder.name, 'validation', result])))
        store()
        with patch.object(studies, '_registered_study', return_value=(meta['plan'], registration, controls)):
            self.assertEqual(self.read()['production_validated'], 1)
            result['controls'][controls[0]] = 'different'
            store()
            self.assertIsNone(self.read())
            result['controls'][controls[0]] = 'exact'
            store()
            with patch.object(studies.calibration, 'score', wraps=studies.calibration.score) as calls:
                self.assertEqual(self.read()['production_validated'], 1)
                self.assertIn(set(controls), [set(call.args[0]) for call in calls.call_args_list])
