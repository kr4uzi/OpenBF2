"""The unit judge reads hand-made ELF images; no compiler or program is run."""
import contextlib
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from match import ELF, Unusable
from match.__main__ import main
from match.unit import compare_unit
from match_fixtures import Writer, u32


def fixture(*, change='', foreign=False):
    p, o = Writer(2), Writer(1)
    # Named references can be byte-normalized while their data changes.
    new = bytearray(b'\x90'*45)
    old = bytearray(new)
    funcs = [('begin', 0, 1, 0), ('read_data', 4, 6, 1), ('middle', 12, 1, 0),
             ('inline_helper', 16, 1, 2), ('read_string', 20, 6, 1), ('end', 28, 1, 0),
             ('_GLOBAL__I_unit_cpp', 32, 1, 0), ('read_bss', 36, 6, 1), ('last', 44, 1, 0)]
    for _, pos, size, _ in funcs:
        new[pos:pos+size] = old[pos:pos+size] = b'\xc3' if size == 1 else b'\xa1'+u32(0)+b'\xc3'
    old[5:9], old[21:25], old[37:41] = u32(0x4000), u32(0x6000), u32(0x7004)
    if foreign: old[16] = 0x90
    if change == 'function': new[0] = 0xcc
    if change == 'code_gap': old[1] = 0xcc
    if change == 'padding': new[1] = 0xcc
    if change == 'swapped_functions':
        funcs = [(name, 12 if name == 'begin' else 0 if name == 'middle' else pos, size, binding) for name,pos,size,binding in funcs]
    pt = p.section('.text', bytes(old)+b'\x90'*(0x100-45)+b'\xc3\x90\x90\x90\xc3\x90\x90\x90\xc3', flags=6, address=0x1000)
    ot = o.section('.text', bytes(new), flags=6)
    pd = p.section('.data', u32(1)+u32(0x1000)+u32(0x100c)+u32(2), flags=3, address=0x4000, align=4)
    od = o.section('.data', u32(1)+u32(0)+u32(0)+u32(3 if change == 'data' else 2), flags=3, align=4)
    pr = p.section('.rodata', b'hello\0', address=0x6000)
    odr = o.section('.rodata.str1.1', b'jello\0' if change == 'string' else b'hello\0', flags=2|16|32, entry=1)
    pb = p.section('.bss', kind=8, size=12, flags=3, address=0x7000, align=4)
    ob = o.section('.bss', kind=8, size=12, flags=3, align=4)
    p.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
    record = 1
    o.symbol('unit.cpp', kind=4, binding=0, section=0xfff1)
    candidate_symbols = {}
    for name,pos,size,binding in funcs:
        if binding == 0:
            truepos = 0 if name == 'begin' else 12 if name == 'middle' else pos
            p.symbol(name, 0x1000+truepos, size, binding=0, section=pt)
    for name, pos, size in [('left',0,4), ('table',4,8), ('right',12,4)]:
        p.symbol(name, 0x4000+pos, size, binding=0, kind=1, section=pd)
        opos = 12 if change == 'swapped_data' and name == 'left' else 0 if change == 'swapped_data' and name == 'right' else pos
        o.symbol(name, opos, size, binding=0, kind=1, section=od)
    for name,pos in [('b_left',0), ('b_mid',4), ('b_right',8)]:
        p.symbol(name, 0x7000+pos, 4, binding=0, kind=1, section=pb)
        candidate_symbols[name] = o.symbol(name, pos, 8 if change == 'bss_size' and name == 'b_mid' else 4, binding=0, kind=1, section=ob)
    p.symbol('other.cpp', kind=4, binding=0, section=0xfff1)
    p.symbol('other_begin',0x1100,1,binding=0,section=pt)
    p.symbol('other_end',0x1108,1,binding=0,section=pt)
    for name,pos,size,binding in funcs:
        if binding:
            p.symbol(name, 0x1104 if foreign and binding == 2 else 0x1000+pos, size, binding=binding, section=pt)
        if change == 'missing' and name == 'middle' or change == 'missing_header' and binding == 2: continue
        candidate_section = ot
        if foreign and binding == 2:
            candidate_section = o.section('.gnu.linkonce.t.inline_helper', b'\xcc' if change == 'header' else b'\xc3', flags=6)
            new[pos] = 0x90
            o.sections[ot]['data'] = bytes(new)
        candidate_symbols[name] = o.symbol(name, 0 if candidate_section != ot else pos, size, binding=binding, section=candidate_section)
    if change == 'extra': o.symbol('extra',2,1,section=ot)
    string = o.symbol('',kind=3,binding=0,section=odr)
    data = o.symbol('',kind=3,binding=0,section=od)
    o.relocation(ot, [(5,data,1),(21,string,1),(37,candidate_symbols['b_mid'],1)])
    if change == 'missing': candidate_symbols['middle'] = o.symbol('middle', section=0)
    target = candidate_symbols['middle' if change != 'table' else 'begin']
    o.relocation(od, [(4,candidate_symbols['begin'],1),(8,target,1)])
    pc = p.section('.ctors',u32(0x1020),flags=3,address=0x8000,align=4)
    oc = o.section('.ctors',u32(0),flags=3,align=4)
    if change != 'removed_static': o.relocation(oc,[(0,candidate_symbols['_GLOBAL__I_unit_cpp'],1)])
    if change == 'unused': o.section('.mystery',b'1234',flags=2)
    if change == 'unreachable_string': o.sections[odr]['data'] += b'unused\0'; o.sections[odr]['size'] += 7
    if change == 'header':
        if not foreign:
            new[16] = 0xcc; o.sections[ot]['data']=bytes(new)
    return p.build(), o.build(), record


class UnitTests(unittest.TestCase):
    def judge(self, **kw):
        p,o,n = fixture(**kw)
        return compare_unit(ELF(p),ELF(o),file_record=n)

    def test_base_complete_and_function_bss_resolved(self):
        result, code = self.judge()
        self.assertEqual((result['state'],code),('complete',0),result)
        self.assertTrue(all(r['state']=='exact' for r in result['checks']))
        bss = next(r for r in result['checks'] if r['name']=='read_bss')
        self.assertEqual(bss['function']['state'],'exact')

    def test_each_rule_detects_its_change(self):
        for change, check, state in [('function','functions','different'),('missing','functions','missing'),
                ('extra','functions','extra'),('table','data','different'),('data','data','different'),
                ('bss_size','bss','different'),('string','rodata','different'),('removed_static','startup','unverified'),
                ('unused','coverage','unverified'),('unreachable_string','rodata','unverified'),
                ('padding','coverage','unverified'),('code_gap','coverage','unverified'),
                ('swapped_data','order','different'),('swapped_functions','order','different')]:
            with self.subTest(change=change):
                r,code=self.judge(change=change)
                self.assertEqual(code,1)
                self.assertTrue(any(x['check']==check and x['state']==state for x in r['checks']),r)

    def test_header_difference_fails_only_keeper(self):
        own,code=self.judge(change='header')
        self.assertEqual(code,1)
        self.assertTrue(any(r['check']=='headers' and r['state']=='different' for r in own['checks']))
        other,code=self.judge(change='header',foreign=True)
        self.assertEqual(code,0,other)
        self.assertTrue(any(r['state']=='different' for r in other['header_copies']))
        self.assertIn('do not fail',other['header_note'])

    def test_kept_header_absent_from_candidate_is_missing(self):
        result,code=self.judge(change='missing_header')
        self.assertEqual(code,1)
        self.assertTrue(any(r['check']=='headers' and r['state']=='missing' for r in result['checks']))

    def test_cli_json_report_exit_and_bad_scope(self):
        p,o,n=fixture()
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder); (root/'p').write_bytes(p); (root/'o').write_bytes(o)
            args=['unit','--program',str(root/'p'),'--object',str(root/'o'),'--file-record',str(n)]
            with contextlib.redirect_stdout(io.StringIO()) as out:
                self.assertEqual(main(args+['--json','--report',str(root/'report')]),0)
            self.assertEqual(json.loads(out.getvalue())['state'],'complete')
            report=(root/'report').read_text(); self.assertEqual(json.loads(report)['state'],'complete'); self.assertNotIn(folder,report)
            with contextlib.redirect_stderr(io.StringIO()) as err:
                self.assertEqual(main(args[:-1]+['999']),2)
            self.assertNotIn('Traceback',err.getvalue())
            with contextlib.redirect_stderr(io.StringIO()):
                self.assertEqual(main(args+['--report',str(root/'p')]),2)
            self.assertEqual((root/'p').read_bytes(),p)

    def test_local_symbols_without_record_scope_are_not_global_claims(self):
        p,o,n=fixture(); p=ELF(p)
        # Unscoped local symbols cannot be claimed as globals from an object.
        for s in p.symtab:
            if s.kind==2 and s.scope==p.file_record(n).scope: s.scope=None
        result,code=compare_unit(p,ELF(o),file_record=n)
        self.assertEqual(code,1)
        self.assertTrue(any(r['check']=='functions' and r['state']=='extra' for r in result['checks']))

    def test_bounds_refuse_rather_than_truncate(self):
        with patch('match.unit.MAX_REPORT',10),self.assertRaisesRegex(Unusable,'report byte'):
            self.judge()
        with patch('match.unit.MAX_ROWS',1),self.assertRaisesRegex(Unusable,'row bound'):
            self.judge()

    def test_standalone_package_has_no_engine_import(self):
        for p in (Path(__file__).resolve().parents[1]/'match').glob('*.py'):
            self.assertNotIn('from recon',p.read_text())
            self.assertNotIn('import recon',p.read_text())
