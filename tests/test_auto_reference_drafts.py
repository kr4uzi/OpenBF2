"""Only reuse projection work when every observed reference input still agrees."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_boundary, auto_discover as discovery, auto_plan, ownership_profile
from recon.config import ReconError
from recon.util import atomic_json, digest


class ReferenceDrafts(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, original=lambda _: self.root/'binary')
        self.image = SimpleNamespace(data=b'binary', symtab=[
            SimpleNamespace(kind=4, name='Foo.cpp', table=8, index=1)])
        self.rows = {(16, 'foo()'): {'Code/BF2/Foo.cpp'}}
        self.item = dict(symbol='8:2', unit='8:1', prototype='foo()', address=16, size=6)
        self.files = {'Foo.cpp': b'int foo() { return 1; }\n'}
        self.profile = dict(status='candidate', program=auto_plan.PROGRAM,
                            program_sha256=sha256(self.image.data).hexdigest(), judge_sha256='judge',
                            spec=dict(kit='old', compiler='cxx', options=[], includes=[]))
        self.parent = dict(profile=self.profile, units={}, pilot=[], remainder=[], files={})
        self.save()
        self.enterContext(patch.object(discovery.ELF, 'read', return_value=self.image))
        self.enterContext(patch.object(discovery.build, 'judge_hash', return_value='judge'))
        self.enterContext(patch.object(discovery, 'index', return_value=self.rows))
        self.enterContext(patch.object(auto_plan, 'population', return_value={'8:1': {'8:2': self.item}}))
        self.enterContext(patch.object(discovery.type_inventory, 'headers',
                                       side_effect=lambda *a, **k: ('rev', self.files.copy())))
        self.project = self.enterContext(patch.object(discovery, '_project', wraps=discovery._project))

    def save(self):
        parent = self.root/'state/auto-next'
        atomic_json(parent/'plan.json', self.parent)
        atomic_json(parent/'baseline.json', {'plan': digest(self.parent)})

    def test_returned_drafts_are_private_and_retries_remain_live(self):
        inventory, drafts, _ = discovery.discover(self.config)
        inventory['units'].clear()
        draft, values = drafts['8:1']
        draft['remainder'].clear()
        draft['profile'].clear()
        values.clear()
        later, copied, _ = discovery.discover(self.config)
        self.assertIn('8:1', later['units'])
        self.assertEqual(copied['8:1'][0]['remainder'], [self.item])
        self.assertEqual(copied['8:1'][0]['profile'], self.profile)
        self.assertIn('src/Foo.cpp', copied['8:1'][1])
        (discovery.pool(self.config)/'units/8:1-includes').mkdir(parents=True)
        with self.assertRaisesRegex(ReconError, 'orphaned include retry'):
            discovery.discover(self.config)
        self.assertEqual(self.project.call_count, 1)

    def test_listing_reference_parent_and_index_refresh(self):
        discovery.discover(self.config)
        self.item['size'] += 2
        self.assertEqual(discovery.discover(self.config)[1]['8:1'][0]['remainder'][0]['size'], 8)
        self.files['Foo.cpp'] = b'int foo() { return 2; }\n'
        self.assertIn(b'return 2;', discovery.discover(self.config)[1]['8:1'][1]['src/Foo.cpp'])
        self.profile['spec']['options'].append('-O2')
        self.save()
        self.assertEqual(discovery.discover(self.config)[1]['8:1'][0]['profile'], self.profile)
        self.rows[16, 'foo()'].add('Code/BF2/Other.cpp')
        self.assertFalse(discovery.discover(self.config)[1])
        self.assertEqual(self.project.call_count, 5)

    def test_changed_original_and_reproducibility_are_still_checked(self):
        _, drafts, _ = discovery.discover(self.config)
        folder = discovery.pool(self.config)/'units/8:1'
        atomic_json(folder/'baseline.json', {})
        with patch.object(discovery, 'reproducible', side_effect=[True, False]) as verify:
            self.assertEqual(ownership_profile.enrolled(self.config), drafts['8:1'][0]['units'])
            self.assertEqual(ownership_profile.enrolled(self.config), {})
            self.assertEqual(verify.call_count, 2)
        self.image.data = b'different'
        with self.assertRaisesRegex(ReconError, 'changed source or compiler study'):
            discovery.discover(self.config)
        self.assertEqual(self.project.call_count, 1)

    def test_scheduling_shares_only_discovery_and_rechecks_enrollment(self):
        from recon import auto_coverage, auto_promote, auto_schedule
        _, drafts, _ = discovery.discover(self.config)
        plan = drafts['8:1'][0]
        folder = discovery.pool(self.config)/'units/8:1'
        row = dict(object_sha256='b'*64, source_sha256=plan['files']['src/Foo.cpp'])
        base = dict(plan=digest(plan), results={'8:2': row})
        state = dict(baseline=digest(base), checked=['baseline'], snapshot=digest(base))
        atomic_json(folder/'plan.json', plan)
        atomic_json(folder/'baseline.json', base)
        atomic_json(folder/'run.json', state)
        atomic_json(folder/'checks'/(state['snapshot']+'.json'), base)
        registration = dict(study=dict(discovery=dict(path='study')))
        atomic_json(self.root/ownership_profile.PATH, registration)
        self.enterContext(patch.object(ownership_profile, 'declaration',
                                       return_value=(registration, {'study': b'{"units":{}}'}, {})))
        self.enterContext(patch.object(auto_coverage, 'providers', return_value={}))
        inputs = dict(plan['files'])
        self.enterContext(patch.object(discovery.comparison, 'source_inputs',
                                       side_effect=lambda root: inputs if root == folder/'baseline' else {}))
        discover = self.enterContext(patch.object(discovery, 'discover', wraps=discovery.discover))

        def rank():
            return auto_schedule.Policy(self.config, self.profile, production=True, drafts=drafts).scope

        self.assertEqual(rank(), plan['units'])
        inputs.clear()
        self.assertEqual(rank(), {})
        inputs.update(plan['files'])
        atomic_json(folder/'run.json', dict(state, checked=[]))
        self.assertEqual(rank(), {})
        atomic_json(folder/'run.json', state)
        atomic_json(folder/'checks'/(state['snapshot']+'.json'), dict(base, results={}))
        with self.assertRaisesRegex(ReconError, 'changed queue checkpoint'):
            rank()
        discover.assert_not_called()
        atomic_json(folder/'checks'/(state['snapshot']+'.json'), base)
        self.assertEqual(auto_promote._registered(self.config), plan['units'])
        discover.assert_called_once_with(self.config)
        self.image.data = b'different'
        with self.assertRaisesRegex(ReconError, 'changed source or compiler study'):
            auto_schedule.Policy(self.config, self.profile, production=True)

    def test_boundary_validation_refuses_other_image(self):
        draft = dict(units={'8:1': 'src/Foo.cpp'}, boundary_retry={})
        with self.assertRaisesRegex(ReconError, 'different original boundary'):
            auto_boundary.validate(self.image, draft, ownership=SimpleNamespace(digest='old'))
