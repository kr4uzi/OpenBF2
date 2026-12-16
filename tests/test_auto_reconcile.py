"""Exercise shared owner proposals with synthetic queue and production bytes."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import auto_reconcile as rec
from recon.config import ReconError
from test_auto_headers import header


PATH = 'src/Game/Example.cpp'
INTERFACE = 'src/Game/Objects/IObject.h'
IMPL = 'src/Game/Objects/Object.h'
ENUM = 'src/Game/Enums/UpdateFreqencyType.h'
BLOCK = ('#ifndef PROBE_ENUM_UpdateFreqencyType\n#define PROBE_ENUM_UpdateFreqencyType\n'
         'enum UpdateFreqencyType { UpdateFreqencyType_UNRECOVERED = 0 };\n#endif')
OBJECT = ('namespace dice {\nnamespace hfe {\nnamespace world {\n'+BLOCK+'\n}\n}\n}')


def pin(data):
    return sha256(data).hexdigest()


def proposal(files, live):
    return rec.prepare(PATH, files, live, dedicated=True)[2]


class SharedDeclarations(unittest.TestCase):
    def test_one_shared_type_without_fabricated_values_and_replay(self):
        files = {PATH: b'', INTERFACE: header(OBJECT, 'INTERFACE_H'), IMPL: header(OBJECT, 'OBJECT_H')}
        before = files.copy()
        overlay = proposal(files, {})
        self.assertEqual(files, before)
        self.assertEqual(overlay['conflicts'], {})
        changes = overlay['changes']
        self.assertEqual(changes.keys(), {INTERFACE, IMPL, ENUM})
        for name in (INTERFACE, IMPL):
            self.assertIn(b'#include "../Enums/UpdateFreqencyType.h"', changes[name])
        self.assertIn(b'enum UpdateFreqencyType {};', changes[ENUM])
        self.assertIn(b'unknown', changes[ENUM])
        self.assertNotIn(b'_UNRECOVERED', b''.join(changes.values()))
        self.assertEqual(proposal(files, changes), dict(changes={}, conflicts={}, reused=sorted(changes)))
        conflict = changes | {ENUM: changes[ENUM].replace(b'{}', b'{ First }')}
        self.assertIn(ENUM, proposal(files, conflict)['conflicts'])
        live = {ENUM: pin(changes[ENUM])}
        self.assertEqual(rec.pins({PATH}, live), {})
        self.assertEqual(rec.pins({INTERFACE}, live)[ENUM], live[ENUM])

    def test_no_extra_preprocessor_tolerance_or_unconfirmed_values(self):
        for bad in (OBJECT.replace('world', 'other'), OBJECT.replace('= 0', '= 2'),
                    OBJECT.replace('UpdateFreqencyType', 'Other'), OBJECT+'\n'+BLOCK):
            with self.assertRaises(ReconError):
                proposal({PATH: b'', INTERFACE: header(bad)}, {})
        with self.assertRaises(ReconError):
            proposal({PATH: b'return UpdateFreqencyType_UNRECOVERED;', INTERFACE: header(OBJECT)}, {})
        for bad in (OBJECT+'\n#define FLAG 1', OBJECT+'\n#if X\n#endif'):
            self.assertIn(INTERFACE, proposal({PATH: b'', INTERFACE: header(bad)}, {})['conflicts'])

    def test_only_referenced_identifiers_in_pinned_registry(self):
        path = 'src/'+rec.stream_tree.IDS
        ids = header('namespace a { const int Existing = 2; extern const int Used; extern const int Other; }')
        files = {PATH: b'return a::Used; // Other\nconst char* label = "Other";', path: ids}
        live = {path: header('namespace a { const int Existing = 2; }')}
        with patch.dict(rec.stream_tree.PINS, {rec.stream_tree.IDS: pin(ids)}):
            result = proposal(files, live)['changes'][path]
            self.assertIn(b'Existing', result)
            self.assertIn(b'Used', result)
            self.assertNotIn(b'Other', result)
            with self.assertRaises(ReconError):
                proposal(files, {path: live[path].replace(b'2', b'1')})
        with patch.dict(rec.stream_tree.PINS, {}, clear=True):
            self.assertIn(b'Other', proposal(files, live)['changes'][path])
            self.assertEqual(proposal({PATH: b''}, {})['changes'], {})

    def test_smaller_installed_interface_only_with_both_known_hashes(self):
        path = 'src/IO/Stream/IStream.h'
        broad = header('struct Stream { int read(); int readString(); };')
        narrow = header('struct Stream { int read(); };')
        with patch.dict(rec._NARROW, {path: (pin(broad), pin(narrow))}):
            self.assertEqual(proposal({PATH: b'', path: broad}, {path: narrow})['reused'], [path])
            for new, old in [(broad+b' ', narrow), (broad, narrow+b' ')]:
                self.assertIn(path, proposal({PATH: b'', path: new}, {path: old})['conflicts'])

    def test_out_of_line_event_destructor_reuses_only_the_checked_pair(self):
        path = 'src/Game/Common/GameEvent.h'
        self.assertIn(path, rec._NARROW)
        body = header('class GameEvent { public: virtual ~GameEvent() {} virtual void executeClient(); };')
        declaration = body.replace(b'() {}', b'();')
        live = {path: declaration}
        with patch.dict(rec._OUT_OF_LINE, {path: (pin(body), pin(declaration))}):
            dep = dict(path='/checkout/'+path, sha256=pin(body))
            self.assertTrue(rec.shared_header({'header': dep}, {path: pin(declaration)}))
            self.assertFalse(rec.shared_header({'header': dep}, {path: pin(body)}))
            self.assertFalse(rec.shared_header({'header': dict(dep, sha256='')}, {path: pin(declaration)}))
        with patch.dict(rec._NARROW, {path: (pin(body), pin(declaration))}):
            result = proposal({PATH: b'', path: body}, live)
            self.assertEqual(result, dict(changes={}, conflicts={}, reused=[path]))
            for different in (body.replace(b'void', b'bool'), body.replace(b'Event {', b'Event : public IBase {'),
                              body.replace(b'{}', b'{ release(); }')):
                self.assertIn(path, proposal({PATH: b'', path: different}, live)['conflicts'])
            self.assertIn(path, proposal({PATH: b'', path: body}, {path: declaration.replace(b'void', b'bool')})['conflicts'])

    def test_release_assertion_preserved_exactly_once(self):
        path = rec.serial.DEBUG
        macro = rec.stream_tree.ASSERT_MACRO
        base = header('enum DebugType { DebugTypeAssert = 3 };\nstruct Debug {\n    ~Debug();\n};\n'+macro)
        queued = header('struct Other {};')
        files = {PATH: b'', path: queued}
        with patch.object(rec, '_DEBUG', pin(queued)), patch.object(rec.serial, '_DEBUG_SHA', pin(base)):
            updated = proposal(files, {path: base})['changes'][path]
            self.assertEqual(updated.count(macro.encode()), 1)
            self.assertIn(b'DebugTypeError = 6', updated)
            self.assertIn(b'operator<<', updated)
            self.assertEqual(proposal(files, {path: updated})['reused'], [path])
            use = files | {PATH: b'Debug(DEBUGTYPE_7);'}
            ranged = proposal(use, {path: updated})['changes'][path]
            self.assertIn(b'DEBUGTYPE_7 = 7', ranged)
            self.assertEqual(ranged.count(macro.encode()), 1)
            self.assertEqual(proposal(files, {path: ranged})['reused'], [path])
            self.assertIn(path, proposal(use, {path: ranged.replace(b'= 7', b'= 8')})['conflicts'])
            for bad in (base.replace(b'BF_ASSERT', b'OTHER'), updated.replace(b'= 6', b'= 5')):
                self.assertIn(path, proposal(files, {path: bad})['conflicts'])

    def test_bitstream_extension_prunes_only_unreachable_math_headers(self):
        path = rec.serial.STREAM
        vec, quat = 'src/Math/Vec3.h', 'src/Math/Quat.h'
        queued = header('struct Stream { int read(); };')
        base = header('struct Stream {\n    int getErrorStatus() const;\n};')
        files = {PATH: b'#include "../Math/Vec3.h"\nstream->hasError();', path: queued,
                 vec: header('struct Vec3 {};', 'VEC_H'), quat: header('struct Quat {};', 'QUAT_H')}
        with patch.object(rec.serial, '_STREAM_SHA', pin(queued)), \
                patch.object(rec.serial, '_stream_header', return_value=base):
            changes = proposal(files, {path: base})['changes']
            self.assertEqual(changes.keys(), {path, vec})
            self.assertIn(b'bool hasError()', changes[path])
            self.assertIn(b'void clearError()', changes[path])
            self.assertEqual(proposal(files, changes)['changes'], {})
            use = files | {PATH: b'stream->setError(4);'}
            ranged = changes | proposal(use, changes)['changes']
            self.assertIn(b'void setError(int code)', ranged[path])
            self.assertEqual(proposal(files, ranged)['changes'], {})
            self.assertEqual(proposal(use, ranged)['changes'], {})
            self.assertIn(path, proposal(files | {PATH: b'// x.hasError()'}, {path: base})['reused'])
