"""Ground private source and class observations in small, inert PE inputs."""
from hashlib import sha256
import json
from pathlib import Path
import struct
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import Unusable
from match.pe import PE
from recon import editor_index as index
from recon.config import ReconError
from recon.retail_dispatch import highlow
from test_match_pe import DIR, TABLE, image


def sample(*, skip=(), kind=3, bases=2, guard=True):
    data = image()+bytearray(0x200)
    struct.pack_into('<8sIIII12xI', data, TABLE+80, b'.rw', 0x200, 0x3000, 0x200, 0x800, 0xc0000040)
    base = 0x400000
    pointers = []

    def offset(rva):
        return {1: 0x200, 2: 0x400, 3: 0x800}[rva >> 12]+(rva & 4095)

    def put(rva, blob):
        n = offset(rva)
        data[n:n+len(blob)] = blob

    def pointer(rva, target):
        pointers.append(rva)
        put(rva, struct.pack('<I', base+target))

    for rva in (0x2040, 0x2050):
        put(rva, struct.pack('<II', 0x3100, 0x3160))
    put(0x2060, b'MSVCP71.dll\0')
    put(0x3100, b'\0\0'+index.STRING_CTOR.encode()+b'\0')
    put(0x3160, b'\0\0'+index.STRING_DTOR.encode()+b'\0')
    put(0x20a0, b'\xffX:\\hidden\\Code\\BF2\\Test\\Thing.cpp\0')
    put(0x20d0, b'value > 0\0')
    put(0x20e0, b'Plain.h\0')

    # Guard and imported expression and filename string constructions.
    code = bytearray(b'\x74\0')

    def absolute(op, rva):
        code.extend(bytes.fromhex(op))
        pointers.append(0x1000+len(code))
        code.extend(struct.pack('<I', base+rva))

    absolute('68', 0x20d0)
    absolute('8d 4d e4 ff 15', 0x2050)
    absolute('68', 0x20a1)
    absolute('8d 4d c8 ff 15', 0x2050)
    code.extend(bytes.fromhex('8d 45 e4 50 6a 29 8d 4d c8 51 6a')+bytes([kind]))
    for target in (0x1070, 0x1074):
        code.extend(bytes.fromhex('8d 4d 80 e8'))
        code.extend(struct.pack('<i', target-(0x1000+len(code)+4)))
    absolute('8d 4d c8 ff 15', 0x2054)
    absolute('8d 4d e4 ff 15', 0x2054)
    if guard:
        code[1] = len(code)-2
    put(0x1000, code)
    put(0x1060, b'\xc7\x01')
    pointer(0x1062, 0x2184)
    put(0x1070, b'\xc3\0\0\0\xc3')

    # A vftable, complete object locator and preorder hierarchy (Thing, Root).
    pointer(0x2180, 0x2190)
    pointer(0x2184, 0x1070)
    pointer(0x2188, 0x1074)
    pointer(0x219c, 0x3000)
    pointer(0x21a0, 0x21b0)
    put(0x21b8, struct.pack('<I', bases))
    pointer(0x21bc, 0x21c0)
    for i, name in enumerate((b'Thing', b'Root')):
        descriptor, record = 0x3000+i*32, 0x21d0+i*24
        pointer(0x21c0+i*4, record)
        pointer(record, descriptor)
        put(record+4, struct.pack('<IIiII', 1-i, 0, -1, 0, 0))
        pointer(descriptor, 0x2184)
        put(descriptor+8, b'.?AV'+name+b'@sample@@\0')

    reloc = bytearray()
    for page in (0x1000, 0x2000, 0x3000):
        entries = [0x3000+field-page for field in pointers if page <= field < page+4096 and field not in skip]
        entries += [0]*(len(entries) % 2)
        reloc.extend(struct.pack('<II'+'H'*len(entries), page, 8+2*len(entries), *entries))
    put(0x3060, reloc)
    struct.pack_into('<II', data, DIR+5*8, 0x3060, len(reloc))
    return data


class EditorIndex(unittest.TestCase):
    def test_source_reference_and_assertion(self):
        result = index.inspect(PE(sample()))
        source, basename = result['paths']
        self.assertEqual(source, dict(project=True, path='Test/Thing.cpp', rva=0x20a1, xrefs=[0x1011]))
        self.assertEqual(basename['path'], 'Plain.h')
        self.assertFalse(basename['project'])
        self.assertNotIn('hidden', json.dumps(result))
        site, = result['assertions']
        self.assertEqual((site['expression'], site['line'], site['field_rva']), ('value > 0', 41, 0x1011))
        self.assertEqual(result['exports'], {'Export': 0x1008})

    def test_wrong_kind_guard_or_missing_pointer_does_not_certify_an_assertion(self):
        for args in (dict(kind=0), dict(guard=False), dict(skip=(0x1011,)), dict(skip=(0x1003,))):
            with self.subTest(args=args):
                self.assertFalse(index.inspect(PE(sample(**args)))['assertions'])

    def test_rtti_and_tables(self):
        pe = PE(sample())
        result = index.inspect(pe)
        self.assertEqual(index.tables(pe, highlow(pe)), result['tables'])
        table, = result['tables']
        self.assertEqual((table['name'], table['basis'], table['slots']),
                         ('sample::Thing', 'rtti', [0x1070, 0x1074]))
        self.assertEqual(table['stores'], [dict(offset=0, slot=0, field_rva=0x1062)])
        self.assertEqual(result['types'][0]['bases'], ['sample::Root'])

    def test_unverified_hierarchy_stays_anonymous(self):
        for args in (dict(bases=3), dict(skip=(0x2180,)), dict(skip=(0x21c4,))):
            with self.subTest(args=args):
                table, = index.inspect(PE(sample(**args)))['tables']
                self.assertEqual(table['basis'], 'relocated-run')
                self.assertIsNone(table['name'])
        self.assertEqual(index.inspect(PE(sample(skip=(0x2184,))))['tables'], [])

    def test_stripped_relocations_and_unbacked_exports(self):
        data = image()
        struct.pack_into('<I', data, 0x530, 0x3004)
        pe = index._Image(data)
        info = index.inspect(pe)
        self.assertFalse(info['highlow'] or info['assertions'] or info['tables'] or info['exports'])
        self.assertEqual(info['data_exports'], {'Export': 0x3004})
        with self.assertRaises(Unusable):
            pe.read_range(0x3004, 1)
        struct.pack_into('<I', data, 0x530, 0x3300)
        with self.assertRaises(ValueError):
            index._Image(data)

    def test_images_are_pinned_before_use(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        folder = root/'images'
        folder.mkdir()
        raw = image()
        path = folder/'Example_r.dll'
        path.write_bytes(raw)
        stamp = sha256(raw).hexdigest()
        source = dict(kind='test', sha256='x', size=1, select=[], output='images')
        settings = dict(sources=dict(editor=source))
        config = SimpleNamespace(root=root, data=settings)
        self.enterContext(patch.object(index.editor_units, '_mapping', return_value=(settings, {})))
        self.enterContext(patch.object(index.extract, 'run'))
        self.enterContext(patch.object(index.extract, 'read_lock', return_value={path.name: (len(raw), stamp)}))
        self.assertEqual(list(index._images(config)), [('editor', None, path.name, raw)])
        with self.assertRaisesRegex(ReconError, 'incomplete'):
            index.build(config)
        path.write_bytes(raw[:-1]+b'X')
        with self.assertRaisesRegex(ReconError, 'changed editor image'):
            list(index._images(config))
