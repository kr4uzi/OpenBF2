from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF, Unusable
from recon import unitcheck as u
from match_fixtures import Writer


class UnitcheckTests(unittest.TestCase):
    def test_map_discards_unallocated_copies_and_accepts_wrapped_sections(self):
        data='''Discarded input sections
 .gnu.linkonce.t.h 0x1000 0x1 wrong.o
Linker script and memory map
 .text 0x1000 0x10 alpha.o
 .gnu.linkonce.t.h
                0x1010 0x4 beta.o
 .bss 0x2000 0x8 gamma.o
'''
        rows=u.contributions(data)
        self.assertEqual([r['object'] for r in rows],['alpha.o','beta.o','gamma.o'])
        self.assertEqual(rows[1]['section'],'.gnu.linkonce.t.h')
        with self.assertRaisesRegex(Unusable,'allocated contribution'):u.contributions('empty')

    def fixture(self):
        p=Writer(2);text=p.section('.text',b'\xc3'*10,flags=6,address=0x1000)
        p.symbol('alpha.cpp',kind=4,binding=0,section=0xfff1)
        p.symbol('first',0x1000,1,binding=0,section=text)
        p.symbol('last',0x1004,1,binding=0,section=text)
        p.symbol('beta.cpp',kind=4,binding=0,section=0xfff1)
        p.symbol('next',0x1008,1,binding=0,section=text)
        p.symbol('global',0x1001,1,section=text)
        p.symbol('header',0x1002,1,binding=2,section=text)
        p.symbol('ambiguous',0x1009,1,section=text)
        a=Writer(1);at=a.section('.text',b'\xc3'*5,flags=6)
        for name,pos,b in [('first',0,0),('last',4,0),('global',1,1),('header',2,2)]:a.symbol(name,pos,1,binding=b,section=at)
        b=Writer(1);bt=b.section('.text',b'\xc3'*2,flags=6)
        b.symbol('next',0,1,binding=0,section=bt);b.symbol('ambiguous',1,1,section=bt)
        return ELF(p.build()), {'alpha.o':ELF(a.build()),'beta.o':ELF(b.build())}, 'Linker script and memory map\n .text 0x1000 0x5 alpha.o\n .text 0x1008 0x2 beta.o\n'

    def test_truth_counts_functions_and_weak_separately_and_lists_undecided(self):
        p,objects,map_text=self.fixture()
        result=u.truth(p,objects,map_text)
        self.assertTrue(result['passed'],result)
        self.assertEqual(result['counts']['functions']['record']['right'],3)
        self.assertEqual(result['counts']['functions']['anchored']['right'],1)
        self.assertEqual(result['counts']['weak']['anchored']['right'],1)
        self.assertEqual(result['counts']['functions']['ambiguous']['undecided'],1)
        self.assertEqual(result['findings'][0]['truth'],['beta.cpp'])

    def test_wrong_assignment_or_missing_map_evidence_fails_truth(self):
        p,objects,text=self.fixture(); real=u.derive
        def wrong(program):
            rows,units,summary=real(program)
            row=next(r for r in rows if r['name']=='global')
            row.update(unit_index=next(s.index for s in p.symtab if s.name=='beta.cpp'),unit='beta.cpp')
            return rows,units,summary
        with patch.object(u,'derive',side_effect=wrong):
            result=u.truth(p,objects,text)
        self.assertFalse(result['passed']);self.assertEqual(result['counts']['functions']['anchored']['wrong'],1)
        self.assertFalse(u.truth(p,objects,'Linker script and memory map\n')['passed'])

    def test_builder_uses_four_files_two_headers_two_orders_and_one_file_variants(self):
        source=Path(__file__).resolve().parent/'fixtures/unit'
        with tempfile.TemporaryDirectory() as folder:
            work=Path(folder);commands=[];checks=[];seen=[]
            def execute(argv,**kw):
                if '-c' in argv:
                    file=argv[argv.index('-c')+1]
                    seen.append((argv[argv.index('-o')+1],file,(work/file).read_bytes()))
                return SimpleNamespace(returncode=0)
            hashes=u.build(execute,work,source,'compiler',commands,checks)
            self.assertEqual(len(hashes),6)
            self.assertEqual(len([c for c in commands if '-nostdlib' in c]),2)
            for variant,(changed,old,new,_) in u.VARIANTS.items():
                self.assertEqual((source/changed).read_text().count(old),1)
                self.assertEqual((work/changed).read_bytes(),(source/changed).read_bytes())
                affected=[x for x in seen if x[0].startswith(variant+'-')]
                self.assertEqual(len(affected),4 if changed.endswith('.h') else 1)
            self.assertTrue(all(ok for _,ok in checks))

    def test_assessment_requires_complete_base_and_named_difference(self):
        base={f:dict(state='complete',checks=[],header_copies=[]) for f in u.FILES}
        results={f:dict(r) for f,r in base.items()}
        results['alpha.cpp']=dict(state='incomplete',checks=[dict(check='order',state='different')],header_copies=[])
        self.assertTrue(all(ok for _,ok in u.assess_units(base,{'function_order':results})))
        results['beta.cpp']=dict(state='incomplete',checks=[],header_copies=[])
        self.assertFalse(all(ok for _,ok in u.assess_units(base,{'function_order':results})))
        self.assertFalse(all(ok for _,ok in u.assess_units(base,{'function_order':base})))

    def test_boundary_omission_is_detected_without_failing_other_units(self):
        base={f:dict(state='complete',checks=[],header_copies=[]) for f in u.FILES}
        variants={'missing_global_data':base}
        checks=u.assess_units(base,variants,{'missing_global_data':dict(state='open')})
        self.assertTrue(all(ok for _,ok in checks), checks)
        checks=u.assess_units(base,variants,{'missing_global_data':dict(state='closed')})
        self.assertFalse(all(ok for _,ok in checks))

    def test_bss_tail_omission_requires_named_difference_or_open_joint_check(self):
        base={f:dict(state='complete',checks=[],header_copies=[]) for f in u.FILES}
        for joint, rows, expected in (
                ('open', [], True),
                ('closed', [dict(check='bss',state='missing')], True),
                ('closed', [dict(check='bss',state='unverified')], False),
                ('closed', [], False)):
            results=dict(base)
            results['alpha.cpp']=dict(state='incomplete' if rows else 'complete', checks=rows, header_copies=[])
            checks=u.assess_units(base,{'missing_bss_tail':results},
                                  {'missing_bss_tail':dict(state=joint)})
            self.assertEqual(all(ok for _,ok in checks),expected,checks)

    def test_unique_header_omission_requires_both_named_weak_symbols_open(self):
        base={f:dict(state='complete',checks=[],header_copies=[]) for f in u.FILES}
        rows=[dict(symbol=dict(name=n),state='open',definitions=[])
              for n in ('_Z9unit_onlyIiEiT_', '_ZTV15UnitOnlyVirtualIiE')]
        for group, expected in ((rows,True),(rows[:1],False),([],False)):
            checks=u.assess_units(base,{'missing_header':base},
                                  {'missing_header':dict(state='open',weak_symbols=group)})
            self.assertEqual(all(ok for _,ok in checks),expected,checks)

    def test_spacing_variant_requires_spacing_difference(self):
        base={f:dict(state='complete',checks=[],header_copies=[]) for f in u.FILES}
        for reason, expected in (('object spacing differs within section contribution',True),
                                 ('plain bytes differ',False)):
            results=dict(base)
            results['beta.cpp']=dict(state='incomplete',checks=[dict(check='data',state='different',reason=reason)],header_copies=[])
            checks=u.assess_units(base,{'data_spacing':results})
            self.assertEqual(all(ok for _,ok in checks),expected,checks)

    def test_inspect_checks_boundaries_and_variants_in_both_orders_and_is_compact(self):
        # Hand-made inputs supply the file records. Mock comparison results to
        # isolate the driver's gates, both-order coverage and report formatting.
        p=Writer(2)
        for file in u.FILES:p.symbol(file,kind=4,binding=0,section=0xfff1)
        reads=[]; calls=[]
        def read(name):
            reads.append(name)
            return b'' if name.endswith('.map') else p.build()
        def compare(program,obj,**kw):
            calls.append(kw['file_record'])
            return dict(state='complete',counts=dict(exact=100,boundary=0),
                        checks=[dict(check='functions',name='exact_body',state='exact')],header_copies=[]),0
        truth=dict(passed=True,findings=[],counts={kind:{basis:dict(right=1,wrong=0,undecided=0)
                   for basis in ('record','anchored','bounded','ambiguous')} for kind in ('functions','weak')})
        def joint(program, reports, *, all_units, objects):
            self.assertEqual(len(reports), len(objects))
            if len(reports) < len(u.FILES):
                return dict(state='open', objects_checked=True, coverage=[dict(
                    state='open', reason='allocated symbol has no tested definition')]), 1
            return dict(state='closed'), 0
        with patch.object(u,'compare_unit',side_effect=compare), patch.object(u,'truth',return_value=truth), \
                patch.object(u,'check_boundaries',side_effect=joint) as boundary:
            checks,text=u.inspect(read)
        self.assertEqual(len(calls),len(u.ORDERS)*len(u.FILES)*(1+len(u.VARIANTS)))
        self.assertEqual(boundary.call_count,len(u.ORDERS)*(1+len(u.VARIANTS)+len(u.FILES)))
        self.assertTrue(all(c.kwargs['all_units'] for c in boundary.call_args_list))
        self.assertTrue(all('objects' in c.kwargs for c in boundary.call_args_list))
        self.assertEqual(sum('omitted report' in label and ok for label,ok in checks), 8)
        self.assertIn('Omitted report omega.cpp: open; allocated-symbol coverage:', text)
        self.assertEqual(sum('named check' in label for label,_ in checks),2*len(u.VARIANTS))
        self.assertNotIn('exact_body',text)
        self.assertEqual(text.count('| Kind | Basis |'),2)
        self.assertLess(len(text.splitlines()),210)
        self.assertEqual(sum('boundaries' in label for label,_ in checks),2)
