"""A program behind the system's launcher is started directly; every other name is started as given."""
import importlib.util
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from recon import programs


class Launcher(unittest.TestCase):
    def setUp(self):
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.launcher, self.real = folder/'xcrun', folder/'git'
        for path in (self.launcher, self.real):
            path.write_text('#!/bin/sh\n')
            path.chmod(0o755)
        self.enterContext(patch.dict(programs._FOUND, clear=True))
        self.enterContext(patch.object(programs, '_LAUNCHER', str(self.launcher)))
        self.which = self.enterContext(patch.object(programs.shutil, 'which', side_effect=lambda name: '/usr/bin/'+name))
        self.run = self.enterContext(patch.object(programs.subprocess, 'run', side_effect=self.answer))
        self.output, self.code = str(self.real).encode()+b'\n', 0

    def answer(self, command, **options):
        return subprocess.CompletedProcess(command, self.code, stdout=self.output, stderr=b'')

    def test_the_launcher_is_asked_once_for_the_program_it_would_start(self):
        self.assertEqual(programs.path('git'), str(self.real))
        self.assertEqual(programs.path('git'), str(self.real))
        self.run.assert_called_once()
        self.assertEqual(self.run.call_args.args[0], [str(self.launcher), '--find', 'git'])
        options = self.run.call_args.kwargs
        self.assertIs(options['stdin'], subprocess.DEVNULL)
        self.assertNotIn('env', options)
        self.assertLessEqual(options['timeout'], 10)
        self.which.assert_called_once_with('git')

    def test_another_program_first_on_the_search_path_is_started_by_its_name(self):
        for found in ('/opt/local/bin/git', None, '/usr/bin/other'):
            with self.subTest(found=found), patch.dict(programs._FOUND, clear=True):
                self.which.side_effect = lambda name: found
                self.assertEqual(programs.path('git'), 'git')
        self.run.assert_not_called()

    def test_without_the_launcher_the_name_is_started(self):
        self.launcher.unlink()
        self.assertEqual(programs.path('git'), 'git')
        self.run.assert_not_called()

    def test_a_failing_hanging_or_missing_launcher_leaves_the_name(self):
        for error in (subprocess.TimeoutExpired('xcrun', 10), FileNotFoundError(), PermissionError()):
            with self.subTest(error=error), patch.dict(programs._FOUND, clear=True):
                self.run.side_effect = error
                self.assertEqual(programs.path('git'), 'git')
        self.run.side_effect = self.answer
        self.code = 1
        self.assertEqual(programs.path('objdump'), 'objdump')

    def test_strange_output_leaves_the_name(self):
        folder = self.real.parent
        (folder/'plain').write_text('')
        for output in (b'', b'\n', b'git\n', str(folder/'absent').encode()+b'\n', str(folder).encode()+b'\n',
                       str(folder/'plain').encode()+b'\n', str(self.real).encode()*2+b'\n',
                       (str(self.real)+'\n'+str(self.real)+'\n').encode(), b'\xff\xfe\n'):
            with self.subTest(output=output), patch.dict(programs._FOUND, clear=True):
                self.output = output
                self.assertEqual(programs.path('git'), 'git')
        self.output = str(self.real).encode()
        self.assertEqual(programs.path('git'), str(self.real))

    def test_an_error_of_a_replaced_subprocess_is_raised_and_no_answer_is_kept(self):
        self.run.side_effect = AssertionError('ran a program')
        with self.assertRaisesRegex(AssertionError, 'ran a program'):
            programs.path('git')
        self.assertNotIn('git', programs._FOUND)
        self.run.side_effect = self.answer
        self.assertEqual(programs.path('git'), str(self.real))


class Support(unittest.TestCase):
    def test_the_support_of_the_tests_finds_both_programs_when_it_is_imported(self):
        spec = importlib.util.spec_from_file_location('support_again', Path(__file__).with_name('support.py'))
        with patch.dict(programs._FOUND, clear=True):
            spec.loader.exec_module(importlib.util.module_from_spec(spec))
            found = dict(programs._FOUND)
        self.assertEqual(found, {name: programs._find(name) for name in ('git', 'objdump')})


class Real(unittest.TestCase):
    def test_git_answers_through_the_path_as_through_its_name(self):
        version = subprocess.run([programs.path('git'), '--version'], capture_output=True, text=True, check=True)
        plain = subprocess.run(['git', '--version'], capture_output=True, text=True, check=True)
        self.assertTrue(version.stdout.startswith('git version '))
        self.assertEqual(version.stdout, plain.stdout)
        self.assertTrue(programs.path('git') == 'git' or os.path.isabs(programs.path('git')))


if __name__ == '__main__':
    unittest.main()
