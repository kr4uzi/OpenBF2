"""Isolated compiler receipts and synthetic, linked type evidence."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import auto_analysis, auto_type_events as events, auto_type_plan as plan


HEADER = 'src/B.h'
INPUT = 'src/B.cpp'
SOURCE = '''namespace n {
class A
{
public:
    virtual int count();
};
class B
{
public:
    virtual int count();
    virtual void reset();
    /* +0x04 */ unsigned int m_count;
};
}
'''
ITEM = dict(symbol='3:1', unit='3:20', prototype='n::B::count()')


def receipts(files):
    return {'/checkout/'+p: dict(path='/checkout/'+p, sha256=sha256(t.encode()).hexdigest())
            for p, t in files.items()}


def evidence():
    slots = [dict(index=i, byte_offset=4*i, targets=[dict(name=name, symbol=f'3:{i+1}')])
             for i, name in enumerate(('count', 'reset'))]
    signatures = {name: dict(owner='n::B', symbol=f'3:{i+1}', method=name, parameters='',
                             state='resolved', const=False, aliases=[], destructor=None)
                  for i, name in enumerate(('count', 'reset'))}
    table = dict(name='_ZTVN1n1BE', table='3:9', type='B', hierarchy={
        'B': dict(name='_ZTIN1n1BE', bases=[dict(type='A', offset=0, public=True)]),
        'A': dict(name='_ZTIN1n1AE', bases=[])},
        groups=[dict(subobject_offset=0, address_point=100, types=['B', 'A'], slots=slots)])
    layout = dict(table='3:9', vptr_writes=[dict(offset=0, address_point=100, variant='C1')],
                  fields=[dict(offset=4, size=4, getters=['count'], evidence=[])])
    return dict(table=table, signatures=signatures, layout=layout)


class LinkedTypeTests(unittest.TestCase):
    def setUp(self):
        self.headers = {HEADER: SOURCE}
        self.types = plan._classes(self.headers)
        self.observed = evidence()

    def test_shared_declaration_counts_other_owners_not_methods_or_changed_files(self):
        items = [ITEM, dict(ITEM, symbol='3:2'), dict(ITEM, symbol='3:3', unit='3:21'),
                 dict(ITEM, symbol='3:4', unit='3:22')]
        current = {i['symbol']: dict(dependencies=receipts(self.headers)) for i in items}
        current['3:4']['dependencies'] = receipts({HEADER: SOURCE+'\n'})
        self.assertEqual(plan.rank(dict(pilot=items[:2], remainder=items[2:]), current),
                         {'3:1': 1, '3:2': 1, '3:3': 1, '3:4': 0})

    def test_shared_index_still_checks_declarations_and_linked_evidence_per_unit(self):
        image = ELF(Writer(2).build())
        profile = dict(program=plan.auto_plan.PROGRAM, program_sha256=sha256(image.data).hexdigest())

        def proposals(item, path, header=SOURCE):
            unit = item['unit']
            doc = dict(profile=profile, pilot=[], remainder=[item], units={unit: path})
            files = {path: 'body', HEADER: SOURCE}
            row = dict(state='different', source_sha256=sha256(b'body').hexdigest(), dependencies=receipts(files))
            return list(plan.proposals(None, doc, image, {item['symbol']: row}, files | {HEADER: header}))

        with (auto_analysis.batch(), patch.object(plan.auto_serialization, 'PROGRAM_SHA', profile['program_sha256']),
              patch.object(plan.type_evidence, 'TypeEvidence', wraps=plan.type_evidence.TypeEvidence) as index,
              patch.object(plan, '_linked', return_value=(None, [], {})) as linked,
              patch.object(plan, '_evidence', return_value=self.observed) as observed):
            other = dict(unit='3:21', symbol='3:2', prototype='n::B::reset()')
            self.assertFalse(proposals(ITEM, INPUT, SOURCE+' '))
            index.assert_not_called()
            self.assertTrue(proposals(ITEM, INPUT))
            self.assertTrue(proposals(other, 'src/Other.cpp'))
            self.assertFalse(proposals(other, 'src/Other.cpp', SOURCE+' '))
            self.assertEqual(linked.call_count, 2)
            self.assertEqual(observed.call_count, 2)
            self.assertEqual(index.call_count, 1)

    def test_stale_or_ambiguous_declaration_and_changed_source_abstain(self):
        doc = dict(units={'3:20': INPUT})
        inputs = self.headers | {INPUT: 'body'}
        row = dict(source_sha256=sha256(b'body').hexdigest(), dependencies=receipts(inputs))
        self.assertEqual(plan._inputs(doc, ITEM, row, inputs)[1], self.types)
        for path in inputs:
            with self.assertRaises(ValueError):
                plan._inputs(doc, ITEM, row, inputs | {path: 'changed'})
        duplicate = inputs | {'src/More.h': SOURCE}
        with self.assertRaises(ValueError):
            plan._inputs(doc, ITEM, dict(row, dependencies=receipts(duplicate)), duplicate)

    def test_only_supported_missing_primary_edge(self):
        before = self.headers.copy()
        result = plan._base(self.headers, self.types, 'n::B', self.observed)
        self.assertEqual(result['changes'][HEADER], SOURCE.replace('class B', 'class B : public A'))
        self.assertEqual(self.headers, before)
        for change in [dict(public=False), dict(offset=8)]:
            observed = evidence()
            observed['table']['hierarchy']['B']['bases'][0].update(change)
            self.assertIsNone(plan._base(self.headers, self.types, 'n::B', observed))
        self.observed['signatures']['count']['aliases'] = ['different']
        self.observed['signatures']['reset']['aliases'] = ['different']
        self.assertIsNone(plan._base(self.headers, self.types, 'n::B', self.observed))

    def test_simple_virtual_order_recovers_positions_without_inventing_signatures(self):
        slots = self.observed['table']['groups'][0]
        slots['types'] = ['B']
        self.observed['table']['hierarchy']['B']['bases'] = []
        methods = '    virtual int count();\n    virtual void reset();'
        headers = {HEADER: SOURCE.replace(methods, '\n'.join(reversed(methods.splitlines())))}
        result = plan._order(headers, plan._classes(headers), 'n::B', self.observed)
        self.assertEqual(result['changes'], self.headers)
        self.assertIsNone(plan._order(self.headers, self.types, 'n::B', self.observed))

    def test_worker_context_keeps_unverified_fields_separate_from_typed_calls(self):
        calls = {'x': 'std::vector<n::Object*, std::allocator<n::Object*> >::clear()'}
        text = plan._format('n::B', ITEM, self.types, self.observed, calls, 512)
        for snippet in ('Unverified', 'declaration differs', 'slot 0 count()', 'm_count',
                        'in C1', 'first argument n::Object*', 'Member association open'):
            self.assertIn(snippet, text)
        self.assertLessEqual(len(text), 512)
        self.assertEqual(plan._format('n::B', ITEM, self.types, self.observed, calls, 40), '')


class EventTypeTests(unittest.TestCase):
    def test_helper_reverse_projection_requires_both_original_and_extended_pins(self):
        original = b'class Stream {\n'+events._END+b' const;\n};'
        helpers = events._START+b'unsigned int n);\n'
        expected = original.replace(events._END, helpers+events._END)
        with (patch.object(events.serial, '_stream_header', return_value=helpers+b'    void readSigned('),
              patch.object(events.serial, '_STREAM_SHA', sha256(original).hexdigest()),
              patch.object(events, '_TYPED', sha256(expected).hexdigest())):
            self.assertEqual(events._typed(original), expected)
            self.assertEqual(events.original_header(expected), original)
            self.assertEqual(events.original_header(expected+b' '), expected+b' ')
            with patch.object(events.serial, '_STREAM_SHA', '0'*64), self.assertRaises(ValueError):
                events.original_header(expected)

    def test_reader_needs_bound_slot_call_width_store_and_body(self):
        name = 'CountEvent'
        body = ('{\n    int count = 0;\n    stream->readBits(&count, 8);\n'
                '    m_count = static_cast<unsigned char>(count);\n\n'+events._SUCCESS+'\n}')
        cpp = 'bool CountEvent::deSerialize(io::BitStream* stream)\n/* recon:count */ '+body+' /* end:count */'
        item = dict(ITEM, prototype='dice::hfe::CountEvent::deSerialize(dice::hfe::io::BitStream*)')
        doc = dict(units={'3:20': INPUT}, description={'units': {'3:20': {'bodies': {'3:1': 'count'}}}})
        headers = {events._BASE: 'original', events.serial.STREAM: 'stream'}
        base = dict(type='dice::hfe::GameEvent', changes={events._BASE: 'candidate'})
        slots = [dict(targets=[]) for _ in range(13)]
        slots[6]['targets'] = [dict(name='get')]
        slots[11]['targets'] = [dict(symbol='3:1', name='reader')]
        observed = dict(table=dict(groups=[dict(subobject_offset=0, slots=slots)]))
        symbol = SimpleNamespace(name='reader', value=100, section=2, size=87)
        code = bytearray(87)
        code[:6] = bytes.fromhex('55 b8 08 00 00 00')
        code[43:56] = bytes.fromhex('8b55f8 8b4508 88500c 807b1c00')
        code[56] = 0x74
        image = SimpleNamespace(function=lambda _: SimpleNamespace(value=200), bytes=lambda *a: code,
                                section=lambda _: SimpleNamespace(address=0))

        def propose(site=138):
            return events.propose(doc, item, {INPUT: cpp}, headers, observed, symbol, [(site, 200)], image, base)

        with (patch.object(events, '_HEADERS', {sha256(b'original').hexdigest()}),
              patch.object(events.serial, '_STREAM_SHA', sha256(b'stream').hexdigest()),
              patch.object(events, '_typed', return_value=b'extended')):
            result = propose()
            self.assertEqual(result['kind'], 'event-inline-read')
            self.assertIn('m_count = static_cast<unsigned char>(stream->readUnsigned(8))', result['body'])
            self.assertEqual(result['changes'][events.serial.STREAM], 'extended')
            self.assertIsNone(propose(139))
            code[2] = 16
            self.assertIsNone(propose())
            code[2] = 8
            code[49] = 0x89
            self.assertIsNone(propose())
            code[49] = 0x88
            slots[11]['targets'].append(dict(name='alias'))
            self.assertIsNone(propose())
        self.assertIsNone(events._body(cpp+cpp, 'count', name, 'deSerialize'))

    def test_one_reviewed_exact_body_can_be_rechecked_without_volatile(self):
        item = dict(unit='33:249', symbol='33:55405')
        body = ('{\n    int playerId = 0;\n    stream->readBits(&playerId, 8);\n'
                '    m_playerId = *static_cast<volatile int*>(&playerId);\n\n'+events._ERROR+'\n}')
        changed = events._cleanup(item, body)
        self.assertIn('static_cast<unsigned char>(playerId)', changed)
        self.assertNotIn('volatile', changed)
        self.assertIsNone(events._cleanup(item, changed))
        self.assertIsNone(events._cleanup(dict(item, unit='33:250'), body))
        self.assertIsNone(events._cleanup(dict(item, symbol='33:2'), body))
        self.assertIsNone(events._cleanup(item, body.replace('8);', '16);')))

    def test_width_needs_the_named_registry_and_supported_loop(self):
        code = bytearray(20)+bytes.fromhex('ff5018 31c9 8945f0 a1 00010000 8b5020 83fa00 7611 '
                                           'bb01000000 6690 41 89d8 d3e0 48 39c2 77f6 894c2408')
        self.assertTrue(events._width(code, 256))
        self.assertFalse(events._width(code, 260))
        code[35] = 0x24
        self.assertFalse(events._width(code, 256))
        self.assertIn('bits < 32 &&', events._INLINE)
