from contextlib import contextmanager
import io
import contextlib
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch
import unittest

from recon import matchcheck as mc
from recon.config import ReconError
from support import RootCase, PACKAGE_ROOT
from match_fixtures import Writer


class MatchcheckTests(RootCase):
    def fixture(self):
        path = self.root/'tests/fixtures/match'; path.mkdir(parents=True)
        for p in (PACKAGE_ROOT/'tests/fixtures/match').glob('*.cpp'):
            (path/p.name).write_bytes(p.read_bytes())
        (self.root/'toolchains/gcc336-i386').mkdir(parents=True)
        (self.root/'toolchains/gcc336-i386/lock').write_text('fixture lock')
        from recon.config import Config
        return Config(self.root)

    def test_assess_requires_only_expected_difference(self):
        exact = dict(name='f', state='exact')
        diff = dict(name='g', state='different')
        self.assertTrue(mc.assess([exact], None))
        self.assertTrue(mc.assess([exact, diff], 'g'))
        self.assertFalse(mc.assess([exact], 'g'))
        self.assertFalse(mc.assess([diff], None))
        self.assertFalse(mc.assess([dict(name='g', state='unusable')], 'g'))
        self.assertFalse(mc.assess([], None))

    def test_offline_runner_compiles_links_then_reads_and_reports(self):
        config = self.fixture()
        commands, active = [], []
        names = list(mc.EXPECTED.values())[1:]+['other']
        def image(kind, variant='base'):
            writer = Writer(kind)
            base = 0x1000 if kind == 2 else 0
            code = b''.join(bytes([n+1+(10 if mc.EXPECTED[variant] == name else 0)]) for n, name in enumerate(names))
            writer.section('.text', code, flags=6, address=base)
            for n, name in enumerate(names): writer.symbol(name, base+n, 1)
            return writer.build()
        @contextmanager
        def runner(config, name, kit, *, work, checkout):
            self.assertFalse(checkout)
            active.append(True)
            def execute(argv, **kw):
                commands.append(argv)
                if '-c' in argv:
                    variant = Path(argv[argv.index('-o')+1]).stem
                    self.assertEqual((work/'fixture.cpp').read_bytes(),
                                     (config.root/'tests/fixtures/match'/f'{variant}.cpp').read_bytes())
                    (work/(variant+'.o')).write_bytes(image(1, variant))
                else:
                    (work/'program').write_bytes(image(2))
                return SimpleNamespace(returncode=0)
            try: yield execute
            finally: active.pop()
        real_read = mc.tc.read_work_file
        def read(*args):
            self.assertFalse(active, 'outputs must be read after container removal')
            if args[1] == 'unit-program0': return image(2)
            return real_read(*args)
        with patch.object(mc.tc, 'check_install', return_value=([], {}, None, {'rootfs': 'fixture'})), \
             patch.object(mc.tc, 'proof_runner', runner), patch.object(mc.tc, 'image_tag', return_value='fixture'), \
             patch.object(mc.unitcheck, 'build', return_value={}) as unit_build, \
             patch.object(mc.unitcheck, 'inspect', return_value=([('unit fixture', True)], 'Unit fixture report.')) as unit_inspect, \
             patch.object(mc.buildcheck, 'run', return_value=([('mini fixture', True)], 'Mini fixture report.')), \
             patch.object(mc.tc, 'read_work_file', side_effect=read), contextlib.redirect_stdout(io.StringIO()) as output:
            self.assertEqual(mc.run(config, 'gcc336-i386'), 0)
        self.assertEqual(output.getvalue(), 'gcc336-i386: matchcheck PASS\n')
        unit_build.assert_called_once()
        unit_inspect.assert_called_once()
        self.assertEqual(len(commands), 6)
        self.assertTrue(all('-fno-pic' in c for c in commands[:5]))
        self.assertIn('-nostdlib', commands[-1])
        report = (self.root/'toolchains/gcc336-i386/matchcheck.md').read_text()
        self.assertIn('Match check: PASS.', report)
        self.assertNotIn(str(self.root), report)
        self.assertEqual(list((self.root/'cache/work').iterdir()), [])

    def test_compile_failure_does_not_claim_match_pass_or_link(self):
        config = self.fixture(); commands = []
        @contextmanager
        def runner(*args, **kw):
            def execute(argv, **kw):
                commands.append(argv)
                return SimpleNamespace(returncode=1)
            yield execute
        with patch.object(mc.tc, 'check_install', return_value=([], {}, None, {'rootfs': 'fixture'})), \
             patch.object(mc.tc, 'proof_runner', runner), patch.object(mc.tc, 'image_tag', return_value='fixture'), \
             contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(mc.run(config, 'gcc336-i386'), 1)
        self.assertEqual(len(commands), 5)
        self.assertIn('Match check: FAIL.', (self.root/'toolchains/gcc336-i386/matchcheck.md').read_text())

    def test_unsupported_kit_refused_before_runner(self):
        with self.assertRaisesRegex(ReconError, 'supported kits'):
            mc.run(None, 'msvc1310')

    def test_committed_variants_change_only_intended_line(self):
        directory = PACKAGE_ROOT/'tests/fixtures/match'
        base = (directory/'base.cpp').read_text().splitlines()
        for variant in ('constant', 'callee', 'order', 'neighbour'):
            changed = (directory/(variant+'.cpp')).read_text().splitlines()
            self.assertEqual(len(base), len(changed))
            self.assertEqual(sum(a != b for a, b in zip(base, changed)), 1)
