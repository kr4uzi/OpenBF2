"""Small linked stream interface, secondary table, and named constant probes."""
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import disasm, retail_stream_interface as streams
from recon.type_evidence import TypeEvidence


QUERY = ['55', '89e5', '8b550c', '8b4d08', '3b1500230000', '740c',
         'a104230000', '39c2', '0f44c1', 'eb00', '5d', 'c3']


def fixture(*, query=QUERY, alias=None, swap=False, primary=2, iid='_ZN4dice3hfe2io11IID_IStreamE'):
    image = Writer(2)
    code, data = bytearray(1024), bytearray(1024)
    image.section('.text', code, flags=6, address=0x1000)
    image.section('.rodata', data, address=0x2000)

    def obj(offset, name, *words):
        raw = words[0] if isinstance(words[0], bytes) else b''.join(map(u32, words))
        data[offset:offset+len(raw)] = raw
        image.symbol(name, 0x2000+offset, len(raw), section=2, kind=1)

    obj(0, '_ZTVN10__cxxabiv117__class_type_infoE', bytes(16))
    obj(16, '_ZTVN10__cxxabiv121__vmi_class_type_infoE', bytes(16))
    for offset, name in enumerate(('7IStream', '5Other', '5Probe')):
        encoded = 'N4dice3hfe2io'+name+'E'
        obj(64+offset*32, '_ZTS'+encoded, encoded.encode()+b'\0')
        bases = (0, 2, 0x2100, primary, 0x2120, 0x402) if offset == 2 else ()
        obj(256+offset*32, '_ZTI'+encoded, 0x2018 if bases else 0x2008, 0x2040+offset*32, *bases)

    roles = ['6addRefEv', '6getRefEv', '7releaseEv', '14queryInterfaceEj', '4readEPvj',
             '5writeEPKvj', '4skipEj', '17getAvailableBytesEv', '5cloneEv',
             '7canReadEv', '8canWriteEv', '10flushWriteEv']
    addresses = []
    listing = []
    for i, role in enumerate(roles):
        name = ('_ZNK' if i == 3 else '_ZN')+'4dice3hfe2io'+('7IStream' if i == 11 else '5Probe')+role
        pos = i*64
        raw = bytearray()
        if i == 3:
            for ins in query:
                listing.append(dict(offset=len(raw), bytes=ins))
                raw.extend(bytes.fromhex(ins))
        else:
            raw.append(0xc3)
        code[pos:pos+len(raw)] = raw
        addresses.append(0x1000+pos)
        image.symbol(name, addresses[-1], len(raw))
        if alias == i:
            image.symbol('alias', addresses[-1], len(raw))
    if swap:
        addresses[4], addresses[5] = addresses[5], addresses[4]
    obj(512, '_ZTVN4dice3hfe2io5ProbeE', 0, 0x2140, *addresses, -4, 0x2140, addresses[0])
    obj(768, iid, 97)
    obj(772, '_ZN4dice3hfe9IID_IBaseE', 13)
    if alias == 'word':
        obj(768, 'alias', 97)
    evidence = TypeEvidence(ELF(image.build()))

    def read(db, name):
        symbol = evidence.program.function(name)
        return dict(coverage=True, address=symbol.value, size=symbol.size, symbol_table=symbol.table,
                    symbol_index=symbol.index, listing=dict(instructions=listing))

    return evidence, read


class StreamInterfaceTests(unittest.TestCase):
    def test_primary_prefix_independent_of_secondary(self):
        evidence, read = fixture()
        shape = streams.interface(evidence, 'Probe')
        self.assertEqual(shape['groups'], 2)
        self.assertEqual([(s['linux_slot'], s['windows_slot']) for s in shape['slots']], [(i, i) for i in range(12)])
        self.assertIn('7IStream10flushWrite', shape['slots'][11]['name'])
        with patch.object(disasm, 'read_function', read):
            self.assertEqual(streams.identifiers(evidence, object(), shape), [13, 97])
            shape['slots'][3]['name'] = shape['slots'][4]['name']
            with self.assertRaises(ValueError):
                streams.identifiers(evidence, object(), shape)

    def test_alias_reordering_and_nonpublic_path(self):
        for options in (dict(alias=3), dict(alias=11), dict(swap=True), dict(primary=0)):
            with self.subTest(options=options), self.assertRaises(ValueError):
                streams.interface(fixture(**options)[0], 'Probe')

    def test_direct_frame_comparison_ignores_unread_word(self):
        query = ['55', '89e5', '8b4d08', 'a100230000', '39450c', '0f44c1', '5d', 'c3']
        evidence, read = fixture(query=query)
        with patch.object(disasm, 'read_function', read):
            result = streams.identifiers(evidence, object(), streams.interface(evidence, 'Probe'))
        self.assertEqual(result, [97])

    def test_review_epilogue_after_an_alignment_instruction(self):
        query = ['55', '89e5', '8b4d0c', '3b0d00230000', '0f44d0', '8d742600', '5d', '89d0', 'c3']
        for move in ('89d0', '89d1'):
            query[-2] = move
            evidence, read = fixture(query=query)
            args = evidence, object(), streams.interface(evidence, 'Probe')
            with patch.object(disasm, 'read_function', read):
                with self.assertRaises(ValueError):
                    streams.identifiers(*args)
                if move == '89d0':
                    self.assertEqual(streams.identifiers(*args, review=True), [97])
                else:
                    with self.assertRaises(ValueError):
                        streams.identifiers(*args, review=True)

    def test_ambiguous_data_and_stale_index(self):
        for options in (dict(alias='word'), dict(iid='_ZN4dice3hfe2io11BAD_IStreamE'), {}):
            evidence, read = fixture(**options)
            shape = streams.interface(evidence, 'Probe')
            if not options:
                read(None, shape['slots'][3]['name'])['listing']['instructions'][2]['bytes'] = '8b5508'
            with self.subTest(options=options), patch.object(disasm, 'read_function', read), self.assertRaises(ValueError):
                streams.identifiers(evidence, object(), shape)

    def test_wrong_operand_branch_into_immediate_and_cycles(self):
        for i, op in ((2, '8b5508'), (5, '7401'), (5, '74fe'), (6, 'b804230000'), (7, '31c0'), (9, '89c5')):
            query = QUERY.copy()
            query[i] = op
            evidence, read = fixture(query=query)
            shape = streams.interface(evidence, 'Probe')
            with self.subTest(op=op), patch.object(disasm, 'read_function', read), self.assertRaises(ValueError):
                streams.identifiers(evidence, object(), shape)
