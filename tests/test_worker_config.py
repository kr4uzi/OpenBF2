"""Strict worker configuration, size routing and command resolution without models."""
import copy
import json
import sys
from unittest.mock import patch

from recon.config import Config, ReconError
from recon import workers as w
from support import RootCase


class WorkerConfigTests(RootCase):
    def fixture(self):
        c = Config(self.root)
        model = dict(kind='command', argv=[sys.executable, 'MODEL', 'EFFORT', '{job}', '{prompt}'],
                     time_limit=60, enabled=True, efforts=['light', 'deep'], limit_pattern='LIMIT')
        c.data['models'] = {'first': model, 'second': copy.deepcopy(model)}
        c.data['tiers'] = {
            'small': dict(models=['first', 'second'], max_code_bytes=128, attempts=3, batch=8),
            'medium': dict(models=['second'], max_code_bytes=512, attempts=3, batch=3),
            'large': dict(models=['second'], attempts=3, batch=1),
            'design': dict(models=['second'], attempts=3, batch=1)}
        c.local = {'models': {name: dict(model='fixture-model', effort='deep') for name in ('first', 'second')}}
        c.data['models'] = {name: dict(value, **c.local['models'][name]) for name, value in c.data['models'].items()}
        c.validate()
        return c

    def test_resolve_and_check_never_start_command(self):
        c = self.fixture()
        with patch('recon.workers.subprocess.Popen', side_effect=AssertionError('must not run')):
            result = w.check(c, 'first')['first']
        self.assertTrue(result['exists'])
        self.assertEqual(result['argv'][:3], [sys.executable, 'fixture-model', 'deep'])
        self.assertIn('state/jobs/CHECK', result['argv'][3])
        self.assertEqual(w.check(c, 'unknown')['unknown']['exists'], False)
        del c.local['models']['first']['model']
        self.assertIn('missing local model', w.check(c, 'first')['first']['error'])
        with self.assertRaisesRegex(ReconError, 'missing local model'):
            w.resolved(c, 'first', self.root)
        c.local['models']['first']['model'] = 'fixture'
        c.data['models']['first']['argv'][0] = 'absent-fixture-command'
        self.assertFalse(w.check(c, 'first')['first']['exists'])

    def test_invalid_model_values_fail_at_their_own_rule(self):
        c = self.fixture()
        cases = [('unknown', 1, 'unknown'), ('kind', 'other', 'kind'), ('enabled', 1, 'enabled'),
                 ('time_limit', 0, 'time_limit'), ('time_limit', 86401, 'time_limit'),
                 ('time_limit', True, 'time_limit'), ('argv', [], 'argv'), ('argv', ['x', 1], 'argv'),
                 ('argv', ['x', '{unknown}'], 'placeholder'), ('argv', ['x', '{job.name}'], 'placeholder'),
                 ('argv', ['x', '{job!r}'], 'placeholder'), ('argv', ['x', '{job:>10}'], 'placeholder'),
                 ('argv', ['x', '{'], 'placeholder'), ('efforts', [], 'efforts'),
                 ('effort', 'absent', 'effort'), ('model', 'committed-value', 'local'),
                 ('limit_pattern', '[', 'limit_pattern'), ('limit_pattern', 'a'*1025, 'limit_pattern')]
        for field, value, message in cases:
            data = copy.deepcopy(c.data)
            data['models']['first'][field] = value
            with self.subTest(field=field, value=value), self.assertRaisesRegex(ReconError, message):
                w.validate(data['models'], data['tiers'], c.local)

    def test_tier_validation_and_size_boundaries(self):
        c = self.fixture()
        for size, expected in [(0, 'small'), (128, 'small'), (129, 'medium'), (512, 'medium'), (513, 'large')]:
            self.assertEqual(w.tier_for(c, size), expected)
        c.data['tiers'] = {'design': c.data['tiers']['design'], **{k:v for k,v in c.data['tiers'].items() if k != 'design'}}
        self.assertEqual(w.tier_for(c, 1), 'small')
        for tier, field, value, message in [
            ('small', 'models', ['absent'], 'enabled models'), ('small', 'models', [], 'enabled models'),
            ('small', 'models', ['first', 'first'], 'enabled models'), ('small', 'extra', 1, 'unknown'),
            ('small', 'batch', 0, 'batch'), ('small', 'batch', 1025, 'batch'),
            ('small', 'attempts', 0, 'attempts'), ('small', 'attempts', 101, 'attempts'),
            ('medium', 'max_code_bytes', 128, 'ascend'), ('medium', 'max_code_bytes', True, 'ascend'),
            ('design', 'max_code_bytes', 1024, 'design')]:
            tiers = copy.deepcopy(c.data['tiers']); tiers[tier][field] = value
            with self.subTest(tier=tier, field=field), self.assertRaisesRegex(ReconError, message):
                w.validate(c.data['models'], tiers, c.local)
        c.data['models']['first']['enabled'] = False
        with self.assertRaisesRegex(ReconError, 'enabled models'):
            c.validate()
        c.data['models']['first']['enabled'] = True
        c.data['tiers']['medium'].pop('max_code_bytes')
        with self.assertRaisesRegex(ReconError, 'one unbounded'):
            c.validate()

    def test_chat_configuration_is_reserved_and_does_not_resolve_a_key_value(self):
        c = self.fixture()
        c.data['models']['first'] = dict(kind='chat', protocol='fixture', endpoint='local', key='fixture_key', enabled=True, time_limit=60)
        c.validate()
        with self.assertRaisesRegex(ReconError, 'chat adapter not built yet'):
            w.resolved(c, 'first', self.root)
        c.data['models']['first']['key'] = 'secret value with spaces'
        with self.assertRaisesRegex(ReconError, 'plain identifier'):
            c.validate()

    def test_committed_defaults_and_local_example(self):
        import tomllib
        from support import PACKAGE_ROOT
        c = Config(PACKAGE_ROOT)
        self.assertEqual([m['time_limit'] for m in c.data['models'].values()], [600, 1800, 3600, 7200])
        self.assertEqual(list(c.data['tiers']), ['small', 'medium', 'large', 'design'])
        self.assertEqual([(t.get('max_code_bytes'), t['batch']) for t in c.data['tiers'].values()], [(128,8), (512,3), (None,1), (None,1)])
        self.assertNotIn('executor', c.data['run'])
        example = tomllib.loads((PACKAGE_ROOT/'recon.local.example.toml').read_text())
        data = copy.deepcopy(c.data)
        for name, settings in example['models'].items():
            data['models'][name].update(settings)
        w.validate(data['models'], data['tiers'], example)
        self.assertEqual([m['effort'] for m in example['models'].values()], ['medium', 'medium', 'high', 'high'])

    def test_removed_executor_is_refused_even_for_test_configuration(self):
        p = self.root/'recon.toml'
        p.write_text(p.read_text().replace('[run]', '[run]\nexecutor="fixture"'))
        with self.assertRaisesRegex(ReconError,'run.executor: removed'):
            Config(self.root)
