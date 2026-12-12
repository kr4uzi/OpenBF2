"""Inventory name, producer-evidence, and checked-reference contracts on invented files."""
import contextlib
import copy
import csv
import io
import json
import os
from pathlib import Path
import struct
import tomllib
from unittest.mock import patch

from recon import inventory as inv, symbols as sy
from recon.config import Config, ReconError
from recon.__main__ import main
from recon.identify import ELFFile
from recon.journal import generated
from recon.runner import Runner
from recon.stages import registered
from recon.state import State
from recon.util import digest
from support import RootCase, PACKAGE_ROOT
import test_inventory_symbols as fixtures
from test_inventory_symbols import elf_image, pe_image, rule, PE_TOOLS


def records_image(records, *, code=True):
    data = bytearray(pe_image(code=code))
    key = 0x12345678
    data[0x80:0x100] = bytes(0x80)
    words = [0x536e6144, 0, 0, 0]
    for tool, build, count in records:
        words += [(tool << 16) | build, count]
    for index, value in enumerate(words):
        struct.pack_into('<I', data, 0x80+4*index, value ^ key)
    pos = 0x80+4*len(words)
    data[pos:pos+4] = b'Rich'
    struct.pack_into('<I', data, pos+4, key)
    return bytes(data)


class InventoryEvidenceTests(RootCase):
    config = fixtures.InventoryTests.config
    write = fixtures.InventoryTests.write

    def test_case_folded_name_match_and_sort_only_on_declared_root(self):
        c = self.config([rule('library', names=['msvcp71.dll']), rule()])
        c.data['inventory']['case_insensitive_roots'] = ['windows']
        for root in ('windows', 'linux_ia32'):
            for name in ('MSVCP71.DLL', 'a.dll', 'Z.dll'):
                self.write(root, name, pe_image())
        rows = inv.scan(c)
        self.assertEqual([r['file'] for r in rows if r['root'] == 'windows'], ['a.dll', 'MSVCP71.DLL', 'Z.dll'])
        self.assertEqual([r['file'] for r in rows if r['root'] == 'linux_ia32'], ['MSVCP71.DLL', 'Z.dll', 'a.dll'])
        self.assertEqual([r['class'] for r in rows if r['file'] == 'MSVCP71.DLL'], ['reconstruct', 'library'])

    def test_names_and_program_lookup_use_unicode_casefold(self):
        c = self.config([rule('calibration', names=['strasse.dll']), rule('library')],
                        programs={'p': dict(root='windows', file='strasse.dll')})
        c.data['inventory']['case_insensitive_roots'] = ['windows']
        self.write('windows', 'Straße.dll', pe_image())
        self.assertEqual(inv.scan(c)[0]['class'], 'calibration')
        self.assertEqual(c.original('p').name, 'Straße.dll')
        self.assertEqual(inv.inventory(c)['problems'], [])

    def test_case_collision_is_a_stage_problem_before_reading_binary(self):
        c = self.config()
        c.data['inventory']['case_insensitive_roots'] = ['windows']
        self.write('windows', 'one.dll', pe_image())
        # Work on both case-sensitive and case-insensitive host filesystems.
        paths = [self.root/'windows/one.dll', self.root/'windows/ONE.dll']
        real = Path.iterdir
        def iterdir(folder):
            return iter(paths) if folder == self.root/'windows' else real(folder)
        real_lstat = Path.lstat
        def lstat(path):
            return real_lstat(paths[0] if path == paths[1] else path)
        with patch.object(Path, 'iterdir', iterdir), patch.object(Path, 'lstat', lstat):
            with self.assertRaisesRegex(ReconError, 'windows: case-folded filename collision'):
                inv.inventory(c)

    def test_case_folded_duplicate_rule_names_refused_at_load(self):
        self.configure(extra='''[inventory]
case_insensitive_roots=["windows"]
[[inventory.rules]]
class="library"
reason="Vendor runtime."
names=["a.dll", "A.DLL"]
''')
        with self.assertRaisesRegex(ReconError, 'names: case-folded duplicate'):
            Config(self.root)

    def test_configured_program_resolves_case_and_inventory_agrees(self):
        c = self.config([rule()], programs={'p': dict(root='windows', file='program.DLL', step=1)})
        c.data['inventory']['case_insensitive_roots'] = ['windows']
        self.write('windows', 'PROGRAM.dll', pe_image())
        self.assertEqual(c.original('p').name, 'PROGRAM.dll')
        self.assertEqual(inv.inventory(c)['problems'], [])
        c.data['inventory']['case_insensitive_roots'] = []
        with self.assertRaisesRegex(ReconError, 'programs.p: absent'):
            inv.inventory(c)

    def test_configured_case_duplicates_refused_at_load(self):
        self.configure(extra='''[inventory]
case_insensitive_roots=["windows"]
[programs.a]
root="windows"
file="program.dll"
[programs.b]
root="windows"
file="PROGRAM.dll"
''')
        with self.assertRaisesRegex(ReconError, 'duplicate configured filename'):
            Config(self.root)

    def test_fraction_counts_all_products_and_both_languages(self):
        c = self.config([rule(format='PE', tool_id=96, build=3077, min_fraction=.5), rule('library')])
        c.data['inventory']['pe_tools'] = copy.deepcopy(PE_TOOLS)
        c.data['inventory']['pe_tools']['other'] = dict(c=[109], cpp=[110], assembler=[], linker=[], resource=[], **{'import': [], 'export': []})
        # Every numerator is 4; other declared C and C++ contributions reduce the share below .5.
        for tool in (95, 109, 110):
            with self.subTest(tool=tool):
                data = records_image([(96, 3077, 4), (tool, 999, 5)])
                self.write('windows', 'p', data)
                self.assertEqual(inv.scan(c)[0]['class'], 'library')
                self.assertEqual(inv.scan(c)[0]['c_cpp_objects'], 9)
        self.write('windows', 'p', records_image([(96, 3077, 4), (15, 3077, 500)]))
        self.assertEqual(inv.scan(c)[0]['class'], 'reconstruct')

    def test_multiple_producer_pairs_are_summed_without_duplicate_counting(self):
        c = self.config([rule(format='PE', tool_pairs=[dict(tool_id=95, build=3077), dict(tool_id=96, build=3077),
                                                    dict(tool_id=95, build=3077)], min_count=9, min_fraction=1)])
        self.write('windows', 'p', records_image([(95, 3077, 5), (96, 3077, 4)]))
        self.assertEqual(inv.scan(c)[0]['class'], 'reconstruct')
        c.data['inventory']['rules'][0]['min_count'] = 10
        self.assertEqual(inv.scan(c)[0]['class'], 'unclassified')

    def test_min_count_zero_refused_and_omitted_default_is_one(self):
        c = self.config([rule(format='PE', tool_id=96, build=3077), rule('library')])
        self.write('windows', 'p', records_image([(96, 3077, 0), (95, 3077, 1)]))
        self.assertEqual(inv.scan(c)[0]['class'], 'library')
        self.write('windows', 'p', records_image([(96, 3077, 1), (95, 3077, 1)]))
        self.assertEqual(inv.scan(c)[0]['class'], 'reconstruct')
        c.data['inventory']['rules'][0]['min_count'] = 0
        with self.assertRaisesRegex(ReconError, 'min_count: invalid'):
            inv.validate(c.data['inventory'])

    def test_unknown_producer_visible_but_not_counted_or_resource_only(self):
        c = self.config()
        self.write('windows', 'p', records_image([(65000, 1, 100)]))
        row = inv.scan(c)[0]
        self.assertEqual(row['c_cpp_objects'], 0)
        self.assertEqual(row['resource_only'], 'false')
        self.assertEqual(json.loads(row['compiler_evidence']), [dict(tool_id=65000, build=1, count=100)])
        self.write('windows', 'p', records_image([(65000, 1, 100)], code=False))
        self.assertEqual(inv.scan(c)[0]['resource_only'], 'true')

    def test_source_record_in_catchall_requires_explicit_name_rule(self):
        source = rule(format='PE', tool_id=96, build=3077, min_fraction=.9)
        c = self.config([source, rule('library')])
        self.write('windows', 'p', records_image([(96, 3077, 1), (95, 999, 100)]))
        with self.assertRaises(inv.InventoryError) as caught:
            inv.inventory(c)
        self.assertEqual(caught.exception.report['library_with_source_evidence'], ['windows/p'])
        self.assertIn('library_with_source_evidence', str(caught.exception))
        c.data['inventory']['rules'].insert(0, rule('library', names=['p']))
        self.assertEqual(inv.inventory(c)['library_with_source_evidence'], [])

    def test_review_uses_exact_source_pairs_even_without_fraction(self):
        c = self.config([rule(format='PE', tool_pairs=[dict(tool_id=95, build=3077), dict(tool_id=96, build=3077)],
                             linker_version='8.00'), rule('library')])
        for tool in (95, 96):
            self.write('windows', 'p', records_image([(tool, 3077, 1)]))
            with self.assertRaises(inv.InventoryError) as caught:
                inv.inventory(c)
            self.assertEqual(caught.exception.report['library_with_source_evidence'], ['windows/p'])
        self.write('windows', 'p', records_image([(96, 3078, 1)]))
        self.assertEqual(inv.inventory(c)['library_with_source_evidence'], [])
        self.write('windows', 'p', records_image([(96, 3077, 0)]))
        self.assertEqual(inv.inventory(c)['library_with_source_evidence'], [])

    def test_unencodable_filename_gives_one_line_root_and_escaped_name(self):
        c = self.config()
        self.write('windows', 'valid', pe_image())
        # Supply valid stat data and bytes even if the host cannot create this name.
        bad = self.root/'windows/bad\udcff'
        real_iterdir, real_lstat, real_read = Path.iterdir, Path.lstat, inv.read_binary
        def iterdir(folder):
            return iter([bad]) if folder == self.root/'windows' else real_iterdir(folder)
        def lstat(path):
            return real_lstat(self.root/'windows/valid' if path == bad else path)
        def read(path):
            return real_read(self.root/'windows/valid' if path == bad else path)
        with patch.object(Path, 'iterdir', iterdir), patch.object(Path, 'lstat', lstat), patch.object(inv, 'read_binary', read):
            with self.assertRaisesRegex(ReconError, r"windows: filename is not UTF-8: 'bad\\udcff'") as caught:
                inv.scan(c)
            self.assertEqual(len(str(caught.exception).splitlines()), 1)
            with patch('recon.__main__.Config', return_value=c), contextlib.redirect_stderr(io.StringIO()) as errors:
                self.assertEqual(main(['--root', str(self.root), 'inventory']), 2)
        self.assertEqual(len(errors.getvalue().splitlines()), 1)
        self.assertIn("windows: filename is not UTF-8", errors.getvalue())
        self.assertNotIn('Traceback', errors.getvalue())

    def test_other_mz_formats_are_rule_classified_but_broken_pe_fails(self):
        c = self.config([rule('library', format='other-mz')])
        for name, blob in [('short', b'MZ'), ('text', b'MZ text'), ('DOS', bytes(100)), ('NE', b'NE'), ('LE', b'LE')]:
            data = bytearray(blob if name in ('short', 'text') else b'MZ'+bytes(98))
            if name in ('NE', 'LE'):
                struct.pack_into('<I', data, 60, 64); data[64:66] = blob
            self.write('windows', name, data)
        self.assertEqual({r['format'] for r in inv.scan(c)}, {'other-mz'})
        self.assertEqual({r['class'] for r in inv.scan(c)}, {'library'})
        self.write('windows', 'bad', b'MZ'+bytes(58)+struct.pack('<I', 64)+b'PE\0\0')
        with self.assertRaisesRegex(ReconError, 'windows/bad'):
            inv.scan(c)

    def test_unreadable_program_is_still_an_error(self):
        c = self.config()
        self.write('windows', 'p', pe_image())
        real = os.open
        def denied(path, *args, **kwargs):
            if path == self.root/'windows/p':
                raise PermissionError('fixture unreadable')
            return real(path, *args, **kwargs)
        with patch('recon.inventory.os.open', side_effect=denied):
            with self.assertRaisesRegex(ReconError, 'windows/p:.*fixture unreadable'):
                inv.scan(c)

    def test_link_time_is_utc_and_elf_empty(self):
        c = self.config()
        self.write('windows', 'p', pe_image())
        self.write('linux_ia32', 'p', elf_image())
        rows = {r['root']: r for r in inv.scan(c)}
        self.assertEqual(rows['windows']['link_time'], '1970-01-15 06:56:07')
        self.assertEqual(rows['linux_ia32']['link_time'], '')
        for stamp, expected in [(0, '1970-01-01 00:00:00'), (0xffffffff, '2106-02-07 06:28:15')]:
            data = bytearray(pe_image()); struct.pack_into('<I', data, 0x108, stamp)
            self.write('windows', 'p', data)
            self.assertEqual(next(r for r in inv.scan(c) if r['root'] == 'windows')['link_time'], expected)

    def test_file_backed_elf_code_range_checked_without_functions(self):
        data = bytearray(elf_image(records=[]))
        image = ELFFile(data)
        struct.pack_into('<I', data, image.header[5]+5*40+16, len(data)+1)
        with self.assertRaisesRegex(ReconError, 'truncated or invalid range'):
            inv.metadata(bytes(data))

    def test_pe_tool_and_pair_configuration_is_checked_at_load(self):
        good = dict(rules=[rule(format='PE', tool_pairs=[dict(tool_id=95, build=3077)])], pe_tools=PE_TOOLS)
        inv.validate(good)
        invalid = [dict(good, case_insensitive_roots=['bad']), dict(good, case_insensitive_roots='windows'),
                   dict(good, pe_tools=[]), dict(good, pe_tools={'x': {}})]
        for field, value in [('c', '95'), ('c', [True]), ('c', [65536]), ('c', [95, 95]), ('cpp', [95])]:
            tools = copy.deepcopy(PE_TOOLS); tools['fixture'][field] = value
            invalid.append(dict(good, pe_tools=tools))
        for value in ([], 1, [dict(tool_id=95)], [dict(tool_id=True, build=1)], [dict(tool_id=95, build=65536)]):
            invalid.append(dict(good, rules=[rule(format='PE', tool_pairs=value)]))
        invalid.append(dict(good, rules=[rule(format='PE', tool_pairs=[dict(tool_id=95, build=1)], tool_id=95, build=1)]))
        for settings in invalid:
            with self.subTest(settings=settings), self.assertRaisesRegex(ReconError, 'inventory'):
                inv.validate(settings)

    def test_committed_evidence_preserves_all_classifications(self):
        settings = tomllib.loads((PACKAGE_ROOT/'recon.toml').read_text())['inventory']
        inv.validate(settings)
        with (PACKAGE_ROOT/'targets/inventory.csv').open(newline='') as stream:
            rows = list(csv.DictReader(stream))
        for row in rows:
            evidence = json.loads(row['compiler_evidence'])
            meta = dict(format=row['format'], bits=int(row['bits']), linker_version=row['linker_version'],
                        code_sections=int(row['code_sections']))
            meta['comments' if row['format'] == 'ELF' else 'rich'] = evidence
            with self.subTest(file=row['file']):
                matched = inv.matching_rule(row['root'], row['file'], meta, settings)
                self.assertEqual(matched['class'], row['class'])
                if row['class'] == 'library' and any((r['tool_id'], r['build']) in {(95, 3077), (96, 3077)} and r['count'] for r in meta.get('rich', [])):
                    self.assertIn('names', matched)


class InventoryReferenceTests(RootCase):
    config = fixtures.InventoryTests.config
    write = fixtures.InventoryTests.write

    def fixture(self):
        c = self.config([rule('reconstruct', names=['source']), rule('calibration', names=['cal']), rule('library')],
                        programs={'source': dict(root='windows', file='source', step=1)})
        for name in ('source', 'cal', 'vendor'):
            self.write('windows', name, pe_image())
        inv.inventory(c, update=True)
        return c

    def test_missing_reference_is_reported_and_only_update_creates_it(self):
        c = self.config([rule()], programs={'p': dict(root='windows', file='p', step=1)})
        self.write('windows', 'p', pe_image())
        self.assertFalse(inv.inventory(c)['reference_exists'])
        self.assertFalse((self.root/'targets/inventory.csv').exists())
        self.assertTrue(inv.inventory(c, update=True)['updated'])
        self.assertTrue((self.root/'targets/inventory.csv').is_file())

    def test_every_column_of_source_and_calibration_is_checked(self):
        c = self.fixture()
        for name in ('source', 'cal'):
            for column in inv.FIELDS:
                rows = inv.scan(c)
                target = next(r for r in rows if r['file'] == name)
                target[column] = str(target[column])+'changed'
                with self.subTest(name=name, column=column):
                    with patch.object(inv, 'scan', return_value=rows), self.assertRaises(inv.InventoryError) as caught:
                        inv.inventory(c)
                    self.assertTrue(any(column in p or 'row' in p for p in caught.exception.report['problems']))

    def test_source_missing_extra_and_library_class_change_fail(self):
        c = self.fixture()
        rows = inv.scan(c)
        cases = [rows+[dict(rows[0], file='extra')], [r for r in rows if r['file'] != 'source'],
                 [dict(r, **{'class': 'calibration'}) if r['file'] == 'vendor' else r for r in rows]]
        for changed in cases:
            with self.subTest(rows=changed), patch.object(inv, 'scan', return_value=changed), self.assertRaises(inv.InventoryError):
                inv.inventory(c)

    def test_library_missing_extra_differences_are_notes_and_do_not_write(self):
        c = self.fixture()
        path = self.root/'targets/inventory.csv'; before = path.read_bytes()
        self.write('windows', 'vendor', pe_image(cpp=19))
        report = inv.inventory(c)
        self.assertIn('sha256', report['library_differences'][0])
        self.assertEqual(path.read_bytes(), before)
        (self.root/'windows/vendor').unlink()
        self.write('windows', 'extra-vendor', pe_image())
        report = inv.inventory(c)
        self.assertEqual(report['problems'], [])
        self.assertEqual(len(report['library_differences']), 2)
        self.assertEqual(path.read_bytes(), before)
        self.assertTrue(inv.inventory(c, update=True)['updated'])
        self.assertNotEqual(path.read_bytes(), before)

    def test_failure_never_rewrites_even_with_update(self):
        c = self.fixture(); path = self.root/'targets/inventory.csv'; before = path.read_bytes()
        self.write('windows', 'vendor', pe_image(cpp=19))
        self.assertNotEqual(inv.csv_bytes(inv.FIELDS, inv.scan(c)), before)
        c.data['programs'] = {'missing': dict(root='windows', file='absent')}
        with self.assertRaises(inv.InventoryError):
            inv.inventory(c, update=True)
        self.assertEqual(path.read_bytes(), before)

    def test_cli_json_failure_contains_review_list_and_success_notes(self):
        self.configure(extra='''[originals]
windows="windows"
[inventory.pe_tools.fixture]
c=[95]
cpp=[96]
assembler=[]
linker=[]
resource=[]
import=[]
export=[]
[[inventory.rules]]
class="reconstruct"
reason="Source compiler."
format="PE"
tool_id=96
build=3077
min_fraction=0.9
[[inventory.rules]]
class="library"
reason="Outside evidence."
''')
        (self.root/'windows').mkdir()
        self.write('windows', 'p', pe_image())
        result = self.cli('inventory', '--json')
        self.assertEqual(result.returncode, 2)
        self.assertEqual(json.loads(result.stdout)['library_with_source_evidence'], ['windows/p'])
        self.assertIn('review', self.cli('inventory').stdout)
        self.configure(extra='''[originals]
windows="windows"
[[inventory.rules]]
class="library"
reason="Vendor."
''')
        self.assertIn('does not exist', self.cli('inventory', check=True).stdout)
        self.cli('inventory', '--update', check=True)
        self.write('windows', 'p', pe_image(cpp=8))
        self.assertIn('library_differences (note)', self.cli('inventory', check=True).stdout)


class StageIntegrityTests(RootCase):
    config = fixtures.InventoryTests.config
    write = fixtures.InventoryTests.write

    def fixture(self):
        c = self.config([rule('calibration')], programs={'p': dict(root='linux_ia32', file='p')})
        c.data['testing']['executor'] = ''
        self.write('linux_ia32', 'p', elf_image())
        inv.inventory(c, update=True)
        return c

    def run_stages(self, c, names):
        stages = [s for s in registered(c) if s.name in names]
        with patch('recon.toolchains.cleanup'), contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(Runner(c, stages=stages).run(), 0)
        return out.getvalue()

    def test_program_mapping_and_logic_versions_are_inputs_of_both_stages(self):
        c = self.fixture()
        for module in (inv, sy):
            before = copy.deepcopy(module.inputs(c))
            with patch.object(module, 'LOGIC_VERSION', module.LOGIC_VERSION+1):
                self.assertNotEqual(module.inputs(c), before)
            c.data['programs']['p']['extra_evidence'] = 'changed'
            self.assertNotEqual(module.inputs(c), before)
            del c.data['programs']['p']['extra_evidence']

    def test_changed_output_hash_reruns_identify_and_symbols(self):
        c = self.fixture()
        self.run_stages(c, ['identify', 'symbols'])
        self.assertIn('identify: skipped', self.run_stages(c, ['identify', 'symbols']))
        for name, path in [('identify', 'targets/p/identify.json'), ('symbols', 'targets/p/symbols.csv')]:
            generated(self.root, path, b'changed output\n')
            self.assertIn(name+': done', self.run_stages(c, [name]))
            state = State(self.root)
            try:
                stage = next(s for s in registered(c) if s.name == name)
                self.assertTrue(state.outputs_match(name, stage.outputs(c)))
                self.assertTrue(state.db.execute('SELECT path FROM stage_outputs WHERE name=?', (name,)).fetchall())
            finally:
                state.close()

    def test_inventory_hash_changes_force_reference_check_without_rewrite(self):
        c = self.fixture()
        self.run_stages(c, ['inventory'])
        self.assertIn('inventory: skipped', self.run_stages(c, ['inventory']))
        path = self.root/'targets/inventory.csv'
        rows = list(csv.DictReader(io.StringIO(path.read_text())))
        rows[0]['size'] = '1'
        generated(self.root, 'targets/inventory.csv', inv.csv_bytes(inv.FIELDS, rows))
        before = path.read_bytes()
        with self.assertRaisesRegex(inv.InventoryError, 'different columns: size'):
            self.run_stages(c, ['inventory'])
        self.assertEqual(path.read_bytes(), before)

    def test_existing_success_without_output_hashes_reruns(self):
        c = self.fixture()
        self.run_stages(c, ['inventory', 'symbols'])
        state = State(self.root)
        try:
            state.db.execute('DELETE FROM stage_outputs')
        finally:
            state.close()
        result = self.run_stages(c, ['inventory', 'symbols'])
        self.assertIn('inventory: done', result)
        self.assertIn('symbols: done', result)
        self.assertNotIn('skipped', result)

    def test_new_orphan_symbols_prevents_an_otherwise_valid_skip(self):
        c = self.fixture()
        self.run_stages(c, ['symbols'])
        generated(self.root, 'targets/orphan/symbols.json', b'{}\n')
        with self.assertRaisesRegex(ReconError, 'targets/orphan/symbols.json'):
            self.run_stages(c, ['symbols'])
        self.assertTrue((self.root/'targets/orphan/symbols.json').exists())

    def test_direct_publishers_clear_previous_skip_records(self):
        from recon.identify import identify_program
        c = self.fixture()
        for name, publish in [('identify', lambda: identify_program(c, 'p')),
                              ('inventory', lambda: inv.inventory(c, update=True)), ('symbols', lambda: sy.symbols(c))]:
            self.run_stages(c, [name])
            state = State(self.root)
            try:
                inputs = digest(next(s for s in registered(c) if s.name == name).inputs(c))
                self.assertTrue(state.stage_finished(name, inputs))
                publish()
                self.assertFalse(state.stage_finished(name, inputs))
                self.assertFalse(state.db.execute('SELECT path FROM stage_outputs WHERE name=?', (name,)).fetchall())
            finally:
                state.close()

    def test_missing_output_is_not_existing_and_never_matches_hash(self):
        c = self.fixture()
        self.run_stages(c, ['inventory', 'symbols'])
        for name, missing in [('inventory', 'targets/inventory.csv'), ('symbols', 'targets/p/gaps.csv')]:
            stage = next(s for s in registered(c) if s.name == name)
            self.assertTrue(stage.outputs_exist(c))
            (self.root/missing).unlink()
            self.assertFalse(stage.outputs_exist(c))
            state = State(self.root)
            try:
                self.assertFalse(state.outputs_match(name, stage.outputs(c)))
            finally:
                state.close()

    def test_stage_missing_reference_explains_update(self):
        c = self.fixture(); (self.root/'targets/inventory.csv').unlink()
        with self.assertRaisesRegex(inv.InventoryError, 'inventory --update'):
            self.run_stages(c, ['inventory'])

    def test_stage_failure_detail_preserves_review_result(self):
        c = self.fixture()
        c.data['inventory']['rules'] = [rule(format='PE', tool_id=96, build=3077, min_fraction=.9), rule('library')]
        self.write('windows', 'review.dll', pe_image())
        with self.assertRaises(inv.InventoryError):
            self.run_stages(c, ['inventory'])
        state = State(self.root)
        try:
            row = state.db.execute("SELECT state,detail FROM stages WHERE name='inventory'").fetchone()
            self.assertEqual(row['state'], 'failed')
            self.assertEqual(json.loads(row['detail'])['library_with_source_evidence'], ['windows/review.dll'])
        finally:
            state.close()
