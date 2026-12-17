"""Independent ELF and listing fixtures for private class observations."""
from hashlib import sha256
import json
import sqlite3
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_class_inventory as inv
from recon.config import ReconError


HEADER = b"""class A {
public:
    virtual int getWord() const;
    virtual void change() = 0;
};
class B : public A {
public:
    B();
    virtual int getWord() const;
    void put(int);
    void extra();
    void outer() { void nested(); }
};
"""
GETTER = bytes.fromhex('55 89 e5 8b 45 08 5d 8b 40 04 c3')


def _image():
    writer = Writer(2)
    text = writer.section('.text', GETTER+b'\xc3'*64, flags=6, address=0x1000)
    entries = {'_ZNK1B7getWordEv': 'B::getWord() const', '_ZNK1A7getWordEv': 'A::getWord() const',
               '_ZN1BC1Ev': 'B::B()', '_ZN1BC2Ev': 'B::B()', '_ZN1B3putEj': 'B::put(unsigned int)',
               '_ZN2ns4freeEv': 'ns::free()'}
    for i, name in enumerate(entries):
        writer.symbol(name, 0x1000+16*i if i < 2 else 0x1010+i, 1 if i else len(GETTER), section=text)
    blobs = [
        ('_ZTVN10__cxxabiv117__class_type_infoE', 0x2000, bytes(16)),
        ('_ZTVN10__cxxabiv120__si_class_type_infoE', 0x2010, bytes(16)),
        ('_ZTS1A', 0x2020, b'1A\0'), ('_ZTS1B', 0x2024, b'1B\0'),
        ('_ZTI1A', 0x2030, u32(0x2008)+u32(0x2020)),
        ('_ZTI1B', 0x2040, u32(0x2018)+u32(0x2024)+u32(0x2030)),
        ('_ZTV1A', 0x2050, u32(0)+u32(0x2030)+u32(0x1010)+u32(0)),
        ('_ZTV1B', 0x2060, u32(0)+u32(0x2040)+u32(0x1000)+u32(0)),
    ]
    data = bytearray(128)
    for _, address, blob in blobs:
        data[address-0x2000:address-0x2000+len(blob)] = blob
    section = writer.section('.rodata', bytes(data), address=0x2000)
    for name, address, blob in blobs:
        writer.symbol(name, address, len(blob), kind=1, section=section)
    image = ELF(writer.build())
    indexed = [dict(name=s.name, symbol_table=s.table, symbol_index=s.index,
                    address=s.value, size=s.size, prototype=entries[s.name])
               for s in image.symtab if s.kind == 2]
    return image, indexed


class ClassInventory(unittest.TestCase):
    def setUp(self):
        self.image, self.indexed = _image()
        self.config = SimpleNamespace(data={'reference': {'commit': 'a'*40}})
        self.headers = {'B.h': HEADER}
        self.enterContext(patch.object(inv.retail, '_original', return_value=(self.image, 'b'*64)))

    def lookup(self):
        db = sqlite3.connect(':memory:')
        db.execute('CREATE TABLE functions(name TEXT, metadata TEXT)')
        for entry in self.indexed:
            db.execute('INSERT INTO functions VALUES (?,?)', (entry['name'], json.dumps(entry)))
        with patch.object(inv.disasm, 'open_index', return_value=db) as get:
            result = inv.inventory(self.config, headers=('a'*40, self.headers))
            get.assert_called_once_with(self.config, 'bf2-linux-ia32', expected_sha='b'*64)
            return result

    def test_one_join_includes_overrides_missing_methods_and_unresolved_slots(self):
        data = self.lookup()
        self.indexed.reverse()
        self.assertEqual(data, self.lookup())
        self.assertEqual(data, json.loads(json.dumps(data)))
        a, b = data['classes']  # The namespace function must not invent a class.
        self.assertEqual(a['derived'], ['B'])
        self.assertEqual(a['extra'], [])  # No out-of-line pure virtual body expected.
        self.assertEqual(b['bases'], [dict(name='A', offset=0, public=True)])
        self.assertEqual(b['header_sha256'], sha256(HEADER).hexdigest())
        self.assertEqual(b['missing'], ['B::put(unsigned int)'])
        self.assertEqual(b['extra'], ['void extra()', 'void outer()', 'void put(int)'])
        self.assertEqual(b['slots'][0]['replaces'], 'A::getWord() const')
        self.assertEqual(b['slots'][1]['targets'], [])
        self.assertIn('ambiguous or unnamed virtual targets', b['issues'])
        self.assertEqual(b['fields'], [dict(offset=4, size=4, access='word load', getters=['B::getWord() const'])])
        ctor, getter, put = b['methods']
        self.assertEqual(ctor['prototype'], 'B::B()')
        self.assertEqual(len(ctor['symbols']), 2)
        self.assertIs(getter['virtual'], True)
        self.assertIsNone(put['header_line'])
        self.assertEqual(data['summary']['replaced_slots'], 1)

    def test_ambiguous_header_cannot_choose_or_issue_signature_differences(self):
        self.headers.update({'duplicate.h': HEADER})
        row = self.lookup()['classes'][1]
        self.assertIsNone(row['header'])
        self.assertIsNone(row['header_sha256'])
        self.assertEqual(row['missing'], [])
        self.assertIn('ambiguous declaration', row['issues'])

    def test_keep_unsupported_and_missing_declarations_separate(self):
        self.headers['B.h'] = HEADER.replace(b'put(int)', b'put(void (*cb)(int))')
        row = self.lookup()['classes'][1]
        self.assertEqual(row['unresolved'], ['put'])
        self.assertFalse(row['missing'])
        self.headers = {'stub.h': b'struct Other { int x; };'}
        a, b, other = self.lookup()['classes']
        self.assertIsNone(a['header'])
        self.assertTrue(b['linked'])
        self.assertFalse(other['linked'])
        self.assertIn('missing declaration', b['issues'])

    def test_changed_listing_or_revision_is_rejected(self):
        self.indexed[0]['size'] += 1
        with self.assertRaisesRegex(ReconError, 'identity'):
            self.lookup()
        with self.assertRaisesRegex(ReconError, 'revision'):
            inv.inventory(self.config, headers=('unknown', self.headers))
        with patch.object(inv.disasm, 'open_index', return_value=None):
            with self.assertRaisesRegex(ReconError, 'missing Linux'):
                inv.inventory(self.config, headers=('a'*40, self.headers))

    def test_parameter_resolution_and_cv(self):
        known = {'ns::Arg', 'ns::B::Arg'}
        self.assertEqual(inv._signature('ns::B', dict(name='f', parameters='const Arg& arg', const=True), known),
                         ('f', True, ('ns::B::Arg const&',)))
        with self.assertRaisesRegex(ValueError, 'constructor'):
            inv._method('_ZN1BC1Ev', 'Wrong::Wrong()')
        with self.assertRaises(ValueError):
            inv._method('_ZNK1B7getWordEv', 'B::getWord()')

    def test_observe_only_complete_loads_or_addresses(self):
        for operation, expected in [('0f b6 80 28 02 00 00', (0x228, 1, 'zero extend')),
                                    ('05 ac 00 00 00', (0xac, None, 'address')),
                                    ('83 c0 04', (4, None, 'address')), ('d9 40 08', (8, 4, 'floating load')),
                                    ('dd 40 08', (8, 8, 'floating load')), ('d9 48 08', None),
                                    ('83 c0 ff', None), ('8b 41 04', None), ('8b 40 04 8b 40 08', None)]:
            code = GETTER[:7]+bytes.fromhex(operation)+b'\xc3'
            self.assertEqual(inv._access(code), expected)
            self.assertIsNone(inv._access(code+b'\x90'))
            self.assertIsNone(inv._access(b'\x90'+code))
