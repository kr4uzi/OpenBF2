"""Local, isolated repositories exercise publication, including resumable failure states."""
from hashlib import sha256
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from recon import publish_git
from recon.config import ReconError
from support import git


class Publication(unittest.TestCase):
    def setUp(self):
        folder = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.work, self.origin = folder/'work', folder/'origin.git'
        self.work.mkdir()
        self.origin.mkdir()
        git(self.origin, 'init', '--bare', '-q', '-b', 'matching')
        git(self.work, 'init', '-q', '-b', 'matching')
        git(self.work, 'config', 'user.name', 'Fixture')
        git(self.work, 'config', 'user.email', 'fixture@example.invalid')
        git(self.work, 'config', 'commit.gpgsign', 'false')
        self.write('README.md', 'original\n')
        self.write('src/X.h', 'struct X {};\n')
        self.write('notes', 'initial')
        git(self.work, 'add', '--', 'README.md', 'src/X.h', 'notes')
        git(self.work, 'commit', '-qm', 'start')
        git(self.work, 'remote', 'add', 'origin', str(self.origin))
        git(self.work, 'push', '-u', 'origin', 'matching')
        self.parent = git(self.work, 'rev-parse', 'HEAD')
        self.args = self.work, 'origin', 'matching'
        self.files = {name: self.write(name, text) for name, text in (
            ('src/X.h', 'int f();\n'), ('src/sub/X.cpp', 'int f() { return 1; }\n'),
            ('results/functions/'+'c'*64+'.json', '{}\n'), ('README.md', 'progress\n'),
            ('docs/progress/index.md', 'updated\n'))}

    def write(self, path, text):
        target = self.work/path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(text.encode())
        return sha256(text.encode()).hexdigest()

    def create(self):
        return publish_git.create(*self.args, self.parent, self.files)

    def deliver(self, commit):
        publish_git.deliver(*self.args, self.parent, commit, self.files)

    def test_isolation_and_explicit_single_branch(self):
        self.write('notes', 'staged')
        git(self.work, 'add', 'notes')
        self.write('notes', 'unrelated edits')
        self.write('src/Other.cpp', 'untracked')
        git(self.work, 'tag', '-a', 'private', '-m', 'local only')
        git(self.work, 'branch', 'extra')
        git(self.work, 'config', 'push.followTags', 'true')
        git(self.work, 'config', 'remote.origin.push', 'refs/heads/extra:refs/heads/extra')
        git(self.work, 'config', 'core.autocrlf', 'true')
        index = self.work/'.git/index'
        prior = index.read_bytes()
        with patch.object(publish_git, '_tip', side_effect=AssertionError('premature remote access')):
            self.assertEqual(publish_git.base(*self.args), self.parent)
            commit = self.create()
        self.assertEqual(index.read_bytes(), prior)
        self.assertEqual(git(self.work, 'rev-parse', 'HEAD'), self.parent)
        self.assertEqual(set(git(self.work, 'diff', '--name-only', self.parent, commit).splitlines()), set(self.files))
        self.deliver(commit)
        self.assertEqual(git(self.origin, 'show-ref'), commit+' refs/heads/matching')
        self.assertEqual(git(self.work, 'diff', '--cached', '--name-only'), 'notes')
        self.assertEqual(git(self.work, 'show', ':notes'), 'staged')
        self.assertEqual((self.work/'notes').read_text(), 'unrelated edits')
        self.assertEqual((self.work/'src/Other.cpp').read_text(), 'untracked')
        self.assertEqual(publish_git.base(*self.args), commit)

    def test_resume_across_ref_index_and_push(self):
        commit = self.create()
        with patch.object(publish_git, '_sync', side_effect=KeyboardInterrupt), self.assertRaises(KeyboardInterrupt):
            self.deliver(commit)
        self.assertEqual(git(self.work, 'rev-parse', 'HEAD'), commit)
        self.assertEqual(git(self.work, 'show', ':src/X.h'), 'struct X {};')
        hook = self.work/'.git/hooks/pre-push'
        hook.write_text('#!/bin/sh\nexit 1\n')
        hook.chmod(0o755)
        with self.assertRaisesRegex(ReconError, 'push failed'):
            self.deliver(commit)
        self.assertEqual(git(self.work, 'diff', '--cached', '--name-only'), '')
        self.assertEqual(git(self.origin, 'rev-parse', 'HEAD'), self.parent)
        hook.unlink()
        real = publish_git._git

        def interrupt(root, command, *args, **kw):
            response = real(root, command, *args, **kw)
            if command == 'push':
                raise KeyboardInterrupt
            return response

        with patch.object(publish_git, '_git', interrupt), self.assertRaises(KeyboardInterrupt):
            self.deliver(commit)
        self.assertEqual(git(self.origin, 'rev-parse', 'HEAD'), commit)
        git(self.work, 'update-ref', 'refs/remotes/origin/matching', self.parent)
        with patch.object(publish_git, '_git', interrupt):
            self.deliver(commit)
        self.assertEqual(publish_git.base(*self.args), commit)

    def test_remote_divergence_cannot_attach(self):
        commit = self.create()
        other = git(self.origin, 'commit-tree', 'HEAD^{tree}', '-p', self.parent, '-m', 'advanced')
        git(self.origin, 'update-ref', 'refs/heads/matching', other)
        with self.assertRaisesRegex(ReconError, 'remote branch diverged'):
            self.deliver(commit)
        self.assertEqual(git(self.work, 'rev-parse', 'HEAD'), self.parent)
        self.assertEqual(git(self.origin, 'rev-parse', 'HEAD'), other)
        git(self.work, 'fetch', '-q', 'origin')
        with self.assertRaisesRegex(ReconError, 'ahead of or behind'):
            publish_git.base(*self.args)

    def test_unrelated_local_history_never_sent(self):
        commit = self.create()
        git(self.work, 'commit', '--allow-empty', '-qm', 'unrelated local commit')
        with self.assertRaisesRegex(ReconError, 'ahead of or behind'):
            publish_git.base(*self.args)
        with self.assertRaisesRegex(ReconError, 'HEAD or upstream changed'):
            self.deliver(commit)
        self.assertEqual(git(self.origin, 'rev-parse', 'HEAD'), self.parent)

    def test_selected_index_drift_before_push(self):
        commit = self.create()
        tip = publish_git._tip

        def change(*args):
            if git(self.work, 'rev-parse', 'HEAD') == commit:
                git(self.work, 'restore', '--source='+self.parent, '--staged', '--', *self.files)
            return tip(*args)

        with patch.object(publish_git, '_tip', change), self.assertRaisesRegex(ReconError, 'staged entries'):
            self.deliver(commit)
        self.assertEqual(git(self.origin, 'rev-parse', 'HEAD'), self.parent)
        self.assertEqual(git(self.work, 'show', ':src/X.h'), 'struct X {};')

    def test_staged_or_modified_selection_and_wrong_commit(self):
        commit = self.create()
        self.write('src/X.h', 'private')
        with self.assertRaisesRegex(ReconError, 'changed publication input'):
            self.deliver(commit)
        git(self.work, 'add', 'src/X.h')
        self.write('src/X.h', 'int f();\n')
        with self.assertRaisesRegex(ReconError, 'already staged'):
            self.create()
        with self.assertRaisesRegex(ReconError, 'staged entries changed'):
            self.deliver(commit)
        self.assertEqual(git(self.work, 'show', ':src/X.h'), 'private')
        git(self.work, 'restore', '--staged', 'src/X.h')
        self.files.pop('README.md')
        with self.assertRaisesRegex(ReconError, 'unrelated files'):
            self.deliver(commit)
        self.assertEqual(git(self.work, 'rev-parse', 'HEAD'), self.parent)

    def test_require_source_and_literal_regular_paths(self):
        digest = self.files['src/X.h']
        for name in ('src/../state/cache.cpp', 'src/.key.h', 'src/*.cpp', 'recon/config.py', 'results/other.json'):
            with self.subTest(name=name), self.assertRaisesRegex(ReconError, 'invalid publication path'):
                publish_git.create(*self.args, self.parent, {name: digest})
        with self.assertRaisesRegex(ReconError, 'source change'):
            publish_git.create(*self.args, self.parent, {'README.md': self.files['README.md'],
                'src/X.h': self.write('src/X.h', 'struct X {};\n')})
        (self.work/'src/X.h').unlink()
        (self.work/'src/X.h').symlink_to(self.work/'notes')
        with self.assertRaisesRegex(ReconError, 'linked'):
            self.create()
        (self.work/'src/X.h').unlink()
        with self.assertRaisesRegex(ReconError, 'missing'):
            self.create()

    def test_wrong_branch_operation_mirror_and_push_url(self):
        with self.assertRaisesRegex(ReconError, 'unexpected branch'):
            publish_git.base(self.work, 'origin', 'other')
        with self.assertRaisesRegex(ReconError, 'tracking'):
            publish_git.base(self.work, 'different', 'matching')
        marker = self.work/'.git/MERGE_HEAD'
        marker.touch()
        with self.assertRaisesRegex(ReconError, 'operation'):
            publish_git.base(*self.args)
        marker.unlink()
        git(self.work, 'config', 'remote.origin.mirror', 'true')
        with self.assertRaisesRegex(ReconError, 'mirror'):
            publish_git.base(*self.args)
        git(self.work, 'config', 'remote.origin.mirror', 'false')
        git(self.work, 'config', 'remote.origin.pushurl', str(self.origin)+'alternate')
        with self.assertRaisesRegex(ReconError, 'shared fetch and push URL'):
            publish_git.base(*self.args)
        git(self.work, 'switch', '--detach', '-q')
        with self.assertRaisesRegex(ReconError, 'detached'):
            publish_git.base(*self.args)

    def test_diagnostics_never_include_git_output(self):
        failure = subprocess.CompletedProcess([], 128, b'private', b'private')
        with patch.object(subprocess, 'run', return_value=failure) as run:
            with self.assertRaises(ReconError) as failed:
                publish_git.base(*self.args)
            self.assertNotIn('private', str(failed.exception))
            self.assertEqual(run.call_args.kwargs['env']['GIT_TERMINAL_PROMPT'], '0')
            self.assertGreater(run.call_args.kwargs['timeout'], 0)

    def test_clean_is_scoped_and_checks_untracked_files(self):
        publish_git.clean(self.work, ['notes'])
        with self.assertRaises(ReconError) as failed:
            publish_git.clean(self.work, ['src/sub'])
        self.assertNotIn('X.cpp', str(failed.exception))
        with self.assertRaises(ReconError):
            publish_git.clean(self.work, ['README.md'])
