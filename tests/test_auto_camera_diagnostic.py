"""Synthetic diagnostic control flow and conservative source replacement."""
import unittest
from unittest.mock import patch

from match.pe import PE
from match_fixtures import u32
from recon import auto_camera_diagnostic as camera
from recon.retail_event import Cursor
from test_retail_event import windows_fixture


def fixture(*, line=751, kind=3, condition='0', prefix='bad mode (', suffix=') in camera stream',
            branch=0, follow=1, receiver=-248):
    """Build the two returns and the conditional stream in a fixture with unrelated addresses."""
    pe = windows_fixture(label='Game\\DemoRecorder\\DemoSpectatorCamera.cpp', helper=('c3',))
    data = bytearray(pe.data)
    code, fixups = bytearray(), set()
    entry, path = 0x1140, 0x2180
    ctor, dtor = 0x1050, 0x1060

    def op(text):
        code.extend(bytes.fromhex(text))

    def ptr(address):
        fixups.add(entry+len(code))
        code.extend(u32(pe.base+address))

    def call(target):
        op('e8')
        code.extend(u32(target-entry-len(code)-4))

    op('55 8b ec 81 ec')
    code.extend(u32(248))
    op('56 8b f1 8b c6 83 e8 00 0f 84')
    zero = len(code)
    code.extend(bytes(4))
    op('83 e8 01 0f 84')
    one = len(code)
    code.extend(bytes(4))
    for value, slot in ((0x2140, 'e4'), (path, 'c8')):
        op('68')
        ptr(value)
        op('8d 4d '+slot+' ff 15')
        ptr(0x2050)
    op('8d 45 e4 50 68')
    code.extend(u32(line))
    op('8d 4d c8 51 6a')
    code.append(kind)
    op('8d 8d')
    code.extend(u32(-248))
    call(ctor)
    op('68')
    ptr(0x21c0)
    op('56 8b 35')
    ptr(0x2058)
    op('83 c0 40 68')
    ptr(0x2150)
    op('50 ff d6 83 c4 08 8b c8 ff 15')
    ptr(0x205c)
    op('50 ff d6 83 c4 08 8d 8d')
    code.extend(u32(receiver))
    call(dtor)
    for slot in ('c8', 'e4'):
        op('8d 4d '+slot+' ff 15')
        ptr(0x2054)
    code[zero:zero+4] = u32(len(code)-zero-4+branch)
    op('33 c0 5e 8b e5 5d c3')
    code[one:one+4] = u32(len(code)-one-4)
    op('b8')
    code.extend(u32(follow))
    op('5e 8b e5 5d c3')
    for address, raw in ((entry, code), (0x2140, condition.encode()+b'\0'),
                         (0x2150, prefix.encode()+b'\0'), (0x21c0, suffix.encode()+b'\0')):
        index, _ = pe._location(address, len(raw))
        data[index:index+len(raw)] = raw
    pe = PE(bytes(data))
    pe.imports[0x2058] = ('MSVCP71.dll', camera._TEXT)
    pe.imports[0x205c] = ('MSVCP71.dll', camera._INTEGER)
    return Cursor(pe, fixups), entry, path, (ctor, dtor)


class Evidence(unittest.TestCase):
    def test_recognizes_only_the_complete_switch(self):
        self.assertEqual(camera._site(*fixture()), 751)
        for changes in (dict(condition='1'), dict(line=752), dict(kind=6), dict(branch=1),
                        dict(prefix='mode ('), dict(suffix=' in stream'), dict(follow=2), dict(receiver=-240)):
            with self.subTest(**changes), self.assertRaises(ValueError):
                camera._site(*fixture(**changes))

    def test_import_identity_targets_and_fixups_are_required(self):
        c, entry, path, calls = fixture()
        with self.assertRaises(ValueError):
            camera._site(c, entry, path+1, calls)
        with self.assertRaises(ValueError):
            camera._site(c, entry, path, calls[::-1])
        for site in c.fixups:
            with self.subTest(site=site), self.assertRaises(ValueError):
                camera._site(Cursor(c.pe, c.fixups-{site}), entry, path, calls)
        for addr in (0x2058, 0x205c):
            c, entry, path, calls = fixture()
            c.pe.imports[addr] = ('MSVCP71.dll', 'other')
            with self.assertRaises(ValueError):
                camera._site(c, entry, path, calls)


class Proposal(unittest.TestCase):
    text = (camera._PREFIX+'\nnamespace dice { namespace hfe {\n'+camera._METHOD+'\n} }\n').encode()

    def test_replace_preserves_lines_and_is_idempotent(self):
        with patch.object(camera, '_verify', return_value=751) as verify:
            result = camera.replace(None, self.text)
            self.assertEqual(result.count(b'\n'), self.text.count(b'\n'))
            self.assertNotIn(b'msg[320]', result)
            self.assertIn(b'#include "../../Core/Debug.h"', result)
            self.assertIn(b'if (assertionsEnabled)', result)
            self.assertIn(b'Debug(DebugTypeAssert, __FILE__, __LINE__, "0") // BF2_r.exe line 751', result)
            self.assertIn(b'<< "bad mode (" << value', result)
            self.assertIn(b'<< ") in camera stream";', result)
            self.assertEqual(camera.replace(None, result), result)
            verify.assert_called_once()

    def test_unrelated_or_edited_source_is_preserved(self):
        with patch.object(camera, '_verify') as verify:
            for data in (self.text+self.text, self.text.replace(b'49840', b'49841'),
                         self.text.replace(b'namespace dice', b'namespace other'),
                         self.text.replace(b'case 0:', b'case 2:'),
                         self.text.replace(b'X87Compat', b'Other'),
                         self.text.replace(b'(void)msg;', b'consume(msg);')):
                self.assertEqual(camera.replace(None, data), data)
            verify.assert_not_called()
        with patch.object(camera, '_verify', side_effect=ValueError('bad evidence')):
            self.assertEqual(camera.replace(None, self.text), self.text)

    def test_partial_upgrade_accounts_for_the_new_dependency_only_on_valid_evidence(self):
        from types import SimpleNamespace
        cfg = SimpleNamespace(original_folder=None)
        header = 'src/Core/Debug.h'
        live = {header: b'checked'}
        with patch.object(camera, '_verify', return_value=751):
            self.assertEqual(camera.upgrade(cfg, self.text, {}), (self.text, set()))
            result, extra = camera.upgrade(cfg, self.text, live)
            self.assertEqual(extra, {header})
            self.assertIn(b'// BF2_r.exe line 751', result)
            self.assertEqual(camera.upgrade(cfg, result, live), (result, set()))
        with patch.object(camera, '_verify', side_effect=ValueError('bad evidence')):
            self.assertEqual(camera.upgrade(cfg, self.text, live), (self.text, set()))
