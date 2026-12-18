"""Typed event readers use the isolated whole-file comparison and its ordinary limits."""
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import test_auto_reconcile as reconciliation
from match_fixtures import u32
from recon import (auto, auto_event_family as family, auto_issues, auto_plan, auto_schedule,
                   auto_type_events as events, build, comparison, disasm)
from recon.util import atomic_bytes, atomic_json, digest
from test_auto_event_reader import ADDRESS, BODY, METHOD, PATH, TARGET, TEXT
from test_auto_reconcile import pin


class EventFields(unittest.TestCase):
    def queue(self, *, first_width=8, source=TEXT):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        unit, sid = '33:5', '33:7'
        view = SimpleNamespace(root=root, pool_unit=unit)
        folder = auto_plan.folder(view)
        tree = folder/'current'
        stream = events.serial.STREAM
        raw = reconciliation.StreamConsumers.queued.replace(b'    void unrelated();', b'    bool hasError() const;')
        self.enterContext(patch.object(events.serial, '_STREAM_SHA', pin(raw)))
        projection = events.serial._stream_header(raw)
        helpers = projection[projection.index(events._START):projection.index(b'    void readSigned(')]
        self.typed = raw.replace(events._END, helpers+events._END)
        self.enterContext(patch.object(events, '_TYPED', pin(self.typed)))
        base = b'namespace dice { namespace hfe { class GameEvent {}; } }\n'
        header = b'namespace dice { namespace hfe { class CountEvent : public GameEvent {}; } }\n'
        self.enterContext(patch.object(events, '_HEADERS', {pin(base)}))
        for path, data in [(PATH, source.encode()), (PATH[:-4]+'.h', header), (events._BASE, base), (stream, raw)]:
            atomic_bytes(tree/path, data)
        files = comparison.source_inputs(tree)
        deps = build.dependency_hashes(tree, ['/checkout/'+p for p in files])

        instructions, code = [], b''
        for raw in [b'\xb8'+u32(first_width), bytes.fromhex('89442408'), b'\xe8',
                    bytes.fromhex('c7442408')+u32(1), b'\xe8', b'\xc3']:
            if raw == b'\xe8':
                raw += u32(TARGET-ADDRESS-len(code)-5)
            instructions.append(dict(bytes=raw.hex(), offset=len(code)))
            code += raw
        self.symbol = SimpleNamespace(table=33, index=7, name=METHOD, binding=1, kind=2,
                                      value=ADDRESS, section=1, size=len(code))
        self.target = SimpleNamespace(value=TARGET)
        self.image = SimpleNamespace(data=code, symtab=[self.symbol], relocated=lambda *_: False,
                                     section=lambda _: SimpleNamespace(address=ADDRESS), bytes=lambda *_: code,
                                     function={'_ZN4dice3hfe2io9BitStream8readBitsEPvj': self.target}.__getitem__)
        self.enterContext(patch.object(events.serial, 'PROGRAM_SHA', pin(code)))
        profile = dict(program=auto_plan.PROGRAM, program_sha256=pin(code))
        item = dict(unit=unit, symbol=sid, address=ADDRESS, size=len(code),
                    prototype='dice::hfe::CountEvent::deSerialize(dice::hfe::io::BitStream*)')
        self.fn = dict(item, symbol_table=33, symbol_index=7, unit_table=33, unit_index=5, coverage=True,
                       listing=dict(inside_instruction_jumps=[], instructions=instructions))
        self.enterContext(patch.object(disasm, 'open_index'))
        self.enterContext(patch.object(disasm, 'read_function', return_value=self.fn))
        self.slot = self.enterContext(patch.object(family, 'slot', return_value=[{}]*13))
        sibling = dict(unit=unit, symbol='33:8', prototype='dice::hfe::CountEvent::logInfo()', size=7)
        plan = dict(profile=profile, pilot=[], remainder=[item, sibling], units={unit: PATH}, files=files,
                    description=dict(units={unit: dict(bodies={sid: 'slot_33_7'})}))
        row = dict(state='different', percentage=40, dependencies=deps, facts=['prior'], source_sha256=files[PATH])
        rows = {sid: row, '33:8': dict(row, state='exact', percentage=100)}
        snapshot = dict(plan=digest(plan), results=rows)
        state = dict(files=files.copy(), baseline=digest(snapshot), snapshot=digest(snapshot), checked=['baseline'],
                     finished={sid: dict(status='parked', runs=[])})
        for name, value in [('plan', plan), ('baseline', snapshot), ('run', state),
                            ('checks/'+digest(snapshot), snapshot)]:
            atomic_json(folder/(name+'.json'), value)
        policy = SimpleNamespace(config=view, profile=profile, scope=plan['units'], mapped={}, owners=None,
                                 covered={}, evidence={}, index=lambda _: None)
        self.q = auto_schedule.Queue(view, plan, state, policy)
        self.board = auto_issues.Board(policy, [self.q])
        candidate = self.enterContext(patch.object(auto, 'Candidate')).return_value
        candidate.inputs, candidate.source, candidate.source_root = files, PATH, tree
        candidate.record, candidate.task = plan['description']['units'][unit], item
        candidate.body.side_effect = lambda data: comparison.Unit.body(candidate, data)
        self.after = deepcopy(rows)
        self.after[sid].update(state='exact', percentage=100)

        def measure(*args, replacements, **kwargs):
            after = deepcopy(self.after)
            for measured in after.values():
                measured['source_sha256'] = pin(replacements[PATH])
                for path, data in replacements.items():
                    measured['dependencies']['/checkout/'+path]['sha256'] = pin(data)
            return after

        self.measure = self.enterContext(patch.object(auto_plan, 'measure', side_effect=measure))

    def test_parked_reader_uses_only_the_stream_and_replays_every_sibling(self):
        self.queue()
        self.assertEqual(self.board.escalate(self.image, 0), [])
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['status']), (family.READ, 'accepted'))
        self.slot.assert_called_with(self.image, 'CountEvent', 11, self.symbol)
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            edits = call.kwargs['replacements']
            self.assertEqual(edits.keys(), {PATH, events.serial.STREAM})
            self.assertEqual(edits[events.serial.STREAM], self.typed)
            self.assertIn(b'm_count = static_cast<unsigned char>(stream->readUnsigned(8));', edits[PATH])
            self.assertIn(b'm_active = stream->readBool();', edits[PATH])
        self.assertEqual(self.q.state['finished']['33:7']['status'], 'parked')
        self.assertEqual(comparison.source_inputs(self.q.view.root), {})
        self.assertEqual(self.board.escalate(self.image, 1), [])

    def test_regression_rejected_once_and_covered_readers_never_scheduled(self):
        self.queue()
        before = self.q.state['files'].copy()
        with patch.dict(self.q.policy.covered, {'33:7': '33:5'}):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        self.after['33:8']['facts'] = []
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual(trial['status'], 'rejected')
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_called_once()
        self.assertEqual(comparison.source_inputs(self.q.root/'current'), before)

    def test_missing_or_changed_evidence_abstains(self):
        self.queue()
        for obj, key, value in [(self.slot, 'return_value', None), (self.target, 'value', TARGET+1),
                                (events.serial, '_STREAM_SHA', '0'*64), (self.image, 'data', b'changed')]:
            with patch.object(obj, key, value):
                self.assertEqual(self.board.escalate(self.image, 1), [])
        with patch.dict(self.fn['listing']['instructions'][0], bytes='b810000000'):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        with patch.dict(self.fn, unit_index=6):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        atomic_bytes(self.q.root/'current'/PATH, TEXT.encode()+b' ')
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_not_called()

    def test_valid_listing_with_a_different_width_never_reaches_compiler(self):
        self.queue(first_width=16)
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.slot.assert_called_once()
        self.measure.assert_not_called()

    def test_unsupported_body_is_filtered_before_loading_linked_evidence(self):
        self.queue(source=TEXT.replace('    int active', '    reset();\n    int active'))
        self.assertEqual(self.board.escalate(self.image, 1), [])
        disasm.open_index.assert_not_called()
        self.measure.assert_not_called()

    def test_width_register_must_reach_the_argument_slot(self):
        listing = dict(instructions=[
            dict(bytes='b910000000'), dict(bytes='8b45f8', mnemonic='mov', operands='-0x8(%ebp),%eax'),
            dict(bytes='894c2408'), dict(bytes='e800000000', offset=12)])
        self.assertEqual(list(family._read_widths(listing, ADDRESS)), [(ADDRESS+12, 16)])
        listing['instructions'][1].update(bytes='8b4df8', operands='-0x8(%ebp),%ecx')
        self.assertEqual(list(family._read_widths(listing, ADDRESS)), [(ADDRESS+12, None)])

    def test_three_word_reader_uses_distinct_decoded_values(self):
        fields = ''.join(f'    int {n} = 0;\n    stream->readBits(&{n}, 32);\n    m_{n} = {n};\n'
                         for n in ('roundId', 'winnerTeamId', 'victoryType'))
        widths, changed = family._read_fields('{\n'+fields+events._SUCCESS+'\n}', '')
        self.assertEqual(widths, [32, 32, 32])
        self.assertEqual(changed.count('static_cast<int>(stream->readUnsigned(32))'), 3)
        self.assertLess(changed.index('m_roundId'), changed.index('m_winnerTeamId'))
        self.assertLess(changed.index('m_winnerTeamId'), changed.index('m_victoryType'))

    def test_mixed_reads_preserve_the_tail_and_reject_unknown_operations(self):
        prefix = BODY[:BODY.index('    int active')]
        header = 'enum { NAME_BUFFER_SIZE = 32 };'
        name = "stream->readBits(m_name, NAME_BUFFER_SIZE * 8);\n    m_name[NAME_BUFFER_SIZE - 1] = '\\0';"
        ids = ''.join(f'    int {n} = 0;\n    stream->readBits(&{n}, 16);\n'
                      f'    m_{n} = static_cast<unsigned short>({n});\n\n' for n in ('kit', 'vehicle'))
        position = '\n    '.join([*(f'float {c} = 0.0f;' for c in 'xyz'),
                                  *(f'stream->readBits(&{c}, 32);' for c in 'xyz')])
        position += '\n'+''.join(f'\n    m_position.{c} = {c};' for c in 'xyz')
        for fields, tail, expected in [('', name, [8, 256]), (ids, position, [8, 16, 16, 32, 32, 32])]:
            body = prefix+fields+'    '+tail+'\n\n'+events._SUCCESS+'\n}'
            widths, changed = family._read_fields(body, header)
            self.assertEqual(widths, expected)
            self.assertIn(tail, changed)
            self.assertIsNone(family._read_fields(body.replace(tail, tail+'\n    reset();'), header))
        self.assertIsNone(family._read_fields(prefix+name+'\n'+events._SUCCESS+'\n}', ''))
        for text in [BODY.replace('&active', '&count'), BODY.replace('== 1', '!= 0'),
                     BODY.replace('unsigned char', 'unsigned short'), BODY.replace('8);', '16);')]:
            self.assertIsNone(family._read_fields(text, header))
