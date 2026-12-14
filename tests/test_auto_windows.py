"""Synthetic PE/COFF and marked files. No compiler, host or original required."""
import base64
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import auto_windows as pilot
from recon import auto_windows_build as host
from match.pe import PE
from recon.util import atomic_json
from test_match_pe import image
from test_windows_pilot import object_data


class PilotWindowsTests(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root)
        self.base = root/'state/auto'
        self.units = {'33:'+str(i): 'src/Test'+str(i)+'.cpp' for i in range(1, 9)}
        self.pilot = [dict(symbol='33:'+str(i+100), unit='33:'+str(i%8+1)) for i in range(100)]
        self.plan = dict(version=1, units=self.units, pilot=self.pilot, files={}, description=dict(units={}))
        for unit, name in self.units.items():
            slots = {t['symbol']: 'slot_'+t['symbol'].replace(':', '_') for t in self.pilot if t['unit'] == unit}
            self.plan['description']['units'][unit] = dict(source=name, bodies=slots)
            path = self.base/'baseline'/name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(''.join(f'void f{i}() /* recon:{s} */ {{}} /* end:{s} */\n'
                                    for i, s in enumerate(slots.values())))
            self.plan['files'][name] = sha256(path.read_bytes()).hexdigest()
        atomic_json(self.base/'plan.json', self.plan)
        self.pe = PE(image())
        self.report = dict(summary=dict(conflicts=0), program_sha256=sha256(self.pe.data).hexdigest(),
                           declarations=dict(methods={'_f': dict(state='unique', candidates=[self.pilot[0]])}),
                           methods={'_f': dict(state='corroborated', rva=0x1000, size=4,
                                               linux_symbol='33:100', sources=['example'])})
        self.data = {Path(p).stem+'.obj': object_data(['_f']) for p in self.units.values()}

    def score(self):
        return pilot.observations(self.pe, self.report, self.plan, self.data)

    def test_intersection_scores_only_unique_original_pairs(self):
        report = self.score()
        self.assertEqual(report['summary']['methods'], 100)
        self.assertEqual(report['summary']['scored'], 1)
        first = report['rows'][0]
        self.assertEqual((first['percentage'], first['state'], first['verified_boundary']),
                         (100.0, 'unverified', False))
        self.assertEqual(report['summary']['exact'], 0)
        self.report['declarations']['methods']['_f']['state'] = 'variants'
        self.assertEqual(self.score()['summary']['scored'], 0)
        self.report['declarations']['methods']['_f'] = dict(state='unique', candidates=[
            dict(symbol='33:100', unit='33:2')])
        self.assertEqual(self.score()['summary']['scored'], 0)

    def test_failed_or_invalid_object_remains_unscored(self):
        self.data['Test1.obj'] = b'invalid'
        self.assertIn('unsupported COFF', self.score()['failures']['33:1'])
        del self.data['Test1.obj']
        self.assertEqual(self.score()['rows'][0]['reason'], 'compilation failed')
        self.report['summary']['conflicts'] = 1
        with self.assertRaises(ValueError):
            self.score()

    def test_marked_source_hash_and_unique_symbols(self):
        plan, files = pilot.baseline(self.config.root)
        self.assertEqual(plan, self.plan)
        self.assertEqual(len(files), 8)
        (self.base/'baseline/src/Test1.cpp').write_bytes(b'changed')
        with self.assertRaisesRegex(ValueError, 'changed'):
            pilot.baseline(self.config.root)
        self.pilot[1]['symbol'] = self.pilot[0]['symbol']
        atomic_json(self.base/'plan.json', self.plan)
        with self.assertRaisesRegex(ValueError, 'population'):
            pilot.baseline(self.config.root)

    def test_portable_delta_is_limited_to_two_headers_and_three_units(self):
        files = {k: b'// test\n' for k in pilot.FILES}
        files['Platform/X87Compat.h'] = (b'#include <fenv.h>\nnamespace bf2x87 {\n'
                                         b'typedef long double Real;\ntypedef Real BF2_X87_LIBRARY_RESULT;\n'
                                         b'}\n#endif\n')
        files['Game/Common/PlayerActionArithmetic.h'] = (
            b'namespace dice { namespace hfe { namespace action_arithmetic {\n} } }\n#endif\n')
        plan = dict(self.plan, units={f'33:{i}': 'src/'+name for i, name in enumerate(pilot.UNITS, 1)})
        selected, adapted, patch = pilot.portable_control(plan, files)
        self.assertEqual({r['unit'] for r in selected['pilot']}, set(plan['units']))
        self.assertEqual({k for k in files if files[k] != adapted[k]},
                         {'Platform/X87Compat.h', 'Game/Common/PlayerActionArithmetic.h'})
        self.assertEqual(patch.count(b'--- a/src/'), 2)
        self.assertIn(b'-#include <fenv.h>', patch)

    def test_object_replay_binds_kit_commands_and_source_bytes(self):
        kit = self.config.root/'toolchains'/host.KIT
        kit.mkdir(parents=True)
        for name in ('lock', 'expect.toml', 'media.lock'):
            (kit/name).write_bytes(b'input')
        _, files = pilot.baseline(self.config.root)
        units = sorted(files)

        def response(config, request):
            rows = []
            for unit in request['units']:
                obj = self.data[Path(unit).stem+'.obj']
                rows.append(dict(unit=unit, status=0, command=host.compile_command(unit), bytes=len(obj),
                                 sha256=sha256(obj).hexdigest(), data=base64.b64encode(obj).decode()))
            identity = dict(rootfs=host.ROOTFS, kit=host.KIT, image='2'*64)
            return dict(identity=identity, pins=request['pins'], compiles=rows, sources=request['sources'])
        with patch.object(host, '_call', side_effect=response):
            folder, record, objects = host.objects(self.config, files, units, compile=True)
        self.assertEqual(host.objects(self.config, files, units), (folder, record, objects))
        first = folder/'Test1.obj'
        first.write_bytes(b'changed')
        with self.assertRaisesRegex(ValueError, 'changed object'):
            host.objects(self.config, files, units)
        first.write_bytes(objects[first.name])
        record['compiles'][0]['command'].append('/O1')
        atomic_json(folder/'results.json', record)
        with self.assertRaisesRegex(ValueError, 'request'):
            host.objects(self.config, files, units)
        files['Test1.cpp'] = b'changed'
        with self.assertRaisesRegex(ValueError, 'missing'):
            host.objects(self.config, files, units)
