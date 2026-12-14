"""Offline tests against a disposable repository and C++ include snippets."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import type_inventory as inventory
from recon.config import Config
from support import RootCase, git


class InventoryTests(RootCase):
    def setUp(self):
        super().setUp()
        self.files = {'a.h': b'#include "Sub/b.hpp"\n', 'Sub/b.hpp': b'// frozen\n',
                      'Sub/file.INL': b'// inline\n', 'Sub/config.inc': b'// config\n'}
        self.folder = self.root/'Code/BF2'
        (self.folder/'Sub').mkdir(parents=True)
        for name, data in self.files.items():
            (self.folder/name).write_bytes(data)
        (self.folder/'a.h').chmod(0o755)
        (self.folder/'a.cpp').write_text('// ignored')
        (self.folder/'alias.h').symlink_to('../elsewhere.h')
        (self.root/'Code/elsewhere.h').write_text('// outside')
        git(self.root, 'add', 'Code')
        git(self.root, 'commit', '-qm', 'headers')
        self.commit = git(self.root, 'rev-parse', 'HEAD')
        self.configure()
        self.config = Config(self.root)

    def test_pinned_regular_blobs_only(self):
        (self.folder/'a.h').write_text('changed')
        git(self.root, 'commit', '-qam', 'changed')
        git(self.root, 'replace', self.commit, 'HEAD')
        self.assertEqual(inventory.headers(self.config), (self.commit, self.files))
        self.assertFalse((self.root/'ref').exists())
        _, files = inventory.headers(self.config, 'Code/BF2/Sub')
        self.assertEqual(files, {p[4:]: d for p, d in self.files.items() if p.startswith('Sub/')})

    def test_only_explicit_pinned_sources_extend_the_header_inventory(self):
        (self.folder/'a.cpp').write_text('changed')
        _, files = inventory.headers(self.config, sources=['a.cpp'])
        self.assertEqual(files, {**self.files, 'a.cpp': b'// ignored'})
        for name in ('alias.h', '../outside.cpp', 'missing.cpp', 'a.h', '/a.cpp'):
            with self.subTest(name=name), self.assertRaises(ValueError):
                inventory.headers(self.config, sources=[name])

    def test_no_symbolic_names_missing_commits_or_escaping_prefixes(self):
        for prefix in ('/Code', 'Code/../BF2', 'Code:BF2', 'Code\\BF2', '.', '.git'):
            with self.subTest(prefix=prefix), self.assertRaises(ValueError):
                inventory.headers(self.config, prefix)
        tree = git(self.root, 'rev-parse', 'HEAD^{tree}')
        for revision in ('HEAD', self.commit[:8], '--help', 'f'*40, tree):
            self.config.data['reference']['commit'] = revision
            with self.subTest(revision=revision), self.assertRaises(ValueError):
                inventory.headers(self.config)

    def test_limits_reject_incomplete_inventories(self):
        for key in ('MAX_HEADERS', 'MAX_HEADER', 'MAX_TOTAL', 'MAX_TREE'):
            with self.subTest(key=key), patch.object(inventory, key, 1), self.assertRaises(ValueError):
                inventory.headers(self.config)

    def test_missing_blob_does_not_fall_back_to_worktree(self):
        oid = git(self.root, 'rev-parse', 'HEAD:Code/BF2/a.h')
        obj = self.root/'.git/objects'/oid[:2]/oid[2:]
        obj.rename(self.root/'saved')
        with self.assertRaisesRegex(ValueError, 'missing local reference blob'):
            inventory.headers(self.config)


class IncludeTests(unittest.TestCase):
    def test_conditional_relative_project_and_cycle(self):
        source = (b'/*\n#include "bad.h"\n*/\n#if 0\n#include "local.h"\n#else\n'
                  b'# include /* test */ "..\\Base.h" // test\n#endif\n'
                  b'#include <Sub/again.hpp>\n#include "local.h"\n#include <vector>\n')
        files = {'Sub/owner.h': source, 'Sub/local.h': b'#include "owner.h"',
                 'Base.h': b'#include "Sub/local.h"', 'Sub/again.hpp': b''}
        g = inventory.graph(files)
        self.assertEqual(g['edges']['Sub/owner.h'], ['Base.h', 'Sub/again.hpp', 'Sub/local.h'])
        self.assertEqual(g['external']['Sub/owner.h'], ['vector'])
        self.assertFalse(any(g['unresolved'].values()))
        self.assertEqual(g['sha256']['Sub/owner.h'], sha256(source).hexdigest())
        self.assertEqual(inventory.closure(g, ['Sub/owner.h', 'Base.h']), sorted(files))
        self.assertEqual(inventory.closure(g, 'Sub/again.hpp'), ['Sub/again.hpp'])
        with self.assertRaises(ValueError):
            inventory.closure(g, ['absent.h'])

    def test_conflicts_macros_and_escapes_remain_unresolved(self):
        files = {'a.h': b'', 'Sub/a.h': b'', 'Sub/b.h': b'#include "a.h"\n#include HEADER\n'
                 b'#include "../../a.h"\n#include "missing.h"\n#include "/a.h"'}
        g = inventory.graph(files)
        self.assertEqual(g['edges']['Sub/b.h'], [])
        self.assertEqual(g['unresolved']['Sub/b.h'], sorted(
            ['a.h', 'HEADER', '../../a.h', 'missing.h', '/a.h']))
        with self.assertRaises(ValueError):
            inventory.graph({'../outside.h': b''})
