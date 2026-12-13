from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
import stream_startup as startup


def file_record(out, name='crtstuff.c'):
    return out.symbol(name, kind=4, binding=0, section=0xfff1)


def fixture(*, pointer=0x3004, addend=4, visibility=2, target=0x4000, different=False):
    p, c, s = Writer(2), Writer(1), Writer(1)
    text = bytes(45)+u32(target)+bytes(17)
    t = p.section('.text', text, address=0x1000, flags=6)
    d = p.section('.data', bytes(4)+u32(pointer), address=0x4000, flags=3, align=4)
    a = p.section('.dtors', u32(-1)+u32(0), address=0x3000, flags=3, align=4)
    file_record(p)
    p.symbol('__DTOR_LIST__', 0x3000, kind=1, binding=0, section=a)
    p.symbol('p.0', 0x4004, kind=1, binding=0, section=d)
    file_record(p)
    p.symbol('__DTOR_END__', 0x3004, kind=1, binding=0, section=a)
    index = file_record(p, 'MemStream.cpp')
    p.symbol(startup.INIT, 0x1000, len(text), binding=0, section=t)
    file_record(p, 'last.cpp')
    p.symbol(startup.HANDLE, 0x4000, kind=1, binding=0, visibility=2, section=d)
    file_record(c)
    data = c.section('.data', bytes(4)+u32(addend), flags=3, align=4)
    dtors = c.section('.dtors', u32(-1), flags=3, align=4)
    symbol = c.symbol('', kind=3, binding=0, section=dtors)
    c.symbol('__DTOR_LIST__', kind=1, binding=0, section=dtors)
    c.symbol('p.0', 4, kind=1, binding=0, section=data)
    c.symbol(startup.HANDLE, kind=1, visibility=visibility, section=data)
    c.relocation(data, [(4, symbol, 1)])
    file_record(s, 'MemStream.cpp')
    code = s.section('.text', bytes([different])+bytes(len(text)-1), flags=6)
    s.symbol(startup.INIT, size=len(text), binding=0, section=code)
    ref = s.symbol(startup.HANDLE, kind=0, section=0)
    s.relocation(code, [(45, ref, 1)])
    return ELF(p.build()), ELF(c.build()), ELF(s.build()), '33:'+str(index)


class StreamStartup(unittest.TestCase):
    def test_measurement_and_kit_drift(self):
        units = dict(startup.UNITS)
        units.update({'33:'+str(i): str(i)+'.cpp' for i in range(7)})
        doc = dict(kit=startup.KIT, program=startup.retail.LINUX, program_sha256='original',
                   units=units, pins={p: 'source' for p in units.values()}, options=[], macros=[], includes=[])
        spec = dict(kit=startup.KIT, compiler='driver', options=[], includes=[])
        inputs = dict(manifest=doc, identity={'image': 'kit'}, compiler='driver', judge_sha256='judge')
        rows = {u: dict(identity=dict(inputs['identity'], options=spec), source='/checkout/'+p,
                        dependencies={'/checkout/'+p: {'sha256': 'source'}}) for u, p in units.items()}
        result = dict(builds=rows, spec=spec, status='measured')
        saved = dict(inputs=inputs, result=result, fingerprint=startup.digest([startup.digest(inputs), result]))
        self.enterContext(patch.object(startup.build, 'judge_hash', return_value='judge'))
        self.enterContext(patch.object(startup.calibration, 'records_for', return_value=units))
        self.enterContext(patch.object(startup.type_check, '_objects', return_value=units))
        self.enterContext(patch.object(startup.calibration, 'stamped', return_value=True))
        kit = self.enterContext(patch.object(startup.calibration, 'toolchain',
                                             return_value=dict(identity=inputs['identity'], comment='stamp')))
        inputs['comment'] = 'stamp'
        with self.assertRaisesRegex(ValueError, 'measurement'):
            startup._objects(None, saved, None, 'original')
        saved['fingerprint'] = startup.digest([startup.digest(inputs), result])
        self.assertEqual(startup._objects(None, saved, None, 'original'), units)
        with patch.object(startup.build, 'judge_hash', return_value='new'), self.assertRaisesRegex(
                ValueError, 'measurement'):
            startup._objects(None, saved, None, 'original')
        kit.return_value = dict(identity={'image': 'other'}, comment='stamp')
        with self.assertRaisesRegex(ValueError, 'compiler identity'):
            startup._objects(None, saved, None, 'original')
        rows['33:4677']['identity']['image'] = 'other'
        saved['fingerprint'] = startup.digest([startup.digest(inputs), result])
        with self.assertRaisesRegex(ValueError, 'build identity'):
            startup._objects(None, saved, None, 'original')

    def test_runtime_evidence_is_separate_from_the_unaided_control(self):
        program, crt, stream, unit = fixture()
        row = startup._runtime(program, crt)
        self.assertEqual(row['dtors']['state'], 'exact')
        self.assertEqual(row['data']['state'], 'exact')
        self.assertEqual(row['handle']['state'], 'exact')
        self.assertEqual(row['unit_state'], 'incomplete')
        self.assertEqual(row['pointer_label']['state'], 'unverified')
        self.assertTrue(row['pointer']['one_past'])
        with patch.dict(startup.UNITS, {unit: 'MemStream.cpp'}):
            result = startup._stream(program, stream, unit, (row['unit']['index'], crt))
        self.assertEqual(result['state'], 'exact')
        self.assertEqual(result['resolved']['state'], 'equal')
        self.assertEqual(result['runtime']['data'], row['data'])
        self.assertEqual(result['unaided']['state'], 'different')
        self.assertEqual(result['unaided']['residual']['offset'], 45)

    def test_wrong_pointer_addend_or_visibility(self):
        for change in (dict(pointer=0x3000), dict(addend=0), dict(visibility=0)):
            program, crt, _, _ = fixture(**change)
            with self.subTest(change=change), self.assertRaises(ValueError):
                startup._runtime(program, crt)

    def test_kit_piece_and_content_pin(self):
        study = startup.stream_units
        program, crt, _, _ = fixture()
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        config = SimpleNamespace(root=root)
        kit = root/'toolchains'/startup.KIT
        kit.mkdir(parents=True)
        (kit/'expect.toml').write_text('[[original]]\nname="bf2-linux-ia32"\npieces=["kit/crtbegin.o"]\n')

        def copy(host, name, command, *, work):
            self.assertEqual((host, name), (config, startup.KIT))
            self.assertEqual(command, ['busybox', 'cp', '/kit/crtbegin.o', '/work/unit.o'])
            (Path(work)/'unit.o').write_bytes(crt.data)
            return SimpleNamespace(returncode=0)

        self.enterContext(patch.object(study.remote, 'enabled', return_value=True))
        self.enterContext(patch.object(study.remote, 'run', side_effect=copy))
        with self.assertRaisesRegex(ValueError, 'digest'):
            study.runtime_object(config, program)
        with patch.object(study, 'CRT_SHA', sha256(crt.data).hexdigest()):
            index, runtime = study.runtime_object(config, program)
        self.assertEqual((index, runtime.data), (1, crt.data))
        self.assertEqual(list((root/'cache/work').iterdir()), [])

    def test_pair_requires_actual_provider_and_both_exact_contributions(self):
        study = startup.stream_units
        image, crt, obj, unit = fixture()
        index = int(unit.split(':')[1])
        with self.assertRaisesRegex(ValueError, 'runtime evidence'):
            study._paired(image, obj, index, (4, crt), None)
        runtime = 1, crt
        facts, assisted, negative, plain = study._paired(image, obj, index, runtime, None)
        self.assertEqual(study.startup(plain)['state'], 'different')
        self.assertEqual(study.startup(assisted)['state'], 'exact')
        self.assertNotEqual(facts['functions'], negative['functions'])
        for span in ('data', 'dtors'):
            changed = dict(assisted['runtime'])
            changed[span] = dict(changed[span], state='unverified')
            with self.assertRaisesRegex(ValueError, 'runtime evidence'):
                study.runtime_proof(image, runtime, dict(runtime=changed))

    def test_replay_binds_both_reports_runtime_and_judge(self):
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        saved = dict(inputs=dict(judge_sha256='judge'), result=dict(measured=True))
        report = dict(scope='isolated', status='measured', failures=[], judge_sha256='judge',
                      measurements=['prior', startup.digest(saved['result'])], runtime={'unit': 1})
        (folder/'report.json').write_text(startup.dumps(report))
        (folder/'runtime').mkdir()
        crt = folder/'runtime/crtbegin.o'
        crt.write_bytes(b'fixture')
        self.enterContext(patch.object(startup.stream_units, 'CRT_SHA', startup.file_hash(crt)))
        judge = self.enterContext(patch.object(startup.build, 'judge_hash', return_value='judge'))
        (folder/'unaided').mkdir()
        streams = {}
        for unit, filename in startup.UNITS.items():
            name = filename+'.json'
            (folder/name).write_text(unit)
            (folder/'unaided'/name).write_text('control '+unit)
            streams[unit] = dict(runtime=report['runtime'], report_sha256=startup.file_hash(folder/name),
                                 unaided=dict(report_sha256=startup.file_hash(folder/'unaided'/name)))
        startup._check_replay(folder, saved, streams)
        for path in (crt, folder/name, folder/'unaided'/name):
            original = path.read_bytes()
            path.write_bytes(original+b'changed')
            with self.subTest(path=path), self.assertRaises(ValueError):
                startup._check_replay(folder, saved, streams)
            path.write_bytes(original)
        judge.return_value = 'changed'
        with self.assertRaisesRegex(ValueError, 'stale'):
            startup._check_replay(folder, saved, streams)

    def test_another_target_or_different_plain_byte(self):
        for change in (dict(target=0x4004), dict(different=True)):
            program, crt, stream, unit = fixture(**change)
            with patch.dict(startup.UNITS, {unit: 'MemStream.cpp'}), self.assertRaises(ValueError):
                startup._stream(program, stream, unit, (1, crt))
