"""One private shared-header proposal must preserve every measured consumer."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import (auto, auto_reconcile as rec, auto_serialization as serial, auto_slots, auto_stream_header as stream,
                   comparison, stream_tree)
from recon.config import ReconError
from test_auto_headers import header
import test_auto_inline_retry


DEBUG = serial.DEBUG
PATH = 'src/Game/Example.cpp'
OLD, NEW = rec._STREAM_INSERTION


def pin(data):
    return sha256(data).hexdigest()


class Reconcile(unittest.TestCase):
    def setUp(self):
        self.base = header('enum DebugType { DebugTypeAssert = 3 };\nstruct Debug {\n    ~Debug();\n};\n'
                           +stream_tree.ASSERT_MACRO)
        self.enterContext(patch.object(serial, '_DEBUG_SHA', pin(self.base)))
        self.short = rec._debug_views({DEBUG: self.base}, ranged=True)[1]
        self.long = self.short.replace(b'const T& value', b'const T& v').replace(b'<< value;', b'<< v;')+b'\n'
        self.new = self.short.replace(OLD, NEW)
        self.full = self.long.replace(OLD.replace(b'value', b'v'), NEW.replace(b'value', b'v'))
        for attr, data in [('LONG', self.long), ('SHORT', self.short), ('STREAM_LONG', self.full),
                           ('STREAM_SHORT', self.new)]:
            self.enterContext(patch.object(stream, attr, pin(data)))
        self.enterContext(patch.object(rec, '_DEBUG', pin(self.long)))
        self.enterContext(patch.object(stream, '_PAIRS', {
            pin(self.short): (b'value', pin(self.new)), pin(self.long): (b'v', pin(self.full))}))

    def test_single_owner_cannot_replace_shared_stream_interface(self):
        for changed in (self.new, self.full):
            self.assertTrue(stream.joint_required({DEBUG:self.short}, {DEBUG:changed}))
            self.assertFalse(stream.joint_required({DEBUG:self.new}, {DEBUG:changed}))
            self.assertFalse(stream.joint_required({}, {DEBUG:changed}))
        self.assertFalse(stream.joint_required({DEBUG:self.short}, {}))
        self.assertFalse(stream.joint_required({DEBUG:self.short}, {DEBUG:self.short}))

    def test_only_the_two_pinned_pairs_can_change(self):
        for old, new in ((self.short, self.new), (self.long, self.full)):
            self.assertEqual(stream.corrected(old), new)
            self.assertEqual(new.count(b'\n'), old.count(b'\n'))
            self.assertIsNone(stream.corrected(old+b' '))
            self.assertIsNone(stream.corrected(new))
            with patch.dict(stream._PAIRS, {pin(old): (b'value', pin(old))}):
                self.assertIsNone(stream.corrected(old))

    def test_all_known_pairs_reconcile_and_never_undo_a_live_change(self):
        for current in (self.short, self.new):
            for queued in (self.short, self.new, self.long, self.full):
                files, _, result = rec.prepare(PATH, {PATH: b'', DEBUG: queued}, {DEBUG: current}, dedicated=True)
                expected = self.new if current == self.new or queued in (self.new, self.full) else self.short
                self.assertFalse(result['conflicts'])
                self.assertEqual(files[DEBUG], expected)
                self.assertEqual(files[DEBUG].count(stream_tree.ASSERT_MACRO.encode()), 1)
                self.assertEqual(result['changes'], {DEBUG: expected} if current != expected else {})

    def test_other_header_edits_still_block(self):
        for draft, live in ((self.full.replace(b'BF_ASSERT', b'OTHER'), self.new),
                            (self.full, self.new.replace(b'7 = 7', b'7 = 9'))):
            _, _, result = rec.prepare(PATH, {PATH: b'', DEBUG: draft}, {DEBUG: live}, dedicated=True)
            self.assertIn(DEBUG, result['conflicts'])


class StreamTrial(unittest.TestCase):
    def setUp(self):
        fixture = self.fixture = test_auto_inline_retry.GetterReplay()
        self.addCleanup(fixture.doCleanups)
        old = fixture.installed = fixture.declaration = header(OLD.decode())
        self.enterContext(patch.object(stream, '_PAIRS', {pin(old): (b'value', pin(header(NEW.decode())))}))
        self.enterContext(patch.object(stream, 'SHORT', pin(old)))
        fixture.header = DEBUG
        slots = auto_slots.map_slots

        def chain(text, prototypes):
            return slots(text.replace('pending() {', 'pending() { Debug(6) << name << count;'), prototypes)

        build = fixture.compiler
        self.match = True

        def compile_step(config, kit, command, work):
            response = build(config, kit, command, work)
            if '-c' in command and NEW in (config.root/DEBUG).read_bytes() and self.match:
                target = work/'unit.o'
                data = target.read_bytes()
                before = bytes([1, fixture.sibling, 4])
                self.assertEqual(data.count(before), 1)
                target.write_bytes(data.replace(before, bytes([1, fixture.sibling, 3])))
            return response

        fixture.compiler = compile_step
        with patch.object(auto_slots, 'map_slots', chain):
            fixture.prepare()
        self.q = fixture.q

    def trials(self, limit=1):
        return stream.run([self.q], self.fixture.image, limit)

    def test_private_replay_and_second_comparison(self):
        self.assertEqual(self.trials(0), [])
        trial, = self.trials()
        self.assertEqual((trial['status'], trial['symbols']), ('accepted', ['3:4']))
        self.assertEqual(self.fixture.measure.call_count, 3)
        for call in self.fixture.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            self.assertEqual(call.kwargs['replacements'], {DEBUG: header(NEW.decode())})
        self.assertEqual(self.q.rows['3:4']['state'], 'exact')
        self.assertEqual(comparison.source_inputs(self.q.view.root), self.q.policy.live)
        self.assertEqual(auto.read(self.q.root/'run.json'), self.q.state)
        self.assertFalse(self.trials())

    def test_no_gain_is_recorded_once(self):
        self.match = False
        original = self.q.state['snapshot']
        result, = self.trials()
        self.assertIn('no new exact', result['reason'])
        self.assertFalse(self.trials())
        self.assertEqual(self.fixture.measure.call_count, 1)
        self.assertEqual(self.q.state['snapshot'], original)

    def test_sibling_regression_blocks_header(self):
        self.fixture.sibling = 9
        original = self.q.state['snapshot']
        result, = self.trials()
        self.assertIn('lost verified evidence', result['reason'])
        self.assertEqual(self.q.state['snapshot'], original)
        self.assertEqual((self.fixture.tree/DEBUG).read_bytes(), self.fixture.declaration)

    def test_reject_stale_checkpoint(self):
        (self.q.root/'run.json').write_bytes(b'{}')
        with self.assertRaisesRegex(ReconError, 'changed shared header trial inputs'):
            self.trials()

    def test_skips_busy_mapped_or_experimental_owners(self):
        for table in (self.q.policy.partial, self.q.policy.mapped):
            with patch.dict(table, {self.fixture.key: {}}):
                self.assertEqual(self.trials(), [])
        with patch.dict(self.q.plan, {'experiments': {self.fixture.key: {}}}):
            self.assertEqual(self.trials(), [])
        with patch.dict(self.q.state, {'pending_type': {}}):
            self.assertEqual(self.trials(), [])
        with patch.object(auto, 'paused', return_value=True):
            self.assertEqual(self.trials(), [])
        self.fixture.measure.assert_not_called()
