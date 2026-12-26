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

    def test_http_only_blocks_saved_agents_and_command_chat_even_in_trials(self):
        c = self.fixture()
        c.data['run']['http_only'] = 'true'
        with self.assertRaisesRegex(ReconError, 'http_only'):
            c.validate()
        c.data['run']['http_only'] = True
        with self.assertRaisesRegex(ReconError, 'http_only'):
            c.validate()
        c.data['models']['second'].update(kind='chat', transport='command')
        for model in ('first', 'second'):
            for trial in (True, False):
                with self.subTest(model=model, trial=trial), self.assertRaisesRegex(ReconError, 'http_only'):
                    w.resolved(c, model, self.root, trial=trial)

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

    def test_chat_configuration_validates_protocol_without_loading_keys(self):
        c = self.fixture()
        c.data['models']['first'] = dict(kind='chat', protocol='fixture', endpoint='local', key='fixture_key', enabled=True, time_limit=60)
        c.local['keys'] = {'fixture_key': 'invented-value'}
        with self.assertRaisesRegex(ReconError, 'protocol'):
            c.validate()
        c.data['models']['first']['key'] = 'secret value with spaces'
        with self.assertRaisesRegex(ReconError, 'plain identifier'):
            c.validate()

    def test_committed_defaults_and_local_example(self):
        from support import PACKAGE_ROOT
        # The checkout may already have additional HTTP models in its local overlay.
        (self.root/'recon.toml').write_bytes((PACKAGE_ROOT/'recon.toml').read_bytes())
        c = Config(self.root)
        self.assertEqual([m['time_limit'] for m in c.data['models'].values()],
                         [600, 1800, 3600, 7200, 600, 600, 600, 1800, 1800])
        self.assertEqual(list(c.data['tiers']), ['small', 'medium', 'large', 'design'])
        self.assertEqual([(t.get('max_code_bytes'), t['batch']) for t in c.data['tiers'].values()], [(128,8), (512,3), (None,1), (None,1)])
        self.assertNotIn('executor', c.data['run'])
        (self.root/'recon.local.toml').write_bytes((PACKAGE_ROOT/'recon.local.example.toml').read_bytes())
        merged = Config(self.root)
        routes = [merged.data['models'][tier['models'][0]] for tier in merged.data['tiers'].values()]
        self.assertEqual([(m['kind'], m.get('transport')) for m in routes],
                         [('chat', 'http'), ('chat', 'http'), ('command', None), ('command', None)])
        self.assertTrue(all(m['enabled'] for m in routes))
        self.assertEqual(merged.data['spending']['daily_limits'][routes[0]['key']], 0)
        self.assertFalse(merged.data['models']['chat-low']['enabled'])

    def test_the_session_example_of_the_local_example_loads(self):
        from support import PACKAGE_ROOT
        (self.root/'recon.toml').write_bytes((PACKAGE_ROOT/'recon.toml').read_bytes())
        example = (PACKAGE_ROOT/'recon.local.example.toml').read_text()
        block = example[example.index('# [models.agent-session]'):]
        block = block[:block.index('\n\n')+1]
        sessions = ''.join(line[2:]+'\n' for line in block.splitlines() if line.startswith('# '))
        sessions = sessions.replace('/absolute/path/outside/the/checkout', str(self.root.parent/'sessions'))
        # The example replaces the table of the medium tier.
        local = example.replace('[tiers.medium]\nmodels = ["chat-direct-low"]\n', '')+sessions
        (self.root/'recon.local.toml').write_text(local)
        merged = Config(self.root)
        self.assertEqual(merged.data['tiers']['medium']['sessions'], ['agent-session'])
        self.assertTrue(w.bounded_session(merged.data['models']['agent-session']))
        self.assertEqual(merged.data['models'][merged.data['tiers']['medium']['models'][0]]['kind'], 'chat')

    def test_removed_executor_is_refused_even_for_test_configuration(self):
        p = self.root/'recon.toml'
        p.write_text(p.read_text().replace('[run]', '[run]\nexecutor="fixture"'))
        with self.assertRaisesRegex(ReconError,'run.executor: removed'):
            Config(self.root)

    def test_committed_model_and_effort_refused_even_if_local_values_match(self):
        base = (self.root/'recon.toml').read_text()
        table = '''
[models.fixture]
kind="command"
argv=["python3", "MODEL", "EFFORT"]
time_limit=60
enabled=true
efforts=["light"]
'''
        (self.root/'recon.local.toml').write_text('[models.fixture]\nmodel="fixture"\neffort="light"\n')
        for field, value in [('model', 'fixture'), ('effort', 'light')]:
            (self.root/'recon.toml').write_text(base+table+f'{field}="{value}"\n')
            with self.subTest(field=field), self.assertRaisesRegex(ReconError, 'local file only'):
                Config(self.root)

    def test_local_model_entry_must_be_table_with_one_line_cli_error(self):
        c = self.fixture()
        c.local['models']['first'] = 42
        # Keep the merged model valid, so its separate table guard cannot catch this.
        with self.assertRaisesRegex(ReconError, 'local models: expected tables'):
            c.validate()
        (self.root/'recon.local.toml').write_text('[models]\nfixture=42\n')
        result = self.cli('worker', 'check')
        self.assertEqual(result.returncode, 2)
        self.assertEqual(len(result.stderr.splitlines()), 1, result.stderr)
        self.assertIn('local models: expected tables', result.stderr)

    def test_key_requires_named_local_entry_without_echoing_value(self):
        c = self.fixture()
        c.data['models']['first'] = dict(kind='chat', protocol='fixture', endpoint='local',
                                        key='fixture_key', enabled=True, time_limit=60)
        for value in ['fixture_key', 'sk-invented-credential-shaped-value', 'invented secret with spaces']:
            c.data['models']['first']['key'] = value
            with self.subTest(case='identifier' if value == 'fixture_key' else 'credential'), self.assertRaises(ReconError) as error:
                c.validate()
            self.assertNotIn(value, str(error.exception))
        c.data['models']['first']['key'] = 'fixture_key'
        c.local['keys'] = {'fixture_key': 'invented-value'}
        with self.assertRaisesRegex(ReconError, 'protocol'):
            c.validate()

    def test_substitution_is_single_pass_for_tokens_and_fields(self):
        c = self.fixture()
        c.local['models']['first'] = dict(model='EFFORT{effort}', effort='deep')
        c.data['models']['first'].update(c.local['models']['first'])
        c.data['models']['first']['argv'] = [sys.executable, 'MODEL', 'EFFORT',
            '--model={model}', 'effort={effort}', 'literalMODEL', '{{effort}}', '{job}', '{prompt}']
        c.validate()
        argv = w.resolved(c, 'first', self.root)
        self.assertEqual(argv[1:7], ['EFFORT{effort}', 'deep', '--model=EFFORT{effort}',
                                    'effort=deep', 'literalMODEL', '{effort}'])

    def test_committed_argv_expands_local_model_and_effort(self):
        import tomllib
        from support import PACKAGE_ROOT
        (self.root/'recon.toml').write_bytes((PACKAGE_ROOT/'recon.toml').read_bytes())
        c = Config(self.root)
        c.local = tomllib.loads((PACKAGE_ROOT/'recon.local.example.toml').read_text())
        for name, values in c.local['models'].items():
            if values.get('transport') == 'http':
                continue
            c.data['models'][name]['enabled'] = True
            argv = w.resolved(c, name, self.root)
            self.assertIn('project_root_markers=["request.txt"]' if name == 'chat-low' else 'project_root_markers=["TASK.md"]', argv)
            self.assertEqual(argv[argv.index('-m')+1], values['model'])
            self.assertEqual(argv[argv.index('-c')+1], 'model_reasoning_effort='+values['effort'])


    def test_temporary_limits_default_validate_and_allow_configuration(self):
        c = self.fixture()
        self.assertEqual((c.data['run']['tmp_entries'], c.data['run']['tmp_depth']), (20000, 64))
        for key in ('tmp_entries', 'tmp_depth'):
            for invalid in (0, -1, True, 1.5, '64'):
                c.data['run'][key] = invalid
                with self.subTest(key=key, invalid=invalid), self.assertRaisesRegex(ReconError, 'run.'+key):
                    c.validate()
            c.data['run'][key] = 3
        c.validate()
        self.assertEqual((c.data['run']['tmp_entries'], c.data['run']['tmp_depth']), (3, 3))

    def test_temporary_depth_cannot_exceed_cleanup_envelope(self):
        c = self.fixture()
        c.data['run']['tmp_depth'] = w.MAX_TMP_CLEANUP_DEPTH
        c.validate()
        c.data['run']['tmp_depth'] += 1
        with self.assertRaisesRegex(ReconError, 'run.tmp_depth: must be at most'):
            c.validate()
