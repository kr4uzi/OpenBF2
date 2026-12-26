"""One reviewed scratch is separate from matching state, even for a zero score."""
import base64
from contextlib import redirect_stdout, redirect_stderr
from hashlib import sha256
import io
import json
from pathlib import Path
import struct
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import scratch, retail, auto_slots


SID = '33:1'
TARGET = dict(name='?read@Test@a@@QBEHXZ', prototype='a::Test::read() const',
              size=4, code=b'ABCD', header='dir/Test.h')
CPP = b'''#include "not-published.h"
namespace a {
int Test::other() { return 3838; }
int Test::read() const { return value; }
}'''


def encoded(code):
    # A single i386 COFF section with one byte of assembler padding.
    obj = bytearray(60)
    struct.pack_into('<HH', obj, 0, 0x14c, 1)
    obj[20:25] = b'.text'
    struct.pack_into('<II', obj, 36, len(code), len(obj))
    return base64.b64encode(obj+code).decode()


class Scratch(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.cfg = SimpleNamespace(root=self.root)
        self.enterContext(patch.object(scratch.scratch_target, 'targets', return_value={SID: TARGET}))
        self.request = scratch.demo()
        self.stamp, self.folder = scratch.save(self.root, self.request)
        self.created = dict(self.request, slug='s99', claim_token='secret?+&', score=2, max_score=6)
        self.reply = dict(left_object=encoded(bytes.fromhex('8b44240403c0c390')), success=True,
                          compiler_output='', diff_output=dict(current_score=0, max_score=9))

    def test_selects_one_method_with_only_explicit_context(self):
        source = self.root/'Test.cpp'
        source.write_bytes(CPP)
        context = self.root/'Test.h'
        context.write_text('namespace a { class Test { int value; public: int read() const; }; }')
        result = scratch.prepare(self.cfg, SID, source, context)
        self.assertIn('namespace a', result['source_code'])
        self.assertIn('return value;', result['source_code'])
        self.assertEqual(result['context'], context.read_text())
        self.assertNotRegex(json.dumps(result), 'other|3838|not-published|recon:|slot_|rva')
        self.assertEqual(result['compiler'], 'msvc7.1')
        self.assertEqual(result['platform'], 'win32')
        self.assertIn('"?read@Test@a@@QBEHXZ":', result['target_asm'])
        self.assertIn('0x41, 0x42, 0x43, 0x44', result['target_asm'])
        self.assertEqual(result['diff_label'], TARGET['name'])

    def test_reference_is_explicit_and_scoped(self):
        with patch.object(scratch.type_inventory, 'headers', return_value=('pin', {'dir/Test.cpp':CPP})) as blobs:
            request = scratch.prepare(self.cfg, SID, reference=True)
            blobs.assert_called_once_with(self.cfg, sources=['dir/Test.cpp'])
            self.assertNotIn('3838', request['source_code'])
            self.assertEqual(request['context'], '')

    def test_installed_method_must_have_the_selected_body(self):
        src = self.root/'src/Test.cpp'
        src.parent.mkdir()
        marked, slots, _ = auto_slots.map_slots(CPP.decode(), {SID:TARGET['prototype']})
        src.write_text(marked)
        build = self.root/'targets'/retail.LINUX/'build.json'
        build.parent.mkdir(parents=True)
        build.write_text(json.dumps(dict(units={'one':dict(source='src/Test.cpp', bodies=slots)})))
        self.assertIn('return value;', scratch.prepare(self.cfg, SID)['source_code'])
        # Move the slot to an unrelated method.
        src.write_text(auto_slots.map_slots(CPP.decode(), {SID:'a::Test::other()'})[0])
        with self.assertRaises(ValueError):
            scratch.prepare(self.cfg, SID)

    def test_rejects_bad_source_label_or_selection(self):
        source = self.root/'Test.cpp'
        source.write_text('int Test::other() { return 0; }')
        with self.assertRaises(ValueError):
            scratch.prepare(self.cfg, SID, source)
        with self.assertRaises(ValueError):
            scratch.prepare(self.cfg, '../../secret')
        for label in ('label\n.byte 5', '', 'x"'):
            with self.assertRaises(ValueError):
                scratch.payload('name', label, b'x', 'void f() {}')
        self.assertEqual(scratch.payload('name ', 'f', b'x', 'void f() {}')['name'], 'name')

    def test_preview_requires_unchanged_review_digest_and_regular_file(self):
        path = self.folder/'request.json'
        self.assertEqual(sha256(path.read_bytes()).hexdigest(), self.stamp)
        self.assertEqual(json.loads(scratch.reviewed(self.root, self.stamp)[1]), self.request)
        self.assertEqual(path.stat().st_mode & 0o777, 0o600)
        path.write_text('{}')
        with self.assertRaises(ValueError):
            scratch.reviewed(self.root, self.stamp)
        with self.assertRaises(ValueError):
            scratch.save(self.root, self.request)
        path.unlink()
        elsewhere = self.root/'elsewhere'
        elsewhere.write_text(scratch.dumps(self.request))
        path.symlink_to(elsewhere)
        with self.assertRaises(ValueError):
            scratch.reviewed(self.root, self.stamp)
        with self.assertRaises(ValueError):
            scratch.reviewed(self.root, '../secret')

    def test_created_preserves_private_claim_and_refuses_duplicate(self):
        link = scratch.created(self.root, self.stamp, json.dumps(self.created).encode())
        self.assertEqual(link, 'https://decomp.me/scratch/s99')
        private = self.folder/'claim.url'
        self.assertEqual(private.stat().st_mode & 0o777, 0o600)
        self.assertEqual(private.read_text().strip(), link+'/claim?token=secret%3F%2B%26')
        self.assertNotIn('secret', (self.folder/'created.json').read_text())
        with self.assertRaises(ValueError):
            scratch.created(self.root, self.stamp, json.dumps(dict(self.created, slug='other')).encode())
        with (patch.object(Path, 'cwd', return_value=self.root), redirect_stdout(io.StringIO()),
              redirect_stderr(io.StringIO()), self.assertRaises(SystemExit)):
            scratch.main(['request', self.stamp])

    def test_rejects_unrelated_or_malformed_replies(self):
        for change in (dict(source_code='other'), dict(platform='other'), dict(compiler='other'),
                       dict(slug='../wrong'), dict(score=True), dict(claim_token=None)):
            with self.subTest(change=change), self.assertRaises(ValueError):
                scratch.created(self.root, self.stamp, json.dumps(dict(self.created, **change)).encode())
        self.assertFalse((self.folder/'claim.url').exists())
        for data in (b'[]', b'{}', b'{'*(scratch._MAX_REPLY+1)):
            with self.assertRaises(ValueError):
                scratch.created(self.root, self.stamp, data)

    def test_compile_response_is_advisory_and_checks_target(self):
        scratch.created(self.root, self.stamp, json.dumps(self.created).encode())
        def score(**changes):
            return scratch.advisory(self.root, self.stamp, json.dumps(dict(self.reply, **changes)).encode())
        self.assertEqual(score(), dict(advisory=True, slug='s99', success=True, score=0, max_score=9))
        failed = score(success=False, diff_output=None, compiler_output='missing type')
        self.assertFalse(failed['success'])
        self.assertNotIn('score', failed)
        for obj in ('!', '', encoded(b'wrong'), encoded(bytes.fromhex('8b44240403c0c39090'))):
            with self.assertRaises(ValueError):
                score(left_object=obj)
        for name in ('src', 'state', 'results'):
            self.assertFalse((self.root/name).exists())
