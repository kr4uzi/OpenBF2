"""Applying commands refresh only changed production evidence, also across restarts."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import auto_dashboard as dashboard
from recon import progress, progress_inventory, progress_pages


PROGRAM = dashboard.PROGRAM


def unchanged():
    return dict(status='current')


class DashboardUpdate(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.mapping = self.root/'targets'/PROGRAM/'build.json'
        self.mapping.parent.mkdir(parents=True)
        self.mapping.write_text('{}')
        self.source = self.root/'src/example.cpp'
        self.source.parent.mkdir()
        self.intent = self.root/dashboard.INTENT
        self.data = self.root/progress.DATA
        self.page = self.data.parent/'example.md'
        self.readme = self.root/'README.md'
        self.readme.write_text('Outside\n'+progress.START+'\nold\n'+progress.END+'\n')
        self.data.parent.mkdir(parents=True)
        self.data.write_text(progress.encode({PROGRAM: {'day': 'old'}}, {}))

        # Exercise real progress.run rendering, change detection and publication.
        # Keep the evidence synthetic and entirely inside the temporary checkout.
        self.start(progress_inventory, 'inventory', return_value=[dict(program=PROGRAM)])
        self.start(progress, 'validate', return_value=None)
        self.start(progress_pages, 'generate', side_effect=lambda _, records, images:
                   ({'example.md': records[PROGRAM]['day']}, records[PROGRAM]['day']))
        self.measure = self.start(progress, 'refresh', return_value=({'day': 'new'}, ['compiler']))
        self.build = self.start(dashboard.build, 'build', return_value=dict(units=[dict(status='cached')]))
        progress.run(self.config, dashboard._options())

    def start(self, obj, attr, **kw):
        mock = patch.object(obj, attr, **kw)
        self.addCleanup(mock.stop)
        return mock.start()

    def apply(self):
        self.assertTrue(self.intent.is_file())
        self.source.write_text('int example;')
        return dict(status='published', count=1)

    def test_no_build_for_unchanged_production_or_receipts(self):
        def receipts():
            (self.root/'state/queue.json').write_text('{}')
            return unchanged()

        self.assertEqual(dashboard.run(self.config, receipts), unchanged())
        self.assertFalse(self.intent.exists())
        self.build.assert_not_called()
        self.measure.assert_not_called()

    def test_parallel_installation_still_blocks_measurement_on_failed_group(self):
        self.config.compile_workers = 3

        def installed(config, program, *, unchanged):
            self.assertIs(config, self.config)
            self.assertEqual(program, PROGRAM)
            self.assertTrue(unchanged())
            self.source.write_text('int changed;')
            self.assertFalse(unchanged())
            return dict(units=[dict(unit='33:42', status='failed')])

        with patch.object(dashboard.auto_build, 'installed', side_effect=installed):
            result = dashboard.run(self.config, self.apply)
        self.assertEqual(result['dashboard']['status'], 'blocked')
        self.assertTrue(self.intent.exists())
        self.build.assert_not_called()
        self.measure.assert_not_called()

    def test_complete_ordinary_build_and_measure_for_production_change(self):
        result = dashboard.run(self.config, self.apply)
        self.assertEqual(result['status'], 'published')
        self.assertEqual(result['count'], 1)
        self.assertEqual(result['dashboard']['status'], 'refreshed')
        self.assertIn(progress.DATA, result['dashboard']['changed'])
        self.assertEqual(result['dashboard']['retained_studies'], ['compiler'])
        self.build.assert_called_once_with(self.config, PROGRAM)
        self.assertEqual(self.measure.call_args.args[3], None)
        self.assertEqual(self.page.read_text(), 'new')
        self.assertIn('Outside\n', self.readme.read_text())
        self.assertFalse(self.intent.exists())
        self.assertEqual(dashboard.run(self.config, self.apply)['status'], 'published')
        self.build.assert_called_once()

    def test_mapping_only_change_restores_original_callback_status(self):
        def partial():
            self.mapping.write_text('{"edited":true}')
            return dict(status='blocked', reason='unrelated work')

        result = dashboard.run(self.config, partial)
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual(result['reason'], 'unrelated work')
        self.assertEqual(result['dashboard']['status'], 'refreshed')
        self.build.assert_called_once()

    def test_interrupted_production_keeps_original_input_digest(self):
        def stop():
            self.apply()
            raise KeyboardInterrupt

        with self.assertRaises(KeyboardInterrupt):
            dashboard.run(self.config, stop)
        self.assertTrue(self.intent.is_file())
        self.build.assert_not_called()
        result = dashboard.run(self.config, unchanged)
        self.assertEqual(result['dashboard']['status'], 'refreshed')
        self.assertFalse(self.intent.exists())

    def test_failed_build_blocks_refresh_but_noop_retry_recovers(self):
        self.build.return_value = dict(units=[dict(unit='33:1', status='failed')])
        result = dashboard.run(self.config, self.apply)
        self.assertEqual(result['status'], 'blocked')
        self.assertIn('33:1', result['dashboard']['reason'])
        self.assertEqual(result['count'], 1)
        self.measure.assert_not_called()
        self.assertTrue(self.intent.is_file())
        self.build.return_value = dict(units=[])
        self.assertEqual(dashboard.run(self.config, unchanged)['dashboard']['status'], 'refreshed')
        self.assertFalse(self.intent.exists())

    def interrupted_render(self):
        write = dashboard.atomic_bytes

        def stop(path, data):
            write(path, data)
            if path == self.data:
                raise KeyboardInterrupt

        with patch.object(dashboard, 'atomic_bytes', side_effect=stop), self.assertRaises(KeyboardInterrupt):
            dashboard.run(self.config, self.apply)
        self.assertEqual(json.loads(self.data.read_bytes())['records'][PROGRAM]['day'], 'new')
        self.assertEqual(self.page.read_text(), 'old')

    def test_resume_render_without_rebuilding_or_overwriting_unrelated_text(self):
        self.interrupted_render()
        self.readme.write_text('User text\n'+self.readme.read_text())
        result = dashboard.run(self.config, unchanged)
        self.assertEqual(result['dashboard']['status'], 'recovered')
        self.assertIn('User text\n', self.readme.read_text())
        self.assertIn('\nnew\n', self.readme.read_text())
        self.assertEqual(self.page.read_text(), 'new')
        self.build.assert_called_once()
        self.measure.assert_called_once()
        self.assertFalse(self.intent.exists())

    def test_interrupted_render_refuses_conflicting_edit(self):
        self.interrupted_render()
        self.page.write_text('user edit')
        execute = Mock()
        result = dashboard.run(self.config, execute)
        execute.assert_not_called()
        self.assertEqual(result['status'], 'blocked')
        self.assertTrue(self.intent.is_file())
        self.assertEqual(self.page.read_text(), 'user edit')

    def test_resume_before_first_dashboard_write_remeasures(self):
        with patch.object(dashboard, 'atomic_bytes', side_effect=KeyboardInterrupt), self.assertRaises(KeyboardInterrupt):
            dashboard.run(self.config, self.apply)
        self.assertEqual(json.loads(self.data.read_bytes())['records'][PROGRAM]['day'], 'old')
        result = dashboard.run(self.config, unchanged)
        self.assertEqual(result['dashboard']['status'], 'refreshed')
        self.assertEqual(self.measure.call_count, 2)
        self.assertEqual(self.page.read_text(), 'new')

    def test_production_changes_during_measurement_need_new_build(self):
        def changed(*args):
            self.source.write_text('int changed;')
            return dict(day='new'), []

        self.measure.side_effect = changed
        result = dashboard.run(self.config, self.apply)
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual(self.page.read_text(), 'old')
        self.measure.side_effect = None
        self.assertEqual(dashboard.run(self.config, unchanged)['dashboard']['status'], 'refreshed')
        self.assertEqual(self.build.call_count, 2)

    def test_readme_edit_after_rendering_is_not_lost(self):
        write = dashboard.atomic_bytes

        def edit(path, data):
            write(path, data)
            if path == self.data:
                self.readme.write_text('User edit\n'+self.readme.read_text())

        with patch.object(dashboard, 'atomic_bytes', side_effect=edit):
            result = dashboard.run(self.config, self.apply)
        self.assertEqual(result['status'], 'blocked')
        self.assertIn('User edit\n', self.readme.read_text())
        self.assertIn('\nold\n', self.readme.read_text())
        self.assertEqual(dashboard.run(self.config, unchanged)['dashboard']['status'], 'recovered')
        self.assertIn('User edit\n', self.readme.read_text())
        self.assertIn('\nnew\n', self.readme.read_text())

    def test_preflight_respects_edited_pages_and_readme_block(self):
        execute = Mock()
        for path in (self.page, self.readme):
            old = path.read_bytes()
            path.write_bytes(old.replace(b'old', b'edited'))
            result = dashboard.run(self.config, execute)
            self.assertEqual(result['status'], 'blocked')
            self.assertIn(path.name, result['dashboard']['reason'])
            self.assertIn(b'edited', path.read_bytes())
            path.write_bytes(old)
        execute.assert_not_called()
        self.assertFalse(self.intent.exists())

    def test_edited_during_measurement(self):
        def changed(*args):
            self.page.write_text('edited')
            return dict(day='new'), []

        self.measure.side_effect = changed
        result = dashboard.run(self.config, self.apply)
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual(self.page.read_text(), 'edited')
        self.assertTrue(self.intent.is_file())
        self.assertEqual(json.loads(self.data.read_bytes())['records'][PROGRAM]['day'], 'old')

    def test_malformed_and_linked_intents_block_before_applying(self):
        self.intent.parent.mkdir()
        self.intent.write_text('[]')
        execute = Mock()
        self.assertEqual(dashboard.run(self.config, execute)['status'], 'blocked')
        self.intent.unlink()
        self.intent.symlink_to(self.source)
        self.assertEqual(dashboard.run(self.config, execute)['status'], 'blocked')
        execute.assert_not_called()

    def test_incomplete_installation_is_never_measured(self):
        receipt = self.root/'results/headers/pending.json'
        receipt.parent.mkdir(parents=True)
        receipt.write_text(json.dumps(dict(version=2, applied=False, units=[{}])))
        result = dashboard.run(self.config, self.apply)
        self.assertEqual(result['status'], 'blocked')
        self.assertIn('pending', result['dashboard']['reason'])
        self.build.assert_not_called()
        self.assertTrue(self.intent.exists())
        receipt.write_text(json.dumps(dict(version=2, applied=True, units=[{}])))
        self.assertEqual(dashboard.run(self.config, unchanged)['dashboard']['status'], 'refreshed')
