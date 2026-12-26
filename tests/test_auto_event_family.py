"""Shared event trials are compiler-local, receipt-bound and independent of worker prose."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import (auto_analysis, auto_event_family as family, auto_issue_tasks as tasks, auto_returns,
                   auto_type_shared as shared, stream_tree)
from recon.util import digest
import test_auto_issue_tasks


class Headers(unittest.TestCase):
    def test_related_overrides_share_one_index_but_check_each_target(self):
        writer = Writer(2)
        code = writer.section('.text', b'\xc3\xc3', flags=6, address=0x1000)

        def data(name, address, value):
            section = writer.section('.rodata', value, address=address)
            writer.symbol(name, address, len(value), kind=1, section=section)

        data('_ZTVN10__cxxabiv117__class_type_infoE', 0x2000, bytes(16))
        data('_ZTVN10__cxxabiv120__si_class_type_infoE', 0x2010, bytes(16))
        data('_ZTSN4dice3hfe9GameEventE', 0x2020, b'N4dice3hfe9GameEventE\0')
        data('_ZTIN4dice3hfe9GameEventE', 0x2040, u32(0x2008)+u32(0x2020))
        methods = []
        for i, cls in enumerate(('TestEvent', 'PeerEvent')):
            base = 0x2100+0x100*i
            name = 'N4dice3hfe9'+cls+'E'
            methods.append('_Z'+name[:-1]+'13executeClientEv')
            writer.symbol(methods[-1], 0x1000+i, 1, section=code)
            data('_ZTS'+name, base, name.encode()+b'\0')
            data('_ZTI'+name, base+32, u32(0x2018)+u32(base)+u32(0x2040))
            data('_ZTV'+name, base+48, u32(0)+u32(base+32)+bytes(36)+u32(0x1000+i)+bytes(12))
        image = ELF(writer.build())
        first, peer = map(image.function, methods)
        with patch.object(family.type_evidence, 'TypeEvidence', wraps=family.type_evidence.TypeEvidence) as index:
            with auto_analysis.batch():
                slots = family.slot(image, 'TestEvent', 9, first)
                self.assertIsNone(family.slot(image, 'PeerEvent', 9, first))
                self.assertTrue(family.slot(image, 'PeerEvent', 9, peer))
                slots[9]['targets'].clear()
                self.assertTrue(family.slot(image, 'TestEvent', 9, first))
                self.assertEqual(index.call_count, 1)
            with auto_analysis.batch():
                self.assertTrue(family.slot(image, 'TestEvent', 9, first))
                self.assertEqual(index.call_count, 2)
                writer.symbol('alias', 0x1001, 1, section=code)
                self.assertIsNone(family.slot(ELF(writer.build()), 'PeerEvent', 9, peer))
                self.assertEqual(index.call_count, 3)

    def test_open_constructor_and_checked_peer_are_edited_together(self):
        parent = 'class GameEvent { virtual void executeClient(); };\n'
        template = 'class NAME : public GameEvent { NAME() { init(); } virtual void executeClient(); };'
        event = 'src/Game/GameEvents/TestEvent.h'
        peer = 'src/Game/GameEvents/PeerEvent.h'
        files = {auto_returns.BASE: parent+'class PostRemoteEvent : public GameEvent { virtual void executeClient(); };',
                 event: template.replace('NAME', 'TestEvent'), peer: template.replace('NAME', 'PeerEvent')}
        image = SimpleNamespace(function=lambda name: name)
        with (patch.object(auto_returns, '_constant', return_value=True),
              patch.object(family, 'slot', return_value=[1]) as slot):
            edits = family.client_headers(image, files, event)
            slot.assert_called_once_with(image, 'PeerEvent', 9, '_ZN4dice3hfe9PeerEvent13executeClientEv')
            self.assertEqual(edits, {p: f.replace('virtual void', 'virtual bool') for p, f in files.items()})
            slot.return_value = None
            self.assertIsNone(family.client_headers(image, files, event))
        for prefix in ('}; class Other {', 'void unrelated() {', '};'):
            self.assertIsNone(family._derived(files[event].replace('virtual', prefix+' virtual'), 'TestEvent'))

    def test_external_client_id_needs_both_operands_and_checked_rodata(self):
        ids = 'const unsigned int IID_IGameClient  = 120002;\n'

        def check(game=0x3000, iid=0x2000, value=120002, suffix='74'):
            code = (bytes.fromhex('5589e583ec08a1')+u32(game)+bytes.fromhex('8b15')+u32(iid)
                    +bytes.fromhex('8b0889542404890424ff510c89c131c085c9'+suffix+'18'))
            p = Writer(2)
            text = p.section('.text', code, address=0x1000, flags=6)
            ro = p.section('.rodata', u32(value), address=0x2000, flags=2)
            bss = p.section('.bss', kind=8, flags=3, address=0x3000, size=4)
            p.symbol('execute', 0x1000, len(code), section=text)
            p.symbol('_ZN4dice3hfe4gameE', 0x3000, 4, section=bss, kind=1)
            p.symbol('_ZN4dice3hfe15IID_IGameClientE', 0x2000, 4, section=ro, kind=1)
            image = ELF(p.build())
            return shared._client_id(image, image.function('execute'), 'DestroyObjectEvent', ids)

        with patch.dict(stream_tree.PINS, {stream_tree.IDS: sha256(ids.encode()).hexdigest()}):
            self.assertEqual(check(), 'extern const unsigned int IID_IGameClient;\n')
            for options in [dict(game=0x2000), dict(iid=0x3000), dict(value=120001), dict(suffix='75')]:
                self.assertIsNone(check(**options))

    def test_scalar_projection_keeps_the_diagnostic_gate_and_rejects_stale_inputs(self):
        stream = '    bool hasError() const;\n'
        projection = b'    void writeUnsigned();\n    void writeBool();\n    void writeSigned();\n'
        body = ('    stream->writeBits(&type, gameEventTypeIdBitCount());\n'
                '    int id = m_id;\n    stream->writeBits(&id, 8);\n'
                '    int flag = m_flag ? 1 : 0;\n    stream->writeBits(&flag, 1);')
        proposal = dict(changes={auto_returns.BASE: 'header'}, body=body, kind=family.REGISTRY)
        calls = [1, 2, 3]
        with (patch.object(family.serial, '_STREAM_SHA', sha256(stream.encode()).hexdigest()),
              patch.object(family.serial, '_stream_header', return_value=projection)):
            result = family.writer(proposal, stream, calls)
            self.assertEqual(result['kind'], family.REGISTRY)
            self.assertIn('stream->writeBool(m_flag)', result['body'])
            self.assertIn('stream->writeUnsigned(m_id, 8)', result['body'])
            self.assertEqual(result['changes'].keys(), {auto_returns.BASE, family.serial.STREAM})
            self.assertIsNone(family.writer(proposal, stream+' ', calls))
            self.assertIsNone(family.writer(proposal, stream, calls[:-1]))
            for malformed in [body+'\nuse(flag);', body.replace(' ? 1 : 0', ''), body.replace('flag, 1', 'flag, 8')]:
                self.assertIsNone(family.writer(dict(proposal, body=malformed), stream, calls))


class Cohort(unittest.TestCase):
    fixture = test_auto_issue_tasks.Escalation
    setUp, prepare, queue, board = fixture.setUp, fixture.prepare, fixture.queue, fixture.board
    header, original = fixture.header, fixture.original

    def test_pinned_parked_siblings_join_only_with_matching_input_and_supported_body(self):
        board = self.prepare()
        board.issues[0]['members'].pop()
        item, = self.c.plan['remainder']
        self.assertEqual(len(list(tasks.tasks(board))), 2)
        item['prototype'] = 'dice::hfe::HandlePickupEvent::executeClient()'
        self.assertEqual(len(list(tasks.tasks(board))), 3)
        self.c.state['files'][self.header] = '0'*64
        self.assertEqual(len(list(tasks.tasks(board))), 2)

    def test_only_changed_client_projections_get_a_fresh_attempt(self):
        self.prepare()
        item, = self.a.plan['remainder']
        row = self.a.rows[item['symbol']]
        plan = self.a.plan
        deps = row['dependencies']

        def old():
            return digest(['shared-declaration', 1, family.CLIENT, plan['profile'], item, deps])

        self.assertEqual(tasks._key(family.CLIENT, plan, item, row), old())
        deps['/checkout/src/Core/Ids.h'] = {}
        self.assertEqual(tasks._key(family.CLIENT, plan, item, row), old())
        item['prototype'] = 'dice::hfe::DestroyObjectEvent::executeClient()'
        self.assertNotEqual(tasks._key(family.CLIENT, plan, item, row), old())
        previous = dict(status='rejected', storage=dict(globals={'4:7': 'game'}))
        state = dict(type_trials={old(): previous})
        self.assertEqual(tasks._receipt(state, family.CLIENT, plan, item, row), (old(), previous))
        del previous['storage']
        self.assertIsNone(tasks._receipt(state, family.CLIENT, plan, item, row)[1])

    def test_registry_followup_only_once_and_never_after_storage_match(self):
        board = self.prepare()
        board.issues[0]['label'] = 'dice::hfe::gameEventTypeIdBitCount()'
        first = list(tasks.tasks(board))[0][0]
        receipt = dict(status='rejected', state='different')
        self.a.state['type_trials'] = {first['key']: receipt}
        self.assertFalse([t for t, *_ in tasks.tasks(board) if t['kind'] == family.SCALAR])
        with patch.object(family, 'has_flag', return_value=True):
            extra, = [t for t, *_ in tasks.tasks(board) if t['kind'] == family.SCALAR]
        self.a.state['type_trials'][extra['key']] = dict(status='rejected')
        self.assertFalse([t for t, *_ in tasks.tasks(board)
                          if t['kind'] == family.SCALAR and t['status'] == 'pending'])
        receipt.update(storage=dict(globals={'4:7': 'registry'}))
        self.assertFalse([t for t, *_ in tasks.tasks(board) if t['kind'] == family.SCALAR])
