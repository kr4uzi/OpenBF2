"""Reference updates, source producer coverage, program ordering and output bounds."""
import contextlib
import copy
import csv
from hashlib import sha256
import io
import json
from pathlib import Path
import struct
import tomllib
import tracemalloc
from unittest.mock import patch

from recon import inventory as inv, symbols as sy, identify as ident
from recon.__main__ import main
from recon.config import Config, ReconError
from recon.stages import registered
from support import RootCase, PACKAGE_ROOT
import test_inventory_reference as reference_fixtures
from test_inventory_reference import records_image
import test_inventory_symbols as inventory_fixtures
from test_inventory_symbols import elf_image, pe_image, rule


class ReferenceContractTests(RootCase):
    config = inventory_fixtures.InventoryTests.config
    write = inventory_fixtures.InventoryTests.write
    fixture = reference_fixtures.InventoryReferenceTests.fixture

    def test_unconfigured_root_rows_kept_byte_for_byte_and_reported(self):
        c = self.fixture()
        self.write('linux_ia32', 'vendor', elf_image())
        inv.inventory(c, update=True)
        path = self.root/'targets/inventory.csv'
        before = path.read_bytes()
        c.data['originals'].pop('windows')
        for update in (True, False):
            report = inv.inventory(c, update=update, remove_missing=True)
            self.assertEqual(report['not_checked_here'], ['windows'])
            self.assertEqual(report['reference_differences'], [])
            self.assertEqual(report['library_differences'], [])
        self.assertEqual(path.read_bytes(), before)
        with patch('recon.__main__.Config', return_value=c), contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(main(['inventory','--update']), 0)
        self.assertIn('not checked here: windows', output.getvalue())

    def test_target_removal_requires_explicit_flag_for_both_classes(self):
        c = self.fixture()
        c.data['programs'] = {}  # Isolate removal protection from program-presence validation.
        for name in ('source','cal'):
            (self.root/'windows'/name).unlink()
        before = (self.root/'targets/inventory.csv').read_bytes()
        with self.assertRaises(inv.InventoryError) as caught:
            inv.inventory(c, update=True)
        self.assertEqual(sum('removal requires --remove-missing' in p for p in caught.exception.report['problems']), 2)
        self.assertEqual((self.root/'targets/inventory.csv').read_bytes(), before)
        result = inv.inventory(c, update=True, remove_missing=True)
        self.assertTrue(result['updated'])
        self.assertEqual(len(result['accepted_differences']), 2)
        self.assertNotEqual((self.root/'targets/inventory.csv').read_bytes(), before)

    def test_update_prints_each_row_column_and_value_in_both_modes(self):
        c = self.fixture()
        for name in ('source','vendor'):
            self.write('windows', name, pe_image(cpp=19))
        with patch('recon.__main__.Config', return_value=c), contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(main(['inventory','--update']), 0)
        text = output.getvalue()
        self.assertIn('accepted reference difference: windows/source:', text)
        self.assertIn('accepted reference difference: windows/vendor:', text)
        self.assertIn('c_cpp_objects:', text)
        self.assertIn("'9' → '21'", text)
        self.write('windows','vendor', pe_image(cpp=20))
        with patch('recon.__main__.Config', return_value=c), contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(main(['inventory','--update','--json']), 0)
        changes = json.loads(output.getvalue())['accepted_differences']
        self.assertEqual(len(changes), 1)
        self.assertIn('windows/vendor:', changes[0])
        self.assertIn("'21' → '22'", changes[0])

    def test_reconstruct_to_library_is_reference_failure_without_other_problem(self):
        c = self.fixture()
        c.data['programs'] = {}  # Do not fail through configured-program class checking.
        c.data['inventory']['rules'][0]['class'] = 'library'
        with self.assertRaises(inv.InventoryError) as caught:
            inv.inventory(c)
        problems = caught.exception.report['problems']
        self.assertEqual(len(problems), 1)
        self.assertIn("class: 'reconstruct' → 'library'",problems[0])
        self.assertTrue(problems[0].startswith('reference: windows/source'))

    def test_reference_keys_fold_only_declared_roots_and_show_actual_case(self):
        c = self.fixture()
        c.data['inventory']['case_insensitive_roots'] = ['windows']
        rows = inv.scan(c)
        rows = [dict(r, file=r['file'].upper()) for r in rows]
        _, problems, notes = inv.reference_differences(c, rows)
        self.assertEqual(len(problems), 2)
        self.assertTrue(all('different columns: file:' in p for p in problems))
        self.assertIn('windows/SOURCE:',problems[1])
        self.assertIn('windows/VENDOR:',notes[0])
        # A nondeclared root must yield separate extra/missing rows.
        c.data['inventory']['case_insensitive_roots'] = []
        _, problems, _ = inv.reference_differences(c, rows)
        self.assertEqual(len(problems),4)
        self.assertTrue(all('different columns' not in p for p in problems))

    def test_malformed_reference_cli_one_line_without_traceback(self):
        c = self.fixture()
        path = self.root/'targets/inventory.csv'
        valid = path.read_text().splitlines()
        cases = ['wrong,header\n', valid[0]+'\na,b\n', valid[0]+'\n'+','.join(['x']*(len(inv.FIELDS)+1))+'\n']
        for value in cases:
            path.write_text(value)
            with self.subTest(value=value), patch('recon.__main__.Config', return_value=c), contextlib.redirect_stderr(io.StringIO()) as errors:
                self.assertEqual(main(['inventory','--update']),2)
            self.assertEqual(len(errors.getvalue().splitlines()),1)
            self.assertIn('inventory reference:',errors.getvalue())
            self.assertNotIn('Traceback',errors.getvalue())

    def test_program_original_rejects_all_case_variants(self):
        c = self.fixture()
        c.data['inventory']['case_insensitive_roots'] = ['windows']
        files = [self.root/'windows/source', self.root/'windows/SOURCE']
        real_iterdir, real_is_file = Path.iterdir, Path.is_file
        with patch.object(Path,'iterdir',lambda p: iter(files) if p == self.root/'windows' else real_iterdir(p)), \
             patch.object(Path,'is_file',lambda p: True if p in files else real_is_file(p)), \
             self.assertRaisesRegex(ReconError, 'programs.source: case-folded filename collision'):
            c.original('source')


class ProducerContractTests(RootCase):
    config = inventory_fixtures.InventoryTests.config
    write = inventory_fixtures.InventoryTests.write

    def test_complete_product_language_sets_and_full_source_rule(self):
        settings = tomllib.loads((PACKAGE_ROOT/'recon.toml').read_text())['inventory']
        products = list(settings['pe_tools'].values())
        expected = [([8,10,21,23,35,48,50,52],[11,22,24,36,49,51,53]),
                    ([28,43,57,65,67],[29,44,58,66,68]),
                    ([95,97,99,101,103],[96,98,100,102,104]),
                    ([109,111,113,115,117],[110,112,114,116,118]),
                    ([131,133,135,137,139],[132,134,136,138,140])]
        for product,(c,cpp) in zip(products,expected):
            self.assertEqual(product['c'],c)
            self.assertEqual(product['cpp'],cpp)
        source = next(r for r in settings['rules'] if r.get('format')=='PE')
        self.assertEqual(inv.pairs(source), {(n,3077) for n in range(95,105)})
        for tool in range(95,105):
            metadata = inv.metadata(records_image([(tool,3077,7)]))
            self.assertEqual(inv.matching_rule('windows','new.dll',metadata,settings)['class'],'reconstruct')

    def test_review_expands_the_source_build_to_entire_declared_product(self):
        c = self.config([rule(format='PE', tool_id=95, build=3077, linker_version='8.00'),rule('library')])
        c.data['inventory']['pe_tools'] = copy.deepcopy(Config(PACKAGE_ROOT).data['inventory']['pe_tools'])
        self.write('windows','new.dll',records_image([(104,3077,1)]))
        with self.assertRaises(inv.InventoryError) as caught:
            inv.inventory(c)
        self.assertEqual(caught.exception.report['library_with_source_evidence'],['windows/new.dll'])
        self.assertEqual(len(caught.exception.report['problems']),1)

    def test_fraction_rejects_each_undeclared_or_non_language_pair(self):
        c = self.config()
        for tool in (15,65000):
            c.data['inventory']['rules'] = [rule(format='PE',tool_pairs=[dict(tool_id=95,build=3077),dict(tool_id=tool,build=3077)],min_fraction=.5)]
            with self.subTest(tool=tool), self.assertRaisesRegex(ReconError,'fraction requires declared C/C\\+\\+ ids'):
                inv.validate(c.data['inventory'])
        settings = copy.deepcopy(c.data['inventory'])
        settings['rules'] = [rule(format='PE',tool_pairs=[dict(tool_id=15,build=3077)],min_fraction=.5)]
        metadata = inv.metadata(records_image([(15,3077,10),(95,3077,1)]))
        with self.assertRaisesRegex(AssertionError,'fraction exceeds 1'):
            inv.matching_rule('windows','p',metadata,settings)

    def test_elf_catchall_with_source_stamp_fails_evidence_review(self):
        c = self.config([rule(format='ELF',bits=64,compiler_stamps=['Compiler A'],min_count=1,min_fraction=.51),rule('library')])
        self.write('linux_ia32','new',elf_image(stamps=['Compiler A']))
        with self.assertRaises(inv.InventoryError) as caught:
            inv.inventory(c)
        self.assertEqual(caught.exception.report['problems'],['library_with_source_evidence (review): linux_ia32/new'])
        c.data['inventory']['rules'].insert(0,rule('library',names=['new']))
        self.assertEqual(inv.inventory(c)['problems'],[])


class ProgramOrderTests(RootCase):
    config = inventory_fixtures.InventoryTests.config
    write = inventory_fixtures.InventoryTests.write

    def test_declared_inventory_programs_are_complete_and_have_correct_steps(self):
        c = Config(PACKAGE_ROOT)
        reference = inv.read_reference(c)
        expected = {(r['root'],inv.name_key(c.data['inventory'],r['root'],r['file'])):r['class'] for r in reference if r['class'] in ('reconstruct','calibration')}
        actual = {(p['root'],inv.name_key(c.data['inventory'],p['root'],p['file'])):p for p in c.data['programs'].values()}
        self.assertEqual(set(expected),set(actual))
        self.assertEqual([len(g) for g in c.program_groups().values()],[2,5,5,6,3,2,20,4])
        for key,cls in expected.items():
            self.assertEqual('step' in actual[key],cls=='reconstruct')

    def test_editor_scan_uses_registered_locked_paths_only(self):
        path = 'BF2Editor/Plugin/Sample.dll'
        c = self.config([rule(format='PE')], programs={'plugin':dict(root='editor',file=path,step=7)})
        c.data['originals'].pop('editor')
        c.data['sources'] = {'editor': {'output': 'cache/editor'}}
        with self.assertRaisesRegex(ReconError, 'extract editor'):
            c.original('plugin')
        self.assertEqual(inv.scan(c), [])
        data = pe_image(dll=True)
        folder = self.root/'cache/editor'
        output = folder/path
        output.parent.mkdir(parents=True)
        output.write_bytes(data)
        (folder/'Sample_r.dll').write_bytes(data)
        (output.parent/'Extra.dll').write_bytes(data)
        lock = self.root/'targets/sources/editor.lock'
        lock.parent.mkdir(parents=True, exist_ok=True)
        lock.write_text(f'{path}\t{len(data)}\t{sha256(data).hexdigest()}\n')
        self.assertEqual(c.original('plugin'), output)
        self.assertEqual([(r['root'],r['file'],r['class']) for r in inv.scan(c)],
                         [('editor',path,'reconstruct')])
        inv.inventory(c,update=True)
        folder.rename(self.root/'removed')
        self.assertEqual(inv.inventory(c)['not_checked_here'], ['editor'])
        (self.root/'removed').rename(folder)
        output.write_bytes(data[:-1]+bytes((data[-1]^1,)))
        with self.assertRaisesRegex(ReconError, 'changed editor'):
            inv.scan(c)
        output.unlink()
        output.symlink_to(folder/'Sample_r.dll')
        with self.assertRaisesRegex(ReconError, 'regular output'):
            inv.scan(c)

    def test_editor_rejects_references_traversal_and_unpinned_files(self):
        c = self.config([rule('library')], programs={'tool':dict(root='editor',file='BF2Editor.exe',step=7)})
        lock = self.root/'targets/sources/editor.lock'
        lock.parent.mkdir(parents=True, exist_ok=True)
        lock.write_text('')
        with self.assertRaisesRegex(ReconError, 'unknown editor target'):
            c.original('tool')
        for name in ['BF2_r.exe','Editor_r.dll','BF2Editor/Plugin/../Editor.dll',
                     '/BF2Editor.exe','BF2Editor/Plugin/Test_r.dll','Navmesh/Test.dll']:
            c.data['programs']['tool']['file'] = name
            with self.subTest(name=name), self.assertRaisesRegex(ReconError, 'invalid editor target'):
                c.validate()

    def test_step_orders_stage_and_status_with_file_order_inside_step(self):
        c = self.config(programs={'last':dict(root='linux_ia32',file='last',step=2),
            'z-first':dict(root='linux_ia32',file='first',step=1),
            'a-second':dict(root='linux_ia32',file='second',step=1)})
        for file in ('last','first','second'): self.write('linux_ia32',file,elf_image())
        self.assertEqual(c.program_order(),['z-first','a-second','last'])
        stage = next(s for s in registered(c) if s.name == 'identify')
        calls = []
        with patch('recon.stages.identify_program',side_effect=lambda c,n: calls.append(n)):
            stage.action(c,None)
        self.assertEqual(calls,c.program_order())
        with patch('recon.__main__.Config',return_value=c), contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(main(['status']),0)
        self.assertEqual(json.loads(output.getvalue())['programs_by_step'],{'1':['z-first','a-second'],'2':['last']})
        before = copy.deepcopy(stage.inputs(c))
        c.data['programs']['last']['step'] = 3
        self.assertNotEqual(stage.inputs(c),before)
        before = copy.deepcopy(stage.inputs(c))
        with patch.object(ident,'LOGIC_VERSION',ident.LOGIC_VERSION+1):
            self.assertNotEqual(stage.inputs(c),before)

    def test_reordering_configured_peers_changes_stage_fingerprint(self):
        from recon.util import digest
        c = self.config(programs={'a':dict(root='linux_ia32',file='a',step=1),
                                 'b':dict(root='linux_ia32',file='b',step=1)})
        for name in ('a','b'): self.write('linux_ia32',name,elf_image())
        for stage in registered(c):
            if stage.name not in ('identify','inventory','symbols'): continue
            before = digest(stage.inputs(c))
            c.data['programs'] = dict(reversed(list(c.data['programs'].items())))
            self.assertNotEqual(before,digest(stage.inputs(c)),stage.name)

    def test_step_validation_and_missing_step_fail_at_step_rule(self):
        for value in (True,0,-1,1.5):
            self.configure(extra='[programs.p]\nroot="windows"\nfile="p"\nstep='+str(value).lower()+'\n')
            with self.subTest(step=value), self.assertRaisesRegex(ReconError,'step: expected positive integer'):
                Config(self.root)
        self.configure()
        c = self.config([rule()],programs={'p':dict(root='windows',file='p')})
        self.write('windows','p',pe_image())
        with self.assertRaises(inv.InventoryError) as caught:
            inv.inventory(c)
        self.assertEqual(caught.exception.report['problems'],['programs.p.step: reconstruct program requires a step'])

    def test_identify_skips_program_without_reader(self):
        c = self.config(programs={'p':dict(root='windows',file='p',step=1)})
        self.write('windows','p',b'MZ legacy program')
        stage = next(s for s in registered(c) if s.name=='identify')
        with contextlib.redirect_stderr(io.StringIO()) as errors:
            stage.action(c,None)
        self.assertIn('p: skipped identify (no reader)',errors.getvalue())


class SymbolOutputContractTests(RootCase):
    config = inventory_fixtures.InventoryTests.config
    write = inventory_fixtures.InventoryTests.write

    def test_many_shared_maximum_names_have_bounded_memory_and_output(self):
        name = 'a'*ident.MAX_NAME_BYTES
        data = elf_image(records=[(name,0x1000,1,2,1,5)]*64)
        tracemalloc.start()
        try:
            functions,units,summary = sy.lists(data,program='bounded')
            encoded = json.dumps(summary).encode()
            _,peak = tracemalloc.get_traced_memory()
        finally: tracemalloc.stop()
        output = len(functions)+len(units)+len(encoded)
        self.assertLess(peak,64*1024*1024)
        self.assertLess(output,5*1024*1024)
        self.assertEqual(len(summary['overlaps']),2016)
        self.assertNotIn(name,encoded.decode())
        print(f'shared maximal names: 64 symbols; peak {peak} bytes; output {output} bytes (bounds 64 MiB / 5 MiB)')
        data = elf_image(records=[(name,0x1000,1,2,1,5)]*257)
        with self.assertRaisesRegex(ReconError,'symbols: capped-program: emitted name bytes exceed'):
            sy.lists(data,program='capped-program')

    def test_emission_cap_counts_utf8_bytes_including_repeated_unit_names(self):
        data = elf_image(records=[('é',0,0,4,0,0xfff1),('f',0x1000,1,2,0,5)])
        # units file name (2), function (1), repeated unit (2), section (5),
        # trailing gap section in CSV and summary (10) = 20 bytes.
        with patch.object(sy,'MAX_EMITTED_NAME_BYTES',20):
            sy.lists(data,program='boundary')
        with patch.object(sy,'MAX_EMITTED_NAME_BYTES',19), self.assertRaisesRegex(ReconError,'boundary: emitted name bytes'):
            sy.lists(data,program='boundary')

    def test_overlap_full_serialized_rows_count_towards_output_cap(self):
        data = elf_image(records=[('f',0x1000,1,2,1,5)]*8)
        # Repeated short names and sections are small; overlap fields dominate.
        with patch.object(sy, 'MAX_EMITTED_NAME_BYTES', 2048), patch.object(sy, 'MAX_OVERLAPS', 1000):
            with self.assertRaisesRegex(ReconError, 'overlap-cap: emitted name bytes exceed'):
                sy.lists(data, program='overlap-cap')
        functions, units, summary = sy.lists(data, program='overlap-cap')
        self.assertEqual(len(summary['overlaps']), 28)
        self.assertGreater(len(json.dumps(summary['overlaps']).encode()), 2048)

    def test_name_pool_boundary_counts_bytes_not_characters(self):
        with patch.object(ident,'MAX_NAME_POOL_BYTES',4):
            reader = ident.Reader('é\0é\0x\0'.encode())
            self.assertEqual(reader.string(0),'é')
            self.assertEqual(reader.string(3),'é')
            self.assertEqual(reader.string_bytes,4)
            with self.assertRaisesRegex(ReconError,'name pool exceeds'):
                reader.string(6)

    def test_each_output_kind_is_reported_as_orphan(self):
        c = self.config()
        for file in sy.OUTPUT_FILES:
            folder = self.root/'targets/orphan'; folder.mkdir(parents=True,exist_ok=True)
            path = folder/file; path.write_text('orphan')
            with self.subTest(file=file):
                self.assertEqual(sy.stale_outputs(c,[]),['targets/orphan/'+file])
                with self.assertRaisesRegex(ReconError,'targets/orphan/'+file): sy.symbols(c)
            path.unlink()
