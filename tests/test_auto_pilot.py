"""Test the spend boundary and the order of local publication attempts offline."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import auto_advance, auto_dashboard, auto_pilot, auto_supervise
from recon.config import ReconError
from recon.util import atomic_json


class Pilot(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, local=dict(publication=dict(remote='origin', branch='matching')))
        self.enterContext(patch.object(auto_dashboard, 'run', side_effect=lambda _, run: run()))
        self.enterContext(patch.object(auto_supervise, 'log'))

    def test_unsuccessful_local_attempts_never_unlock_and_no_refill(self):
        calls = []

        def advance(view, units, limit, **kwargs):
            self.assertTrue(view.publication_pilot)
            self.assertEqual(limit, 1)
            used = view.automatic_remaining()
            calls.append(used)
            if used:
                self.assertTrue(view.reserve_automatic_job({}, str(len(calls))))
                atomic_json(self.root/'state/auto-next/run.json', dict(changes=len(calls)))
            else:
                self.assertFalse(view.reserve_automatic_job({}, 'outside-budget'))
            return dict(study=dict(status='validated'), dispatched=used,
                        production=dict(status='current'), pool=dict(pilot_owner='1:2'))

        with patch.object(auto_advance, 'run', side_effect=advance):
            report = auto_supervise.run(self.config, limit=1000, publish=True)
            self.assertEqual(report['status'], 'blocked')
            self.assertEqual(report['dispatched'], 25)
            self.assertEqual(report['pilot']['used'], 25)
            self.assertEqual(calls, [1]*25+[0])
            self.assertEqual(report['stopped'], auto_pilot.STOP)
            self.assertEqual(auto_supervise.run(self.config, limit=1000, publish=True, resume=True)['dispatched'], 25)
            self.assertEqual(auto_supervise.run(self.config, limit=900, publish=True)['dispatched'], 0)
            self.assertEqual(calls[-2:], [0, 0])
            with self.assertRaisesRegex(ReconError, 'apply'):
                auto_supervise.run(self.config, limit=10)

    def test_resume_preserves_reservations_from_three_job_checkpoint(self):
        options = dict(units=1, limit=1000, retries=1, passes=None, publish=True, windows=False)
        pilot = dict(status='waiting', limit=3, used=2)
        path = self.root/auto_supervise.RECORD
        auto_supervise._save(path, dict(version=1, options=options, status='blocked', passes=4,
                                        dispatched=2, claims={'a': '3:1', 'b': '3:2'}, retries=0,
                                        pilot=pilot, published=[]))

        def advance(view, units, limit, **kwargs):
            self.assertEqual(view.pilot_remaining, 23)
            self.assertTrue(view.reserve_automatic_job({}, '3:3'))
            return dict(study=dict(status='validated'), production=dict(status='current'), dispatched=1)

        with patch.object(auto_advance, 'run', advance):
            report = auto_supervise.run(self.config, limit=1000, publish=True, resume=True)
        self.assertEqual(report['pilot'], dict(status='waiting', limit=25, used=3))
        self.assertEqual(report['dispatched'], 3)
        self.assertEqual(len(auto_supervise._read(path)['claims']), 3)
        self.assertEqual(auto_pilot.start(report['pilot']), report['pilot'])
        for limit, used in ((2, 1), (3, 4), (3.0, 2), (25, 26), (25, -1), (25, True)):
            with self.subTest(limit=limit, used=used), self.assertRaisesRegex(ReconError, 'checkpoint'):
                auto_pilot.start(dict(pilot, limit=limit, used=used))

    def test_crash_reuses_paid_pilot_claim(self):
        def advance(view, units, limit, **kwargs):
            self.assertTrue(view.reserve_automatic_job({}, '3:1'))
            self.assertEqual(view.automatic_remaining(), 0)
            if step.call_count == 1:
                raise KeyboardInterrupt
            return dict(study=dict(status='validated'), production=dict(status='current'), stopped='budget')

        with patch.object(auto_advance, 'run', side_effect=advance) as step:
            with self.assertRaises(KeyboardInterrupt):
                auto_supervise.run(self.config, publish=True, limit=10)
            with self.assertRaisesRegex(ReconError, 'original options'):
                auto_supervise.run(self.config, publish=True, limit=20)
            report = auto_supervise.run(self.config, publish=True, limit=10, resume=True)
        self.assertEqual(report['pilot']['used'], 1)
        self.assertEqual(report['dispatched'], 1)

    def test_delivery_survives_a_transient_failure_from_another_owner(self):
        delivered = dict(status='pushed', commit='a'*40, sources=['src/f.cpp'])
        transient = dict(reason='build_host: SSH operation timed out')
        result = dict(study=dict(status='validated'), production=dict(status='current'))
        first = dict(result, publication=delivered, production=dict(status='partial', owners={'3:4': transient}))
        with patch.object(auto_advance, 'run', side_effect=[first, result]), patch('time.sleep'):
            report = auto_supervise.run(self.config, publish=True, limit=5)
        self.assertEqual(report['retries'], 1)
        self.assertEqual(report['pilot']['status'], 'passed')
        self.assertEqual(report['pilot']['commit'], delivered['commit'])

    def test_delivery_requires_source_and_destination(self):
        success = dict(status='pushed', commit='a'*40, sources=['src/f.cpp'])
        local = dict(production=dict(status='published', accepted=['3:1']), dashboard=dict(status='refreshed'))
        for p in ({}, dict(success, sources=['README.md']), dict(success, commit='bad'), dict(success, status='blocked')):
            self.assertIsNone(auto_pilot.accepted(self.config, dict(local, publication=p)))
        self.assertIsNone(auto_pilot.accepted(self.config, dict(publication=success, dashboard=dict(status='blocked'))))
        self.assertEqual(auto_pilot.accepted(self.config, dict(publication=success))['commit'], success['commit'])
        self.config.local.clear()
        self.assertEqual(auto_pilot.accepted(self.config, local)['units'], ['3:1'])
        self.assertIsNone(auto_pilot.accepted(self.config, dict(local, dashboard={})))

    def test_only_one_closable_owner_or_needed_provider(self):
        base = dict(unresolved=0, headers=0, calls=0, size=1, remaining=5)
        far = dict(base, unit='4:1', symbol='4:5')
        close = dict(base, remaining=2, unit='4:2', symbol='4:6')
        sibling = dict(close, symbol='4:7')
        provider = dict(far, needed_by=['src/dependent.cpp'])
        q = Mock(ready=[far, close, close])
        policy = SimpleNamespace(mapped={}, providers={})
        self.assertIsNone(auto_pilot.restrict([q], policy))
        self.assertFalse(policy.owners)
        q.ready = [far, close, sibling]
        self.assertEqual(auto_pilot.restrict([q], policy), '4:2')
        self.assertIsNone(auto_pilot.restrict([q], policy, 1))
        q.ready = [provider, close]
        self.assertIsNone(auto_pilot.restrict([q], policy))
        policy.providers = {'4:1': provider['needed_by']}
        self.assertIsNone(auto_pilot.restrict([q], policy, 0))
        self.assertEqual(auto_pilot.restrict([q], policy, 1), '4:1')
        self.assertEqual(policy.owners, {'4:1'})
        q.ready.append(sibling)
        self.assertEqual(auto_pilot.restrict([q], policy), '4:2')
        q.ready = [dict(provider, parked_siblings=['4:9'], baseline_percentage=50)]
        self.assertIsNone(auto_pilot.restrict([q], policy))

    def test_mapped_then_measured_gaps_and_only_runnable_siblings(self):
        row = dict(unresolved=0, headers=1, calls=0, size=1, remaining=1,
                   unit='4:1', symbol='4:10', unit_gaps=30)
        cheap = dict(row, unit='4:2', symbol='4:20', unit_gaps=1, remaining=2)
        ready = [row, cheap, dict(cheap, symbol='4:21')]
        self.assertEqual(auto_pilot.choose(reversed(ready)), '4:2')
        self.assertEqual(auto_pilot.choose(ready, budget=1), '4:1')
        self.assertEqual(auto_pilot.choose(ready, mapped={'4:1'}), '4:1')
        self.assertIsNone(auto_pilot.choose([cheap, dict(row, unverified=1)]))
        self.assertEqual(auto_pilot.choose([cheap], budget=1, mapped={'4:2'}), '4:2')
