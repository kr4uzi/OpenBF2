"""Synthetic ia32 registration records. No local executable or compiler required."""
from copy import copy
import json
import unittest

from match import ELF
from match_fixtures import Writer, u32
from recon.stream_registration import CONSUMER, EXPECTED, collect


def fixture():
    w = Writer(2)
    text, data = bytearray(0x2000), bytearray(0x1000)
    consumer, offsets = bytearray(), []

    def function(name, address, body, binding=2):
        w.symbol(name, address, len(body), binding=binding)
        text[address-0x1000:address-0x1000+len(body)] = body

    def record(name, address, body, binding=2):
        w.symbol(name, address, len(body), section=2, kind=1, binding=binding)
        data[address-0x4000:address-0x4000+len(body)] = body

    def call(buf, origin, target):
        buf.extend(b'\xe8'+u32(target-origin-len(buf)-5))

    h = bytes.fromhex
    record('_ZTVN4dice3hfe2io10FileModuleE', 0x4000, bytes(24)+u32(0x1000))
    for i, (name, suffix, value, size) in enumerate(EXPECTED):
        owner = '4dice3hfe2io'+str(len(name))+name
        addr, table = 0x2000+0x100*i, 0x4100+0x100*i
        cid, label = table+32, table+64
        record('_ZN4dice3hfe2io'+str(len(name)+4)+'CID_'+name+'E', cid, u32(value), 1)
        chars = ('dice.hfe.io.'+suffix).encode()
        data[label-0x4000:label-0x4000+len(chars)] = chars
        function('_ZN'+owner+'7releaseEv', addr+100, b'\xc3')
        function('_ZNK'+owner+'14queryInterfaceEj', addr+110, b'\xc3')
        record('_ZTVN'+owner+'E', table, bytes(16)+u32(addr+100)+u32(addr+110))

        # A guarded scalar allocation, then a constructor or an inlined vptr store.
        factory = bytearray.fromhex('55 89e5 83ec18 895df8 8b450c 8975fc 85c0 740d 31c0 '
                                    '8b5df8 8b75fc 89ec 5d c3 90 c70424')
        factory.extend(u32(size))
        call(factory, addr, 0x2f00)
        if name == 'ZipArchiveHandler':
            factory.extend(h('c700')+u32(table+8)+h('89c3 c74004 01000000 8b4508 891c24 '
                             '89442404 ff15')+u32(table+20)+h('85c0 89c6 7404 89f0 ebc0'))
        else:
            function('_ZN'+owner+'C1Ev', addr+120, b'\xc3', 1)
            factory.extend(h('890424 89c3'))
            call(factory, addr, addr+120)
            factory.extend(h('8b4508 8b13 891c24 89442404 ff520c 85c0 89c6 7404 89f0 ebc6'))
        factory.extend(h('8b03 891c24 ff5008 ebf2'))
        function('_ZN'+owner+'6createEjPNS0_5IBaseE', addr, factory)

        # Interleave name, id, copy and function address. Spacing varies.
        if i:
            consumer.extend(b'\x90'*(i*5))
        before, after = [
            ('55 89e5 8d45b8 57 56 8d75dc 53 83ec5c 8b7d0c 89442408 b8', '89442404 8d45c8 890424'),
            ('8d45c8 be', '89442408 8d45b8 890424 89742404'),
            ('8d45c8 bb', '89442408 8d45b8 895c2404 890424'),
            ('8d45c8 b9', '89442408 8d45b8 894c2404 890424'),
            ('8d45c8 ba', '89442408 8d45b8 89542404 890424'),
            ('8d45c8 89442408 b8', '89442404 8d45b8 890424'),
        ][i]
        consumer.extend(h(before)+u32(label)+h(after))
        call(consumer, 0x1000, 0x2f10)
        if not i:
            consumer.extend(h('893424'))
        consumer.extend(b'\xa1'+u32(cid))
        consumer.extend(h('8945a8 8d45b8 89442404 8d45ac 890424' if i else '8945d8 8d45c8 89442404'))
        call(consumer, 0x1000, 0x2f20)
        consumer.extend(h('c745b0' if i else 'c745e0'))
        offsets.append(len(consumer))
        consumer.extend(u32(addr)+h('8b7704 3b7708' if i == 5 else '8b5f04 3b5f08'))
    function(CONSUMER, 0x1000, consumer+b'\xc3', 1)
    w.section('.text', bytes(text), address=0x1000, flags=6)
    w.section('.rodata', bytes(data), address=0x4000)
    image = ELF(w.build())
    image.plt = {0x2f00: '_Znwj', 0x2f10: '_ZNSsC1EPKcRKSaIcE', 0x2f20: '_ZNSsC1ERKSs'}
    return image, offsets


class Registration(unittest.TestCase):
    def test_six_ordered_associations_and_keys(self):
        image, offsets = fixture()
        result = json.loads(json.dumps(collect(image)))
        rows = result['rows']
        self.assertEqual([row['offset'] for row in rows], offsets)
        self.assertEqual([row['name'] for row in rows], [row[0] for row in EXPECTED])
        self.assertEqual([row['allocation'] for row in rows], [68, 64, 28, 8, 32, 60])
        self.assertEqual({row['binding'] for row in rows}, {'weak'})
        self.assertEqual(rows[4]['label'], 'dice.hfe.io.Stream.Memory')
        self.assertEqual(rows[4]['value'], 2153880317)
        self.assertEqual(result['factory'], rows[4]['symbol'])
        self.assertNotEqual(result['factory'], result['consumer'])
        self.assertEqual(len({r['symbol'] for r in rows}), 6)
        self.assertTrue(result['limitations'])

    def test_each_pointer_field_and_record_are_checked(self):
        for i in range(6):
            image, offsets = fixture()
            pos = image.section(1).offset+offsets[i]
            wrong = u32(0x2000+0x100*((i+1) % 6))
            image.data = image.data[:pos]+wrong+image.data[pos+4:]
            with self.subTest(i=i), self.assertRaises(ValueError):
                collect(image)

    def test_bad_label_cid_allocation_dispatch_or_store(self):
        image, offsets = fixture()
        code, data = image.section(1).offset, image.section(2).offset
        for offset in (data+0x540, data+0x520, code+0x1400+35, code+0x1400+50,
                       code+0x1400+68, code+0x1300+46, data+0x514, data+24,
                       code+offsets[4]-1, code+offsets[4]-28, code+offsets[4]-34):
            corrupted = copy(image)
            corrupted.data = bytearray(image.data)
            corrupted.data[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                collect(corrupted)

    def test_wrong_binding_alias_truncation_and_unresolved_plt(self):
        for problem in ('binding', 'alias', 'extent', 'plt', 'writable', 'relocatable'):
            image, _ = fixture()
            factory = next(s for s in image.symtab if s.value == 0x2400)
            if problem == 'binding':
                factory.binding = 1
            elif problem == 'alias':
                alias = copy(factory)
                alias.name = 'other'
                image.symtab.append(alias)
            elif problem == 'extent':
                image.function(CONSUMER).size -= 12
            elif problem == 'plt':
                image.plt.clear()
            elif problem == 'writable':
                image.section(2).flags |= 1
            else:
                image.kind = 1
            with self.subTest(problem=problem), self.assertRaises(ValueError):
                collect(image)
