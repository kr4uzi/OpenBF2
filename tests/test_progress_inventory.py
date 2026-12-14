"""Offline dashboard inventory. No installed programs, ledgers or machine settings required."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from recon.config import ReconError
from recon.inventory import FIELDS, csv_bytes
from recon.progress_inventory import inventory
from recon.progress_pages import populations
from recon.progress_units import detail


class DashboardInventoryTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.config = SimpleNamespace(root=self.root)
        (self.root / 'recon.toml').write_text('''
            [inventory]
            case_insensitive_roots = ["windows"]
            [programs.client]
            root = "windows"
            file = "Sample.exe"
            step = 2
            [programs.server]
            root = "linux_ia32"
            file = "server"
            step = 1
            [programs.check]
            root = "linux_ia32"
            file = "check.so"
        ''')
        self.report = self.root / 'targets/server/identify.json'
        self.report.parent.mkdir(parents=True)
        self.elf = dict(root='linux_ia32', file='server', size=1000, sha256='a'*64,
                        format='ELF', bits=32, kind='program', code_sections=3,
                        code_section_bytes=200, compiler_evidence='private compiler note',
                        reason='private classification', **{'class': 'reconstruct'})
        self.client = dict(self.elf, root='windows', file='sample.EXE', format='PE', sha256='b'*64)
        self.counts = dict(program='server', size=1000, sha256='a'*64, format='ELF',
                           machine=3, bits=32, symbol_source='symtab',
                           unique_sized_function_addresses=8, unique_function_addresses=9,
                           function_symbols_total=10, unique_code_bytes=130, code_bytes=143,
                           comments=['private note'], file_order=[dict(address=123456)])
        self.publish(self.client, self.elf, dict(self.elf, file='check.so', **{'class': 'calibration'}),
                     dict(self.elf, file='other.so', **{'class': 'library'}))

    def publish(self, *rows):
        (self.root / 'targets/inventory.csv').write_bytes(csv_bytes(FIELDS, rows))

    def test_editor_counts_are_independent_and_pinned_to_the_extracted_path(self):
        path = 'BF2Editor/Plugin/Sample.dll'
        with (self.root/'recon.toml').open('a') as stream:
            stream.write(f'[programs.plugin]\nroot="editor"\nfile="{path}"\nstep=7\n')
        editor = dict(self.client, root='editor', file=path, kind='library', sha256='c'*64,
                      c_cpp_objects=5, code_section_bytes=150)
        self.publish(self.elf, dict(self.client, c_cpp_objects=7), editor)
        lock = self.root/'targets/sources/editor.lock'
        lock.parent.mkdir()
        lock.write_text(f"{path}\t1000\t{editor['sha256']}\n")
        rows = {row['program']: row for row in inventory(self.config)}
        row = rows['plugin']
        self.assertEqual((row['label'],row['editor_path']), ('Sample.dll',path))
        self.assertNotIn('reference', row)
        self.assertIn('Editor', row['blocker'])
        self.assertNotIn('retail', ' '.join(detail(row,None)).lower())
        rows['client']['reference'] = dict(paths=4, unresolved=91)
        report = populations(rows, {})
        self.assertIn('| Retail | 0 / 2 | 0 | 400 | 0.00% | 7 |', report)
        self.assertIn('| Editor and plugins | 0 / 1 | 0 | 150 | 0.00% | 5 |', report)
        self.publish(self.elf, self.client, dict(editor,sha256='d'*64))
        with self.assertRaisesRegex(ReconError, 'checked extraction'):
            inventory(self.config)

    def test_separate_symbol_byte_and_section_counts_and_ignore_machine_data(self):
        self.report.write_text(json.dumps(self.counts))
        rows = inventory(self.config)
        self.assertEqual([r['program'] for r in rows], ['server', 'client'])
        server, client = rows
        self.assertEqual((server['functions'], server['function_symbols_total']), (8, 10))
        self.assertEqual((server['code_section_bytes'], server['unique_code_bytes']), (200, 130))
        self.assertIsNone(server['blocker'])
        self.assertEqual((client['label'], client['platform']), ('Sample.exe', 'Windows IA-32'))
        self.assertIsNone(client['functions'])
        self.assertIsNone(client['unique_code_bytes'])
        self.assertIn('PE', client['blocker'])
        (self.root / 'recon.local.toml').write_text('[programs.client]\nfile = "private.exe"\n')
        self.publish(self.elf, self.client)
        self.assertEqual(inventory(self.config), rows)
        self.assertNotIn('private', json.dumps(rows))
        self.assertNotIn('123456', json.dumps(rows))

    def test_unknown_denominators_never_fall_back_to_section_size_or_symbol_count(self):
        for override in (None, 'invalid', dict(program='other'), dict(sha256='f'*64),
                         dict(machine=62), dict(size=2000), dict(symbol_source='dynsym'),
                         dict(unique_code_bytes=201), dict(unique_sized_function_addresses=11),
                         dict(unique_sized_function_addresses=True), dict(unique_code_bytes=None)):
            with self.subTest(override=override):
                if override is not None:
                    data = json.dumps(self.counts | override) if isinstance(override, dict) else override
                    self.report.write_text(data)
                server = inventory(self.config)[0]
                self.assertTrue(server['blocker'])
                self.assertIsNone(server['functions'])
                self.assertIsNone(server['unique_code_bytes'])
                self.assertEqual(server['code_section_bytes'], 200)

    def test_known_totals_are_independent_of_function_matcher_support(self):
        self.report.write_text(json.dumps(dict(self.counts, file_records_by_extension={'.c': 2, '.cpp': 6})))
        self.publish(dict(self.elf, kind='library'), dict(self.client, c_cpp_objects=35))
        library, client = inventory(self.config)
        self.assertEqual(library['file_records'], 8)
        self.assertIsNone(library['c_cpp_objects'])
        self.assertEqual(client['c_cpp_objects'], 35)
        self.assertIsNone(client['file_records'])
        self.assertEqual(library['functions'], 8)
        self.assertIn('position-independent', library['blocker'])
        with (self.root / 'recon.toml').open('a') as stream:
            stream.write('[programs.large]\nroot="linux_amd64"\nfile="server"\nstep=6\n')
        self.publish(self.elf, self.client, dict(self.elf, root='linux_amd64', bits=64, sha256='c'*64))
        large = inventory(self.config)[-1]
        self.assertEqual(large['platform'], 'Linux AMD64')
        self.assertIsNone(large['functions'])
        self.assertIsNone(large['file_records'])
        self.assertIn('ELF64', large['blocker'])

    def test_unit_evidence_requires_checked_identity_and_nonnegative_counts(self):
        counts = dict(self.counts, sha256='b'*64, file_records_by_extension={'.c': 3})
        self.report.write_text(json.dumps(counts))
        self.assertIsNone(inventory(self.config)[0]['file_records'])
        for bad in (True, -1, '3'):
            self.report.write_text(json.dumps(dict(self.counts, file_records_by_extension={'.c': bad})))
            with self.assertRaises(ReconError):
                inventory(self.config)
        self.report.unlink()
        self.publish(self.elf, dict(self.client, c_cpp_objects=-1))
        with self.assertRaises(ReconError):
            inventory(self.config)

    def test_duplicate_missing_or_unmapped_rows_cannot_change_the_population_silently(self):
        for rows in ((self.client,), (self.elf, self.client, dict(self.client, file='SAMPLE.exe')),
                     (self.elf, self.client, dict(self.elf, file='unmapped')),
                     (dict(self.elf, sha256='invalid'), self.client)):
            with self.subTest(rows=rows), self.assertRaises(ReconError):
                self.publish(*rows)
                inventory(self.config)
