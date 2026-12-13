"""Windows function checks over complete synthetic PE, PDB and COFF inputs."""
from contextlib import redirect_stderr, redirect_stdout
from hashlib import sha256
import io
import json
from pathlib import Path
import struct
import tempfile
import unittest

from match.__main__ import main
from match.coff import COFF
from match.elf import Unusable
from match.pe import PE
from match.windows import compare, render
from test_match_coff import obj, symbol
from test_match_pdb import pdb_image
from test_match_pe import image


ENTRIES = (('_caller', 0, 6), ('_target', 16, 4), ('_other', 24, 4))


def fixture(kind=20, target=b'_target', addend=0, destination=0x1010):
    data = image()
    field = {20: destination-0x1005, 6: 0x400000+destination, 7: destination}[kind]
    data[0x200:0x206] = b'\xe8'+struct.pack('<I', field & 0xffffffff)+b'\xc3'
    code = b'\xe8'+struct.pack('<I', addend)+b'\xc3'
    candidate = obj(code, symbol(b'_caller'), [(1, 2, kind)], selection=1,
                    external=symbol(target, section=0))
    return PE(data), COFF(candidate)


def hints(pe, entries=ENTRIES):
    functions = {name: dict(rva=0x1000+offset, size=size, evidence='test record')
                 for name, offset, size in entries}
    return json.dumps(dict(version=1, program_sha256=sha256(pe.data).hexdigest(),
                           functions=functions)).encode()


class WindowsTests(unittest.TestCase):
    def setUp(self):
        self.pdb = pdb_image(ENTRIES)

    def test_all_address_kinds_and_addends(self):
        for kind in (20, 6, 7):
            for addend in (0, 2):
                with self.subTest(kind=kind, addend=addend):
                    pe, candidate = fixture(kind, addend=addend, destination=0x1010+addend)
                    (row,), code = compare(pe, candidate, all_functions=True, pdb=self.pdb)
                    self.assertEqual((code, row['state'], row['percentage']), (0, 'exact', 100))
                    self.assertTrue(row['verified_boundary'])
                    self.assertEqual(row['relocation_fields'][0]['state'], 'equal')
                    self.assertEqual(row['equal_bytes'], 6)

    def test_changed_target_costs_whole_field(self):
        for options in (dict(target=b'_other'), dict(destination=0x1018), dict(addend=1)):
            (row,), code = compare(*fixture(**options), name='_caller', pdb=self.pdb)
            self.assertEqual((code, row['state'], row['first_differing_offset']), (1, 'different', 1))
            self.assertEqual(row['equal_bytes'], 2)
            self.assertEqual(row['differing_plain_bytes'], 0)
            self.assertIn('target differs', '\n'.join(render([row])))

    def test_import_name_is_diagnostic_even_with_matching_pdb(self):
        for target in (b'__imp_X', b'__imp_Y'):
            pe, candidate = fixture(kind=6, target=target, destination=0x2050)
            pe = PE(pe.data.replace(b'Import\0', b'X\0'+bytes(5)))
            (row,), code = compare(pe, candidate, name='_caller', pdb=self.pdb)
            field, = row['relocation_fields']
            self.assertEqual((code, row['state'], row['equal_bytes']), (1, 'unverified', 2))
            self.assertEqual(field['original_import'], {'library': 'Fixture.dll', 'name': 'X'})
            self.assertIn('Fixture.dll!X', '\n'.join(render([row])))

    def test_unknown_and_out_of_range_targets_earn_no_credit(self):
        for options in (dict(target=b'_data'), dict(addend=4, destination=0x1014),
                        dict(addend=0xffffffff, destination=0x100f)):
            (row,), code = compare(*fixture(**options), name='_caller', pdb=self.pdb)
            self.assertEqual((code, row['state'], row['equal_bytes']), (1, 'unverified', 2))
            self.assertEqual(row['relocation_fields'][0]['state'], 'unresolved')
            self.assertIsNone(row['first_differing_offset'])

    def test_plain_bytes_and_partial_original_fields(self):
        pe, candidate = fixture()
        data = bytearray(pe.data)
        data[0x205] ^= 1
        (row,), code = compare(PE(data), candidate, name='_caller', pdb=self.pdb)
        self.assertEqual((code, row['state'], row['equal_bytes']), (1, 'different', 5))
        self.assertEqual((row['first_differing_offset'], row['differing_plain_bytes']), (5, 1))
        for size, earned in [(1, 1), (3, 1), (5, 5), (7, 6)]:
            pdb = pdb_image((('_caller', 0, size), *ENTRIES[1:]))
            (row,), code = compare(pe, candidate, name='_caller', pdb=pdb)
            self.assertEqual((code, row['state'], row['equal_bytes']), (1, 'different', earned))
            self.assertAlmostEqual(row['percentage'], 100*earned/max(6, size), places=5)

    def test_hints_never_prove_a_procedure_or_relocation(self):
        pe, candidate = fixture()
        (row,), code = compare(pe, candidate, name='_caller', hints=hints(pe))
        self.assertEqual((code, row['state'], row['equal_bytes']), (1, 'unverified', 2))
        self.assertFalse(row['verified_boundary'])
        field, = row['relocation_fields']
        self.assertEqual(field['original_target_rva'], field['expected_target_rva'])
        self.assertEqual(field['state'], 'unresolved')
        raw = COFF(obj(b'AAAA', symbol(b'_target'), selection=1))
        (row,), code = compare(pe, raw, name='_target', hints=hints(pe))
        self.assertEqual((code, row['state'], row['percentage']), (1, 'unverified', 100))
        self.assertIn('provisional', '\n'.join(render([row])))
        (row,), code = compare(pe, raw, name='_target')
        self.assertEqual((code, row['state'], row['percentage']), (1, 'unverified', None))
        (row,), code = compare(pe, raw, name='_target', pdb=self.pdb)
        self.assertEqual((code, row['state']), (0, 'exact'))

    def test_invalid_hints_and_mixed_evidence_fail_closed(self):
        pe, candidate = fixture()
        good = hints(pe)
        for data in (good.replace(b'"version": 1', b'"version": 1, "version": 1'),
                     good.replace(sha256(pe.data).hexdigest().encode(), b'0'*64),
                     hints(pe, [('_caller', 0, 8), ('_other', 7, 4)]),
                     hints(pe, [('_caller', 127, 2)]), hints(pe, [('_caller', 4096, 2)]),
                     hints(pe, [('_caller', 0, True)]), hints(pe, [('_caller', 0, 0)]),
                     good.replace(b'"test record"', b'""'), b'{}', b'[]'):
            with self.subTest(data=data), self.assertRaises(Unusable):
                compare(pe, candidate, name='_caller', hints=data)
        with self.assertRaises(Unusable):
            compare(pe, candidate, name='_caller', hints=good, pdb=self.pdb)

    def test_unusable_definitions(self):
        pe, candidate = fixture()
        bad = COFF(obj(bytes(6), symbol(b'_caller'), [(0, 2, 35)], selection=1))
        private = COFF(obj(bytes(6), symbol(b'_caller', storage=3), selection=1))
        for name, objfile in (('missing', candidate), ('_caller', bad), ('_caller', private)):
            (row,), code = compare(pe, objfile, name=name, pdb=self.pdb)
            self.assertEqual((code, row['state'], row['percentage']), (2, 'unusable', None))

    def test_cli(self):
        pe, candidate = fixture()
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for file, data in [('original', pe.data), ('candidate', candidate.data),
                               ('debug', self.pdb), ('ranges', hints(pe))]:
                (root/file).write_bytes(data)
            args = ['function', '--program', str(root/'original'), '--object', str(root/'candidate')]
            output = io.StringIO()
            with redirect_stdout(output):
                self.assertEqual(main(args+['--pdb', str(root/'debug'), '--all', '--json']), 0)
            self.assertEqual(json.loads(output.getvalue())[0]['state'], 'exact')
            with redirect_stdout(output):
                self.assertEqual(main(args+['--hints', str(root/'ranges'), '--name', '_caller']), 1)
            self.assertIn('provisional', output.getvalue())
            with redirect_stderr(io.StringIO()):
                self.assertEqual(main(args+['--file-record', '2', '--all']), 2)
                self.assertEqual(main(args+['--pdb', str(root/'ranges'), '--all']), 2)
                (root/'original').write_bytes(b'\x7fELF')
                self.assertEqual(main(args+['--pdb', str(root/'debug'), '--all']), 2)
