"""Offline production history, public dashboard generation and linked-image diagnostics."""
from argparse import Namespace
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
from xml.etree import ElementTree

from recon import progress, progress_images, progress_inventory, progress_match, progress_studies, progress_svg
from recon.util import digest


ROOT = Path(__file__).resolve().parents[1]
PRIMARY = 'sample-program'
DAY = '2025-01-02'


class DashboardTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name).resolve()
        self.original = self.root/'private-original'
        self.original.write_bytes(b'abcd')
        self.config = SimpleNamespace(root=self.root, original=lambda _: self.original, path=lambda p: self.root/p)
        self.row = dict(program=PRIMARY, platform='Linux IA-32', label='sample', bits=32, format='ELF',
                        kind='program', size=4, sha256=sha256(b'abcd').hexdigest(), blocker=None,
                        functions=1, function_symbols_total=1, code_section_bytes=4, code_sections=1,
                        unique_code_bytes=4)
        self.readme = self.root/'README.md'
        self.readme.write_text('Human text\n'+progress.START+'\nold\n'+progress.END+'\nEnd.\n')
        self.args = Namespace(check=False, measure=PRIMARY, manifest=None, image=None)
        self.match = dict(program_sha256=self.row['sha256'], authority='match.all', input='no-source',
                          functions=dict(total=1, todo=1, exact=0, near=0, library=0),
                          units=dict(total=1, complete=0, different=0, unverified=0, failed=0, no_source=1, library=0),
                          joint=dict(state='partial', uncovered=1), vtables=None)
        self.match['bytes'], self.match['heatmap'], self.match['regions'] = progress_match._coverage(
            [dict(address='0x1000', size=4, state='todo')], set(), 256, [(0x1000, 0x1004)])
        self.compiler = None
        for mock in (patch.object(progress_inventory, 'inventory', return_value=[self.row]),
                     patch.object(progress_match, 'measure', return_value=self.match),
                     patch.object(progress_studies, 'collect', side_effect=lambda *_: deepcopy(self.compiler))):
            mock.start()
            self.addCleanup(mock.stop)

    def refresh(self, previous=None, day=DAY):
        return progress.refresh(self.config, self.row, previous, None, day)[0]

    def test_only_one_actual_measurement_per_day_and_no_invented_history(self):
        record = self.refresh()
        self.assertEqual(self.refresh(record), record)
        chart = progress_svg.history(self.row, record)
        self.assertIn('First reading', chart)
        self.assertNotIn('polyline', chart)
        previous = deepcopy(record)
        self.match['input'] = 'manifest'
        self.match['functions'].update(exact=1, todo=0)
        self.match['bytes'], self.match['heatmap'], self.match['regions'] = progress_match._coverage(
            [dict(address='0x1000', size=4, state='exact')], set(), 256, [(0x1000, 0x1004)])
        updated = self.refresh(previous)
        self.assertEqual([p['exact'] for p in updated['history']], [4])
        next_day = self.refresh(previous, '2025-01-09')
        self.assertEqual([p['exact'] for p in next_day['history']], [0, 4])
        chart = progress_svg.history(self.row, next_day)
        self.assertIn('<polyline', chart)
        self.assertIn('+4 bytes', chart)
        self.assertEqual(chart.count('<circle'), 2)
        with self.assertRaises(ValueError):
            self.refresh(next_day, DAY)

    def test_isolated_compiler_evidence_does_not_change_production(self):
        score = dict(symbols=12, exact=12, code_bytes=50, exact_bytes=50)
        self.compiler = dict(settings=4, experiment='1', discovery=score, required=score,
                             holdout=score, status='validated', production_validated=1,
                             evidence_sha256='a'*64)
        first = self.refresh()
        self.assertIn('12 / 12', progress_svg.calibration(first['compiler']))
        self.assertEqual(first['history'][-1]['exact'], 0)
        progress.run(self.config, self.args)
        self.assertNotIn('compiler.svg', self.readme.read_text())
        self.assertIn('compiler.svg', (self.root/f'docs/progress/{PRIMARY}.md').read_text())
        self.compiler = None
        current, retained = progress.refresh(self.config, self.row, first, None, DAY)
        self.assertEqual(current, first)
        self.assertEqual(retained, ['compiler'])

    def test_worker_accounting_shows_last_checked_dashboard_even_without_new_requests(self):
        from recon import auto_efficiency, auto_plan
        with patch.object(auto_plan, 'PROGRAM', PRIMARY):
            self.assertIsNone(auto_efficiency.report(self.config)['production'])
            self.match.update(input='manifest', partial_units=1)
            self.match['units'].update(different=1, no_source=0)
            self.match['functions'].update(exact=1, todo=0)
            self.match['bytes'], self.match['heatmap'], self.match['regions'] = progress_match._coverage(
                [dict(address='0x1000', size=4, state='exact')], set(), 256, [(0x1000, 0x1004)])
            progress.run(self.config, self.args)
            result = auto_efficiency.report(self.config)
            self.assertEqual(result['exact_functions'], 0)
            production = result['production']
            self.assertEqual(production['program'], PRIMARY)
            self.assertEqual((production['exact_functions'], production['exact_bytes']), (1, 4))
            self.assertEqual((production['complete_units'], production['partial_units']), (0, 1))
            path = self.root/progress.DATA
            broken = json.loads(path.read_bytes())
            broken['checksum'] = '0'*64
            path.write_text(json.dumps(broken))
            self.assertIsNone(auto_efficiency.report(self.config)['production'])

    def test_fresh_partial_breakdown_preserves_old_history_and_completion_counts(self):
        first = deepcopy(self.refresh())
        self.assertNotIn('partial_units', first['match'])
        self.match.update(input='manifest', partial_units=1)
        self.match['units'].update(different=1, no_source=0)
        self.match['functions'].update(exact=1, todo=0)
        self.match['bytes'], self.match['heatmap'], self.match['regions'] = progress_match._coverage(
            [dict(address='0x1000', size=4, state='exact')], set(), 256, [(0x1000, 0x1004)])
        current = self.refresh(first, '2025-01-03')
        self.assertEqual(current['history'][0], first['history'][0])
        self.assertEqual(current['history'][-1]['functions'], 1)
        self.assertEqual(current['history'][-1]['units'], 0)
        progress.run(self.config, self.args)
        self.assertIn('1 of 1 measured function symbols', self.readme.read_text())
        self.assertIn('0 of 1 known file scopes', self.readme.read_text())
        self.assertIn('Measured partial units** · 1', self.readme.read_text())
        report = (self.root/f'docs/progress/{PRIMARY}.md').read_text()
        self.assertIn('Partial units** · 1', report)
        self.assertIn('0 / 1 complete, 1 partial', (self.root/'docs/progress/README.md').read_text())
        self.args.measure = None
        self.assertEqual(progress.run(self.config, self.args)['changed'], [])

    def test_partial_counts_must_fit_both_verdicts_and_exact_functions(self):
        self.match.update(input='manifest', partial_units=0)
        self.match['units'].update(unverified=1, no_source=0)
        self.refresh()
        for value in (1, True, -1, None):
            with self.subTest(value=value), self.assertRaises(ValueError):
                self.match['partial_units'] = value
                self.refresh()
        self.match['partial_units'] = 1
        self.match['functions'].update(exact=1, todo=0)
        self.match['units'].update(complete=1, unverified=0)
        with self.assertRaises(ValueError):
            self.refresh()

    def test_old_class_sample_is_dropped_without_changing_production_or_history(self):
        original = self.refresh()
        record = deepcopy(original)
        record['match'].pop('regions')
        original['match']['regions'] = None
        record['history'][0].pop('near')
        record['studies'] = dict(scope='isolated', compiler=record.pop('compiler'),
                                 study=dict(owner='ExampleClass', methods=41, supported_methods=13))
        records = {PRIMARY: record}
        path = self.root/progress.DATA
        path.parent.mkdir(parents=True)
        path.write_text(json.dumps(dict(version=1, records=records, images={}, checksum=digest([records, {}]))))
        self.args.measure = None
        progress.run(self.config, self.args)
        data = json.loads(path.read_text())
        self.assertEqual(data['version'], 3)
        self.assertEqual(data['records'][PRIMARY], original)
        for output in self.root.rglob('*'):
            if output.is_file():
                self.assertNotIn(b'ExampleClass', output.read_bytes())
        self.assertEqual(progress.run(self.config, self.args)['changed'], [])

    def test_program_type_inventory_cannot_claim_proven_virtual_targets(self):
        self.match['vtables'] = dict(total=3, exact=None)
        progress.run(self.config, self.args)
        report = (self.root/f'docs/progress/{PRIMARY}.md').read_text()
        self.assertIn('3 distinct table addresses', report)
        self.assertNotIn('Virtual method targets', report)
        self.match['vtables']['exact'] = 3
        with self.assertRaises(ValueError):
            self.refresh()

    def test_invalid_totals_history_and_unknown_fields_fail(self):
        record = self.refresh()
        for keys, value in [(('match', 'heatmap', 0, 'symbols'), 4), (('match', 'bytes', 'exact'), 1),
                            (('history', 0, 'day'), '2025-02-30'), (('history', 0, 'exact'), 4),
                            (('match', 'functions', 'todo'), True), (('study',), {'owner': 'Example'})]:
            with self.subTest(keys=keys):
                changed = deepcopy(record)
                obj = changed
                for key in keys[:-1]:
                    obj = obj[key]
                obj[keys[-1]] = value
                with self.assertRaises(ValueError):
                    progress.validate(self.row, changed)

    def test_cli_rejects_ambiguous_markers_missing_program_and_blockers(self):
        for content in ('', progress.END+progress.START, progress.START*2+progress.END):
            with self.assertRaises(ValueError):
                progress.replace(content, 'generated')
        self.args.measure = None
        self.args.manifest = 'manifest.json'
        with self.assertRaisesRegex(ValueError, 'requires --measure'):
            progress.run(self.config, self.args)
        self.row['blocker'] = 'unsupported'
        self.args.measure = PRIMARY
        with self.assertRaisesRegex(ValueError, 'unsupported'):
            progress.run(self.config, self.args)

    def test_image_denominator_and_raw_agreement_never_affect_coverage(self):
        rebuilt = self.root/'private-rebuild'
        self.args.image = [PRIMARY, rebuilt.name]
        for contents, equal, ratio in [(b'abc', 3, '75.00%'), (b'abcde', 4, '80.00%'),
                                        (b'aXcd', 3, '75.00%'), (b'abcd', 4, '100.00%')]:
            with self.subTest(contents=contents):
                rebuilt.write_bytes(contents)
                progress.run(self.config, self.args)
                records, images = progress.read(self.config, {PRIMARY: self.row})
                self.assertEqual(images[PRIMARY]['equal'], equal)
                self.assertEqual(records[PRIMARY]['match']['bytes']['exact'], 0)
                self.assertIn(ratio, (self.root/'docs/progress/README.md').read_text())
                self.assertNotIn('private-', (self.root/progress.DATA).read_text())
                ElementTree.parse(self.root/'docs/progress'/f'{PRIMARY}-image.svg')
        with self.assertRaises(ValueError):
            progress_images.compare_image(self.original, self.original, self.row, DAY)
        self.original.write_bytes(b'other')
        with self.assertRaises(ValueError):
            progress_images.compare_image(self.original, rebuilt, self.row, DAY)

    def test_preserve_text_and_reject_broken_snapshot_before_render(self):
        progress.run(self.config, self.args)
        text = self.readme.read_text()
        self.assertTrue(text.startswith('Human text\n'+progress.START))
        self.assertTrue(text.endswith(progress.END+'\nEnd.\n'))
        self.assertEqual(progress.run(self.config, self.args)['changed'], [])
        path = self.root/progress.DATA
        data = json.loads(path.read_bytes())
        data['checksum'] = '0'*64
        path.write_text(json.dumps(data))
        with self.assertRaisesRegex(ValueError, 'invalid dashboard snapshot'):
            progress.run(self.config, self.args)
        self.assertEqual(text, self.readme.read_text())

    def test_svg_escaping_and_precision(self):
        self.assertEqual(progress_svg.percent(1, 2000000), '<0.01%')
        self.assertEqual(progress_svg.percent(1999999, 2000000), '>99.99%')
        self.assertEqual(progress_svg.percent(0, 0), '—')
        result = progress_svg.coverage(dict(self.row, label='A & B <C>'), self.refresh())
        self.assertIn('A &amp; B &lt;C&gt;', result)
        ElementTree.fromstring(result)


class PublicDashboardTests(unittest.TestCase):
    def test_checked_files_reproduce_without_any_private_inputs(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            for path in [ROOT/'README.md', ROOT/'recon.toml', ROOT/'targets/inventory.csv',
                         ROOT/'targets/sources/editor.lock', *ROOT.glob('targets/editor-units.json'),
                         *ROOT.glob('targets/*/identify.json'), *ROOT.glob('docs/progress/*')]:
                target = root/path.relative_to(ROOT)
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(path, target)
                if target.suffix == '.svg':
                    ElementTree.parse(target)

            def check(status):
                result = subprocess.run([sys.executable, '-m', 'recon', '--root', str(root), 'progress', '--check'],
                                        cwd=ROOT, capture_output=True, text=True)
                self.assertEqual(result.returncode, status, result.stdout+result.stderr)
                return json.loads(result.stdout)['changed']

            self.assertEqual(check(0), [])
            (root/'README.md').write_text((root/'README.md').read_text().replace('## Reconstruction progress', 'old'))
            page = root/'docs/progress/README.md'
            page.unlink()
            self.assertEqual(set(check(1)), {'README.md', 'docs/progress/README.md'})
            self.assertFalse(page.exists())
            self.assertIn('old', (root/'README.md').read_text())
            for private in ('ref', 'cache', 'state', 'recon.local.toml'):
                self.assertFalse((root/private).exists())
