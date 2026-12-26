"""Exercise shared owner proposals with synthetic queue and production bytes."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match_fixtures import Writer
from recon import (auto_owners, auto_partial, auto_plan, auto_reconcile as rec, auto_refill,
                   auto_schedule, auto_slots, build)
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest
from test_auto_headers import header
import test_auto_startup as events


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


class StreamConsumers(unittest.TestCase):
    stream = rec.serial.STREAM
    recorder = 'src/Game/DemoRecorder/DemoRecorder.cpp'
    event = 'src/Game/GameEvents/ChangeSquadNameEvent.cpp'
    queued = header('''namespace dice {
namespace hfe {
namespace io {
class BitStream
{
public:
    unsigned char* m_buffer;
    unsigned int m_readBitPos;
    unsigned int m_bitPos;
    unsigned int m_highWaterBits;
    bool m_error;
    int m_errorCode;
    int m_readWriteSwitch;
    unsigned int getBitPosition() const;
    void setBuffer(unsigned char* data, unsigned int size);
    void resetPositions()
    {
        m_bitPos = 0;
        m_highWaterBits = 0;
    }
    unsigned char* getBuffer() const { return m_buffer; }
    bool skipBits(unsigned int count);
    void unrelated();
};
}
}
}''')
    buffer_use = (b's->setBuffer(data, n); s->resetPositions();\n'
                  b'send(s->getBuffer(), s->m_highWaterBits);')

    def setUp(self):
        self.enterContext(patch.object(rec.serial, '_STREAM_SHA', pin(self.queued)))
        self.base = rec.serial._stream_header(self.queued)

    def stage(self, path, code, current, queued=None):
        inputs = {path: code, self.stream: self.queued if queued is None else queued}
        live = {self.stream: current}
        before = inputs.copy(), live.copy()
        files, extra, overlay = rec.prepare(path, inputs, live, dedicated=True)
        self.assertEqual((inputs, live), before)
        self.assertEqual(files[path], code)
        self.assertFalse(extra)
        if not overlay['conflicts']:
            self.assertEqual(files[self.stream], (live | overlay['changes'])[self.stream])
        return overlay

    def test_two_owners_extend_the_same_checked_stream_in_either_order(self):
        # The shared subset dropped different public operations from each file.
        current = self.stage(PATH, b's->setError(4);', self.base)['changes'][self.stream]
        skip = (self.event, b'stream->skipBits(n); // s->getBuffer()\n')
        buffers = (self.recorder, self.buffer_use+b'\nconst char* label = "s.skipBits(n)";')
        one = self.stage(*skip, current)['changes'][self.stream]
        self.assertIn(b'bool skipBits(unsigned int count);', one)
        self.assertNotIn(b'getBuffer()', one)
        other = self.stage(*buffers, current)['changes'][self.stream]
        self.assertNotIn(b'skipBits', other)
        self.assertIn(b'void setBuffer(unsigned char* data, unsigned int size);', other)
        self.assertIn(b'void resetPositions()\n    {\n        m_bitPos = 0;\n        m_highWaterBits = 0;\n    }', other)
        self.assertIn(b'unsigned char* getBuffer() const { return m_buffer; }', other)
        self.assertIn(b'public:\n    unsigned int m_highWaterBits;\nprivate:\n    bool m_error;', other)
        both = self.stage(*skip, other)['changes'][self.stream]
        self.assertEqual(both, self.stage(*buffers, one)['changes'][self.stream])
        initial = self.stage(*buffers, self.base)['changes'][self.stream]
        self.assertEqual(self.stage(PATH, b's->setError(4);', initial)['changes'][self.stream], other)
        self.assertNotIn(b'unrelated', both)
        self.assertEqual(both.count(b'void setError('), 1)
        for path, code in (skip, buffers, (PATH, b's->hasError();')):
            self.assertEqual(self.stage(path, code, both),
                             dict(changes={}, reused=[self.stream], conflicts={}))
        drift = both.replace(b'm_bitPos = 0;', b'm_bitPos = 1;')
        self.assertIn(self.stream, self.stage(*skip, drift)['conflicts'])
        self.assertIn(self.stream, self.stage(*skip, current, self.queued+b' ')['conflicts'])

    def test_no_invented_stream_api_or_unrelated_visibility_changes(self):
        for old, new in [(b'bool skipBits', b'private:\n    bool skipBits'),
                         (b'bool skipBits', b'bool skipOther'),
                         (b'bool skipBits', b'virtual bool skipBits'),
                         (b'namespace io', b'namespace unrelated')]:
            changed = self.queued.replace(old, new)
            with self.subTest(new=new), patch.object(rec.serial, '_STREAM_SHA', pin(changed)):
                result = self.stage(self.event, b's->skipBits(n);', self.base, changed)
                self.assertIn(self.stream, result['conflicts'])
                self.assertFalse(result['changes'])
        masked = b'// s->resetPositions();\nconst char* name = "s->m_highWaterBits";'
        self.assertEqual(self.stage(self.recorder, masked, self.base)['reused'], [self.stream])
        self.assertEqual(self.stage(PATH, self.buffer_use, self.base)['reused'], [self.stream])
        private = self.queued.replace(b'public:', b'private:', 1)
        with patch.object(rec.serial, '_STREAM_SHA', pin(private)):
            result = self.stage(self.recorder, b'n = s->m_highWaterBits;', self.base, private)
            self.assertIn(self.stream, result['conflicts'])

    def test_subset_shortcut_cannot_expose_an_unavailable_member(self):
        queued = self.queued.replace(b'    unsigned int m_highWaterBits;', b'')
        inputs = {self.recorder: self.buffer_use, self.recorder[:-4]+'.h': header('class Recorder {};'),
                  self.stream: queued, 'src/Math/Quat.h': b'', 'src/Math/Vec3.h': b'',
                  'src/Platform/X87Compat.h': b''}
        with patch.object(rec.serial, '_STREAM_SHA', pin(queued)):
            live = {self.stream: rec.serial._stream_header(queued)}
            _, _, overlay = rec.prepare(self.recorder, inputs, live, dedicated=True)
            self.assertIn(self.stream, overlay['conflicts'])
            self.assertNotIn(self.stream, overlay['reused'])
            self.assertNotIn(self.stream, overlay['changes'])


class EventReplay(unittest.TestCase):
    def prepare(self, *, constructor=True, getter_binding=1):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        image, report, _ = events.fixture()
        self.enterContext(patch.object(rec.serial, 'PROGRAM_SHA', pin(image.data)))
        atomic_bytes(root/'original', image.data)
        key = build.record_key(image.file_record(1))
        self.view = SimpleNamespace(root=root, original=lambda _: root/'original', pool_unit=key)
        folder = auto_plan.folder(self.view)
        self.obj = root/'cache/comparison'/auto_plan.PROGRAM/'objects'/key.replace(':', '-')/'sample'
        obj = Writer(1)
        section = obj.section('.text', b'\xc3'*3, flags=6)
        obj.symbol('TestEvent.cpp', kind=4, binding=0, section=0xfff1)
        obj.symbol(events.GETTER, 0, 1, binding=getter_binding, section=section)
        for i in (1, 2):
            obj.symbol(f'_ZN4dice3hfe9TestEventC{i}Ei', i, 1, section=section)
        data = obj.build()
        atomic_bytes(self.obj/'unit.o', data)
        methods = {'5:41': 'known', '5:42': 'ready', '5:43': 'read', '5:44': 'write'}
        prototypes = {sid: f'dice::hfe::TestEvent::{name}() const' for sid, name in methods.items()}
        declarations = ''.join(f'    bool {name}() const;\n' for name in methods.values())
        definitions = ''.join(f'bool TestEvent::{name}() const {{ return true; }}\n' for name in methods.values())
        text, slots, rejected = auto_slots.map_slots(
            events.TEXT.decode().replace('int TestEvent::getType', definitions+'int TestEvent::getType'), prototypes)
        self.assertFalse(rejected)
        decl = events.DECL.replace(b'};', declarations.encode()+b'};')
        if not constructor:
            decl = decl.replace(b'TestEvent(int x);', b'TestEvent(int value);')
        self.files = {events.SRC: text.encode(), events.HEADER: decl}
        for name, contents in self.files.items():
            atomic_bytes(folder/'current'/name, contents)
        deps = build.dependency_hashes(folder/'current', ['/checkout/'+p for p in self.files])
        row = dict(state='different', dependencies=deps, object_sha256=pin(data), source_sha256=pin(text.encode()))
        atomic_json(self.obj/'receipt.json', dict(source=row['source_sha256'], dependencies=deps, sha256=pin(data)))
        spec = dict(kit='fixture', compiler='fixture', options=['-DDEDICATED=1'], includes=['src'])
        profile = dict(program=auto_plan.PROGRAM, program_sha256=pin(image.data), judge_sha256=build.judge_hash(),
                       spec=spec, kit='fixture', language='c++', identity={})
        unit = dict(source=events.SRC, kind='source', name='TestEvent.cpp', option_set='test', bodies=slots)
        desc = dict(version=1, defaults={}, option_sets=dict(test=spec), units={key: unit})
        items = {s: dict(unit=key, symbol=s, prototype=p, size=1) for s, p in prototypes.items()}
        plan = dict(units={key: events.SRC}, profile=profile, description=desc, pilot=[], remainder=list(items.values()))
        rows = {sid: dict(row) for sid in slots}
        rows['5:41']['state'] = 'exact'
        base = dict(plan=digest(plan), results=rows)
        parked = {sid: dict(status='parked', runs=[]) for sid in ('5:43', '5:44')}
        state = dict(baseline=digest(base), snapshot=digest(base), files=auto_owners.hashes(self.files), finished=parked)
        for name, record in [('plan.json', plan), ('baseline.json', base), ('run.json', state),
                             ('checks/'+digest(base)+'.json', base), ('current/'+auto_owners.MAPPING, desc)]:
            atomic_json(folder/name, record)
        self.owner = auto_owners.Owner(self.view, state, plan, key, items, rows)
        installed = events.startup.propose(image, events.SRC, self.files, self.files, report)
        partial = {s: 'different' for s in slots if s != '5:41'}
        installed[events.SRC] = auto_partial.mark(installed[events.SRC].decode(), key, slots, partial).encode()
        self.live = installed
        self.desc = dict(desc, units={key: dict(unit, partial=partial)})

    def test_replay_installed_getter_and_constructor_for_scheduling_and_owner(self):
        self.prepare()
        owner = self.owner
        profile = owner.plan['profile']
        policy = auto_schedule.Policy(SimpleNamespace(root=self.view.root, original=self.view.original), profile)
        policy.scope, policy.partial, policy.mapped = owner.plan['units'], self.desc['units'], {}
        policy.sources = self.live
        policy.direct = {'5:42': frozenset()}
        policy.graph = {'5:42': dict(ghidra=False, truncated=False, callers=0, callees=0, indirect=0, unresolved=0)}
        queue = auto_schedule.Queue(self.view, owner.plan, owner.state, policy)
        self.assertFalse(queue.ready)
        self.assertEqual(auto_refill.replenish(policy, [queue]), {'5:42': owner.key}, queue.deferred)
        self.assertEqual([(r['symbol'], r['unresolved']) for r in queue.ready], [('5:42', 0)])
        self.assertFalse(queue.retries)
        changes, _, reused = owner.proposal(self.live, self.desc, profile, policy.scope)
        self.assertEqual(reused, [events.HEADER])
        self.assertEqual(set(changes), {events.SRC})
        self.assertIn(b'const int GETest = 15;', changes[events.SRC])
        self.assertNotIn(b'namespace {', changes[events.SRC])
        self.assertNotIn(b'TestEvent::getType', changes[events.SRC])
        self.assertNotIn(b'TestEvent::TestEvent', changes[events.SRC])
        self.assertIn(b'/* recon:slot_5_42 */ { return true; }', changes[events.SRC])
        owner.verify()

    def test_getter_only_keeps_the_separate_constructor_and_rechecks_the_receipt(self):
        self.prepare(constructor=False)

        def replay():
            return rec.prepare(events.SRC, self.files, self.live, config=self.view, dedicated=True)

        files, _, overlay = replay()
        self.assertEqual(overlay, dict(changes={}, reused=[events.HEADER], conflicts={}))
        self.assertIn(b'TestEvent::TestEvent', files[events.SRC])
        self.assertNotIn(b'TestEvent::getType', files[events.SRC])
        for path in (self.obj/'unit.o', self.obj/'receipt.json', self.view.root/'original',
                     auto_plan.folder(self.view)/'current'/events.SRC):
            with self.subTest(path=path):
                data = path.read_bytes()
                path.write_bytes(data+b'x')
                files, _, overlay = replay()
                self.assertIn(events.HEADER, overlay['conflicts'])
                self.assertEqual(files, self.files)
                path.write_bytes(data)

    def test_matching_header_alone_cannot_replace_the_getter_binding_evidence(self):
        self.prepare(getter_binding=2)
        files, _, overlay = rec.prepare(events.SRC, self.files, self.live, config=self.view, dedicated=True)
        self.assertIn(events.HEADER, overlay['conflicts'])
        self.assertEqual(files, self.files)

    def test_changed_header_or_missing_object_keeps_the_conflict(self):
        self.prepare()

        def blocked(live):
            _, _, overlay = rec.prepare(events.SRC, self.files, live, config=self.view, dedicated=True)
            self.assertIn(events.HEADER, overlay['conflicts'])

        original = self.live[events.HEADER]
        for change in (original.replace(b'value(x)', b'value(0)'), original.replace(b'GETest', b'GEOther'),
                       original.replace(b'virtual int', b'virtual bool'), original+b'\n'):
            blocked(self.live | {events.HEADER: change})
        (self.obj/'unit.o').unlink()
        blocked(self.live)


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

    def test_file_interface_replaces_lost_vector_include_without_shifting_lines(self):
        stream = 'src/IO/Stream/IStream.h'
        fs = rec._FILE_SYSTEM
        full = header('#include <vector>\nstruct Stream {};', 'STREAM_H')
        narrow = header('struct Stream {};', 'STREAM_H')
        original = header('\n#include "../Stream/IStream.h"\nstruct Files { std::vector<int> items; };', 'FILES_H')
        files = {PATH: b'', stream: full, fs: original}
        live = {stream: narrow, fs: original}
        with (patch.dict(rec._NARROW, {stream: (pin(full), pin(narrow))}),
              patch.object(rec, '_FILE_SYSTEM_SHA', pin(original))):
            result = proposal(files, live)
            self.assertEqual(list(result['changes']), [fs])
            fixed = result['changes'][fs]
            self.assertEqual(fixed, original.replace(b'\n\n#include', b'\n#include <vector>\n#include'))
            self.assertEqual(fixed.count(b'\n'), original.count(b'\n'))
            self.assertEqual(proposal(files, live | {fs: fixed}),
                             dict(changes={}, reused=sorted(live), conflicts={}))
            self.assertFalse(proposal(files, live | {stream: full})['changes'])
            self.assertIn(fs, proposal(files, live | {fs: original.replace(b'items', b'other')})['conflicts'])
            self.assertIn(fs, proposal(files | {fs: original.replace(b'items', b'other')}, live)['conflicts'])

    def test_smaller_installed_interface_only_with_both_known_hashes(self):
        path = 'src/IO/Stream/IStream.h'
        broad = header('struct Stream { int read(); int readString(); };')
        narrow = header('struct Stream { int read(); };')
        with patch.dict(rec._NARROW, {path: (pin(broad), pin(narrow))}):
            self.assertEqual(proposal({PATH: b'', path: broad}, {path: narrow})['reused'], [path])
            for new, old in [(broad+b' ', narrow), (broad, narrow+b' ')]:
                self.assertIn(path, proposal({PATH: b'', path: new}, {path: old})['conflicts'])

    def test_input_projection_drops_only_the_device_base_from_the_owner_dependencies(self):
        inputs, base = 'src/IO/Input/Input.h', 'src/Core/IBase.h'
        sibling = 'src/Game/Example.h'
        broad = header('#include "../../Core/IBase.h"\nstruct Device : IBase {};\nenum InputMap {};', 'INPUT_H')
        narrow = header('enum InputMap {};', 'INPUT_H')
        live = {inputs: narrow, base: header('struct IBase {};', 'IBASE_H')}
        queue = {PATH: b'#include "Example.h"\n', inputs: broad, base: live[base],
                 sibling: header('#include "../IO/Input/Input.h"\nstruct Example { InputMap key; };')}
        before = queue.copy(), live.copy()
        with patch.dict(rec._NARROW, {inputs: (pin(broad), pin(narrow))}):
            files, extra, overlay = rec.prepare(PATH, queue, live, dedicated=True)
            self.assertEqual(files, {PATH: queue[PATH], sibling: queue[sibling], inputs: narrow})
            self.assertFalse(extra)
            self.assertEqual(overlay, dict(changes={sibling: queue[sibling]}, reused=[inputs], conflicts={}))
            self.assertEqual(proposal(queue, live | overlay['changes']),
                             dict(changes={}, reused=sorted([sibling, inputs]), conflicts={}))
            self.assertEqual((queue, live), before)

            # Another include path still needs the base, even through a sibling.
            for consumer in (PATH, sibling):
                shared = queue | {consumer: b'#include "../Core/IBase.h"\n'+queue[consumer]}
                self.assertIn(base, proposal(shared, live)['reused'])
            ambiguous = queue | {PATH: queue[PATH]+b'#include "Core/IBase.h"\n',
                                 'src/Game/Core/IBase.h': header('struct Local {};', 'LOCAL_H')}
            self.assertIn(base, proposal(ambiguous, live)['reused'])
            unrelated = 'src/Other.h'
            self.assertIn(unrelated, proposal(queue | {unrelated: header('int other;')}, live)['changes'])
            for changed, installed in [(broad+b' ', narrow), (broad, narrow+b' ')]:
                result = proposal(queue | {inputs: changed}, live | {inputs: installed})
                self.assertIn(inputs, result['conflicts'])
                self.assertIn(base, result['reused'])
            self.assertIn(base, proposal(queue, live | {base: header('struct Other {};')})['conflicts'])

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
