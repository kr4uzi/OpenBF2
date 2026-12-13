"""Verify offline study summaries using isolated evidence and invented ELF objects."""
import json
from pathlib import Path
from unittest.mock import patch

from dice_fixtures import DiceCase
from recon import build, calibration, profiles, progress_studies as studies, type_batch, type_family
from recon.util import atomic_bytes, atomic_json, digest, file_hash


class StudyTests(DiceCase):
    def setUp(self):
        super().setUp()
        self.config.data.pop('testing')
        self.identity.update(image='1'*64, rootfs='2'*64)
        self.target = self.root/'targets/test'

    def profile(self, failed=False):
        # DiceCase replaces the compiler and kit with a local ELF writer.
        plan = dict(version=2, anchors=self.anchors, worker_includes=['src'])
        for name in ('discovery', 'holdout'):
            path = self.root/(name+'.json')
            atomic_json(path, getattr(self, name))
            plan[name] = dict(path=path.name, sha256=file_hash(path))
        path = self.target/'dice.json'
        atomic_json(path, plan)
        if failed:
            self.objects['unit3.cpp'] = self.o3['unit3.cpp']
        result = profiles.flagsearch(self.config, path, 3)
        self.assertEqual(result['status'], 'measured' if failed else 'validated')
        return self.root/result['evidence']

    def read(self, path=None):
        with patch.object(build, 'compile_step', side_effect=AssertionError), patch.object(
                build, 'kit_identity', side_effect=AssertionError):
            return studies.collect(self.config, 'test', path)

    def test_independent_holdout_and_rehashed_false_verdict(self):
        folder = self.profile(failed=True)
        data = self.read()
        self.assertEqual(data['scope'], 'isolated')
        self.assertIsNone(data['study'])
        c = data['compiler']
        self.assertEqual((c['discovery']['exact'], c['required']['exact'], c['holdout']['exact']), (54, 12, 11))
        self.assertEqual(c['production_validated'], 0)
        path = folder/'validation.json'
        doc = json.loads(path.read_bytes())
        doc['result']['status'] = 'validated'
        doc['fingerprint'] = digest([folder.name, 'validation', doc['result']])
        atomic_json(path, doc)
        self.assertIsNone(self.read()['compiler'])

    def test_positive_verdict_needs_current_pins_and_objects(self):
        folder = self.profile()
        self.assertEqual(self.read()['compiler']['production_validated'], 1)
        src = self.root/'unit4.cpp'
        original = src.read_bytes()
        src.write_bytes(b'changed')
        self.assertIsNone(self.read()['compiler'])
        src.write_bytes(original)
        obj = next((self.root/'cache/calibration'/folder.name).glob('*/*/unit.o'))
        obj.write_bytes(b'changed')
        self.assertIsNone(self.read()['compiler'])

    def test_testing_disabled_and_missing_receipts(self):
        self.assertEqual(self.read(), dict(scope='isolated', compiler=None, study=None))
        self.profile()
        self.config.data['testing'] = dict(enabled=True)
        self.assertIsNone(self.read()['compiler'])
        with self.assertRaises(ValueError):
            self.read('state/types/batches/'+'f'*64+'/report.json')

    def batch(self):
        target = {'class': 'Child', 'unit': '1:1', 'imports': [], 'variants': ['order-inline'],
                  'bases': [{'class': 'Parent', 'unit': '1:2'}]}
        units = {'1:1': 'tree/a.cpp', '1:2': 'tree/b.cpp'}
        for name in units.values():
            atomic_bytes(self.root/name, b'// local-only input')
        doc = dict(self.discovery, axes={}, includes=['tree'], units=units,
                   pins={n: file_hash(self.root/n) for n in units.values()}, probes=[])
        snapshot = dict(path='snapshot.json', sha256=digest(doc))
        atomic_json(self.root/'snapshot.json', doc)
        plan = dict(version=1, targets=[target], snapshot=snapshot, revision=self.commit)
        atomic_json(self.target/'camera-parents.json', plan)
        catalog = dict(program='test', original=file_hash(self.program), revision=self.commit,
                       graph=dict(edges={'a.h': []}), tables={'Child': dict(header='a.h'), 'Parent': {}})
        atomic_json(self.root/'state/types/catalog'/digest(catalog)/'index.json', catalog)
        modules = Path(type_batch.__file__).parent
        files = [*modules.glob('type*.py'), modules/'source.py', modules/'comparison.py', modules/'assessment.py']
        corpus = {'1:7': dict(symbol='1:7', size=9, address=4096)}
        kit = self.root/'toolchains'/self.kit
        before = dict(manifest=doc, identity=self.identity, compiler='g++-3.3', compiler_sha256='3'*64,
                      lock_sha256=file_hash(kit/'lock'), expect_sha256=file_hash(kit/'expect.toml'),
                      judge_sha256=build.judge_hash(), calibration_sha256=file_hash(calibration.__file__),
                      build_sha256=file_hash(build.__file__), corpus=dict(probes=corpus))
        baseline = digest(before)
        inputs = dict(plan=plan, catalog=digest(catalog), baseline=baseline,
                      code={p.name: file_hash(p) for p in files})
        root = self.root/'state/types/batches'/digest(inputs)
        source = dict(private_note='secret never included')
        case = root/digest(source)
        folder = case/'order-inline'
        atomic_json(case/'source.json', source)
        key = digest([root.name, source, {}, {}])
        atomic_json(folder/'proposal.json', dict(edits={}, changes={}, proposal=key))
        score = dict(symbols=1, exact=1, eligible=1, exact_bytes=9, code_bytes=9)
        result = dict(scores=dict(probes=score), checks={'1:7': dict(state='exact')},
                      builds={n: dict(sha256='f'*64, dependencies={}) for n in units})
        for dest in (root/'before', folder/'after'):
            atomic_json(dest/'measurement.json', dict(inputs=before, result=result,
                                                      fingerprint=digest([baseline, result])))
        checks = dict(thunks=1, open_thunks=['t'], methods=['a', 'b', 'c'], open_methods=['b','c'],
                      fields={'4': dict(corroborated=True), '8': dict(corroborated=False)})
        atomic_json(folder/'comparison.json', dict(type_checks=checks))
        child, parent = {}, {}
        for name, member, location in [('Child', child, case/'layout'), ('Parent', parent, folder/'bases/T')]:
            atomic_bytes(location/'probe.o', b'object')
            probe = dict(owner=name, status='diagnostic', size=32, fingerprint=baseline,
                         object_sha256=file_hash(location/'probe.o'))
            atomic_json(location/'probe.json', probe)
            failures = ['open_thunks'] if member is child else []
            ledger = dict(owner=name, scope='isolated', program='test', plan=dict(table='T'), proposal=key,
                          baseline=baseline, judge=build.judge_hash(), properties=dict(table_supported=True),
                          header=dict(failures=failures), objects={
                              n: dict(sha256='f'*64, dependencies=digest({})) for n in units})
            relative = 'state/types/ledger/'+digest(ledger)+'.json'
            atomic_json(self.root/relative, ledger)
            member.update(layout=dict(probe=probe), ledger=relative, ledger_sha256=digest(ledger),
                          table_supported=True, failures=failures)
        parent.update(owner='Parent', unit='1:2', supported_shared=['b'],
                      links=[dict(symbol='t', thunk_supported=True)])
        family = dict(bases=[parent], **type_family.tally(checks, [parent], True))
        child.update(status='measured', units=2, proposal=key, family=family, after=score)
        type_batch.save(folder, child)
        row = dict(child, owner='Child', variant=folder.name, path=folder.relative_to(self.root).as_posix())
        report = root/'report.json'
        summary = dict(report=report.relative_to(self.root).as_posix(), measured=1, pending=0, blocked=0,
                       scope='isolated', families=[dict(owner='Child', variant=folder.name, methods=3,
                                                        supported_methods=2, thunks=1, supported_thunks=1)])
        atomic_json(report, dict(inputs=inputs, trials=[row], summary=summary))
        return report, self.root/parent['ledger']

    def test_family_includes_verified_ancestors_once_and_keeps_scope(self):
        report, parent = self.batch()
        data = self.read(report)
        self.assertNotIn('secret', json.dumps(data))
        study = data['study']
        self.assertEqual((study['supported_thunks'], study['supported_methods']), (1, 2))
        self.assertEqual((study['type_gates_passed'], study['tables']), (1, 2))
        self.assertEqual((study['supported_fields'], study['fields']), (1, 2))
        self.assertEqual(study['catalog'], dict(headers=1, named_tables=2, unique_pairs=1))
        parent.write_bytes(b'changed')
        with self.assertRaisesRegex(ValueError, 'unverified'):
            self.read(report)

    def test_changed_summary_or_trial_is_not_accepted(self):
        report, _ = self.batch()
        doc = json.loads(report.read_bytes())
        doc['summary']['families'][0]['supported_methods'] = 3
        atomic_json(report, doc)
        with self.assertRaises(ValueError):
            self.read(report)
        doc['summary']['families'][0]['supported_methods'] = 2
        doc['trials'][0]['units'] = 9
        atomic_json(report, doc)
        with self.assertRaises(ValueError):
            self.read(report)
