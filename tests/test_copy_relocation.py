"""Versioned data imports in an i386 executable built entirely in memory."""
import struct
import unittest

from match import ELF, compare
from match_fixtures import Writer, u32


def result(*, addend=8, field=None, kind=1, candidate=None, original=None,
           dynamic=None, duplicate='', copy_offset=0x4000, copy_kind=5, versym=2,
           need_index=2, hash_value=0xd82440, next_aux=0, aux=16, flags=0,
           tag=None, bad_link=False, image=2, neighbour=None, other_address=0x4500,
           candidate_duplicate=None):
    p, o = Writer(image), Writer(1)
    entry = b'\xa1'+u32(0x4000+addend if field is None else field)+b'\xc3'
    pt = p.section('.text', entry, flags=6, address=0x1000)
    ot = o.section('.text', b'\xa1'+u32(addend)+b'\xc3', flags=6)
    p.symbol('read', 0x1000, 6, section=pt)
    o.symbol('read', 0, 6, section=ot)
    name = o.symbol(**dict(dict(name='storage', kind=0, section=0), **(candidate or {})))
    o.relocation(ot, [(1, name, kind)])
    if candidate_duplicate is not None:
        section = o.section('.data', bytes(16), flags=3)
        o.symbol('storage', **dict(dict(kind=1, size=16, section=section), **candidate_duplicate))

    bss = p.section('.bss', kind=8, flags=3, size=512, address=0x3f00)
    conflict = any((item or {}).get('section') == 3 for item in (original, dynamic))
    p.section('.other', kind=8, flags=3, size=128, address=0x4000 if conflict else other_address)
    definition = dict(name='storage@@LIB_1.0', value=0x4000, size=16, binding=2, kind=1, section=bss)
    p.symbol(**dict(definition, **(original or {})))
    if duplicate == 'static':
        p.symbol(**definition)
    pool = b'\0storage\0lib.so\0LIB_1.0\0'
    if neighbour is not None:
        second = struct.pack('<IIIBBH', len(pool), neighbour, 16, 33, 0, bss)
        pool += b'previous\0'
        p.symbol(**dict(definition, name='previous@@LIB_1.0', value=neighbour))
    strings = p.section('.dynstr', pool, kind=3, address=0x5000)
    data = dict(dict(value=0x4000, size=16, info=33, other=0, section=bss), **(dynamic or {}))
    sym = struct.pack('<IIIBBH', 1, data['value'], data['size'], data['info'], data['other'], data['section'])
    symbols = sym*2 if duplicate == 'dynamic' else sym
    if neighbour is not None:
        symbols += second
    dyn = p.section('.dynsym', bytes(16)+symbols, kind=11, address=0x6000, link=strings, entry=16)
    versions = bytes(2)+struct.pack('<H', versym)*(len(symbols)//16)
    p.section('.gnu.version', versions, kind=0x6fffffff, address=0x7000,
              link=strings if bad_link else dyn, entry=2)
    need = (struct.pack('<HHIII', 1, 1, 9, aux, 0) +
            struct.pack('<IHHII', hash_value, flags, need_index, 16, next_aux))
    p.section('.gnu.version_r', need, kind=0x6ffffffe, address=0x8000, link=strings, info=1)
    rel = u32(copy_offset)+u32(256+copy_kind)
    if neighbour is not None:
        rel += u32(neighbour)+u32(512+5)
    if duplicate == 'copy':
        rel += rel
    if duplicate == 'overlap':
        rel += u32(0x4004)+u32(8)
    p.section('.rel.dyn', rel, kind=9, address=0x9000, link=dyn, entry=8)
    tags = {1: 9, 5: 0x5000, 6: 0x6000, 10: len(pool), 11: 16, 17: 0x9000,
            18: len(rel), 19: 8, 0x6ffffff0: 0x7000, 0x6ffffffe: 0x8000, 0x6fffffff: 1}
    if tag is not None:
        tags[tag] = 0
    content = b''.join(u32(t)+u32(v) for t, v in tags.items())+bytes(8)
    p.section('.dynamic', content, kind=6, flags=3, address=0xa000, link=strings, entry=8)
    rows, _ = compare(ELF(p.build()), ELF(o.build()), name='read')
    return rows[0]


class CopyRelocationTests(unittest.TestCase):
    def reject(self, **options):
        with self.subTest(options=options):
            self.assertNotEqual(result(**options)['state'], 'exact')

    def test_versioned_copy_identifies_interior_address(self):
        row = result()
        self.assertEqual(row['state'], 'exact')
        field, = row['relocation_fields']
        self.assertEqual((field['kind'], field['addend']), ('R_386_32', 8))
        self.assertEqual(field['copy'], dict(kind='R_386_COPY', name='storage@@LIB_1.0',
                         address=0x4000, size=16, binding=2, section=2, relocation=0,
                         dynsym=[5, 1], symtab=[11, 2], library='lib.so', version='LIB_1.0', version_index=2))
        self.assertIn('verified', field['reason'])
        self.assertEqual(result(addend=0, candidate=dict(kind=1, size=16))['state'], 'exact')

    def test_exact_address_and_bounded_addend(self):
        for options in (dict(field=0x4000), dict(field=0x4018), dict(addend=16),
                        dict(addend=-1), dict(copy_offset=0x4004), dict(copy_kind=1),
                        dict(kind=2, field=0x4008-0x1001), dict(image=3)):
            self.reject(**options)

    def test_unique_objects_and_relocation(self):
        for what in ('copy', 'overlap', 'dynamic', 'static'):
            self.reject(duplicate=what)
        for attr in (dict(info=17), dict(info=32), dict(other=2), dict(size=0), dict(size=12),
                     dict(value=0x4004), dict(section=3)):
            self.reject(dynamic=attr)
        for attr in (dict(binding=1), dict(kind=0), dict(visibility=2), dict(size=12),
                     dict(value=0x4004), dict(section=3), dict(name='storage@LIB_1.0'),
                     dict(name='storage@@LIB_2.0')):
            self.reject(original=attr)

    def test_no_candidate_definition_or_local_binding(self):
        for attr in (dict(kind=2), dict(binding=0), dict(visibility=2), dict(section=1),
                     dict(value=1), dict(size=4), dict(name='other')):
            self.reject(candidate=attr)

    def test_version_must_be_default_and_linked(self):
        for options in (dict(versym=0x8002), dict(versym=1), dict(need_index=3),
                        dict(need_index=0x8002), dict(hash_value=0), dict(flags=2),
                        dict(aux=32), dict(next_aux=16), dict(bad_link=True),
                        dict(tag=1), dict(tag=17), dict(tag=0x6ffffffe)):
            self.reject(**options)

    def test_previous_copy_cannot_write_into_storage(self):
        self.reject(neighbour=0x3ff8)
        self.reject(neighbour=0x3ff1)
        self.reject(neighbour=0x400f)
        self.assertEqual(result(neighbour=0x3ff0)['state'], 'exact')
        self.assertEqual(result(neighbour=0x4010)['state'], 'exact')

    def test_storage_requires_unique_allocated_section_across_entire_copy(self):
        self.reject(other_address=0x4000)
        self.reject(other_address=0x400f)
        self.reject(other_address=0x3f81)
        self.assertEqual(result(other_address=0x4010)['state'], 'exact')

    def test_undefined_reference_must_be_the_only_nonlocal_candidate_symbol(self):
        self.reject(candidate_duplicate={})
        self.reject(candidate_duplicate=dict(binding=2))
        self.reject(candidate_duplicate=dict(kind=0, section=0, size=0))
        self.assertEqual(result(candidate_duplicate=dict(binding=0))['state'], 'exact')

    def test_a_copy_without_a_versioned_name_is_neither_a_copy_nor_established_by_name(self):
        # The dynamic linker writes the copy; only the version evidence above can establish it.
        for options in (dict(), dict(versym=0x8002), dict(candidate=dict(visibility=2)),
                        dict(candidate_duplicate={}), dict(duplicate='copy'), dict(image=3)):
            with self.subTest(options=options):
                row = result(original=dict(name='storage'), **options)
                self.assertEqual((row['state'], row['data']), ('unverified', 'unverified'))
                self.assertNotIn('copy', row['relocation_fields'][0])
                self.assertNotIn('by_name', row)
        # Spelling the versioned name in the candidate reaches neither rule.
        for options in (dict(), dict(versym=0x8002), dict(candidate=dict(name='storage@@LIB_1.0', visibility=2))):
            with self.subTest(options=options):
                row = result(**dict(dict(candidate=dict(name='storage@@LIB_1.0')), **options))
                self.assertEqual((row['state'], row['data']), ('unverified', 'unverified'))
                self.assertNotIn('by_name', row)

    def test_ordinary_bss_beside_a_copy_is_established_by_name(self):
        # The copy relocation writes another object; the storage itself is written by no relocation.
        row = result(original=dict(name='storage'), copy_offset=0x4100)
        self.assertEqual((row['state'], [n['name'] for n in row['by_name']]), ('exact', ['storage']))
        self.assertNotIn('copy', row['relocation_fields'][0])
        row = result(original=dict(name='storage'), copy_offset=0x4100, addend=20)
        self.assertEqual((row['state'], row['data']), ('unverified', 'unverified'))
        self.assertNotIn('by_name', row)
