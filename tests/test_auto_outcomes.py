"""Only a verified repeated build may preempt another worker request."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from recon import auto_outcomes, loop
from recon.util import atomic_json, digest
import test_auto_saved


class HistoryTests(unittest.TestCase):
    def setUp(self):
        self.base = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.source = 'src/f.cpp'
        self.unit = SimpleNamespace(source=self.source, body=lambda body: b'int f()'+body,
                                    measured_objects={})
        self.compare = loop.Comparison.__new__(loop.Comparison)
        self.compare.unit = self.unit
        self.compare.context = 'a'*64
        self.compare.prior_attempts = []
        self.compare.base = self.base
        self.compare.baseline = self.row(b'{return 1;}')

    def row(self, body, obj='b', header='c'):
        name = '/checkout/'+self.source
        pin = sha256(self.unit.body(body)).hexdigest()
        return dict(state='different', judge_state='different', percentage=87, object_sha256=obj*64,
                    source_sha256=pin, dependencies={name:dict(path=name, sha256=pin),
                    '/checkout/src/f.h': dict(path='/checkout/src/f.h', sha256=header*64)})

    def save(self, body, **kwargs):
        row = self.row(body, **kwargs)
        pin = sha256(body).hexdigest()
        atomic_json(self.base/pin/'comparison.json', row)
        (self.base/pin/'body').write_bytes(body)
        return dict(context=self.compare.context, candidate=pin, report=digest(row),
                    state=row['state'], percentage=row['percentage'])

    def metadata(self, *attempts):
        return dict(tier='small', task=dict(context=self.compare.context, automatic_chat=1), functions=['f'],
                    runs=[dict(status='completed') for _ in attempts],
                    results={'f/'+str(i+1):dict(evidence=e) for i,e in enumerate(attempts)})

    def test_equal_output_at_same_inputs_even_in_single_tier(self):
        old = self.save(b'{return (1);}')
        self.assertEqual(self.compare.stagnation(self.metadata(old))['equivalent'], 'current source')
        self.assertEqual(self.compare.stall_reason, auto_outcomes.REASON)
        first = self.save(b'{return 2;}', obj='f')
        last = self.save(b'{return (2);}', obj='f')
        self.assertIsNone(self.compare.stagnation(self.metadata(first)))
        repeat = self.compare.stagnation(self.metadata(first, last))
        self.assertEqual(repeat['equivalent'], 'earlier attempt')
        self.assertEqual(repeat['attempts'], 2)

    def test_earlier_job_and_restart(self):
        e = self.save(b'{return 2;}', obj='f')
        self.unit.measured_objects = {auto_outcomes.fingerprint(self.source, self.row(b'{return 3;}', 'f')): b''}
        for _ in range(2):
            self.assertEqual(self.compare.stagnation(self.metadata(e))['equivalent'], 'previous job')
        altered = self.save(b'{return (2);}', obj='f', header='d')
        self.assertIsNone(self.compare.stagnation(self.metadata(altered)))
        (self.base/e['candidate']/'body').write_bytes(b'changed')
        self.assertIsNone(self.compare.stagnation(self.metadata(e)))

    def test_stale_incomplete_or_wrong_task_does_not_stop(self):
        e = self.save(b'{return (1);}')
        for field, value in (('state','exact'), ('report','f'*64), ('context','z'), ('percentage',82)):
            self.assertIsNone(self.compare.stagnation(self.metadata(dict(e, **{field:value}))))
        self.assertIsNone(self.compare.stagnation(self.metadata(None)))
        self.assertIsNone(self.compare.stagnation(self.metadata(self.save(b'{return 1;}',header='f'))))
        del self.unit.measured_objects
        self.assertIsNone(self.compare.stagnation(self.metadata(e)))

    def test_low_start_can_use_its_existing_second_attempt(self):
        self.compare.baseline['percentage'] = 10
        first = self.save(b'{return 1;}')
        last = self.save(b'{return (1);}')
        self.assertIsNone(self.compare.stagnation(self.metadata(first)))
        self.assertEqual(self.compare.stagnation(self.metadata(first,last))['equivalent'], 'earlier attempt')

    def test_prior_judge_cannot_replace_the_fresh_comparison(self):
        saved = test_auto_saved.SavedTests()
        saved.setUp()
        self.addCleanup(saved.doCleanups)
        body = b'{return 1;}'
        pin = sha256(body).hexdigest()
        row = saved.row(87, pin)
        row.update(judge_state='different', object_sha256='e'*64)
        evidence, _ = saved.save(body, **row)
        job = saved.report(evidence)
        unit = SimpleNamespace(config=saved.view, plan=saved.plan, item=saved.item, source=saved.source,
                               inputs=dict(saved.inputs), body=lambda candidate: candidate)
        self.assertNotEqual(saved.context['identity']['judge'],saved.plan['profile']['judge_sha256'])
        self.assertEqual(auto_outcomes.prior(unit, job), {auto_outcomes.fingerprint(saved.source,row):body})
        unit.inputs[saved.header]='f'*64
        self.assertEqual(auto_outcomes.prior(unit,job),{})

    def test_keep_three_distinct_improved_objects(self):
        saved = test_auto_saved.SavedTests()
        saved.setUp()
        self.addCleanup(saved.doCleanups)
        entries = [saved.save(('{return %d;}' % i).encode(), 90-i, object_sha256=c*64)[0]
                   for i,c in enumerate('aabcd')]
        saved.report(*entries)
        self.assertEqual([x.percentage for x in saved.candidates()], [90,88,87])
