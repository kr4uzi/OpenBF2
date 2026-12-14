"""Invented standard i386 object records, independent of installed compilers."""
from pathlib import Path
import struct
import tempfile
import unittest

from match.coff import COFF, Unusable


def symbol(name, offset=0, section=1, kind=0x20, storage=2, aux=b''):
    return struct.pack('<8sIhHBB', name, offset, section, kind, storage, len(aux)//18)+aux


def sized(name, offset, length, section=1):
    return symbol(name, offset, section, aux=struct.pack('<II10x', 0, length))


def obj(code, definitions, rels=(), *, selection=0, external=None, flags=0x60000020, length=None):
    # Section and its auxiliary record occupy indices 0 and 1. The reference
    # target at index 2 has a long name in the object string table.
    aux = struct.pack('<IHHIhBBH', len(code) if length is None else length, len(rels), 0, 0, 0,
                      selection, 0, 0)
    target = external or symbol(struct.pack('<II', 0, 4), section=0)
    symbols = symbol(b'.text', kind=0, storage=3, aux=aux)+target+definitions
    relocations = b''.join(struct.pack('<IIH', *r) for r in rels)
    names = b'?target@Example@@QAEXXZ\0'
    if selection:
        flags |= 0x1000
    start = 60+len(code)
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, start+len(relocations), len(symbols)//18, 0, 0)
    section = struct.pack('<8s6I2HI', b'.text', 0, 0, len(code), 60, start if rels else 0,
                          0, len(rels), 0, flags)
    return header+section+code+relocations+symbols+struct.pack('<I', 4+len(names))+names


def with_lines():
    code = b'\x90\x90\xc3\xcc'
    pointer = 60+len(code)
    lines = struct.pack('<IHIH', 3, 0, 2, 1)
    aux = struct.pack('<IIIIH', 5, 3, pointer, 0, 0)
    marker = struct.pack('<4xH12x', 9)
    symbols = (symbol(b'_entry', aux=aux)+symbol(b'.bf', kind=0, storage=101, aux=marker)
               +symbol(b'.lf', 2, kind=0, storage=101)+symbol(b'.ef', 3, kind=0, storage=101, aux=marker))
    data = bytearray(obj(code, symbols, selection=1))
    data[pointer:pointer] = lines
    symoff = pointer+len(lines)
    struct.pack_into('<I', data, 8, symoff)
    struct.pack_into('<I', data, 48, pointer)
    struct.pack_into('<H', data, 54, 2)
    struct.pack_into('<H', data, symoff+18+6, 2)
    return data


class COFFTests(unittest.TestCase):
    def test_line_records_confirm_size_without_extending_over_padding(self):
        data = with_lines()
        fn, = COFF(bytes(data)).functions['_entry']
        self.assertEqual((fn.basis, fn.error, fn.code), ('auxiliary TotalSize', '', b'\x90\x90\xc3'))
        symoff, = struct.unpack_from('<I', data, 8)
        for offset, value in ((48, 62), (64, 4), (70, 3), (symoff+4*18, 6),
                              (symoff+4*18+8, 70), (symoff+5*18, 0x41),
                              (symoff+7*18+8, 1), (symoff+8*18+8, 4)):
            with self.subTest(offset=offset), self.assertRaises(Unusable):
                changed = data.copy()
                changed[offset] = value
                COFF(bytes(changed))

    def test_isolated_comdat_preserves_all_bytes_and_relocation_identities(self):
        code = bytes.fromhex('e8 fc ff ff ff a1 78 56 34 12 c3 cc 90')
        data = obj(code, symbol(b'_foo'), [(6, 2, 6), (1, 2, 20)], selection=1)
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/'test.obj'
            path.write_bytes(data)
            image = COFF.read(path)
        self.assertEqual(image.data, data)
        f, = image.functions['_foo']
        self.assertEqual((f.code, f.section, f.offset, f.error), (code, 1, 0, ''))
        self.assertTrue(f.external)
        self.assertEqual(f.basis, 'isolated COMDAT')
        self.assertEqual([(r.offset, r.kind, r.addend) for r in f.relocations],
                         [(1, 20, 0xfffffffc), (6, 6, 0x12345678)])
        for r in f.relocations:
            self.assertTrue(r.target_external)
            self.assertTrue(r.target_procedure)
            self.assertEqual((r.target, r.symbol_index), ('?target@Example@@QAEXXZ', 2))

    def test_function_aux_size_owns_only_its_bytes(self):
        code = bytes.fromhex('cc 90 c3 cc 90 e8 00 00 00 00 c3 90')
        definitions = sized(b'a', 1, 2)+sized(b'b', 5, 6)
        image = COFF(obj(code, definitions, [(6, 3, 20)]))
        a, b = image.functions['a'][0], image.functions['b'][0]
        self.assertEqual((a.code, b.code), (code[1:3], code[5:11]))
        self.assertEqual(a.basis, 'auxiliary TotalSize')
        self.assertFalse(a.error or b.error)
        self.assertEqual(a.relocations, [])
        r, = b.relocations
        self.assertTrue(r.target_external)
        self.assertTrue(r.target_procedure)
        self.assertEqual((r.offset, r.target), (1, 'a'))

    def test_public_data_and_aliased_procedure_are_not_procedure_targets(self):
        for definitions in (symbol(b'data', section=2, kind=0),
                            sized(b'g', 0, 4, 2)+sized(b'alias', 0, 4, 2)):
            data = definitions.startswith(b'data')
            raw = bytearray(obj(bytes(4), symbol(b'f'), [(0, 2, 20)], selection=1, external=definitions))
            section = struct.pack('<8s6I2HI', b'.data' if data else b'.text', 0, 0, 4, 114,
                                  0, 0, 0, 0, 0xc0000040 if data else 0x60000020)
            raw[60:60] = section
            raw[114:114] = bytes(4)
            struct.pack_into('<H', raw, 2, 2)
            struct.pack_into('<I', raw, 8, 118)
            struct.pack_into('<II', raw, 40, 100, 104)
            f, = COFF(bytes(raw)).functions['f']
            r, = f.relocations
            self.assertTrue(r.target_external)
            self.assertFalse(r.target_procedure)

    def test_no_guessed_size_or_aliases(self):
        for definitions, selection in ((symbol(b'a'), 0), (symbol(b'a', 1), 2),
                                       (symbol(b'a')+symbol(b'b', 4), 1),
                                       (symbol(b'a')+symbol(b'alias'), 2),
                                       (symbol(b'a')+symbol(b'$label', 3, kind=0, storage=3), 1),
                                       (sized(b'a', 0, 5)+sized(b'b', 4, 2), 0),
                                       (sized(b'a', 0, 4)+sized(b'a', 4, 3), 0),
                                       (sized(b'a', 0, 0), 1), (sized(b'a', 0, 9), 0)):
            with self.subTest(definitions=definitions, selection=selection):
                image = COFF(obj(bytes(8), definitions, selection=selection))
                self.assertTrue(all(f.error for f in image.functions['a']))
        for changes in (dict(length=7), dict(selection=5), dict(flags=0x40000020)):
            image = COFF(obj(bytes(8), symbol(b'a'), **dict({'selection': 2}, **changes)))
            self.assertTrue(image.functions['a'][0].error)

    def test_relocation_crossing_either_edge_overlap_and_unknown_kind(self):
        for rels in ([(0, 2, 6)], [(5, 2, 20)], [(2, 2, 6), (3, 2, 6)], [(2, 2, 99)]):
            image = COFF(obj(bytes(10), sized(b'a', 2, 6), rels))
            self.assertTrue(image.functions['a'][0].error)

    def test_static_common_weak_and_section_targets_are_not_public(self):
        for target, index in ((symbol(b'local', section=-1, kind=0, storage=3), 2),
                              (symbol(b'common', 4, section=0, kind=0), 2),
                              (symbol(b'weak', section=0, storage=105, aux=bytes(18)), 2),
                              (None, 0)):
            image = COFF(obj(bytes(4), symbol(b'f', storage=3), [(0, index, 6)],
                             external=target, selection=2))
            f, = image.functions['f']
            self.assertFalse(f.external)
            self.assertFalse(f.relocations[0].target_external)
            self.assertFalse(f.relocations[0].target_procedure)

    def test_invalid_extents_names_and_aux_target(self):
        data = obj(bytes(4), symbol(b'f'), [(0, 2, 6)], selection=1)
        invalid = [b'', data[:-1], data[:-4], data.replace(b'\x4c\x01', b'\x64\x86', 1)]
        for pos, fmt, value in ((8, 'I', 12), (12, 'I', 0xffffffff), (16, 'H', 3),
                                (40, 'I', 61), (56, 'I', 0x61001020), (64, 'I', 1),
                                (68, 'I', 4), (74+36+4, 'I', 1), (74+72-1, 'B', 2)):
            changed = bytearray(data)
            struct.pack_into('<'+fmt, changed, pos, value)
            invalid.append(bytes(changed))
        for index, raw in enumerate(invalid):
            with self.subTest(index=index), self.assertRaises(Unusable):
                COFF(raw)
