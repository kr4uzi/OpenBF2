"""Shared-source replay with synthetic PE, COFF, Linux symbols and compile records."""
import base64
from hashlib import sha256
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from match.pe import PE
from recon import auto_windows as windows, auto_windows_build as host, windows_streams as streams
from recon.config import ReconError
from recon.util import atomic_json, file_hash
from match_fixtures import Writer
from test_match_pe import image
from test_windows_pilot import object_data


class SharedWindows(unittest.TestCase):
    def setUp(self):
        root = self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = self.config = SimpleNamespace(root=root, original=lambda name: root/name)
        kit = root/'toolchains'/host.KIT
        kit.mkdir(parents=True)
        for name in ('lock', 'expect.toml', 'media.lock'):
            (kit/name).write_text(name)
        elf = Writer(2)
        elf.section('.text', b'CCCC', flags=6, address=0x1000)
        elf.symbol('Unit.cpp', kind=4, binding=0, section=0xfff1)
        elf.symbol('_Z1fv', 0x1000, 4, binding=0)
        for name, data in ((windows.retail.LINUX, elf.build()), (windows.retail.PROGRAM, image())):
            config.original(name).write_bytes(data)
            atomic_json(root/'targets'/name/'identify.json', dict(sha256=file_hash(config.original(name))))
        (root/'src').mkdir()
        self.source = root/'src/Unit.cpp'
        self.source.write_text('int f() /* recon:slot_3_2 */ { return 1; } /* end:slot_3_2 */\n')
        record = dict(name='Unit.cpp', kind='source', source='src/Unit.cpp', bodies={'3:2': 'slot_3_2'})
        self.desc = dict(version=1, units={'3:1': record}, option_sets={}, defaults={})
        self.mapping = root/'targets'/windows.retail.LINUX/'build.json'
        atomic_json(self.mapping, self.desc)
        self.enterContext(patch.object(windows.disasm, 'open_index', return_value=Mock()))
        self.enterContext(patch.object(windows.type_signatures, '_prototype', return_value='f()'))
        self.claims = {'3:2': dict(name='_f', linux_name='_Z1fv', rva=0x1000, size=4, evidence='fixture')}
        self.enterContext(patch.object(windows, '_ranges', return_value=(self.claims, {}, 'discovery')))
        self.call = self.enterContext(patch.object(host, '_call', side_effect=self.reply))

    def reply(self, config, request):
        data = object_data(['_f'])
        self.assertEqual(base64.b64decode(request['files']['Unit.cpp']), self.source.read_bytes())
        record = dict(command=host.compile_command('Unit.cpp'), unit='Unit.cpp', status=0,
                      data=base64.b64encode(data).decode(), bytes=len(data), sha256=sha256(data).hexdigest())
        return dict(identity=dict(kit=host.KIT, image='f'*64, rootfs=host.ROOTFS), compiles=[record],
                    pins=request['pins'], sources=request['sources'])

    def test_default_cli_replays_and_reports_partial_builds(self):
        from recon import __main__ as cli
        with patch.object(cli, 'Config', return_value=self.config), patch.object(cli, 'print'), \
                patch.object(windows, 'run', return_value=dict(status='measured')) as run:
            self.assertEqual(cli.main(['auto', 'windows']), 0)
            run.assert_called_once_with(self.config, compile=False)
            run.return_value = dict(status='partial')
            self.assertEqual(cli.main(['auto', 'windows', '--compile']), 1)
            run.assert_called_with(self.config, compile=True)
            self.assertEqual(cli.main(['auto', 'windows', '--apply']), 2)
            self.assertEqual(cli.main(['auto', 'windows', '--limit', '1']), 2)
            self.assertEqual(run.call_count, 2)

    def test_shared_bytes_replay_and_no_credit(self):
        report = windows.run(self.config, compile=True)
        self.assertEqual(report['status'], 'measured')
        self.assertEqual(report['summary']['full_byte_agreement'], 1)
        self.assertEqual(report['summary']['exact'], 0)
        self.assertEqual(report['summary']['states'], {'unverified': 1})
        self.assertEqual(windows.run(self.config), dict(report, replay=True))
        self.assertEqual(self.call.call_count, 1)
        self.assertEqual(windows.run(self.config, compile=True), report)
        self.assertEqual(self.call.call_count, 2)
        (self.root/report['report']).write_bytes(b'changed')
        with self.assertRaisesRegex(ReconError, 'replay differs'):
            windows.run(self.config)

    def test_separate_additional_comparisons_never_build_or_overwrite(self):
        pe = PE(image())
        self.enterContext(patch.object(windows.windows_exports, 'original', return_value=pe))
        with self.assertRaisesRegex(ReconError, 'missing'):
            windows.additional(self.config, windows.retail.PROGRAM)
        prior = windows.run(self.config, compile=True)
        measured = windows.additional(self.config, windows.retail.PROGRAM, save=True)
        summary = measured['summary'].copy()
        validation = summary.pop('validation')
        self.assertEqual(summary, prior['summary'])
        self.assertEqual(validation['status'], 'unavailable')  # no HIGHLOW directory
        self.assertNotEqual(validation['report'], measured['report'])
        self.assertEqual(measured['summary']['exact'], 0)
        self.assertNotEqual(measured['report'], prior['report'])
        self.assertEqual(windows.additional(self.config, windows.retail.PROGRAM), measured)
        other = windows.additional(self.config, 'editor-engine')
        self.assertIsNone(other['report'])
        self.assertEqual(other['status'], 'blocked')
        self.assertEqual(other['exports']['code'], 1)
        (self.root/measured['report']).write_text('tampered')
        with self.assertRaisesRegex(ReconError, 'changed Windows identification'):
            windows.additional(self.config, windows.retail.PROGRAM, save=True)
        self.assertEqual(windows.run(self.config), dict(prior, replay=True))
        self.assertEqual(self.call.call_count, 1)

    def test_stale_source_markers_and_mapping(self):
        windows.run(self.config, compile=True)
        original = self.source.read_text()
        self.source.write_text(original.replace('return 1', 'return 0'))
        with self.assertRaisesRegex(ReconError, 'missing'):
            windows.run(self.config)
        self.source.write_text(original.replace('int f()', 'int other()'))
        with self.assertRaisesRegex(ReconError, 'slot mapping'):
            windows.run(self.config, compile=True)
        self.source.write_text(original)
        atomic_json(self.mapping, dict(self.desc, extra='changed'))
        with self.assertRaisesRegex(ReconError, 'replay differs'):
            windows.run(self.config)
        self.assertEqual(self.call.call_count, 1)

    def test_changed_record_and_saved_object_rejected(self):
        report = windows.run(self.config, compile=True)
        folder = (self.root/report['report']).parent
        obj = folder/'Unit.obj'
        original = obj.read_bytes()
        obj.write_bytes(b'other')
        with self.assertRaisesRegex(ReconError, 'changed object'):
            windows.run(self.config)
        obj.write_bytes(original)
        record = folder/'results.json'
        atomic_json(record, dict(json.loads(record.read_bytes()), changed=True))
        with self.assertRaisesRegex(ReconError, 'compilation record'):
            windows.run(self.config)

    def test_ensure_compiles_new_inputs_once_and_never_hides_corruption(self):
        report = windows.ensure(self.config)
        self.assertFalse(report['replay'])
        self.assertTrue(windows.ensure(self.config)['replay'])
        self.assertEqual(self.call.call_count, 1)
        (self.root/'src/Added.h').write_text('// new header')
        changed = windows.ensure(self.config)
        self.assertNotEqual(changed['report'], report['report'])
        self.assertFalse(changed['replay'])
        (self.root/changed['report']).unlink()
        with self.assertRaisesRegex(ReconError, 'missing'):
            windows.ensure(self.config)
        self.assertEqual(self.call.call_count, 2)

    def test_unscored_coverage_failures_and_unsupported_objects(self):
        tasks = {'3:2': dict(symbol='3:2', unit='3:1')}
        args = PE(image()), tasks, {'3:1': 'Unit.cpp'}
        for data in ({}, {'Unit.obj': b'invalid'}):
            result = windows._measure(*args, self.claims, data)
            self.assertEqual(result['summary']['scored'], 0)
            self.assertIn('3:1', result['failures'])
        self.claims.clear()
        report = windows.run(self.config, compile=True)
        self.assertEqual(report['status'], 'blocked')
        self.assertEqual(report['skipped'], {'no unique independent range': 1})

    def test_guard_failed_compile_and_changed_inputs(self):
        def failure(config, payload):
            record = self.reply(config, payload)
            row, = record['compiles']
            row.update(status=1)
            return record
        self.call.side_effect = failure
        with self.assertRaisesRegex(ReconError, 'failed compilation'):
            windows.run(self.config, compile=True)
        def changed(config, payload):
            record = self.reply(config, payload)
            self.source.write_text('// changed')
            return record
        self.call.side_effect = changed
        with self.assertRaisesRegex(ReconError, 'changed Windows study inputs'):
            windows.run(self.config, compile=True)
        self.assertFalse(list((self.root/'state/windows').rglob('current.json')))

    def test_failed_compile_retains_reason_and_does_not_retry_on_replay(self):
        def failure(config, payload):
            record = self.reply(config, payload)
            row, = record['compiles']
            record['compiles'] = [dict(unit=row['unit'], command=row['command'], status=2,
                                       errors=['error missing Include.h'])]
            return record
        self.call.side_effect = failure
        result = windows.ensure(self.config)
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual(result['compiler_errors']['Unit.cpp']['errors'], ['error missing Include.h'])
        self.assertEqual(result['summary']['scored'], 0)
        self.assertEqual(windows.ensure(self.config), dict(result, replay=True))
        self.assertEqual(self.call.call_count, 1)


class StreamRanges(unittest.TestCase):
    def test_forward_all_returns_only_and_no_padding(self):
        def extent(code, cleanup=0):
            pe = SimpleNamespace(code=[(0x1000, bytes.fromhex(code))])
            return streams.extent(pe, 0x1000, cleanup)
        self.assertEqual(extent('74 01 c3 c3 cc cc'), 4)
        self.assertEqual(extent('c1 e9 02 f3 a5 f3 a4 01 46 10 c2 04 00', 4), 13)
        for data in ('74 01 c2 00 00 c3', '74 01 c3 c2 04 00', '74 fe c3', 'c2', 'ff e0', 'eb 00 c3'):
            with self.subTest(data=data), self.assertRaises(ValueError):
                extent(data)

    def test_decorations_require_unique_supported_public_declarations(self):
        def decl(body):
            header = ('namespace dice { namespace hfe { namespace io { class MemStream { public: '+
                      body+' }; } } }')
            return streams.declarations(header.encode())
        method = 'virtual int skip(unsigned int);'
        self.assertEqual(decl(method), {'_ZN4dice3hfe2io9MemStream4skipEj':
                                         ('?skip@MemStream@io@hfe@dice@@UAEHI@Z', 4)})
        self.assertFalse(decl(method+'virtual int skip(int);'))
        self.assertFalse(decl('virtual int skip(Unknown);'))
        self.assertFalse(decl('private: '+method))

    def test_secondary_extension_needs_receiver_pair_and_named_thunks(self):
        def slot(name, **extra):
            return dict(targets=[dict(name=name, **extra)])
        primary = [slot('method'+str(i)) for i in range(20)]
        primary += [slot('_ZN'+streams.STEM+role+'Ev') for role in ('D1', 'D0')]
        primary += [slot('async'+str(i)) for i in range(4)]
        secondary = primary[:12]+[slot('thunk', target_name='async'+str(i), this_adjustment=-4)
                                  for i in range(4)]
        evidence = Mock()
        evidence.describe.return_value = dict(groups=[dict(slots=primary), dict(slots=secondary, subobject_offset=4)])
        pe = Mock()
        pe.read_range.return_value = bytes.fromhex('55 8b ec 56 8b f1 8b 46 0c 50 c7 06 00000000 c7 46 04 00000000')
        cache = {2012: 1064, 2019: 1000}
        args = evidence, pe, {2012, 2019}, [], dict(methods=[], table_rva=1064)
        with (patch.object(streams.retail_stream_secondary, 'check',
                           return_value=[dict(state='agree', windows_table_rva=1000)]),
              patch.object(streams.Cursor, 'pointer', side_effect=cache.__getitem__),
              patch.object(streams.retail_tables, '_targets', side_effect=lambda c, addr, n: [2000]*n)):
            self.assertEqual(len(list(streams._groups(*args))), 24)
            secondary[-1]['targets'][0]['this_adjustment'] = -8
            with self.assertRaisesRegex(ValueError, 'secondary role'):
                list(streams._groups(*args))
            cache[2019] += 4
            with self.assertRaisesRegex(ValueError, 'cleanup receiver'):
                list(streams._groups(*args))
