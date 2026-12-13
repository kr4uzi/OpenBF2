"""Synthetic entry sequences and secondary edges with independent addresses."""
import json
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.elf import Symbol
from recon import type_camera as camera


def word(n):
    return struct.pack('<I', n & 0xffffffff)


class CameraTests(unittest.TestCase):
    def setUp(self):
        self.code = {}
        self.symbols = []
        self.image = SimpleNamespace(
            symtab=self.symbols, sections=[None, 'text'],
            section=lambda i: SimpleNamespace(kind=1, flags=6, address=0),
            bytes=lambda i, p, n: self.code[p][:n])
        self.points = {0: 5000, 8: 5100, 16: 5200, 256: 5300}
        self.table = dict(name=camera.CAMERA, table='3:100', groups=[
            dict(subobject_offset=k, address_point=v, slots=[]) for k, v in self.points.items()])
        self.add(camera._BASE, 300, b'\xc3')
        for i, variant in enumerate(('C1', 'C2')):
            start = 500+200*i
            code = (b'\x55\x89\xe5\x57\xbf'+word(2)+b'\x56\xbe'+word(3)
                    +bytes.fromhex('53 83 ec 30 8b 45 08 8b 55 0c 89 45 e0 89 54 24 04 89 04 24 e8'))
            code += word(300-start-len(code)-4)
            code += (b'\x8b\x4d\xe0\xb8'+word(5100)+b'\x89\x81'+word(8)
                     +b'\xb8'+word(5200)+b'\x89\x81'+word(16)+b'\xb8'+word(5300)
                     +b'\x89\xb1'+word(264)+b'\x8b\x75\xe0\x89\x81'+word(256)
                     +b'\xb8'+word(4)+b'\x89\xb9'+word(260)+b'\x89\x81'+word(268)
                     +b'\xb8'+word(5)+b'\xc7\x01'+word(5000))
            self.add(camera._NAME+variant+'EPKNS1_14CameraTemplateE', start, code)
        destructor = (b'\x55\xb8'+word(5100)+b'\x89\xe5\x83\xec\x18\xb9'+word(5300)
                      +b'\x89\x5d\xfc\x8b\x5d\x08\x8b\x93'+word(308)
                      +b'\x89\x83'+word(8)+b'\xb8'+word(5200)+b'\x89\x83'+word(16)
                      +b'\x8b\x83'+word(312)+b'\xc7\x03'+word(5000)+b'\x89\x8b'+word(256))
        self.add(camera._NAME+'D1Ev', 900, destructor)
        self.add(camera._NAME+'D0Ev', 1000, destructor)
        self.method('6getRefEv', 1100, b'\x55\x89\xe5\x8b\x45\x08\x5d\x8b\x80'+word(260)+b'\xc3', 1)
        self.method('8isActiveEv', 1200, b'\x55\x89\xe5\x8b\x45\x08\x5d\x0f\xb6\x80'+word(280)+b'\xc3', 3)
        self.method('11setIsActiveEb', 1300, b'\x55\x89\xe5\x8b\x55\x0c\x8b\x45\x08\x88\x90'
                    +word(280)+b'\x5d\xc3', 3)

    def add(self, name, address, code):
        self.code[address] = code
        self.symbols.append(Symbol(name, address, len(code), 1, 2, 1, 3, len(self.symbols)+1))
        return dict(symbol=camera.key(self.symbols[-1]), name=name)

    def method(self, suffix, start, code, index):
        target = self.add(camera._NAME+suffix, start, code)
        primary = self.table['groups'][0]['slots']
        primary.append(dict(index=len(primary), address=start, targets=[target]))
        group = self.table['groups'][index]
        offset = group['subobject_offset']
        prefix = (b'\x83\x44\x24\x04'+bytes([256-offset]) if offset <= 128 else
                  b'\x81\x44\x24\x04'+word(-offset))
        thunk = self.add('_ZThn%d_' % offset+target['name'][2:], start+40,
                         prefix+b'\xe9'+word(-40-len(prefix)-5))
        thunk.update(target_name=target['name'], this_adjustment=-offset)
        group['slots'].append(dict(index=len(group['slots']), address=start+40, targets=[thunk]))

    def read(self):
        with patch.object(camera, 'TypeEvidence') as reader:
            reader.return_value.describe.return_value = self.table
            return camera.observe(None, None, self.image, self.table)

    def test_independent_placements_and_member_widths(self):
        result = self.read()
        self.assertEqual(result, json.loads(json.dumps(result)))
        for variant in ('C1', 'C2', 'D0', 'D1'):
            stores = [r for r in result['vptr_writes'] if r['variant'] == variant]
            self.assertEqual({r['offset']: r['address_point'] for r in stores}, self.points)
        self.assertEqual([(r['offset'], r['size'], r['initial_values']) for r in result['fields']],
                         [(260, 4, [2]), (280, 1, [])])
        self.assertEqual([t['this_adjustment'] for t in result['thunks']], [-8, -256, -256])
        self.assertEqual([t['primary_slot'] for t in result['thunks']], [0, 1, 2])
        self.assertEqual(result['ambiguities'][0]['offset'], 264)

    def test_wrong_spill_base_call_or_vptr_invalidates_entry(self):
        original = self.code[500]
        for replacement in (original.replace(b'\x8b\x4d\xe0', b'\x8b\x4d\xe4'),
                            original.replace(b'\xe8', b'\xe9', 1),
                            original.replace(word(5200), word(5300)),
                            b'\x90'+original[:-1]):
            self.code[500] = replacement
            result = self.read()
            self.assertNotIn('C1', {r['variant'] for r in result['vptr_writes']})
            self.assertEqual([r['offset'] for r in result['fields']], [280])

    def test_wrong_adjustment_or_destination_and_ambiguity(self):
        code = self.code[1240]
        for index in (3, 4, 8, 9):
            self.code[1240] = code[:index]+bytes([code[index] ^ 1])+code[index+1:]
            result = self.read()
            self.assertEqual(len(result['open_slots']), 1)
            self.assertEqual([r['offset'] for r in result['fields']], [260])
        self.code[1240] = code
        self.add('alias', 1200, self.code[1200])
        self.assertIn('ambiguous', self.read()['open_slots'][0]['reason'])

    def test_conflicting_evidence_and_stale_table(self):
        self.code[700] = self.code[700].replace(b'\xbf'+word(2), b'\xbf'+word(4))
        self.code[1300] = self.code[1300].replace(b'\x88\x90', b'\x89\x90')
        self.assertFalse(self.read()['fields'])
        with self.assertRaises(ValueError):
            camera.observe(None, None, self.image, dict(self.table, name='_ZTV1A'))
