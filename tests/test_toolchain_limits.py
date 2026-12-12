"""Ordinary and extraction command limits, without a container engine."""
import contextlib
import io
import subprocess
import sys
from unittest.mock import patch

from recon import kits, toolchains as tc
from recon.config import Config, ReconError
from recon.packages import read_lock
from support import RootCase
import test_toolchains as toolchain_tests
import test_media_kits as media_tests


class CommandLimitTests(RootCase):
    def test_defaults_configured_and_per_kit_limits_reach_command(self):
        config = toolchain_tests.ToolchainTests.kit(self)
        source = self.root/'toolchains/fixture/expect.toml'
        original = source.read_text()
        for capture in (False, True):
            for global_limit, kit_limit, expected in ((None, None, 600), (731, None, 731), (731, 913, 913)):
                config.data['container'].pop('timeout', None)
                if global_limit is not None: config.data['container']['timeout'] = global_limit
                source.write_text(original+('' if kit_limit is None else
                    '\n[kit]\nkind="compiler"\ntimeout=913\n[kit.entries.fixture]\nkind="package"\n'))
                with self.subTest(capture=capture, expected=expected), patch('recon.toolchains.engine',
                        return_value=subprocess.CompletedProcess([], 0, b'', b'')) as engine:
                    tc.run(config, 'fixture', ['compile'], capture=capture)
                    call = next(c for c in engine.call_args_list if c.args[1][0] == 'run')
                    self.assertEqual(call.kwargs['timeout'], expected)

    def test_invalid_global_and_per_kit_limits_refused(self):
        config = toolchain_tests.ToolchainTests.kit(self)
        source = self.root/'toolchains/fixture/expect.toml'
        original = source.read_text()
        for value in ('0', '-1', 'true', '1.5', '"600"'):
            for key in ('timeout', 'extract_timeout'):
                (self.root/'recon.local.toml').write_text('[container]\n'+key+'='+value+'\n')
                with self.subTest(key=key, value=value), self.assertRaisesRegex(ReconError, 'positive integer'):
                    Config(self.root)
            source.write_text(original+'\n[kit]\nkind="compiler"\ntimeout='+value+
                              '\n[kit.entries.fixture]\nkind="package"\n')
            with self.subTest(key='kit.timeout', value=value), self.assertRaisesRegex(ReconError, 'positive integer'):
                kits.load(source.parent, read_lock(source.parent/'lock'))
        source.write_text(original)
        with self.assertRaisesRegex(ReconError, 'positive integer'):
            tc.run(config, 'fixture', ['compile'], timeout=0)

    def test_limit_exceeded_names_command_and_limit_and_removes_container(self):
        config = toolchain_tests.ToolchainTests.kit(self)
        config.data['container']['timeout'] = 731
        def engine(config, args, **kw):
            if args[0] == 'run': raise subprocess.TimeoutExpired(args, kw['timeout'])
            return subprocess.CompletedProcess(args, 0, '', '')
        with patch('recon.toolchains.engine', side_effect=engine) as mocked:
            with self.assertRaisesRegex(ReconError, r'time limit 731s.*compile.*slow.c'):
                tc.run(config, 'fixture', ['compile', 'slow.c'], capture=True)
        self.assertTrue(any(c.args[1][0] == 'rm' for c in mocked.call_args_list))
        self.assertFalse(list((self.root/'cache/work').glob('run-*')))

    def test_real_ordinary_timeout(self):
        config = toolchain_tests.ToolchainTests.kit(self)
        script = self.root/'slow-engine'
        script.write_text('#!'+sys.executable+'\nimport sys,time\nif sys.argv[1] == "run": time.sleep(5)\n')
        script.chmod(0o755)
        config.data['container'].update(engine=str(script), timeout=1)
        with self.assertRaisesRegex(ReconError, r'time limit 1s.*compile'):
            tc.run(config, 'fixture', ['compile'])

    def test_proof_uses_ordinary_limit(self):
        config = toolchain_tests.ToolchainTests.kit(self)
        tc.setup(config, 'fixture')
        config.data['container']['timeout'] = 731
        real = tc.engine
        def engine(config, args, **kw):
            if args[0] == 'run': self.assertEqual(kw['timeout'], 731)
            return real(config, args, **kw)
        with patch('recon.toolchains.engine', side_effect=engine) as mocked, contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(tc.prove(config, 'fixture'), 0)
        self.assertEqual(sum(c.args[1][0] == 'run' for c in mocked.call_args_list), 3)


class ExtractionLimitTests(RootCase):
    create = media_tests.MediaKitTests.create
    engine = media_tests.MediaKitTests.engine
    resolve_build = media_tests.MediaKitTests.resolve_build

    def test_default_and_configured_extraction_limits_reach_every_helper(self):
        self.create()
        for limit in (3600, 4213):
            if limit != 3600: self.config.data['container']['extract_timeout'] = limit
            self.config.data['container']['timeout'] = 731
            self.calls.clear(); self.engine_kwargs.clear()
            self.resolve_build()
            helper_calls = [kw for args, kw in zip(self.calls, self.engine_kwargs) if args[0] == 'run']
            self.assertTrue(helper_calls)
            self.assertTrue(all(kw['timeout'] == limit for kw in helper_calls), helper_calls)
