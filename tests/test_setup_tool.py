"""Exercise the native disc tool boundary without requiring a compiler or media."""
import hashlib
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from recon import setup_source, setup_tool as tool
from recon.config import ReconError


class DiscTool(unittest.TestCase):
    def setUp(self):
        self.work = Path(self.enterContext(TemporaryDirectory())).resolve()
        self.disc = self.work/'a disc.iso'
        self.source = self.work/'source'
        (self.source/'core').mkdir(parents=True)
        (self.source/'CMakeLists.txt').write_text('# mock project\n')
        self.fetch = self.enterContext(patch.object(setup_source, 'prepare', return_value=self.source))
        self.run = self.enterContext(patch.object(tool, '_run'))
        self.enterContext(patch.object(tool.shutil, 'which', return_value='/bin/tool'))
        self.enterContext(patch.object(tool, 'status'))

    def prepare(self, special=True):
        return tool.prepare(self.work.parent, self.work, self.disc, special, offline=True, timeout=123)

    def test_build_is_cli_only_and_probe_selects_a_pinned_manifest(self):
        self.run.return_value = b'2 content-deluxe-base-150.tsv'
        manifest = self.source/'core/content-deluxe-base-150.tsv'
        manifest.write_bytes(b'known manifest')
        with (patch.dict(os.environ, EXAMPLE_PRIVATE='private', PATH='.:/bin:'),
              patch.dict(tool._MANIFESTS, {manifest.name: hashlib.sha256(manifest.read_bytes()).hexdigest()})):
            self.assertEqual(self.prepare(False), (self.work/'build/bf2_setup', manifest, 2))
            self.fetch.assert_called_once_with(self.work.parent, self.work, offline=True)
            configure, build, detect = self.run.call_args_list
            self.assertIn('-DSETUP_BUILD_APP=OFF', configure.args[0])
            self.assertIn('-DBUILD_TESTING=OFF', configure.args[0])
            self.assertIn('bf2_setup', build.args[0])
            self.assertEqual(detect.args[0], [self.work/'build/disc_edition', self.disc, '0'])
            self.assertEqual(build.args[2]['CARGO_HOME'], str(self.work/'cargo-home'))
            self.assertEqual(build.args[2]['CARGO_NET_OFFLINE'], 'true')
            self.assertEqual(build.args[2]['PATH'], '/bin')
            for call in self.run.call_args_list:
                self.assertNotIn('EXAMPLE_PRIVATE', call.args[2])
                self.assertEqual(call.args[3], 123)
            manifest.write_bytes(b'wrong manifest')
            with self.assertRaisesRegex(ReconError, 'SHA-256'):
                self.prepare(False)

    def test_reject_unknown_manifest_or_edition(self):
        for output in (b'4 content-150.tsv', b'1 ../file', b'2 ', b'2 content-150.tsv\n', b''):
            self.run.return_value = output
            with self.subTest(output=output), self.assertRaisesRegex(ReconError, 'Unknown disc'):
                self.prepare()

    def test_missing_build_tool_fails_before_download(self):
        with patch.object(tool.shutil, 'which', return_value=None), self.assertRaisesRegex(ReconError, 'cmake'):
            self.prepare()
        self.fetch.assert_not_called()
