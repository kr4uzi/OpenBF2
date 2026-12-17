"""Frozen compiler failures and reproducible, separately measured header repairs."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_discover as discovery, auto_header_retry as retry, auto_plan
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class Headers(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.header = 'src/Shared.h'
        self.raw = b'#include <cstdint>\nstd::uint8_t tag; std::intptr_t offset; // std::int32_t\n'
        self.base, self.plan = self.failure('3:2')

    def failure(self, key, data=None, flags=('-DDEDICATED=1',)):
        folder = auto_plan.folder(SimpleNamespace(root=self.root, pool_unit=key))
        path = 'src/Example.cpp'
        files = {path:b'#include "Shared.h"\n', self.header:data or self.raw}
        plan = dict(version=3, files={k:sha256(v).hexdigest() for k,v in files.items()},
                    profile=dict(program=auto_plan.PROGRAM, spec=dict(options=list(flags))),
                    pilot=[], remainder=[dict(symbol='3:8')], units={key:path})
        for name, value in files.items():
            atomic_bytes(folder/'baseline'/name, value)
        reason = ('queue build failed '+key+' dependency scan exit 1\n'
                  '/checkout/src/Shared.h:1:19: cstdint: No such file or directory\n')
        atomic_json(folder/'plan.json', plan)
        atomic_json(folder/'blocked.json', dict(plan=digest(plan), status='blocked', reason=reason))
        return folder, plan

    def test_frozen_origin_and_separate_retry_preserve_pause_and_scope(self):
        view = discovery.owner_view(self.config, '3:2')
        plan, edits = view.header_retry
        self.assertEqual(edits, {self.header:b'#include <stdint.h>\n::uint8_t tag; ::intptr_t offset; // std::int32_t\n'})
        self.assertEqual(plan['header_retry']['plan'], digest(self.plan))
        self.assertEqual(plan['files'][self.header], sha256(edits[self.header]).hexdigest())
        self.assertEqual((self.base/'baseline'/self.header).read_bytes(), self.raw)
        folder = auto_plan.folder(view)
        self.assertNotEqual(folder, self.base)
        self.assertFalse(folder.exists())
        atomic_json(folder/'plan.json', plan)
        self.assertEqual(auto_plan.folder(discovery.owner_view(self.config, '3:2')), folder)
        (self.base/'pause').touch()
        self.assertTrue(auto.paused(view))
        atomic_json(folder/'plan.json', self.plan)
        with self.assertRaisesRegex(ReconError, 'changed header retry'):
            discovery.owner_view(self.config, '3:2')

    def test_grouping_requires_same_path_and_same_content(self):
        self.failure('3:3')
        self.failure('3:4', self.raw+b'\n')
        catalog = dict(units=['3:2','3:3','3:4'], header_retries={'3:2':[self.header]})
        group, = retry.groups(self.base.parent, catalog)
        self.assertEqual(group['units'], ['3:2','3:3'])
        self.assertEqual(group['functions'], 2)
        self.assertEqual(group['retries'], ['3:2'])
        atomic_json(self.base/'plan.json', dict(self.plan, version=2))
        with self.assertRaisesRegex(ReconError, 'changed automatic failure'):
            retry.groups(self.base.parent, catalog)

    def test_admissions_and_preview_rank_shared_conversions_by_affected_functions(self):
        keys = ['3:4', '3:3', '3:2']
        drafts = {k: (dict(units={k: 'src/Example.cpp'}), {}) for k in keys}
        groups = [dict(functions=2, retries=['3:3']), dict(functions=5, retries=['3:2'])]
        catalog = dict(order=keys, shared_header_failures=groups)
        with patch.object(discovery.auto_schedule, 'draft_priority', return_value=(2,)):
            order, _ = discovery._queues(self.config, catalog, drafts, SimpleNamespace(scope={}))
            self.assertEqual(order, ['3:2', '3:3', '3:4'])
            self.assertEqual(discovery._queues(self.config, catalog, drafts, None)[0], keys)

    def test_does_not_reinterpret_a_measured_or_changed_failure(self):
        atomic_json(self.base/'run.json', {})
        with self.assertRaisesRegex(ReconError, 'changed failed'):
            discovery.owner_view(self.config, '3:2')
        (self.base/'run.json').unlink()
        atomic_bytes(self.base/'baseline'/self.header, self.raw+b'\n')
        with self.assertRaisesRegex(ReconError, 'changed failed'):
            discovery.owner_view(self.config, '3:2')

    def test_no_guess_from_client_options_or_unrelated_diagnostics(self):
        self.failure('3:3', flags=['-DDEDICATED=0'])
        self.assertIsNone(discovery.owner_view(self.config, '3:3').header_retry)
        self.assertEqual(retry.project({self.header:self.raw}, '/checkout/src/Other.h:1: cstdint: No such file or directory'),
                         {self.header:self.raw})
        atomic_json(self.base/'blocked.json', dict(plan=digest(self.plan), status='blocked', reason='build_host: interrupted'))
        self.assertIsNone(discovery.owner_view(self.config, '3:2').header_retry)
        folder = self.base.with_name(self.base.name+retry.SUFFIX)
        folder.mkdir()
        with self.assertRaisesRegex(ReconError, 'orphaned'):
            discovery.owner_view(self.config, '3:2')
