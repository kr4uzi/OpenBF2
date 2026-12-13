"""Advisory table context from a synthetic linked class, without a disassembler."""
import unittest

from match import ELF
from match_fixtures import Writer, u32
from recon import virtual_context as context


# Receiver in ESI, vptr in EDX. The outgoing argument uses the same ESI.
BODY = ['55', '89e5', '83ec10', '8975fc', '8b7508', '8b16', '893424', 'ff521c',
        '85c0', '7402', '31c0', '8b75fc', '89ec', '5d', 'c3']


def fixture(body=BODY, *, alias=None, thunk=False, duplicate=False, wrong_owner=False):
    obj = Writer(2)
    text, data = bytearray(1024), bytearray(512)
    obj.section('.text', text, flags=6, address=0x1000)
    obj.section('.rodata', data, address=0x2000)

    def put(offset, name, raw):
        data[offset:offset+len(raw)] = raw
        obj.symbol(name, 0x2000+offset, len(raw), kind=1, section=2)

    put(0, '_ZTVN10__cxxabiv117__class_type_infoE', bytes(16))
    put(16, '_ZTVN10__cxxabiv120__si_class_type_infoE', bytes(16))
    put(64, '_ZTSN2io4BaseE', b'N2io4BaseE\0')
    put(96, '_ZTSN2io6BufferE', b'N2io6BufferE\0')
    put(128, '_ZTIN2io4BaseE', u32(0x2008)+u32(0x2040))
    put(144, '_ZTIN2io6BufferE', u32(0x2018)+u32(0x2060)+u32(0x2080))

    ins, code = [], bytearray()
    for token in body:
        ins.append(dict(offset=len(code), bytes=token, mnemonic='untrusted', operands='## fake'))
        code.extend(bytes.fromhex(token))
    words = [0, 0x2090]
    for i in range(20):
        name = '_ZN2io6Buffer2f'+str(i)+'Ev' if i < 10 else '_ZN2io6Buffer3f'+str(i)+'Ev'
        offset, raw = 512+i, b'\xc3'
        if i == 6:
            name, offset, raw = '_ZN2io6Buffer4skipEj', 0, code
        elif i == 7:
            name = '_ZN2io4Base9remainingEv' if not wrong_owner else '_ZN2io4Else9remainingEv'
            if thunk:
                name = '_ZThn4_'+name[2:]
        elif i == 9:
            name = '_ZNK2io6Buffer7canReadEv'
        text[offset:offset+len(raw)] = raw
        obj.symbol(name, 0x1000+offset, len(raw))
        if alias == i:
            obj.symbol('alias', 0x1000+offset, len(raw))
        words.append(0x1000+offset)
    if duplicate:
        words[-1] = words[8]
    put(256, '_ZTVN2io6BufferE', b''.join(u32(w) for w in words))
    elf = ELF(obj.build())
    target = elf.function('_ZN2io6Buffer4skipEj')
    row = dict(name=target.name, address=target.value, size=target.size, symbol_table=target.table,
               symbol_index=target.index, coverage=True,
               listing=dict(origin=target.value, instructions=ins, inside_instruction_jumps=[]))
    return elf, target, row


class VirtualContextTests(unittest.TestCase):
    def test_actual_call_uses_inherited_slot(self):
        args = fixture()
        row = context.observe(*args)
        self.assertEqual((row['owner'], row['target_slot']), ('io::Buffer', 6))
        self.assertEqual(len(row['slots']), 12)
        call, = row['calls']
        self.assertEqual((call['offset'], call['index'], call['displacement']), (17, 7, 28))
        self.assertEqual((call['owner'], call['method']), ('io::Base', 'remaining'))
        rendered = context.render(*args)
        self.assertIn('slot 7, io::Base::remaining', rendered)
        self.assertIn('Slot 9 (+0x24) canRead', rendered)
        self.assertNotIn('fake', rendered)
        self.assertLessEqual(len(rendered.encode()), 1536)

    def test_different_disp32_or_ordinary_map_without_call(self):
        body = BODY.copy()
        body[7] = 'ff9224000000'
        self.assertEqual(context.observe(*fixture(body))['calls'][0]['index'], 9)
        row = context.observe(*fixture(['55', '89e5', '31c0', '5d', 'c3']))
        self.assertEqual(row['calls'], [])
        self.assertEqual(row['slots'][7]['method'], 'remaining')

    def test_wrong_receiver_vptr_outgoing_argument_or_tail(self):
        for index, bad in [(2, '83ecfc'), (3, '8975f0'), (4, '8b750c'), (5, '8b12'), (5, '8b36'),
                           (6, '891424'), (6, '8935ff521c00'), (7, 'ff511c'), (7, 'ff621c'),
                           (7, 'ff521d'), (7, 'ff52fc'), (7, 'ff527c'), (9, '74f7'), (-1, 'c20400')]:
            body = BODY.copy()
            body[index] = bad
            with self.subTest(index=index, bad=bad):
                self.assertFalse(context.observe(*fixture(body))['calls'])
        for extra in ('31d2', '31f6', 'e800000000', 'eb00'):
            self.assertFalse(context.observe(*fixture(BODY[:6]+[extra]+BODY[6:]))['calls'])

    def test_alias_thunk_and_unrelated_owner(self):
        for options in (dict(alias=7), dict(thunk=True), dict(wrong_owner=True)):
            row = context.observe(*fixture(**options))
            self.assertFalse(row['calls'])
            self.assertNotIn(7, [slot['index'] for slot in row['slots']])
        for options in (dict(alias=6), dict(duplicate=True)):
            self.assertEqual(context.render(*fixture(**options)), '')

    def test_listing_must_match_symbol_and_instruction_bytes(self):
        for field, value in (('symbol_index', 99), ('symbol_table', 1), ('name', 'other'),
                             ('size', 0), ('address', 1), ('coverage', False)):
            elf, target, row = fixture()
            row[field] = value
            self.assertEqual(context.observe(elf, target, row), {})
        for field, value in (('offset', 0), ('bytes', 'ff5224')):
            elf, target, row = fixture()
            row['listing']['instructions'][7][field] = value
            self.assertEqual(context.render(elf, target, row), '')
        self.assertFalse(context.observe(*fixture(BODY[:5]+['8b1689', '3424']+BODY[7:]))['calls'])
