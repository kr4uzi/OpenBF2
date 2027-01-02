"""A real temporary checkout with invented corpus, compiler, judge and remote results."""
import json
from types import SimpleNamespace
from unittest.mock import patch

from recon import (auto_advance, auto_build, auto_commit, auto_dashboard, auto_supervise, auto_update,
                   bulk, bulk_install, bulk_progress, progress, progress_match, publish_git, usage)
from recon.config import Config, ReconError
from recon.lifetime import CommandInterrupted
from recon.util import atomic_json, file_hash
from support import RootCase, git


EDIT = 'results/bulk/edits/New.cpp.json'
PAGE = 'docs/progress/report.md'
SOURCE = 'src/New.cpp'
HEADER = 'include/new.h'
OLD = 'src/Old.cpp'


class Updates(RootCase):
    def setUp(self):
        super().setUp()
        git(self.root, 'branch', '-M', 'delivery')
        git(self.root, 'config', 'user.name', 'Fixture')
        git(self.root, 'config', 'user.email', 'fixture@example.invalid')
        git(self.root, 'config', 'commit.gpgsign', 'false')
        self.write('recon.local.toml', '[publication]\nremote="sink"\nbranch="delivery"\n'
                   '[run]\nbulk_publish=true\nbulk_publish_min_exact=2\nbulk_publish_max_loss=1\n')
        self.cfg = Config(self.root)
        self.cfg.original = lambda program: self.root/'seed'
        self.settings = self.cfg.data['run']
        self.write(OLD, 'old source\n')
        self.write('README.md', 'Introduction\n'+progress.START+'\nold\n'+progress.END+'\n')
        self.write(PAGE, 'old report\n')
        self.write(progress.DATA, self.page([1, 2]))
        self.write(auto_update.LEDGER, 'address\n0x1\n0x2\n')
        atomic_json(self.root/bulk.INSTALLED, dict(files={OLD: file_hash(self.root/OLD)}))
        atomic_json(self.root/auto_commit.MAPPING, dict(version=1, option_sets={}, defaults={}, units={}))
        git(self.root, 'add', '--', 'src', 'README.md', 'docs', 'results', 'targets')
        git(self.root, 'commit', '-qm', 'Initial source')
        self.parent = self.tip = git(self.root, 'rev-parse', 'HEAD')
        self.start = int(git(self.root, 'log', '-1', '--format=%ct'))
        git(self.root, 'remote', 'add', 'sink', 'unused')
        git(self.root, 'update-ref', 'refs/remotes/sink/delivery', self.parent)
        git(self.root, 'branch', '--set-upstream-to=sink/delivery')
        self.pushes = []
        self.offline = self.interrupt_send = False
        self.local_git = publish_git._git
        self.enterContext(patch.object(publish_git, '_git', side_effect=self.remote))
        self.log = self.enterContext(patch.object(auto_update, 'log'))
        for module in (auto_supervise, bulk_install, bulk):
            self.enterContext(patch.object(module, 'log'))
        self.clock = self.enterContext(patch.object(auto_update, 'time'))
        self.clock.time.return_value = self.start+1
        self.step = self.enterContext(patch.object(auto_advance, 'run', return_value=dict(
            study=dict(status='validated'), bulk=dict(status='progress', jobs=0))))
        self.enterContext(patch.object(bulk, 'totals', return_value=(100, 400)))
        self.corpus = self.enterContext(patch.object(bulk, 'measure', side_effect=self.measure_corpus))
        self.enterContext(patch.object(bulk_install, 'examine', return_value={
            '1:1': dict(reason='', complete=True, missing=[])}))
        self.enterContext(patch.object(bulk_install.bulk_marks, 'source', return_value={}))
        self.build = self.enterContext(patch.object(bulk_install, 'compile_installed',
                                                   return_value=dict(failed=[], built=1, different=[])))
        self.baseline = self.enterContext(patch.object(auto_build, 'installed', return_value=dict(units=[])))
        self.replay = self.enterContext(patch.object(progress_match, 'measure', side_effect=self.measure_before))
        self.pages = self.enterContext(patch.object(progress, 'run', side_effect=self.render))
        self.before, self.after = [1, 2], [1, 3, 4]
        self.tree = self.root/'state/bulk/tree'
        self.write('state/bulk/tree/'+SOURCE, 'new source\n')
        self.write('state/bulk/tree/'+HEADER, 'new header\n')
        self.write(usage.BATCH, 'open batch')
        self.write('state/usage.jsonl', '')
        self.write('state/jobs/preserved', 'saved request')
        self.pause = self.root/'state/auto/pause'
        self.grow([1, 3, 4])

    def write(self, name, text):
        path = self.root/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def grow(self, addresses):
        self.addresses = addresses
        self.write(auto_update.LEDGER, 'address\n'+''.join(hex(a)+'\n' for a in addresses))
        atomic_json(self.root/EDIT, dict(version=1, edits=[dict(old='old', new='new')]))

    def remote(self, root, command, *args, **options):
        if command not in ('ls-remote', 'push'):
            return self.local_git(root, command, *args, **options)
        self.assertTrue(options['network'])
        if command == 'ls-remote':
            self.assertEqual(args[-2:], ('sink', 'refs/heads/delivery'))
            return (self.tip+'\trefs/heads/delivery\n').encode()
        self.assertIn('--no-force', args)
        self.assertIn('--no-follow-tags', args)
        commit = git(root, 'rev-parse', 'HEAD')
        self.assertEqual(args[-2:], ('sink', commit+':refs/heads/delivery'))
        self.pushes.append(commit)
        if self.offline:
            raise ReconError('delivery offline')
        self.tip = commit
        if self.interrupt_send:
            raise CommandInterrupted()
        return b''

    def measure_corpus(self, view):
        self.assertFalse((self.root/auto_commit.INTENT).exists())
        self.assertFalse((self.root/auto_dashboard.INTENT).exists())
        self.assertTrue((self.root/EDIT).exists())
        self.assertEqual((self.root/usage.BATCH).read_text(), 'open batch')
        sets = dict(cpp=dict(kit='fixture', compiler='cc', options=[], includes=['src']))
        corpus = SimpleNamespace(root=self.tree, config=view, profile=dict(sets=sets), stale={},
                                 closure=lambda name: [name, HEADER])
        units = dict(one=dict(record='1:1', name=SOURCE, path=SOURCE, origin='reference', set='cpp'))
        self.write('state/bulk/objects/one/unit.o', '')
        builds = dict(one=dict(status='ok', folder=self.root/'state/bulk/objects/one', object_sha256='a'*64))
        scores = dict(one=[['symbol', a, 4, 'exact', 100] for a in self.addresses])
        snapshot = SimpleNamespace(corpus=corpus, units=units, scores=scores, builds=builds, exact=bulk.exact(scores))
        return snapshot, bulk.publish(corpus, units, builds, scores)

    def match(self, ids):
        return dict(program_sha256='b'*64, input='manifest', functions=dict(exact=len(ids)),
                    bytes=dict(exact=4*len(ids)), units=dict(complete=1, failed=0), partial_units=2)

    def page(self, ids):
        return progress.encode({bulk.PROGRAM: dict(match=self.match(ids), judge='c'*64)}, {})

    def capture(self, view, ids):
        symbols = [SimpleNamespace(kind=2, section=1, index=n, table=3, name='f'+str(n), value=n*4, size=4)
                   for n in ids]
        image = SimpleNamespace(symtab=symbols, sections=[None, None])
        ledger = [dict(name=s.name, address=hex(s.value), size=4, state='exact', unit='1:1') for s in symbols]
        view.production_measurement(image, ledger, [[s.value, s.value+4] for s in symbols], self.match(ids))

    def measure_before(self, view, program):
        self.assertEqual(program, bulk.PROGRAM)
        self.capture(view, self.before)
        return self.match(self.before)

    def render(self, view, args, *, publish=None):
        if args.check:
            return dict(changed=[])
        self.assertEqual(args.measure, bulk.PROGRAM)
        self.assertTrue(self.build.called)
        self.capture(view, self.after)
        text = progress.replace((self.root/'README.md').read_text(), 'new progress')
        publish({'README.md': text.encode(), progress.DATA: self.page(self.after).encode(), PAGE: b'new report\n'})
        return dict(changed=[PAGE])

    def supervise(self, passes=1, **options):
        return auto_supervise.run(self.cfg, publish=True, passes=passes, **options)

    def clean(self, expected):
        self.assertEqual(git(self.root, 'rev-parse', 'HEAD'), expected)
        self.assertEqual(git(self.root, 'status', '--porcelain', '--', *publish_git.SCOPE), '')
        self.assertEqual((self.root/usage.BATCH).read_text(), 'open batch')
        self.assertEqual((self.root/'state/jobs/preserved').read_text(), 'saved request')
        self.assertEqual((self.root/'state/usage.jsonl').read_bytes(), b'')

    def test_switch_and_apply_are_both_required(self):
        auto_supervise.run(self.cfg, passes=1)
        self.settings['bulk_publish'] = False
        self.assertNotIn('source_update', self.supervise())
        self.corpus.assert_not_called()
        self.baseline.assert_not_called()
        self.assertFalse((self.root/auto_update.RECORD).exists())
        self.assertFalse(self.pushes)

    def test_schedule_counts_new_addresses_and_never_fires_on_time_alone(self):
        self.grow([1, 2, 3, 3])
        self.clock.time.return_value = self.start+12*3600-1
        self.supervise()
        self.clock.time.return_value += 1
        self.grow([1, 2])
        self.supervise()
        self.corpus.assert_not_called()
        self.grow([1, 2, 3])
        self.assertEqual(self.supervise()['source_update']['status'], 'pushed')
        self.clock.time.return_value += 86400
        self.supervise()
        self.assertEqual(self.corpus.call_count, 1)

    def test_count_trigger_scoped_commit_and_measured_message(self):
        self.write('notes', 'staged')
        git(self.root, 'add', 'notes')
        self.write('notes', 'unstaged')
        report = self.supervise()
        self.assertEqual(report['source_update'], dict(status='pushed', commit=self.tip, exact=3,
                         exact_bytes=12, complete=1, partial=2, gained=2, lost=1, gained_bytes=8, lost_bytes=4))
        self.assertEqual(report['dispatched'], 0)
        self.assertEqual(auto_supervise.status(self.cfg)['source_update'], report['source_update'])
        self.assertEqual(self.pushes, [self.tip])
        self.assertEqual(git(self.root, 'rev-parse', 'HEAD^'), self.parent)
        self.assertEqual(set(git(self.root, 'diff', '--name-only', '--no-renames', self.parent, 'HEAD').splitlines()),
                         {OLD, SOURCE, HEADER, auto_commit.MAPPING, auto_update.LEDGER, auto_update.SUMMARY,
                          EDIT, bulk.INSTALLED, progress.DATA, PAGE, 'README.md'})
        self.assertEqual(git(self.root, 'show', ':notes'), 'staged')
        self.assertEqual((self.root/'notes').read_text(), 'unstaged')
        self.assertTrue((self.root/'README.md').read_text().startswith('Introduction\n'))
        self.assertEqual(git(self.root, 'log', '-1', '--format=%B'), bulk_progress.message(report['source_update']).strip())
        message = ' '.join(git(self.root, 'log', '-1', '--format=%B').split())
        for value in ('3 functions', '12 code bytes', '1 complete unit', '2 partial units',
                      'gained 2 exact functions', 'lost 1 exact function and 4 exact bytes'):
            self.assertIn(value, message)
        self.assertNotIn(':', message)
        self.clean(self.tip)

    def test_fresh_measurement_must_still_qualify_before_installing(self):
        self.addresses = [1, 2]
        with patch.object(bulk_install, 'install') as install:
            report = self.supervise()
            install.assert_not_called()
        self.assertIn('no longer qualifies', report['source_update']['reason'])
        self.build.assert_not_called()
        self.assertFalse(self.pushes)
        self.clean(self.parent)

    def test_loss_despite_a_net_gain_restores_every_path_and_waits_for_new_inputs(self):
        self.settings['bulk_publish_max_loss'] = 0
        report = self.supervise(passes=2)
        self.assertEqual(report['passes'], 2)
        self.assertEqual(report['source_update']['status'], 'rejected')
        self.assertIn('lost 1 exact functions', report['source_update']['reason'])
        self.assertIn('lost 1 exact functions', str(self.log.call_args_list))
        self.clean(self.parent)
        self.clock.time.return_value += 86400
        self.supervise()
        auto_update.resume_corpus(self.cfg)
        self.assertIn('new', (self.root/EDIT).read_text())
        self.supervise()
        self.assertEqual(self.corpus.call_count, 1)
        self.assertFalse(self.pushes)
        self.clean(self.parent)
        self.grow([1, 3, 4, 5])
        self.after = [1, 2, 3]
        self.assertEqual(self.supervise()['source_update']['status'], 'pushed')
        self.clean(self.tip)

    def test_replayed_rejection_cannot_keep_an_idle_supervisor_running(self):
        self.settings['bulk_publish_max_loss'] = 0
        self.supervise()

        def idle(view, *args, **kwargs):
            auto_update.resume_corpus(view)
            return dict(study=dict(status='validated'), bulk=dict(status='idle'))

        self.step.side_effect = idle
        report = self.supervise(passes=3)
        self.assertEqual((report['status'], report['passes']), ('idle', 1))
        self.assertEqual(self.corpus.call_count, 1)
        self.clean(self.parent)

    def test_install_build_measure_render_and_commit_errors_leave_work_available(self):
        def render_failure(*args, **kwargs):
            self.render(*args, **kwargs)
            raise OSError('render failed')

        for hook, reason in (
                (patch.object(bulk_install, 'examine', side_effect=ValueError('install failed')), 'install failed'),
                (patch.object(bulk_install, 'compile_installed', return_value=dict(failed=['1:1'])), 'build failed'),
                (patch.object(progress, 'run', side_effect=RuntimeError('judge failed')), 'judge failed'),
                (patch.object(progress, 'run', side_effect=render_failure), 'render failed'),
                (patch.object(publish_git, 'prepare_update', side_effect=ReconError('commit failed')), 'commit failed'),
                (patch.object(publish_git, 'sync_update', side_effect=ReconError('index failed')), 'index failed')):
            with self.subTest(reason=reason), hook:
                report = auto_update.run(self.cfg)
                self.assertEqual(report['status'], 'failed')
                self.assertIn(reason, report['reason'])
                self.assertIn(reason, str(self.log.call_args))
                self.clean(self.parent)
                self.assertFalse(self.pushes)
        self.assertEqual(self.supervise()['source_update']['status'], 'pushed')

    def test_failure_is_visible_and_does_not_stop_dispatch(self):
        self.build.return_value = dict(failed=['1:1'])
        report = self.supervise(passes=2)
        self.assertEqual((report['status'], report['passes'], self.step.call_count), ('complete', 2, 2))
        self.assertIn('build failed', auto_supervise.status(self.cfg)['source_update']['reason'])
        self.clean(self.parent)

    def test_reject_changed_production_baseline_before_installation(self):
        self.before = [1]
        report = self.supervise()
        self.assertIn('does not reproduce', report['source_update']['reason'])
        self.corpus.assert_not_called()
        self.clean(self.parent)

    def test_safe_point_excludes_active_requests_and_pending_production(self):
        self.cfg.class_service = SimpleNamespace(thread=SimpleNamespace(is_alive=lambda: True))
        self.assertIsNone(auto_update.run(self.cfg))
        del self.cfg.class_service
        self.write(auto_commit.INTENT, 'pending')
        self.assertIsNone(auto_update.run(self.cfg))
        self.corpus.assert_not_called()
        self.assertFalse(self.pushes)

    def test_unrelated_uncommitted_source_and_unexpected_history_are_never_sent(self):
        self.write('src/Extra.cpp', 'unreviewed')
        self.assertEqual(auto_update.run(self.cfg)['status'], 'failed')
        self.assertEqual((self.root/'src/Extra.cpp').read_text(), 'unreviewed')
        git(self.root, 'commit', '-qm', 'Other change', '--allow-empty')
        self.assertIn('ahead', auto_update.run(self.cfg)['reason'])
        self.corpus.assert_not_called()
        self.assertFalse(self.pushes)

    def test_ignored_new_header_is_neither_omitted_from_an_update_nor_left_behind(self):
        self.write('.git/info/exclude', HEADER+'\n')
        report = self.supervise()
        self.assertEqual(report['source_update']['status'], 'failed')
        self.assertIn('missing source update inputs', report['source_update']['reason'])
        self.assertFalse((self.root/HEADER).exists())
        self.assertFalse(self.pushes)
        self.clean(self.parent)

    def test_pending_push_survives_restart_and_does_not_block_the_next_pass(self):
        self.offline = True
        report = self.supervise(passes=2)
        self.assertEqual(report['passes'], 2)
        self.assertEqual(report['source_update']['status'], 'pending')
        self.assertIn('offline', report['source_update']['reason'])
        first, = self.pushes
        self.assertEqual(self.tip, self.parent)
        self.clean(first)
        self.offline = False
        self.supervise()
        self.assertEqual(self.pushes, [first])
        self.grow([1, 3, 4, 5, 6])
        self.write('state/bulk/tree/'+SOURCE, 'more source\n')
        self.after = [1, 4, 5, 6]
        result = self.supervise()['source_update']
        self.assertEqual((result['status'], result['gained'], result['lost']), ('pushed', 2, 1))
        self.assertEqual(self.pushes, [first, self.tip])
        self.assertEqual(git(self.root, 'rev-parse', 'HEAD^'), first)
        self.assertFalse(auto_update.pending(self.cfg))
        self.assertEqual(self.baseline.call_count, 1)
        self.clean(self.tip)

    def test_receipt_delivery_includes_only_the_known_pending_parent(self):
        self.offline = True
        first = self.supervise()['source_update']['commit']
        self.offline = False
        batch, _ = auto_commit.begin(self.cfg)
        self.write(SOURCE, 'accepted source\n')
        with patch.object(batch, 'files', return_value={SOURCE: file_hash(self.root/SOURCE)}), \
                patch.object(auto_commit, 'log'):
            report = batch.finish()
        self.assertEqual(self.pushes, [first, report['commit']])
        self.assertEqual(git(self.root, 'rev-parse', 'HEAD^'), first)
        self.assertFalse(auto_update.pending(self.cfg))
        self.clean(self.tip)

    def test_stale_record_cannot_authorize_an_unrelated_commit(self):
        self.offline = True
        first = self.supervise()['source_update']['commit']
        self.offline = False
        git(self.root, 'commit', '--allow-empty', '-qm', 'Other change')
        self.grow([1, 3, 4, 5, 6])
        self.assertIn('ahead', auto_update.run(self.cfg)['reason'])
        self.assertEqual(self.pushes, [first])

    def test_pause_after_install_restores_and_redoes_the_last_pass_update_only(self):
        def pause(*args):
            self.write('state/auto/pause', '')
            return dict(failed=[])
        self.build.side_effect = pause
        report = self.supervise()
        self.assertEqual((report['status'], report['passes']), ('paused', 1))
        self.clean(self.parent)
        self.pause.unlink()
        self.build.side_effect = None
        report = self.supervise(resume=True)
        self.assertEqual(report['source_update']['status'], 'pushed')
        self.assertEqual((self.step.call_count, self.build.call_count), (1, 2))
        self.clean(self.tip)

    def test_crash_during_render_replays_install_from_committed_source(self):
        def interrupt(*args, **kwargs):
            if args[1].check:
                return dict(changed=[])
            self.render(*args, **kwargs)
            raise CommandInterrupted()
        with patch.object(progress, 'run', side_effect=interrupt), self.assertRaises(CommandInterrupted):
            self.supervise()
        self.assertFalse((self.root/OLD).exists())
        self.assertEqual(self.supervise(resume=True)['source_update']['status'], 'pushed')
        self.assertEqual((self.step.call_count, self.build.call_count), (1, 2))
        self.clean(self.tip)

    def test_partial_installation_can_be_restored_while_paused(self):
        write = bulk_install.atomic_bytes

        def interrupt(path, data):
            write(path, data)
            raise CommandInterrupted()

        with patch.object(bulk_install, 'atomic_bytes', interrupt), self.assertRaises(CommandInterrupted):
            self.supervise()
        self.write('state/auto/pause', '')
        self.assertEqual(self.supervise(resume=True)['status'], 'paused')
        self.clean(self.parent)
        self.build.assert_not_called()
        self.pause.unlink()
        self.assertEqual(self.supervise(resume=True)['source_update']['status'], 'pushed')
        self.assertEqual(self.step.call_count, 1)
        self.clean(self.tip)

    def test_crash_after_ref_attachment_only_synchronizes_and_delivers(self):
        with patch.object(publish_git, 'sync_update', side_effect=CommandInterrupted), self.assertRaises(CommandInterrupted):
            self.supervise()
        attached = git(self.root, 'rev-parse', 'HEAD')
        self.assertNotEqual(attached, self.parent)
        self.assertTrue(git(self.root, 'diff', '--cached', '--name-only'))
        self.assertEqual(self.supervise(resume=True)['source_update']['status'], 'pushed')
        self.assertEqual(self.pushes, [attached])
        self.assertEqual(self.build.call_count, 1)
        self.clean(attached)

    def test_unacknowledged_delivery_is_verified_without_a_second_push(self):
        self.interrupt_send = True
        with self.assertRaises(CommandInterrupted):
            self.supervise()
        self.assertEqual(self.supervise(resume=True)['source_update']['status'], 'pushed')
        self.assertEqual(self.pushes, [self.tip])
        self.assertEqual(self.step.call_count, 1)
        self.clean(self.tip)
