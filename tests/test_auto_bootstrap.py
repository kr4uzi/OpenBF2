"""Fresh builds and interruption recovery using an invented startup object."""
from hashlib import sha256
from types import SimpleNamespace
from unittest.mock import patch

from recon import (auto, auto_bootstrap as boot, auto_plan, auto_slots, build, comparison, headers,
                   journal, profiles, stream_stage as stage, stream_tree, stream_units)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash
from support import RootCase
from test_stream_startup import fixture


class BootstrapFixture(RootCase):
    def setUp(self):
        super().setUp()
        image, crt, self.obj, _ = fixture()
        self.config = SimpleNamespace(root=self.root, extended_queue=True,
            path=lambda n: self.root/n, original=lambda _: self.root/'image')
        atomic_bytes(self.root/'image', image.data)
        atomic_json(self.root/'profile.json', {})
        owner = '5:6'
        self.files = {'MemStream.cpp': '#include "X.h"\nstatic int f() { return 1; }\n',
                      'X.h': 'extern int x;\n'}
        pins = {n: sha256(text.encode()).hexdigest() for n, text in self.files.items()}
        for name, text in self.files.items():
            atomic_bytes(self.root/stage.ROOT/name, text.encode())
        self.enterContext(patch.object(stream_tree, 'candidate', side_effect=lambda files: files))
        self.enterContext(patch.object(stream_tree, 'PINS', pins))
        self.enterContext(patch.object(stage, 'FILES', {owner: 'MemStream.cpp'}))
        self.enterContext(patch.object(stage, 'DEPENDENCIES', {owner: set(pins)}))
        self.enterContext(patch.object(stage, 'RUNTIME', '5:1'))
        self.enterContext(patch.object(comparison, '_RUNTIME_UNIT', '5:1'))
        self.enterContext(patch.object(stream_units, 'TARGETS', (owner,)))
        self.enterContext(patch.object(stream_units, 'CRT_SHA', sha256(crt.data).hexdigest()))
        self.enterContext(patch.object(stream_units, 'runtime_input', return_value='/kit/crtbegin.o'))
        self.enterContext(patch.object(stream_units, 'runtime_object', return_value=(1, crt)))
        spec = dict(compiler='fixture', kit=stream_units.KIT, options=[], includes=['src'])
        self.profile = dict(status='validated', program=auto_plan.PROGRAM, program_sha256=file_hash(self.root/'image'),
                            spec=spec, kit=stream_units.KIT, identity=dict(kit=stream_units.KIT), language='c++',
                            judge_sha256=build.judge_hash(), fingerprint='profile', unit_name='MemStream.cpp',
                            pins={stage.ROOT+k: v for k, v in pins.items()})
        self.select = self.enterContext(patch.object(profiles, 'select', return_value=self.profile))
        self.enterContext(patch.object(build, 'kit_identity', return_value=self.profile['identity']))
        self.compiles = 0

        def compiler(config, kit, command, work):
            if command[0] == 'sh':
                atomic_bytes(work/'unit.o', crt.data)
            else:
                self.assertNotEqual(config.root, self.root)
                (work/'unit.d').write_text('obj: /checkout/src/MemStream.cpp /checkout/src/X.h')
                if '-c' in command:
                    self.compiles += 1
                    atomic_bytes(work/'unit.o', self.obj.data)
            return SimpleNamespace(returncode=0, stdout='')

        self.enterContext(patch.object(build, 'compile_step', side_effect=compiler))
        queue = auto_plan.folder(self.config)
        tree = queue/'current'
        text, slots, _ = auto_slots.map_slots(self.files['MemStream.cpp'], {'5:7': 'f()'})
        atomic_bytes(tree/'src/MemStream.cpp', text.encode())
        atomic_bytes(tree/'src/X.h', self.files['X.h'].encode())
        desc = stage.description(self.config, spec)
        desc['units'][owner]['bodies'] = slots
        self.mapping = 'targets/'+auto_plan.PROGRAM+'/build.json'
        atomic_json(tree/self.mapping, desc)
        item = dict(unit=owner, symbol='5:7', prototype='f()', address=0x1000, size=66)
        plan = dict(description=desc, units={owner: 'src/MemStream.cpp'}, pilot=[item], remainder=[],
                    profile=dict(self.profile, status='candidate'))
        rows = auto_plan.measure(self.config, plan, image, tree, [item], assisted=True)
        self.assertEqual(rows['5:7']['unit_state'], 'complete')
        snapshot = dict(plan=digest(plan), results=rows)
        atomic_json(queue/'plan.json', plan)
        atomic_json(queue/'baseline.json', snapshot)
        atomic_json(queue/'checks'/(digest(snapshot)+'.json'), snapshot)
        atomic_json(queue/'run.json', dict(baseline=digest(snapshot), snapshot=digest(snapshot),
                                           files=comparison.source_inputs(tree)))


class Bootstrap(BootstrapFixture):
    def check(self, publish=True):
        with journal.run_lock(self.root):
            return boot.run(self.config, profile='profile.json', experiment='1', publish=publish)

    def test_fresh_rebuild_and_receipt(self):
        self.assertEqual(self.check(False)['status'], 'proposed')
        self.select.assert_not_called()
        self.assertFalse((self.root/'src').exists())
        result = self.check()
        self.assertEqual(result['status'], 'published', result)
        self.assertEqual(self.compiles, 2)
        self.assertTrue((self.root/self.mapping).is_file())
        (_, row), = headers.accepted_units(self.root)
        self.assertIn('unit complete', row['after']['facts'])
        self.assertEqual(row['runtime_proof']['object_sha256'], stream_units.CRT_SHA)
        self.assertEqual(self.check()['status'], 'current')

    def test_refuse_without_validated_profile_and_on_fresh_object_drift(self):
        self.profile['status'] = 'candidate'
        self.assertIn('validated', self.check()['reason'])
        self.profile['status'] = 'validated'
        self.obj = fixture(different=True)[2]
        self.assertIn('object', self.check()['reason'])
        self.assertFalse((self.root/'src').exists())
        self.assertFalse((self.root/boot.RECEIPT).exists())

    def test_resume_pending_on_each_side_of_mapping(self):
        original = journal.generated

        def interrupted(root, name, data):
            if name == self.mapping:
                raise SystemExit
            original(root, name, data)

        with patch.object(journal, 'generated', side_effect=interrupted), self.assertRaises(SystemExit):
            self.check()
        with self.assertRaisesRegex(ReconError, 'pending'):
            headers.refuse_pending_header(self.root)
        self.assertFalse((self.root/self.mapping).exists())
        with patch.object(journal, 'generated_json', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.check()
        self.assertTrue((self.root/self.mapping).exists())
        self.assertEqual(self.check()['status'], 'published')
        headers.refuse_pending_header(self.root)

    def test_existing_files_or_mappings_are_never_overwritten(self):
        for name in ('src/existing.h', self.mapping, 'targets/other/build.json'):
            with self.subTest(name=name):
                path = self.root/name
                atomic_bytes(path, b'foreign')
                self.assertIn('existing production', self.check()['reason'])
                self.assertEqual(path.read_bytes(), b'foreign')
                path.unlink()
        self.select.assert_not_called()

    def test_recovery_refuses_modified_pending_source(self):
        original = journal.generated

        def interrupted(root, name, data):
            if name == self.mapping:
                raise SystemExit
            original(root, name, data)

        with patch.object(journal, 'generated', side_effect=interrupted), self.assertRaises(SystemExit):
            self.check()
        source = self.root/'src/MemStream.cpp'
        source.write_bytes(b'foreign')
        self.assertEqual(self.check()['status'], 'blocked')
        self.assertEqual(source.read_bytes(), b'foreign')
        self.assertFalse(auto.read(self.root/boot.RECEIPT)['applied'])
        self.assertFalse((self.root/self.mapping).exists())

    def test_pending_header_blocks_initialization(self):
        path = auto_plan.folder(self.config)/'run.json'
        atomic_json(path, dict(auto.read(path), pending_type={'header': 'src/X.h'}))
        self.assertIn('checkpoint', self.check()['reason'])
        self.select.assert_not_called()
