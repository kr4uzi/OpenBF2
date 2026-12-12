"""Independent regression cases for runner cleanup and proof-file bounds."""
import contextlib
import io
import os
import struct
import subprocess
from unittest.mock import patch

from recon import kitproof, kits, toolchains as tc
from recon.__main__ import main
from recon.config import Config, ReconError, positive_seconds
from recon.lifetime import CommandInterrupted
from recon.packages import read_lock
from support import RootCase
from test_media_kits import pdb_image, linked_image, coff
import test_media_kits as media_tests
import test_toolchains as toolchain_tests


def changed(data, offset, value):
    result = bytearray(data)
    struct.pack_into('<I', result, offset, value)
    return bytes(result)


class CleanupTests(RootCase):
    create = media_tests.MediaKitTests.create
    engine = media_tests.MediaKitTests.engine
    resolve_build = media_tests.MediaKitTests.resolve_build

    def test_tool_interrupt_with_failed_removal_exits_130(self):
        self.create(); self.resolve_build()
        command = self.expected['version'][0]['command']
        real = self.engine
        def engine(config, args, **kw):
            if args[0] == 'exec' and args[4:] == command:
                raise CommandInterrupted()
            return real(config, args, **kw)
        # Only removal fails; prepare and shutdown remain valid.
        with patch('recon.toolchains.engine', side_effect=engine), \
             patch('recon.toolchains.remove_container', return_value=False), \
             contextlib.redirect_stderr(io.StringIO()) as notes:
            self.assertEqual(main(['--root', str(self.root), 'toolchain', 'run', 'msvc1310', '--', *command]), 130)
        self.assertIn('outputs cannot be read', notes.getvalue())

    def test_caught_tool_timeout_then_failed_removal_raises_without_output_reads(self):
        self.create(); self.resolve_build()
        command = self.expected['version'][0]['command']
        real = self.engine
        def engine(config, args, **kw):
            if args[0] == 'exec' and args[4:] == command:
                raise subprocess.TimeoutExpired(args, kw['timeout'])
            return real(config, args, **kw)
        # The proof catches the tool error inside the runner's context.
        # Successful shutdown must not suppress a subsequent removal error.
        with patch('recon.toolchains.engine', side_effect=engine), \
             patch('recon.toolchains.remove_container', return_value=False), \
             patch('recon.toolchains.read_work_file', wraps=tc.read_work_file) as reader:
            with self.assertRaisesRegex(ReconError, 'runner container removal failed; outputs cannot be read'):
                tc.prove(self.config, 'msvc1310')
        reader.assert_not_called()
        self.assertFalse((self.root/'toolchains/msvc1310/proof.md').exists())

    def test_caught_tool_failure_does_not_suppress_shutdown_failure(self):
        self.create(); self.resolve_build()
        command = self.expected['version'][0]['command']
        real = self.engine
        def engine(config, args, **kw):
            if args[0] == 'exec' and args[4:] == command:
                raise subprocess.TimeoutExpired(args, kw['timeout'])
            result = real(config, args, **kw)
            if args[0] == 'exec' and args[4:] == self.kit['runner']['shutdown']:
                result.returncode = 1
            return result
        with patch('recon.toolchains.engine', side_effect=engine), \
             patch('recon.toolchains.read_work_file', wraps=tc.read_work_file) as reader:
            with self.assertRaisesRegex(ReconError, 'runner shutdown:'):
                tc.prove(self.config, 'msvc1310')
        reader.assert_not_called()

    def test_caller_except_block_does_not_hide_removal_failure(self):
        self.create(); self.resolve_build()
        command = self.expected['version'][0]['command']
        try:
            raise ValueError('caller caught failure')
        except ValueError:
            with patch('recon.toolchains.remove_container', return_value=False), self.assertRaisesRegex(ReconError, 'container removal failed'):
                with tc.proof_runner(self.config, 'msvc1310', self.kit) as execute:
                    execute(command, capture=True)

    def test_shutdown_error_includes_a_caught_command_failure(self):
        self.create(); self.resolve_build()
        command = self.expected['version'][0]['command']
        real = self.engine
        def engine(config, args, **kw):
            if args[0] == 'exec' and args[4:] == command:
                raise subprocess.TimeoutExpired(args, kw['timeout'])
            result = real(config, args, **kw)
            if args[0] == 'exec' and args[4:] == self.kit['runner']['shutdown']:
                result.returncode = 1
            return result
        with patch('recon.toolchains.engine', side_effect=engine):
            with self.assertRaises(ReconError) as caught:
                with tc.proof_runner(self.config, 'msvc1310', self.kit) as execute:
                    try:
                        execute(command)
                    except ReconError:
                        pass
        self.assertIn('runner command: time limit', str(caught.exception))
        self.assertIn('runner shutdown:', str(caught.exception))

    def test_prepare_failure_with_failed_removal_keeps_prepare_error(self):
        self.create(); self.resolve_build()
        command = self.expected['version'][0]['command']
        real = self.engine
        def engine(config, args, **kw):
            if args[0] == 'exec' and args[4:] == self.kit['runner']['prepare'][0]:
                raise ReconError('prepare unavailable')
            return real(config, args, **kw)
        with patch('recon.toolchains.engine', side_effect=engine), \
             patch('recon.toolchains.remove_container', return_value=False), \
             contextlib.redirect_stderr(io.StringIO()) as notes:
            self.assertEqual(main(['--root', str(self.root), 'toolchain', 'run', 'msvc1310', '--', *command]), 2)
        self.assertIn('runner prepare:', notes.getvalue())
        self.assertTrue(notes.getvalue().rstrip().endswith('prepare unavailable'))


class LimitTests(RootCase):
    def test_seconds_upper_bound_in_config_and_kit(self):
        self.assertEqual(positive_seconds(86400, 'limit'), 86400)
        with self.assertRaisesRegex(ReconError, 'limit.*86400'):
            positive_seconds(86401, 'limit')
        for field in ('timeout', 'extract_timeout'):
            self.configure(extra=f'[container]\n{field}=86401\n')
            with self.subTest(field=field), self.assertRaisesRegex(ReconError, 'container.'+field):
                Config(self.root)
        self.configure()
        toolchain_tests.ToolchainTests.kit(self)
        source = self.root/'toolchains/fixture'
        base = (source/'expect.toml').read_text()
        for declaration, message in (('timeout=86401\n', '86400'),
                                     ('timeout=10\n[kit.runner]\ntimeout=60\n', 'kit.timeout.*kit.runner')):
            (source/'expect.toml').write_text(base+'\n[kit]\nkind="compiler"\n'+declaration+
                                             '[kit.entries.fixture]\nkind="package"\n')
            with self.subTest(declaration=declaration), self.assertRaisesRegex(ReconError, message):
                kits.load(source, read_lock(source/'lock'))


class PDBBoundsTests(RootCase):
    def rejected(self, data, message):
        with self.assertRaisesRegex(ReconError, message):
            kitproof.pdb_identity(data)

    def test_file_size_equals_block_product(self):
        self.rejected(pdb_image()+b'\0', 'file size must equal')

    def sized_image(self, block_size):
        data = bytearray(5*block_size)
        data[:32] = kitproof.PDB_SIGNATURE
        struct.pack_into('<6I', data, 32, block_size, 1, 5, 16, 0, 2)
        struct.pack_into('<I', data, 2*block_size, 3)
        struct.pack_into('<4I', data, 3*block_size, 2, 0, 28, 4)
        struct.pack_into('<III16s', data, 4*block_size, 20000404, 123, 0, bytes(16))
        return bytes(data)

    def test_block_size_power_of_two(self):
        self.rejected(self.sized_image(513), 'power of two')

    def test_block_size_range(self):
        for size in (256, 131072):
            self.rejected(self.sized_image(size), 'block size outside')

    def test_directory_size_within_file(self):
        # Only six directory blocks requested; map still fits in one block.
        self.rejected(changed(pdb_image(), 44, 2561), 'directory size exceeds')

    def test_directory_map_fits_one_block(self):
        data = bytearray(pdb_image()); data.extend(bytes(125*512))
        data = changed(data, 40, 130)
        self.rejected(changed(data, 44, 129*512), 'map exceeds one block')

    def test_at_least_two_streams(self):
        self.rejected(changed(pdb_image(), 1536, 1), 'at least two streams')

    def test_stream_count_upper_bound(self):
        self.rejected(changed(pdb_image(), 1536, 4), 'stream count exceeds')

    def test_stream_size_bound(self):
        data = bytearray(changed(pdb_image(), 44, 36))
        # Enough directory entries and valid repeated pages for the declared size.
        struct.pack_into('<9I', data, 1536, 2, 0, 2561, 4, 4, 4, 4, 4, 4)
        self.rejected(bytes(data), 'stream exceeds file size')

    def test_per_stream_page_list_bound(self):
        # Empty stream 0; stream 1 needs two pages, but only one index fits.
        self.rejected(changed(pdb_image(), 1544, 513), 'page list exceeds directory')

    def test_block_index_in_map(self):
        self.rejected(changed(pdb_image(), 1024, 5), 'block index out of range')

    def test_block_index_in_stream_page_list(self):
        data = bytearray(changed(pdb_image(), 44, 20))
        # Stream 0 is not read for identity; its bad page must still be checked.
        struct.pack_into('<5I', data, 1536, 2, 1, 28, 5, 4)
        self.rejected(bytes(data), 'block index out of range')

    def test_nil_stream_is_skipped_without_consuming_a_page(self):
        data = changed(pdb_image(age=9), 1540, 0xffffffff)
        self.assertEqual(kitproof.pdb_identity(data), (bytes(16), 9))

    def test_information_stream_minimum_length(self):
        # Requiring 27 bytes otherwise still leaves a valid single-page stream.
        self.rejected(changed(pdb_image(), 1544, 27), 'at least 28 bytes')

    def test_information_stream_version(self):
        self.rejected(changed(pdb_image(), 2048, 20000403), 'version must be at least')
        self.assertEqual(kitproof.pdb_identity(changed(pdb_image(), 2048, 20000405)), (bytes(16), 0))

    def test_rsds_length_excludes_any_trailing_data(self):
        data = linked_image()
        length = struct.unpack_from('<I', data, 0x410)[0]
        # The existing complete path/GUID/age remain valid, including the NUL.
        data = changed(data, 0x410, length+1)
        with self.assertRaisesRegex(ReconError, 'RSDS length'):
            kitproof.debug_pdb(data)

    def test_nul_in_absolute_pdb_folder(self):
        spec = dict(version=[dict(name='v', command=['v'], expected='v', exits=[0])],
            link_check=dict(compile=['cc'], link=['ld'], object='probe.obj', tool_id=12, build=34,
                output='a.exe', pdb='a.pdb', pdb_folder='Z:\\work\0\\', linker_version='1.00',
                records=[dict(tool_id=12, build=34)]))
        with self.assertRaisesRegex(ReconError, 'pdb_folder'):
            kitproof.validate(spec, True)
        spec['link_check']['pdb_folder'] = 'Z:\\work\\'
        kitproof.validate(spec, True)

    def test_filename_errors_name_each_rejected_key(self):
        for key in ('output', 'pdb', 'object'):
            for value in ('../a', 'a/b', 'a\\b', 'C:a', 'a\0', ''):
                with self.subTest(key=key, value=value), self.assertRaisesRegex(ReconError, 'link_check.'+key):
                    kitproof.filename(value, key)

    def test_link_object_name_and_identity_come_from_declaration(self):
        spec = dict(object='different.obj', tool_id=12, build=34, output='a.exe', pdb='link-check.pdb',
                    pdb_folder='Z:\\work\\', linker_version='7.10', records=[dict(tool_id=90, build=3077)])
        (self.root/'different.obj').write_bytes(coff(tool=12, build=34))
        (self.root/'a.exe').write_bytes(linked_image())
        (self.root/'link-check.pdb').write_bytes(pdb_image())
        directory = os.open(self.root, os.O_RDONLY | os.O_DIRECTORY)
        try:
            checks = kitproof.check_link(spec, directory)
            self.assertEqual(checks[0][1:], (True, '(12, 34)', '(12, 34)'))
            self.assertTrue(all(ok for _, ok, _, _ in checks), checks)
        finally:
            os.close(directory)

    def test_link_object_declaration_requires_bounded_integers(self):
        base = dict(version=[dict(name='v', command=['v'], expected='v', exits=[0])],
            link_check=dict(compile=['cc'], link=['ld'], object='probe.obj', tool_id=12, build=34,
                output='a.exe', pdb='a.pdb', pdb_folder='Z:\\work\\', linker_version='1.00',
                records=[dict(tool_id=12, build=34)]))
        kitproof.validate(base, True)
        for key in ('object', 'tool_id', 'build'):
            spec = dict(base, link_check=dict(base['link_check']))
            del spec['link_check'][key]
            with self.subTest(missing=key), self.assertRaisesRegex(ReconError, 'invalid link_check'):
                kitproof.validate(spec, True)
        for key in ('tool_id', 'build'):
            for value in (True, '12', -1, 65536):
                spec = dict(base, link_check=dict(base['link_check'], **{key: value}))
                with self.subTest(key=key, value=value), self.assertRaisesRegex(ReconError, 'invalid link_check'):
                    kitproof.validate(spec, True)


class RunnerUnwindTests(RootCase):
    create = CleanupTests.create
    engine = CleanupTests.engine
    resolve_build = CleanupTests.resolve_build
    def test_pre_yield_exception_survives_failed_container_removal(self):
        self.create(); self.resolve_build()
        with patch.object(tc, 'validate_work', side_effect=ReconError('invalid work before yield')), \
             patch.object(tc, 'remove_container', return_value=False) as removal, \
             contextlib.redirect_stderr(io.StringIO()) as notes:
            with self.assertRaisesRegex(ReconError, '^invalid work before yield$'):
                with tc.proof_runner(self.config, 'msvc1310', self.kit):
                    self.fail('invalid runner yielded')
        removal.assert_called_once()
        self.assertIn('container removal failed', notes.getvalue())

    def test_removal_failure_combines_with_caught_command_failure(self):
        self.create(); self.resolve_build()
        command = self.expected['version'][0]['command']
        real = self.engine
        def engine(config, args, **kw):
            if args[0] == 'exec' and args[4:] == command:
                raise subprocess.TimeoutExpired(args, kw['timeout'])
            return real(config, args, **kw)
        with patch.object(tc, 'engine', side_effect=engine), \
             patch.object(tc, 'remove_container', return_value=False), \
             contextlib.redirect_stderr(io.StringIO()):
            with self.assertRaises(ReconError) as caught:
                with tc.proof_runner(self.config, 'msvc1310', self.kit) as execute:
                    try:
                        execute(command)
                    except ReconError:
                        pass
        self.assertIn('runner command: time limit', str(caught.exception))
        self.assertIn('runner container removal failed', str(caught.exception))
