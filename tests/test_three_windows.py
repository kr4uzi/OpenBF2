"""The Windows diagnostic only compiles three digest-pinned inputs."""
from contextlib import contextmanager
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import three_windows as pilot
from recon.util import digest
from test_media_kits import coff


class WindowsPilotTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.sources = {name: '// '+name+'\n' for name in pilot.FILES}
        self.name = Path('state/three-units')/('1'*64)/'candidates'/digest(self.sources)
        self.tree = self.root/self.name
        for name, text in self.sources.items():
            path = self.tree/name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)

    def test_reject_foreign_paths_extra_inputs_tampering_and_links(self):
        self.assertEqual(pilot.candidate(self.root, self.name), self.sources)
        with self.assertRaises(ValueError):
            pilot.candidate(self.root, self.name.parent)
        rogue = self.tree/'extra.cpp'
        rogue.write_text('extra')
        with self.assertRaises(ValueError):
            pilot.candidate(self.root, self.name)
        rogue.unlink()
        path = self.tree/pilot.UNITS[0]
        path.write_bytes(b'changed')
        with self.assertRaises(ValueError):
            pilot.candidate(self.root, self.name)
        path.unlink()
        path.symlink_to(self.tree/pilot.UNITS[1])
        with self.assertRaises(ValueError):
            pilot.candidate(self.root, self.name)

    def test_local_compile_only_mixed_outcomes(self):
        @contextmanager
        def runner(config, name, kit, *, work, checkout, readonly_sources):
            self.assertEqual(name, 'msvc1310')
            self.assertFalse(checkout)
            (tree, mount), = readonly_sources
            self.assertEqual(mount, '/checkout')
            self.assertEqual({n: (tree/n).read_text() for n in self.sources}, self.sources)
            work.mkdir()

            def execute(command, **kwargs):
                self.assertIn('/c', command)
                self.assertIn('/DDEDICATED=1', command)
                if command[-2] == '/FoVote.obj':
                    return SimpleNamespace(returncode=1, stdout='failed')
                (work/command[-2][3:]).write_bytes(coff(tool=96))
                return SimpleNamespace(returncode=0, stdout='')
            yield execute

        with patch.object(pilot.toolchains, 'check_install', return_value=([], {}, None, {'rootfs': 'fixture'})), \
             patch.object(pilot.toolchains, 'proof_runner', runner):
            report = pilot.run(SimpleNamespace(root=self.root), self.name)
        self.assertEqual(report['scope'], 'compile-only')
        self.assertEqual([r['status'] for r in report['compiles']], [0, 1, 0])
        self.assertEqual(report['compiles'][0]['comp_id'], [96, 3077])
        self.assertNotIn('sha256', report['compiles'][1])
        self.assertFalse(list(self.root.rglob('*.obj')))

    def test_wrong_compiler_identity(self):
        def wrong(command, **kwargs):
            (self.root/'Mat3.obj').write_bytes(coff(tool=95))
            return SimpleNamespace(returncode=0, stdout='')
        with self.assertRaisesRegex(ValueError, 'compiler identity'):
            pilot.compile_units(wrong, self.root)
