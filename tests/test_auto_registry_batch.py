"""A declaration merge can share one production comparison, never its verdict."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import (auto_headers, auto_owners as owners, auto_promote as promote,
                   auto_registry_batch as batch, comparison)
from recon.config import ReconError
from recon.util import digest


IDS = batch.REGISTRY


def registry(*names, scope='world'):
    entries = '\n'.join('extern const unsigned int '+name+';' for name in names)
    return ('#ifndef CORE_IDS_H\n#define CORE_IDS_H\nnamespace dice {\nnamespace hfe {\n'
            'namespace '+scope+' {\n'+entries+'\n}\n}\n}\n#endif\n').encode()


def add(before, *names, **kwargs):
    return auto_headers._reconcile(before, auto_headers._clean(registry(*names, **kwargs)))


class Additions(unittest.TestCase):
    def setUp(self):
        self.base = registry('IID_Old')
        self.one = add(self.base, 'IID_A', 'IID_Common')
        self.two = add(self.one, 'IID_B', 'IID_Common')

    def check(self, two, *, one=None, new=None, live=None):
        earlier = SimpleNamespace(path='src/A.cpp')
        current = SimpleNamespace(path='src/B.cpp')
        return batch.affected({IDS: self.base}, {IDS: one or self.one} | (live or {}),
                              {IDS: two, current.path: b'code'} | (new or {}), current,
                              {'a': earlier}, {'a': dict(headers=[IDS], reused=[])}, {'Ids.h', 'A.h'})

    def test_only_canonical_external_identifiers_are_mergeable(self):
        self.assertEqual(self.check(self.two), {'a'})
        for value in (self.one, add(self.one, 'LABEL'), add(self.one, 'IID_A', scope='another'),
                      self.two.replace(b'IID_A;', b'IID_X;'), self.two.replace(b'IID_Old;', b'IID_New;'),
                      self.two.replace(b'extern const unsigned int IID_B;', b'const unsigned int IID_B = 3;'),
                      self.two.replace(b'IID_B;', b'IID_B; // extra'),
                      self.two.replace(b'#endif', b'#define EXTRA\n#endif'), b'invalid',
                      add(self.one, *('CID_Item'+str(i) for i in range(31)))):
            with self.subTest(value=value):
                self.assertFalse(self.check(value))

    def test_a_later_addition_rechecks_both_writers_and_readers(self):
        accepted = {k: SimpleNamespace(path='src/'+k+'.cpp') for k in ('a', 'b', 'c')}
        details = {'a': dict(headers=[IDS], reused=[]), 'b': dict(headers=[], reused=[IDS]),
                   'c': dict(headers=[], reused=['src/Other.h'])}
        affected = batch.affected({IDS: self.base}, {IDS: self.one}, {IDS: self.two},
                                  SimpleNamespace(path='src/D.cpp'), accepted, details, {'Ids.h'})
        self.assertEqual(affected, {'a', 'b'})

    def test_other_consumer_or_header_collisions_remain_separate(self):
        self.assertFalse(self.check(self.two, new={'src/Nested/A.h': b'other'}))
        self.assertFalse(self.check(self.two, new={'src/Nested/ids.h': b'other'}))
        self.assertFalse(self.check(self.two, live={'src/B.cpp': b'upgrade'}))
        self.assertFalse(self.check(self.two, live={'src/C.h': b'old'}, new={'src/C.h': b'new'}))
        self.assertFalse(self.check(self.two, one=self.base))


class Replay(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(TemporaryDirectory()))
        self.config = SimpleNamespace(root=root, original=lambda name: root/'image')
        self.original = b'fixture'
        (root/'image').write_bytes(self.original)
        self.image = SimpleNamespace(data=self.original)
        self.settings = dict(status='validated', program=owners.PROGRAM, pins={},
                             judge_sha256=owners.build.judge_hash(), program_sha256=sha256(self.original).hexdigest())
        self.before = {owners.MAPPING: b'{"units":{}}', IDS: registry('IID_Old')}
        self.first = add(self.before[IDS], 'CID_A', 'IID_Common')
        self.last = add(self.first, 'CID_B', 'IID_Common')
        self.a, self.b = self.owners = [
            SimpleNamespace(key='3:'+str(i), path='src/'+name+'.cpp', exact=1, rows={'x': {}}, verify=Mock(),
                            checkpoint={}, symbol='3:'+str(i+10)) for i, name in enumerate('AB', 1)]
        self.selected = dict(partial={}, regressions=[], uses_runtime=False, weak_differences=[], new_matches={},
                             object_sha256='a'*64)
        self.trial = self.enterContext(patch.object(owners, 'trial', return_value=(self.selected, {}, False)))
        self.replay = self.enterContext(patch.object(promote, 'replay', side_effect=self.joint))

    def joint(self, config, image, baseline, live, desc, accepted, profile, details):
        # Supply a minimal independent receipt to the real partial-output validation.
        objects, rows = {}, []
        for key, owner in accepted.items():
            facts = ['unit '+key+' '+profile['program_sha256'], 'checks function '+owner.symbol, 'binding '+owner.symbol]
            objects[key] = self.selected['object_sha256']
            after = dict(object_sha256=objects[key], source_sha256=sha256(live[owner.path]).hexdigest(),
                         state='exact', unit_state='incomplete', facts=facts, facts_sha256=digest(facts))
            rows.append(dict(unit=key, source=owner.path, program_sha256=profile['program_sha256'], partial={},
                             exact_symbols=[owner.symbol], symbol=owner.symbol, description=digest(desc), after=after))
        return rows, dict(objects=objects, complete=0, functions=len(rows))

    def compare(self):
        def attempt(config, image, owner, live, desc, profile, scope, limit, detail, **options):
            self.assertEqual(live[IDS], self.before[IDS] if owner is self.a else self.first)
            detail.update(headers=[IDS], reused=[], trials=[self.selected], selected_trial=0)
            changes = {owner.path: b'source', IDS: self.first if owner is self.a else self.last}
            return changes, dict(units=desc['units'] | {owner.key: dict(partial={})})

        with patch.object(promote, 'pending', return_value=None), patch.object(promote, '_guard'), \
                patch.object(promote, '_live', return_value=self.before), \
                patch.object(owners.build, 'validate_description', side_effect=lambda d: d), \
                patch.object(promote, '_registered', return_value={}), \
                patch.object(owners, 'candidates', return_value=self.owners), \
                patch.object(promote, '_select', return_value=([(o, None) for o in self.owners], {})), \
                patch.object(promote.ownership_profile, 'select', return_value=self.settings), \
                patch.object(owners, 'attempt', side_effect=attempt), \
                patch.object(promote.ELF, 'read', return_value=self.image), \
                patch.object(promote, '_partial_inputs', return_value={}):
            return promote.run(self.config, units=2, study=dict(status='validated', winner='1'))

    def test_earlier_owner_is_remeasured_then_both_go_through_one_final_replay(self):
        result = self.compare()
        self.assertEqual(result['status'], 'verified', result)
        self.assertEqual(result['accepted'], [self.a.key, self.b.key])
        self.trial.assert_called_once()
        self.assertIs(self.trial.call_args.args[2], self.a)
        self.assertEqual(self.trial.call_args.args[3][IDS], self.last)
        self.assertEqual(self.trial.call_args.args[-1], {self.a.path, IDS})
        self.replay.assert_called_once()
        self.assertEqual(self.replay.call_args.args[3][IDS], self.last)
        self.assertEqual(list(self.replay.call_args.args[5]), [self.a.key, self.b.key])

    def test_merged_recheck_must_keep_objects_partial_bindings_and_all_old_facts(self):
        for delta in [dict(object_sha256='other'), dict(regressions=['lost']), dict(partial=None),
                      dict(partial={'3:11': 'different'}), dict(weak_differences=['3:17'])]:
            with self.subTest(delta=delta):
                self.trial.return_value = (self.selected | delta, {}, False)
                result = self.compare()
                self.assertEqual(result['accepted'], [self.a.key], result)
                self.assertEqual(result['owners'][self.b.key]['status'], 'deferred')
                self.assertEqual(self.replay.call_args.args[3], {IDS: self.first, self.a.path: b'source'})

    def test_changed_dependency_or_deterministic_compile_failure_defers_only_second(self):
        for error in (owners.DependencyMismatch(set(), {'new.h'}, 'sha'),
                      comparison.CompileError(self.a.key+' compiler exit 1 source: error: conflicting name')):
            with self.subTest(error=error):
                self.trial.side_effect = error
                result = self.compare()
                self.assertEqual(result['accepted'], [self.a.key], result)

    def test_transport_or_queue_change_blocks_instead_of_falling_back(self):
        for error in (comparison.CompileError('build_host: unavailable'), ReconError('queue changed')):
            with self.subTest(error=error):
                self.trial.side_effect = error
                result = self.compare()
                self.assertEqual(result['status'], 'blocked')
                self.assertEqual(result['reason'], str(error))
                self.replay.assert_not_called()

    def test_joint_lost_match_falls_back_to_first_original_stage(self):
        def conflict(*args):
            if len(args[5]) == 2:
                raise ReconError('owner: joint build lost verified functions or complete units')
            return self.joint(*args)
        self.replay.side_effect = conflict
        self.assertEqual(self.compare()['accepted'], [self.a.key])
        self.assertEqual(self.replay.call_count, 2)
        self.assertEqual(self.replay.call_args.args[3][IDS], self.first)

    def test_no_fallback_for_pending_registry_group(self):
        with patch.object(batch, 'preserved', return_value=False), self.assertRaisesRegex(ReconError, 'pending'):
            promote._replay_batch(self.config, self.image, self.before, {}, {}, {o.key: o for o in self.owners},
                                   self.settings, {}, None, registry={self.a.key})
        self.replay.assert_not_called()
