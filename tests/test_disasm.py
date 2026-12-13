"""Kit-output samples and invented ELF extents exercise export and real packets."""
import csv
import io
import json
from pathlib import Path
import sqlite3
from unittest.mock import patch

from match import ELF
from recon import disasm, packets, workitems, workers, chat
from recon.config import ReconError
from recon.state import State
from match_fixtures import Writer
from support import RootCase
import test_worker_config

FIXTURES = Path(__file__).parent/'fixtures/disasm'


class DisassemblyTests(RootCase):
    fixture = test_worker_config.WorkerConfigTests.fixture

    def sample(self, name):
        return (FIXTURES/name).read_text()

    def config(self, raw=None, *, aliases=False, zero=False):
        c = self.fixture()
        raw = self.sample('text-start.asm') if raw is None else raw
        instructions = list(disasm.parse(io.StringIO(raw)))
        start = instructions[0]['address']
        # Keep one contiguous section. The sample may stop at a window boundary.
        body = b''.join(row['bytes'] for row in instructions)
        self.assertTrue(all(a['address']+len(a['bytes']) == b['address'] for a,b in zip(instructions,instructions[1:])))
        w = Writer(2)
        text = w.section('.text', body, flags=6, address=start)
        w.section('.rodata', b'hello\n"world"\0'+bytes(range(80)), address=0x8884190)
        w.symbol('sample.cpp', binding=0, kind=4, section=0xfff1)
        name = '_Z6samplev'
        w.symbol(name, start, len(body), section=text, binding=0)
        if aliases: w.symbol('alias', start, len(body), section=text)
        if zero: w.symbol('empty', start, 0, section=text)
        (self.root/'original').write_bytes(w.build())
        c.data['originals'] = {'fixture': str(self.root)}
        c.data['programs'] = {'a': dict(root='fixture', file='original', step=1)}
        self.raw = raw
        self.calls = []
        return c

    def kit(self, config, kit, work, command, original):
        from recon.toolchains import validate_work
        validate_work(config, work)
        self.calls.append(command)
        if command[-1] == '/original/program':
            (work/'objdump.txt').write_text(self.raw+'\n'+self.sample('plt.asm'))
        else:
            names = (work/'names').read_text().splitlines()
            (work/'demangled').write_text('\n'.join('sample()' if n == '_Z6samplev' else n for n in names)+'\n')

    def export(self, c):
        with patch.object(disasm, 'container_call', self.kit):
            return disasm.export(c, 'a', identity_fn=lambda *_: {'image':'fixture', 'rootfs':'fixture'})

    def function(self, c, name='_Z6samplev'):
        db = disasm.open_index(c, 'a')
        try:
            return disasm.read_function(db, name)
        finally:
            db.close()

    def test_sample_export_coverage_cache_demangling_and_clone_listing(self):
        c = self.config(aliases=True, zero=True)
        report = self.export(c)
        self.assertEqual(report['functions'], 3)
        self.assertEqual(report['exact_coverage'], 3, report)
        self.assertEqual(report['failures'], [])
        self.assertEqual(len(self.calls), 2)
        with patch.object(disasm, 'parse', side_effect=AssertionError('cached index must not parse raw text')):
            self.assertEqual(self.export(c), report)
            self.assertTrue(self.function(c)['coverage'])
        self.assertEqual(len(self.calls), 2)
        f = self.function(c)
        self.assertEqual(f['prototype'], 'sample()')
        self.assertIn('__libc_start_main@plt', f['listing']['text'])
        self.assertIn('inferred string:', f['listing']['text'])
        self.assertIn('L', f['listing']['text'])
        db = disasm.open_index(c, 'a')
        try:
            self.assertEqual(db.execute('SELECT count(*) FROM listings').fetchone()[0], 2)
            ids = [r[0] for r in db.execute('SELECT listing FROM functions WHERE name != "empty"')]
            self.assertEqual(ids[0], ids[1])
        finally: db.close()
        difficulty = list(csv.DictReader(io.StringIO((self.root/'targets/a/difficulty.csv').read_text())))
        self.assertEqual(len(difficulty), 3)
        self.assertEqual({r['coverage'] for r in difficulty}, {'True'})
        self.assertIn('exact coverage 3; failures 0', disasm.report_text(report))
        # Identical originals share raw output but retain target-specific ids.
        (self.root/'copy').write_bytes((self.root/'original').read_bytes())
        c.data['programs']['b'] = dict(root='fixture', file='copy', step=1)
        with patch.object(disasm, 'container_call', self.kit):
            disasm.export(c, 'b', identity_fn=lambda *_: {'image':'fixture', 'rootfs':'fixture'})
        self.assertEqual(len(self.calls), 2)
        self.assertEqual(self.function(c)['id'], f['id'])

    def test_missing_index_rebuilds_without_disassembly_or_demangling(self):
        c = self.config()
        report = self.export(c)
        pointer = json.loads((self.root/'targets/a/disasm.json').read_text())
        (self.root/pointer['database']).unlink()
        self.assertEqual(self.export(c), report)
        self.assertEqual(len(self.calls), 2)
        (self.root/'original').write_bytes(b'changed')
        with self.assertRaisesRegex(ReconError, 'original changed'):
            disasm.open_index(c, 'a')

    def test_distinct_clone_extents_share_short_listing_but_check_independently(self):
        raw = 'Disassembly of section .text:\n1000: c3 ret\n1001: c3 ret\n'
        c = self.config(raw)
        w = Writer(2)
        text = w.section('.text', b'\xc3\xc3', flags=6, address=0x1000)
        w.symbol('first', 0x1000, 1, section=text)
        w.symbol('second', 0x1001, 1, section=text)
        (self.root/'original').write_bytes(w.build())
        report = self.export(c)
        self.assertEqual((report['exact_coverage'], report['shared_listings']), (2, 1))
        first, second = self.function(c, 'first'), self.function(c, 'second')
        self.assertEqual(first['listing']['text'], second['listing']['text'])
        self.assertEqual(second['listing']['origin'], 0x1001)
        packet = packets.find(c, second['id'])['text']
        self.assertIn('Bytes\nc3', packet)
        self.assertNotIn('Rules', packet)
        self.assertIn('Shared normalized listing', packet)

    def test_plt_offsets_and_bounded_escaped_string_annotations(self):
        w = Writer(2)
        text = w.section('.text', b'\xc3', flags=6, address=0x1000)
        w.symbol('f', 0x1000, 1, section=text)
        w.section('.rodata', b'line\n"quote"\0'+b'x'*300+b'\0\xff\0', address=0x4000)
        refs = disasm.References(ELF(w.build()))
        self.assertIn('\\n\\"quote\\"', refs.data(0x4000)['label'])
        self.assertTrue(refs.data(0x400d)['shortened'])
        self.assertEqual(refs.data(0x400d+301)['kind'], 'constant')
        raw = '1000: e8 11 20 00 00 call 3016 <wrong>\n'
        listing = disasm.normalise(list(disasm.parse(io.StringIO(raw))), dict(address=0x1000,size=5),refs,{0x3010:'imported@plt'})
        self.assertIn('call imported@plt+0x6', listing['text'])
        self.assertEqual(listing['callees'],['imported'])

    def test_explicit_trial_selects_real_function_ids(self):
        c = self.config('Disassembly of section .text:\n1000: c3 ret\n')
        self.export(c)
        observed = []
        def run(config, tier, model, folder, compare, *, trial):
            metadata = workers.read_job(folder)
            observed.extend(metadata['functions'])
            self.assertTrue(trial)
            function = metadata['functions'][0]
            self.assertTrue((folder/'packet'/function/'packet.md').is_file())
            self.assertNotIn('placeholders for a protocol trial',chat.compose(config,folder,metadata,[function]))
            return dict(model=model,status='completed')
        with patch.object(workers,'run',run):
            result = workers.trial(c,'small','first',1,real_packets=True)
        self.assertEqual(result['status'],'completed')
        self.assertEqual(observed,[self.function(c)['id']])

    def test_middle_window_does_not_invent_a_boundary(self):
        raw = self.sample('text-mid.asm')
        first = next(disasm.parse(io.StringIO(raw)))
        self.assertEqual(first['address'], 0x8400000)
        c = self.config(raw)
        # Extend the symbol backwards to include a byte not in the window.
        w = Writer(2)
        body = b'\x90'+b''.join(r['bytes'] for r in disasm.parse(io.StringIO(raw)))
        section = w.section('.text', body, flags=6, address=first['address']-1)
        w.symbol('window', first['address']-1, len(body), section=section)
        (self.root/'original').write_bytes(w.build())
        report = self.export(c)
        self.assertEqual(report['exact_coverage'], 0)
        self.assertEqual(len(report['failures']), 1)
        self.assertIn('extent', report['failures'][0]['reason'])

    def test_bad_decode_mismatch_missing_and_crossing_instruction(self):
        raw = 'Disassembly of section .text:\n1000:\t90\tnop\n1001:\tc3\tret\n'
        for replacement in ('1001:\tc3\t(bad)', '1001:\tcc\tint3', '', '1001:\tc3 90\tret'):
            with self.subTest(replacement=replacement):
                c = self.config(raw)
                self.raw = raw.replace('1001:\tc3\tret', replacement)
                # Each iteration has a distinct cache for the invented image identity.
                import shutil
                shutil.rmtree(self.root/'cache/disasm', ignore_errors=True)
                (self.root/'targets/a/disasm.json').unlink(missing_ok=True)
                report = self.export(c)
                self.assertEqual(report['exact_coverage'], 0, report)
                self.assertEqual(len(report['failures']), 1)

    def test_continuations_and_metrics_inferred_object_and_function(self):
        raw = '''Disassembly of section .text:
1000: 83 ec 20              sub $0x20,%esp
1003: d9 e8                 fld1
1005: f3 0f 58 c1           addss %xmm1,%xmm0
1009: 75 f8                 jne 1003 <loop>
100b: ff 24 85 00 30 00 00  jmp *0x3000(,%eax,4)
1012: b8 00 40 00 00        mov $0x4000,%eax
1017: 0f 85 00 00 00 00     jne 101d <callee+0x1>
101d: 90                    nop
101e: 66 66 66 66 66 66 66  data16
1025: 66 90
'''
        w = Writer(2)
        text = w.section('.text', bytes(64), flags=6, address=0x1000)
        ro = w.section('.rodata', bytes(range(80)), address=0x3000)
        w.symbol('table', 0x3000, 80, section=ro, kind=1)
        w.symbol('callee', 0x101c, 4, section=text)
        extra = w.section('.text.other', b'\xc3', flags=6, address=0x4000)
        w.symbol('other', 0x4000, 1, section=extra)
        rows = list(disasm.parse(io.StringIO(raw)))
        self.assertEqual(len(rows[-1]['bytes']), 9)
        listing = disasm.normalise(rows, dict(address=0x1000,size=64), disasm.References(ELF(w.build())), {})
        m = listing['metrics']
        self.assertEqual((m['conditional_branches'],m['backward_jumps'],m['indirect_jumps'],m['floating_point'],m['stack_frame']), (2,1,1,2,32))
        self.assertIn('L0003:', listing['text'])
        self.assertIn('inferred function: other', listing['text'])
        ref = next(r for r in listing['references'] if r.get('name', r['label']) == 'table')
        self.assertEqual(len(bytes.fromhex(ref['hex'])),8)
        # A branch outside the function gets a named offset.
        row = dict(address=0x1000,size=16)
        short = disasm.normalise(rows, row, disasm.References(ELF(w.build())), {})
        self.assertIn('callee+0x1',short['text'])

    def test_real_packet_adapters_short_form_and_size_distribution(self):
        c = self.config()
        self.export(c)
        f = self.function(c)
        packet = packets.find(c,f['id'])
        self.assertIn('sample()',packet['text'])
        self.assertIn('Rules',packet['text'])
        self.assertEqual(packet,packets.find(c,f['id']))
        folder = workers.create_job(c,'small',[f['id']],identifier='real')
        metadata = workers.read_job(folder)
        self.assertTrue((folder/'packet'/f['id']/'packet.md').exists())
        request = chat.compose(c,folder,metadata,[f['id']])
        self.assertIn('sample()',request)
        self.assertNotIn('Function packet is not built',request)
        workers.inspect_job(folder,metadata,c.data['tiers']['small']['attempts'])
        trial = workers.create_job(c,'small',[f['id']],trial=True,identifier='placeholder')
        self.assertTrue((trial/'packet'/f['id']/'placeholder.md').exists())
        real_trial = workers.create_job(c,'small',[f['id']],trial=True,real_packets=True,identifier='realtrial')
        self.assertTrue((real_trial/'packet'/f['id']/'packet.md').exists())
        report = workitems.workitems(c,packet_sizes=True)
        tier = workers.tier_for(c,f['size'])
        summary = report['programs']['a']['tiers'][tier]
        self.assertEqual(summary['packet_sizes']['functions'],1)
        self.assertEqual(summary['packet_sizes']['emitted']['maximum'],packet['bytes'])
        self.assertIn('Packet sizes by tier',workitems.markdown(report))
        small = dict(f,size=1,body='c3')
        text = packets.render(c,small,'hint, unverified')['text']
        self.assertIn('Bytes',text)
        self.assertNotIn('Rules',text)
        self.assertNotIn('hint, unverified',text)

    def test_packet_bound_promotion_and_reference_hint(self):
        c = self.config()
        self.export(c)
        f = self.function(c)
        (self.root/'ref').mkdir()
        (self.root/'ref/hint.cpp').write_text('int sample() { return 42; }\n')
        from recon.reference import ALIASES
        state = State(self.root)
        try:
            state.db.execute('INSERT INTO reference_entries VALUES(?,?,?,?,?,?,?)',
                             (ALIASES.get('a','a'), '0x1',f['name'],'hint.cpp',1,1,'fixture'))
        finally:
            state.close()
        p = packets.find(c,f['id'])
        self.assertIn('hint, unverified: hint.cpp:1-1',p['text'])
        self.assertIn('return 42',p['text'])
        c.data['chat']['packet_bytes']=512
        p = packets.find(c,f['id'])
        self.assertLessEqual(p['bytes'],512)
        self.assertGreater(p['full_bytes'],512)
        self.assertTrue(p['exceeds_bound'])
        self.assertIn('Packet shortened:',p['text'])
        report = workitems.workitems(c,packet_sizes=True)
        rows = list(csv.DictReader(io.StringIO((self.root/'targets/work-items.csv').read_text())))
        self.assertTrue(rows[0]['next_tier'])
        self.assertEqual(rows[0]['packet_exceeds_bound'],'True')
        tier = workers.tier_for(c,f['size'])
        self.assertEqual(report['programs']['a']['tiers'][tier]['packet_sizes']['exceeds_bound'],1)
