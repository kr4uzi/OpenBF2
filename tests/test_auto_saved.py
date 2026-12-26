"""Historical bodies require original compiler receipts and unchanged identities."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from recon import auto_plan, auto_saved
from recon.util import atomic_bytes, atomic_json, digest


class SavedTests(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.view = SimpleNamespace(root=root)
        self.item = dict(symbol='3:6', unit='3:1', prototype='f()', size=17)
        self.source = 'src/File.cpp'
        self.header = 'src/Header.h'
        self.inputs = {self.source: '1'*64, self.header: '2'*64, 'src/unused.h': '3'*64}
        profile = dict(program='game', program_sha256='a'*64, kit='kit', language='c++',
                       identity={'compiler_sha256': 'c'*64}, spec={'options': ['-O2']},
                       fingerprint='b'*64, judge_sha256='d'*64)
        unit = dict(name='File.cpp', source=self.source, bodies={'3:6': 'slot'})
        self.plan = dict(pilot=[self.item], remainder=[], units={'3:1': self.source}, profile=profile,
                         description=dict(units={'3:1': unit}))
        old = dict(profile, unit_name=unit['name'], fingerprint='f'*64, judge_sha256='e'*64)
        identity = dict(program=profile['program'], program_sha256=profile['program_sha256'], source=self.source,
                        profile=old['fingerprint'], judge=old['judge_sha256'], symbol='3:6', unit='3:1',
                        description=digest(self.plan['description']))
        self.context = dict(profile=old, identity=identity, inputs=self.inputs,
                            baseline=self.row(10, self.inputs[self.source]))
        self.state = {'finished': {}}

    def row(self, score, source_hash):
        dependencies = {'/checkout/'+name: dict(path='/checkout/'+name, sha256=value)
                        for name, value in ((self.source, source_hash), (self.header, self.inputs[self.header]))}
        dependencies['/usr/include/lib.h'] = 'kit'
        return dict(state='different', percentage=score, dependencies=dependencies, source_sha256=source_hash)

    def save(self, body, score=75, *, reference=False, error=None, context=None, **extra):
        record = context or self.context
        key = digest([record[k] for k in ('identity', 'inputs', 'baseline')])
        report = self.row(score, '8'*64) if error is None else dict(
            state='compile_failed', percentage=0, diagnostics=error)
        report.update(extra)
        evidence = dict(context=key, candidate=sha256(body).hexdigest(), report=digest(report),
                        state=report['state'], percentage=report['percentage'])
        path = self.view.root/'state/comparisons'/key/evidence['candidate']
        atomic_json(path.parent/'baseline.json', record)
        atomic_bytes(path/'body', body)
        atomic_json(path/('reference.json' if reference else 'comparison.json'), report)
        return evidence, path

    def report(self, *worker, reference=None):
        job = dict(symbol='3:6', status='parked', baseline_percentage=10, runs=[dict(evidence=list(worker))])
        if reference:
            job['reference'] = dict(evidence=reference)
        self.state['finished']['3:6'] = job
        return job

    def candidates(self):
        return auto_saved.candidates(self.view, self.plan, self.state, self.item)

    def test_best_per_origin_and_old_winner_survive_weaker_retry(self):
        previous, _ = self.save(b'{return 0;}', 99)
        self.state['retried'] = {'3:6': dict(report=self.report(previous))}
        ref, _ = self.save(b'{return 1;}', 88, reference=True)
        a, _ = self.save(b'{return 2;}', 80)
        b, _ = self.save(b'{return 3;}', 79)
        self.report(b, a, b, reference=ref)
        rows = self.candidates()
        self.assertEqual([(r.percentage, r.reference) for r in rows], [(99, False), (88, True), (80, False)])
        self.assertEqual(rows[1].body, b'{return 1;}')
        self.assertEqual(rows[1].inputs, self.inputs)
        self.assertEqual(rows[1].dependencies, {self.header: '2'*64, self.source: '1'*64})
        self.assertEqual(rows[1].report['source_sha256'], '8'*64)
        self.report(previous)
        self.assertEqual(len(self.candidates()), 1)

    def test_earliest_candidate_remains_available_across_a_second_and_third_retry(self):
        earliest = self.report(self.save(b'{return 0;}', 99)[0])
        first = self.report(self.save(b'{return 1;}', 80)[0])
        second = self.report(self.save(b'{return 2;}', 77)[0])
        self.state['retried'] = {'3:6': dict(report=second, previous=dict(
            report=first, previous=dict(report=earliest)))}
        self.state['finished'].clear()
        self.assertEqual([x.percentage for x in self.candidates()], [99, 80, 77])
        self.report(self.save(b'{return 3;}', 79)[0])
        self.assertEqual([x.percentage for x in self.candidates()], [99, 80, 79, 77])

    def test_compile_failure_reuses_baseline_and_reports_the_missing_header(self):
        error = 'dependency scan exit 1\n/checkout/src/File.cpp:7:2: fatal error: A/F.h: No such file or directory'
        missing, _ = self.save(b'{return x;}', error=error)
        syntax, _ = self.save(b'{return;}', error='syntax error before return')
        self.report(missing, syntax)
        row, = self.candidates()
        self.assertEqual(row.report['state'], 'compile_failed')
        self.assertEqual(row.missing, ('A/F.h',))
        self.assertEqual(row.dependencies, {self.header: '2'*64, self.source: '1'*64})
        undeclared, _ = self.save(b'{return f();}', error='compiler exit 1\nf undeclared')
        self.report(undeclared)
        self.assertEqual(self.candidates()[0].missing, ())

    def test_rejects_tampered_or_incompatible_inputs(self):
        evidence, path = self.save(b'{return 1;}')
        self.report(evidence)
        for file in (path/'body', path/'comparison.json', path.parent/'baseline.json'):
            original = file.read_bytes()
            file.write_bytes(b'changed')
            self.assertEqual(self.candidates(), [])
            file.write_bytes(original)
        self.assertTrue(self.candidates())
        body = path/'body'
        body.rename(self.view.root/'copy')
        body.symlink_to(self.view.root/'copy')
        self.assertEqual(self.candidates(), [])
        body.unlink()
        (self.view.root/'copy').rename(body)
        self.assertTrue(self.candidates())
        for field in ('identity', 'spec', 'program_sha256', 'kit', 'language'):
            with self.subTest(field=field):
                old = self.plan['profile'][field]
                self.plan['profile'][field] = 'other'
                self.assertEqual(self.candidates(), [])
                self.plan['profile'][field] = old
        self.plan['description']['units']['3:1']['bodies']['3:6'] = 'another_slot'
        self.assertEqual(self.candidates(), [])

    def test_only_safe_improvements_and_verified_dependencies(self):
        cases = [
            self.save(b'{return 1;}', 10),
            self.save(b'{return 2;}', 95, regressions=['lost']),
            self.save(b'{volatile int i = 3; return i;}'),
            self.save(b'{return 4;}', dependencies={'/checkout/src/File.cpp': 'kit'}),
            self.save(b'{return 5;}', 100, state='unverified'),
            self.save(b'{return 6;}', 95, reference=True),
        ]
        for evidence, _ in cases:
            self.report(evidence)
            self.assertEqual(self.candidates(), [])
        old = deepcopy(self.context)
        old['identity']['unit'] = '3:2'
        self.report(self.save(b'{return 7;}', context=old)[0])
        self.assertEqual(self.candidates(), [])

    def test_explicit_pilot_pin_only_crosses_description_boundaries(self):
        evidence, _ = self.save(b'{return 7;}', 92)
        job = self.report(evidence)
        job.update(strongest=evidence, retained='worker')
        parent = auto_plan.folder(self.view)
        pilot, prior = deepcopy(self.plan), deepcopy(self.state)
        prior.update(checked=['pilot', 'remainder'])
        atomic_json(parent/'plan.json', pilot)
        atomic_json(parent/'run.json', prior)
        self.view.extended_queue = True
        self.plan.update(parent=digest([pilot, prior]), seeds={'3:6': evidence['candidate']})
        self.plan['description']['extension'] = True
        self.state = {'finished': {}}
        seed = auto_plan.folder(self.view)/'seeds'/evidence['candidate']
        atomic_bytes(seed, b'{return 7;}')
        self.assertTrue(self.candidates()[0].pinned)
        self.assertTrue(self.view.extended_queue)
        seed.write_bytes(b'{return 8;}')
        self.assertEqual(self.candidates(), [])
        seed.write_bytes(b'{return 7;}')
        self.plan['experiments'] = {'3:1': dict(options=['-O1'])}
        self.assertEqual(self.candidates(), [])
        self.plan.pop('experiments')
        self.plan['description']['units']['3:1']['bodies']['3:6'] = 'different_slot'
        self.assertEqual(self.candidates(), [])
        self.plan['description']['units']['3:1']['bodies']['3:6'] = 'slot'
        self.assertTrue(self.candidates()[0].pinned)
        atomic_json(parent/'run.json', dict(prior, changed=True))
        self.assertEqual(self.candidates(), [])
