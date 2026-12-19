from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import assessment, auto_published, build, comparison, ownership_profile, stream_units
from recon.util import atomic_json, digest, file_hash


class PublishedTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        root = self.root = Path(folder.name).resolve()
        self.config = SimpleNamespace(root=root, original=lambda _: root/'original')
        (root/'original').write_bytes(b'program')
        (root/'src').mkdir()
        (root/'src/t.h').write_text('struct T {};')
        spec = dict(kit='test', compiler='c++', options=[], includes=['src'])
        self.profile = dict(program='bf2-linux-ia32', program_sha256=file_hash(root/'original'),
                            judge_sha256=build.judge_hash(), identity=dict(compiler_sha256='a'*64), spec=spec)
        self.mapping = 'targets/bf2-linux-ia32/build.json'
        desc = self.desc = dict(version=1, option_sets=dict(game=spec), defaults={}, units={})
        rows, objects = [], {}
        for key, name, sid in [('33:1', 'A.cpp', '33:10'), ('33:2', 'B.cpp', '33:11')]:
            path, marker = 'src/'+name, 'slot_'+sid.replace(':', '_')
            (root/path).write_text('int value() /* recon:'+marker+' */ { return 1; } /* end:'+marker+' */')
            desc['units'][key] = dict(name=name, source=path, option_set='game', kind='source', bodies={sid: marker})
            facts = ['unit '+key+' '+self.profile['program_sha256'], 'binding '+sid, 'checks function '+sid]
            if key == '33:1':
                facts.append('unit complete')
            objects[key] = digest(name)
            after = dict(state='exact', unit_state='complete' if key == '33:1' else 'incomplete',
                         source_sha256=file_hash(root/path), object_sha256=objects[key],
                         dependencies=build.dependency_hashes(root, ['/checkout/'+path, '/checkout/src/t.h']),
                         facts=facts, facts_sha256=digest(facts))
            rows.append(dict(unit=key, symbol=sid, source=path, program=self.profile['program'],
                             program_sha256=self.profile['program_sha256'], judge=self.profile['judge_sha256'],
                             profile='b'*64, experiment='1', options=spec, toolchain=self.profile['identity'],
                             compiler_sha256='a'*64, assessment=file_hash(assessment.__file__),
                             comparison=file_hash(comparison.__file__), after=after))
        rows[1]['joint_discard'] = dict(unit=[33, 2], owner=[33, 1], object_sha256=objects['33:2'],
                                        owner_sha256=objects['33:1'])
        atomic_json(root/self.mapping, desc)
        for row in rows:
            row['description'] = digest(desc)
        before = comparison.source_inputs(root)
        outputs = {self.mapping: digest(desc), 'src/B.cpp': before.pop('src/B.cpp')}
        self.proof = dict(version=2, applied=True, before=before, outputs=outputs, units=rows,
                          order=['33:2'], owners={'33:2': {}}, selection=ownership_profile.PATH,
                          joint=dict(complete=2, functions=2, objects=objects))
        self.expected = {'33:10': '33:1', '33:11': '33:2'}

    def store(self, proof):
        path = self.root/'results/headers'/('owners-'+digest(dict(proof, applied=False))+'.json')
        atomic_json(path, proof)
        self.addCleanup(path.unlink, missing_ok=True)
        return path

    def lookup(self, **updates):
        with patch.object(build, 'build', side_effect=AssertionError):
            return auto_published.covered(self.config, self.profile | updates)

    def test_current_whole_tree_only(self):
        self.assertEqual(self.lookup(), {})
        path = self.store(self.proof)
        self.assertEqual(self.lookup(), self.expected)
        self.assertEqual(self.lookup(judge_sha256='wrong'), {})
        self.assertEqual(self.lookup(spec={}), {})
        for name in ('original', 'src/t.h', 'src/A.cpp', self.mapping):
            file = self.root/name
            old = file.read_bytes()
            file.write_bytes(old+b' ')
            self.assertEqual(self.lookup(), {}, name)
            file.write_bytes(old)
        shadow = self.root/'src/extra.h'
        shadow.write_text('')
        self.assertEqual(self.lookup(), {})
        shadow.unlink()
        self.assertEqual(self.lookup(), self.expected)
        atomic_json(path, dict(self.proof, applied=False))
        self.assertEqual(self.lookup(), {})
        atomic_json(path, dict(self.proof, limit=3))
        self.assertEqual(self.lookup(), {})

    def test_private_replay_is_scoped_to_one_current_installation(self):
        old = deepcopy(self.proof)
        for row in old['units']:
            row['judge'] = '8'*64
        path = self.store(old)
        self.assertEqual(self.lookup(), {})
        archive = path.read_bytes()
        atomic_json(self.root/'state/auto/plan.json', dict(profile=self.profile))
        study = dict(status='validated', winner='1')
        auto_published.refresh(self.config, study)
        self.assertFalse(hasattr(self.config, 'production_hints'))
        self.config.production_objects = object()
        auto_published.refresh(self.config, dict(status='measured'))
        self.assertFalse(hasattr(self.config, 'production_hints'))

        # Use the same synthetic production facts as the ordinary lookup.
        live = old['before'] | old['outputs']
        key = digest([live, old, self.profile['judge_sha256']])
        self.config.production_hints = key, self.proof['units'], self.proof['joint']
        auto_published.refresh(self.config, study)
        self.assertEqual(self.lookup(), self.expected)
        self.assertEqual(self.lookup(spec={}), {})
        self.assertEqual(path.read_bytes(), archive)
        self.proof['units'][0]['after']['facts'].pop()
        self.assertEqual(self.lookup(), {})
        self.proof['units'][0]['after']['facts'].append('unit complete')
        self.assertEqual(self.lookup(), self.expected)
        path.unlink()
        self.store(dict(old, limit=3))
        self.assertEqual(self.lookup(), {})

    def test_refresh_requires_unique_current_snapshot_and_consistent_old_judge(self):
        self.config.production_objects = object()
        atomic_json(self.root/'state/auto/plan.json', dict(profile=self.profile))
        study = dict(status='validated', winner='1')
        path = self.store(self.proof)
        auto_published.refresh(self.config, study)
        self.assertFalse(hasattr(self.config, 'production_hints'))
        self.proof['units'][0]['judge'] = '8'*64
        self.store(self.proof)
        auto_published.refresh(self.config, study)
        self.assertFalse(hasattr(self.config, 'production_hints'))
        path.unlink()
        with self.assertRaisesRegex(ValueError, 'inconsistent production evidence'):
            auto_published.refresh(self.config, study)
        self.assertEqual(self.lookup(), {})

    def test_function_replacement_must_reproduce_the_joint_object(self):
        from recon.loop import session_key
        self.store(self.proof)
        row = self.proof['units'][0]
        sid = row['symbol']
        source = self.root/row['source']
        old = row['after']
        source.write_text(source.read_text().replace('return 1;', 'return 1 + 0;'))
        self.assertEqual(self.lookup(), {})
        new = dict(old, source_sha256=file_hash(source),
                   dependencies=build.dependency_hashes(self.root, old['dependencies']))
        del new['facts_sha256']
        record = dict(identity={k: v for k, v in row.items() if k != 'after'},
                      profile=dict(status='validated', fingerprint=row['profile'], spec=row['options'],
                                   identity=row['toolchain']), candidate=sha256(b'{ return 1 + 0; }').hexdigest(),
                      before=old['source_sha256'], baseline=old['facts_sha256'], after=new)
        key = session_key(row['program_sha256'], sid, False)
        path = self.root/'results/functions'/(key+'.json')
        atomic_json(path, record)
        self.assertEqual(self.lookup(), self.expected)
        for k in ('candidate', 'before', 'baseline'):
            atomic_json(path, record | {k: 'stale'})
            self.assertEqual(self.lookup(), {}, k)
        for k in ('source_sha256', 'object_sha256', 'dependencies', 'facts', 'state', 'unit_state'):
            atomic_json(path, dict(record, after=new | {k: 'changed'}))
            self.assertEqual(self.lookup(), {}, k)
        atomic_json(path, record)
        (self.root/'src/t.h').write_text('struct T { int i; };')
        self.assertEqual(self.lookup(), {})

    def test_resealed_but_inconsistent_proof(self):
        for key in ('binding', 'function', 'owner', 'discard', 'judge', 'object', 'description', 'deps', 'facts'):
            with self.subTest(key=key):
                proof = deepcopy(self.proof)
                row = proof['units'][1]
                after = row['after']
                if key in ('binding', 'function'):
                    after['facts'].remove(('binding' if key == 'binding' else 'checks function')+' 33:11')
                    after['facts_sha256'] = digest(after['facts'])
                elif key == 'owner':
                    row['joint_discard']['owner_sha256'] = '0'*64
                elif key == 'discard':
                    del row['joint_discard']
                elif key == 'object':
                    proof['joint']['objects']['33:2'] = '0'*64
                elif key == 'deps':
                    after['dependencies']['/checkout/src/t.h']['sha256'] = 'wrong'
                elif key == 'facts':
                    after['facts_sha256'] = 'wrong'
                else:
                    row[key] = 'wrong'
                path = self.store(proof)
                self.assertEqual(self.lookup(), {})
                path.unlink()

    def reseal(self):
        atomic_json(self.root/self.mapping, self.desc)
        self.proof['outputs'][self.mapping] = digest(self.desc)
        for row in self.proof['units']:
            row['description'] = digest(self.desc)
        return self.store(self.proof)

    def test_changed_slot_even_when_description_is_resealed(self):
        self.desc['units']['33:2']['bodies']['33:11'] = 'slot_33_10'
        self.reseal()
        self.assertEqual(self.lookup(), {})

    def partial(self, pending=True):
        entry = self.desc['units']['33:2']
        row = self.proof['units'][1]
        del row['joint_discard']
        entry['partial'] = {'33:12': 'different', '33:13': 'unverified'} if pending else {}
        row.update(partial=entry['partial'].copy(), exact_symbols=['33:11'])
        self.proof['joint']['complete'] = 1
        path = self.root/row['source']
        text = '/* RECON: partial 33:2 */ '+path.read_text()+'\n'
        for sid, status in entry['partial'].items():
            marker = entry['bodies'][sid] = 'slot_'+sid.replace(':', '_')
            text += ('int value'+sid.split(':')[1]+'() /* RECON: '+status+' '+sid+' */ /* recon:'+marker
                     +' */ { return 0; } /* end:'+marker+' */\n')
        path.write_text(text)
        after = row['after']
        if pending:
            after['facts'].append('binding 33:12')
            after['facts_sha256'] = digest(after['facts'])
        self.proof['outputs'][row['source']] = after['source_sha256'] = file_hash(path)
        after['dependencies'] = build.dependency_hashes(self.root, after['dependencies'])

    def test_partial_credits_existing_exact_slots_only(self):
        self.partial()
        self.reseal()
        self.assertEqual(self.lookup(), self.expected)

    def test_partial_can_have_only_unit_work_remaining(self):
        self.partial(pending=False)
        self.reseal()
        self.assertEqual(self.lookup(), self.expected)

    def test_partial_rejects_resealed_mismatches(self):
        self.partial()
        desc, proof = self.desc, self.proof
        for case in ('partial', 'slot', 'exact', 'duplicate', 'representative', 'discard', 'complete',
                     'unit', 'empty', 'binding', 'promoted', 'changed', 'absent', 'runtime'):
            with self.subTest(case=case):
                self.desc, self.proof = deepcopy(desc), deepcopy(proof)
                row = self.proof['units'][1]
                entry = self.desc['units']['33:2']
                if case == 'partial':
                    row['partial']['33:12'] = 'unverified'
                elif case == 'slot':
                    entry['bodies']['33:14'] = 'slot_33_14'
                elif case == 'exact':
                    row['exact_symbols'].append('33:12')
                elif case == 'duplicate':
                    row['exact_symbols'].append('33:11')
                elif case == 'representative':
                    row['symbol'] = '33:12'
                elif case == 'discard':
                    row['joint_discard'] = {}
                elif case == 'complete':
                    self.proof['joint']['complete'] += 1
                elif case == 'unit':
                    row['after']['unit_state'] = 'complete'
                elif case == 'empty':
                    row['exact_symbols'] = []
                elif case == 'binding':
                    row['after']['facts'].remove('binding 33:11')
                elif case == 'promoted':
                    row['after']['facts'].append('checks function 33:12')
                elif case == 'changed':
                    row['partial']['33:12'] = entry['partial']['33:12'] = 'unverified'
                elif case == 'absent':
                    del entry['partial']
                elif case == 'runtime':
                    entry['runtime'] = '33:34'
                row['after']['facts_sha256'] = digest(row['after']['facts'])
                path = self.reseal()
                self.assertEqual(self.lookup(), {})
                path.unlink()

    def check_runtime(self):
        self.desc['units']['33:34'] = dict(kind='library', name='crtstuff.c', source='', option_set='game')
        self.desc['units']['33:2']['runtime'] = '33:34'
        self.proof['joint']['objects']['33:34'] = stream_units.CRT_SHA
        row = self.proof['units'][1]
        row['runtime'] = dict(unit='33:34', object_sha256=stream_units.CRT_SHA)
        row['runtime_proof'] = dict(unit=dict(table=33, index=34), object_sha256=stream_units.CRT_SHA,
                                    data=dict(state='exact'), dtors=dict(state='exact'))
        path = self.reseal()
        self.assertEqual(self.lookup(), self.expected)
        path.unlink()
        self.proof['joint']['objects']['33:34'] = 'f'*64
        self.reseal()
        self.assertEqual(self.lookup(), {})

    def test_runtime_must_be_bound_to_the_same_joint_objects(self):
        self.check_runtime()

    def test_partial_runtime_requires_the_same_verified_provider(self):
        self.partial()
        self.check_runtime()
