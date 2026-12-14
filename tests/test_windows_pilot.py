"""Exercise the offline pilot with synthetic PE, COFF and saved input records."""
from contextlib import contextmanager
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path
import struct
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import three_windows
import windows_pilot as pilot
from recon.util import digest, dumps, file_hash
from test_match_coff import obj, sized, symbol
from test_match_pe import image
from three_windows import FILES


def object_data(names, tool=96):
    compiler = symbol(b'@comp.id', tool << 16 | 3077, -1, kind=0, storage=3)
    strings = b''
    definitions = b''
    for i, name in enumerate(names):
        definitions += sized(struct.pack('<II', 0, 4+len(strings)), i*4, 4)
        strings += name.encode()+b'\0'
    data = obj(b'A'*(4*len(names)), definitions, external=compiler)
    table, count = struct.unpack_from('<II', data, 8)
    return data[:table+count*18]+struct.pack('<I', len(strings)+4)+strings


class OfflineWindowsTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = root = Path(temp.name).resolve()
        self.original = root/'retail.exe'
        self.original.write_bytes(image())
        self.config = SimpleNamespace(root=root, original={pilot.PROGRAM: self.original}.__getitem__)
        sources = {name: '// '+name+'\n' for name in FILES}
        self.name = Path('state/three-units')/('0'*64)/'candidates'/digest(sources)
        for name, text in sources.items():
            path = root/self.name/name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(text.encode())
        self.folder = root/'state/win-three'/self.name.name
        self.folder.mkdir(parents=True)
        kit = root/'toolchains'/pilot.KIT
        kit.mkdir(parents=True)
        for pin in ('lock', 'expect.toml', 'media.lock'):
            (kit/pin).write_text(pin)
        self.identity = dict(kit=pilot.KIT, rootfs=pilot.ROOTFS, image='1'*64)
        self.record = dict(candidate=digest(sources), identity=self.identity, compiles=[],
                           pins={p.name: file_hash(p) for p in kit.iterdir()},
                           sources={n: sha256(t.encode()).hexdigest() for n, t in sources.items()})
        ranges = {}
        for unit in pilot.UNITS:
            group = Path(unit).stem
            names = [f'?test{i}@{group}@hfe@dice@@QAEHXZ' for i in range(pilot.METHODS[group])]
            for name in names:
                ranges[name] = dict(rva=0x1000+4*len(ranges), size=4, evidence='Synthetic test range.')
            data = object_data(names)
            (self.folder/(group+'.obj')).write_bytes(data)
            self.record['compiles'].append(dict(unit=unit, command=pilot.compile_command(unit), status=0,
                                                bytes=len(data), sha256=sha256(data).hexdigest(),
                                                comp_id=[96, 3077], output='private compiler output'))
        self.receipt = self.folder/'results.json'
        self.receipt.write_text(dumps(self.record))
        self.hints = root/'targets'/pilot.PROGRAM/'three-hints.json'
        self.hints.parent.mkdir(parents=True)
        self.hints.write_text(dumps(dict(version=1, program_sha256=file_hash(self.original), functions=ranges)))
        self.enterContext(patch.object(pilot, 'HINTS_SHA256', file_hash(self.hints)))

    def mock_kit(self, failed=None):
        prepared = self.root/'fixture'
        self.folder.rename(prepared)

        @contextmanager
        def runner(config, name, kit, *, work, checkout, readonly_sources):
            work.mkdir()

            def execute(command, **kwargs):
                target = command[-2].removeprefix('/Fo')
                if target == failed:
                    return SimpleNamespace(returncode=1, stdout='fixture failure')
                (work/target).write_bytes((prepared/target).read_bytes())
                return SimpleNamespace(returncode=0, stdout='fixture success')
            yield execute

        tc = three_windows.toolchains
        installed = dict(rootfs=pilot.ROOTFS, inputs=self.record['pins'])
        self.enterContext(patch.object(tc, 'check_install', return_value=([], {}, None, installed)))
        self.enterContext(patch.object(tc, 'image_tag', return_value='fixture-kit'))
        engine = SimpleNamespace(returncode=0, stdout='sha256:'+self.identity['image']+'\n')
        self.enterContext(patch.object(tc, 'engine', return_value=engine))
        self.enterContext(patch.object(tc, 'proof_runner', runner))
        return installed, engine

    def test_optional_save_round_trip_and_no_overwrite(self):
        self.mock_kit()
        result = three_windows.run(self.config, self.name, save=True)
        self.assertEqual(result['identity'], self.identity)
        self.assertEqual(result['pins'], self.record['pins'])
        self.assertEqual(result['sources'], self.record['sources'])
        self.assertEqual(self.receipt.read_text(), dumps(result))
        self.assertEqual(pilot.run(self.config, self.name)['summary']['scored'], 27)
        with self.assertRaisesRegex(ValueError, 'existing'):
            three_windows.run(self.config, self.name, save=True)

    def test_failed_compile_never_publishes_partial_inputs(self):
        self.mock_kit(failed='Vote.obj')
        result = three_windows.run(self.config, self.name, save=True)
        self.assertEqual([row['status'] for row in result['compiles']], [0, 1, 0])
        self.assertFalse(self.folder.exists())

    def test_invalid_kit_identity_prevents_save(self):
        installed, engine = self.mock_kit()
        engine.returncode = 1
        with self.assertRaisesRegex(ValueError, 'image'):
            three_windows.run(self.config, self.name, save=True)
        engine.returncode = 0
        installed['rootfs'] = '0'*64
        with self.assertRaisesRegex(ValueError, 'rootfs'):
            three_windows.run(self.config, self.name, save=True)
        self.assertFalse(self.folder.exists())

    def test_equal_ranges_remain_unverified_and_replay_is_read_only(self):
        before = {f: file_hash(f) for f in self.root.rglob('*') if f.is_file()}
        report = pilot.run(self.config, self.name)
        self.assertEqual(pilot.run(self.config, self.name), report)
        self.assertEqual({f: file_hash(f) for f in self.root.rglob('*') if f.is_file()}, before)
        self.assertEqual({k: v['methods'] for k, v in report['groups'].items()}, pilot.METHODS)
        summary = report['summary']
        self.assertEqual((summary['methods'], summary['scored'], summary['full_byte_agreement']), (27, 27, 27))
        self.assertEqual((summary['exact'], summary['equal_bytes']), (0, 108))
        self.assertTrue(all(r['status'] == 1 and not r['verified_boundary'] for r in report['rows']))
        self.assertNotIn('private compiler output', dumps(report))
        self.assertNotIn(str(self.root), dumps(report))

    def test_receipt_must_bind_all_inputs_and_successful_commands(self):
        changes = [('candidate',), ('sources', 'Math/Mat3.h'), ('pins', 'lock'), ('identity', 'image'),
                   ('identity', 'rootfs'), ('compiles', 0, 'command', 4), ('compiles', 1, 'unit'),
                   ('compiles', 2, 'status'), ('compiles', 0, 'bytes'), ('compiles', 1, 'sha256'),
                   ('compiles', 2, 'comp_id', 0)]
        for keys in changes:
            edited = cursor = deepcopy(self.record)
            for key in keys[:-1]:
                cursor = cursor[key]
            cursor[keys[-1]] = 'changed'
            self.receipt.write_text(dumps(edited))
            with self.subTest(keys=keys), self.assertRaises(ValueError):
                pilot.run(self.config, self.name)
        self.record['compiles'].pop()
        self.receipt.write_text(dumps(self.record))
        with self.assertRaisesRegex(ValueError, 'three saved'):
            pilot.run(self.config, self.name)

    def test_discovered_locations_do_not_fall_back_to_manual_hints(self):
        manifest = json.loads(self.hints.read_bytes())
        self.hints.unlink()
        names = list(manifest['functions'])
        report = dict(program_sha256=manifest['program_sha256'], summary=dict(conflicts=0),
                      declarations=dict(methods=dict.fromkeys(names)), methods={})
        for name in names[:-1]:
            report['methods'][name] = dict(manifest['functions'][name], state='corroborated',
                                           linux_symbol='3:5', sources=['fixture'])
        with patch('recon.retail.discover', return_value=report):
            result = pilot.run(self.config, self.name, discovered=True)
            self.assertEqual(result['summary']['methods'], 27)
            self.assertEqual(result['summary']['scored'], 26)
            self.assertEqual(result['summary']['exact'], 0)
            self.assertEqual([r['name'] for r in result['rows'] if r['percentage'] is None], names[-1:])
            self.assertEqual(result['discovery_sha256'], digest(report))
            report['summary']['conflicts'] = 1
            with self.assertRaisesRegex(ValueError, 'conflicting'):
                pilot.run(self.config, self.name, discovered=True)

    def test_linked_or_changed_objects_and_rebound_compiler(self):
        path = self.folder/'Mat3.obj'
        data = path.read_bytes()
        other = self.root/'copy'
        path.rename(other)
        path.symlink_to(other)
        with self.assertRaisesRegex(ValueError, 'linked'):
            pilot.run(self.config, self.name)
        path.unlink()
        path.write_bytes(data+b'x')
        with self.assertRaisesRegex(ValueError, 'digest'):
            pilot.run(self.config, self.name)
        for tool, problem in ((95, 'compiler identity'), (96, 'candidate method')):
            data = object_data(['?wrong@Mat3@hfe@dice@@QAEHXZ'], tool)
            path.write_bytes(data)
            self.record['compiles'][0].update(bytes=len(data), sha256=file_hash(path))
            self.receipt.write_text(dumps(self.record))
            with self.subTest(tool=tool), self.assertRaisesRegex(ValueError, problem):
                pilot.run(self.config, self.name)

    def test_prevent_original_or_hint_substitution(self):
        self.original.write_bytes(image()+b'x')
        with self.assertRaisesRegex(ValueError, 'retail program'):
            pilot.run(self.config, self.name)
        self.hints.write_text(self.hints.read_text()+' ')
        with self.assertRaisesRegex(ValueError, 'pilot hints'):
            pilot.run(self.config, self.name)

    def test_reject_promotion_from_hints(self):
        def promote(pe, obj, *, name, hints):
            return [dict(name=name, state='exact', verified_boundary=True)], 0
        with patch.object(pilot, 'compare', promote), self.assertRaisesRegex(ValueError, 'provisional'):
            pilot.run(self.config, self.name)
