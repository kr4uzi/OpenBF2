"""Typed event readers use the isolated whole-file comparison and its ordinary limits."""
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import test_auto_reconcile as reconciliation
from match_fixtures import u32
from recon import (auto, auto_event_family as family, auto_issue_tasks, auto_issues, auto_plan, auto_schedule,
                   auto_type_events as events, build, comparison, disasm)
from recon.util import atomic_bytes, atomic_json, digest
from test_auto_event_reader import ADDRESS, BODY, METHOD, PATH, TARGET, TEXT
from test_auto_reconcile import pin


def scalar_listing():
    """Synthetic instruction stream with two independent stack words and member stores."""
    code = bytearray()
    instructions = []

    def emit(hex_bytes, mnemonic, operands=''):
        raw = bytes.fromhex(hex_bytes)
        if mnemonic == 'call':
            raw += u32(TARGET-ADDRESS-len(code)-5)
        instructions.append(dict(bytes=raw.hex(), offset=len(code), mnemonic=mnemonic, operands=operands))
        code.extend(raw)

    emit('55', 'push', '%ebp')
    emit('89e5', 'mov', '%esp,%ebp')
    emit('83ec28', 'sub', '$0x28,%esp')
    for raw, operands in [('895df8', '%ebx,-8(%ebp)'), ('8975fc', '%esi,-4(%ebp)'),
                          ('8b5d08', '8(%ebp),%ebx'), ('8b750c', '12(%ebp),%esi')]:
        emit(raw, 'mov', operands)
    for slot, width in [('f4', 8), ('f0', 1)]:
        emit('b8'+u32(width).hex(), 'mov', f'${width},%eax')
        emit('89442408', 'mov', '%eax,8(%esp)')
        emit('8d45'+slot, 'lea', 'word,%eax')
        emit('c745'+slot+'00000000', 'mov', '$0,word')
        emit('89442404', 'mov', '%eax,4(%esp)')
        emit('893424', 'mov', '%esi,(%esp)')
        emit('e8', 'call')
        if width == 8:
            emit('8b45f4', 'mov', '-12(%ebp),%eax')
            emit('88430c', 'mov', '%al,12(%ebx)')
        else:
            emit('837df001', 'cmp', '$1,-16(%ebp)')
            emit('0f944310', 'sete', '16(%ebx)')
    emit('807e1c00', 'cmp', '$0,28(%esi)')
    emit('7400', 'je')
    while len(code) < 134:
        emit('90', 'nop')
    emit('c3', 'ret')
    return instructions, bytes(code)


class EventFields(unittest.TestCase):
    def queue(self, *, first_width=8, source=TEXT, saves=(), scalar=False, members=b''):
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
        header = b'namespace dice { namespace hfe { class CountEvent : public GameEvent {'+members+b'}; } }\n'
        self.enterContext(patch.object(events, '_HEADERS', {pin(base)}))
        for path, data in [(PATH, source.encode()), (PATH[:-4]+'.h', header), (events._BASE, base), (stream, raw)]:
            atomic_bytes(tree/path, data)
        files = comparison.source_inputs(tree)
        deps = build.dependency_hashes(tree, ['/checkout/'+p for p in files])

        instructions, code = [], b''
        for raw in [b'\xb8'+u32(first_width), *saves, bytes.fromhex('89442408'), b'\xe8',
                    bytes.fromhex('c7442408')+u32(1), b'\xe8', b'\xc3']:
            if raw == b'\xe8':
                raw += u32(TARGET-ADDRESS-len(code)-5)
            instructions.append(dict(bytes=raw.hex(), offset=len(code)))
            code += raw
        if scalar:
            instructions, code = scalar_listing()
        self.symbol = SimpleNamespace(table=33, index=7, name=METHOD, binding=1, kind=2,
                                      value=ADDRESS, section=1, size=len(code))
        self.target = SimpleNamespace(value=TARGET)
        self.image = SimpleNamespace(data=code, symtab=[self.symbol], relocated=lambda *_: False,
                                     section=lambda _: SimpleNamespace(address=ADDRESS, flags=6), bytes=lambda *_: code,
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

    def test_register_saves_before_width_store_allow_one_whole_file_trial(self):
        self.queue(saves=(b'\x56', b'\x53'))
        self.after['33:7'].update(state='different', percentage=80)
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['status']), (family.READ, 'rejected'))
        self.assertEqual(self.measure.call_args.args[4], self.q.plan['remainder'])
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_called_once()

    def test_push_invalidates_stack_argument_and_cannot_restore_clobbered_width(self):
        load = dict(bytes='b808000000')
        save = dict(bytes='56', mnemonic='push', operands='%esi')
        overwrite = dict(bytes='8b45f8', mnemonic='mov', operands='-0x8(%ebp),%eax')
        store = dict(bytes='89442408')
        for setup in ([load, store, save], [load, save, overwrite, store], [load, overwrite, save, store]):
            offset = sum(len(bytes.fromhex(i['bytes'])) for i in setup)
            listing = dict(instructions=[*setup, dict(bytes='e800000000', offset=offset)])
            self.assertEqual(list(family._read_widths(listing, ADDRESS)), [(ADDRESS+offset, None)])

    def reject_helper(self, **options):
        self.queue(scalar=True, **options)
        self.after['33:7'].update(state='different', percentage=80)
        first, = self.board.escalate(self.image, 2)
        self.assertEqual((first['kind'], first['status']), (family.READ, 'rejected'))
        self.measure.assert_called_once()
        self.after['33:7'].update(state='exact', percentage=100)

    def test_rejected_helper_can_try_distinct_decoded_words_without_editing_headers(self):
        self.reject_helper()
        self.assertEqual(self.board.escalate(self.image, 0), [])
        with patch.dict(self.q.policy.covered, {'33:7': '33:5'}):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        second, = self.board.escalate(self.image, 1)
        self.assertEqual((second['kind'], second['status']), (family.DECODE, 'accepted'))
        self.assertEqual(self.measure.call_count, 3)
        for call in self.measure.call_args_list[1:]:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            edits = call.kwargs['replacements']
            self.assertEqual(edits.keys(), {PATH})
            self.assertIn(b'unsigned int count = countBits;', edits[PATH])
            self.assertIn(b'unsigned int active = activeBits;', edits[PATH])
        self.assertEqual(self.q.state['files'][events.serial.STREAM], events.serial._STREAM_SHA)
        self.assertEqual(self.q.state['finished']['33:7']['status'], 'parked')
        self.assertEqual(self.board.escalate(self.image, 1), [])

    def test_decoded_words_need_current_measurement_and_a_new_body(self):
        self.reject_helper()
        prior, = self.q.state['type_trials'].values()
        for invalid in [dict(state='exact'), dict(state='unverified'), dict(measured=None),
                        dict(owners=['33:6']), dict(storage=dict(globals={}))]:
            with patch.dict(prior, invalid):
                self.assertFalse(any(t['kind'] == family.DECODE for t, *_ in auto_issue_tasks.tasks(self.board)))
        with patch.object(self.target, 'value', TARGET+1):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        with patch.object(self.image, 'section', return_value=SimpleNamespace(address=ADDRESS, flags=2)):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        (task, q, item, stamp), = [e for e in auto_issue_tasks.tasks(self.board) if e[0]['kind'] == family.DECODE]
        _, body = auto_issue_tasks._prepare(q, item, self.image, task, stamp)
        self.q.state['finished']['33:7']['runs'] = [dict(evidence=[dict(candidate=pin(body))])]
        atomic_json(self.q.root/'run.json', self.q.state)
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_called_once()

    def test_decoded_words_cannot_lose_sibling_evidence_or_repeat_a_rejection(self):
        self.reject_helper()
        before = self.q.state['files'].copy()
        self.after['33:8']['facts'] = []
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['status']), (family.DECODE, 'rejected'))
        self.assertIn('lost verified evidence', trial['reason'])
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.assertEqual(self.measure.call_count, 2)
        self.assertEqual(comparison.source_inputs(self.q.root/'current'), before)

    def reject_words(self, members=b'unsigned char m_count; bool m_active;'):
        self.reject_helper(members=members)
        self.after['33:7'].update(state='different', percentage=85)
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['reason']), (family.DECODE, 'target remains unresolved'))
        self.measure.reset_mock()
        self.after['33:7'].update(state='exact', percentage=100)

    def test_two_measured_reader_misses_offer_local_output_references_once(self):
        self.reject_words()
        self.assertEqual(self.board.escalate(self.image, 0), [])
        with patch.dict(self.q.policy.covered, {'33:7': '33:5'}):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['status']), ('event-field-references', 'accepted'))
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            edits = call.kwargs['replacements']
            self.assertEqual(edits.keys(), {PATH})
            text = edits[PATH].decode()
            self.assertIn('unsigned char& result', text)
            self.assertIn('bool& result', text)
            self.assertIn('result = (value == 1);', text)
            self.assertIn('Reader::read(stream, m_count, 8);\n    Reader::read(stream, m_active, 1);', text)
        self.assertEqual(self.q.state['finished']['33:7']['status'], 'parked')
        self.assertEqual(self.board.escalate(self.image, 1), [])

    def test_reference_trial_needs_both_current_misses_and_an_untried_body(self):
        self.reject_words()
        first, second = self.q.state['type_trials'].values()
        for record in (first, second):
            for change in (dict(symbol='33:8'), dict(reason='lost evidence'), dict(measured=None),
                           dict(owners=['33:6']), dict(storage={'globals': {}})):
                with patch.dict(record, change):
                    self.assertFalse(any(t['status'] == 'pending' for t, *_ in auto_issue_tasks.tasks(self.board)))
        with patch.object(self.target, 'value', TARGET+1):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        (task, q, item, stamp), = [e for e in auto_issue_tasks.tasks(self.board) if e[0]['status'] == 'pending']
        _, body = auto_issue_tasks._prepare(q, item, self.image, task, stamp)
        q.state['finished']['33:7']['runs'] = [dict(evidence=[dict(candidate=pin(body))])]
        atomic_json(q.root/'run.json', q.state)
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_not_called()

    def test_reference_trial_requires_the_declared_member_type(self):
        self.reject_words(b'unsigned short m_count; bool m_active;')
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_not_called()

    def test_reference_rejection_preserves_the_queue_and_is_memoized(self):
        self.reject_words()
        before = self.q.state['files'].copy()
        self.after['33:8']['facts'] = []
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual(trial['status'], 'rejected')
        self.assertIn('lost verified evidence', trial['reason'])
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_called_once()
        self.assertEqual(comparison.source_inputs(self.q.root/'current'), before)

    def reject_references(self):
        self.reject_words()
        self.after['33:7'].update(state='different', percentage=85)
        third, = self.board.escalate(self.image, 1)
        self.assertEqual((third['kind'], third['reason']), (family.REFERENCES, 'target remains unresolved'))
        self.measure.reset_mock()
        self.after['33:7'].update(state='exact', percentage=100)

    def test_returned_values_after_three_current_misses_replay_the_whole_file(self):
        self.reject_references()
        self.assertEqual(self.board.escalate(self.image, 0), [])
        with patch.dict(self.q.policy.covered, {'33:7': '33:5'}):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_not_called()
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['status']), ('event-field-values', 'accepted'))
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            edits = call.kwargs['replacements']
            self.assertEqual(edits.keys(), {PATH})
            text = edits[PATH].decode()
            self.assertIn('static int readInt(', text)
            self.assertIn('static bool readBool(', text)
            self.assertIn('return value == 1;', text)
            self.assertIn('m_count = static_cast<unsigned char>(Reader::readInt(stream, 8));\n'
                          '    m_active = Reader::readBool(stream);', text)
        self.assertEqual(self.q.state['finished']['33:7']['status'], 'parked')
        self.assertEqual(self.board.escalate(self.image, 1), [])

    def test_value_trial_requires_all_receipts_and_an_untried_body(self):
        self.reject_references()
        for previous in self.q.state['type_trials'].values():
            with patch.dict(previous, measured=None):
                self.assertFalse(any(t['status'] == 'pending' for t, *_ in auto_issue_tasks.tasks(self.board)))
        with patch.object(self.target, 'value', TARGET+1):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        (task, q, item, stamp), = [e for e in auto_issue_tasks.tasks(self.board) if e[0]['status'] == 'pending']
        _, body = auto_issue_tasks._prepare(q, item, self.image, task, stamp)
        q.state['retried'] = {'33:7': dict(report=dict(runs=[dict(evidence=[dict(candidate=pin(body))])]))}
        atomic_json(q.root/'run.json', q.state)
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_not_called()

    def test_value_trial_rejects_lost_sibling_facts_once(self):
        self.reject_references()
        before = self.q.state['files'].copy()
        self.after['33:8']['facts'] = []
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual(trial['status'], 'rejected')
        self.assertIn('lost verified evidence', trial['reason'])
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_called_once()
        self.assertEqual(comparison.source_inputs(self.q.root/'current'), before)

    def reject_values(self):
        self.reject_references()
        self.after['33:7'].update(state='different', percentage=85)
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['reason']), (family.VALUES, 'target remains unresolved'))
        self.measure.reset_mock()
        self.after['33:7'].update(state='exact', percentage=100)

    def test_four_measured_misses_offer_one_grouped_reader_in_stack_order(self):
        self.reject_values()
        self.assertEqual(self.board.escalate(self.image, 0), [])
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['status']), ('event-grouped-fields', 'accepted'))
        self.assertEqual(self.measure.call_count, 2)
        for call in self.measure.call_args_list:
            self.assertEqual(call.args[4], self.q.plan['remainder'])
            edits = call.kwargs['replacements']
            self.assertEqual(edits.keys(), {PATH})
            text = edits[PATH].decode()
            self.assertIn('        int m_active;\n        int m_count;\n    } words;', text)
            self.assertIn('''    words.m_count = 0;
    stream->readBits(&words.m_count, 8);
    m_count = static_cast<unsigned char>(words.m_count);

    words.m_active = 0;
    stream->readBits(&words.m_active, 1);
    m_active = (words.m_active == 1);''', text)
        self.assertEqual(self.q.state['finished']['33:7']['status'], 'parked')
        self.assertEqual(self.board.escalate(self.image, 1), [])

    def test_grouped_reader_requires_current_misses_and_distinct_linked_words(self):
        self.reject_values()
        for previous in self.q.state['type_trials'].values():
            with patch.dict(previous, measured=None):
                self.assertFalse(any(t['status'] == 'pending' for t, *_ in auto_issue_tasks.tasks(self.board)))
        code = self.image.data
        reused = code.replace(bytes.fromhex('8d45f0'), bytes.fromhex('8d45f4'))
        self.assertNotEqual(code, reused)
        with patch('recon.auto_startup._code', return_value=reused):
            self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_not_called()

    def test_grouped_reader_miss_is_recorded_once_without_queue_edits(self):
        self.reject_values()
        before = self.q.state['files'].copy()
        self.after['33:7'].update(state='different', percentage=95)
        trial, = self.board.escalate(self.image, 1)
        self.assertEqual((trial['kind'], trial['reason']), (family.GROUPED, 'target remains unresolved'))
        self.assertEqual(self.board.escalate(self.image, 1), [])
        self.measure.assert_called_once()
        self.assertEqual(comparison.source_inputs(self.q.root/'current'), before)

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
        original = '{\n'+fields+events._SUCCESS+'\n}'
        widths, changed = family._read_fields(original, '')
        self.assertEqual(widths, [32, 32, 32])
        self.assertEqual(changed.count('static_cast<int>(stream->readUnsigned(32))'), 3)
        self.assertLess(changed.index('m_roundId'), changed.index('m_winnerTeamId'))
        self.assertLess(changed.index('m_winnerTeamId'), changed.index('m_victoryType'))
        header = ('namespace dice { namespace hfe { class RoundEvent : public GameEvent {\n'
                  '    int m_roundId;\n    int m_winnerTeamId;\n    int m_victoryType;\n}; } }')
        refs = family._references('RoundEvent', header, original, widths)
        self.assertEqual(refs.count('static void read('), 1)
        self.assertIn('int& result', refs)
        self.assertEqual([line.strip() for line in refs.splitlines() if 'Reader::read' in line],
                         [f'Reader::read(stream, m_{n}, 32);' for n in ('roundId', 'winnerTeamId', 'victoryType')])
        values = family._values('RoundEvent', header, original, widths)
        self.assertEqual(values.count('static int readInt('), 1)
        self.assertNotIn('readBool', values)
        self.assertEqual([line.strip() for line in values.splitlines() if 'Reader::read' in line],
                         [f'm_{n} = Reader::readInt(stream, 32);' for n in ('roundId', 'winnerTeamId', 'victoryType')])
        self.assertIsNone(family._values('RoundEvent', header.replace('int m_roundId', 'unsigned int m_roundId'),
                                         original, widths))
        self.assertIsNone(family._values('RoundEvent', header, original, [8, 32, 32]))
        grouped = family._grouped('RoundEvent', header, original, widths)
        self.assertIn('        int m_victoryType;\n        int m_winnerTeamId;\n        int m_roundId;', grouped)
        self.assertEqual([line.strip() for line in grouped.splitlines() if ' = words.' in line],
                         [f'm_{n} = words.m_{n};' for n in ('roundId', 'winnerTeamId', 'victoryType')])
        self.assertIsNone(family._grouped('RoundEvent', header.replace('int m_roundId', 'unsigned int m_roundId'),
                                          original, widths))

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
