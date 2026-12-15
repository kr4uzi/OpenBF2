"""Exercise accepted source publication end to end using only local repositories."""
import json
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import (auto_advance, auto_commit, auto_dashboard, auto_efficiency, auto_promote, auto_supervise,
                   journal, loop, progress, publish_git)
from recon.config import ReconError
from recon.util import digest, file_hash
from support import git
import test_auto_dashboard as dashboard_fixture


SOURCE = 'src/example.cpp'
DESTINATION = dict(remote='origin', branch='matching')


class PartialProofs(unittest.TestCase):
    def setUp(self):
        program = auto_commit.PROGRAM
        original = digest('original')
        facts = ['unit 33:2 '+original, 'checks function 33:20', 'binding 33:20', 'binding 33:21']
        obj = digest('partial object')
        outputs = {auto_commit.MAPPING: digest('mapping'), SOURCE: digest('partial source'),
                   'src/complete.cpp': digest('complete source')}
        after = dict(state='exact', unit_state='incomplete', facts=facts, facts_sha256=digest(facts),
                     source_sha256=outputs[SOURCE], object_sha256=obj)
        complete = dict(program=program, unit='33:1', symbol='33:10', after=dict(state='exact', unit_state='complete'))
        partial = dict(program=program, program_sha256=original, source=SOURCE, unit='33:2', symbol='33:20',
                       description=outputs[auto_commit.MAPPING], partial={'33:21': 'different'},
                       exact_symbols=['33:20'], after=after)
        self.proof = dict(version=2, applied=True, before={}, outputs=outputs, units=[complete, partial],
                          owners={'33:1': {}, '33:2': {}}, order=['33:1', '33:2'],
                          joint=dict(complete=1, functions=2, objects={'33:1': digest('complete'), '33:2': obj}))

    def name(self, proof):
        return 'results/headers/owners-'+digest(dict(proof, applied=False))+'.json'

    def test_delivery_counts_complete_owners_only_including_recovery(self):
        for partial in ({'33:21': 'different'}, {}):
            with self.subTest(partial=partial):
                self.proof['units'][1]['partial'] = partial
                name = self.name(self.proof)
                expected = self.proof['outputs']
                self.assertEqual(auto_commit._outputs(name, self.proof, {}), expected)
                values = [name.encode()+b'\0', json.dumps(self.proof).encode()]
                delivery = dict(status='pushed', commit='b'*40, sources=[SOURCE, 'src/complete.cpp'])
                with patch.object(publish_git, '_git', side_effect=values*2):
                    self.assertEqual(auto_commit.delivered_owners(None, delivery), ['33:1'])
                    self.assertEqual(auto_commit.delivered_owners(None, delivery, incomplete=True), ['33:2'])

    def test_resealed_inconsistent_partial_cannot_be_delivered(self):
        for change in ('exact', 'duplicate', 'state', 'overlap', 'empty', 'complete', 'discard', 'key',
                       'facts', 'binding', 'count', 'object', 'source', 'mapping', 'order', 'missing', 'stripped'):
            with self.subTest(change=change):
                proof = deepcopy(self.proof)
                row = proof['units'][1]
                if change == 'exact':
                    row['symbol'] = '33:21'
                elif change == 'duplicate':
                    row['exact_symbols'] *= 2
                elif change == 'state':
                    row['partial']['33:21'] = 'exact'
                elif change == 'overlap':
                    row['partial']['33:20'] = 'unverified'
                elif change == 'empty':
                    row['exact_symbols'] = []
                elif change == 'complete':
                    row['after']['unit_state'] = 'complete'
                elif change == 'discard':
                    row['joint_discard'] = {}
                elif change == 'key':
                    row['partial']['bad'] = 'different'
                elif change == 'facts':
                    row['after']['facts_sha256'] = 'stale'
                elif change == 'binding':
                    row['after']['facts'].remove('binding 33:20')
                    row['after']['facts_sha256'] = digest(row['after']['facts'])
                elif change == 'count':
                    proof['joint']['complete'] = 2
                elif change == 'object':
                    proof['joint']['objects']['33:2'] = digest('other object')
                elif change == 'source':
                    row['after']['source_sha256'] = digest('other source')
                elif change == 'mapping':
                    row['description'] = digest('other mapping')
                elif change == 'order':
                    row['exact_symbols'].insert(0, '33:22')
                elif change == 'missing':
                    del row['partial']
                elif change == 'stripped':
                    del row['partial'], row['exact_symbols']
                with self.assertRaisesRegex(ReconError, 'partial'):
                    auto_commit._outputs(self.name(proof), proof, {})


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
        # The producer stopped before accounting. Recovery pushed this commit
        # without another trial. Use its applied receipt, never the dirty copy.
        delivery = result['publication']
        (self.root/result['receipt']).write_text('{}')
        pilot = dict(delivery, status='passed')
        state = dict(version=1, status='blocked', claims={}, dispatched=0,
                     published=[], pilot=pilot, last_push=delivery)
        path = self.root/auto_supervise.RECORD
        auto_supervise._save(path, state)
        original = path.read_bytes()
        self.assertEqual(auto_supervise.status(self.config)['published'], ['33:1'])
        self.assertEqual(auto_efficiency.report(self.config)['accepted_units'], 1)
        self.assertEqual(path.read_bytes(), original)
        self.assertEqual(auto_supervise.published(self.config, dict(state, published=['33:1'])), ['33:1'])
        self.assertEqual(auto_supervise.published(self.config, dict(state, last_push={})), ['33:1'])
        for change in [dict(status='blocked'), dict(commit=self.parent), dict(sources=[SOURCE]),
                       dict(commit='--all'), dict(commit='0'*40)]:
            self.assertFalse(auto_commit.delivered_owners(self.root, delivery | change))

    def test_private_result_never_contacts_remote(self):
        with patch.object(publish_git, '_tip', side_effect=AssertionError):
            result = auto_dashboard.run(self.config, lambda: dict(status='published', accepted=['33:1']))
        self.assertNotIn('publication', result)
        self.assertFalse(self.intent.exists())
        self.assertEqual(self.tip(), self.parent)

    def test_supervisor_unlocks_only_after_recovery_push_to_local_remote(self):
        calls = []

        def advance(view, units, allowance, **kwargs):
            remaining = view.automatic_remaining()
            calls.append((view.publication_pilot, allowance, remaining, self.tip()))
            production = dict(status='current')
            if len(calls) == 1:
                self.assertTrue(view.reserve_automatic_job({}, '3:1'))
                production = self.apply()
            elif not view.publication_pilot:
                for symbol in ('3:2', '3:3', '3:4'):
                    self.assertTrue(view.reserve_automatic_job({}, symbol))
            return dict(status='current', study=dict(status='validated'), production=production,
                        dispatched=remaining)

        # Let Git create and attach the commit. Reject only the bare repository update.
        git(self.remote, 'config', 'receive.hideRefs', 'refs/heads/matching')
        with patch.object(auto_advance, 'run', advance):
            blocked = auto_supervise.run(self.config, limit=4, publish=True)
            self.assertEqual(blocked['status'], 'blocked', blocked)
            self.assertEqual(blocked['pilot']['status'], 'waiting')
            self.assertEqual(blocked['pilot']['used'], 1)
            commit = json.loads(self.intent.read_bytes())['commit']
            self.assertEqual(self.git('rev-parse', 'HEAD'), commit)
            self.assertEqual(self.tip(), self.parent)
            self.assertEqual(calls, [(True, 1, 1, self.parent)])

            git(self.remote, 'config', '--unset', 'receive.hideRefs')
            result = auto_supervise.run(self.config, limit=4, publish=True, resume=True)

        self.assertEqual(result['status'], 'complete', result)
        self.assertEqual(calls[1:], [(True, 1, 0, commit), (False, 3, 3, commit)])
        self.assertEqual(result['dispatched'], 4)
        self.assertEqual(result['pilot']['status'], 'passed')
        self.assertEqual(result['pilot']['commit'], commit)
        self.assertEqual(result['pilot']['sources'], [SOURCE])
        self.assertEqual(result['pilot']['used'], 1)
        self.assertEqual(result['published'], [])
        self.assertEqual(self.tip(), commit)
        self.assertEqual(git(self.remote, 'show', 'matching:'+SOURCE), 'int a;')
        self.assertFalse(self.intent.exists())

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
