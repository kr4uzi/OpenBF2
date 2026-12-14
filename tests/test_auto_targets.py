"""Test the PE scheduler with synthetic input and a mocked compiler transport."""
import base64
from hashlib import sha256
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_targets as targets, auto_windows_build as host
from recon.config import ReconError
from recon.util import atomic_bytes
from test_windows_exports import module
from test_windows_pilot import object_data


NAME = '??4IExample@engine@bf2tool@dice@@QAEAAV0123@ABV0123@@Z'


class Targets(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, data=dict(programs={
            'editor-engine': dict(step=7, root='editor'),
            'other': dict(step=2, root='windows'),
            'linux': dict(step=1, root='linux_ia32'),
            'control': dict(root='windows')}))
        self.pe = module(bytes.fromhex('90 c2 04 00'))
        self.pe.exports = {NAME: 0x1008}
        self.original = self.enterContext(patch.object(targets.windows_exports, 'original', return_value=self.pe))
        for name in ('lock', 'expect.toml', 'media.lock'):
            atomic_bytes(self.root/'toolchains'/host.KIT/name, name.encode())
        self.call = self.enterContext(patch.object(host, '_call', side_effect=self.compile))

    def compile(self, config, payload):
        self.assertFalse(payload['dedicated'])
        unit, = payload['units']
        command = host.compile_command(unit, dedicated=False)
        self.assertNotIn('/DDEDICATED=1', command)
        self.assertIn('return *this;', base64.b64decode(payload['files'][unit]).decode())
        data = object_data([NAME]).replace(b'AAAA', bytes.fromhex('90 c2 04 00'))
        row = dict(unit=unit, command=command, status=0, sha256=sha256(data).hexdigest(),
                   bytes=len(data), data=base64.b64encode(data).decode())
        return dict(identity=dict(kit=host.KIT, rootfs=host.ROOTFS, image='1'*64), sources=payload['sources'],
                    pins=payload['pins'], compiles=[row])

    def test_scope_and_shared_names_are_only_hints(self):
        schedule, _ = targets.plan(self.config)
        self.assertEqual(list(schedule['programs']), ['editor-engine', 'other'])
        self.assertEqual(schedule['queue'][0]['shared_with'], ['other'])
        self.assertEqual(schedule['programs']['other']['shared_names'], 1)
        self.call.assert_not_called()
        for request in (['BF2_r.exe'], ['linux'], ['other', 'other'], ['control']):
            with self.assertRaises(ReconError):
                targets.plan(self.config, request)
        self.original.side_effect = ReconError('missing')
        self.assertEqual(targets.run(self.config, ['other'])['status'], 'blocked')

    def test_no_source_from_ambiguous_calls_or_name_injection(self):
        row = dict(state='bounded', calls=[], stack_bytes=4)
        for changed in (dict(state='ambiguous'), dict(calls=[1]), dict(stack_bytes=0)):
            self.assertIsNone(targets.candidate(NAME, row | changed))
        for name in (NAME.replace('Example', 'X};'), NAME.replace('engine', 'other'), 'LoadPlugin'):
            self.assertIsNone(targets.candidate(name, row))

    def test_shared_getter_requires_compatible_return_and_stack(self):
        row = dict(state='bounded', calls=[], stack_bytes=0)
        _, body = targets.candidate(targets.RUNNING, row)
        self.assertIn(b'bool CBF2VoipServer::IsRunning()', body)
        self.assertIsNone(targets.candidate(targets.RUNNING.replace('_N', 'I'), row))
        self.assertIsNone(targets.candidate(targets.RUNNING, dict(row, stack_bytes=4)))

    def test_fresh_build_replays_without_compilation_or_credit(self):
        before = targets.run(self.config)
        self.assertEqual(before['status'], 'blocked')
        self.call.assert_not_called()
        built = targets.run(self.config, compile=True)
        self.assertEqual(built['summary']['full_byte_agreement'], 1)
        self.assertEqual(built['summary']['exact'], 0)
        self.assertEqual(built, targets.run(self.config))
        self.call.assert_called_once()
        second = targets.run(self.config, compile=True, advance=True)
        self.assertEqual(second['rows'][0]['program'], 'other')
        self.assertEqual((second['attempted'], second['skipped']), (1, 1))
        self.assertEqual(targets.run(self.config, compile=True, advance=True)['status'], 'idle')
        self.call.assert_called_once()
        self.assertEqual(targets.run(self.config, ['other'])['rows'], second['rows'])

    def test_reject_modified_object_source_and_linked_receipts(self):
        built = targets.run(self.config, compile=True)
        path = self.root/built['rows'][0]['report']
        info = json.loads(path.read_bytes())
        source = path.parent/info['item']['source']
        obj = next((self.root/info['object']).glob('*.obj'))
        obj.write_bytes(obj.read_bytes()+b'bad')
        self.assertEqual(targets.run(self.config)['status'], 'blocked')
        path.unlink()
        source.write_bytes(b'changed')
        self.assertEqual(targets.run(self.config, compile=True)['status'], 'blocked')
        source.unlink()
        path.symlink_to(self.root/'missing')
        self.assertEqual(targets.run(self.config, compile=True)['status'], 'blocked')
        self.call.assert_called_once()
