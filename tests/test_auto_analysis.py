"""Bound the lifetime of original analysis to one pass, without caching a comparison."""
from concurrent.futures import ThreadPoolExecutor
from contextvars import copy_context
from hashlib import sha256
import os
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import TestCase
from unittest.mock import patch

from match import ELF
from recon import auto_analysis, auto_data, auto_globals
from recon.config import ReconError
from test_auto_data import pair, without_name_rule


class Sharing(TestCase):
    setUp = without_name_rule

    def test_digest_requires_identical_fresh_bytes_in_the_same_batch(self):
        path = Path(self.enterContext(TemporaryDirectory()))/'program'
        path.write_bytes(b'one')
        stamp = path.stat()
        observed = auto_analysis.original_hash
        with patch.object(auto_analysis, 'sha256', wraps=sha256) as hashed:
            with auto_analysis.batch():
                self.assertEqual(observed(path), sha256(b'one').hexdigest())
                self.assertEqual(observed(path), sha256(b'one').hexdigest())
                self.assertEqual(hashed.call_count, 1)
                path.write_bytes(b'two')
                os.utime(path, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
                self.assertEqual(observed(path), sha256(b'two').hexdigest())
                replacement = path.with_name('replacement')
                replacement.write_bytes(b'new')
                os.utime(replacement, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
                replacement.replace(path)
                self.assertEqual(observed(path), sha256(b'new').hexdigest())
                self.assertEqual(hashed.call_count, 3)
            with auto_analysis.batch():
                self.assertEqual(observed(path), sha256(b'new').hexdigest())
                self.assertEqual(hashed.call_count, 4)
                path.unlink()
                with self.assertRaises(FileNotFoundError):
                    observed(path)

    def test_isolated_scope_and_fresh_objects(self):
        image, obj, task, row = pair()
        analyze = auto_analysis.for_image
        self.assertIsNone(analyze(image))
        with auto_analysis.batch():
            a = analyze(image)
            self.assertIsNotNone(a)
            self.assertIs(analyze(image), a)
            with ThreadPoolExecutor(1) as pool:
                self.assertIsNone(pool.submit(copy_context().run, analyze, image).result())
            with auto_analysis.batch():
                self.assertIsNot(analyze(image), a)
            self.assertIs(analyze(image), a)
            self.assertIsNot(analyze(ELF(image.data)), a)
            self.assertIsNot(analyze(image), a)
        self.assertIsNone(analyze(image))

    def test_each_call_rechecks_the_report_including_failures(self):
        image, obj, task, row = pair()
        args = image, obj, task['unit']
        expected = auto_data.inspect_unit(*args, [(task, row)])
        with auto_analysis.batch(), patch.object(auto_data, 'run_unit', wraps=auto_data.run_unit) as run:
            self.assertEqual(auto_data.inspect_unit(*args, [(task, row)]), expected)
            with self.assertRaisesRegex(ReconError, 'changed caller'):
                auto_data.inspect_unit(*args, [(task, dict(row, object_sha256='0'*64))])
            self.assertEqual(run.call_count, 2)
            self.assertIs(run.call_args_list[0].kwargs['_measurement'], run.call_args_list[1].kwargs['_measurement'])

    def test_storage_observations_only_coalesce_identical_diagnostics(self):
        image, obj, task, _ = pair()
        args = image, obj.data, task['unit']
        with patch.object(auto_data, 'inspect_unit', side_effect=ReconError('missing symbol')) as inspect:
            self.assertEqual(auto_globals._replay(*args, '[]'), 'missing symbol')
            self.assertEqual(auto_globals._replay(*args, '[]'), 'missing symbol')
            self.assertEqual(inspect.call_count, 1)
            self.assertEqual(auto_globals._replay(*args, '[1]'), 'missing symbol')
            self.assertEqual(inspect.call_count, 2)
        with patch.object(auto_data, 'inspect_unit', side_effect=OSError('read error')) as inspect:
            for _ in range(2):
                with self.assertRaises(OSError):
                    auto_globals._replay(*args, '[2]')
            self.assertEqual(inspect.call_count, 2)
