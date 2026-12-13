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
    d = p.section('.data', bytes(4)+u32(pointer), address=0x4000, flags=3)
    a = p.section('.dtors', u32(-1)+u32(0), address=0x3000, flags=3)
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
    data = c.section('.data', bytes(4)+u32(addend), flags=3)
    dtors = c.section('.dtors', u32(-1), flags=3)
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
        kit.return_value = dict(identity={'image': 'other'}, comment='stamp')
        with self.assertRaisesRegex(ValueError, 'compiler identity'):
            startup._objects(None, saved, None, 'original')
        rows['33:4677']['identity']['image'] = 'other'
        saved['fingerprint'] = startup.digest([startup.digest(inputs), result])
        with self.assertRaisesRegex(ValueError, 'build identity'):
            startup._objects(None, saved, None, 'original')

    def test_one_past_is_diagnostic_only(self):
        program, crt, stream, unit = fixture()
        row = startup._runtime(program, crt)
        self.assertEqual(row['dtors']['state'], 'exact')
        self.assertEqual(row['data']['state'], 'unverified')
        self.assertEqual(row['handle']['state'], 'unverified')
        self.assertTrue(row['pointer']['one_past'])
        with patch.dict(startup.UNITS, {unit: 'MemStream.cpp'}):
            residual = startup._stream(program, stream, unit)
        self.assertEqual(residual['state'], 'different')
        self.assertEqual(residual['residual']['offset'], 45)

    def test_wrong_pointer_addend_or_visibility(self):
        for change in (dict(pointer=0x3000), dict(addend=0), dict(visibility=0)):
            program, crt, _, _ = fixture(**change)
            with self.subTest(change=change), self.assertRaises(ValueError):
                startup._runtime(program, crt)

    def test_another_target_or_different_plain_byte(self):
        for change in (dict(target=0x4004), dict(different=True)):
            program, _, stream, unit = fixture(**change)
            with patch.dict(startup.UNITS, {unit: 'MemStream.cpp'}), self.assertRaises(ValueError):
                startup._stream(program, stream, unit)
