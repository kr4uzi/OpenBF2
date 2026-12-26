"""Production promotion with an invented original, offline compiler and disposable repository."""
from unittest.mock import patch

from match import ELF
from recon import auto, auto_analysis, auto_plan, auto_publish, build, comparison, journal, loop
from recon.config import ReconError
from recon.util import atomic_json, digest
from support import git
from test_loop import LoopFixture


class AutoPublish(LoopFixture):
    def setUp(self):
        super().setUp()
        self.enterContext(patch.object(auto_plan, 'PROGRAM', 'test'))
        self.sid, self.unit = self.task['symbol'], self.task['unit']
        self.profile.update(kit='kit', judge_sha256=build.judge_hash())
        self.path = self.root/'targets/test/build.json'
        self.desc = auto.read(self.path)
        self.desc['defaults']['c++'] = 'selected'
        self.desc['option_sets']['selected'] = self.profile['spec']
        atomic_json(self.path, self.desc)
        atomic_json(self.root/'profile.json', {})
        self.commit_source()
        self.queue = auto_plan.folder(self.config)
        tree = self.queue/'current'
        (tree/'src').mkdir(parents=True)
        self.proposal = tree/'src/unit.cpp'
        self.proposal.write_text('// isolated only\n'+self.source.read_text().replace('first(0)', 'first(7)'))
        (tree/'src/types.h').write_bytes(self.header.read_bytes())
        atomic_json(tree/'targets/test/build.json', self.desc)
        image = ELF.read(self.original)
        symbol = image.function('f')
        item = dict(unit=self.unit, symbol=self.sid, address=symbol.value, size=symbol.size)
        self.plan = dict(version=1, description=self.desc, units={self.unit: 'src/unit.cpp'},
                         profile=dict(self.profile, status='candidate', fingerprint='isolated'),
                         pilot=[], remainder=[item])
        self.rows = auto_plan.measure(self.config, self.plan, image, tree, [item])
        self.assertEqual(self.rows[self.sid]['state'], 'exact')
        base = dict(plan=digest(self.plan), results=self.rows)
        self.state = dict(baseline=digest(base), snapshot=digest(base),
                          files=comparison.source_inputs(tree), finished={})
        atomic_json(self.queue/'plan.json', self.plan)
        atomic_json(self.queue/'baseline.json', base)
        atomic_json(self.queue/'run.json', self.state)
        atomic_json(self.queue/'checks'/(digest(base)+'.json'), base)
        self.before = self.source.read_bytes()
        self.enterContext(patch.object(loop.workers, 'run', side_effect=AssertionError('unexpected worker call')))

    def commit_source(self):
        git(self.root, 'add', 'src', 'targets')
        git(self.root, 'commit', '-qm', 'temporary fixture mapping')

    def promote(self, **kwargs):
        with journal.run_lock(self.root):
            return auto_publish.run(self.config, profile='profile.json', publish=True, **kwargs)

    def test_unit_scheduling_hints_preserve_the_isolated_replay(self):
        rows = auto.checkpoint(self.config, self.plan, ELF.read(self.original), self.state, self.rows)
        self.assertEqual(rows, self.rows)
        hint = auto.read(self.queue/'run.json')['unit_counts'][self.unit]
        self.assertEqual(hint['object_sha256'], rows[self.sid]['object_sha256'])
        self.assertIn('different', hint['counts'])
        self.assertEqual(self.promote()['published'], 1)

    def test_queue_rechecks_both_pins_after_an_identical_original(self):
        with auto_analysis.batch():
            auto_publish._queue(self.config, self.queue, self.state)
            with patch.object(build, 'judge_hash', return_value='different'):
                with self.assertRaisesRegex(ReconError, 'changed automatic queue original or judge'):
                    auto_publish._queue(self.config, self.queue, self.state)
            plan = dict(self.plan, profile=dict(self.plan['profile'], program_sha256='0'*64))
            base = dict(plan=digest(plan), results=self.rows)
            atomic_json(self.queue/'plan.json', plan)
            atomic_json(self.queue/'baseline.json', base)
            with self.assertRaisesRegex(ReconError, 'changed automatic queue original or judge'):
                auto_publish._queue(self.config, self.queue, dict(baseline=digest(base)))

    def test_preflight_and_promotion(self):
        self.config.extended_queue = True
        self.queue.rename(auto_plan.folder(self.config))
        with patch.object(comparison.Unit, 'measure', side_effect=AssertionError('unexpected build')):
            report = auto_publish.run(self.config, profile='profile.json')
        self.assertEqual((report['queue'], report['mapped'], report['published']), ('auto-next', 1, 0))
        self.assertEqual(self.source.read_bytes(), self.before)
        result = self.promote(symbols=[self.sid])
        self.assertEqual(result['published'], 1, result)
        self.assertEqual(self.source.read_bytes(), self.before.replace(b'first(0)', b'first(7)'))
        receipt = self.root/result['rows'][self.sid]['receipt']
        record = auto.read(receipt)
        self.assertEqual(record['identity']['symbol'], self.sid)
        self.assertEqual(record['profile']['status'], 'validated')
        self.assertEqual(record['after']['state'], 'exact')
        self.assertNotEqual(record['after']['source_sha256'], self.rows[self.sid]['source_sha256'])
        self.assertEqual(self.promote()['current'], 1)
        self.assertEqual(auto.read(receipt), record)

    def test_missing_profile_mapping_and_wrong_settings(self):
        self.assertEqual(self.promote(symbols=[])['candidates'], 0)
        with self.assertRaisesRegex(ReconError, 'unknown'):
            self.promote(symbols=['999:91'])
        self.profile['status'] = 'candidate'
        self.assertIn('validated', self.promote()['reason'])
        self.profile['status'] = 'validated'
        (self.root/'profile.json').unlink()
        self.assertIn('missing production profile', self.promote()['reason'])
        atomic_json(self.root/'profile.json', {})
        self.desc['option_sets']['selected']['options'] = ['-O0']
        atomic_json(self.path, self.desc)
        self.assertIn('settings', self.promote()['reason'])
        self.path.unlink()
        self.assertEqual(self.promote()['reason'], 'missing production build mapping')
        self.assertEqual(self.source.read_bytes(), self.before)

    def test_both_sides_of_publication_recover(self):
        with patch.object(journal, 'generated', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.promote()
        self.assertEqual(self.source.read_bytes(), self.before)
        with patch.object(loop, 'finish', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.promote()
        self.assertIn('first(7)', self.source.read_text())
        self.assertFalse((self.root/'results/functions').exists())
        result = self.promote()
        self.assertEqual(result['published'], 1, result)
        self.assertIn('after', auto.read(self.root/result['rows'][self.sid]['receipt']))

    def test_changed_production_evidence_blocks_receipt(self):
        with patch.object(loop, 'finish', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.promote()
        self.profile['fingerprint'] = 'different'
        self.assertIn('pending production', self.promote()['reason'])
        self.assertFalse((self.root/'results/functions').exists())

    def test_missing_checkpoint_and_pending_integrations(self):
        for field in ('snapshot', 'pending', 'pending_type'):
            with self.subTest(field=field):
                state = dict(self.state)
                if field == 'snapshot':
                    del state[field]
                else:
                    state[field] = {'symbol': self.sid}
                atomic_json(self.queue/'run.json', state)
                result = self.promote()
                self.assertEqual(result['published'], 0)
                self.assertIn('checkpoint', result['reason'])
        self.assertEqual(self.source.read_bytes(), self.before)

    def test_stale_checkpoint_for_one_source(self):
        self.proposal.write_bytes(self.before)
        self.state['files'] = comparison.source_inputs(self.queue/'current')
        atomic_json(self.queue/'run.json', self.state)
        self.assertIn('recheck', self.promote()['reason'])

    def test_exact_in_isolation_only(self):
        # The offline compiler uses the second callee in this production context.
        self.source.write_bytes(b'// second\n'+self.before)
        self.commit_source()
        self.assertIn('production candidate failed', self.promote()['reason'])
        self.assertEqual(self.source.read_bytes(), b'// second\n'+self.before)
        self.assertFalse((self.root/'results/functions').exists())

    def test_checkpoint_claims_must_replay(self):
        row = self.rows[self.sid]
        for verdict in ('unverified', 'exact'):
            row.update(state=verdict, object_sha256='0'*64)
            changed = dict(plan=digest(self.plan), results=self.rows)
            self.state['snapshot'] = digest(changed)
            atomic_json(self.queue/'checks'/(digest(changed)+'.json'), changed)
            atomic_json(self.queue/'run.json', self.state)
            result = self.promote()
            if verdict == 'unverified':
                self.assertEqual(result['candidates'], 0)
            else:
                self.assertIn('did not replay', result['reason'])
        self.assertEqual(self.source.read_bytes(), self.before)
        self.proposal.write_bytes(self.before)
        with self.assertRaisesRegex(ReconError, 'worktree'):
            self.promote()

    def test_previous_receipts_protect_all_facts(self):
        saved = dict(identity=dict(unit=self.unit, program='test', program_sha256=self.profile['program_sha256']),
                     after=dict(facts=['independent layout proof']))
        atomic_json(self.root/'results/functions/prior.json', saved)
        git(self.root, 'add', 'results')
        git(self.root, 'commit', '-qm', 'temporary prior receipt')
        self.assertIn('lost verified facts', self.promote()['reason'])
        self.assertEqual(self.source.read_bytes(), self.before)
