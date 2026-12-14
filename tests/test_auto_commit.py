"""Exercise accepted source publication end to end using only local repositories."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import auto_commit, auto_dashboard, auto_promote, journal, loop, progress, publish_git
from recon.config import ReconError
from recon.util import file_hash
from support import git
import test_auto_dashboard as dashboard_fixture


SOURCE = 'src/example.cpp'
DESTINATION = dict(remote='origin', branch='matching')


class Publication(unittest.TestCase):
    def setUp(self):
        fixture = self.fixture = dashboard_fixture.DashboardUpdate()
        self.addCleanup(fixture.doCleanups)
        fixture.setUp()
        self.root, self.config = fixture.root, fixture.config
        self.config.local = dict(publication=DESTINATION.copy())
        self.intent = self.root/auto_commit.INTENT
        self.remote = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (self.root/'.gitignore').write_text('/state/\n/cache/\n')
        fixture.source.write_text('int original;')
        git(self.remote, 'init', '--bare')
        self.git('init', '-b', 'matching')
        self.git('config', 'user.name', 'Fixture')
        self.git('config', 'user.email', 'fixture@example.invalid')
        self.git('remote', 'add', 'origin', str(self.remote))
        self.git('add', '.')
        self.git('commit', '-m', 'initial')
        self.git('push', '-u', 'origin', 'matching')
        self.parent = self.tip()

    def git(self, *args):
        return git(self.root, *args)

    def tip(self):
        return git(self.remote, 'rev-parse', 'matching')

    def apply(self, key='a', state='exact'):
        path = self.root/'state/loops'/(key*64+'.json')
        unit = SimpleNamespace(config=self.config, source=SOURCE)
        before = file_hash(self.fixture.source)
        journal.generated(self.root, SOURCE, b'int '+key.encode()+b';')
        pending = dict(identity=dict(source=SOURCE, program=auto_commit.PROGRAM), before=before,
                       profile=dict(status='validated'), after=dict(state=state,
                       source_sha256=file_hash(self.fixture.source)))
        loop.finish(unit, path, dict(automatic=dict(symbol=key), pending=pending))
        return dict(status='published')

    def test_two_acceptances_one_push_with_receipts_and_rendered_pages(self):
        (self.root/'notes').write_text('unrelated')
        self.git('add', 'notes')

        def install():
            self.apply()
            return self.apply('b')

        result = auto_dashboard.run(self.config, install)
        self.assertEqual(result.get('publication'), dict(status='pushed', commit=self.tip(), sources=[SOURCE]), result)
        self.assertEqual(self.git('rev-parse', 'HEAD^'), self.parent)
        self.assertEqual(git(self.remote, 'show', 'matching:'+SOURCE), 'int b;')
        self.assertEqual(set(self.git('diff', '--name-only', 'HEAD^', 'HEAD').splitlines()),
                         {SOURCE, 'results/functions/'+'a'*64+'.json', 'results/functions/'+'b'*64+'.json',
                          progress.DATA, 'README.md', 'docs/progress/example.md'})
        self.assertEqual(self.git('status', '--porcelain'), 'A  notes')
        self.assertFalse(self.intent.exists())

    def test_owner_install_publishes_the_mapping_and_applied_proof(self):
        def install():
            baseline = auto_promote._live(self.root)
            outputs = {'src/owner.h': b'int owner;', auto_commit.MAPPING: b'{"edited":true}'}
            proof = dict(version=2, before=auto_promote.hashes(baseline), outputs=auto_promote.hashes(outputs),
                         units=[dict(program=auto_commit.PROGRAM, after=dict(state='exact'))],
                         owners={'33:1': {}}, applied=False)
            with patch.object(auto_promote, '_guard'):
                name = auto_promote.install(self.root, None, baseline, outputs, proof)
            return dict(status='published', receipt=name)

        result = auto_dashboard.run(self.config, install)
        self.assertEqual(result['publication']['status'], 'pushed', result)
        self.assertTrue(json.loads(git(self.remote, 'show', 'matching:'+result['receipt']))['applied'])
        self.assertEqual(git(self.remote, 'show', 'matching:'+auto_commit.MAPPING), '{"edited":true}')
        self.assertEqual(git(self.remote, 'show', 'matching:src/owner.h'), 'int owner;')

    def test_private_result_never_contacts_remote(self):
        with patch.object(publish_git, '_tip', side_effect=AssertionError):
            result = auto_dashboard.run(self.config, lambda: dict(status='published', accepted=['33:1']))
        self.assertNotIn('publication', result)
        self.assertFalse(self.intent.exists())
        self.assertEqual(self.tip(), self.parent)

    def test_unreceipted_source_is_blocked(self):
        result = auto_dashboard.run(self.config, self.fixture.apply)
        self.assertEqual(result['status'], 'blocked')
        self.assertIn('accepted receipts', result['publication']['reason'])
        self.assertEqual(self.tip(), self.parent)

    def test_partial_match_cannot_publish(self):
        result = auto_dashboard.run(self.config, lambda: self.apply(state='partial'))
        self.assertEqual(result['status'], 'blocked')
        self.assertIn('function receipt', result['publication']['reason'])
        self.assertEqual(self.tip(), self.parent)

    def test_preexisting_edit_prevents_worker_dispatch(self):
        self.fixture.source.write_text('int edited;')
        execute = Mock()
        result = auto_dashboard.run(self.config, execute)
        execute.assert_not_called()
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual(self.tip(), self.parent)

    def test_readme_edit_outside_meter_cannot_ride_along(self):
        def install():
            self.fixture.readme.write_text('Manual\n'+self.fixture.readme.read_text())
            return self.apply()

        result = auto_dashboard.run(self.config, install)
        self.assertEqual(result['status'], 'blocked')
        self.assertIn('README', result['publication']['reason'])
        self.assertEqual(self.tip(), self.parent)

    def test_failed_build_waits_for_dashboard_recovery(self):
        self.fixture.build.return_value = dict(units=[dict(status='failed', unit='33:1')])
        result = auto_dashboard.run(self.config, self.apply)
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual(self.tip(), self.parent)
        self.fixture.build.return_value = dict(units=[])
        result = auto_dashboard.run(self.config, dashboard_fixture.unchanged)
        self.assertEqual(result['publication']['status'], 'pushed', result)
        self.assertEqual(self.git('rev-parse', 'HEAD^'), self.parent)

    def test_delivery_failure_reuses_commit_and_requires_same_destination(self):
        with patch.object(publish_git, 'deliver', side_effect=ReconError('offline')):
            result = auto_dashboard.run(self.config, self.apply)
        self.assertEqual(result['status'], 'blocked')
        commit = json.loads(self.intent.read_bytes())['commit']
        self.assertEqual(self.tip(), self.parent)
        self.config.local['publication']['branch'] = 'other'
        execute = Mock()
        self.assertEqual(auto_dashboard.run(self.config, execute)['status'], 'blocked')
        execute.assert_not_called()
        self.config.local['publication'] = DESTINATION.copy()

        def retry():
            self.assertEqual(self.tip(), commit)
            return dashboard_fixture.unchanged()

        result = auto_dashboard.run(self.config, retry)
        self.assertEqual(result['publication']['commit'], commit)
        self.assertFalse(self.intent.exists())

    def test_interrupted_delivery_rechecks_receipts_before_any_more_jobs(self):
        with patch.object(publish_git, 'deliver', side_effect=KeyboardInterrupt), self.assertRaises(KeyboardInterrupt):
            auto_dashboard.run(self.config, self.apply)
        receipt = self.root/'results/functions'/('a'*64+'.json')
        receipt.write_text('{}')
        execute = Mock()
        result = auto_dashboard.run(self.config, execute)
        execute.assert_not_called()
        self.assertEqual(result['status'], 'blocked')
        self.assertIn('changed receipt', result['publication']['reason'])
        self.assertEqual(self.tip(), self.parent)
