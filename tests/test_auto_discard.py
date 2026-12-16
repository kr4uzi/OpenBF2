"""Replaying an owner must settle its joint dependency on fresh objects."""
from contextlib import nullcontext
from copy import deepcopy
from hashlib import sha256
from types import SimpleNamespace
from unittest.mock import patch

from discard_fixtures import CONSUMER, PROVIDER, fixture
from match import ELF, all as whole
from recon import auto_coverage, auto_owners as owners, auto_promote as promote
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash
from support import RootCase


class JointPublication(RootCase):
    def setUp(self):
        super().setUp()
        program, a, b = fixture()
        self.image = ELF(program)
        self.rows = {}
        for i, data in [(PROVIDER, a), (CONSUMER, b)]:
            unit = '4:'+str(i)
            path = self.root/(str(i)+'.o')
            atomic_bytes(path, data)
            self.rows[unit] = dict(unit=unit, status='built', kind='source', object=str(path),
                                   dependencies={}, sha256=file_hash(path))
        self.key, self.owner = '4:3', '4:1'
        self.current = whole.measure(self.image, list(self.rows.values()))
        self.items = {'4:4': dict(address=0x1010, size=6)}

    def test_a_request_requires_all_selected_bodies_and_is_never_a_verdict(self):
        judge, report, results, complete = owners.compare(self.image, self.rows, self.key, self.items)
        self.assertFalse(complete)
        literals = auto_coverage.foreign_literals(judge, report)
        self.assertEqual(owners.joint_request(judge, report, results, literals), self.owner)
        self.assertIsNone(owners.joint_request(judge, report, results, []))
        self.assertIsNone(owners.joint_request(judge, report, results, literals*2))
        bad = dict(report, checks=report['checks']+[dict(check='data', state='unverified')])
        self.assertIsNone(owners.joint_request(judge, bad, results, literals))
        results['4:4']['state'] = 'different'
        self.assertIsNone(owners.joint_request(judge, report, results, literals))
        self.assertEqual(report['state'], 'incomplete')

    def test_both_fresh_digests_and_verdicts_are_required(self):
        proof = promote._joint_proof(self.key, self.owner, self.rows, self.current)
        self.assertEqual(proof['owner'], [4, 1])
        for fault in ('consumer', 'provider', 'open', 'missing', 'ambiguous', 'wrong owner'):
            current = deepcopy(self.current)
            proof, = current['joint']['discarded']
            if fault == 'consumer':
                proof['object_sha256'] = 'different'
            elif fault == 'provider':
                proof['owner_sha256'] = 'different'
            elif fault == 'open':
                current['units'][1]['verdict'] = 'unverified'
            elif fault == 'missing':
                current['joint']['discarded'].clear()
            elif fault == 'ambiguous':
                current['joint']['discarded'].append(proof)
            else:
                proof['owner'] = [4, 2]
            with self.subTest(fault=fault), self.assertRaisesRegex(ReconError, 'incomplete production'):
                promote._joint_proof(self.key, self.owner, self.rows, current)

    def test_later_edits_must_preserve_the_consumer(self):
        desc = dict(units=self.rows)
        unit = SimpleNamespace(program=promote.PROGRAM, config=SimpleNamespace(root=self.root),
                               profile={}, description=self.root/'build.json', inputs={},
                               description_hash=digest(desc), original=self.image, check_inputs=lambda: None)
        atomic_json(unit.description, desc)
        proof, = self.current['joint']['discarded']
        record = dict(program=unit.program, unit=self.key, joint_discard=proof)
        self.enterContext(patch.object(promote.headers, 'accepted_units', return_value=[(None, record)]))
        self.enterContext(patch.object(owners, 'compile_tree', return_value=self.rows))
        self.enterContext(patch.object(promote.calibration, 'workspace', return_value=nullcontext(self.root)))
        edits = {'src/shared.h': b'// proposed'}
        hashes = {self.owner: self.rows[self.owner]['sha256']}
        promote.preserve_joint(unit, edits, hashes)
        with self.assertRaisesRegex(ReconError, 'reproduce'):
            promote.preserve_joint(unit, edits, {self.owner: 'changed'})
        atomic_bytes(self.root/'3.o', fixture('string')[2])
        self.rows[self.key]['sha256'] = file_hash(self.root/'3.o')
        with self.assertRaisesRegex(ReconError, 'lost a jointly'):
            promote.preserve_joint(unit, edits, hashes)

    def test_receipt_keeps_the_joint_proof_separate_from_standalone_facts(self):
        config = SimpleNamespace(root=self.root)
        profile = dict(program_sha256=sha256(self.image.data).hexdigest(),
                       fingerprint='profile', judge_sha256='judge', spec={}, identity={},
                       experiment='1', compiler_sha256='compiler')
        inputs = {}
        mapping = {}
        for key, symbol in ((self.owner, '4:2'), (self.key, '4:4')):
            name = 'src/'+key.replace(':', '_')+'.cpp'
            inputs[name] = b'// fixture'
            self.rows[key]['dependencies'] = {'/checkout/'+name: dict(path='/checkout/'+name)}
            mapping[key] = dict(source=name, bodies={symbol: 'body'})
        desc = dict(units=mapping)
        path = mapping[self.key]['source']
        owner = SimpleNamespace(path=path, items=self.items)
        _, _, owner.rows, _ = owners.compare(self.image, self.rows, self.key, self.items)
        trial = dict(object_sha256=self.rows[self.key]['sha256'], requires_joint_owner=self.owner)
        trials = {self.key: dict(headers=[], reused=[], trials=[trial])}
        args = config, self.image, desc, self.rows, {self.key: owner}, profile, inputs, trials, self.current
        records = promote._records(*args)
        config.compile_workers = 3
        _, current, checked = promote._measure_pair(
            config, self.image, list(self.rows.values()), self.rows, {self.owner: mapping[self.owner]})
        self.assertEqual(current, self.current)
        self.assertEqual(set(checked), {self.owner})
        self.assertEqual(promote._records(*args, checked), records)
        record, = [r for r in records if r['unit'] == self.key]
        self.assertEqual(record['joint_discard'], self.current['joint']['discarded'][0])
        self.assertEqual(record['after']['unit_state'], 'incomplete')
        self.assertNotIn('unit complete', record['after']['facts'])
        del trial['requires_joint_owner']
        with self.assertRaisesRegex(ReconError, 'replay differs'):
            promote._records(*args)
