"""Synthetic lifetime blocks with separate base calls and table addresses."""
import json
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.elf import Symbol
from recon import type_parent_layout as parent


def word(n):
    return (n & 0xffffffff).to_bytes(4, 'little')


class ParentLayoutTests(unittest.TestCase):
    def fixture(self, rotational=False):
        self.symbols, self.code = [], {}
        self.image = SimpleNamespace(
            symtab=self.symbols, sections=[None, 'text'],
            section=lambda i: SimpleNamespace(kind=1, flags=6, address=0),
            bytes=lambda i, p, n: self.code[p][:n])
        points = {0: 4000, 128: 4400}
        name, base, suffix = parent.OBJECT, '7IObject', 'EPKNS1_15IObjectTemplateE'
        if rotational:
            points[316] = 4440
            name, base, suffix = parent.ROTATIONAL, '6Bundle', 'EPKNS1_24RotationalBundleTemplateE'
        self.table = dict(name=name, table='3:100', type='t', hierarchy={
            't': dict(bases=[dict(type='b', offset=0)]),
            'b': dict(name='_ZTIN4dice3hfe5world'+base+'E')},
            groups=[dict(subobject_offset=k, address_point=v) for k, v in points.items()])
        self.layout = dict(table='3:100', vptr_writes=[], fields=[], allocations=[],
                           ambiguities=[dict(reason='unconfirmed getter')])
        self.add('_ZN4dice3hfe5world'+base+'C2E'+('PKNS1_14BundleTemplateE' if rotational else 'v'),
                 300, b'\xc3')
        for variant, address in (('C1', 500), ('C2', 700)):
            if rotational:
                head = (bytes.fromhex('5589e557565383ec4cbb')+word(4400)
                        +bytes.fromhex('8b75088b7d0c893424897c2404e8'))
                tail = (b'\xc7\x06'+word(4000)+b'\xb8'+word(0)+b'\x8d\x96'+word(320)
                        +b'\x89\x86'+word(320)+b'\xb9'+word(4440)+b'\x89\x8e'+word(316)
                        +b'\x8d\x8e'+word(368)+b'\x89\x9e'+word(128))
            else:
                head = bytes.fromhex('5589e55756')
                frame = b'\x53\x81\xec'+word(100)
                head += (b'\xbe'+word(4400)+frame+b'\xbb'+word(1) if variant == 'C1'
                         else frame+b'\xbb'+word(4400))
                head += bytes.fromhex('8b45088985')+word(-64)+bytes.fromhex('890424e8')
                tail = b'\x8b\x95'+word(-64)
                if variant == 'C2':
                    tail += b'\xb9'+word(1)+b'\x89\x8a'+word(132)
                tail += b'\xc7\x02'+word(4000)+b'\x89'+(b'\xb2' if variant == 'C1' else b'\x9a')+word(128)
            self.add('_Z'+name[4:-1]+variant+suffix, address,
                     head+word(300-address-len(head)-4)+tail)
        destructor = b'\x55\xb8'+word(4400)
        if rotational:
            destructor += (bytes.fromhex('89e583ec08895dfc8b5d088b93')+word(416)+b'\x89\x83'+word(128)
                           +b'\xb8'+word(4440)+bytes.fromhex('85d2c703')+word(4000)+b'\x89\x83'+word(316))
        else:
            destructor += (bytes.fromhex('89e5565381ec')+word(352)+bytes.fromhex('8b5d08f6430420c703')
                           +word(4000)+b'\x89\x83'+word(128))
        for i in range(3):
            self.add('_Z'+name[4:-1]+'D%dEv' % i, 900+i*100, destructor)

    def add(self, name, address, code):
        self.code[address] = code
        self.symbols.append(Symbol(name, address, len(code), 1, 2, 1, 3, len(self.symbols)+1))

    def read(self):
        with patch.object(parent, 'TypeEvidence') as reader:
            reader.return_value.describe.return_value = self.table
            return parent.enrich(self.image, self.table, self.layout)

    def test_entry_writes_and_provenance(self):
        for rotational in (False, True):
            self.fixture(rotational)
            layout = self.read()
            self.assertEqual(layout, json.loads(json.dumps(layout)))
            self.assertEqual(layout['ambiguities'], self.layout['ambiguities'])
            self.assertEqual(self.layout['vptr_writes'], [])
            for variant in ('C1', 'C2', 'D0', 'D1', 'D2'):
                rows = [w for w in layout['vptr_writes'] if w['variant'] == variant]
                expected = {0: 4000, 128: 4400, 316: 4440} if rotational else {0: 4000, 128: 4400}
                self.assertEqual({w['offset']: w['address_point'] for w in rows}, expected)
                for row in rows:
                    self.assertEqual(row.get('base_constructor'), '3:1' if variant.startswith('C') else None)

    def test_whole_variant_rejected_on_mismatches(self):
        for rotational in (False, True):
            self.fixture(rotational)
            original = self.code[500]
            pos = original.index(b'\xe8')+1
            variants = [original[:pos]+word(0)+original[pos+4:], original.replace(word(4400), word(4000)),
                        b'\xeb'+original[1:], original.replace(word(128), word(132))]
            if rotational:
                variants.append(original.replace(b'\x89\x34\x24', b'\x89\x3c\x24'))
            else:
                variants += [original.replace(word(-64), word(-68), 1),
                             original.replace(word(-64), word(-112))]
            for code in variants:
                self.code[500] = code
                layout = self.read()
                self.assertEqual({r['variant'] for r in layout['vptr_writes']}, {'C2', 'D0', 'D1', 'D2'})
                self.assertEqual(layout['ambiguities'][-1]['variant'], 'C1')

    def test_wrong_base_identity_and_ambiguous_extent(self):
        self.fixture()
        self.table['hierarchy']['b']['name'] = '_ZTI1X'
        self.add('overlap', 910, b'\xc3')
        self.assertEqual({r['variant'] for r in self.read()['vptr_writes']}, {'D1', 'D2'})
        self.layout['table'] = '3:99'
        with self.assertRaises(ValueError):
            self.read()
