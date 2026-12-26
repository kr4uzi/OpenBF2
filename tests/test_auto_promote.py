"""Bounded admission with invented object files, a private queue and a disposable repository."""
from unittest.mock import patch
from types import SimpleNamespace

from recon import (auto, auto_advance, auto_owners as owners, auto_plan, auto_promote as promote,
                   auto_serialization, build, headers, journal, ownership_profile)
from recon.config import ReconError
from recon.util import atomic_json
from support import git
from test_auto_bootstrap import BootstrapFixture
from test_stream_startup import fixture


class Promotion(BootstrapFixture):
    def setUp(self):
        super().setUp()
        self.key = '5:6'
        self.enterContext(patch.object(owners, 'RUNTIME', '5:1'))
        self.enterContext(patch.object(promote, 'RUNTIME', '5:1'))
        self.profile.update(experiment='1', compiler_sha256='compiler')
        self.selection = self.enterContext(patch.object(ownership_profile, 'select', return_value=self.profile))
        self.enterContext(patch.object(promote, '_registered', return_value={self.key: 'src/MemStream.cpp'}))
        self.folder = auto_plan.folder(self.config)
        self.desc = auto.read(self.folder/'plan.json')['description']
        del self.desc['units'][self.key]
        atomic_json(self.root/self.mapping, self.desc)
        git(self.root, 'add', self.mapping)
        git(self.root, 'commit', '-qm', 'register startup provider')
        self.start = self.compiles

    def check(self, apply=True, **kwargs):
        with journal.run_lock(self.root):
            return promote.run(self.config, publish=apply, study=dict(status='validated', winner='1'), **kwargs)

    def test_early_admission_needs_a_checked_header_and_registered_source(self):
        with patch.object(promote.auto_coverage, 'providers', side_effect=AssertionError):
            self.assertEqual(self.check(shared_only=True)['status'], 'current')
            with patch.object(promote.auto_reconcile, 'shared_header', return_value=True):
                with patch.object(promote, '_registered', return_value={}):
                    self.assertEqual(self.check(shared_only=True)['status'], 'current')
                self.assertEqual(self.compiles, self.start)
                self.assertEqual(self.check(shared_only=True)['status'], 'published')
                self.assertEqual(self.check(shared_only=True)['status'], 'current')

    def test_joint_conflict_replays_first_file_alone_and_never_masks_integrity_errors(self):
        live, desc = {'a': b'1', 'b': b'2'}, dict(units={'a': {}, 'b': {}})
        first = ({'a': b'1'}, dict(units={'a': {}}))
        details = {'a': {}, 'b': {}}
        accepted = {'a': 1, 'b': 2}
        args = self.config, None, {}, live, desc, accepted, self.profile, details
        with patch.object(promote, 'replay', side_effect=[
                ReconError('owner: conflicting joint object evidence'), (['receipt'], {'functions': 1})]) as check:
            result = promote._replay_batch(*args, first)
            self.assertEqual(check.call_args.args[3:6], (*first, {'a': 1}))
            self.assertEqual(result, (*first, {'a': 1}, ['receipt'], {'functions': 1}))
            self.assertEqual(details['b']['status'], 'deferred')
        for message, fallback in [('owner: conflicting joint object evidence', None),
                                  ('owner: production object changed under new headers', first)]:
            with patch.object(promote, 'replay', side_effect=ReconError(message)) as check:
                with self.assertRaisesRegex(ReconError, message):
                    promote._replay_batch(*args, fallback)
                check.assert_called_once()

        unstable = ReconError('owner: different partial objects from identical inputs')
        details['a']['unstable_objects'] = ['one', 'two']
        with patch.object(promote, 'replay', side_effect=unstable) as check:
            with self.assertRaisesRegex(ReconError, 'different partial objects'):
                promote._replay_batch(*args, first)
            check.assert_called_once()

    def test_dead_comparison_process_blocks_the_build(self):
        from concurrent.futures.process import BrokenProcessPool
        with patch('concurrent.futures.ProcessPoolExecutor', side_effect=BrokenProcessPool()):
            with self.assertRaisesRegex(ReconError, 'production comparison process failed'):
                promote._measure_pair(SimpleNamespace(compile_workers=2), None, [], {}, {})

    def test_incremental_replay_still_compiles_and_checks_the_new_owner(self):
        from recon.auto_incremental import ProductionObjects
        # Exercise a proposal that does not introduce a new include directory.
        (self.root/'src').mkdir()
        (self.root/'src/Other.h').write_text('extern int other;\n')
        git(self.root, 'add', 'src/Other.h')
        git(self.root, 'commit', '-qm', 'existing source directory')
        self.config.production_objects = ProductionObjects()
        self.config.production_replay = {}
        counts = []
        self.config.production_counts = lambda *event: counts.append(event)
        self.assertEqual(self.check(False)['status'], 'verified')
        result = self.check()
        self.assertEqual(result['status'], 'published', result)
        self.assertEqual(result['joint']['complete'], 1)
        self.assertEqual(self.compiles-self.start, 4)
        self.assertEqual(counts, [('baseline', 1, 0), ('proposal', 1, 1)]*2)
        self.assertEqual(set(self.config.production_replay['checks']), {self.key})

    def test_preview_replay_publication_and_idempotence(self):
        self.config.production_replay = {}
        report = self.check(False)
        self.assertEqual(report['status'], 'verified', report)
        self.assertEqual(report['owners'][self.key]['trials'][0]['new_matches'], {})
        self.assertEqual(self.compiles-self.start, 2)
        self.assertFalse((self.root/'src').exists())
        self.assertFalse((self.root/'results').exists())
        result = self.check()
        self.assertEqual(result['status'], 'published', result)
        self.assertEqual(result['joint']['complete'], 1)
        self.assertEqual(set(self.config.production_replay['checks']), {self.key})
        self.assertEqual(result['accepted'], [self.key])
        self.assertEqual(self.compiles-self.start, 4)
        desc = auto.read(self.root/self.mapping)
        self.assertEqual(desc['units'][self.key]['runtime'], '5:1')
        self.assertEqual(auto_advance._changes(self.config, desc), [])
        (_, receipt), = headers.accepted_units(self.root)
        self.assertIn('unit complete', receipt['after']['facts'])
        self.assertEqual(receipt['runtime']['unit'], '5:1')
        self.assertEqual(self.check()['status'], 'current')
        self.assertEqual(self.check(unit=self.key)['deferred'], {self.key: 'already mapped'})
        self.assertEqual(self.compiles-self.start, 4)

    def test_trial_reports_individual_gains_against_the_frozen_queue(self):
        owner, = owners.candidates(self.config)
        owner.rows['5:7'] = dict(owner.rows['5:7'], state='different')
        with patch.object(owners, 'candidates', return_value=[owner]), patch.object(owner, 'verify'):
            result = self.check(False, unit=self.key)
        self.assertEqual(result['owners'][self.key]['trials'][0]['new_matches'], {'5:7': 66})
        self.assertFalse((self.root/'src').exists())

    def test_provisional_data_body_can_request_a_unit_trial_without_match_credit(self):
        owner, = owners.candidates(self.config)
        for row in owner.rows.values():
            row['state'] = 'different'
        self.assertEqual(owner.exact, 0)
        def selection():
            return promote._select(self.config, {self.key: owner}, {self.key}, {}, self.desc, 1, None, 1, None)
        self.assertFalse(selection()[0])
        symbol = next(iter(owner.items))
        evidence = dict(candidate='a'*64, context='b'*64, report='c'*64, percentage=100, state='unverified')
        owner.state['finished'] = {symbol: dict(status='parked', runs=[dict(evidence=[evidence])],
            best=dict(evidence, diagnostics='uninitialised data: requires unit verification'))}
        (selected, _), = selection()[0]
        self.assertIs(selected, owner)
        self.assertEqual(owner.exact, 0)
        self.assertFalse((self.root/'src').exists())
        self.assertFalse((self.root/'results').exists())

    def test_serialization_blocker_tracks_the_extra_production_dependency(self):
        owner, = owners.candidates(self.config)
        owner.plan['units'][self.key] = auto_serialization.MAP

        def select(live):
            ready, _ = promote._select(self.config, {self.key: owner}, {self.key}, live,
                                       self.desc, 1, None, 1, None)
            return ready

        live = {auto_serialization.DEBUG: b'original'}
        (_, blocked), = select(live)
        atomic_json(blocked, {})
        self.assertFalse(select(live | {'src/Unrelated.h': b'changed'}))
        self.assertTrue(select({auto_serialization.DEBUG: b'changed'}))
        self.assertTrue(select({}))

    def test_new_headers_before_queue_ratio_then_closure_and_key(self):
        live = {'src/X.h': b'same', 'src/Y.h': b'different'}

        def candidate(key, headers, exact):
            path = 'src/F'+key[-1]+'.cpp'
            deps = {('/checkout/'+p): dict(path='/checkout/'+p, sha256=pin)
                    for p, pin in owners.hashes({path: b'source', **headers}).items()}
            if 'src/Y.h' in headers:
                deps['/checkout/src/./Y.h'] = deps['/checkout/src/Y.h']
            deps['/usr/include/kit.h'] = 'kit'
            return SimpleNamespace(key=key, path=path, checkpoint=key, plan={}, items=range(4),
                                   dependencies=deps, exact=exact)

        same = {'src/X.h': b'same'}
        changed = {'src/Y.h': b'different\n'}
        missing = {'src/Z.h': b'new'}
        queue = [candidate('5:2', changed | missing, 4), candidate('5:3', changed, 3),
                 candidate('5:4', missing, 2), candidate('5:5', same, 1),
                 candidate('5:6', same | missing, 3), candidate('5:7', missing, 3)]
        entries = {o.key: o for o in queue}

        def select(unit=None, proof=None):
            ready, _ = promote._select(self.config, entries, entries, live, self.desc, len(entries), unit, 1, proof)
            return [o.key for o, _ in ready]

        self.assertEqual(select(), ['5:5', '5:3', '5:7', '5:6', '5:4', '5:2'])
        self.assertEqual(select(unit='5:2'), ['5:2'])
        order = ['5:2', '5:5']
        self.assertEqual(select(proof=dict(order=order, owners={k: k for k in order})), order)

    def test_only_a_changed_foreign_mapping_retries_a_dependent_blocker(self):
        owner, = owners.candidates(self.config)
        provider = '5:8'

        def blocked(*args, **kwargs):
            args[-1]['trials'] = [dict(state='failed'), dict(foreign_literals=[dict(owner=provider)])]
            raise ReconError('no complete, regression-free owner')

        def select(units):
            ready, _ = promote._select(self.config, {self.key: owner}, {self.key}, {}, dict(units=units),
                                       1, None, 1, None)
            return ready

        (_, path), = select({})
        mapped = {provider: dict(kind='source', source='src/Provider.cpp')}
        other = {'5:9': dict(source='src/Other.cpp')}
        with patch.object(owners, 'attempt', side_effect=blocked):
            self.assertEqual(self.check()['status'], 'blocked')
            self.assertFalse(select(other))
            self.assertTrue(select(mapped))
            # The provider is present on this second failed trial.
            with patch.object(build, 'validate_description', return_value=dict(units=mapped)):
                self.assertEqual(self.check()['status'], 'blocked')
        self.assertFalse(select(mapped | other))
        self.assertTrue(select({provider: dict(source='src/New.cpp')}))
        self.assertTrue(select({}))
        # Old cache records include the diagnostic without any mapping pins.
        atomic_json(path, dict(trials=[dict(foreign_literals=[dict(owner=provider)])]))
        self.assertFalse(select(other))
        self.assertTrue(select(mapped))

    def test_cache_reproducible_source_diagnostics_only(self):
        with patch.object(owners, 'attempt') as attempt:
            for reason in ('build_host: SSH exit 255: disconnected', 'compiler exit 137 killed',
                           'compiler exit 1 disk full', 'compiler exit 1 src/F.cpp:12: error: missing field'):
                attempt.side_effect = owners.comparison.CompileError(self.key+' '+reason)
                result = self.check()
                self.assertEqual(result['status'], 'blocked')
                self.assertEqual(result.get('local_rejections', False), ': error:' in reason)
            self.assertEqual(self.check()['status'], 'current')
            self.assertEqual(attempt.call_count, 4)

    def test_stack_padding_rejection_is_local_and_never_credits_the_owner(self):
        from recon import auto_source_quality
        with patch.object(owners, 'attempt', side_effect=lambda *a, **k:
                          auto_source_quality.marked(b'/* recon:s */ { char buf[320]; } /* end:s */')) as attempt:
            failed = self.check()
            self.assertIn('unused local array', failed['owners'][self.key]['reason'])
            self.assertFalse(failed['accepted'])
            self.assertTrue(auto_advance._allow_workers(failed))
            self.assertEqual(self.check()['status'], 'current')
            self.assertEqual(attempt.call_count, 1)

    def test_only_recorded_owner_rejections_allow_workers(self):
        with patch.object(owners, 'attempt', side_effect=ReconError('no complete, regression-free owner')):
            self.assertNotIn('local_rejections', self.check(False))
            self.assertNotIn('local_rejections', self.check(unit=self.key))
            with patch.object(promote, 'atomic_json', side_effect=OSError('write failed')):
                self.assertNotIn('local_rejections', self.check())
            self.assertTrue(self.check()['local_rejections'])
            self.assertNotIn('local_rejections', self.check())

    def dependency_builds(self, *reports):
        """Give each clean source build its own scan and compiler report."""
        compile_step = build.compile_step.side_effect
        order = iter(reports)
        report = None

        def step(config, kit, command, work):
            nonlocal report
            result = compile_step(config, kit, command, work)
            if command[0] != 'sh':
                if '-E' in command:
                    report = next(order)
                if callable(report):
                    return report(command, work, result)
                (work/'unit.d').write_text('obj: /checkout/src/MemStream.cpp'+report)
            return result

        return patch.object(build, 'compile_step', side_effect=step)

    def test_repeatable_dependency_mismatch_defers_only_this_candidate(self):
        def promote_file():
            return auto_advance.production(self.config, dict(status='validated', winner='1'), True)

        with self.dependency_builds('', ''):
            result = promote_file()
            self.assertTrue(auto_advance._allow_workers(result), result)
            self.assertEqual(result['accepted'], [])
            self.assertEqual(result['owners'][self.key]['dependency_mismatch']['missing'], ['src/X.h'])
            self.assertEqual(promote_file()['status'], 'current')
        self.assertEqual(self.compiles-self.start, 2)
        self.assertFalse((self.root/'src').exists())
        self.assertEqual(auto.read(self.root/self.mapping), self.desc)
        self.assertIsNone(promote.pending(self.root))
        record, = (self.root/'state/owners/blocked').glob('*.json')
        self.assertEqual(auto.read(record)['dependency_mismatch']['unexpected'], [])
        # A newly available same-name header can change include resolution.
        (self.root/'src/new').mkdir(parents=True)
        (self.root/'src/new/X.h').write_text('extern int x;\n')
        git(self.root, 'add', 'src/new/X.h')
        git(self.root, 'commit', '-qm', 'add another header with the same name')
        retried = promote_file()
        self.assertEqual(retried['status'], 'published', retried)

    def test_unexpected_transitive_header_is_a_retry_input(self):
        (self.root/'src').mkdir()
        extra = self.root/'src/Extra.h'
        extra.write_text('extern int y;\n')
        git(self.root, 'add', 'src/Extra.h')
        git(self.root, 'commit', '-qm', 'add transitive header')
        report = ' /checkout/src/X.h /checkout/src/Extra.h'
        with self.dependency_builds(report, report):
            result = self.check()
            mismatch = result['owners'][self.key]['dependency_mismatch']
            self.assertEqual(mismatch['unexpected'], ['src/Extra.h'])
            (self.root/'src/Other.h').write_text('extern int z;\n')
            git(self.root, 'add', 'src/Other.h')
            git(self.root, 'commit', '-qm', 'add unrelated header')
            self.assertEqual(self.check()['status'], 'current')
        extra.write_text('extern int x;\n')
        git(self.root, 'commit', '-qam', 'change transitive header')
        self.assertEqual(self.check()['status'], 'published')

    def test_dependency_drift_or_failed_confirmation_keeps_workers_stopped(self):
        def failed(command, work, result):
            if '-c' in command:
                return SimpleNamespace(returncode=1, stdout='src/MemStream.cpp:1: error: changed')
            return result

        def changed_object(command, work, result):
            (work/'unit.d').write_text('obj: /checkout/src/MemStream.cpp')
            if '-c' in command:
                (work/'unit.o').write_bytes(fixture(different=True)[2].data)
            return result

        def drift(command, work, result):
            if '-c' in command:
                (work/'unit.d').write_text('obj: /checkout/src/MemStream.cpp')
            return result

        for reports in [('', ' /checkout/src/X.h'), ('', changed_object), ('', failed), (drift,)]:
            with self.subTest(reports=reports), self.dependency_builds(*reports):
                result = self.check()
                self.assertEqual(result['status'], 'blocked')
                self.assertFalse(auto_advance._allow_workers(result))
                self.assertFalse(list((self.root/'state/owners/blocked').glob('*.json')))

    def test_dependency_rejection_requires_unchanged_inputs_and_an_automatic_trial(self):
        for options in [dict(apply=False), dict(unit=self.key)]:
            with self.dependency_builds('', ''):
                self.assertNotIn('local_rejections', self.check(**options))
        with self.dependency_builds('', ''), patch.object(promote, '_live',
                side_effect=[promote._live(self.root), {}]):
            result = self.check()
            self.assertIn('changed production inputs', result['reason'])
            self.assertFalse(auto_advance._allow_workers(result))
        self.assertFalse(list((self.root/'state/owners/blocked').glob('*.json')))

    def test_trial_with_an_earlier_staged_owner_does_not_poison_the_cache(self):
        owner, = owners.candidates(self.config)
        deps = {p: dict(path=p, sha256='input') for p in ('/checkout/src/Second.cpp', '/checkout/src/Second.h')}
        other = SimpleNamespace(key='5:8', path='src/Second.cpp', plan={}, rows=owner.rows,
                                checkpoint='second', exact=1, items=range(5), verify=lambda: None, dependencies=deps)
        attempt = owners.attempt

        def fail_second(*args, **kwargs):
            if args[2] is other:
                self.assertIn(self.key, args[4]['units'])
                raise ReconError('no complete, regression-free owner')
            return attempt(*args, **kwargs)

        with patch.object(owners, 'candidates', return_value=[owner, other]), \
                patch.object(promote, '_registered', return_value={o.key: o.path for o in (owner, other)}), \
                patch.object(owners, 'attempt', side_effect=fail_second):
            report = self.check(units=2)
        self.assertEqual(report['status'], 'partial', report)
        self.assertNotIn('local_rejections', report)
        self.assertEqual(report['owners'][other.key]['status'], 'blocked')
        self.assertFalse(list((self.root/'state/owners/blocked').glob('*.json')))

    def test_replay_must_reproduce_the_candidate(self):
        attempt = owners.attempt
        def drift(*args, **kwargs):
            proposal = attempt(*args, **kwargs)
            self.obj = fixture(different=True)[2]
            return proposal
        with patch.object(owners, 'attempt', side_effect=drift):
            result = self.check()
        self.assertEqual(result['status'], 'blocked')
        self.assertIn('incomplete production', result['reason'])
        self.assertFalse((self.root/'src').exists())

    def test_literal_replay_refuses_changed_frozen_object_or_facts(self):
        owner, = owners.candidates(self.config)
        result = {sid: dict(row) for sid, row in owner.rows.items()}
        sid, = result
        old = owner.rows[sid]
        owner.rows[sid] = dict(old, facts=old['facts']+['checks rodata {"name": ".rodata.str1.1+0x1", "size": 2}'])
        image = owners.ELF.read(self.root/'image')
        args = self.config, image, owner, self.profile, None, result
        with patch.object(owners, 'compile_tree', side_effect=AssertionError):
            lost, moves = owners.check_history(*args, False)
        self.assertTrue(lost)
        self.assertFalse(moves)
        with self.assertRaisesRegex(ReconError, 'queue facts'):
            owners.check_history(*args, True)
        owner.rows[sid]['object_sha256'] = 'changed'
        with self.assertRaisesRegex(ReconError, 'queue object'):
            owners.check_history(*args, True)

    def test_moved_literal_evidence_must_reproduce_during_replay(self):
        with patch.object(owners, 'check_history', side_effect=[([], [dict(before=7, after=0)]), ([], [])]):
            report = self.check()
        self.assertEqual(report['status'], 'blocked')
        self.assertIn('independent owner replay differs', report['reason'])
        self.assertFalse((self.root/'src').exists())

    def test_unverified_owner_stays_private_and_does_not_starve_next_pass(self):
        self.obj = fixture(different=True)[2]
        report = self.check()
        self.assertEqual(report['status'], 'blocked')
        self.assertEqual(report['owners'][self.key]['trials'][0]['state'], 'incomplete')
        self.assertFalse((self.root/'src').exists())
        self.assertEqual(self.check()['status'], 'current')
        self.assertEqual(self.compiles-self.start, 1)
        self.assertEqual(self.check(unit=self.key)['status'], 'blocked')
        self.assertEqual(self.compiles-self.start, 2)

    def test_queue_tampering_and_profile_drift(self):
        self.profile['status'] = 'measured'
        self.assertEqual(self.check()['status'], 'blocked')
        self.profile['status'] = 'validated'
        (self.folder/'current/src/X.h').write_text('extern int y;')
        self.assertIn('worktree', self.check()['reason'])
        self.assertEqual(self.compiles-self.start, 0)

    def test_precheck_compiler_and_runtime_before_build(self):
        self.desc['units']['5:1']['input'] = '/other/crtbegin.o'
        with self.assertRaisesRegex(ReconError, 'provider'), patch.object(build, 'build', side_effect=AssertionError):
            owners.compile_tree(self.config, self.root, {}, self.desc, self.profile, {'5:1'})
        self.desc['units']['5:1']['option_set'] = 'unknown'
        with self.assertRaisesRegex(ReconError, 'settings'), patch.object(build, 'build', side_effect=AssertionError):
            owners.compile_tree(self.config, self.root, {}, self.desc, self.profile, {'5:1'})

    def interrupt(self):
        write = journal.generated
        def stop(root, name, data):
            if name == self.mapping:
                raise SystemExit
            write(root, name, data)
        with patch.object(journal, 'generated', side_effect=stop), self.assertRaises(SystemExit):
            self.check()
        self.assertEqual(auto_advance._resume(self.config), 'owners')
        self.assertEqual(self.check(False)['status'], 'blocked')
        with self.assertRaisesRegex(ReconError, 'pending'):
            headers.refuse_pending_header(self.root)

    def test_resume_both_sides_of_mapping(self):
        self.interrupt()
        with patch.object(journal, 'generated_json', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.check()
        self.assertIn(self.key, auto.read(self.root/self.mapping)['units'])
        self.assertEqual(self.check()['status'], 'published')
        self.assertIsNone(auto_advance._resume(self.config))

    def test_foreign_edits_block_resume(self):
        self.interrupt()
        path = self.root/'src/X.h'
        path.write_bytes(b'foreign')
        self.assertEqual(self.check()['status'], 'blocked')
        self.assertEqual(path.read_bytes(), b'foreign')
        self.assertIsNotNone(promote.pending(self.root))

    def test_checked_mapping_prevents_joint_regressions(self):
        row = dict(unit=self.key, state='exact', name='f', address='0x1000', size=4)
        report = dict(ledger=[row], units=[dict(unit=self.key, verdict='complete')],
                      joint=dict(gaps=[], weak_symbols=[], contributions=[], appended_symbols=[]))
        with self.assertRaisesRegex(ReconError, 'lost verified'):
            promote._production({}, report, dict(report, ledger=[]), {})
        report['joint']['gaps'].append(dict(state='open', invalid_claim=True))
        with self.assertRaisesRegex(ReconError, 'conflicting joint'):
            promote._production({}, report, report, {})
        report['joint']['gaps'].clear()
        owner = SimpleNamespace(items={'5:9': dict(address=0x2000, size=4)})
        with self.assertRaisesRegex(ReconError, 'every new body'):
            promote._production({}, report, report, {self.key: owner})

    def test_registered_source_is_stable_under_cleaning_and_comment_only_edits(self):
        owner, = owners.candidates(self.config)
        text = (self.folder/'current'/owner.path).read_bytes()
        self.assertEqual(owner.clean(owner.clean(text)), owner.clean(text))
        self.assertEqual(self.check()['status'], 'published')
        source = self.root/owner.path
        source.write_bytes(text.replace(b'return 1;', b'return 1; /* live comment */'))
        desc = auto.read(self.root/self.mapping)
        self.assertEqual(auto_advance._changes(self.config, desc), [])
        source.write_bytes(text.replace(b'return 1;', b'return 2;'))
        self.assertEqual(auto_advance._changes(self.config, desc), ['5:7'])

    def test_owner_resume_precedes_new_dispatch(self):
        self.interrupt()
        with patch.object(ownership_profile, 'run', return_value=dict(status='validated', winner='1')), \
                patch.object(auto_advance.auto_discover, 'run', side_effect=AssertionError), \
                patch.object(auto_advance.auto_repair, 'run', side_effect=AssertionError):
            result = auto_advance.run(self.config, 1, publish=True)
            self.assertEqual(result['dispatched'], 0)
            self.assertEqual(result['production']['status'], 'published')

    def test_advance_produces_new_owners_without_a_model_call(self):
        with patch.object(auto_advance.auto_publish, 'run', side_effect=AssertionError):
            result = auto_advance.production(self.config, dict(status='validated', winner='1'), True)
        self.assertEqual(result['status'], 'published', result)
        self.assertEqual(result['queues'], {})
        self.assertEqual(auto_advance.production(self.config, dict(status='validated', winner='1'), True)['status'],
                         'current')

    def test_changed_registered_inputs_are_refused_before_installation(self):
        replay = promote.replay
        def change_pin(*args, **kwargs):
            result = replay(*args, **kwargs)
            (self.root/next(iter(self.profile['pins']))).write_text('different calibration source')
            return result
        with patch.object(promote, 'replay', side_effect=change_pin):
            result = self.check()
        self.assertIn('changed production proof', result['reason'])
        self.assertFalse((self.root/'src').exists())
        self.assertIsNone(promote.pending(self.root))
