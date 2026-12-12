"""Declarative runner, derived files, link evidence and ownership guards."""
import contextlib
import io
import os
from pathlib import Path
import stat
import struct
import subprocess
import sys
import unittest
from unittest.mock import patch

from recon import coffproof as cp, kits, kitproof, media, toolchains as tc
from recon.config import ReconError
from recon.packages import read_lock
from support import RootCase
from test_coff_owned import archive, obj, executable, fixture
import test_coff_owned as owned_tests
from test_media_kits import linked_image, builtin_image, pdb_image, coff
import test_media_kits as media_tests
import test_toolchains as toolchain_tests


class DerivedTests(RootCase):
    def test_exact_content_length_mode_and_repeatability(self):
        rule = dict(kind='wine-builtin', source='input', destination='usr/lib/builtin.dll')
        data = builtin_image()
        hashes = []
        for name in ('one', 'two'):
            root = self.root/name; root.mkdir()
            (root/'input').write_bytes(data)
            kits.add_derived(root, [rule])
            output = root/rule['destination']
            self.assertFalse(output.is_symlink())
            self.assertEqual(output.read_bytes(), data[:64]+b'Wine builtin DLL'+bytes(16)+data[96:])
            self.assertEqual(output.stat().st_size, len(data))
            self.assertEqual(stat.S_IMODE(output.stat().st_mode), 0o644)
            hashes.append(tc.root_hash(root))
        self.assertEqual(hashes[0], hashes[1])

    def test_missing_short_and_collision_refused(self):
        rule = dict(kind='wine-builtin', source='input', destination='output')
        for size in (None, 0, 95):
            if size is not None:
                (self.root/'input').write_bytes(bytes(size))
            with self.subTest(size=size), self.assertRaises(ReconError):
                kits.add_derived(self.root, [rule])
            self.assertFalse((self.root/'output').exists())
        (self.root/'input').write_bytes(builtin_image())
        for collision in ('regular', 'symlink', 'directory'):
            target = self.root/'output'
            if collision == 'regular': target.write_bytes(b'keep')
            elif collision == 'symlink': target.symlink_to('missing')
            else: target.mkdir()
            with self.subTest(collision=collision), self.assertRaisesRegex(ReconError, 'destination exists'):
                kits.add_derived(self.root, [rule])
            if target.is_dir(): target.rmdir()
            else: target.unlink()

    def test_declaration_rejects_bad_rules_and_runner_keys(self):
        toolchain_tests.ToolchainTests.kit(self)
        source = self.root/'toolchains/fixture'
        base = (source/'expect.toml').read_text()
        # A kit with one package, without media, uses the same schema.
        prefix = base+'\n[kit]\nkind="compiler"\n[kit.entries.fixture]\nkind="package"\n'
        for suffix in ('\n[kit.runner]\nunknown=true\n',
                       '\n[kit.runner]\ntimeout=0\n',
                       '\n[kit.runner]\nprepare=["wrong"]\n',
                       '\n[kit.runner.environment]\nX=3\n',
                       '\n[[kit.derived]]\nkind="unknown"\nsource="a"\ndestination="b"\n',
                       '\n[[kit.derived]]\nkind="wine-builtin"\nsource="../a"\ndestination="b"\n'):
            (source/'expect.toml').write_text(prefix+suffix)
            with self.subTest(suffix=suffix), self.assertRaises(ReconError):
                kits.load(source, read_lock(source/'lock'))

    def test_unknown_kit_key_and_duplicate_derived_destination(self):
        toolchain_tests.ToolchainTests.kit(self)
        source = self.root/'toolchains/fixture'
        base = (source/'expect.toml').read_text()
        for extra, error in (('unknown=true\n', 'unknown keys'),
                             ('', 'duplicate derived destination')):
            rules = ''.join('\n[[kit.derived]]\nkind="wine-builtin"\nsource="input"\ndestination="'+name+'"\n'
                            for name in ('output', 'OUTPUT')) if not extra else ''
            (source/'expect.toml').write_text(base+'\n[kit]\nkind="compiler"\n'+extra+
                                             '[kit.entries.fixture]\nkind="package"\n'+rules)
            with self.subTest(extra=extra), self.assertRaisesRegex(ReconError, error):
                kits.load(source, read_lock(source/'lock'))

    def test_derived_symlink_source_refused(self):
        (self.root/'regular').write_bytes(builtin_image())
        (self.root/'input').symlink_to('regular')
        with self.assertRaisesRegex(ReconError, 'source missing or not regular'):
            kits.add_derived(self.root, [dict(kind='wine-builtin', source='input', destination='output')])
        self.assertFalse((self.root/'output').exists())

    def test_derived_requires_mz_and_bounded_header_offset(self):
        for offset, magic in ((96, b'no'), (0, b'MZ'), (95, b'MZ'), (128, b'MZ'), (0xffffffff, b'MZ')):
            data = bytearray(builtin_image()); data[:2] = magic
            struct.pack_into('<I', data, 60, offset)
            (self.root/'input').write_bytes(data)
            with self.subTest(offset=offset, magic=magic), self.assertRaisesRegex(ReconError, 'MZ and e_lfanew'):
                kits.add_derived(self.root, [dict(kind='wine-builtin', source='input', destination='output')])
            self.assertFalse((self.root/'output').exists())


class RunnerTests(RootCase):
    create = media_tests.MediaKitTests.create
    engine = media_tests.MediaKitTests.engine
    resolve_build = media_tests.MediaKitTests.resolve_build

    def test_run_dispatches_runner_with_environment_mounts_and_lifecycle(self):
        self.create(); self.resolve_build()
        self.calls.clear(); self.engine_kwargs.clear()
        command = self.expected['version'][0]['command']
        result = tc.run(self.config, 'msvc1310', command, work='cache/work/command', capture=True,
                        readonly_sources=[(self.root/'fixtures', '/inputs')])
        self.assertEqual(result.returncode, self.expected['version'][0]['exits'][0])
        starts = [a for a in self.calls if a[0] == 'run']
        self.assertEqual(len(starts), 1)
        args = starts[0]
        self.assertIn('-d', args)
        self.assertIn(str(self.root)+':/checkout:ro', args)
        self.assertIn(str(self.root/'cache/work/command')+':/work:rw', args)
        self.assertIn('type=bind,src='+str(self.root/'fixtures')+',dst=/inputs,readonly', args)
        for key, value in self.kit['runner']['environment'].items():
            self.assertIn(key+'='+value, args)
        executions = [a for a in self.calls if a[0] == 'exec']
        self.assertEqual([a[4:] for a in executions],
                         self.kit['runner']['prepare']+[command, self.kit['runner']['shutdown']])
        self.assertEqual({a[3] for a in executions}, {args[args.index('--name')+1]})
        self.assertEqual([a for a in self.calls if a[0] == 'rm'][-1][-1], executions[0][3])

    def test_prepare_once_before_all_tools_and_shutdown_same_container(self):
        self.create(); self.resolve_build()
        self.calls.clear(); self.engine_kwargs.clear()
        self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)  # no ownership claims
        starts = [a for a in self.calls if a[0] == 'run']
        self.assertEqual(len(starts), 1)
        args = starts[0]
        for flag in ('--network=none', '--read-only', '--tmpfs', '--pull=never'):
            self.assertIn(flag, args)
        self.assertIn('/tmp:rw,exec,mode=1777', args)
        self.assertFalse(any('/checkout' in a for a in args))
        for key, value in self.kit['runner']['environment'].items():
            self.assertIn(key+'='+value, args)
        executions = [a for a in self.calls if a[0] == 'exec']
        steps = len(self.kit['runner']['prepare'])
        self.assertEqual([a[4:] for a in executions[:steps]], self.kit['runner']['prepare'])
        self.assertEqual(executions[-1][4:], self.kit['runner']['shutdown'])
        self.assertEqual(len({a[3] for a in executions}), 1)
        self.assertEqual(executions[steps][4:], self.expected['version'][0]['command'])
        for a, kw in zip(self.calls, self.engine_kwargs):
            if a[0] in ('run', 'exec'):
                self.assertEqual(kw['stdin'], subprocess.DEVNULL)
                self.assertEqual(kw['timeout'], 60)
        self.assertFalse(list((self.root/'cache/work').glob('proof-*')))

    def test_prepare_failure_and_timeout_fail_proof_with_command(self):
        for timeout in (False, True):
            with self.subTest(timeout=timeout):
                if not hasattr(self, 'config'): self.create(); self.resolve_build()
                self.calls.clear()
                actual = self.engine
                prepare = self.kit['runner']['prepare'][0]
                def engine(config, args, **kw):
                    if args[0] == 'exec' and args[4:] == prepare:
                        self.calls.append(args)
                        self.engine_kwargs.append(kw)
                        if timeout:
                            raise subprocess.TimeoutExpired(args, kw['timeout'])
                        return subprocess.CompletedProcess(args, 3, '', 'prefix failed')
                    return actual(config, args, **kw)
                with patch('recon.toolchains.engine', side_effect=engine):
                    self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)
                report = (self.root/'toolchains/msvc1310/proof.md').read_text()
                self.assertIn('runner prepare:', report)
                self.assertIn(prepare[-1], report)
                self.assertIn('time limit 60s' if timeout else 'prefix failed', report)
                self.assertIn('Identity: FAIL', report)
                executions = [a[4:] for a in self.calls if a[0] == 'exec']
                self.assertEqual(executions, [prepare, self.kit['runner']['shutdown']])

    def test_failed_shutdown_preserves_prepare_failure_report(self):
        self.create(); self.resolve_build()
        real = self.engine
        def engine(config, args, **kw):
            if args[0] == 'exec' and args[4:] in (self.kit['runner']['prepare'][0], self.kit['runner']['shutdown']):
                return subprocess.CompletedProcess(args, 1, '', 'prefix unavailable')
            return real(config, args, **kw)
        with patch('recon.toolchains.engine', side_effect=engine), contextlib.redirect_stderr(io.StringIO()) as error:
            self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)
        report = (self.root/'toolchains/msvc1310/proof.md').read_text()
        self.assertIn('runner prepare:', report)
        self.assertIn('prefix unavailable', report)
        self.assertIn('runner shutdown:', error.getvalue())

    def test_tool_timeout_is_named_and_container_removed(self):
        self.create(); self.resolve_build()
        command = self.expected['version'][0]['command']
        actual = self.engine
        def engine(config, args, **kw):
            if args[0] == 'exec' and args[4:] == command:
                self.assertEqual(kw['timeout'], 0.25)
                raise subprocess.TimeoutExpired(args, kw['timeout'])
            return actual(config, args, **kw)
        kit = dict(self.kit, runner=dict(self.kit['runner'], timeout=0.25))
        with patch('recon.toolchains.engine', side_effect=engine):
            with self.assertRaisesRegex(ReconError, 'time limit 0.25s.*cl.exe'):
                with tc.proof_runner(self.config, 'msvc1310', kit) as execute:
                    execute(command, capture=True)
        self.assertTrue(any(a[0] == 'rm' for a in self.calls))
        self.assertFalse(list((self.root/'cache/work').glob('run-*')))

    def test_real_subprocess_timeout_not_only_mock_exception(self):
        c = toolchain_tests.ToolchainTests.kit(self)
        script = self.root/'hanging-engine'
        script.write_text('#!'+sys.executable+'\nimport sys,time\nif sys.argv[1] == "exec": time.sleep(10)\n')
        script.chmod(0o755)
        c.data['container']['engine'] = str(script)
        with self.assertRaisesRegex(ReconError, 'time limit 0.2s.*blocked'):
            with tc.proof_runner(c, 'fixture', {'runner': {'timeout': 0.2}}) as execute:
                execute(['blocked'], capture=True)


class LinkCheckTests(RootCase):
    def link_checks(self, image=None, pdb=None, object_data=None):
        spec = dict(object='link-check.obj', tool_id=95, build=3077, output='out.exe', pdb='link-check.pdb', pdb_folder='Z:\\work\\',
                    linker_version='7.10', records=[dict(tool_id=90, build=3077), dict(tool_id=95, build=3077)])
        (self.root/'out.exe').write_bytes(linked_image() if image is None else image)
        (self.root/'link-check.pdb').write_bytes(pdb_image() if pdb is None else pdb)
        (self.root/'link-check.obj').write_bytes(coff() if object_data is None else object_data)
        directory = os.open(self.root, os.O_RDONLY | os.O_DIRECTORY)
        try:
            return kitproof.check_link(spec, directory)
        finally:
            os.close(directory)

    def test_rsds_path_guid_age_and_object_identity_are_required(self):
        self.assertTrue(all(ok for _, ok, _, _ in self.link_checks()))
        for broken in ('non-RSDS', 'suffix', 'folder', 'GUID', 'age', 'compiler PDB', 'object tool', 'object build'):
            image = bytearray(linked_image()); pdb = pdb_image(); object_data = coff()
            target = 'debug PDB name'
            if broken == 'non-RSDS': image[0x440:0x444] = b'NB10'
            if broken == 'suffix': image[0x440+24+8] ^= 1
            if broken == 'folder': image[0x440+24+3] ^= 1
            if broken in ('GUID', 'compiler PDB'):
                pdb = pdb_image(guid=b'X'*16); target = 'PDB GUID'
            if broken == 'age': pdb = pdb_image(age=1); target = 'PDB age'
            if broken == 'object tool': object_data = coff(tool=96); target = 'object @comp.id'
            if broken == 'object build': object_data = coff(build=3078); target = 'object @comp.id'
            checks = self.link_checks(image, pdb, object_data)
            with self.subTest(broken=broken):
                self.assertFalse(dict((label, ok) for label, ok, _, _ in checks)['link check '+target], checks)
                self.assertFalse(all(ok for _, ok, _, _ in checks))

    def test_pdb_path_ignores_case(self):
        image = bytearray(linked_image())
        image[0x440+24:0x440+24+22] = image[0x440+24:0x440+24+22].lower()
        self.assertTrue(all(ok for _, ok, _, _ in self.link_checks(image=image)))

    def test_msf_bounds_and_information_stream_required(self):
        cases = [pdb_image()[:32], pdb_image()[:-1]]
        for offset, value in ((32, 0), (32, 513), (40, 0xffffffff), (44, 0xffffffff),
                              (48, 1), (52, 5), (1024, 5), (1536, 0xffffffff),
                              (1544, 0xffffffff), (1544, 12), (1544, 0xfffffffe), (1548, 5)):
            data = bytearray(pdb_image()); struct.pack_into('<I', data, offset, value)
            cases.append(bytes(data))
        for data in cases:
            with self.subTest(data=data[:56]), self.assertRaises(ReconError):
                kitproof.pdb_identity(data)

    def test_information_stream_follows_noncontiguous_block_lists(self):
        data = bytearray(pdb_image(guid=bytes(range(16)), age=7))
        data.extend(bytes(3*512))
        struct.pack_into('<I', data, 40, 8)
        struct.pack_into('<I', data, 44, 24)
        # A present stream 0 precedes stream 1's two noncontiguous blocks.
        struct.pack_into('<6I', data, 3*512, 2, 512, 540, 5, 7, 4)
        data[7*512:7*512+28] = data[4*512:4*512+28]
        data[4*512:4*512+28] = bytes(28)
        self.assertEqual(kitproof.pdb_identity(bytes(data)), (bytes(range(16)), 7))

    def test_link_output_names_must_be_plain_filenames(self):
        base = dict(version=[dict(name='tool', command=['tool'], expected='v', exits=[0])],
                    link_check=dict(object='link-check.obj', tool_id=95, build=3077, compile=['compile'], link=['link'], output='out.exe', pdb='out.pdb',
                                    pdb_folder='Z:\\work\\', linker_version='7.10', records=[dict(tool_id=95, build=3077)]))
        kitproof.validate(base, True)
        for key in ('output', 'pdb', 'object'):
            for name in ('../out', 'folder/out', '/out', 'folder\\out', 'C:out', '.', '', 'out\0'):
                spec = dict(base, link_check=dict(base['link_check'], **{key: name}))
                with self.subTest(key=key, name=name), self.assertRaises(ReconError):
                    kitproof.validate(spec, True)
        for folder in ('work\\', 'Z:\\work', 'Z:\\work\\..\\', '', 1):
            with self.subTest(folder=folder), self.assertRaises(ReconError):
                kitproof.validate(dict(base, link_check=dict(base['link_check'], pdb_folder=folder)), True)

    def test_each_condition_independently_required(self):
        spec = {'object': 'link-check.obj', 'tool_id': 95, 'build': 3077, 'compile': ['compile'], 'link': ['link'], 'output': 'out.exe',
                'pdb': 'link-check.pdb', 'pdb_folder': 'Z:\\work\\',
                'linker_version': '7.10', 'records': [{'tool_id': 90, 'build': 3077}, {'tool_id': 95, 'build': 3077}]}
        for broken in (None, 'PE', 'version', 'linker record', 'compiler record', 'linker count', 'compiler count', 'debug', 'PDB missing', 'PDB signature'):
            data = bytearray(linked_image())
            if broken == 'PE': data[:2] = b'no'
            if broken == 'version': data[0x11a] = 8
            if broken in ('linker record', 'compiler record', 'linker count', 'compiler count'):
                offset = 0xa8 if broken.startswith('linker') else 0x98
                if broken.endswith('count'): offset += 4
                value, = struct.unpack_from('<I', data, offset)
                key, = struct.unpack_from('<I', data, 0xb4)
                struct.pack_into('<I', data, offset, key if broken.endswith('count') else value ^ 1)
            if broken == 'debug': struct.pack_into('<II', data, 0x118+96+6*8, 0, 0)
            (self.root/'out.exe').write_bytes(data)
            pdb = self.root/'link-check.pdb'
            if pdb.exists(): pdb.unlink()
            if broken != 'PDB missing':
                pdb.write_bytes(b'bad' if broken == 'PDB signature' else pdb_image())
            (self.root/'link-check.obj').write_bytes(coff())
            directory = os.open(self.root, os.O_RDONLY | os.O_DIRECTORY)
            try:
                checks = kitproof.check_link(spec, directory)
            finally:
                os.close(directory)
            with self.subTest(broken=broken):
                labels = {label: ok for label, ok, _, _ in checks}
                target = {'PE': 'PE',
                          'version': 'linker version', 'linker record': 'build-tool 90',
                          'compiler record': 'build-tool 95', 'linker count': 'build-tool 90',
                          'compiler count': 'build-tool 95', 'debug': 'debug PDB name',
                          'PDB missing': 'PDB exists', 'PDB signature': 'PDB 7 signature'}
                if broken:
                    self.assertFalse(labels['link check '+target[broken]], checks)
                self.assertEqual(all(ok for _, ok, _, _ in checks), broken is None, checks)


class OwnedGuardsTests(unittest.TestCase):
    def test_section_extent_uses_minimum_including_zero(self):
        data = executable(b'A'*16+b'B'*16)
        piece = cp.Piece('x', 'x.obj', b'B'*16, b'\1'*16, [])
        for vsize in (0, 16, 64):
            changed = bytearray(data)
            struct.pack_into('<I', changed, 0x118+224+8, vsize)
            image = cp.Executable(bytes(changed))
            self.assertEqual(image.sections[0][1], min(vsize, 32))
            self.assertEqual(image.hits(piece), [0x1010] if vsize == 64 else [])

    def test_relocation_crossing_and_overlap_are_piece_failures(self):
        for rels, funcs, message in (
                (((8, 0, 6),), (('_entry', 0), ('_next', 10)), 'relocation crosses piece boundary'),
                (((4, 0, 6), (6, 0, 20)), (('_entry', 0),), 'overlapping relocation fields')):
            piece = cp.object_pieces(obj(b'A'*40, functions=funcs, relocations=rels), 'x.obj')[0]
            self.assertEqual(piece.error, message)

    def test_padding_is_stripped_only_when_unmasked(self):
        piece = cp.object_pieces(obj(b'A'*20+b'\x90'*4, relocations=((20, 0, 6),)), 'x.obj')[0]
        self.assertEqual(piece.code, b'A'*20+b'\x90'*4)
        self.assertEqual(piece.mask[-4:], bytes(4))

    def test_only_function_type_in_code_sections_is_evidence(self):
        data = bytearray(obj(b'A'*32))
        symoff, = struct.unpack_from('<I', data, 8)
        struct.pack_into('<H', data, symoff+14, 0)
        self.assertEqual(cp.object_pieces(bytes(data), 'x.obj'), [])
        self.assertEqual(cp.object_pieces(obj(b'A'*32, flags=0x40000040), 'x.obj'), [])

    def test_ordinal_imports_are_skipped(self):
        data = bytearray(executable(b'A'*32))
        raw = cp.Executable(data).sections[2][2]
        struct.pack_into('<I', data, raw+0x40, 0x80000012)
        self.assertEqual(cp.Executable(data).imports, {})

    def test_shared_import_tables_refused_with_linear_step_count(self):
        data = bytearray(executable(b'A'*32))
        raw = cp.Executable(data).sections[2][2]
        # Ordinals avoid duplicate named-slot checks, and expose repeated scans.
        struct.pack_into('<I', data, raw+0x40, 0x80000012)
        struct.pack_into('<IIIII', data, raw+20, 0x3040, 0, 0, 0x3060, 0x3050)
        image = cp.Executable.__new__(cp.Executable)
        with self.assertRaisesRegex(ReconError, 'position already walked'):
            image.__init__(bytes(data))
        self.assertEqual(image.import_steps, 3)
        # Address table sharing must be rejected even with distinct lookup tables.
        struct.pack_into('<I', data, raw+20, 0x3070)
        struct.pack_into('<II', data, raw+0x70, 0x80000012, 0)
        image = cp.Executable.__new__(cp.Executable)
        with self.assertRaisesRegex(ReconError, 'position already walked'):
            image.__init__(bytes(data))
        self.assertEqual(image.import_steps, 3)

    def test_import_step_budget_by_file_size(self):
        # Instrument mapped access to isolate the global bound from range guards.
        image = cp.Executable(executable(b'A'*32))
        image.import_steps = len(image.reader.data)
        with self.assertRaisesRegex(ReconError, 'step limit'):
            image.read_imports(0x3000, 40)
        self.assertEqual(image.import_steps, len(image.reader.data)+1)

    def test_short_search_seed_is_trivial_even_with_16_unmasked_bytes(self):
        code = b'ABC'+bytes(4)
        data = obj(code*6, relocations=tuple((i*7+3, 0, 6) for i in range(6)))
        library = cp.archive(archive([('x.obj/', data)]))
        piece = library['x.obj'][0]
        self.assertEqual(piece.unmasked, 18)
        self.assertFalse(piece.searchable)
        report = cp.compare(library, {'library': 'lib/x.lib', 'entry': '_entry', 'pieces': {'_entry': 'x.obj'}}, executable(code*6))
        self.assertIn('trivial claimed piece', cp.report_text(report))
        self.assertFalse(report['passed'])
        report = cp.compare(library, {'pieces': {}}, executable(code*6))
        self.assertEqual(report['unclaimed']['trivial'], ['_entry (x.obj)'])

    def test_claim_case_conflict_refused(self):
        with self.assertRaisesRegex(ReconError, 'keys differ only in case'):
            cp.validate({'library': 'lib/a', 'entry': '_entry', 'pieces': {'_entry': 'x.obj', '_Entry': 'x.obj'}})

    def test_import_dll_exact_name_and_missing_library_record(self):
        lib, spec, data, _ = fixture()
        text = cp.Executable(data).sections[0][4]
        for imported in ('PrefixFixture', 'FixtureSuffix', 'fixture'):
            report = cp.compare(cp.archive(lib), spec, executable(text, imported=imported))
            self.assertFalse(report['passed'])
            self.assertEqual(report['counts']['imports_different'], 1)
        library = cp.archive(lib)
        for dll, expected in (('fixture.DLL', True), ('OTHER.dll', False)):
            library.imports['__imp__Fixture@4'] = (dll, 'Fixture')
            self.assertEqual(cp.compare(library, spec, data)['passed'], expected)
        library.imports.clear()
        self.assertFalse(cp.compare(library, spec, data)['passed'])

    def test_relocations_relative_to_nonzero_section_address(self):
        _, _, _, data = fixture()
        changed = bytearray(data)
        struct.pack_into('<I', changed, 32, 0x1200)
        relstart, = struct.unpack_from('<I', changed, 44)
        for i in range(4):
            offset, = struct.unpack_from('<I', changed, relstart+i*10)
            struct.pack_into('<I', changed, relstart+i*10, offset+0x1200)
        self.assertEqual(cp.object_pieces(bytes(changed), 'x.obj'), cp.object_pieces(data, 'x.obj'))


class ProofRegressionTests(RootCase):
    create = media_tests.MediaKitTests.create
    engine = media_tests.MediaKitTests.engine
    resolve_build = media_tests.MediaKitTests.resolve_build
    configure_owned = owned_tests.CoffProofIntegrationTests.configure_owned

    def test_compiler_pdb_cannot_stand_in_for_linker_pdb(self):
        self.configure_owned()
        real = self.engine
        def engine(config, args, **kw):
            result = real(config, args, **kw)
            if args[0] == 'exec' and args[4:] == self.expected['link_check']['link']:
                start = next(a for a in reversed(self.calls) if a[0] == 'run' and '-d' in a)
                work = Path(next(a.removesuffix(':/work:rw') for a in start if a.endswith(':/work:rw')))
                (work/'link-check.pdb').write_bytes((work/'link-compile.pdb').read_bytes())
            return result
        with patch('recon.toolchains.engine', side_effect=engine), contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)
        self.assertEqual(output.getvalue().splitlines()[-1],
                         'msvc1310: identity PASS; compiler-owned code PASS; link check FAIL')
        self.assertIn('link check PDB GUID: FAIL', (self.root/'toolchains/msvc1310/proof.md').read_text())

    def test_shutdown_failure_alone_returns_nonzero_without_pass_report(self):
        self.configure_owned()
        real = self.engine
        def engine(config, args, **kw):
            result = real(config, args, **kw)
            if args[0] == 'exec' and args[4:] == self.kit['runner']['shutdown']:
                result.returncode = 1
            return result
        with patch('recon.toolchains.engine', side_effect=engine), contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(media_tests.main(['--root', str(self.root), 'toolchain', 'prove', 'msvc1310']), 2)
        self.assertNotIn('PASS', output.getvalue())
        self.assertFalse((self.root/'toolchains/msvc1310/proof.md').exists())
        self.assertTrue(any(a[0] == 'rm' for a in self.calls))

    def test_output_files_are_read_only_after_container_removal(self):
        self.configure_owned()
        self.calls.clear()
        real = tc.read_work_file
        def read(directory, filename):
            commands = [a[0] for a in self.calls if a[0] in ('run', 'exec', 'rm')]
            self.assertEqual(commands[-1], 'rm', filename)
            return real(directory, filename)
        with patch('recon.toolchains.read_work_file', side_effect=read) as reader:
            self.assertEqual(tc.prove(self.config, 'msvc1310'), 0)
        self.assertEqual({call.args[1] for call in reader.call_args_list},
                         {'probe-0.obj', 'probe-1.obj', 'probe-2.obj', 'link-check.obj', 'link-check.exe', 'link-check.pdb'})

    def test_failed_removal_prevents_output_reads_and_pass(self):
        self.configure_owned()
        real = self.engine
        def engine(config, args, **kw):
            result = real(config, args, **kw)
            if args[0] == 'rm': result.returncode = 1
            return result
        with patch('recon.toolchains.engine', side_effect=engine), patch('recon.toolchains.read_work_file') as reader:
            with self.assertRaisesRegex(ReconError, 'outputs cannot be read'):
                tc.prove(self.config, 'msvc1310')
        reader.assert_not_called()
        self.assertFalse((self.root/'toolchains/msvc1310/proof.md').exists())

    def test_compile_or_link_failure_alone_controls_verdict_and_exit(self):
        self.configure_owned()
        real = self.engine
        for key in ('compile', 'link'):
            def engine(config, args, **kw):
                result = real(config, args, **kw)
                if args[0] == 'exec' and args[4:] == self.expected['link_check'][key]:
                    result.returncode = 1
                return result
            with self.subTest(key=key), patch('recon.toolchains.engine', side_effect=engine), contextlib.redirect_stdout(io.StringIO()) as output:
                self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)
            self.assertEqual(output.getvalue().splitlines()[-1],
                             'msvc1310: identity PASS; compiler-owned code PASS; link check FAIL')

    def test_kit_without_link_declaration_retains_verdict(self):
        self.configure_owned()
        path = self.root/'toolchains/msvc1310/expect.toml'
        text = path.read_text()
        begin = text.index('[link_check]')
        end = text.index('[[original]]', begin)
        path.write_text(text[:begin]+text[end:])
        tc.setup(self.config, 'msvc1310')
        with contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(tc.prove(self.config, 'msvc1310'), 0)
        self.assertEqual(output.getvalue().splitlines()[-1],
                         'msvc1310: identity PASS; compiler-owned code PASS')
        self.assertNotIn('link check', (path.parent/'proof.md').read_text().lower())

    def test_one_original_without_pieces_fails(self):
        self.configure_owned()
        path = self.root/'toolchains/msvc1310/expect.toml'
        text = path.read_text().replace('pieces = {"_entry"="code.obj", "__target"="code.obj"}', '', 1)
        path.write_text(text)
        tc.setup(self.config, 'msvc1310')
        with contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)
        self.assertIn('compiler-owned code FAIL', output.getvalue())
        self.assertIn('FAIL: no pieces declared.', (path.parent/'proof.md').read_text())

    def test_crlf_locks_and_archive_listing_fields_refused(self):
        path = self.root/'lock'
        path.write_bytes(('a'*64+' 1 https://example.invalid/a fixture 1 - -\r\n').encode())
        with self.assertRaisesRegex(ReconError, 'LF'):
            read_lock(path)
        for reader, listing in (('7z', 'Path = a\r\nMode = \r\n\r\n'), ('msiextract', 'a\r\n')):
            with self.subTest(reader=reader), self.assertRaisesRegex(ReconError, 'LF'):
                media.listing_paths(reader, listing)

    def test_gcc_undeclared_version_exit_fails_identity(self):
        c = toolchain_tests.ToolchainTests.kit(self); tc.setup(c, 'fixture')
        real = tc.run
        def run(config, name, command, **kw):
            result = real(config, name, command, **kw)
            if command[-1] == '--version' and command[0] != 'as':
                result.returncode = 7
            return result
        with patch('recon.toolchains.run', side_effect=run):
            self.assertEqual(tc.prove(c, 'fixture'), 1)
        self.assertIn('compiler: FAIL', (self.root/'toolchains/fixture/proof.md').read_text())
