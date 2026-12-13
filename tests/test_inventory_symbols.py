"""Invented ELF/PE inputs exercise inventory rules and symbol outputs offline."""
import contextlib
import csv
import io
import json
import os
from pathlib import Path
import struct
from unittest.mock import patch

from recon import inventory as inv, symbols as sy
from recon.config import Config, ReconError
from recon.identify import ELFFile, elf
from recon.journal import refuse_dirty
from recon.runner import Runner
from recon.stages import registered
from support import RootCase, make_pe, PACKAGE_ROOT

PE_TOOLS = {'fixture': dict(c=[95], cpp=[96], assembler=[15], linker=[90], resource=[94], **{'import': [93], 'export': [92]})}


def elf_image(bits=32, stamps=('Compiler A',), records=None, code=b'AB\x90\x90CD\x01\x02EF\0\0', kind=2):
    if records is None:
        records = [('unit.cpp', 0, 0, 4, 0, 0xfff1), ('local', 0x1000, 2, 2, 0, 5),
                   ('global', 0x1004, 2, 2, 1, 5), ('weak', 0x1008, 2, 2, 2, 5)]
    pack = lambda fmt, *values: struct.pack('<'+fmt, *values)
    names = b'\0.shstrtab\0.comment\0.strtab\0.symtab\0.text\0'
    strings = b'\0'+b''.join(name.encode()+b'\0' for name in dict.fromkeys(name for name, *_ in records))
    symbols = bytes(16 if bits == 32 else 24)
    for name, value, size, typ, binding, section in records:
        pos = strings.index(name.encode()+b'\0')
        symbols += pack('IIIBBH', pos, value, size, typ | binding << 4, 0, section) if bits == 32 else \
                   pack('IBBHQQ', pos, typ | binding << 4, 0, section, value, size)
    blobs = [b'', names, b'\0'.join(s.encode() for s in stamps)+b'\0', strings, symbols, code]
    positions, payload = [], b''
    for blob in blobs:
        positions.append(64+len(payload)); payload += blob
    shoff = 64+len(payload)
    fmt = 'IIIIIIIIII' if bits == 32 else 'IIQQQQIIQQ'
    sections = bytes(struct.calcsize('<'+fmt))
    for index, name in enumerate(('.shstrtab', '.comment', '.strtab', '.symtab', '.text'), 1):
        sections += pack(fmt, names.index(name.encode()), 2 if index == 4 else 3 if index in (1, 3) else 1,
                         6 if index == 5 else 0, 0x1000 if index == 5 else 0, positions[index], len(blobs[index]),
                         3 if index == 4 else 0, 2 if index == 4 else 0, 1,
                         (16 if bits == 32 else 24) if index == 4 else 0)
    ident = b'\x7fELF'+bytes([1 if bits == 32 else 2, 1, 1])+bytes(9)
    header = ident + pack('HHIIIIIHHHHHH' if bits == 32 else 'HHIQQQIHHHHHH', kind,
        3 if bits == 32 else 62, 1, 0, 0, shoff, 0, 52 if bits == 32 else 64, 0, 0,
        struct.calcsize('<'+fmt), 6, 1)
    return header.ljust(64, b'\0')+payload+sections


def pe_image(*, code=True, cpp=7, build=3077, linker=(7, 10), dll=False):
    data = bytearray(make_pe())
    data[0x11a:0x11c] = bytes(linker)
    key = 0x12345678
    struct.pack_into('<II', data, 0x90, ((96 << 16) | build) ^ key, cpp ^ key)
    struct.pack_into('<I', data, 0x118+224+36, 0x60000020 if code else 0x40000040)
    struct.pack_into('<H', data, 0x116, 0x2002 if dll else 2)
    return bytes(data)


def rule(cls='reconstruct', **conditions):
    return dict({'class': cls, 'reason': 'Declared fixture decision.'}, **conditions)


class InventoryTests(RootCase):
    def config(self, rules=None, programs=None, roots=None):
        c = Config(self.root)
        for key in inv.ROOTS:
            (self.root/key).mkdir(exist_ok=True)
        c.data['originals'] = roots or {key: key for key in inv.ROOTS}
        c.data['inventory'] = {'rules': rules if rules is not None else [rule('library')], 'pe_tools': PE_TOOLS}
        c.data['programs'] = programs or {}
        return c

    def write(self, root, name, data):
        (self.root/root/name).write_bytes(data)

    def test_each_match_predicate_independently(self):
        c = self.config()
        self.write('linux_ia32', 'own', elf_image(stamps=('Compiler A',)*3+('Compiler B',)))
        self.write('windows', 'own.dll', pe_image())
        mixed = bytearray(pe_image())
        struct.pack_into('<II', mixed, 0xa0, ((96 << 16) | 9999) ^ 0x12345678, 1 ^ 0x12345678)
        metas = [inv.metadata(elf_image(stamps=('Compiler A',)*3+('Compiler B',))), inv.metadata(bytes(mixed))]
        specifications = [dict(roots=['linux_ia32'], names=['own'], format='ELF', bits=32,
                               compiler_stamps=['Compiler A'], min_count=3, min_fraction=.75),
                          dict(roots=['windows'], names=['own.dll'], format='PE', bits=32, linker_version='7.10',
                               tool_id=96, build=3077, min_count=7, min_fraction=.7, min_code_sections=1)]
        changes = [dict(roots=['linux_amd64'], names=['other'], format='PE', bits=64,
                        compiler_stamps=['Compiler B'], min_count=4, min_fraction=.76),
                   dict(roots=['linux_ia32'], names=['other'], format='ELF', bits=64, linker_version='8.00',
                        tool_id=95, build=3078, min_count=8, min_fraction=.701, min_code_sections=2)]
        for index, (meta, spec) in enumerate(zip(metas, specifications)):
            root, name = spec['roots'][0], spec['names'][0]
            rules = [rule(**spec), rule('library')]
            self.assertEqual(inv.classification(root, name, meta, rules, c.data['inventory'])[0], 'reconstruct')
            for key, value in changes[index].items():
                with self.subTest(format=meta['format'], key=key):
                    # Every other predicate remains satisfied.
                    changed = dict(spec, **{key: value})
                    self.assertEqual(inv.classification(root, name, meta, [rule(**changed), rule('library')], c.data['inventory'])[0], 'library')

    def test_order_first_match_and_name_override_with_reason(self):
        c = self.config([rule('calibration', names=['python.so']), rule('reconstruct', format='ELF'), rule('library')])
        self.write('linux_ia32', 'python.so', elf_image())
        row = inv.scan(c)[0]
        self.assertEqual((row['class'], row['reason']), ('calibration', 'Declared fixture decision.'))
        c.data['inventory']['rules'].reverse()
        self.assertEqual(inv.scan(c)[0]['class'], 'library')

    def test_unclassified_lists_every_file_and_preserves_reference(self):
        c = self.config([])
        self.write('linux_ia32', 'b', elf_image()); self.write('windows', 'a.dll', pe_image())
        with self.assertRaises(ReconError) as failure:
            inv.inventory(c)
        self.assertIn('unclassified: linux_ia32/b', str(failure.exception))
        self.assertIn('unclassified: windows/a.dll', str(failure.exception))
        self.assertFalse((self.root/'targets/inventory.csv').exists())
        self.assertEqual(len(json.loads((self.root/'state/inventory.json').read_text())['problems']), 2)

    def test_program_missing_or_wrong_class_is_failure(self):
        c = self.config(programs={'p': dict(root='linux_ia32', file='p', step=1)})
        with self.assertRaisesRegex(ReconError, 'programs.p: absent'):
            inv.inventory(c)
        self.write('linux_ia32', 'p', elf_image())
        with self.assertRaisesRegex(ReconError, 'programs.p: absent'):
            inv.inventory(c)
        for cls in ('reconstruct', 'calibration'):
            c.data['inventory']['rules'] = [rule(cls)]
            c.data['programs']['p'] = dict(root='linux_ia32', file='p', **({'step': 1} if cls == 'reconstruct' else {}))
            self.assertEqual(inv.inventory(c)['problems'], [])

    def test_unconfigured_reconstruct_fails_stage(self):
        c = self.config([rule()])
        self.write('linux_ia32', 'p', elf_image())
        with self.assertRaises(inv.InventoryError) as caught:
            inv.inventory(c)
        self.assertEqual(caught.exception.report['unconfigured_reconstruct'], ['linux_ia32/p'])
        self.assertIn('unconfigured_reconstruct', caught.exception.report['problems'][0])

    def test_deterministic_sorted_rows_evidence_kind_and_resource_markers(self):
        c = self.config()
        self.write('windows', 'z.dll', pe_image(dll=True))
        self.write('windows', 'no-code.dll', pe_image(code=False))
        self.write('windows', 'no-objects.dll', pe_image(cpp=0))
        # Clear both C and C++ counts for the zero-object case.
        p = self.root/'windows/no-objects.dll'; data = bytearray(p.read_bytes())
        struct.pack_into('<I', data, 0x9c, 0x12345678); p.write_bytes(data)
        self.write('linux_ia32', 'b', elf_image(stamps=('Compiler A', 'Compiler A')))
        self.write('linux_amd64', 'a.so', elf_image(bits=64, kind=3))
        inv.inventory(c, update=True)
        path = self.root/'targets/inventory.csv'; first = path.read_bytes()
        inv.inventory(c); self.assertEqual(first, path.read_bytes())
        rows = list(csv.DictReader(io.StringIO(first.decode())))
        self.assertEqual([(r['root'], r['file']) for r in rows], sorted((r['root'], r['file']) for r in rows))
        by_name = {r['file']: r for r in rows}
        self.assertEqual(json.loads(by_name['b']['compiler_evidence']), {'Compiler A': 2})
        self.assertEqual(by_name['a.so']['bits'], '64')
        self.assertEqual(by_name['a.so']['kind'], 'library')
        self.assertEqual(by_name['b']['kind'], 'program')
        self.assertEqual(by_name['z.dll']['kind'], 'library')
        self.assertEqual(by_name['z.dll']['resource_only'], 'false')
        self.assertEqual(by_name['no-code.dll']['resource_only'], 'true')
        self.assertEqual(by_name['no-objects.dll']['resource_only'], 'false')
        self.assertEqual(json.loads(by_name['z.dll']['compiler_evidence']), [
            dict(tool_id=15, build=3077, count=1), dict(tool_id=95, build=3077, count=2), dict(tool_id=96, build=3077, count=7)])
        refuse_dirty(self.root)  # Generated ownership permits these exact bytes.
        path.write_bytes(first+b'foreign\n')
        with self.assertRaisesRegex(ReconError, 'foreign work'):
            refuse_dirty(self.root)

    def test_duplicate_pe_records_are_combined_in_evidence_and_rules(self):
        c = self.config([rule(format='PE', tool_id=96, build=3077, min_count=8, min_fraction=.8)])
        data = bytearray(pe_image())
        struct.pack_into('<II', data, 0xa0, ((96 << 16) | 3077) ^ 0x12345678, 1 ^ 0x12345678)
        self.write('windows', 'combined.dll', data)
        row = inv.scan(c)[0]
        self.assertEqual(row['class'], 'reconstruct')
        self.assertEqual(json.loads(row['compiler_evidence']), [dict(tool_id=95, build=3077, count=2),
                                                             dict(tool_id=96, build=3077, count=8)])

    def test_shallow_regular_files_only_and_excluded_inputs_never_open(self):
        c = self.config()
        folder = self.root/'linux_ia32'
        (folder/'nested').mkdir(); (folder/'nested/program').write_bytes(elf_image())
        self.write('linux_ia32', 'program', elf_image())
        (folder/'link').symlink_to('program')
        os.mkfifo(folder/'fifo')
        for name in ('settings.con', 'private.dat', 'notes.txt', 'user.profile', '.profile', 'profile', '.bash_profile', '.zprofile'):
            (folder/name).write_bytes(elf_image())
        real = inv.read_binary
        with patch.object(inv, 'read_binary', wraps=real) as reader:
            self.assertEqual([r['file'] for r in inv.scan(c)], ['program'])
        self.assertEqual([call.args[0].name for call in reader.call_args_list], ['program'])

    def test_truncated_headers_and_huge_counts_fail_closed(self):
        c = self.config()
        elf_data = bytearray(elf_image()); struct.pack_into('<H', elf_data, 48, 65535)
        pe_data = bytearray(pe_image()); struct.pack_into('<H', pe_data, 0x106, 65535)
        for data in (b'\x7fELF', bytes(elf_data), bytes(pe_data)):
            self.write('linux_ia32', 'broken', data)
            with self.subTest(data=data[:8]), self.assertRaisesRegex(ReconError, 'inventory: linux_ia32/broken'):
                inv.scan(c)

    def test_read_limit_is_enforced_before_large_read(self):
        p = self.root/'input'; p.write_bytes(elf_image())
        reads = []
        fdopen = os.fdopen
        class Observed:
            def __init__(self, fd, mode): self.stream = fdopen(fd, mode)
            def __enter__(self): return self
            def __exit__(self, *args): self.stream.close()
            def fileno(self): return self.stream.fileno()
            def read(self, count):
                reads.append(count)
                return self.stream.read(count)
        with patch.object(inv, 'MAX_BINARY_SIZE', p.stat().st_size-1), \
             patch('recon.inventory.os.fdopen', side_effect=Observed):
            with self.assertRaisesRegex(ReconError, '512 MiB'):
                inv.read_binary(p)
        self.assertEqual(reads, [4])

    def test_binary_descriptor_guards_links_nonregular_and_changed_size(self):
        p = self.root/'input'; p.write_bytes(elf_image())
        link = self.root/'link'; link.symlink_to('input')
        with self.assertRaises(ReconError):
            inv.read_binary(link)
        fifo = self.root/'fifo'; os.mkfifo(fifo)
        with self.assertRaisesRegex(ReconError, 'expected regular file'):
            inv.read_binary(fifo)
        info = list(p.stat()); info[6] += 1
        with patch('recon.inventory.os.fstat', return_value=os.stat_result(info)):
            with self.assertRaisesRegex(ReconError, 'size changed'):
                inv.read_binary(p)

    def test_declared_plan_rules(self):
        c = self.config()
        import tomllib
        c.data['inventory'] = tomllib.loads((PACKAGE_ROOT/'recon.toml').read_text())['inventory']
        stamp32 = 'GCC: (GNU) 3.3.6 (Ubuntu 1:3.3.6-15ubuntu4)'
        stamp64 = 'GCC: (GNU) 4.0.3 (Ubuntu 4.0.3-1ubuntu5)'
        self.write('linux_ia32', 'bf2', elf_image(stamps=(stamp32,)))
        self.write('linux_amd64', 'bf2', elf_image(bits=64, stamps=(stamp64,)))
        self.write('linux_ia32', 'libdice_py.so', elf_image())
        self.write('linux_amd64', 'libdice_py.so', elf_image(bits=64))
        self.write('windows', 'dice_py.dll', pe_image())
        self.write('windows', 'own.dll', pe_image())
        self.write('windows', 'resource.dll', pe_image(code=False))
        self.write('windows', 'foreign.dll', pe_image(build=999))
        self.assertEqual({(r['root'], r['file']): r['class'] for r in inv.scan(c)}, {
            ('linux_ia32', 'bf2'): 'reconstruct', ('linux_amd64', 'bf2'): 'reconstruct',
            ('linux_ia32', 'libdice_py.so'): 'calibration', ('linux_amd64', 'libdice_py.so'): 'calibration',
            ('windows', 'dice_py.dll'): 'calibration', ('windows', 'own.dll'): 'reconstruct',
            ('windows', 'resource.dll'): 'library', ('windows', 'foreign.dll'): 'library'})

    def test_rule_schema_rejects_each_invalid_field(self):
        base = rule()
        invalid = [('unknown', 1), ('class', 'other'), ('reason', ''), ('reason', 1),
            ('roots', []), ('roots', ['elsewhere']), ('names', ['folder/file']), ('names', ['a\\b']),
            ('compiler_stamps', []), ('roots', [1]), ('names', ['a\0b']), ('format', 'other'),
            ('bits', True), ('bits', 16), ('linker_version', ''), ('linker_version', 1),
            ('tool_id', -1), ('build', 65536), ('tool_id', True), ('min_count', -1),
            ('min_code_sections', -1), ('min_fraction', 0), ('min_fraction', 1.1), ('min_fraction', True)]
        inv.validate({'rules': [base]})
        for key, value in invalid:
            baseline = rule(format='PE', tool_id=96, build=3077) if key in ('tool_id', 'build', 'min_count', 'min_fraction') else rule()
            if key == 'compiler_stamps':
                baseline = rule(format='ELF')
            with self.subTest(key=key, value=value), self.assertRaisesRegex(ReconError, 'inventory.rules'):
                inv.validate({'rules': [dict(baseline, **{key: value})]})
        for settings in ([], {'unknown': 1}, {'rules': 1}, {'rules': [1]}):
            with self.subTest(settings=settings), self.assertRaisesRegex(ReconError, 'inventory'):
                inv.validate(settings)
        for spec in (rule(format='PE', tool_id=1), rule(format='PE', build=1), rule(format='ELF', tool_id=1, build=1),
                     rule(format='PE', compiler_stamps=['x']),
                     rule(format='ELF', compiler_stamps=['x'], tool_id=1, build=1),
                     rule(min_count=1), rule(min_fraction=.5)):
            with self.subTest(spec=spec), self.assertRaisesRegex(ReconError, 'inventory.rules'):
                inv.validate({'rules': [spec]})
        self.configure(extra='[inventory]\nrules=1\n')
        with self.assertRaisesRegex(ReconError, 'inventory.rules'):
            Config(self.root)



class SymbolTests(RootCase):
    def test_order_aliases_zero_overlap_gaps_and_file_scopes(self):
        records = [('one.cpp', 0, 0, 4, 0, 0xfff1), ('zlocal', 0x1000, 2, 2, 0, 5),
            ('alias', 0x1000, 2, 2, 0, 5), ('zero', 0x1001, 0, 2, 0, 5),
            ('two.c', 0, 0, 4, 0, 0xfff1), ('second', 0x1004, 2, 2, 0, 5),
            ('overlap', 0x1005, 1, 2, 0, 5), ('global', 0x1008, 2, 2, 1, 5),
            ('weak', 0x1008, 2, 2, 2, 5), ('unscoped', 0x1008, 2, 2, 0, 5),
            ('empty.cpp', 0, 0, 4, 0, 0xfff1), ('undefined', 0, 0, 2, 1, 0)]
        data = elf_image(records=records)
        gaps = []
        functions, units, report = sy.lists(data, gaps)
        rows = list(csv.DictReader(io.StringIO(functions.decode())))
        self.assertEqual([(r['address'], r['name']) for r in rows], sorted((r['address'], r['name']) for r in rows))
        self.assertEqual([r['name'] for r in rows if r['alias'] == 'true'], ['alias', 'zlocal', 'global', 'unscoped', 'weak'])
        self.assertEqual(report['zero_size_function_symbols'], 1)
        self.assertEqual(report['function_symbols_total'], 8)
        self.assertEqual(report['functions_with_unit'], 5)
        self.assertEqual(report['functions_without_unit'], 3)
        self.assertEqual([(rows[o['first_row']]['name'], rows[o['second_row']]['name']) for o in report['overlaps']], [
            ('alias', 'zlocal'), ('second', 'overlap'), ('global', 'unscoped'), ('global', 'weak'), ('unscoped', 'weak')])
        self.assertEqual(report['gap_totals'], {'padding': dict(count=2, bytes=4), 'unexplained': dict(count=1, bytes=2)})
        self.assertEqual(report['unique_code_bytes'], 6)
        self.assertEqual([(g['start'], g['end'], g['class']) for g in gaps], [
            (0x1002, 0x1004, 'padding'), (0x1006, 0x1008, 'unexplained'), (0x100a, 0x100c, 'padding')])
        scope = list(csv.DictReader(io.StringIO(units.decode())))
        self.assertEqual([(r['index'], r['file'], r['local_functions'], r['code_bytes']) for r in scope], [
            ('1', 'one.cpp', '3', '4'), ('5', 'two.c', '2', '3'), ('11', 'empty.cpp', '0', '0')])
        for key in ('function_symbols', 'function_symbols_total', 'code_bytes', 'unique_code_bytes',
                    'unique_function_addresses', 'unique_sized_function_addresses', 'zero_size_function_symbols'):
            self.assertEqual(report[key], elf(data)[key], key)
        self.assertEqual(sy.lists(data), sy.lists(data))

    def test_filler_requires_complete_instructions_or_zero_suffix(self):
        for data in (b'\x90'*20000, b'\x8d\x74\x26\0', b'\x66\x90\0\0', bytes(50), b'\xeb\x02\x90\x90'):
            self.assertTrue(sy.filler_only(data))
        for data in (b'\x01', b'\x8d\x74', b'\x90\0\x90', b'\xeb\x02\x90'):
            self.assertFalse(sy.filler_only(data))

    def test_leading_trailing_and_whole_section_gaps(self):
        data = elf_image(records=[('f', 0x1002, 2, 2, 1, 5)], code=b'\x90\x90AA\x01')
        report = sy.lists(data)[2]
        self.assertEqual(report['gap_totals'], dict(padding=dict(count=1, bytes=2), unexplained=dict(count=1, bytes=1)))
        report = sy.lists(elf_image(records=[], code=bytes(8)))[2]
        self.assertEqual(report['gap_totals']['padding'], dict(count=1, bytes=8))

    def test_hostile_symbol_tables_and_ranges_fail_closed(self):
        data = elf_image(); image = ELFFile(data)
        shoff = image.header[5]; table = image.sections[4]
        cases = []
        for offset, value in ((shoff+4*40+20, 0xfffffff0), (shoff+4*40+36, 0),
                              (shoff+4*40+24, 65535), (table[4]+16, 0xffffffff)):
            broken = bytearray(data); struct.pack_into('<I', broken, offset, value); cases.append(bytes(broken))
        cases += [data[:table[4]+3], elf_image(records=[('f', 0x1000, 100000, 2, 0, 5)]),
                  elf_image(records=[('f', 0x0fff, 1, 2, 0, 5)]),
                  elf_image(records=[('f', 0x1000, 1, 2, 0, 0xfff1)]),
                  elf_image(records=[('f', 0, 1, 2, 0, 2)])]
        for broken in cases:
            with self.subTest(data=broken[:24]), self.assertRaises(ReconError):
                sy.lists(broken)

    def test_64_bit_dynamic_symbols_and_non_x86_gap_classification(self):
        data = bytearray(elf_image(bits=64)); image = ELFFile(data)
        struct.pack_into('<I', data, image.header[5]+4*64+4, 11)
        functions, _, report = sy.lists(bytes(data))
        self.assertIn(b'0x0000000000001000', functions)
        self.assertEqual(report['symbol_source'], 'dynsym')
        # Changing only the machine makes x86 NOP bytes unexplained.
        data = bytearray(elf_image(records=[], code=b'\x90\x90'))
        struct.pack_into('<H', data, 18, 40)
        self.assertEqual(sy.lists(bytes(data))[2]['gap_totals']['unexplained'], dict(count=1, bytes=2))
        data = bytearray(elf_image(records=[], code=bytes(2)))
        struct.pack_into('<H', data, 18, 40)
        self.assertEqual(sy.lists(bytes(data))[2]['gap_totals']['padding'], dict(count=1, bytes=2))

    def test_overlap_limit_fails_instead_of_hiding_pairs(self):
        records = [('a', 0x1000, 2, 2, 1, 5), ('b', 0x1000, 2, 2, 2, 5)]
        with patch.object(sy, 'MAX_OVERLAPS', 0), self.assertRaisesRegex(ReconError, 'overlap list exceeds'):
            sy.lists(elf_image(records=records))


class StageTests(RootCase):
    config = InventoryTests.config
    write = InventoryTests.write

    def test_stage_order_resume_inputs_and_missing_outputs(self):
        c = self.config([rule()], programs={'p': dict(root='linux_ia32', file='p', step=1)})
        c.data['testing']['executor'] = ''
        self.write('linux_ia32', 'p', elf_image())
        inv.inventory(c, update=True)
        stages = registered(c)
        names = [stage.name for stage in stages]
        self.assertEqual(names[names.index('identify'):names.index('analyse')], ['identify', 'inventory', 'symbols', 'workitems'])
        selected = [stage for stage in stages if stage.name in ('inventory', 'symbols')]
        def run():
            with patch('recon.toolchains.cleanup'), contextlib.redirect_stdout(io.StringIO()) as output:
                self.assertEqual(Runner(c, stages=selected).run(), 0)
            return output.getvalue()
        self.assertIn('symbols: done', run())
        snapshots = {path.name: path.read_bytes() for path in (self.root/'targets/p').iterdir()}
        output = run()
        self.assertIn('inventory: skipped (inputs unchanged)', output)
        self.assertIn('symbols: skipped (inputs unchanged)', output)
        (self.root/'targets/p/symbols.csv').unlink()
        self.assertIn('symbols: done', run())
        self.assertEqual(snapshots, {p.name: p.read_bytes() for p in (self.root/'targets/p').iterdir()})
        self.write('linux_ia32', 'p', elf_image(code=b'AB\x90\x90CD\x01\x02EF\x90\x90'))
        inv.inventory(c, update=True)
        output = run()
        self.assertIn('inventory: done', output); self.assertIn('symbols: done', output)
        c.data['inventory']['rules'][0]['reason'] = 'Changed decision.'
        inv.inventory(c, update=True)
        output = run()
        self.assertIn('inventory: done', output); self.assertIn('symbols: skipped', output)
        self.write('windows', 'new.dll', pe_image())
        c.data['programs']['new'] = dict(root='windows', file='new.dll', step=2)
        inv.inventory(c, update=True)
        output = run()
        self.assertIn('inventory: done', output); self.assertIn('symbols: done', output)

    def test_symbol_publication_skips_pe_and_elf_without_tables(self):
        c = self.config([rule()], programs={name: dict(root='linux_ia32', file=name) for name in ('elf', 'pe', 'stripped')})
        self.write('linux_ia32', 'elf', elf_image())
        self.write('linux_ia32', 'pe', pe_image())
        data = bytearray(elf_image()); image = ELFFile(data)
        struct.pack_into('<I', data, image.header[5]+4*40+4, 1)
        self.write('linux_ia32', 'stripped', data)
        self.assertEqual(sy.symbols(c), {'elf': 3})
        self.assertFalse((self.root/'targets/pe').exists())
        self.assertFalse((self.root/'targets/stripped').exists())
        files = list((self.root/'targets/elf').iterdir())
        before = {p.name: p.read_bytes() for p in files}
        sy.symbols(c)
        self.assertEqual(before, {p.name: p.read_bytes() for p in files})
        refuse_dirty(self.root)

    def test_cli_inventory_and_symbols_json(self):
        self.configure(extra='''[originals]
linux_ia32="originals"
[programs.p]
root="linux_ia32"
file="p"
step=1
[[inventory.rules]]
class="reconstruct"
reason="Declared source evidence."
''')
        (self.root/'originals').mkdir(); (self.root/'originals/p').write_bytes(elf_image())
        report = self.cli('inventory', '--json', check=True)
        self.assertEqual(json.loads(report.stdout)['problems'], [])
        self.assertFalse(json.loads(report.stdout)['reference_exists'])
        report = self.cli('symbols', '--json', check=True)
        self.assertEqual(json.loads(report.stdout), {'p': 3})
        self.assertIn('inventory: 1 files; 0 unclassified', self.cli('inventory', check=True).stdout)
        self.assertIn('p: 3 function symbols', self.cli('symbols', check=True).stdout)

