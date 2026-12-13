"""Operand use, address tables and validated position-independent table registers."""
import json
import struct
import unittest

from match import ELF
from match_fixtures import Writer
from recon import disasm, packets, workitems
import test_disasm_repairs as repairs
from support import RootCase


class OperandUseTests(unittest.TestCase):
    image = repairs.ReferenceRepairsTests.image
    listing = repairs.ReferenceRepairsTests.listing

    def test_numeric_text_bytes_are_not_strings_for_memory_operands(self):
        w = self.image()
        w.section('.rodata.numeric', bytes.fromhex('66 66 66 3f 00 00 80 3f')+bytes(24), address=0x4000)
        for operation, width in [('flds 0x4000', 4), ('fldl 0x4000', 8), ('fldt 0x4000', 10),
                                 ('addss 0x4000,%xmm0', 4), ('addsd 0x4000,%xmm0', 8),
                                 ('movaps 0x4000,%xmm0', 16), ('movdqu 0x4000,%xmm0', 16),
                                 ('cmpb $0,0x4000', 1), ('cmpw $0,0x4000', 2),
                                 ('addw 0x4000,%ax', 2), ('cmp 0x4000,%al', 1),
                                 ('mov 0x4000,%eax', 4), ('movzbl 0x4000,%eax', 1), ('cmpneqss 0x4000,%xmm0', 4),
                                 ('pminub 0x4000,%xmm0', 16), ('fnstcw 0x4000', 2)]:
            with self.subTest(operation=operation):
                listing = self.listing(w, '1000: 90 '+operation+'\n')
                ref, = listing['references']
                self.assertEqual(ref['kind'], 'constant')
                self.assertEqual([v['size'] for v in ref['values']], [width])
                self.assertEqual(listing['metrics']['string_references'], 0)
        ref = self.listing(w, '1000: 90 flds 0x4000\n')['references'][0]
        self.assertEqual(ref['values'][0]['float'], '0.9')
        self.assertEqual(disasm.References(ELF(w.build())).data(0x4000, 4)['kind'], 'constant')

    def test_strings_require_address_use_including_immediate_store(self):
        w = self.image()
        w.section('.rodata.string', b'hello\0'+bytes(10), address=0x4000)
        for operation in ('push $0x4000', 'mov $0x4000,%eax', 'movl $0x4000,(%esp)', 'lea 0x4000,%eax'):
            with self.subTest(operation=operation):
                self.assertEqual(self.listing(w, '1000: 90 '+operation+'\n')['references'][0]['kind'], 'string')
        for operation in ('push 0x4000', 'cmp $0x4000,%eax', 'add $0x4000,%eax', 'lea 0x4000(%eax),%ecx'):
            with self.subTest(operation=operation):
                self.assertNotIn('string', [r['kind'] for r in self.listing(w, '1000: 90 '+operation+'\n')['references']])

    def test_readings_have_only_their_own_integer_and_float_widths(self):
        w = self.image()
        w.section('.rodata.numeric', bytes.fromhex('66 66 66 3f')+struct.pack('<d', 1.25)+bytes(10), address=0x4000)
        listing = self.listing(w, '1000: 90 flds 0x4000\n1001: 90 fldl 0x4004\n1002: 90 fldt 0x400c\n')
        a, b, c = listing['references']
        self.assertEqual(set(a['values'][0]), {'size', 'hex', 'float', 'int32', 'uint32'})
        self.assertEqual(set(b['values'][0]), {'size', 'hex', 'double', 'int64'})
        self.assertEqual(set(c['values'][0]), {'size', 'hex'})
        text = packets.constant_lines(listing)
        self.assertIn('4 bytes: 66 66 66 3f; float: 0.9; int32:', text)
        self.assertIn('8 bytes: 00 00 00 00 00 00 f4 3f; double: 1.25; int64:', text)
        self.assertEqual(text.count(' bytes:'), 3)

    def test_zero_size_named_read_only_object_keeps_its_name_and_bytes(self):
        w = self.image()
        ro = w.section('.rodata.numeric', bytes.fromhex('66 66 66 3f 00 00 80 3f'), address=0x4000)
        w.symbol('number', 0x4000, 0, section=ro, kind=1)
        for operation in ('flds 0x4000', 'mov $0x4000,%eax'):
            with self.subTest(operation=operation):
                ref, = self.listing(w, '1000: 90 '+operation+'\n')['references']
                self.assertEqual(ref['label'], 'number')
                self.assertEqual(ref['values'][0]['float'], '0.9')
                self.assertIn('66 66 66 3f', packets.constant_lines(dict(references=[ref])))

    def test_json_string_label_roundtrips_with_backticks_and_quotes(self):
        value = 'literal ``` and "quoted" \\ text\n# heading\n``````'
        w = self.image()
        w.section('.rodata.string', value.encode()+b'\0', address=0x4000)
        listing = self.listing(w, '1000: 90 mov $0x4000,%eax\n')
        ref, = listing['references']
        self.assertEqual(json.loads(ref['label']), value)
        self.assertIn(ref['label'], listing['text'])
        text = packets.constant_lines(listing)
        self.assertIn(ref['label'], text)
        self.assertTrue(text.startswith('```````\n'))
        self.assertTrue(text.endswith('\n```````\n'))
        self.assertEqual(json.loads(text.splitlines()[1].removeprefix('inferred string: ')), value)
        long = 'x'*300+'```'
        w.section('.rodata.long', long.encode()+b'\0', address=0x5000)
        ref, = self.listing(w, '1000: 90 mov $0x5000,%eax\n')['references']
        self.assertEqual(json.loads(ref['label']), long[:256])
        self.assertTrue(ref['shortened'])


class AddressTableTests(unittest.TestCase):
    image = repairs.ReferenceRepairsTests.image
    listing = repairs.ReferenceRepairsTests.listing

    def table(self, count=3):
        w = self.image()
        sec = w.section('.data', bytes(32), flags=3, address=0x5000)
        w.symbol('object', 0x5000, 32, kind=1, section=sec)
        other = w.section('.text.other', bytes(16), flags=6, address=0x2000)
        w.symbol('other', 0x2000, 16, section=other)
        values = [0x1001, 0x2003, 0x5004] if count == 3 else [0x1001]*count
        w.section('.rodata.addresses', b''.join(struct.pack('<I', v) for v in values)+struct.pack('<I', 7), address=0x4000)
        return w

    def test_jump_call_and_constant_first_pointer_are_tables(self):
        for operation in ('jmp *0x4000(,%eax,4)', 'call *0x4000(,%eax,4)', 'mov $0x4000,%edx', 'mov 0x4000,%eax'):
            with self.subTest(operation=operation):
                listing = self.listing(self.table(), '1000: 90 '+operation+'\n1001: 90 nop\n')
                ref, = listing['references']
                self.assertEqual(ref['kind'], 'table')
                self.assertEqual([e['label'] for e in ref['entries']], ['L0001', 'other+0x3', 'object+0x4'])
                text = packets.constant_lines(listing)
                self.assertIn('+0x8: object+0x4', text)
                self.assertNotIn('float:', text)
                self.assertNotIn('double:', text)
                self.assertNotIn('int32:', text)
                self.assertIn('L0001:', listing['text'])
                self.assertEqual(listing['metrics']['switch_tables'], 1)
                self.assertEqual(listing['metrics']['other_indirect_jumps'], 0)

    def test_table_entries_are_bounded_by_count_section_and_named_object(self):
        ref = self.listing(self.table(80), '1000: 90 jmp *0x4000(,%eax,4)\n')['references'][0]
        self.assertEqual(len(ref['entries']), 64)
        w = self.table()
        ro = w.section('.rodata.tail', struct.pack('<I', 0x1001)+b'\x00', address=0x6000)
        self.assertEqual(len(self.listing(w, '1000: 90 mov $0x6000,%eax\n')['references'][0]['entries']), 1)
        w.symbol('bounded', 0x4000, 4, kind=1, section=next(i for i,s in enumerate(w.sections) if s['name'] == '.rodata.addresses'))
        ref = self.listing(w, '1000: 90 mov $0x4000,%eax\n')['references'][0]
        self.assertEqual(ref['label'], 'bounded')
        self.assertEqual(len(ref['entries']), 1)

    def test_null_and_nonallocated_symbols_are_not_program_addresses(self):
        w = self.image()
        debug = w.section('.debug.bytes', bytes(8), flags=0, address=0x9000)
        w.symbol('debug', 0x9000, 8, kind=1, section=debug)
        w.section('.rodata.not_addresses', struct.pack('<3I', 0x9000, 0, 7), address=0x4000)
        for address in (0x4000, 0x4004):
            with self.subTest(address=address):
                ref, = self.listing(w, f'1000: 90 mov $0x{address:x},%eax\n')['references']
                self.assertEqual(ref['kind'], 'constant')

    def test_non_table_indirect_jump_is_counted_separately(self):
        listing = self.listing(self.image(), '1000: 90 jmp *%eax\n')
        self.assertEqual(listing['metrics']['switch_tables'], 0)
        self.assertEqual(listing['metrics']['other_indirect_jumps'], 1)


class TableRegisterTests(unittest.TestCase):
    listing = repairs.ReferenceRepairsTests.listing
    image = repairs.ReferenceRepairsTests.image

    def pic(self, register='ebx', *, got=0x6000, addend='20411'):
        w = self.image(3)
        thunk = w.section('.text.thunk', b'\xc3', flags=6, address=0x2000)
        w.symbol('__i686.get_pc_thunk.'+register[1:], 0x2000, 1, section=thunk)
        w.section('.dynamic', struct.pack('<4I', 3, got, 0, 0), kind=6, flags=3)
        w.section('.rodata.string', b'hello\0', address=0x4000)
        w.section('.rodata.numeric', bytes.fromhex('66 66 66 3f 00 00 80 3f'), address=0x5000)
        w.section('.rodata.addresses', struct.pack('<3i', 0x1001-0x6000, 0x3004-0x6000, 0), address=0x7000)
        raw = (f'1000: 90 lea -8192(%{register}),%eax\n1001: 90 nop\n'
               f'1040: e8 00 00 00 00 call 2000\n1045: 90 add ${addend},%{register}\n'
               f'1046: 90 lea -8192(%{register}),%eax\n1047: 90 flds -4096(%{register})\n'
               f'1048: 90 jmp *4096(%{register},%eax,4)\n1049: 90 pop %{register}\n')
        return w, raw

    def test_setup_anywhere_decimal_addend_and_epilogue_restore(self):
        for register in ('ebx', 'ecx', 'esi'):
            with self.subTest(register=register):
                w, raw = self.pic(register)
                if register == 'esi':
                    raw += '104a: 90 cpuid\n104b: 90 movss %xmm0,%xmm1\n'
                listing = self.listing(w, raw)
                self.assertTrue(listing['pic']['setup'])
                self.assertEqual(listing['pic']['reason'], '')
                self.assertEqual(listing['instructions'][0]['inferred'], [])
                self.assertIn('"hello"@GOTOFF', listing['text'])
                refs = listing['references']
                self.assertEqual([r['kind'] for r in refs], ['string', 'constant', 'table'])
                self.assertEqual(refs[1]['values'][0]['float'], '0.9')
                self.assertTrue(refs[2]['table_relative'])
                self.assertEqual([e['label'] for e in refs[2]['entries']], ['L0001', 'table+0x4'])

    def test_setup_must_equal_dynamic_table_address_exactly(self):
        for got, addend in ((0x6001, '20411'), (0x6000, '20412')):
            with self.subTest(got=got, addend=addend):
                w, raw = self.pic(got=got, addend=addend)
                listing = self.listing(w, raw)
                self.assertEqual(listing['references'], [])
                self.assertEqual(listing['pic']['reason'], 'got_mismatch')
        w, raw = self.pic()
        w.sections = [s for s in w.sections if s['name'] != '.dynamic']
        self.assertEqual(self.listing(w, raw)['pic']['reason'], 'missing_got')

    def test_whole_function_writes_veto_including_before_setup_and_partial_register(self):
        for register, write in [('ebx', 'mov %eax,%ebx'), ('ebx', 'inc %bl'),
                                ('ebx', 'xchg %ebx,%eax'), ('ebx', 'cpuid'),
                                ('ecx', 'mov %eax,%ecx'), ('ecx', 'inc %ch'),
                                ('ecx', 'loop 1000'), ('ecx', 'rep movsb %ds:(%esi),%es:(%edi)')]:
            for address in ('1002', '104a'):
                with self.subTest(register=register, write=write, address=address):
                    w, raw = self.pic(register)
                    raw += f'{address}: 90 {write}\n'
                    raw = ''.join(sorted(raw.splitlines(True), key=lambda line: int(line.split(':')[0], 16)))
                    listing = self.listing(w, raw)
                    self.assertEqual(listing['references'], [])
                    self.assertEqual(listing['pic']['reason'], 'register_write')

    def test_other_calls_allowed_only_for_ebx(self):
        for register in ('ebx', 'ecx'):
            for call in ('call 3000', 'call *%eax'):
                with self.subTest(register=register, call=call):
                    w, raw = self.pic(register)
                    listing = self.listing(w, raw+f'104a: 90 {call}\n')
                    if register == 'ebx':
                        self.assertEqual(listing['pic']['reason'], '')
                    else:
                        self.assertEqual(listing['pic']['reason'], 'other_call')
                        self.assertEqual(listing['references'], [])

    def test_standalone_prefix_does_not_crash_register_scan(self):
        w, raw = self.pic()
        self.assertEqual(self.listing(w, raw+'104a: 90 rep\n')['pic']['reason'], '')

    def test_setup_requires_adjacent_thunk_and_matching_destination(self):
        w, raw = self.pic()
        for changed in (raw.replace('1045:', '1046:'), raw.replace('$20411,%ebx', '$20411,%ecx'),
                        raw.replace('1045: 90 add', '1045: 90 nop\n1046: 90 add')):
            with self.subTest(changed=changed):
                self.assertEqual(self.listing(w, changed)['references'], [])


class PacketMetadataTests(RootCase):
    fixture = repairs.ExportRepairsTests.fixture
    sample = repairs.ExportRepairsTests.sample
    config = repairs.ExportRepairsTests.config
    kit = repairs.ExportRepairsTests.kit
    export = repairs.ExportRepairsTests.export
    function = repairs.ExportRepairsTests.function
    install = repairs.ExportRepairsTests.install

    def test_header_copy_file_record_and_unassigned_format(self):
        w = Writer(2)
        text = w.section('.text', bytes(80), flags=6, address=0x1000)
        w.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('first', 0x1000, 20, binding=0, section=text)
        w.symbol('last', 0x103c, 20, binding=0, section=text)
        w.symbol('header', 0x1014, 20, binding=2, section=text)
        w.symbol('own', 0x1028, 20, section=text)
        c = self.install(w, ''.join(f'{a:x}: 00 nop\n' for a in range(0x1000, 0x1050)))
        self.export(c)
        header = self.function(c, 'header')
        self.assertEqual(header['unit'], '')
        self.assertEqual(header['emitted_in'], 'unit.cpp')
        packet = packets.render(c, header)['text']
        self.assertIn('Emitted with file record: unit.cpp (table ', packet)
        self.assertIn('; basis anchored)', packet)
        self.assertNotIn('unassigned', packet)
        self.assertIn('Emitted with file record: unit.cpp', packets.render(c, dict(header, size=1))['text'])
        self.assertIn('Previous and next assigned function by address in that record:', packet)
        self.assertIn('Previous: first', packet)
        self.assertIn('Next: own', packet)
        unassigned = dict(header, emitted_in='', unit='')
        self.assertEqual(packets.file_record(unassigned), 'File record: unassigned')
        self.assertNotIn('File record: unassigned (', packets.render(c, unassigned)['text'])

    def test_neighbours_explain_intervening_other_and_undecided_records(self):
        w = Writer(2)
        text = w.section('.text', bytes(80), flags=6, address=0x1000)
        w.symbol('a.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('first', 0x1000, 20, binding=0, section=text)
        w.symbol('last', 0x103c, 20, binding=0, section=text)
        w.symbol('b.cpp', kind=4, binding=0, section=0xfff1)
        w.symbol('other', 0x1014, 20, binding=0, section=text)
        w.symbol('undecided', 0x1028, 20, section=text)
        c = self.install(w, ''.join(f'{a:x}: 00 nop\n' for a in range(0x1000, 0x1050)))
        self.export(c)
        first, last = self.function(c, 'first'), self.function(c, 'last')
        self.assertEqual(first['neighbours']['next'], 'last')
        self.assertEqual(first['neighbours']['next_intervening'], 2)
        self.assertEqual(last['neighbours']['previous_intervening'], 2)
        self.assertIn('Next: last (2 functions of other or undecided records in between)', packets.render(c, first)['text'])

    def test_pic_export_report_counts_setups_skips_and_reference_kinds(self):
        w, raw = TableRegisterTests.pic(TableRegisterTests())
        other = w.section('.text.no_references', bytes(12), flags=6, address=0x8000)
        w.symbol('no_references', 0x8000, 12, section=other)
        raw += '8000: e8 00 00 00 00 call 2000\n8005: 81 c3 fb df ff ff add $-8197,%ebx\n800b: c3 ret\n'
        c = self.install(w, raw)
        report = self.export(c)
        self.assertEqual(report['pic'], dict(functions_with_setup=2, functions_annotated=1,
                         skipped={'no_setup': 1, 'no_references': 1}, references={'string': 1, 'constant': 1, 'table': 1}))
        self.assertIn('Position-independent table register:', disasm.report_text(report))
        self.assertIn('"functions_annotated": 1', disasm.report_text(report))

    def test_workitem_summary_distinguishes_tables_from_other_indirect_jumps(self):
        c = self.config()
        rows = [dict(program='a', address=0x1000, size=1, name='a', binding='global', unit='', body=b'a',
                     instructions=1, switch_tables=1, indirect_jumps=1, other_indirect_jumps=0),
                dict(program='a', address=0x1001, size=1, name='b', binding='global', unit='', body=b'b',
                     instructions=1, switch_tables=0, indirect_jumps=1, other_indirect_jumps=1)]
        output, report = workitems.build(c, rows)
        summary = report['programs']['a']
        self.assertEqual(summary['switch_tables'], 1)
        self.assertEqual(summary['other_indirect_jumps'], 1)
        self.assertEqual([r['switch_tables'] for r in output], [1, 0])
        self.assertIn('| Address tables | Other indirect jumps |', workitems.markdown(report))
