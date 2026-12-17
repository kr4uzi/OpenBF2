"""Admission checks for partial method groups under an actual class declaration."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.ownership import Ownership
from recon import auto_fragments as fragments, auto_symbols, comparison
from recon.config import ReconError


class Methods(unittest.TestCase):
    def setUp(self):
        self.unit = '33:10'
        self.path = 'src/World/Foo.cpp'
        self.selected = {'33:1':'dice::Foo::f() const','33:2':'dice::Foo::g()','33:3':'dice::Foo::h()'}
        self.raw = b'''#include "Foo.h"
namespace dice {
#if LOCAL
int Foo::h() {return 10;}
#endif
int Foo::f() const { /* } */ return this->n; }
void Foo::g() { set(nullptr); }
}
'''
        text, slots, excluded, spans = fragments.extract('World/Foo.cpp',self.raw,self.selected)
        self.values = {self.path:text.encode()}
        self.plan = dict(units={self.unit:self.path},files={self.path:'initial'},fragments=spans,
                         description=dict(version=1,defaults={},option_sets={},units={
                             self.unit:dict(kind='source',source=self.path,name='Foo.cpp',bodies=slots)}),
                         remainder=[dict(symbol=s) for s in slots], excluded=excluded)

    def test_members_keep_original_scope_and_have_distinct_markers(self):
        text = self.values[self.path].decode()
        self.assertTrue(text.startswith('#include "Foo.h"'))
        self.assertEqual(set(self.plan['fragments']),{'33:1','33:2'})
        self.assertIn('namespace dice {',text)
        self.assertIn('slot_33_1',text)
        self.assertIn('set(0)',text)
        self.assertNotIn('Foo::h',text)

    def test_conditional_context_unsupported_and_duplicate_methods_are_not_spliced(self):
        for data in (b'#if BAD\nnamespace dice {\n#endif\nvoid Foo::g() {}\n}',
                     b'namespace dice {void Foo::g() {\n#if X\n f();\n#endif\n}}',
                     b'namespace dice {void Foo::g() { __asm__(""); }}',
                     b'namespace dice {void Foo::g() {} void Foo::g() {}}',
                     b'namespace dice {void Foo::g() {\n#inclu\\\nde "b.h"\n}}'):
            with self.subTest(data=data), self.assertRaises(ValueError):
                fragments.extract('Foo.cpp',data,self.selected)

    def test_method_diagnostics_are_scoped_to_actual_source_and_line(self):
        line = self.plan['fragments']['33:2'][0]+1
        diag = f'queue build failed 33:10 compiler exit 1\n/checkout/{self.path}:{line}: error: unknown'
        self.assertEqual(fragments.failed_methods(self.plan,diag),{'33:2'})
        for text in (diag.replace('Foo.cpp','Foo.h'),diag.replace('33:10','33:12'),
                     diag.replace('error:','warning:'),diag.replace('compiler','dependency scan')):
            self.assertFalse(fragments.failed_methods(self.plan,text))

    def test_runs_must_touch_the_required_edge_and_have_no_holes(self):
        gap = dict(id=dict(kind=2),units=[[33,10],[33,11]],before=[33,10],after=[33,11],
                   entries=[dict(table=33,index=i) for i in range(1,6)])
        o=SimpleNamespace(gaps=[gap],certain={(33,6):(33,10)},valid=Ownership.valid,side=Ownership.side)
        subset={'33:1','33:2','33:4','33:5','33:6'}
        self.assertEqual(fragments.owned_run(o,'33:10',subset),{'33:1','33:2','33:6'})
        self.assertEqual(fragments.owned_run(o,'33:11',subset),{'33:4','33:5'})
        self.assertEqual(fragments.owned_run(o,'33:11',{'33:4'}),set())

    def test_retry_selects_only_complete_pinned_blocks_and_rechecks_receipt(self):
        root=Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        line=self.plan['fragments']['33:2'][0]+1
        fail=comparison.CompileError(f'queue build failed 33:10 compiler exit 1\n/checkout/{self.path}:{line}: error: not found')
        cfg=SimpleNamespace(root=root)
        original, values=dict(self.plan),dict(self.values)
        with patch.object(fragments,'Ownership',return_value=SimpleNamespace(certain={(33,1):(33,10)},gaps=[])), \
             patch.object(fragments.auto_plan,'measure',side_effect=[fail,{}]) as measure:
            fragments.select(cfg,self.plan,self.values,None,root)
        self.assertEqual(measure.call_count,2)
        self.assertEqual(set(self.plan['fragments']),{'33:1'})
        self.assertIn(b'Foo::f',self.values[self.path])
        self.assertNotIn(b'Foo::g',self.values[self.path])
        self.assertEqual(fragments.restore(root,original,values),(self.plan,self.values))
        with self.assertRaises(ReconError):
            fragments.restore(root,dict(original,parent='other'),values)
        with self.assertRaises(ReconError):
            fragments.reduce_methods(original,values,{'33:8'})

    def test_no_reselection_of_frozen_plans(self):
        root=Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (root/'plan.json').touch()
        with patch.object(fragments.auto_plan,'measure') as measure:
            fragments.select(None,self.plan,self.values,None,root)
        measure.assert_not_called()


class Inventory(unittest.TestCase):
    def test_distinguishes_queue_weak_ambiguous_and_unsized(self):
        layout=[dict(symbol_table=33,symbol_index=n,address=n+50,size=4 if n!=4 else 0,
                     unit_table=33, unit_index=10 if n==1 else '',unit_candidates='?' if n==3 else '',
                     binding='weak' if n==2 else 'global', emitted_index=10 if n==2 else '')
                for n in range(1,5)]
        catalog={'skipped':{}}
        jobs={'33:10':{'functions':[{'symbol':'33:1'}]}}
        rows,counts=auto_symbols.classify(layout,catalog,jobs,{'33:10':{'33:2':{}}})
        self.assertEqual(sum(counts.values()),4)
        self.assertEqual(counts,dict(scheduled=1,weak_with_reference=1,ambiguous_owner=1,zero_size=1))
        self.assertEqual(rows['33:2']['emitted'],'33:10')
        with self.assertRaises(ReconError):
            auto_symbols.classify(layout,catalog,{'33:99':jobs['33:10']},{})
