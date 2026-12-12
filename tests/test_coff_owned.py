"""Runtime ownership proofs from invented archives, objects and PE images."""
import contextlib
import hashlib
import io
from pathlib import Path
import struct
import tempfile
import tomllib
import unittest
from unittest.mock import patch

from recon import coffproof as cp, kitproof, toolchains as tc
from recon.config import ReconError
from support import PACKAGE_ROOT, RootCase
import test_media_kits as media_tests
from test_media_kits import original


def archive(members):
    result = b'!<arch>\n'
    for name, data in members:
        header = (name.ljust(16)+'0'.ljust(12)+'0'.ljust(6)+'0'.ljust(6)+
                  '100644'.ljust(8)+str(len(data)).ljust(10)+'`\n')
        result += header.encode()+data+(b'\n' if len(data) & 1 else b'')
    return result


def obj(code, *, functions=(('_entry',0),), relocations=(), undefined=(), flags=0x60000020):
    """Relocations use symbol indexes; functions precede undefined symbols."""
    rawoff = 60
    reloff = rawoff+len(code)
    syms = [(name,value,1,0x20) for name,value in functions]+[(name,0,0,0) for name in undefined]
    symbols = b''; strings = b''
    for name, value, section, typ in syms:
        encoded = name.encode()
        if len(encoded) > 8:
            raw = struct.pack('<II',0,4+len(strings)); strings += encoded+b'\0'
        else:
            raw = encoded.ljust(8,b'\0')
        symbols += struct.pack('<8sIhHBB',raw,value,section,typ,2,0)
    rels = b''.join(struct.pack('<IIH',*r) for r in relocations)
    header = struct.pack('<HHIIIHH',0x14c,1,0,reloff+len(rels),len(syms),0,0)
    section = struct.pack('<8sIIIIIIHHI',b'.text',0,0,len(code),rawoff,reloff,0,len(relocations),0,flags)
    return header+section+code+rels+symbols+struct.pack('<I',4+len(strings))+strings


def executable(text, *, entry=0x1000, extra=b'', imported='Fixture', executable_text=True):
    """One text section, one non-code section, and a bounded import directory."""
    header = bytearray(original()[:0x400])
    struct.pack_into('<HHIIIHH',header,0x104,0x14c,3,0,0,0,224,2)
    opt = 0x118
    header[opt:opt+224] = bytes(224)
    struct.pack_into('<HBB',header,opt,0x10b,7,10)
    struct.pack_into('<I',header,opt+16,entry)
    struct.pack_into('<I',header,opt+28,0x400000)
    struct.pack_into('<I',header,opt+60,0x400)
    struct.pack_into('<I',header,opt+92,16)
    struct.pack_into('<II',header,opt+104,0x3000,40)
    imports = bytearray(0x100)
    struct.pack_into('<IIIII',imports,0,0x3040,0,0,0x3060,0x3050)
    struct.pack_into('<II',imports,0x40,0x3080,0)
    struct.pack_into('<II',imports,0x50,0x3080,0)
    imports[0x60:0x6c] = b'FIXTURE.dll\0'
    name = imported.encode()+b'\0'
    imports[0x82:0x82+len(name)] = name
    offset = 0x400
    for i,(name,rva,data,flags) in enumerate([
            (b'.text',0x1000,text,0x60000020 if executable_text else 0x40000040),
            (b'.data',0x2000,extra,0x40000040),
            (b'.idata',0x3000,bytes(imports),0x40000040)]):
        struct.pack_into('<8sIIIIIIHHI',header,opt+224+i*40,name,len(data),rva,len(data),offset,0,0,0,0,flags)
        offset += len(data)
    return bytes(header)+text+extra+imports


def import_object(symbol='_Fixture@4', dll='FIXTURE.dll', *, exported=None):
    payload = symbol.encode()+b'\0'+dll.encode()+b'\0'
    if exported is not None:
        payload += exported.encode()+b'\0'
    return struct.pack('<HHHHIIHH',0,0xffff,0,0x14c,0,len(payload),0,(4 if exported is not None else 3) << 2)+payload


def fixture(*, dir_add=3, rel_add=-7, import_symbol='__imp__Fixture@4', import_kind=6):
    code = bytearray(range(40,80))
    struct.pack_into('<I',code,4,dir_add & 0xffffffff)
    struct.pack_into('<I',code,16,rel_add & 0xffffffff)
    struct.pack_into('<I',code,24,0)
    target = bytes(range(100,132))
    object_data = obj(bytes(code)+target, functions=(('_entry',0),('__target',40)),
                      undefined=(import_symbol,'unknown'),
                      relocations=((4,1,6),(16,1,20),(24,2,import_kind),(32,3,6)))
    # Preserve the unknown target's field: it is masked but not checked.
    image_code = bytearray(code+target)
    struct.pack_into('<I',image_code,4,0x401028+dir_add)
    struct.pack_into('<I',image_code,16,(0x1028-(0x1010+4)+rel_add) & 0xffffffff)
    struct.pack_into('<I',image_code,24,0x403050 if import_kind == 6 else 0x3050)
    lib = archive([('/',b'linker'),('/',b'linker2'),('code.obj/',object_data), ('import/', import_object(import_symbol[len('__imp_'):]))])
    spec = {'library':'lib/runtime.lib','entry':'_entry','pieces':{'_entry':'code.obj','__target':'code.obj'}}
    return lib, spec, executable(bytes(image_code)), object_data


def declared_fixture(*imports):
    _, spec, data, object_data = fixture()
    library = cp.archive(archive([('code.obj/', object_data)]))
    spec['import_libraries'] = ['lib/system.lib']
    extra = cp.archive(archive(list(imports)))
    return library, spec, data, {'lib/system.lib': extra}


class CoffOwnedTests(unittest.TestCase):
    def compare(self, lib=None, spec=None, data=None):
        a,b,c,_ = fixture()
        library = cp.archive(a if lib is None else lib)
        if not library.imports:
            library.imports.update(cp.archive(a).imports)
        return cp.compare(library, b if spec is None else spec, c if data is None else data)

    def test_unique_anchored_proof_and_report(self):
        report = self.compare()
        self.assertTrue(report['passed'])
        self.assertEqual(report['counts'],dict(equal=2,different=0,imports_equal=1,imports_different=0,not_checked=1))
        text = cp.report_text(report)
        for value in ('Original SHA-256:', 'Entry point: PASS', 'size 40; unmasked 24', 'RVA 0x1000; PASS',
                      'Cross-references: equal 2, different 0, imports equal 1, imports different 0, not checked 1'):
            self.assertIn(value,text)

    def test_unique_match_requires_one_hit_including_overlaps(self):
        for code,text,hits in [(b'A'*16,b'B'*32,0),(b'A'*16,b'A'*16+b'B'*8+b'A'*16,2),
                               (b'A'*16,b'A'*17,2)]:
            spec = {'library':'lib/a.lib','entry':'_entry','pieces':{'_entry':'x.obj'}}
            lib = archive([('x.obj/',obj(code))])
            report = self.compare(lib,spec,executable(text))
            self.assertFalse(report['passed'])
            self.assertIn(str(hits)+' hits',report['rows'][0]['error'])

    def test_only_executable_sections_searched(self):
        lib,spec,data,_ = fixture()
        image = cp.Executable(data)
        text = image.sections[0][4]
        report = self.compare(lib,spec,executable(text,extra=text))
        self.assertTrue(report['passed'])
        report = self.compare(lib,spec,executable(b'absent',extra=text))
        self.assertFalse(report['passed'])
        self.assertEqual(report['rows'][0]['hits'],[])
        self.assertFalse(self.compare(lib,spec,executable(text,executable_text=False))['passed'])

    def test_masked_fields_are_ignored_during_search(self):
        lib,spec,data,_ = fixture()
        changed = bytearray(data)
        changed[0x400+32:0x400+36] = b'xxxx'  # unknown target, still masked
        report = self.compare(lib,spec,bytes(changed))
        self.assertTrue(report['passed'])
        self.assertEqual(next(r for r in report['rows'] if r['name']=='_entry')['hits'],[0x1000])

    def test_unknown_relocation_fails_claim(self):
        _,spec,data,object_data = fixture()
        changed = bytearray(object_data)
        start, = struct.unpack_from('<I',changed,44)
        struct.pack_into('<H',changed,start+8,99)
        report = self.compare(archive([('code.obj/',bytes(changed))]),spec,data)
        self.assertFalse(report['passed'])
        self.assertIn('unknown relocation type 99',cp.report_text(report))

    def test_trivial_claim_and_trailing_padding(self):
        for code in (b'A'*15, b'A'*15+b'\xcc\x90'*20):
            report = self.compare(archive([('x.obj/',obj(code))]),
                                  {'library':'lib/a','entry':'_entry','pieces':{'_entry':'x.obj'}},
                                  executable(code))
            self.assertIn('trivial claimed piece',report['rows'][0]['error'])
        piece = cp.object_pieces(obj(b'A'*8+b'\x90'+b'B'*8+b'\xcc\x90'),'x.obj')[0]
        self.assertEqual(len(piece.code),17)
        self.assertEqual(piece.unmasked,17)

    def test_triviality_counts_only_unmasked_bytes(self):
        code = bytes(range(40,60))
        object_data = obj(code,undefined=('one','two'),relocations=((0,1,6),(4,2,20)))
        report = self.compare(archive([('x.obj/',object_data)]),
                              {'library':'lib/a','entry':'_entry','pieces':{'_entry':'x.obj'}},executable(code))
        self.assertEqual(report['rows'][0]['piece'].unmasked,12)
        self.assertIn('trivial claimed piece',cp.report_text(report))
        self.assertFalse(report['passed'])

    def test_entry_address_and_declared_entry(self):
        lib,spec,data,_ = fixture()
        data = bytearray(data);struct.pack_into('<I',data,0x118+16,0x1028)
        report = self.compare(lib,spec,bytes(data))
        self.assertFalse(report['entry_ok']);self.assertFalse(report['passed'])
        spec['entry'] = 'another'
        with self.assertRaisesRegex(ReconError,'entry must be among'): cp.validate(spec)

    def test_cross_reference_wrong_by_one_byte_fails_piece(self):
        lib,spec,data,_ = fixture()
        for off in (4,16):
            changed = bytearray(data)
            field, = struct.unpack_from('<I',changed,0x400+off)
            struct.pack_into('<I',changed,0x400+off,field+1)
            report = self.compare(lib,spec,bytes(changed))
            self.assertEqual(report['counts']['different'],1)
            self.assertFalse(report['passed'])
            self.assertIn('cross-reference differs: __target',cp.report_text(report))

    def test_dir32_rel32_addends_and_dir32nb(self):
        for add in (0,13,-13):
            with self.subTest(add=add):
                lib,spec,data,_ = fixture(dir_add=add,rel_add=add)
                report = self.compare(lib,spec,data)
                self.assertTrue(report['passed'])
                self.assertEqual(report['counts']['equal'],2)
        lib,spec,data,_ = fixture(import_kind=7)
        self.assertTrue(self.compare(lib,spec,data)['passed'])

    def test_import_name_and_decoration_suffix(self):
        lib,spec,data,_ = fixture()
        text = cp.Executable(data).sections[0][4]
        report = self.compare(lib,spec,executable(text,imported='Another'))
        self.assertFalse(report['passed'])
        self.assertEqual(report['counts']['imports_different'],1)
        for symbol in ('__imp__Fixture','__imp__Fixture@4','__imp__Fixture@128'):
            lib,spec,data,_ = fixture(import_symbol=symbol)
            self.assertTrue(self.compare(lib,spec,data)['passed'])

    def test_declared_import_library_equal_case_insensitive_dll_and_report(self):
        blob = archive([('import/', import_object(dll='fixture.DLL'))])
        report = cp.compare(*declared_fixture(('import/', import_object(dll='fixture.DLL'))))
        self.assertTrue(report['passed'])
        self.assertEqual(report['counts']['imports_equal'], 1)
        text = cp.report_text(report)
        self.assertIn('Import library: `lib/system.lib`; SHA-256: `'+hashlib.sha256(blob).hexdigest()+'`', text)
        self.assertIn("__imp__Fixture@4: expected ('fixture.DLL', 'Fixture') (from lib/system.lib)", text)
        self.assertIn('Cross-references: equal 2, different 0, imports equal 1, imports different 0, not checked 1', text)

    def test_declared_import_wrong_dll_or_name_is_different(self):
        for member in (import_object(dll='OTHER.dll'), import_object(exported='fixture')):
            with self.subTest(member=member):
                report = cp.compare(*declared_fixture(('import/', member)))
                self.assertFalse(report['passed'])
                self.assertEqual(report['counts']['imports_different'], 1)
                self.assertEqual(report['counts']['imports_equal'], 0)
                self.assertIn('from lib/system.lib', cp.report_text(report))

    def test_import_absent_from_all_declared_libraries_stays_strict(self):
        for declared in (False, True):
            library, spec, data, libraries = declared_fixture()
            if not declared:
                del spec['import_libraries']
            with self.subTest(declared=declared):
                report = cp.compare(library, spec, data, libraries)
                self.assertFalse(report['passed'])
                self.assertEqual(report['counts']['imports_different'], 1)
                self.assertIn('__imp__Fixture@4: expected None (no declared library has it)', cp.report_text(report))

    def test_conflicting_import_declarations_name_symbol_and_both_libraries(self):
        for own in (False, True):
            for other in (import_object(dll='OTHER.dll'), import_object(exported='Another')):
                library, spec, data, libraries = declared_fixture(('import/', other))
                if own:
                    library.imports.update(cp.archive(fixture()[0]).imports)
                    origin = spec['library']
                else:
                    origin = 'lib/first.lib'
                    spec['import_libraries'].insert(0, origin)
                    libraries[origin] = cp.archive(archive([('import/', import_object())]))
                with self.subTest(own=own, other=other), self.assertRaises(ReconError) as error:
                    cp.compare(library, spec, data, libraries)
                self.assertIn('__imp__Fixture@4', str(error.exception))
                self.assertIn(origin, str(error.exception))
                self.assertIn('lib/system.lib', str(error.exception))

    def test_conflicting_unused_import_also_refused(self):
        library, spec, data, libraries = declared_fixture(('unused/', import_object('_Unused@0', 'OTHER.dll')))
        library.imports.update(cp.archive(archive([('unused/', import_object('_Unused@0'))])).imports)
        with self.assertRaisesRegex(ReconError, '__imp__Unused@0'):
            cp.compare(library, spec, data, libraries)

    def test_matching_declarations_keep_own_library_then_declared_order(self):
        library, spec, data, libraries = declared_fixture(('import/', import_object(dll='fixture.DLL')))
        spec['import_libraries'].append('lib/last.lib')
        libraries['lib/last.lib'] = cp.archive(archive([('import/', import_object())]))
        first = cp.compare(library, spec, data, libraries)
        self.assertTrue(first['passed'])
        self.assertIn('from lib/system.lib', cp.report_text(first))
        library.imports.update(cp.archive(fixture()[0]).imports)
        report = cp.compare(library, spec, data, libraries)
        self.assertTrue(report['passed'])
        self.assertIn('from lib/runtime.lib', cp.report_text(report))
        self.assertNotIn('from lib/system.lib', cp.report_text(report))

    def test_declared_library_must_be_loaded_and_undeclared_library_is_ignored(self):
        library, spec, data, libraries = declared_fixture(('import/', import_object()))
        with self.assertRaisesRegex(ReconError, 'import library not loaded: lib/system.lib'):
            cp.compare(library, spec, data)
        del spec['import_libraries']
        self.assertFalse(cp.compare(library, spec, data, libraries)['passed'])

    def test_import_library_paths_are_validated_even_without_pieces(self):
        for paths in ('lib/a.lib', None, {}, [1], ['./a'], ['../a'], ['/a'], ['x//a'],
                      ['x/'], ['x\\a'], ['x\x85a'], ['lib/a.lib', 'lib/A.lib']):
            with self.subTest(paths=paths), self.assertRaises(ReconError):
                cp.validate({'import_libraries': paths})
        _, spec, _, _ = fixture()
        with self.assertRaisesRegex(ReconError, 'keys differ only in case'):
            cp.validate(dict(spec, import_libraries=['LIB/runtime.lib']))

    def test_cross_reference_required(self):
        code = bytes(range(40,72))
        report = self.compare(archive([('x.obj/',obj(code))]),
                              {'library':'lib/a','entry':'_entry','pieces':{'_entry':'x.obj'}},
                              executable(code))
        self.assertTrue(report['entry_ok'])
        self.assertFalse(report['passed'])
        self.assertIn('checked cross-reference is required',cp.report_text(report))

    def test_duplicate_basename_and_duplicate_symbol(self):
        _,spec,data,object_data = fixture()
        with self.assertRaisesRegex(ReconError,'duplicate member basename'):
            cp.archive(archive([('a/code.obj/',object_data),('b/code.obj/',object_data)]))
        duplicate = obj(bytes(range(32,96)),functions=(('_entry',0),('_entry',32)))
        report = self.compare(archive([('code.obj/',duplicate)]),spec,data)
        self.assertIn('duplicate symbol definition',cp.report_text(report))
        self.assertFalse(report['passed'])

    def test_linker_long_name_and_import_members(self):
        _,_,_,object_data = fixture()
        longname = b'folder/long-runtime-name.obj\0'
        data = archive([('/',b'first'),('/',b'second'),('//',longname),('/0',object_data),
                        ('import/',b'\0\0\xff\xff'+bytes(16)),('amd64/',b'\x64\x86'+bytes(18))])
        library = cp.archive(data)
        self.assertEqual(list(library),['long-runtime-name.obj'])
        self.assertEqual(len(library['long-runtime-name.obj']),2)

    def test_ordinary_import_descriptors_are_skipped(self):
        descriptor = bytearray(obj(b'import bytes',functions=(),flags=0x40000040))
        descriptor[20:28] = b'.idata$2'
        data = archive([('IMPORT.dll/',bytes(descriptor)),('IMPORT.dll/',bytes(descriptor))])
        self.assertEqual(cp.archive(data),{})

    def test_uninitialized_sections_and_no_symbol_objects(self):
        data = bytearray(obj(b'',functions=(),flags=0x40000080))
        struct.pack_into('<II',data,36,4096,0)
        self.assertEqual(cp.object_pieces(bytes(data),'bss.obj'),[])
        header = struct.pack('<HHIIIHH',0x14c,0,0,0,0,0,0)
        self.assertEqual(cp.object_pieces(header,'empty.obj'),[])

    def test_truncated_archive_member_clean_error(self):
        lib,_,_,_ = fixture()
        with self.assertRaisesRegex(ReconError,'truncated'): cp.archive(lib[:-8])
        for bad in (b'',b'!<arch>\ninvalid',archive([('/999',b'xx')])):
            with self.assertRaises(ReconError): cp.archive(bad)

    def test_truncated_section_table_clean_error(self):
        _,_,_,data = fixture()
        with self.assertRaisesRegex(ReconError,'truncated'): cp.object_pieces(data[:59],'x.obj')
        image = executable(b'text')
        with self.assertRaisesRegex(ReconError,'truncated'): cp.Executable(image[:0x118+224+119])

    def test_symbol_index_out_of_range_clean_error(self):
        _,_,_,data = fixture()
        changed = bytearray(data);start, = struct.unpack_from('<I',data,44)
        struct.pack_into('<I',changed,start+4,999)
        with self.assertRaisesRegex(ReconError,'symbol index out of range'):
            cp.object_pieces(bytes(changed),'code.obj')

    def test_import_table_running_off_file_clean_error(self):
        _,_,data,_ = fixture()
        for bad in ('directory','lookup','name','slots'):
            changed = bytearray(data)
            raw = cp.Executable(data).sections[2][2]
            if bad == 'directory': struct.pack_into('<I',changed,0x118+108,0x1000)
            elif bad == 'lookup': struct.pack_into('<I',changed,raw,0x30fe)
            elif bad == 'name': struct.pack_into('<I',changed,raw+0x40,0x30ff)
            else: struct.pack_into('<I',changed,raw+16,0x30ff)
            with self.subTest(bad=bad),self.assertRaisesRegex(ReconError,'PE:'):
                cp.Executable(bytes(changed))

    def test_unclaimed_piece_inventory(self):
        lib,spec,data,object_data = fixture()
        text = cp.Executable(data).sections[0][4]
        members = [('code.obj/',object_data),('unique.obj/',obj(b'Q'*16)),
                   ('absent.obj/',obj(b'Z'*16)),('ambig.obj/',obj(b'R'*16)),('small.obj/',obj(b'A'))]
        report = self.compare(archive(members),spec,executable(text+b'Q'*16+b'R'*17))
        self.assertTrue(report['passed'])
        self.assertEqual({k:len(v) for k,v in report['unclaimed'].items()},
                         dict(unique=1,ambiguous=1,absent=1,trivial=1))
        self.assertIn('_entry (unique.obj)',cp.report_text(report))

    def test_canonical_declaration_keys(self):
        _,spec,_,_ = fixture()
        for key in ('./x','../x','x//y','x/','/x','x\\y','x\x85y'):
            for target in ('library','entry','name','member'):
                bad = dict(spec, pieces=dict(spec['pieces']))
                if target in ('library','entry'): bad[target]=key
                elif target == 'name': bad['pieces'][key]='x.obj'
                else: bad['pieces']['_entry']=key
                with self.subTest(key=key,target=target),self.assertRaises(ReconError): cp.validate(bad)

    def test_committed_declarations_match_measurement_counts(self):
        expected = tomllib.loads((PACKAGE_ROOT/'toolchains/msvc1310/expect.toml').read_text())
        for spec,count in zip(expected['original'],(18,17)):
            cp.validate(spec)
            self.assertEqual(len(spec['pieces']),count)
            self.assertEqual(spec['library'],'lib/msvcrt.lib')
            self.assertEqual(spec['import_libraries'], ['lib/kernel32.lib'])
            self.assertEqual(spec['entry'],'_WinMainCRTStartup')
        client,server = expected['original']
        self.assertEqual(set(client['pieces'])-set(server['pieces']),{'__allshr'})


class CoffLibraryFileTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.path = 'lib/system.lib'
        self.file = self.root/self.path
        self.file.parent.mkdir()
        self.data = archive([('import/', import_object())])
        self.file.write_bytes(self.data)
        self.locked = {self.path: (hashlib.sha256(self.data).hexdigest(), str(len(self.data)),
                                  'disc', 'system.lib', self.path)}

    def test_regular_locked_library_uses_bounded_reader(self):
        library = kitproof.load_library(self.root, self.path, self.locked)
        self.assertEqual(library.imports['__imp__Fixture@4'], ('FIXTURE.dll', 'Fixture'))
        self.data = self.data[:-1]
        self.file.write_bytes(self.data)
        self.locked[self.path] = (hashlib.sha256(self.data).hexdigest(), str(len(self.data)))
        with self.assertRaisesRegex(ReconError, 'truncated'):
            kitproof.load_library(self.root, self.path, self.locked)

    def test_import_library_missing_from_media_lock_refused(self):
        with self.assertRaisesRegex(ReconError, 'not verified by media.lock: lib/system.lib'):
            kitproof.load_library(self.root, self.path, {})

    def test_import_library_hash_and_size_must_match_media_lock(self):
        for sha, size in (('0'*64, str(len(self.data))), (self.locked[self.path][0], '1')):
            with self.subTest(sha=sha, size=size), self.assertRaisesRegex(ReconError, 'differs from media.lock'):
                kitproof.load_library(self.root, self.path, {self.path: (sha, size)})

    def test_import_library_missing_directory_or_symlink_refused(self):
        for kind in ('missing', 'directory', 'file link', 'directory link'):
            self.file.unlink()
            if kind == 'directory':
                self.file.mkdir()
            elif kind == 'file link':
                target = self.root/'outside.lib'
                target.write_bytes(self.data)
                self.file.symlink_to(target)
            elif kind == 'directory link':
                folder = self.root/'outside'
                folder.mkdir()
                (folder/'system.lib').write_bytes(self.data)
                self.file.parent.rmdir()
                self.file.parent.symlink_to(folder, target_is_directory=True)
            with self.subTest(kind=kind), self.assertRaisesRegex(ReconError, 'media:'):
                kitproof.load_library(self.root, self.path, self.locked)
            if kind == 'directory':
                self.file.rmdir()
                self.file.write_bytes(self.data)
            elif kind == 'directory link':
                self.file.parent.unlink()
                self.file.parent.mkdir()
                self.file.write_bytes(self.data)
            else:
                if self.file.is_symlink():
                    self.file.unlink()
                self.file.write_bytes(self.data)


class ImportMemberTests(unittest.TestCase):
    def test_invalid_utf8_does_not_shift_dll_or_export_name(self):
        for kind in (3, 4):
            payload = b'_A\xff@4\0KERNEL32.dll\0'+(b'Export\xff\0' if kind == 4 else b'')
            data = struct.pack('<HHHHIIHH', 0, 0xffff, 0, 0x14c, 0, len(payload), 0, kind << 2)+payload
            library = cp.archive(archive([('import/', data)]))
            self.assertEqual(library.imports, {'__imp__A\ufffd@4': ('KERNEL32.dll', 'Export\ufffd' if kind == 4 else 'A\ufffd')})

    def test_conflict_inside_single_archive_refused(self):
        with self.assertRaisesRegex(ReconError, 'conflicting import member: __imp__Fixture@4'):
            cp.archive(archive([('one/', import_object()), ('two/', import_object(dll='OTHER.dll'))]))

    def test_other_machine_ordinary_and_import_members_skipped(self):
        ordinary = bytearray(obj(b'A'*32)); struct.pack_into('<H', ordinary, 0, 0x8664)
        imported = bytearray(import_object()); struct.pack_into('<H', imported, 6, 0x8664)
        library = cp.archive(archive([('ordinary/', ordinary), ('import/', imported)]))
        self.assertEqual(dict(library), {})
        self.assertEqual(library.imports, {})

    def test_ordinal_only_import_member_skipped(self):
        data = bytearray(import_object()); struct.pack_into('<H', data, 18, 0)
        library = cp.archive(archive([('ordinal/', data)]))
        self.assertEqual(dict(library), {})
        self.assertEqual(library.imports, {})

    def test_zero_length_import_member_skips_name_reader(self):
        data = struct.pack('<HHHHIIHH', 0, 0xffff, 0, 0x14c, 0, 0, 0, 3 << 2)
        library = cp.archive(archive([('empty/', data)]))
        self.assertEqual(dict(library), {})
        self.assertEqual(library.imports, {})

    def test_import_fields_must_be_terminated(self):
        for payload, kind in ((b'_A', 1), (b'_A\0DLL', 1), (b'_A\0DLL\0export', 4)):
            data = struct.pack('<HHHHIIHH', 0, 0xffff, 0, 0x14c, 0, len(payload), 0, kind << 2)+payload
            with self.subTest(payload=payload), self.assertRaisesRegex(ReconError, 'unterminated import name'):
                cp.archive(archive([('import/', data)]))


class CoffProofIntegrationTests(RootCase):
    create = media_tests.MediaKitTests.create
    engine = media_tests.MediaKitTests.engine
    resolve_build = media_tests.MediaKitTests.resolve_build
    def configure_owned(self, import_members=None):
        self.create()
        lib,spec,data,object_data = fixture()
        prefix = next(s['prefix'] for s in self.kit['select'] if s['destination'] == 'lib/')
        member = self.kit_sources['disc1']/prefix/'msvcrt.lib'
        member.write_bytes(lib if import_members is None else archive([('code.obj/', object_data)]))
        if import_members is not None:
            (member.parent/'kernel32.lib').write_bytes(archive(import_members))
        description = self.root/'toolchains/msvc1310/expect.toml'
        text = description.read_text()
        for name in ('bf2-client','bf2-w32ded'):
            imports = '' if import_members is None else '\nimport_libraries = ["lib/kernel32.lib"]'
            text = text.replace('name = "'+name+'"', 'name = "'+name+'"\nlibrary = "lib/msvcrt.lib"'+imports+'\nentry = "_entry"\npieces = {"_entry"="code.obj", "__target"="code.obj"}')
            (self.root/name).write_bytes(data)
        description.write_text(text)
        self.resolve_build()

    def test_declared_import_library_proof_and_per_original_report(self):
        members = [('import/', import_object(dll='fixture.DLL'))]
        self.configure_owned(import_members=members)
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(tc.prove(self.config, 'msvc1310'), 0)
        self.assertEqual(out.getvalue().splitlines()[-1], 'msvc1310: identity PASS; compiler-owned code PASS; link check PASS')
        report = (self.root/'toolchains/msvc1310/proof.md').read_text()
        sha = hashlib.sha256(archive(members)).hexdigest()
        for program in ('bf2-client', 'bf2-w32ded'):
            section = report.split('## '+program+'\n', 1)[1].split('\n## ', 1)[0]
            self.assertIn('Import library: `lib/kernel32.lib`; SHA-256: `'+sha+'`', section)
            self.assertIn('from lib/kernel32.lib', section)
            self.assertIn('imports equal 1, imports different 0', section)
        self.assertNotIn(str(self.root), report)

    def test_wrong_declared_import_fails_complete_proof(self):
        self.configure_owned(import_members=[('import/', import_object(dll='OTHER.dll'))])
        self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)
        report = (self.root/'toolchains/msvc1310/proof.md').read_text()
        self.assertIn('Compiler-owned code: FAIL', report)
        self.assertIn('from lib/kernel32.lib', report)
        self.assertIn('imports equal 0, imports different 1', report)

    def test_complete_proof_exit_zero_and_identity_still_required(self):
        self.configure_owned()
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(tc.prove(self.config,'msvc1310'),0)
        self.assertEqual(out.getvalue().splitlines()[-1], 'msvc1310: identity PASS; compiler-owned code PASS; link check PASS')
        report = (self.root/'toolchains/msvc1310/proof.md').read_text()
        self.assertEqual(report.count('Entry point: PASS'),2)
        self.assertIn('Compiler-owned code: PASS',report)
        self.assertIn('code generator',report)
        self.assertNotIn('Compiler-owned-code proof,',report)
        self.assertNotIn(str(self.root),report)
        self.version_bad = 'cl.exe'
        self.assertEqual(tc.prove(self.config,'msvc1310'),1)
        report = (self.root/'toolchains/msvc1310/proof.md').read_text()
        self.assertIn('Identity: FAIL',report);self.assertIn('Compiler-owned code: PASS',report)

    def test_missing_original_is_fail_and_exit_one(self):
        self.configure_owned()
        (self.root/'bf2-client').unlink()
        self.assertEqual(tc.prove(self.config,'msvc1310'),1)
        report = (self.root/'toolchains/msvc1310/proof.md').read_text()
        self.assertIn('Compiler-owned code: FAIL',report)
        self.assertIn('FAIL: missing or unreadable original',report)
        self.assertNotIn(str(self.root),report)

    def test_failed_owned_proof_exit_one(self):
        self.configure_owned()
        path = self.root/'bf2-client';data = bytearray(path.read_bytes());data[0x404] ^= 1;path.write_bytes(data)
        self.assertEqual(tc.prove(self.config,'msvc1310'),1)
        self.assertIn('Compiler-owned code: FAIL',(self.root/'toolchains/msvc1310/proof.md').read_text())

    def test_no_claims_retains_pending(self):
        self.create();self.resolve_build()
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(tc.prove(self.config,'msvc1310'),1)
        self.assertEqual(out.getvalue().splitlines()[-1], 'msvc1310: identity PASS; compiler-owned code pending; link check PASS')
