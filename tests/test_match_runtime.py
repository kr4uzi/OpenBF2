"""The consumer cannot establish a linker-local runtime reference by name."""
import contextlib
from hashlib import sha256
import io
import json
from pathlib import Path
import tempfile
import unittest

from match import ELF, Unusable
from match.__main__ import main
from match.all import measure
from match.ownership import check_boundaries
from match.runtime import select_runtime
from match.unit import compare_unit
from match_fixtures import Writer, u32


def fixture(*, target=0x4000, addend=0, pointer=0x3004, hidden=2, binding=1, dynamic=None,
            duplicate=False, local=True, marker=0, definition=0, kind=1, ref_kind=0):
    p, c, o = Writer(2), Writer(1), Writer(1)
    def record(writer, name):
        return writer.symbol(name, kind=4, section=0xfff1, binding=0)
    t = p.section('.text', u32(target), address=0x1000, flags=6)
    d = p.section('.data', u32(marker)+u32(pointer), address=0x4000, flags=3, align=4)
    a = p.section('.dtors', u32(-1)+u32(0), address=0x3000, flags=3, align=4)
    provider = record(p, 'crtstuff.c')
    p.symbol('__DTOR_LIST__', 0x3000, kind=1, binding=0, section=a)
    if local:
        p.symbol('p.0', 0x4004, kind=1, binding=0, section=d)
    end = record(p, 'crtstuff.c')
    p.symbol('__DTOR_END__', 0x3004, kind=1, binding=0, section=a)
    unit = record(p, 'source.cpp')
    p.symbol('init', 0x1000, 4, binding=0, section=t)
    record(p, 'last.cpp')
    p.symbol('__dso_handle', 0x4000, binding=0, visibility=2, kind=1, section=d)
    if duplicate:
        p.symbol('__dso_handle', 0x4000, binding=0, visibility=2, kind=1, section=d)
    if dynamic is not None:
        p.relocation(d, [(dynamic, 0, 8)])
    record(c, 'crtstuff.c')
    data = c.section('.data', u32(definition)+u32(4), flags=3, align=4)
    dtors = c.section('.dtors', u32(-1), flags=3, align=4)
    section = c.symbol('', kind=3, binding=0, section=dtors)
    c.symbol('__DTOR_LIST__', kind=1, binding=0, section=dtors)
    if local:
        c.symbol('p.0', 4, kind=1, binding=0, section=data)
    c.symbol('__dso_handle', kind=1, visibility=hidden, binding=binding, section=data)
    c.relocation(data, [(4, section, 1)])
    record(o, 'source.cpp')
    text = o.section('.text', u32(addend), flags=6)
    o.symbol('init', size=4, binding=0, section=text)
    ref = o.symbol('__dso_handle', kind=ref_kind, section=0)
    o.relocation(text, [(0, ref, kind)])
    return ELF(p.build()), ELF(c.build()), ELF(o.build()), provider, end, unit


def function(report):
    return next(row['function'] for row in report['checks'] if 'function' in row)


class RuntimeTests(unittest.TestCase):
    def test_undefined_reference_needs_exact_independent_definition(self):
        p, c, o, provider, end, unit = fixture()
        alone, code = compare_unit(p, o, file_record=unit)
        self.assertEqual((code, function(alone)['state']), (1, 'different'))
        report, code = compare_unit(p, o, file_record=unit, runtime=(end, c))
        self.assertEqual((code, function(report)['state']), (1, 'different'))
        report, code = compare_unit(p, o, file_record=unit, runtime=(provider, c))
        self.assertEqual((code, function(report)['state']), (0, 'exact'), report)
        self.assertEqual(report['runtime']['unit']['index'], provider)
        self.assertEqual(report['runtime']['symbol']['address'], 0x4000)
        self.assertEqual(function(report)['relocation_fields'][0]['state'], 'equal')
        self.assertEqual(compare_unit(p, o, file_record=unit)[0], alone)

    def test_rejects_wrong_and_ambiguous_evidence(self):
        for change in (dict(pointer=0x3000), dict(marker=1), dict(duplicate=True), dict(hidden=0),
                       dict(binding=2), dict(target=0x4004), dict(target=0x4004, addend=4),
                       dict(kind=2, target=0x3000), dict(ref_kind=2), dict(local=False),
                       dict(dynamic=0x1000), dict(dynamic=0x3fff), dict(marker=1, definition=1)):
            with self.subTest(change=change):
                p, c, o, provider, _, unit = fixture(**change)
                report, code = compare_unit(p, o, file_record=unit, runtime=(provider, c))
                self.assertEqual(code, 1)
                self.assertNotEqual(function(report)['state'], 'exact')

    def test_manifest_replays_the_library_proof_without_completing_the_program(self):
        p, c, o, provider, end, unit = fixture()
        self.assertIsNone(select_runtime({unit: o, provider: c, end: c}))
        self.assertIsNone(select_runtime({unit: o}, [c], [None]))
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            rows = []
            for i, image, kind in [(unit, o, 'source'), (provider, c, 'library')]:
                path = root/(kind+'.o')
                path.write_bytes(image.data)
                rows.append(dict(unit='%s:%s' % p.file_record(i).scope, kind=kind, object=path.name,
                                 status='built', sha256=sha256(image.data).hexdigest()))
            alone = measure(p, rows[:1], manifest_directory=root)
            with_crt = measure(p, rows, manifest_directory=root)
        self.assertEqual((alone['functions_exact'], alone['units_complete']), (0, 0))
        self.assertEqual((with_crt['functions_exact'], with_crt['units_complete']), (1, 1))
        self.assertNotEqual(with_crt['joint']['state'], 'closed')

    def test_joint_rechecks_runtime_objects_and_refuses_stale_reports(self):
        p, c, o, provider, _, unit = fixture()
        report, _ = compare_unit(p, o, file_record=unit, runtime=(provider, c))
        with self.assertRaises(Unusable):
            check_boundaries(p, [report])
        missing, code = check_boundaries(p, [report], objects={unit: o})
        self.assertEqual(code, 1)
        self.assertTrue(any(r['reason'] == 'stale report' for r in missing['reports']))
        proof, _ = compare_unit(p, c, file_record=provider)
        joint, _ = check_boundaries(p, [report, proof], objects={unit: o, provider: c})
        self.assertFalse(any(r.get('unit') == [p.file_record(unit).table, unit] for r in joint['reports']))
        report['runtime']['object_sha256'] = '0'*64
        stale, code = check_boundaries(p, [report, proof], objects={unit: o, provider: c})
        self.assertEqual(code, 1)
        self.assertIn('stale report', [r['reason'] for r in stale['reports']])

    def test_cli_uses_explicit_file_record(self):
        p, c, o, provider, _, unit = fixture()
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name, obj in [('image', p), ('consumer', o), ('runtime', c)]:
                (root/name).write_bytes(obj.data)
            args = ['unit', '--program', str(root/'image'), '--object', str(root/'consumer'),
                    '--file-record', str(unit), '--json', '--runtime']
            with contextlib.redirect_stdout(io.StringIO()) as out:
                self.assertEqual(main(args+[str(provider)+'='+str(root/'runtime')]), 0)
            self.assertEqual(json.loads(out.getvalue())['runtime']['unit']['index'], provider)
            with contextlib.redirect_stderr(io.StringIO()):
                self.assertEqual(main(args+[str(root/'runtime')]), 2)
