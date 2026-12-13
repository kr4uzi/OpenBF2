"""Per-function targets, inferred references and worker packet boundaries."""
import io
import re
import struct
from pathlib import Path
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import disasm, packets, workers, workitems
from support import RootCase
import test_disasm


class ExportRepairsTests(RootCase):
    fixture = test_disasm.DisassemblyTests.fixture
    sample = test_disasm.DisassemblyTests.sample
    config = test_disasm.DisassemblyTests.config
    kit = test_disasm.DisassemblyTests.kit
    export = test_disasm.DisassemblyTests.export
    function = test_disasm.DisassemblyTests.function

    def install(self, w, raw):
        c = self.config('1000: c3 ret\n')
        (self.root/'original').write_bytes(w.build())
        self.raw = raw
        return c

    def test_equal_bytes_with_different_own_calls_do_not_share(self):
        w = Writer(2)
        raw = ''
        for name, start in [('first', 0x1000), ('second', 0x1010)]:
            section = w.section('.text.'+name, b'\xe8\xfb\x0f\0\0\xc3', flags=6, address=start)
            w.symbol(name, start, 6, section=section)
            raw += f'{start:x}: e8 fb 0f 00 00 call {start+0x1000:x}\n{start+5:x}: c3 ret\n'
            callee = w.section('.text.callee.'+name, b'\xc3', flags=6, address=start+0x1000)
            w.symbol('callee_'+name, start+0x1000, 1, section=callee)
            raw += f'{start+0x1000:x}: c3 ret\n'
        c = self.install(w, raw)
        report = self.export(c)
        first, second = self.function(c, 'first'), self.function(c, 'second')
        self.assertTrue(first['coverage'] and second['coverage'])
        self.assertIn('call callee_first', first['listing']['text'])
        self.assertIn('call callee_second', second['listing']['text'])
        self.assertEqual(second['listing']['callee_prototypes'], {'callee_second': 'callee_second'})
        self.assertEqual(report['byte_identical_groups_split'], 1)
        self.assertEqual(report['shared_listings'], 3)

    def test_failed_clone_never_borrows_passed_listing_in_either_order(self):
        for failed_first in (False, True):
            with self.subTest(failed_first=failed_first):
                w = Writer(2)
                section = w.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
                w.symbol('first', 0x1000, 1, section=section)
                w.symbol('second', 0x1001, 1, section=section)
                raw = '1000: '+('cc int3' if failed_first else 'c3 ret')+'\n'
                raw += '1001: '+('c3 ret' if failed_first else 'cc int3')+'\n'
                c = self.install(w, raw)
                # The input identity is deliberately equal across these runs.
                import shutil
                shutil.rmtree(self.root/'cache/disasm', ignore_errors=True)
                (self.root/'targets/a/disasm.json').unlink(missing_ok=True)
                report = self.export(c)
                first, second = self.function(c, 'first'), self.function(c, 'second')
                self.assertEqual((first['coverage'], second['coverage']), (not failed_first, failed_first))
                self.assertIn('int3', (first if failed_first else second)['listing']['text'])
                self.assertIn('ret', (second if failed_first else first)['listing']['text'])
                self.assertEqual(report['shared_listings'], 2)

    def test_coverage_status_separates_even_identical_normalized_text(self):
        w = Writer(2)
        section = w.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
        w.symbol('first', 0x1000, 1, section=section)
        w.symbol('second', 0x1001, 1, section=section)
        c = self.install(w, '1000: c3 ret\n1001: cc int3\n')
        actual = disasm.normalise
        def same_text(*args):
            listing = actual(*args)
            listing['text'] = 'equal\n'
            return listing
        with patch.object(disasm, 'normalise', same_text):
            self.assertEqual(self.export(c)['shared_listings'], 2)

    def test_neighbours_use_address_order_within_file_record(self):
        w = Writer(2)
        text = w.section('.text', b'\xc3'*5, flags=6, address=0x1000)
        w.symbol('one.cpp', binding=0, kind=4, section=0xfff1)
        w.symbol('last', 0x1004, 1, binding=0, section=text)
        w.symbol('first', 0x1000, 1, binding=0, section=text)
        w.symbol('middle', 0x1002, 1, binding=0, section=text)
        w.symbol('two.cpp', binding=0, kind=4, section=0xfff1)
        w.symbol('other', 0x1001, 1, binding=0, section=text)
        c = self.install(w, ''.join(f'{a:x}: c3 ret\n' for a in range(0x1000, 0x1005)))
        self.export(c)
        self.assertEqual(self.function(c, 'first')['neighbours'], dict(previous='', next='middle', previous_intervening=0, next_intervening=1))
        self.assertEqual(self.function(c, 'middle')['neighbours'], dict(previous='first', next='last', previous_intervening=1, next_intervening=0))
        self.assertEqual(self.function(c, 'last')['neighbours'], dict(previous='middle', next='', previous_intervening=0, next_intervening=0))
        self.assertEqual(self.function(c, 'other')['neighbours'], dict(previous='', next='', previous_intervening=0, next_intervening=0))
        self.assertLess(self.function(c, 'last')['symbol_index'], self.function(c, 'first')['symbol_index'])

    def test_foreign_difficulty_table_rewritten_without_kit_calls(self):
        c = self.config()
        self.export(c)
        path = self.root/'targets/a/difficulty.csv'
        expected = path.read_bytes()
        path.write_bytes(expected.replace(b'function-', b'foreign--'))
        self.export(c)
        self.assertEqual(path.read_bytes(), expected)
        self.assertEqual(len(self.calls), 2)

    def test_prediction_suffixes_and_inside_instruction_report(self):
        w = Writer(2)
        section = w.section('.text', b'\x90\x75\xfd\x74\xfc\xc3', flags=6, address=0x1000)
        w.symbol('f', 0x1000, 6, section=section)
        c = self.install(w, '1000: 90 nop\n1001: 75 fd jne,pt 1000\n1003: 74 fc je,pn 1002\n1005: c3 ret\n')
        report = self.export(c)
        listing = self.function(c, 'f')['listing']
        self.assertIn('je,pn L0002 (inside instruction)', listing['text'])
        self.assertNotIn('L0002:', listing['text'])
        self.assertEqual(listing['metrics']['conditional_branches'], 2)
        self.assertEqual(listing['metrics']['backward_jumps'], 2)
        self.assertEqual(report['inside_instruction_jumps'], [dict(name='f', address='0x1000', offset=3, target=2)])
        self.assertIn('inside instruction f: +0x3 -> +0x2', disasm.report_text(report))

    def test_worker_files_are_explicitly_utf8(self):
        c = self.config()
        self.export(c)
        f = self.function(c)
        actual = Path.write_text
        encodings = []
        def write(path, text, *args, **kwargs):
            encodings.append((path.name, kwargs.get('encoding')))
            return actual(path, text, *args, **kwargs)
        with patch.object(Path, 'write_text', write):
            workers.create_job(c, 'small', [f['id']], identifier='utf8')
        for name in ('AGENTS.md', 'packet.md', 'TASK.md', 'try.sh'):
            self.assertIn((name, 'utf-8'), encodings)

    def test_summary_names_backward_jump_count(self):
        c = self.config()
        self.export(c)
        text = workitems.markdown(workitems.workitems(c))
        self.assertIn('| Functions with a backward jump |', text)
        self.assertNotIn('| Loops |', text)

    def test_packet_structure_fences_constants_and_prefixes_program_lines(self):
        c = self.config()
        self.export(c)
        f = self.function(c)
        f['prototype'] = '# forged prototype\n```cpp\nprototype'
        f['neighbours']['previous'] = 'previous\n# forged neighbour\n```'
        f['listing']['callee_prototypes'] = {'callee': '# forged callee\n```cpp'}
        ref = dict(kind='data', value=0x3000, label='table```', hex='01 02')
        f['listing']['references'] = [ref, ref, dict(ref, value=0x3010, label='table```+0x10'),
                                    dict(kind='string', value=0x4000, label='"literal ```"')]
        hint = 'hint, unverified\n```\n# forged reference\n``````\nint x;'
        text = packets.render(c, f, hint)['text']
        self.assertIn('Text: # forged prototype', text)
        self.assertIn('Text: # forged callee', text)
        self.assertIn('Text: # forged neighbour', text)
        self.assertIn('Text: ```cpp', text)
        self.assertEqual(text.count('inferred read-only object table```:'), 1)
        self.assertIn('table```+0x10', text)
        self.assertIn('literal ```', text)
        self.assertIn('```````cpp\n'+hint+'\n```````', text)

    def test_annotation_backticks_are_preserved(self):
        w = Writer(2)
        section = w.section('.rodata', b'literal ```\0', address=0x3000)
        listing = disasm.normalise(list(disasm.parse(io.StringIO('1000: 90 mov $0x3000,%eax\n'))),
                                   dict(address=0x1000, size=1), disasm.References(ELF(w.build())), {})
        self.assertIn('literal ```', listing['text'])
        w.symbol('table```', 0x3000, 12, kind=1, section=section)
        listing = disasm.normalise(list(disasm.parse(io.StringIO('1000: 90 mov $0x3000,%eax\n'))),
                                   dict(address=0x1000, size=1), disasm.References(ELF(w.build())), {})
        self.assertIn('table```', listing['text'])

    def test_constants_reach_short_and_full_packets_with_numeric_views(self):
        w = Writer(2)
        body = bytes.fromhex('d9 05 00 40 00 00 dd 05 04 40 00 00 c3')
        section = w.section('.text', body, flags=6, address=0x1000)
        w.symbol('f', 0x1000, len(body), section=section)
        w.section('.rodata', struct.pack('<f', 0.1)+struct.pack('<d', 1.25), address=0x4000)
        c = self.install(w, '1000: d9 05 00 40 00 00 flds 0x4000\n'
                         '1006: dd 05 04 40 00 00 fldl 0x4004\n100c: c3 ret\n')
        self.export(c)
        f = self.function(c, 'f')
        for size in (13, 17):
            with self.subTest(size=size):
                text = packets.render(c, dict(f, size=size))['text']
                self.assertIn('## Referenced constants\n```\ninferred constant 0x4000:', text)
                self.assertIn('4 bytes: cd cc cc 3d; float: 0.1;', text)
                self.assertIn('int32: 1036831949', text)
                self.assertIn('inferred constant 0x4004:\n  8 bytes:', text)
                self.assertIn('double: 1.25', text)

    def test_shortening_counts_fence_lines_and_preserves_renderer_fences(self):
        text = '```asm\n+0000 mov ``` inline\n+0001 ret\n```\n'
        short = packets.shortened_text(text, len(text)-5)
        self.assertEqual(sum(bool(re.fullmatch(r'`{3,}(?:asm)?', line)) for line in short.splitlines()), 2)
        c = self.config()
        self.export(c)
        f = self.function(c)
        f['listing']['text'] = '+0000 literal ``` inline\n'*100
        hint = 'hint, unverified\n'+('``````\n# reference text\n'*100)
        for bound in (256, 512, 1024, 2048, 4096):
            with self.subTest(bound=bound):
                c.data['chat']['packet_bytes'] = bound
                packet = packets.render(c, f, hint)
                self.assertLessEqual(packet['bytes'], bound)
                opened = None
                for line in packet['text'].split('\n'):
                    match = re.fullmatch(r'(`{3,})([^`]*)', line)
                    if not match:
                        continue
                    if opened is None:
                        opened = match[1]
                    elif not match[2] and len(match[1]) >= len(opened):
                        opened = None
                self.assertIsNone(opened, packet['text'])


class ReferenceRepairsTests(RootCase):
    def listing(self, w, raw, size=128):
        return disasm.normalise(list(disasm.parse(io.StringIO(raw))), dict(address=0x1000, size=size),
                                disasm.References(ELF(w.build())), {})

    def image(self, kind=2):
        w = Writer(kind)
        text = w.section('.text', bytes(128), flags=6, address=0x1000)
        w.symbol('f', 0x1000, 128, section=text)
        ro = w.section('.rodata', bytes(range(96)), address=0x3000)
        w.symbol('table', 0x3000, 80, kind=1, section=ro)
        return w

    def test_read_only_bytes_start_at_offset_and_stop_at_object_end(self):
        refs = disasm.References(ELF(self.image().build()))
        self.assertEqual(bytes.fromhex(refs.data(0x3010)['hex']), bytes(range(16, 80)))
        self.assertEqual(bytes.fromhex(refs.data(0x304f)['hex']), b'\x4f')

    def test_unnamed_constants_interpretations_widths_and_boundaries(self):
        w = self.image()
        w.section('.rodata.unnamed', struct.pack('<f', 0.1)+struct.pack('<d', 1.25)+bytes(range(10)), address=0x4000)
        raw = ('1000: 90 flds 0x4000\n1001: 90 fldl 0x4004\n1002: 90 fldt 0x400c\n'
               '1003: 90 addss 0x4000,%xmm0\n1004: 90 addsd 0x4004,%xmm0\n1005: 90 mov $0x4015,%eax\n')
        listing = self.listing(w, raw)
        self.assertEqual(listing['metrics']['data_references'], 6)
        self.assertIn('inferred constant: 0x4000', listing['text'])
        a, b, c = listing['references'][:3]
        self.assertEqual([v['size'] for v in a['values']], [4])
        self.assertEqual(a['values'][0]['float'], '0.1')
        self.assertEqual(a['values'][0]['int32'], 1036831949)
        self.assertEqual([v['size'] for v in b['values']], [8])
        self.assertEqual(b['values'][0]['double'], '1.25')
        self.assertEqual(c['values'][0], dict(size=10, hex=bytes(range(10)).hex(' ')))
        self.assertEqual(listing['references'][-1]['values'], [])
        self.assertEqual(listing['references'][-1]['hex'], '09')
        for value in (0.1, -0.0, 3.4028234663852886e38):
            raw32 = struct.pack('<f', value)
            self.assertEqual(struct.pack('<f', float(disasm.decimal32(raw32))), raw32)

    def test_sse_memory_width_uses_source_for_conversions_and_packed_operands(self):
        w = self.image()
        w.section('.rodata.constant', bytes(32), address=0x4000)
        for mnemonic, width in [('cvtss2sd', 4), ('cvtsd2ss', 8), ('cvtps2pd', 8),
                                ('cvttpd2dq', 16), ('movlps', 8), ('addps', 16), ('addpd', 16)]:
            with self.subTest(mnemonic=mnemonic):
                listing = self.listing(w, f'1000: 90 {mnemonic} 0x4000,%xmm0\n')
                self.assertEqual(listing['references'][0]['values'][0]['size'], width)

    def pic(self, *, inline=False):
        w = self.image(3)
        thunk = w.section('.text.thunk', b'\xc3', flags=6, address=0x2000)
        w.symbol('__i686.get_pc_thunk.bx', 0x2000, 1, section=thunk)
        w.section('.rodata.string', b'hello\0', address=0x4000)
        w.section('.rodata.constant', struct.pack('<d', 1.25), address=0x5000)
        w.section('.dynamic', struct.pack('<4I', 3, 0x6000, 0, 0), kind=6, flags=3)
        got = w.section('.got', bytes(8), flags=3, address=0x6000)
        dynstr = w.section('.dynstr', b'\0imported\0', kind=3)
        dynsym = w.section('.dynsym', bytes(16)+struct.pack('<IIIBBH', 1, 0, 0, 0x12, 0, 0),
                           kind=11, link=dynstr, entry=16)
        w.relocation(got, [(0x6004, 1, 6)], table=dynsym, name='.rel.dyn')
        raw = '1000: e8 00 00 00 00 call '+('1005\n1005: 5b pop %ebx\n1006: 81 c3 fb 4f 00 00 add $0x4ffb,%ebx\n' if inline else
              '2000\n1005: 81 c3 fb 4f 00 00 add $0x4ffb,%ebx\n')
        raw += ('100c: 90 lea -0x2ff0(%ebx),%eax\n100d: 90 lea -0x4000(%ebx),%eax\n'
                '100e: 90 lea -0x2000(%ebx),%eax\n100f: 90 fldl -0x1000(%ebx)\n'
                '1010: 90 call *0x4(%ebx)\n1011: 90 mov $0x3000,%eax\n'
                '1012: 90 mov $0x2000,%eax\n1013: 90 flds 0x5000\n')
        return w, raw

    def test_pic_thunk_resolves_only_got_relative_references(self):
        w, raw = self.pic()
        listing = self.listing(w, raw)
        self.assertIn('inferred data: table+0x10@GOTOFF', listing['text'])
        self.assertIn('inferred function: __i686.get_pc_thunk.bx@GOTOFF', listing['text'])
        self.assertIn('inferred string: "hello"@GOTOFF', listing['text'])
        self.assertIn('inferred constant: 0x5000@GOTOFF', listing['text'])
        self.assertIn('inferred function: imported@GOT', listing['text'])
        self.assertIn('imported', listing['callees'])
        self.assertEqual(len(listing['references']), 5)

    def test_inline_pc_is_not_a_thunk_setup(self):
        w, raw = self.pic(inline=True)
        self.assertEqual(self.listing(w, raw)['references'], [])

    def test_pic_no_prologue_or_later_register_write_disables_all_inference(self):
        w, raw = self.pic()
        for changed in ('', '1014: 90 mov %eax,%ebx\n',
                        '1014: 90 inc %bl\n', '1014: 90 xchg %ebx,%eax\n',
                        '1014: 90 xadd %ebx,%eax\n', '1014: 90 cpuid\n',
                        '1014: 90 cmpxchg %eax,%ebx\n', '1014: 90 call 2000\n'):
            with self.subTest(changed=changed):
                text = raw.split('100c:', 1)[1] if not changed else raw+changed
                self.assertEqual(self.listing(w, text)['references'], [])

    def test_pic_reads_and_memory_destinations_do_not_clobber_base(self):
        w, raw = self.pic()
        listing = self.listing(w, raw+'1014: 90 mov %eax,(%ebx)\n1015: 90 test %eax,%ebx\n1016: 90 push %ebx\n')
        self.assertEqual(len(listing['references']), 5)
