import unittest
from match import ELF
from match.unit import compare_unit
from match.ownership import check_boundaries
from match_fixtures import Writer, u32


def data_pair(*, writable=False, bss=False, extra=0, wrong=False, referenced=True, named=False, common=False):
    p,o=Writer(2),Writer(1)
    for w in (p,o): w.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
    p.section('.text',b'\xa1'+u32(0x4004 if wrong else 0x4000)+b'\xc3\x90\x90\xc3',flags=6,address=0x1000)
    o.section('.text',b'\xa1'+u32(0)+b'\xc3\x90\x90\xc3',flags=6)
    flags=3 if writable or bss else 2
    pd=p.section('.bss' if bss else '.data' if writable else '.rodata',u32(7)*2+b'\0'*extra,kind=8 if bss else 1,size=8+extra,flags=flags,address=0x4000,align=4)
    od=o.section('.bss' if bss else '.data' if writable else '.rodata',u32(7)*2,kind=8 if bss else 1,size=8,flags=flags,align=4)
    for w,section,base in ((p,1,0x1000),(o,1,0)):
        w.symbol('read',base,6,binding=0,section=section)
        w.symbol('tail',base+8,1,binding=0,section=section)
    if named or common:
        p.symbol('object',0x4000,8,kind=1,binding=0 if not common else 1,section=pd)
        target=o.symbol('object',4 if common else 0,8,kind=1,binding=0 if not common else 1,section=0xfff2 if common else od)
        if common:
            # No allocated section accompanies a COMMON declaration.
            o.sections[od]['size']=0; o.sections[od]['data']=b''
    else: target=o.symbol('',kind=3,binding=0,section=od)
    if referenced: o.relocation(1,[(1,target,1)])
    return p,o,od


class UnitDataTests(unittest.TestCase):
    def judge(self,p,o): return compare_unit(ELF(p.build()),ELF(o.build()),file_record=1)

    def test_anonymous_writable_whole_contribution_resolves_function(self):
        p,o,_=data_pair(writable=True)
        r,code=self.judge(p,o)
        self.assertEqual(code,0,r)
        self.assertTrue(any(x.get('extent')=='whole contribution' for x in r['checks']))

    def test_same_bytes_at_wrong_distance_cannot_replace_writable_contribution(self):
        p,o,_=data_pair(writable=True,wrong=True)
        r,code=self.judge(p,o)
        self.assertEqual(code,1)
        self.assertTrue(any(x['state']=='different' for x in r['checks']))

    def test_writable_bytes_after_contribution_are_joint_evidence(self):
        p,o,_=data_pair(writable=True,extra=4)
        r,code=self.judge(p,o)
        self.assertEqual(code,0,r)
        self.assertEqual(check_boundaries(ELF(p.build()),[r])[1],0)
        self.assertEqual(check_boundaries(ELF(p.build()),[r],all_units=True, objects={1: ELF(o.build())})[1],1)

    def test_anonymous_readonly_per_reference_extent(self):
        p,o,_=data_pair(extra=4)
        r,code=self.judge(p,o)
        self.assertEqual(code,0,r)
        self.assertTrue(any(x.get('inferred') for x in r['checks']))
        self.assertEqual(check_boundaries(ELF(p.build()),[r],all_units=True, objects={1: ELF(o.build())})[1],1)

    def test_unreferenced_equal_readonly_bytes_are_not_searched(self):
        p,o,_=data_pair(referenced=False)
        r,code=self.judge(p,o)
        self.assertEqual(code,1)
        self.assertTrue(any(x['check']=='coverage' and x['name']=='.rodata+0x0' for x in r['checks']))

    def test_common_and_bss_size_and_alignment(self):
        for common in (False,True):
            p,o,od=data_pair(bss=True,named=True,common=common)
            r,code=self.judge(p,o)
            self.assertEqual(code,0,r)
            sym=next(s for s in o.symbols if s[0]=='object')
            i=o.symbols.index(sym)
            o.symbols[i]=(sym[0],sym[1],4,*sym[3:])
            r,code=self.judge(p,o)
            self.assertEqual(code,1)
            self.assertTrue(any(x['check']=='bss' and x['state']=='different' for x in r['checks']))

    def test_own_bss_and_common_objects_need_the_unit_check_and_no_name_proves_them(self):
        from match.function import Judge
        for common in (False,True):
            with self.subTest(common=common):
                p,o,od=data_pair(bss=True,named=True,common=common)
                program,candidate=ELF(p.build()),ELF(o.build())
                alone=Judge(program,candidate,1).compare('read')
                self.assertEqual((alone['state'],alone['data']),('unverified','unverified'))
                self.assertNotIn('by_name',alone)
                self.assertEqual(alone['data_ranges'][0]['section'],'COMMON' if common else '.bss')
                r,code=self.judge(p,o)
                row=next(x['function'] for x in r['checks'] if x['name']=='read')
                self.assertEqual((code,row['state'],row['data']),(0,'exact','verified'),r)
                self.assertNotIn('by_name',row)

    def test_bss_of_another_file_is_established_by_name_in_the_unit(self):
        for operand,state in ((0x4000,'exact'),(0x4004,'different')):
            with self.subTest(operand=operand):
                p,o=Writer(2),Writer(1)
                for w in (p,o): w.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
                p.section('.text',b'\xa1'+u32(operand)+b'\xc3',flags=6,address=0x1000)
                o.section('.text',b'\xa1'+u32(0)+b'\xc3',flags=6)
                pb=p.section('.bss',kind=8,size=8,flags=3,address=0x4000,align=4)
                p.symbol('b.cpp',kind=4,binding=0,section=0xfff1)
                p.symbol('read',0x1000,6,section=1); o.symbol('read',0,6,section=1)
                p.symbol('game',0x4000,8,kind=1,section=pb)
                o.relocation(1,[(1,o.symbol('game',kind=0,section=0),1)])
                r,code=self.judge(p,o)
                row=next(x['function'] for x in r['checks'] if x['name']=='read')
                self.assertEqual((code,row['state']),(0 if state=='exact' else 1,state),r)
                self.assertEqual([n['name'] for n in row.get('by_name',[])],['game'] if state=='exact' else [])

    def test_a_data_row_lists_the_references_which_it_establishes_by_name(self):
        p,o=Writer(2),Writer(1)
        for w in (p,o): w.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
        p.section('.text',b'\xa1'+u32(0x5000)+b'\xc3',flags=6,address=0x1000)
        o.section('.text',b'\xa1'+u32(0)+b'\xc3',flags=6)
        pd=p.section('.data',u32(0x4000),flags=3,address=0x5000,align=4)
        od=o.section('.data',u32(0),flags=3,align=4)
        pb=p.section('.bss',kind=8,size=8,flags=3,address=0x4000,align=4)
        p.symbol('table',0x5000,4,binding=0,kind=1,section=pd); o.symbol('table',0,4,binding=0,kind=1,section=od)
        p.symbol('b.cpp',kind=4,binding=0,section=0xfff1)
        p.symbol('f',0x1000,6,section=1); o.symbol('f',0,6,section=1)
        p.symbol('game',0x4000,8,kind=1,section=pb)
        game=o.symbol('game',kind=0,section=0)
        o.relocation(1,[(1,o.symbols.index(next(x for x in o.symbols if x[0]=='table')),1)])
        o.relocation(od,[(0,game,1)])
        r,code=self.judge(p,o)
        row=next(x for x in r['checks'] if x['name']=='table')
        self.assertEqual((code,row['state'],[n['name'] for n in row['by_name']]),(0,'exact',['game']),r)
        self.assertEqual(row['by_name'][0]['place'],0x5000)
        self.assertNotIn('by_name',next(x for x in r['checks'] if x['name']=='f')['function'])

    def test_an_object_of_the_own_file_which_the_candidate_leaves_out_is_missing_in_the_unit(self):
        # The name establishes the reference only; the layout gives game to a.cpp, between its two statics.
        p,o=Writer(2),Writer(1)
        for w in (p,o): w.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
        p.section('.text',b'\xa1'+u32(0x4008)+b'\xc3'+b'\xa1'+u32(0x4000)+b'\xc3',flags=6,address=0x1000)
        o.section('.text',b'\xa1'+u32(0)+b'\xc3'+b'\xa1'+u32(0)+b'\xc3',flags=6)
        pb=p.section('.bss',kind=8,size=0x40,flags=3,address=0x4000,align=4)
        ob=o.section('.bss',kind=8,size=8,flags=3,align=4)
        p.symbol('lo',0x4000,8,binding=0,kind=1,section=pb)
        p.symbol('hi',0x4010,8,binding=0,kind=1,section=pb)
        p.symbol('b.cpp',kind=4,binding=0,section=0xfff1)
        p.symbol('other',0x4020,8,binding=0,kind=1,section=pb)
        p.symbol('f',0x1000,6,section=1); p.symbol('g',0x1006,6,section=1)
        p.symbol('game',0x4008,8,binding=1,kind=1,section=pb)
        lo=o.symbol('lo',0,8,binding=0,kind=1,section=ob)
        o.symbol('f',0,6,section=1); o.symbol('g',6,6,section=1)
        game=o.symbol('game',binding=1,kind=0,section=0)
        o.relocation(1,[(1,game,1),(7,lo,1)])
        r,code=self.judge(p,o)
        row=next(x['function'] for x in r['checks'] if x['name']=='f')
        self.assertEqual((row['state'],[n['name'] for n in row['by_name']]),('exact',['game']))
        self.assertIn(('bss','game','missing'),[(x['check'],x['name'],x['state']) for x in r['checks']])
        self.assertEqual((code,r['state']),(1,'incomplete'))

    def test_named_constant_content_is_read_even_when_function_target_matches(self):
        p,o,od=data_pair(named=True)
        o.sections[od]['data']=u32(9)+u32(7)
        r,code=self.judge(p,o)
        self.assertEqual(code,1)
        self.assertTrue(any(x['check']=='data' and x['state']=='different' for x in r['checks']))

    def test_type_tables_slots_and_foreign_kept_copy(self):
        for foreign in (False,True):
            p,o=Writer(2),Writer(1)
            for w in (p,o): w.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
            pt=p.section('.text',b'\xc3\xc3',flags=6,address=0x1000)
            ot=o.section('.text',b'\xc3\xc3',flags=6)
            p.symbol('f',0x1000,1,binding=0,section=pt);p.symbol('g',0x1001,1,binding=0,section=pt)
            f=o.symbol('f',0,1,binding=0,section=ot);g=o.symbol('g',1,1,binding=0,section=ot)
            pd=p.section('.rodata',b'aaaa'+u32(0x1000)+u32(0x1001)+b'bbbb',address=0x4000,align=4)
            od=o.section('.rodata',u32(0)+u32(0) if foreign else b'aaaa'+u32(0)+u32(0)+b'bbbb',align=4)
            if foreign: p.symbol('b.cpp',kind=4,binding=0,section=0xfff1)
            p.symbol('type_begin',0x4000,4,binding=0,kind=1,section=pd)
            p.symbol('type_end',0x400c,4,binding=0,kind=1,section=pd)
            if not foreign:
                o.symbol('type_begin',0,4,binding=0,kind=1,section=od)
                o.symbol('type_end',12,4,binding=0,kind=1,section=od)
            p.symbol('_ZTV4Type',0x4004,8,binding=2,kind=1,section=pd)
            o.symbol('_ZTV4Type',0 if foreign else 4,8,binding=2,kind=1,section=od)
            pos=0 if foreign else 4
            o.relocation(od,[(pos,f,1),(pos+4,g,1)])
            result,code=self.judge(p,o)
            self.assertEqual(code,0,result)
            relsec=next(s for s in o.sections if s['kind']==9)
            relsec['data']=u32(pos)+u32(g*256+1)+u32(pos+4)+u32(f*256+1)
            result,code=self.judge(p,o)
            rows=result['header_copies'] if foreign else result['checks']
            self.assertTrue(any(x['check']=='types' and x['state']=='different' for x in rows),result)
            self.assertEqual(code,0 if foreign else 1,result)

    def test_startup_names_resolved_by_position_and_entry_multiplicity(self):
        p,o=Writer(2),Writer(1)
        for w,name,base in ((p,'_GLOBAL__I_old',0x1000),(o,'_GLOBAL__I_new',0)):
            w.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
            text=w.section('.text',b'\xc3',flags=6,address=base)
            target=w.symbol(name,base,1,binding=0,section=text)
            array=w.section('.init_array',u32(0x1000 if base else 0),flags=3,address=0x4000 if base else 0,align=4)
            if not base: o.relocation(array,[(0,target,1)])
        result,code=self.judge(p,o);self.assertEqual(code,0,result)
        o.sections[array]['data']+=u32(0);o.sections[array]['size']+=4
        rel=next(s for s in o.sections if s['kind']==9);rel['data']+=u32(4)+u32(target*256+1);rel['size']+=8
        result,code=self.judge(p,o);self.assertEqual(code,1)

    def test_unsupported_data_relocations_cannot_be_exact(self):
        p,o,od=data_pair(named=True)
        sym=o.symbol('external',section=0)
        o.relocation(od,[(0,sym,10)])
        result,code=self.judge(p,o)
        self.assertEqual(code,1)
        self.assertTrue(any(x['check']=='data' and x['state']=='unverified' for x in result['checks']))

    def test_missing_and_foreign_global_data_follow_record_bounds(self):
        p,o,od=data_pair(named=True)
        pd=2
        # Extend both data sections with record-private anchors around a global.
        for w,base in ((p,0x4000),(o,0)):
            w.sections[pd]['data']=u32(1)*16;w.sections[pd]['size']=64
            w.symbol('left',base+16,4,binding=0,kind=1,section=pd)
            w.symbol('right',base+48,4,binding=0,kind=1,section=pd)
        p.symbol('lost_global',0x4020,4,kind=1,section=pd)
        result,code=self.judge(p,o)
        self.assertEqual(code,1)
        self.assertTrue(any(r['name']=='lost_global' and r['state']=='missing' for r in result['checks']))

    def test_data_boundary_uses_weak_transition_independently_of_code(self):
        from match.layout import derive_objects
        p=Writer(2)
        data=p.section('.data',b'\0'*32,flags=3,address=0x4000)
        p.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
        p.symbol('a_private',0x4000,4,binding=0,kind=1,section=data)
        p.symbol('b.cpp',kind=4,binding=0,section=0xfff1)
        p.symbol('b_private',0x4018,4,binding=0,kind=1,section=data)
        p.symbol('_ZTV1A',0x4008,8,binding=2,kind=1,section=data)
        p.symbol('b_global',0x4014,4,kind=1,section=data)
        rows={r['name']:r for r in derive_objects(ELF(p.build()))}
        self.assertEqual((rows['_ZTV1A']['emitted_in'],rows['_ZTV1A']['unit_basis']),('a.cpp','bounded'))
        self.assertEqual((rows['b_global']['unit'],rows['b_global']['unit_basis']),('b.cpp','bounded'))

    def test_readonly_permissions_and_address_alignment_are_checked(self):
        p,o,od=data_pair(named=True)
        p.sections[od]['flags']=3
        result,code=self.judge(p,o);self.assertEqual(code,1)
        self.assertTrue(any(r.get('reason')=='data section permissions differ' for r in result['checks']))
        p,o,od=data_pair(named=True)
        o.sections[od]['align']=16
        # Object address has only 4-byte alignment although its section asks 16.
        p.sections[od]['address']=0x4004
        p.symbols=[(name,0x4004 if name=='object' else value,size,binding,kind,section) for name,value,size,binding,kind,section in p.symbols]
        result,code=self.judge(p,o);self.assertEqual(code,1)
        self.assertTrue(any('alignment' in r.get('reason','') for r in result['checks']))

    def test_function_section_order_is_not_reset_at_each_comdat(self):
        p,o=Writer(2),Writer(1)
        for w in (p,o):w.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
        text=p.section('.text',b'\xc3\x90\x90\x90\xc3',flags=6,address=0x1000)
        p.symbol('first',0x1000,1,binding=0,section=text);p.symbol('last',0x1004,1,binding=0,section=text)
        a=o.section('.text.last',b'\xc3',flags=6);b=o.section('.text.first',b'\xc3',flags=6)
        o.symbol('last',0,1,binding=0,section=a);o.symbol('first',0,1,binding=0,section=b)
        result,code=self.judge(p,o);self.assertEqual(code,1)
        self.assertTrue(any(r['check']=='order' and r['state']=='different' and r['first']=='first' for r in result['checks']))

    def test_report_redacts_embedded_paths_and_escapes_control_characters(self):
        from match.unit import public
        self.assertEqual(public('prefix_/host/private/file.cpp'),'prefix_<path>')
        self.assertEqual(public('prefix_C:\\private\\file.cpp'),'prefix_<path>')
        self.assertEqual(public('name\nline'),'name\\x0aline')

    def test_startup_array_can_relocate_against_text_section(self):
        p,o=Writer(2),Writer(1)
        for w,base in ((p,0x1000),(o,0)):
            w.symbol('a.cpp',kind=4,binding=0,section=0xfff1)
            text=w.section('.text',b'\x90\x90\x90\x90\xc3',flags=6,address=base)
            w.symbol('_Z7__tcf_0Pv' if base else '_Z7__tcf_7Pv',base+4,1,binding=0,section=text)
        section=o.symbol('',kind=3,binding=0,section=1)
        p.section('.dtors',u32(0x1004),flags=3,address=0x4000,align=4)
        array=o.section('.dtors',u32(4),flags=3,align=4);o.relocation(array,[(0,section,1)])
        result,code=self.judge(p,o);self.assertEqual(code,0,result)
        self.assertTrue(any(r['check']=='startup' and r['name'].startswith('_Z7__tcf') for r in result['checks']))

    def test_type_names_are_read_as_bytes(self):
        for name in ('_ZTS4Type','_ZTI4Type','_ZTT4Type','_ZTC4Type0_4Base'):
            p,o,od=data_pair(named=True)
            p.symbols=[(name if n=='object' else n,*rest) for n,*rest in p.symbols]
            o.symbols=[(name if n=='object' else n,*rest) for n,*rest in o.symbols]
            o.sections[od]['data']=u32(9)*2
            result,code=self.judge(p,o);self.assertEqual(code,1)
            self.assertTrue(any(r['check']=='types' and r['state']=='different' for r in result['checks']))

    def test_anonymous_readonly_cannot_match_writable_storage(self):
        p,o,od=data_pair()
        p.sections[od]['flags']=3
        result,code=self.judge(p,o);self.assertEqual(code,1)
        self.assertTrue(any(r['state']=='different' and r.get('reason')=='data section permissions differ' for r in result['checks']))

    def test_whole_writable_contribution_resolves_its_own_interior_fields(self):
        p,o,od=data_pair(writable=True)
        sec=o.symbol('',kind=3,binding=0,section=od)
        p.sections[od]['data']=u32(0x4004)+u32(7)
        o.sections[od]['data']=u32(4)+u32(7)
        o.relocation(od,[(0,sec,1)])
        result,code=self.judge(p,o);self.assertEqual(code,0,result)
        p.sections[od]['data']=u32(0x4000)+u32(7)
        result,code=self.judge(p,o);self.assertEqual(code,1)

    def test_named_table_reference_to_bss_is_checked_after_bss_identity(self):
        p,o,od=data_pair(bss=True,named=True)
        po=p.section('.data',u32(0x4000),flags=3,address=0x5000,align=4)
        oo=o.section('.data',u32(0),flags=3,align=4)
        p.symbol('table',0x5000,4,binding=0,kind=1,section=po)
        table=o.symbol('table',0,4,binding=0,kind=1,section=oo)
        # Put the table first in the input symbol order to exercise two passes.
        o.symbols.insert(2,o.symbols.pop())
        section=o.symbol('',kind=3,binding=0,section=od)
        o.relocation(oo,[(0,section,1)])
        # Relocation indices in .text changed when the table was inserted.
        textrel=next(s for s in o.sections if s['kind']==9 and s['info']==1)
        target=next(i for i,s in enumerate(o.symbols) if s[0]=='object')
        textrel['data']=u32(1)+u32(target*256+1)
        result,code=self.judge(p,o);self.assertEqual(code,0,result)

    def test_extra_and_ambiguous_objects_have_distinct_verdicts(self):
        p,o,od=data_pair(named=True)
        o.symbol('added',4,4,kind=1,section=od)
        result,code=self.judge(p,o);self.assertEqual(code,1)
        self.assertTrue(any(r['name']=='added' and r['state']=='extra' for r in result['checks']))
        p,o,od=data_pair(named=True)
        p.symbol('object',0x4004,4,binding=0,kind=1,section=od)
        result,code=self.judge(p,o);self.assertEqual(code,1)
        self.assertTrue(any(r['name']=='object' and r['state']=='unverified' for r in result['checks']))
