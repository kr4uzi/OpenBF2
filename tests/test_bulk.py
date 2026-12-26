"""Bulk corpus: conversion rules, edits, totals, line numbers, packets and the acceptance gate."""
from collections import defaultdict
import contextlib
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF, Unusable
from match.function import Judge
from match.unit import compare_unit
from recon import __main__ as cli
from recon import (build, bulk, bulk_build, bulk_console, bulk_convert, bulk_counters, bulk_lines, bulk_listing,
                   bulk_parts, bulk_plan, bulk_rows, bulk_rules, bulk_work)
from recon import bulk_yield
from recon.config import ReconError
from recon.util import atomic_json, digest, file_hash
from test_match_unit_data import data_pair


# The size classes and batches of the committed tiers.
TIERS = dict(small=dict(models=['a'], max_code_bytes=128, attempts=3, batch=8),
             medium=dict(models=['a'], max_code_bytes=512, attempts=3, batch=3),
             large=dict(models=['a'], attempts=3, batch=1))


def measured():
    """A measured yield in which first tries of small functions at 60-80 % with entry a are exact one time in two."""
    tries = [dict(size=100, percentage=70, recorded=True, state='first', step='text', route='a', tier='small',
                  judged=True, exact=n % 2 == 0) for n in range(200)]
    return bulk_yield.Model(tries)


def rules(history=None, tiers=None, **fields):
    """A planner without the original program: its rules on the given fields. Its rows stay in memory.

    It has no sources, so every request would show the source of each function.
    """
    planner = bulk_work.Planner.__new__(bulk_work.Planner)
    config = SimpleNamespace(data=dict(tiers=tiers or TIERS))
    planner.__dict__.update(history=history or {}, path=None, floor=bulk_work.FLOOR, _absent={}, _sources={},
                            unshown={}, showable=lambda key, name: True,
                            corpus=SimpleNamespace(config=config, printed={}, text={}.get), weights={},
                            names=bulk_plan.Names(SimpleNamespace(symtab=[], plt={}, copy_objects={})), locals=set())
    planner.__dict__.update(fields)
    return planner


class Conversion(unittest.TestCase):
    def test_line_count_and_literals_survive(self):
        text = ('// nullptr\nstatic_assert(sizeof(int) == 4,\n "nullptr");\n'
                'void* f() override;\nconst char* s = "nullptr // x";\nvoid* p = nullptr;\n')
        result = bulk_convert.convert(text)
        self.assertEqual(result.count('\n'), text.count('\n'))
        self.assertIn('"nullptr // x"', result)
        self.assertNotIn('nullptr;', result)
        self.assertNotIn('static_assert', result)
        self.assertNotIn('override', result)

    def test_library_sources_pass_through_unchanged(self):
        text = 'enum A : int { B };\nvoid *p = nullptr;\n'
        files = {'External/lib/a.c': text, 'External/lib/a.h': text}
        result = bulk_convert.tree(files)
        self.assertEqual({k: result[k] for k in files}, files)


    def test_only_identifiers_with_a_global_object_become_external(self):
        text = 'const unsigned int IID_A   = 50310;  // id\nconst unsigned int LIMIT = 4;\nconst unsigned int IID_B = IID_A + 1;\n'
        self.assertEqual(bulk_convert.declare(text, {'IID_A', 'IID_B'}),
                         'extern const unsigned int IID_A;  // id\nconst unsigned int LIMIT = 4;\n'
                         'const unsigned int IID_B = IID_A + 1;\n')


class Counters(unittest.TestCase):
    SEPARATE = ['movl 0x8(%ebp), %edx', 'movl 0x4(%edx), %eax', 'incl %eax', 'movl %eax, 0x4(%edx)']
    TEXTS = {'A.h': 'class A : public I\n{\npublic:\n    virtual void addRef();\n    virtual int release();\nprivate:\n'
                    '    int m_refCount; // shared\n};\nclass B\n{\n    int m_refCount;\n};\n',
             'A.cpp': 'void A::addRef()\n{\n    ++m_refCount;\n}\nint A::release()\n{\n'
                      '    const int r = --m_refCount;\n    return r;\n}\nint B::release()\n{\n'
                      '    const int r = --m_refCount;\n    return r;\n}\n'}

    def test_only_the_separate_form_is_evidence(self):
        self.assertTrue(bulk_counters.separate(self.SEPARATE))
        self.assertFalse(bulk_counters.separate(['incl 0x4(%eax)']))
        self.assertFalse(bulk_counters.separate(self.SEPARATE[:3]+['movl %eax, 0x8(%edx)']))
        self.assertTrue(bulk_counters.joined(['incl 0x4(%eax)']))

    def test_one_class_changes_and_its_neighbour_does_not(self):
        found = bulk_counters.changes(self.TEXTS, 'A')
        header, stale = bulk.apply(self.TEXTS['A.h'], found['A.h'])
        self.assertEqual((stale, header.count('volatile int m_refCount; // shared'), header.count('volatile')), ([], 1, 1))
        source, stale = bulk.apply(self.TEXTS['A.cpp'], found['A.cpp'])
        self.assertEqual(stale, [])
        self.assertIn('int A::release()\n{\n    int r = m_refCount; --r; m_refCount = r;\n', source)
        self.assertEqual(source.count('const int r = --m_refCount;'), 1)

    def test_a_class_without_its_declaration_is_left_alone(self):
        self.assertEqual(bulk_counters.changes({'A.cpp': self.TEXTS['A.cpp']}, 'A'), {})


class Edits(unittest.TestCase):
    def test_a_replacement_must_match_exactly_once(self):
        change = dict(old='a', new='b')
        self.assertEqual(bulk.apply('xay', [change]), ('xby', []))
        self.assertEqual(bulk.apply('aa', [change]), ('aa', [change]))
        self.assertEqual(bulk.apply('x', [change]), ('x', [change]))
        self.assertEqual(bulk.apply(None, [dict(old='', new='n')]), ('n', []))

    def test_saved_edits_accumulate_and_unsafe_names_are_refused(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root)
        bulk.save_edits(config, {'A/b.cpp': [dict(old='1', new='2')]})
        bulk.save_edits(config, {'A/b.cpp': [dict(old='2', new='3')]})
        self.assertEqual([e['new'] for e in bulk.edits(config)['A/b.cpp']], ['2', '3'])
        atomic_json(root/bulk.RESULTS/'edits/A/c.cpp.json', dict(version=2, edits=[]))
        with self.assertRaises(ReconError):
            bulk.edits(config)

    def test_includes_behind_a_leading_comment_are_inputs(self):
        self.assertEqual(bulk._INCLUDE.findall('/* x */ #include "a.h"\n#include <b.h>\n// #include "c.h"\n'),
                         ['a.h', 'b.h'])

    def test_an_included_name_is_an_input_only_in_the_spelling_of_its_file(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        corpus = bulk.Corpus.__new__(bulk.Corpus)
        corpus.root, corpus._closures, corpus._lock = root, {}, contextlib.nullcontext()
        texts = {'src/Math/Mat4.cpp': '#include <math.h>\n#include "Vec3.h"\n#include "../math/Vec3.h"\n',
                 'src/Math/Math.h': '#include "Quat.h"\n', 'src/Math/Vec3.h': '', 'src/Math/Quat.h': '',
                 'src/Math/Math.cpp': '#include "Math.h"\n'}
        for name, text in texts.items():
            (root/name).parent.mkdir(parents=True, exist_ok=True)
            (root/name).write_text(text)
        # The system header is not the header beside the source, and a folder is spelled as it is.
        self.assertEqual(corpus.closure('src/Math/Mat4.cpp'), {'src/Math/Mat4.cpp', 'src/Math/Vec3.h'})
        self.assertEqual(corpus.closure('src/Math/Math.cpp'),
                         {'src/Math/Math.cpp', 'src/Math/Math.h', 'src/Math/Quat.h'})
        changed = root/'changed.h'
        changed.write_text('#include <math.h>\n#include "Math.h"\n')
        self.assertEqual(corpus.closure('src/Math/Mat4.cpp', {'src/Math/Vec3.h': changed}),
                         {'src/Math/Mat4.cpp', 'src/Math/Vec3.h', 'src/Math/Math.h', 'src/Math/Quat.h'})

    def test_an_absolute_name_is_no_file_of_the_tree(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        outside = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()/'secret.h'
        outside.write_text('int secret;\n')
        corpus = bulk.Corpus.__new__(bulk.Corpus)
        corpus.root, corpus._closures, corpus._lock = root, {}, contextlib.nullcontext()
        absolute = f'#include "{outside}"\n#include <{outside}>\n'
        texts = {'src/Math/Mat4.cpp': absolute+'#include <math.h>\n#include "Vec3.h"\n',
                 'src/Math/Vec4.cpp': absolute+'#include "Vec3.h"\n', 'src/Math/Math.h': '', 'src/Math/Vec3.h': ''}
        for name, text in texts.items():
            (root/name).parent.mkdir(parents=True, exist_ok=True)
            (root/name).write_text(text)
        # Neither a file of the machine nor a header in another spelling is an input.
        self.assertEqual(corpus.closure('src/Math/Mat4.cpp'), {'src/Math/Mat4.cpp', 'src/Math/Vec3.h'})
        # A file of the machine is none also where the test of the spelling would take it.
        with patch.object(corpus, '_holds', return_value=True):
            self.assertEqual(corpus.closure('src/Math/Vec4.cpp'), {'src/Math/Vec4.cpp', 'src/Math/Vec3.h'})


class Gate(unittest.TestCase):
    """Three proposals on separate units. Only measured results decide."""

    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        texts = dict(a='one', b='two')
        corpus = SimpleNamespace(config=SimpleNamespace(root=root), text=texts.get,
                                 closure=lambda name: {name})
        row = ['f', 1, 10, 'exact', 100]
        self.snapshot = SimpleNamespace(
            corpus=corpus, units={k: dict(name='src/'+k, origin='reference') for k in 'ab'},
            builds={k: dict(status='ok') for k in 'ab'}, scores=dict(a=[row], b=[['g', 2, 20, 'different', 50]]),
            exact={1: 10})
        self.enterContext(patch.object(bulk, 'log'))
        self.items = [dict(id=0, changes=dict(a=[dict(old='one', new='1')])),
                      dict(id=1, changes=dict(b=[dict(old='two', new='2')]))]

    def run_gate(self, outcome):
        def trial(snapshot, changes, area, units=None, keep=False):
            affected = {k: snapshot.units[k] for k in changes}
            return (affected, {k: dict(status=outcome[k][0]) for k in affected},
                    {k: outcome[k][1] for k in affected if outcome[k][0] == 'ok'})
        with patch.object(bulk, 'trial', side_effect=trial):
            return bulk.accept(self.snapshot, self.items)

    def test_a_lost_exact_function_rejects_only_the_guilty_edit(self):
        accepted, rejected = self.run_gate(dict(a=('ok', [['f', 1, 10, 'different', 99]]),
                                                b=('ok', [['g', 2, 20, 'exact', 100]])))
        self.assertEqual((accepted, list(rejected)), ([1], [0]))
        self.assertEqual(list(bulk.edits(self.snapshot.corpus.config)), ['b'])

    def test_a_side_effect_is_excused_only_in_a_file_which_gains_more(self):
        self.items = self.items[:1]
        near, far = ['f', 1, 10, 'different', 90], ['f', 1, 10, 'different', 60]
        for rows, expected in (([near, ['h', 3, 11, 'exact', 100]], [0]), ([near, ['h', 3, 9, 'exact', 100]], []),
                               ([far, ['h', 3, 11, 'exact', 100]], []), ([['h', 3, 11, 'exact', 100]], [])):
            with self.subTest(rows=rows), patch.object(bulk, 'save_edits'):
                self.assertEqual(self.run_gate(dict(a=('ok', rows)))[0], expected)

    def test_a_file_which_compiled_must_still_compile(self):
        accepted, rejected = self.run_gate(dict(a=('failed', []), b=('failed', [])))
        self.assertEqual(accepted, [])
        self.assertEqual(set(rejected), {0, 1})
        self.assertEqual(bulk.edits(self.snapshot.corpus.config), {})

    def test_an_exact_function_may_move_to_another_unit(self):
        accepted, rejected = self.run_gate(dict(a=('ok', []), b=('ok', [['f', 1, 10, 'exact', 100]])))
        self.assertEqual((accepted, rejected), ([0, 1], {}))

    def test_a_failing_group_is_divided_until_the_guilty_edit_is_alone(self):
        self.items = [dict(id=n, changes=dict(a=[dict(old='', new='')])) for n in range(5)]

        def merge(snapshot, items):
            return dict(a=[i['id'] for i in items]), items, []

        def trial(snapshot, changes, area, units=None, keep=False):
            broken = 3 in changes['a']
            return (dict(a=snapshot.units['a']), dict(a=dict(status='failed' if broken else 'ok')),
                    {} if broken else dict(a=[['f', 1, 10, 'exact', 100]]))
        with patch.object(bulk, 'trial', side_effect=trial), patch.object(bulk, '_merge', side_effect=merge), \
                patch.object(bulk, 'save_edits') as save:
            accepted, rejected = bulk.accept(self.snapshot, self.items)
        self.assertEqual((sorted(accepted), list(rejected)), ([0, 1, 2, 4], [3]))
        save.assert_called_once()

    def test_conflicting_edits_do_not_discard_the_first_one(self):
        self.items[1]['changes'] = dict(a=[dict(old='one', new='uno')])
        accepted, rejected = self.run_gate(dict(a=('ok', [['f', 1, 10, 'exact', 100]])))
        self.assertEqual((accepted, list(rejected)), ([0], [1]))


class Totals(unittest.TestCase):
    """The program imports functions and names one address twice."""

    def setUp(self):
        def symbol(name, value, size, section=12, kind=2):
            return SimpleNamespace(name=name, value=value, size=size, section=section, kind=kind)
        program = SimpleNamespace(symtab=[
            symbol('f', 0x100, 16), symbol('alias', 0x100, 16), symbol('g', 0x110, 5), symbol('start', 0x120, 0),
            symbol('called', 0x80, 9, section=0), symbol('unused', 0, 7, section=0), symbol('table', 0x200, 8, kind=1)])
        candidate = SimpleNamespace(symtab=[symbol('f', 0, 16, section=1), symbol('called', 16, 9, section=1)])
        self.enterContext(patch.object(bulk.ELF, 'read',
                                       side_effect=lambda path: candidate if str(path).endswith('.o') else program))

    def test_only_code_of_the_program_is_counted_and_an_address_once(self):
        self.assertEqual(bulk.totals(SimpleNamespace(original=lambda name: name)), (2, 21))

    def test_an_imported_name_is_never_scored(self):
        class Judge:
            """Finds an original function as the judge does, among the defined ones."""
            state = 'exact'

            def __init__(self, program, candidate, record):
                self.functions = {s.name: s for s in program.symtab if s.kind == 2 and s.section}

            def compare(self, name):
                s = self.functions.get(name)
                if s is None:
                    return dict(state='unusable', original_size=None, reason='function missing from .symtab')
                return dict(state=self.state, original=dict(address=s.value), original_size=s.size, percentage=100.0)

        def run_unit(program, candidate, record, _measurement):
            # A proof which also names the imported function adds no row for it.
            rows = [dict(function=dict(name=name, state='exact', original=dict(address=address)))
                    for name, address in (('f', 0x100), ('called', 0x80))]
            return None, dict(checks=rows, header_copies=[]), 0
        self.enterContext(patch.multiple(bulk_rows, _original=None, _names=None, _measurement=None))
        self.enterContext(patch('match.function.Judge', Judge))
        measurement = self.enterContext(patch('match.measurement.Measurement'))
        unit = self.enterContext(patch('match.unit.run_unit', side_effect=run_unit))
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        bulk_rows.load('program')
        # The function judge proves f alone, or it leaves f to the unit judge.
        for state, proofs in (('exact', 0), ('unverified', 1)):
            with self.subTest(state=state):
                Judge.state = state
                rows = bulk._score((str(folder/'unit.o'), 7, 'stamp'))
                self.assertEqual(rows, [['f', 0x100, 16, 'exact', 100.0]])
                self.assertEqual(json.loads((folder/'score.json').read_text()), dict(stamp='stamp', rows=rows))
                self.assertEqual(unit.call_count, proofs)
        self.assertIs(unit.call_args.kwargs['_measurement'], measurement.return_value)


class Units(unittest.TestCase):
    """A unit is compiled under the file name of its original record and keeps its corpus name."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.options = dict(kit='k', compiler='g++', options=['-O2'], includes=['src'])
        corpus = self.corpus = bulk.Corpus.__new__(bulk.Corpus)
        corpus.config = SimpleNamespace(root=self.root)
        corpus.profile = dict(sets=dict(cpp=self.options, c=self.options), units={
            '33:1': dict(source='Game/SupplyDepot.cpp', set='cpp'),
            '33:2': dict(source='Game/Tool/ToolConsole.cpp', set='cpp'), '33:3': dict(source='Lib/plain.c', set='c')})
        corpus.modules = {'33:2': ('Game/Tool/ModuleTool.cpp', 'text')}
        corpus.records = {'33:1': 'supplydepot.cpp', '33:2': 'ModuleTool.cpp'}
        corpus.suffixes = {'Game_Tool_ModuleTool.cpp': 'ChBt9c'}

    def test_a_module_lies_beside_the_reference_source_of_its_record(self):
        atomic_json(self.root/'build.json', dict(units={
            '33:1': dict(kind='source', source='src/Game/SupplyDepot.cpp', option_set='cpp'),
            '33:8': dict(kind='library', source=''),
            '33:9': dict(kind='source', source='src/Landed.cpp', option_set='production')}))
        with patch.object(bulk.build, 'description_path', return_value=self.root/'build.json'):
            units = self.corpus.units()
        tool = dict(record='33:2', path='src/Game/Tool/ModuleTool.cpp', set='cpp', seed='90054001')
        self.assertEqual(units, {
            'console:33:2': dict(tool, name='console/Game/Tool/ModuleTool.cpp', origin='console'),
            'reference:33:1': dict(record='33:1', name='src/Game/SupplyDepot.cpp', path='src/Game/supplydepot.cpp',
                                   set='cpp', origin='reference'),
            'reference:33:2': dict(tool, name='src/Game/Tool/ToolConsole.cpp', origin='reference'),
            'reference:33:3': dict(record='33:3', name='src/Lib/plain.c', path='src/Lib/plain.c', set='c',
                                   origin='reference'),
            'landed:33:9': dict(record='33:9', name='src/Landed.cpp', path='src/Landed.cpp', set='cpp',
                                origin='landed')})

    def compile(self, unit, sent):
        files = {unit['name']: self.root/'unit.cpp', 'src/Game/SupplyDepot.h': self.root/'unit.h'}
        for path in files.values():
            path.write_text('int a;\n')
        self.corpus.path = lambda name, overlay=None: files[name]
        self.corpus.inputs = lambda unit, overlay=None: files
        self.corpus.hash = lambda name, overlay=None: file_hash(files[name])

        def exchange(config, kit, request, sources, work):
            sent.append((request, sorted(sources)))
            (work/'unit.o').write_bytes(b'object')
            return dict(returncode=0, stdout='', stderr='')
        with (patch.object(bulk.remote, 'pins', return_value=dict(lock='p')),
              patch.object(bulk.remote, 'exchange', exchange)):
            return bulk.compile_unit(self.corpus, 'reference:33:1', unit, area=self.root/'objects')

    def test_the_compiler_receives_the_source_under_the_record_name(self):
        unit, sent = self.corpus._unit('33:1', 'Game/SupplyDepot.cpp', 'cpp', 'reference'), []
        row = self.compile(unit, sent)
        self.assertEqual((row['status'], row['folder']), ('ok', self.root/'objects/reference-33-1'))
        self.assertEqual(sent, [(dict(action='run', sources=True,
                                      command=build.command(self.options, 'src/Game/supplydepot.cpp')),
                                 ['sources/src/Game/SupplyDepot.h', 'sources/src/Game/supplydepot.cpp'])])
        self.assertEqual(self.compile(unit, sent)['stamp'], row['stamp'])
        self.assertEqual(len(sent), 1)
        self.compile(dict(unit, seed='90054001'), sent)
        self.assertEqual(sent[1][0]['command'], build.command(self.options, 'src/Game/supplydepot.cpp', '90054001'))

    def test_a_unit_which_keeps_its_name_keeps_the_stamp_of_its_object(self):
        row = self.compile(self.corpus._unit('33:3', 'Lib/plain.c', 'c', 'reference'), [])
        hashes = {name: file_hash(self.root/'unit.cpp') for name in ('src/Lib/plain.c', 'src/Game/SupplyDepot.h')}
        self.assertEqual(row['stamp'], digest([sorted(hashes.items()), self.options, 'src/Lib/plain.c', dict(lock='p')]))

    def test_a_tried_source_prints_the_path_of_its_record_in_the_first_line(self):
        corpus = SimpleNamespace(printed={'Game/SupplyDepot.cpp': 'Game/supplydepot.cpp'},
                                 text=lambda name: 'int a;\n')
        change = [dict(old='a', new='b')]
        files, failed = bulk.overlay(corpus, {'Game/SupplyDepot.cpp': change, 'Game/Other.cpp': change}, self.root)
        self.assertEqual((sorted(files), failed), (['src/Game/Other.cpp', 'src/Game/SupplyDepot.cpp'], []))
        self.assertEqual(files['src/Game/SupplyDepot.cpp'].read_text(), '#line 1 "Game/supplydepot.cpp"\nint b;\n')
        self.assertEqual(files['src/Game/Other.cpp'].read_text(), '#line 1 "Game/Other.cpp"\nint b;\n')


class Tree(unittest.TestCase):
    """The converted tree names each source in its first line and keeps generated modules apart."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        for name, text in {'ref/Code/BF2/Game/SupplyDepot.cpp': 'int a;\n', 'ref/Code/BF2/Game/SupplyDepot.h': 'int b;\n',
                           'ref/Code/BF2/Game/Tool/ModuleTool.cpp': 'int tool;\n',
                           'ref/Code/BF2/Game/Gun/GunConsole.cpp': 'int gun;\n', 'src/Platform/X87Compat.h': '',
                           # A module which an earlier tree held below src/.
                           'state/bulk/tree/src/Game/Gun/ModuleGun.cpp': 'int old;\n'}.items():
            (self.root/name).parent.mkdir(parents=True, exist_ok=True)
            (self.root/name).write_text(text)
        options = dict(kit='k', compiler='g++', options=[], includes=['src'])
        units = {'33:1': dict(source='Game/SupplyDepot.cpp', set='cpp'), '33:2': dict(source='Game/Tool/ModuleTool.cpp', set='cpp'),
                 '33:3': dict(source='Game/Gun/GunConsole.cpp', set='cpp')}
        self.records = {1: 'supplydepot.cpp', 2: 'ModuleTool.cpp', 3: 'GunConsole.cpp'}
        modules = {'33:2': ('Game/Tool/ModuleTool.cpp', 'int module;\n'), '33:3': ('Game/Gun/ModuleGun.cpp', 'int bound;\n')}
        pool = SimpleNamespace(map=lambda function, items, chunksize=1: list(map(function, items)))
        for target in (patch.object(bulk, 'profile', return_value=dict(sets=dict(cpp=options), units=units)),
                       patch.object(bulk, '_support', return_value={}),
                       patch.object(bulk, '_processes', side_effect=lambda original=None: contextlib.nullcontext(pool)),
                       patch.object(bulk.ELF, 'read', side_effect=lambda path: SimpleNamespace(symtab=[
                           SimpleNamespace(kind=4, table=33, index=n, name=name) for n, name in self.records.items()])),
                       patch.object(bulk_console, 'modules', return_value=modules)):
            self.enterContext(target)
        config = SimpleNamespace(root=self.root, data=dict(reference=dict(commit='c')), original=lambda name: self.root/'program')
        self.corpus = bulk.Corpus(config)

    def text(self, name):
        return (self.root/'state/bulk/tree'/name).read_text()

    def test_a_unit_names_the_file_of_its_record_and_a_header_keeps_its_own_name(self):
        self.assertTrue(self.corpus.refresh())
        self.assertEqual(self.text('src/Game/SupplyDepot.cpp'), '#line 1 "Game/supplydepot.cpp"\nint a;\n')
        self.assertEqual(self.text('src/Game/SupplyDepot.h'), '#line 1 "Game/SupplyDepot.h"\nint b;\n')
        self.assertEqual(self.corpus.text('Game/SupplyDepot.cpp'), 'int a;\n')

    def test_a_module_lies_in_its_own_folder_beside_a_source_of_the_same_name(self):
        self.corpus.refresh()
        self.assertEqual(self.text('src/Game/Tool/ModuleTool.cpp'), '#line 1 "Game/Tool/ModuleTool.cpp"\nint tool;\n')
        self.assertEqual(self.text('console/Game/Tool/ModuleTool.cpp'), '#line 1 "Game/Tool/ModuleTool.cpp"\nint module;\n')
        self.assertEqual(self.text('console/Game/Gun/ModuleGun.cpp'), '#line 1 "Game/Gun/ModuleGun.cpp"\nint bound;\n')
        self.assertFalse((self.root/'state/bulk/tree/src/Game/Gun/ModuleGun.cpp').exists())

    def test_another_record_name_renews_the_tree(self):
        self.assertTrue(self.corpus.refresh())
        self.assertFalse(self.corpus.refresh())
        self.records[1] = 'Supplydepot.cpp'
        self.assertTrue(self.corpus.refresh())
        self.assertEqual(self.text('src/Game/SupplyDepot.cpp'), '#line 1 "Game/Supplydepot.cpp"\nint a;\n')

    def test_another_selection_of_sources_renews_the_tree(self):
        self.assertTrue(self.corpus.refresh())
        self.assertFalse(self.corpus.refresh())
        with patch.object(bulk, '_SELECTION', bulk._SELECTION+1):
            self.assertTrue(self.corpus.refresh())
        self.assertTrue(self.corpus.refresh())
        # The macros of the option sets decide which platform sources the corpus holds.
        self.corpus.profile['sets']['cpp']['options'].append('-O2')
        self.assertFalse(self.corpus.refresh())
        self.corpus.profile['sets']['cpp']['options'].append('-D_LINUX')
        self.assertTrue(self.corpus.refresh())


class Lines(unittest.TestCase):
    TEXT = ('#include <assert.h>\n'
            'int first(int a)\n{\n    assert(a);\n    return a;\n}\n'
            'int second(int a)\n{\n    assert(a);\n    return a;\n}\n'
            'int third(int a)\n{\n    assert(a);\n    return a;\n}\n')

    def test_only_one_constant_shift_of_loaded_numbers_counts(self):
        listing = ['pushl %ebp', 'movl $0x20, %eax', 'retl']
        self.assertEqual(bulk_lines.shift(listing, ['pushl %ebp', 'movl $0x1c, %eax', 'retl']), (4, [0x1c]))
        self.assertIsNone(bulk_lines.shift(listing, listing))
        self.assertIsNone(bulk_lines.shift(listing, listing[:2]))
        self.assertIsNone(bulk_lines.shift(listing, ['pushl %ebp', 'movl $0x1c, %ecx', 'retl']))
        self.assertIsNone(bulk_lines.shift(['movl $0x9, %eax', 'movl $0x9, %eax'],
                                           ['movl $0x8, %eax', 'movl $0x7, %eax']))

    def test_the_shift_ends_before_the_next_function_with_an_assertion(self):
        changes = bulk_lines.directives(self.TEXT, dict(second=(10, [9])))
        text, stale = bulk.apply(self.TEXT, changes)
        self.assertEqual(stale, [])
        numbers = [n for n, line in zip(bulk_lines.numbering(text), text.split('\n')) if 'assert(a)' in line]
        self.assertEqual(numbers, [4, 19, 14])

    def test_a_number_outside_the_function_is_not_an_assertion_line(self):
        self.assertEqual(bulk_lines.directives(self.TEXT, dict(second=(10, [4]))), [])


class Packets(unittest.TestCase):
    def test_reply_blocks_belong_to_the_file_named_before_them(self):
        answer = ('Text.\nFILE: A/b.h\n<<<<<<< SEARCH\nold\n=======\nnew\n>>>>>>> REPLACE\n'
                  'FILE: `src/C.cpp`\n<<<<<<< SEARCH\nx\n=======\n>>>>>>> REPLACE\n')
        self.assertEqual(bulk_work.parse(answer), {'A/b.h': [dict(old='old\n', new='new\n')],
                                                   'C.cpp': [dict(old='x\n', new='')]})
        self.assertEqual(bulk_work.parse('<<<<<<< SEARCH\na\n=======\nb\n>>>>>>> REPLACE\n'), {})

    def test_errors_skip_traces_and_warnings(self):
        text = ('In file included from A/b.cpp:1:\nA/b.h:4: warning: unused\nA/b.h: In function `f\':\n'
                'A/b.h:7: error: syntax error before\n   `{\' token\n')
        self.assertEqual(bulk_work.errors(text), [('A/b.h', 7, "error: syntax error before `{' token")])

    def test_names_and_local_numbers(self):
        self.assertEqual(bulk_listing.qualified('_ZNK4dice3hfe3FooD1Ev'), ['dice', 'hfe', 'Foo', '~Foo'])
        self.assertEqual(bulk_listing.qualified('plain'), ['plain'])
        self.assertEqual(bulk_listing._plain('__PRETTY_FUNCTION__.5991'), '__PRETTY_FUNCTION__')
        self.assertEqual(bulk_listing._plain('_ZSt4cout@@GLIBCPP_3.2'), '_ZSt4cout')

    def test_moved_labels_are_not_shown_as_differences(self):
        text = bulk_listing.difference(['je L10', 'movl $0x1, %eax'], ['je L14', 'movl $0x2, %eax'])
        self.assertEqual(text.split('\n'), [' je L', '-movl $0x1, %eax', '+movl $0x2, %eax'])

    def test_workers_get_neither_exact_nor_already_equal_functions(self):
        rows = [['exact', 1, 50, 'exact', 100], ['equal', 2, 50, 'unverified', 100],
                ['far', 3, 50, 'different', 20], ['near', 4, 50, 'different', 90],
                ['_ZNSt6vectorIiSaIiEE9push_backERKi', 5, 50, 'different', 95]]
        planner = rules(snapshot=SimpleNamespace(
            scores=dict(u=rows), units=dict(u=dict(origin='reference', name='src/a.cpp')), exact={1: 50}),
            _absent=dict(u={}))
        job, = planner.near()
        # No percentage is cut: a far function is offered beside a near one.
        self.assertEqual(sorted(r[1] for r in job['functions']), ['far', 'near'])
        self.assertEqual((job['tier'], job['step']), ('small', 'text'))

    def test_attempts_are_finite_for_one_stamp_and_in_total(self):
        planner = SimpleNamespace(history={'t': [dict(stamp='a')]*3})
        allowed = bulk_work.Planner.allowed
        self.assertFalse(allowed(planner, 't', 'a'))
        self.assertTrue(allowed(planner, 't', 'b'))
        planner.history['t'] = [dict(stamp=str(n)) for n in range(4*bulk_work.ATTEMPTS)]
        self.assertFalse(allowed(planner, 't', 'new'))


    def test_a_final_verdict_ends_attempts_until_the_source_changes(self):
        planner = SimpleNamespace(history={'t': [dict(stamp='a', final=True)]})
        self.assertFalse(bulk_work.Planner.allowed(planner, 't', 'a'))
        self.assertTrue(bulk_work.Planner.allowed(planner, 't', 'b'))

    def test_moved_labels_agree_but_other_operands_do_not(self):
        self.assertTrue(bulk_listing.agree(['je L10', 'retl'], ['je L14', 'retl']))
        self.assertFalse(bulk_listing.agree(['calll <f>'], ['calll <g>']))

    def test_long_files_keep_the_most_important_ranges_whole(self):
        text = '\n'.join(f'line {n}' for n in range(1, 101))
        shown, whole = bulk_work._window(text, [(80, 82), (20, 25), (10, 11)], limit=60)
        self.assertFalse(whole)
        self.assertEqual(shown, '[lines 10-11]\nline 10\nline 11\n[...]\n[lines 80-82]\nline 80\nline 81\nline 82')
        self.assertEqual(bulk_work._window('short', [1]), ('short', True))

    def test_a_range_longer_than_the_limit_is_cut_and_not_dropped(self):
        text = '\n'.join(f'line {n}' for n in range(1, 101))
        shown, _ = bulk_work._window(text, [(80, 82), (1, 90), (10, 11)], limit=60)
        self.assertEqual(shown, '[lines 1-5, cut, the range ends at line 90]\nline 1\nline 2\nline 3\nline 4\n'
                                'line 5\n[...]\n[lines 80-82]\nline 80\nline 81\nline 82')
        shown, _ = bulk_work._window(text, [(20, 21), bulk_work._WHOLE], limit=40)
        self.assertEqual(shown, '[lines 1-3, cut, the range ends at line 100]\nline 1\nline 2\nline 3\n[...]\n'
                                '[lines 20-21]\nline 20\nline 21')

    def test_the_whole_file_is_cut_to_the_room_which_the_other_ranges_leave(self):
        # The rest of the file fits the limit but not the room left after the range of the function.
        text = '\n'.join(f'line {n}' for n in range(1, 13))
        shown, _ = bulk_work._window(text, [(10, 12), bulk_work._WHOLE], limit=70)
        self.assertEqual(shown, '[lines 1-6, cut, the range ends at line 9]\nline 1\nline 2\nline 3\nline 4\nline 5\n'
                                'line 6\n[...]\n[lines 10-12]\nline 10\nline 11\nline 12')
        # Another range which fits the limit but not the room left is still left out.
        shown, _ = bulk_work._window(text, [(10, 12), (1, 9)], limit=70)
        self.assertEqual(shown, '[lines 10-12]\nline 10\nline 11\nline 12')

    def test_a_request_never_shows_an_empty_excerpt(self):
        corpus = SimpleNamespace(text={'a.h': 'short\n'+'x'*90+'\n'}.get)
        self.assertEqual(bulk_work._show(corpus, 'a.h', [(2, 2)], limit=60), '')
        self.assertIn('[lines 1-1, cut, the range ends at line 2]\nshort\n```',
                      bulk_work._show(corpus, 'a.h', [(1, 2)], limit=60))

    def test_struct_definitions_are_found_by_tag_and_typedef_name(self):
        text = ('typedef struct _List *List;\nstruct _List\n{\n    int a;\n};\n'
                'typedef struct\n{\n    int b;\n} Item;\nclass Forward;\n')
        self.assertEqual(bulk_work._records(text), [(2, 5, {'_List', 'List'}), (6, 9, {'Item'})])

    def test_a_function_packet_locates_its_body_and_the_types_it_uses(self):
        texts = {'a.c': 'static void other(void)\n{\n    think(0);\n}\n\nvoid think(List list)\n{\n    list->a = 1;\n}\n',
                 'a.h': 'typedef struct _List *List;\nstruct _List\n{\n    int a;\n};\nstruct Unused { int c; };\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/a.c', 'src/a.h'})
        found = rules(corpus=corpus)._locate('think', dict(name='src/a.c'))
        self.assertEqual(dict(found), {'a.c': [(2, 11)], 'a.h': [(2, 5)]})

    def test_fallbacks_find_a_body_by_its_last_name_in_its_own_class_or_namespace(self):
        texts = {'u.cpp': '#include "A.h"\nnamespace dice\n{\nvoid helper()\n{\n    run(1);\n}\n}\nstatic void run(int)\n{\n}\n',
                 'A.h': 'class Item\n{\npublic:\n    int size() const\n    {\n        return m_size;\n    }\n'
                        '    int m_size;\n};\nclass Other\n{\n    int size() const { return 0; }\n'
                        '    void grow() {}\n    void grow(int) {}\n};\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/u.cpp', 'src/A.h'})
        planner, unit = rules(corpus=corpus), dict(name='src/u.cpp')
        self.assertEqual(planner._bodies('_ZN4dice6helperEv', unit), [('u.cpp', 3, 6)])
        self.assertEqual(planner._bodies('_ZNK4Item4sizeEv', unit), [('A.h', 2, 6)])
        self.assertEqual(planner._bodies('_ZNK5Other4sizeEv', unit), [('A.h', 11, 11)])
        # Another class's function of the same name and an overload which cannot be told apart are never shown.
        self.assertEqual(planner._bodies('_ZN5Thing4sizeEv', unit), [])
        self.assertEqual(planner._bodies('_ZN5Other4growEPv', unit), [])
        self.assertEqual(planner._bodies('_ZN5Other4growEv', unit), [('A.h', 12, 12)])
        self.assertEqual(planner._bodies('__tcf_0', unit), [('u.cpp', *bulk_work._WHOLE)])
        self.assertEqual(dict(planner._locate('__tcf_0', unit)), {'u.cpp': [bulk_work._WHOLE]})
        texts['m.cpp'] = 'namespace dice { namespace hfe {\nvoid decode(int a)\n{\n}\n} }\n'
        unit = dict(name='src/m.cpp')
        self.assertEqual(planner._bodies('_ZN4dice3hfe6decodeEi', unit), [('m.cpp', 1, 3)])
        self.assertEqual(planner._bodies('_ZN4dice6decodeEi', unit), [])

    def test_a_fallback_body_has_parameters_exactly_when_the_name_has_some(self):
        texts = {'u.cpp': '#include "M.h"\nint use;\n',
                 'M.h': 'namespace dice\n{\nclass Map\n{\npublic:\n    Map() : id(0)\n    {\n    }\n'
                        '    void load(void) {}\n    void save(int to) {}\n    int id;\n};\n}\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/u.cpp', 'src/M.h'})
        planner, unit = rules(corpus=corpus), dict(name='src/u.cpp')
        self.assertEqual(planner._bodies('_ZN4dice3MapC1Ev', unit), [('M.h', 4, 7)])
        # The implicit copy constructor has no body. The default constructor must not stand for it.
        self.assertEqual(planner._bodies('_ZN4dice3MapC1ERKS0_', unit), [])
        self.assertEqual(planner._bodies('_ZN4dice3Map4loadEv', unit), [('M.h', 8, 8)])
        self.assertEqual(planner._bodies('_ZN4dice3Map4loadEi', unit), [])
        self.assertEqual(planner._bodies('_ZN4dice3Map4saveEi', unit), [('M.h', 9, 9)])
        self.assertEqual(planner._bodies('_ZN4dice3Map4saveEv', unit), [])
        # A name which ends in a pointer to void does not say whether it has parameters.
        self.assertEqual(planner._bodies('_ZN4dice3Map4saveEPv', unit), [('M.h', 9, 9)])

    def test_a_truncated_reply_is_an_attempt_and_a_failed_route_is_not(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root, data=dict(tiers=dict(large=dict(models=['m'])), models=dict(m=dict(
            kind='chat', model='x', key='k'))))
        slot = SimpleNamespace(start=lambda *a: None)
        usage = bulk_work.usage
        for status, expected in (('truncated', ('', None)), ('failed', (None, 'response failed'))):
            with patch.object(bulk_work.workers, 'resolved'), patch.object(bulk_work.http_chat, 'payload'), \
                    patch.object(usage, 'request_bound', return_value=1), \
                    patch.object(usage, 'reservation') as reservation, \
                    patch.object(usage, 'budget_reason', return_value=None), \
                    patch.object(bulk_work.workers, 'scheduling', return_value=dict(pauses={})), \
                    patch.object(usage, 'check_capacity', return_value=1), patch.object(usage, 'record_usage'), \
                    patch.object(bulk_work.http_chat, 'send', return_value=(dict(status=status), None)):
                reservation.return_value.__enter__.return_value = slot
                self.assertEqual(bulk_work.ask(config, 'large', 'text')[:2], expected)

    def test_an_interrupted_request_is_settled_by_the_policy_of_its_key(self):
        for policy in ([], ['k']):
            root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
            config = SimpleNamespace(root=root, data=dict(spending=dict(daily_limits={'k': 5}, lost_at_maximum=policy)))
            path = root/bulk_work.JOBS/'bulk-1/request.json'
            path.parent.mkdir(parents=True)
            run = dict(model='m', kind='chat', started=1, status='running', key_name='k', functions=[], exact_functions=0,
                       seconds=0)
            path.write_text(json.dumps(dict(tier='large', runs=[run], chat_pending=dict(run=0, receipt='r', hold=.5))))
            bulk_work.recover(config)
            rows = bulk_work.usage.rows(config)
            self.assertEqual([(r['cost'], r['cost_basis']) for r in rows],
                             [(.5, 'maximum, delivery unknown')] if policy else [])
            self.assertEqual('chat_pending' in json.loads(path.read_text()), not policy)

    def test_a_stalled_connection_cannot_hold_a_pass(self):
        config = SimpleNamespace(data=dict(models=dict(a=dict(time_limit=1800), b=dict(time_limit=60), c={})))
        view = bulk_work._views(config)
        self.assertEqual([m.get('time_limit') for m in view.data['models'].values()], [300, 60, None])
        self.assertEqual(config.data['models']['a']['time_limit'], 1800)

    def test_register_choice_is_not_a_task_but_operand_kinds_are(self):
        same = bulk_listing.same_but_registers
        self.assertTrue(same(['movl 0x2c(%eax), %eax', 'je L1'], ['movl 0x2c(%eax), %edx', 'je L9']))
        self.assertFalse(same(['movl 0x2c(%eax), %eax'], ['movl 0x30(%eax), %eax']))
        self.assertFalse(same(['movl 0x8(%ebp), %eax'], ['movl 0x8(%esp), %eax']))

    def test_reported_lines_follow_line_directives(self):
        text = 'a\n#line 50\nb\nc\n'
        self.assertEqual([bulk_work._place(text, n) for n in (1, 50, 51, 9)], [1, 3, 4, 9])

    def test_headers_defining_failing_macros_are_part_of_the_packet(self):
        texts = {'m.cpp': 'int a;\nMAKE_IT(x)\n', 'A.h': '#pragma once\n#define MAKE_IT(x) int x;\n', 'B.h': 'int b;\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/'+n for n in texts})
        planner = SimpleNamespace(corpus=corpus, snapshot=SimpleNamespace(units=dict(u=dict(name='src/m.cpp')),
                                                                          builds=dict(u=dict(errors=''))))
        self.assertEqual(bulk_work.Planner._macros(planner, dict(units=['u']), 'm.cpp', [2]), [('A.h', [(2, 2)])])
        self.assertEqual(bulk_work.Planner._macros(planner, dict(units=['u']), 'm.cpp', [1]), [])


class Judgement(unittest.TestCase):
    def judge(self, new, status='ok', old=None, exact=(), spared=()):
        old = old or [['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 80]]
        planner = SimpleNamespace(snapshot=SimpleNamespace(scores=dict(u=old), builds=dict(u=dict(status='ok')),
                                                           corpus=SimpleNamespace(printed={}), exact=dict.fromkeys(exact)),
                                  spared=lambda key, row: row[0] in spared)
        job = dict(kind='match', unit='u', functions=[(1, 'g', 2, 100, 80, 's')])
        with patch.object(bulk, 'trial', return_value=(dict(u={}), dict(u=dict(status=status, folder=Path('t'))),
                                                       dict(u=new))), \
                patch.object(bulk_work, '_tried', return_value='own results') as tried:
            result = bulk_work.judge(planner, job, {}, None)
        self.assertEqual(result[2:], ('own results',) if status == 'ok' else ())
        if status == 'ok':
            self.assertEqual(tried.call_args[0][2], Path('t/unit.o'))
        return result[0]

    def test_a_reply_must_improve_without_breaking_a_match(self):
        self.assertTrue(self.judge([['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 90]]))
        self.assertFalse(self.judge([['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 80]]))
        self.assertFalse(self.judge([['f', 1, 100, 'different', 99], ['g', 2, 100, 'exact', 100]]))
        self.assertFalse(self.judge([], status='failed'))

    def test_a_reply_which_makes_a_function_exact_and_loses_none_is_accepted(self):
        # g becomes exact, and h falls by more than g gains in the weighted total.
        old = [['f', 1, 100, 'exact', 100], ['g', 2, 10, 'different', 80], ['h', 3, 100, 'different', 90]]
        new = [['f', 1, 100, 'exact', 100], ['g', 2, 10, 'exact', 100], ['h', 3, 100, 'different', 50]]
        self.assertTrue(self.judge(new, old=old))
        # Not where another unit has g exact already, and never where an exact function is lost.
        self.assertFalse(self.judge(new, old=old, exact=[2]))
        lost = [['f', 1, 100, 'different', 99], ['g', 2, 10, 'exact', 100], ['h', 3, 100, 'different', 90]]
        self.assertFalse(self.judge(lost, old=old))

    def test_a_weak_copy_which_is_lost_nowhere_does_not_break_the_reply(self):
        new = [['f', 1, 100, 'different', 99], ['g', 2, 100, 'different', 90]]
        self.assertFalse(self.judge(new))
        self.assertTrue(self.judge(new, spared={'f'}))

    def test_only_a_weak_copy_which_another_unit_keeps_and_another_record_owns_is_spared(self):
        planner = bulk_work.Planner.__new__(bulk_work.Planner)
        scores = dict(u=[['w', 1, 50, 'exact', 100], ['v', 2, 50, 'exact', 100], ['o', 3, 50, 'exact', 100],
                         ['g', 4, 50, 'exact', 100]],
                      x=[['w', 1, 50, 'exact', 100], ['v', 2, 50, 'different', 90], ['o', 3, 50, 'exact', 100],
                         ['g', 4, 50, 'exact', 100]])
        planner.snapshot = SimpleNamespace(scores=scores, units=dict(u=dict(record='33:7'), x=dict(record='33:8')),
                                           builds=dict(u=dict(folder=Path('/absent'))))
        # The record which emitted each weak function of the original. g is not weak there.
        planner._weak = {1: '33:8', 2: '33:8', 3: '33:7'}
        image = SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, section=1, binding=2) for n in 'wvo']
                                + [SimpleNamespace(name='g', kind=2, section=1, binding=1)])
        with patch.object(bulk_work.ELF, 'read', return_value=image):
            spared = {row[0]: planner.spared('u', row) for row in scores['u']}
        # w alone: v is exact in no other unit, o is counted under the unit's own record, g is no weak copy.
        self.assertEqual(spared, dict(w=True, v=False, o=False, g=False))
        image.symtab[0].binding = 1
        with patch.object(bulk_work.ELF, 'read', return_value=image):
            self.assertFalse(planner.spared('u', scores['u'][0]))

    def test_the_original_tells_which_functions_are_weak_copies(self):
        planner = bulk_work.Planner.__new__(bulk_work.Planner)
        scores = dict(u=[['w', 1, 50, 'exact', 100], ['g', 4, 50, 'exact', 100]],
                      x=[['w', 1, 50, 'exact', 100], ['g', 4, 50, 'exact', 100]])
        planner.snapshot = SimpleNamespace(scores=scores, units=dict(u=dict(record='33:7'), x=dict(record='33:8')),
                                           builds=dict(u=dict(folder=Path('/absent'))))
        planner.image = object()
        # Both are weak in the object of u and emitted by the record of x, but only w is weak in the original.
        layout = [dict(address=address, symbol_table=33, emitted_index=8, binding=binding)
                  for address, binding in ((1, 'weak'), (4, 'global'))]
        image = SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, section=1, binding=2) for n in 'wg'])
        with patch('match.layout.derive', return_value=(layout, [], {})) as derive, \
                patch.object(bulk_work.ELF, 'read', return_value=image):
            spared = {row[0]: planner.spared('u', row) for row in scores['u']}
        derive.assert_called_once_with(planner.image)
        self.assertEqual(spared, dict(w=True, g=False))

    def test_a_reply_which_writes_a_stub_mark_is_not_tried(self):
        stub = 'static int stub_1(int*) /* RECON: stub 33:1 */ { int a[40]; a[0] = 0; return x+y+z; } '
        texts = {}
        planner = SimpleNamespace(snapshot=SimpleNamespace(
            corpus=SimpleNamespace(text=lambda name: texts.get(name), closure=lambda name, overlay=None: {name}),
            units=dict(u=dict(name='src/a.cpp'))))
        for kind in ('match', 'build'):
            for old, new in (('void f() {', 'void f() /* RECON: stub */ {'), (stub+'void f() {', stub+stub+'void f() {')):
                texts['a.cpp'] = old+'\n}\n'
                with self.subTest(kind=kind, new=new), patch.object(bulk, 'trial', side_effect=AssertionError('tried')):
                    good, detail = bulk_work.judge(planner, dict(kind=kind, unit='u', units=['u']),
                                                   {'a.cpp': [dict(old=old, new=new)]}, None)
                    self.assertEqual((good, detail), (False, 'rule: a mark of the stage at a.cpp:1; a stub of the context '
                                                             'step is written, moved or changed at a.cpp:1'))
        # A stub which stays where it stands is no reason, neither here nor for the rules.
        texts['a.cpp'] = stub+'void f() {\n}\n'
        with patch.object(bulk, 'trial', side_effect=ReconError('tried')), self.assertRaisesRegex(ReconError, 'tried'):
            bulk_work.judge(planner, dict(kind='match', unit='u'), {'a.cpp': [dict(old=stub+'void f() {', new=stub+'int f() {')]},
                            None)

    def test_a_try_keeps_the_listing_of_each_function(self):
        image = SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, section=1) for n in ('g', 'k')])
        planner = SimpleNamespace(original=SimpleNamespace(listing=lambda address, size: ['movl $0x1, %eax', 'retl']))
        job = dict(functions=[(1, 'g', 2, 100, 80, 's'), (1, 'h', 3, 10, 50, 't'), (1, 'k', 4, 10, 50, 'u'),
                              (1, 'm', 5, 10, 50, 'v')])
        scored = dict(g=['g', 2, 100, 'different', 85.5], m=['m', 5, 10, 'different', 20.0])
        with patch.object(bulk_work.ELF, 'read', return_value=image), \
                patch.object(bulk_listing, 'candidate', return_value=['movl $0x2, %eax', 'retl']):
            tried = bulk_work._tried(planner, job, Path('unit.o'), scored)
        # A function which the try does not define or score has no result: h, k and m.
        self.assertEqual(tried, dict(g=dict(after=85.5, difference='-movl $0x1, %eax\n+movl $0x2, %eax\n retl')))

    def test_a_function_which_the_try_no_longer_defines_keeps_its_step(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        old = [['f', 1, 10, 'different', 50.0], ['g', 2, 10, 'different', 60.0]]
        snapshot = SimpleNamespace(scores=dict(u=old), units=dict(u=dict(origin='reference', name='src/a.cpp')),
                                   builds=dict(u=dict(status='ok', folder=root)), exact={},
                                   corpus=SimpleNamespace(printed={}, text={'a.cpp': 'x\n'}.get,
                                                          closure=lambda name, overlay=None: {'src/a.cpp'}))
        corpus = SimpleNamespace(text={'a.cpp': 'x\n'}.get, closure=lambda n: {'src/a.cpp'},
                                 config=SimpleNamespace(data=dict(tiers=TIERS)), printed={})
        planner = rules(snapshot=snapshot, corpus=corpus, _absent=dict(u={}),
                        original=SimpleNamespace(listing=lambda address, size: ['movl $0x1, %eax', 'retl']))
        job, = planner.near()
        self.assertEqual(sorted(r[1] for r in job['functions']), ['f', 'g'])
        # The reply leaves g alone, and the compiler no longer emits f.
        image = SimpleNamespace(symtab=[SimpleNamespace(name='g', kind=2, section=1)])
        trial = (dict(u={}), dict(u=dict(status='ok', folder=root)), dict(u=[['g', 2, 10, 'different', 60.0]]))
        reply = 'FILE: a.cpp\n<<<<<<< SEARCH\nx\n=======\ny\n>>>>>>> REPLACE\n'
        # The objects pass the rules: only the scores and the listings decide.
        with patch.object(bulk_work, 'log'), patch.object(bulk, 'trial', return_value=trial), \
                patch.object(bulk_rules, 'structure', return_value=''), \
                patch.object(bulk_work.ELF, 'read', return_value=image), \
                patch.object(bulk_listing, 'candidate', return_value=['movl $0x2, %eax', 'retl']):
            good, detail, tried = bulk_work.judge(planner, job, {'a.cpp': [dict(old='x', new='y')]}, root/'area')
            self.assertEqual((good, detail, sorted(tried)), (False, 'g 60.0% to 60.0%, f 50.0% to 0.0%', ['g']))
            for number in range(bulk_work.ATTEMPTS):
                job, = [j for j in planner.near() if 'f' in [r[1] for r in j['functions']]]
                bulk_work.Round(SimpleNamespace(root=root), planner, dict(functions_exact=0, code_bytes_exact=0)
                                ).evaluate(number, job, reply)
                f = planner.history['match:f']
                self.assertEqual([(r['step'], r['judged']) for r in f], [('text', False)]*(number+1))
        # Three replies without a result of f end its state, as for any reply which was not judged.
        self.assertIsNone(planner.step('match:f', f[0]['stamp']))
        g = planner.history['match:g']
        self.assertEqual((g[0]['judged'], g[0]['difference']), (True, '-movl $0x1, %eax\n+movl $0x2, %eax\n retl'))


class Steps(unittest.TestCase):
    """A state walks from a first request to one which shows its judged try, and to a session where configured."""

    def test_a_step_repeats_only_while_no_reply_was_judged(self):
        planner = rules()
        self.assertEqual(planner.step('t', 's'), 'text')
        for _ in range(bulk_work.ATTEMPTS-1):
            planner.note('t', 's', 'does not compile: a.cpp:1: error', step='text', judged=False)
            self.assertEqual(planner.step('t', 's'), 'text')
        planner.note('t', 's', 'edit does not apply', step='text', judged=False)
        self.assertIsNone(planner.step('t', 's'))

    def test_replies_which_held_nothing_to_compile_have_a_limit_of_their_own(self):
        planner = rules()
        for outcome in [bulk_work.CUT, 'no replacement in the reply']*2+[bulk_work.CUT]:
            planner.note('t', 's', outcome, step='text', judged=False)
            self.assertEqual(planner.step('t', 's'), 'text')
        # They do not use up the tries of replies which were compiled or refused for their text.
        for _ in range(bulk_work.ATTEMPTS-1):
            planner.note('u', 's', bulk_work.CUT, step='text', judged=False)
            planner.note('u', 's', 'edit does not apply', step='text', judged=False)
            self.assertEqual(planner.step('u', 's'), 'text')
        planner.note('u', 's', 'does not compile: a.cpp:1: error', step='text', judged=False)
        self.assertIsNone(planner.step('u', 's'))
        planner.note('t', 's', bulk_work.CUT, step='text', judged=False)
        self.assertEqual(sum(r['step'] == 'text' for r in planner.history['t']), bulk_work.EMPTY_ATTEMPTS)
        self.assertIsNone(planner.step('t', 's'))
        # The next request does not show a cut reply, and shows the reply before it.
        planner = rules()
        planner.note('t', 's', 'no replacement in the reply', 'prose', step='text', judged=False)
        planner.note('t', 's', bulk_work.CUT, step='text', judged=False)
        shown = planner._earlier('t', 's', 'text', [])
        self.assertIn('no replacement in the reply', shown)
        self.assertNotIn('output limit', shown)

    def test_a_judged_reply_leads_to_the_informed_step_and_then_to_a_session_or_the_end(self):
        planner = rules()
        planner.note('t', 's', 'f 50.0% to 50.0%.', step='text', judged=True, difference='-a\n+b')
        self.assertEqual(planner.step('t', 's'), 'informed')
        planner.note('t', 's', 'edit does not apply', step='informed', judged=False)
        self.assertEqual(planner.step('t', 's'), 'informed')
        planner.note('t', 's', 'f 50.0% to 51.0%.', step='informed', judged=True, difference='-a\n+c')
        self.assertIsNone(planner.step('t', 's'))
        self.assertEqual(planner.step('t', 's', sessions=True), 'session')
        planner.note('t', 's', 'f 50.0% to 52.0%.', step='session', judged=True, difference='')
        self.assertIsNone(planner.step('t', 's', sessions=True))
        self.assertEqual(planner.step('t', 'changed source'), 'text')

    def test_a_session_which_ended_closes_its_state_also_without_a_judged_try(self):
        for outcome in ('no try was better than the corpus: the session made no try',
                        'the session broke the rules of its folder: a link: work/F.h'):
            with self.subTest(outcome=outcome):
                planner = rules()
                planner.note('t', 's', 'f 50.0% to 50.0%.', step='text', judged=True, difference='-a\n+b')
                planner.note('t', 's', 'f 50.0% to 51.0%.', step='informed', judged=True, difference='-a\n+c')
                self.assertEqual(planner.step('t', 's', sessions=True), 'session')
                planner.note('t', 's', outcome, step='session', judged=False)
                self.assertIsNone(planner.step('t', 's', sessions=True))

    def test_older_rows_are_text_rows_and_judged_by_the_form_of_their_outcome(self):
        planner = rules(history=dict(t=[dict(stamp='s', outcome='A::f 50.0% to 50.0%, B::g 1.0% to 2.0%', answer='')],
                                     u=[dict(stamp='s', outcome='breaks functions which matched: f', answer='')]))
        # An older row neither settles nor uses up a step: its request often did not show the source.
        self.assertEqual(planner.step('t', 's'), 'text')
        self.assertEqual(planner.step('u', 's'), 'text')
        # Nor can a try whose object lacked the function.
        planner.note('t', 's', 'A::f 50.0% to 0.0%. No better.', step='text', judged=True, difference='')
        self.assertIsNone(planner.step('t', 's'))
        planner.note('t', 's', 'A::f 50.0% to 50.0%. No better.', step='text', judged=True, difference='-a\n+b')
        self.assertEqual(planner.step('t', 's'), 'informed')

    def test_the_bounds_of_a_target_stay(self):
        planner = rules(history=dict(t=[dict(stamp=str(n), outcome='x', answer='') for n in range(4*bulk_work.ATTEMPTS)],
                                     u=[dict(stamp='s', outcome='the instructions agree', answer='', final=True)]))
        self.assertIsNone(planner.step('t', 'new'))
        self.assertIsNone(planner.step('u', 's'))

    def test_replies_which_improved_their_function_neither_bound_it_nor_lower_its_value(self):
        accepted = [dict(stamp=str(n), outcome=f'f {n}.0% to {n+1}.0%. {bulk_work.ACCEPTED}', answer='', judged=True,
                         step='text') for n in range(50, 50+4*bulk_work.ATTEMPTS)]
        rows = [['f', 1, 100, 'different', 70], ['g', 2, 100, 'different', 70]]
        planner = rules(history={'match:f': accepted, 'match:g': [dict(r, outcome='g 1.0% to 1.0%. No better.')
                                                                  for r in accepted[:2]]},
                        snapshot=SimpleNamespace(scores=dict(u=rows), units=dict(u=dict(origin='reference')),
                                                 exact={}), _absent=dict(u={}))
        self.assertEqual(planner.step('match:f', 'new'), 'text')
        # The value is measured on the state of each function: tries on earlier states lower neither.
        planner.model = measured()
        values = {r[1]: r[0] for rows in planner.offer().values() for _, _, r in rows}
        self.assertGreater(values['f'], 0)
        self.assertAlmostEqual(values['f'], values['g'])
        # A function which did not get better in an accepted reply spends a row like a rejected one.
        planner.history['match:f'].append(dict(stamp='s', outcome='f 1.0% to 1.0%. The reply was accepted, but this '
                                                                  'function did not get better.', answer=''))
        self.assertEqual(planner.step('match:f', 'new'), 'text')
        planner.history['match:f'] += [dict(stamp='s', outcome='x', answer='')]*(4*bulk_work.ATTEMPTS-1)
        self.assertIsNone(planner.step('match:f', 'new'))

    def test_jobs_never_mix_steps_and_a_session_needs_its_route(self):
        rows = [['f', 1, 50, 'different', 50], ['g', 2, 50, 'different', 60], ['h', 3, 50, 'different', 70]]
        snapshot = SimpleNamespace(scores=dict(u=rows), units=dict(u=dict(origin='reference', name='src/a.cpp')),
                                   exact={})
        tried = dict(answer='', judged=True, difference='-a\n+b', step='text')
        history = {'match:g': [dict(tried, stamp=digest(['g', 60]), outcome='g 60.0% to 60.0%.')],
                   'match:h': [dict(tried, stamp=digest(['h', 70]), outcome='h 70.0% to 70.0%.'),
                               dict(tried, stamp=digest(['h', 70]), outcome='h 70.0% to 70.0%.', step='informed')]}
        sessions = dict(TIERS, small=dict(TIERS['small'], sessions=['agent']))
        for tiers, expected in ((TIERS, {'text': ['f'], 'informed': ['g']}),
                                (sessions, {'text': ['f'], 'informed': ['g'], 'session': ['h']})):
            with self.subTest(tiers=tiers):
                planner = rules(history=history, tiers=tiers, snapshot=snapshot, _absent=dict(u={}))
                self.assertEqual({j['step']: [r[1] for r in j['functions']] for j in planner.near()}, expected)

    def test_the_least_value_and_the_exploring_share_are_settings(self):
        rows = [['f', 1, 50, 'different', 35], ['g', 2, 50, 'different', 45]]
        snapshot = SimpleNamespace(scores=dict(u=rows), units=dict(u=dict(origin='reference', name='src/a.cpp')),
                                   exact={})
        planner = rules(snapshot=snapshot, _absent=dict(u={}))
        self.assertEqual(sorted(r[1] for j in planner.near() for r in j['functions']), ['f', 'g'])
        config = SimpleNamespace(data=dict(run=dict(bulk_least_value=20, bulk_explore_percent=50)),
                                 original=lambda name: 'program', root=Path('/absent'))
        snapshot.corpus = SimpleNamespace(config=config)
        with patch.object(bulk.ELF, 'read', return_value=SimpleNamespace(symtab=[], plt={}, copy_objects={})), \
                patch.object(bulk_listing, 'Original'), patch.object(bulk, 'folder', return_value=Path('/absent')), \
                patch.object(bulk_build, 'held', return_value={}):
            planner = bulk_work.Planner(snapshot)
        self.assertEqual((planner.floor, planner.least, planner.explore), (0, 20, 50))


class Rows(unittest.TestCase):
    """Every function of a judged reply gets a row which says what happened to it."""

    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.planner = rules(snapshot=SimpleNamespace(units={}, builds={}))
        self.round = bulk_work.Round(SimpleNamespace(root=root), self.planner,
                                     dict(functions_exact=0, code_bytes_exact=0))
        self.job = dict(kind='match', target='match:u', unit='u', step='informed', value=1.,
                        functions=[(1., 'f', 1, 10, 50., 'sf'), (1., 'g', 2, 10, 60., 'sg')])
        self.tried = dict(f=dict(after=50., difference='-movl $0x1, %eax\n+movl $0x2, %eax'),
                          g=dict(after=61.5, difference=''))
        self.enterContext(patch.object(bulk_work, 'log'))
        self.answer = 'FILE: a.cpp\n<<<<<<< SEARCH\nx\n=======\ny\n>>>>>>> REPLACE\n'

    def rows(self):
        return {t.removeprefix('match:'): [(r['outcome'], r.get('step'), r.get('judged'), r.get('after'),
                                            r.get('difference')) for r in rows] for t, rows in self.planner.history.items()}

    def test_a_reply_which_scored_no_better_gives_each_function_its_own_result(self):
        with patch.object(bulk_work, 'judge', return_value=(False, 'f 50.0% to 50.0%, g 60.0% to 61.5%', self.tried)):
            self.round.evaluate(0, self.job, self.answer, request='r')
        verdict = 'The functions of the file together did not get better.'
        self.assertEqual(self.rows(), dict(
            f=[(f'f 50.0% to 50.0%. {verdict}', 'informed', True, 50., '-movl $0x1, %eax\n+movl $0x2, %eax')],
            g=[(f'g 60.0% to 61.5%. {verdict}', 'informed', True, 61.5, '')]))
        self.assertEqual(self.planner.history['match:f'][0]['request'], 'r')

    def test_accepted_replies_and_the_gate_write_rows_too(self):
        # The replies are of two units which read files of their own, so both go to the gate.
        self.planner.snapshot.units.update(u=dict(name='src/a.cpp'), v=dict(name='src/b.cpp'))
        self.planner.corpus.closure = lambda name: {name}
        with patch.object(bulk_work, 'judge', return_value=(True, 'f 50.0% to 50.0%, g 60.0% to 61.5%', self.tried)):
            self.round.evaluate(0, self.job, self.answer)
            self.round.evaluate(1, dict(self.job, unit='v', functions=self.job['functions'][1:]),
                                self.answer.replace('a.cpp', 'b.cpp'))
        with patch.object(bulk, 'accept', return_value=([0], {1: 'loses 1 exact functions or breaks 0 files'})):
            self.round.accept()
        # A function which scored no better is told so, also in an accepted reply.
        self.assertEqual([r[0] for r in self.rows()['f']],
                         ['f 50.0% to 50.0%. The reply was accepted, but this function did not get better.'])
        self.assertEqual([r[0] for r in self.rows()['g']], ['g 60.0% to 61.5%. The reply was accepted.',
                                                            'g 60.0% to 61.5%. loses 1 exact functions or breaks 0 files'])
        self.assertTrue(all(r[2] for rows in self.rows().values() for r in rows))

    def test_a_reply_which_failed_as_a_whole_is_not_judged(self):
        with patch.object(bulk_work, 'judge', side_effect=ReconError('edit does not apply: a.cpp')):
            self.round.evaluate(0, self.job, self.answer)
        self.round.evaluate(1, self.job, '')
        expected = [('edit does not apply: a.cpp', 'informed', False, None, None),
                    ('the reply exceeded the output limit, send fewer and smaller blocks', 'informed', False, None, None)]
        self.assertEqual(self.rows(), dict(f=expected, g=expected))

    def test_a_job_of_an_open_batch_without_local_names_and_steps_writes_rows_of_the_first_step(self):
        # The batch file holds the job as JSON, so its function rows are lists.
        job = {k: v for k, v in self.job.items() if k not in ('step', 'local')}
        job['functions'] = [list(r) for r in job['functions']]
        with patch.object(bulk_work, 'judge', return_value=(False, 'f 50.0% to 50.0%, g 60.0% to 61.5%', self.tried)):
            self.round.evaluate(0, job, self.answer, request='r')
        self.assertEqual({t: [(r['step'], r['judged'], r['request']) for r in rows] for t, rows in self.planner.history.items()},
                         {'match:f': [('text', True, 'r')], 'match:g': [('text', True, 'r')]})
        # The try of f has a listing, so its state goes on to the informed step. That of g has none and closes.
        self.assertEqual((self.planner.step('match:f', 'sf'), self.planner.step('match:g', 'sg')), ('informed', None))

    def test_build_rows_keep_their_form(self):
        job = dict(kind='build', target='build:a.h', name='a.h', stamp='s', units=['u'], value=1.)
        with patch.object(bulk_work, 'judge', return_value=(False, '0 of 1 files progressed.')):
            self.round.evaluate(0, job, self.answer)
        self.assertEqual(self.planner.history, {'build:a.h': [dict(stamp='s', outcome='0 of 1 files progressed.',
                                                                   answer=self.answer, step='text')]})


class Tiers(unittest.TestCase):
    """The size of a function decides the tier of its job, and the tier how many functions a job holds."""

    def test_a_job_holds_functions_of_one_tier_up_to_its_batch(self):
        sizes = [50]*10+[300]*4+[900]*2
        rows = [[f'f{n}', n, size, 'different', 50+n] for n, size in enumerate(sizes)]
        planner = rules(snapshot=SimpleNamespace(scores=dict(u=rows), units=dict(u=dict(origin='reference', name='src/u.cpp')),
                                                 exact={}, builds={}), _absent=dict(u={}))
        jobs = defaultdict(list)
        for job in planner.near():
            jobs[job['tier']].append([r[1] for r in job['functions']])
        # Every function is offered, in jobs of the batch of its tier. The most valuable functions come first.
        self.assertEqual(dict(jobs), dict(small=[['f9', 'f8', 'f7', 'f6', 'f5', 'f4', 'f3', 'f2'], ['f1', 'f0']],
                                          medium=[['f13', 'f12', 'f11'], ['f10']], large=[['f15'], ['f14']]))
        self.assertEqual({j['step'] for j in planner.near()}, {'text'})
        # The jobs of one file go into one pass together.
        self.assertEqual(len(planner.select(10)), 6)

    def test_build_jobs_keep_the_large_tier(self):
        snapshot = SimpleNamespace(builds=dict(u=dict(status='failed', errors='a.cpp:3: error: x')),
                                   units=dict(u=dict(origin='reference', record='33:1', name='src/a.cpp')))
        planner = rules(snapshot=snapshot, weights={'33:1': 10},
                        corpus=SimpleNamespace(text={'a.cpp': 'int a;\n'}.get, config=SimpleNamespace(data={}), printed={}))
        job, = planner.blockers()
        self.assertEqual((job['kind'], job['tier'], job['units']), ('build', 'large', ['u']))

    def test_a_function_which_no_tier_takes_is_not_sent(self):
        tiers = dict(small=TIERS['small'], large=dict(TIERS['large'], max_code_bytes=1024))
        rows = [['f', 1, 2000, 'different', 90], ['g', 2, 900, 'different', 50]]
        planner = rules(tiers=tiers, snapshot=SimpleNamespace(scores=dict(u=rows), units=dict(u=dict(origin='reference')),
                                                              exact={}), _absent=dict(u={}))
        self.assertEqual([(j['tier'], [r[1] for r in j['functions']]) for j in planner.near()], [('large', ['g'])])
        self.assertIsNone(planner.tier(2000))

    def test_a_held_tier_leaves_the_files_of_its_jobs_to_the_other_tiers(self):
        rows = dict(u=[['f', 1, 50, 'different', 90], ['g', 2, 300, 'different', 60]], v=[['h', 3, 50, 'different', 80]])
        planner = rules(snapshot=SimpleNamespace(scores=rows, exact={}, builds={}, units={
            k: dict(origin='reference', name=f'src/{k}.cpp') for k in rows}), _absent=dict(u={}, v={}))

        def chosen(*held):
            return [(j.get('unit', j['target']), j['tier'])
                    for j in planner.select(10, held and (lambda job: job['tier'] in held))]
        # Several match jobs of one file go into a pass. A held job stays in the list for the count of the work
        # which remains.
        for held in ((), ('medium',), ('small',), ('small', 'medium')):
            with self.subTest(held=held):
                self.assertEqual(chosen(*held), [('u', 'medium'), ('u', 'small'), ('v', 'small')])
        # A build job has its file alone, and a held build job leaves the file to the jobs of the other tiers.
        planner.blockers = lambda: [dict(kind='build', target='build:u.cpp', name='u.cpp', tier='large', value=1000)]
        self.assertEqual(chosen(), [('build:u.cpp', 'large'), ('v', 'small')])
        self.assertEqual(chosen('large'), [('build:u.cpp', 'large'), ('u', 'medium'), ('u', 'small'), ('v', 'small')])

    def test_a_function_is_offered_by_one_job_only(self):
        # A weak function w is offered by u and by v. The job of u holds it, so the job of v goes without it.
        rows = dict(u=[['m', 1, 300, 'different', 90], ['w', 2, 50, 'different', 80], ['y', 4, 100, 'different', 95]],
                    v=[['w', 2, 50, 'different', 80], ['x', 3, 50, 'different', 70]])
        planner = rules(snapshot=SimpleNamespace(scores=rows, exact={}, builds={}, units={
            k: dict(origin='reference', name=f'src/{k}.cpp') for k in rows}), _absent=dict(u={}, v={}))
        jobs = sorted(planner.near(), key=lambda j: -j['value'])
        self.assertEqual([(j['unit'], j['tier'], sorted(r[1] for r in j['functions'])) for j in jobs],
                         [('u', 'medium', ['m']), ('u', 'small', ['w', 'y']), ('v', 'small', ['w', 'x'])])
        self.assertEqual([(j['unit'], j['tier'], sorted(r[1] for r in j['functions'])) for j in planner.select(10)],
                         [('u', 'medium', ['m']), ('u', 'small', ['w', 'y']), ('v', 'small', ['x'])])

    def test_a_function_whose_answer_waits_is_offered_by_no_job(self):
        rows = dict(u=[['w', 2, 50, 'different', 80], ['y', 4, 100, 'different', 95]],
                    v=[['w', 2, 50, 'different', 80], ['x', 3, 50, 'different', 70]])
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        planner = rules(snapshot=SimpleNamespace(scores=rows, exact={}, builds={}, units={
            k: dict(origin='reference', name=f'src/{k}.cpp') for k in rows}), _absent=dict(u={}, v={}))
        planner.corpus.config.root = root
        job, = [j for j in planner.near() if j['unit'] == 'u']
        (root/bulk_work.KEPT).parent.mkdir(parents=True)
        (root/bulk_work.KEPT).write_text(json.dumps([dict(job=job, answer='', request='r', carried=1)]))
        self.assertEqual(bulk_work.carried(planner.corpus.config), {'match:w', 'match:y'})
        self.assertEqual([(j['unit'], sorted(r[1] for r in j['functions'])) for j in planner.select(10)], [('v', ['x'])])


    def test_a_build_target_whose_answer_waits_is_not_offered(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        planner = rules(snapshot=SimpleNamespace(scores={}, exact={}, builds={}, units={}))
        planner.corpus.config.root = root
        jobs = [dict(kind='build', target=f'build:{name}.h', name=f'{name}.h', stamp='s', tier='large', units=[],
                     value=value) for name, value in (('a', 2.), ('b', 1.))]
        planner.blockers = lambda: [dict(job) for job in jobs]
        (root/bulk_work.KEPT).parent.mkdir(parents=True)
        (root/bulk_work.KEPT).write_text(json.dumps([dict(job=jobs[0], answer='', request='r', carried=1)]))
        self.assertEqual(bulk_work.carried(planner.corpus.config), {'build:a.h'})
        self.assertEqual([j['target'] for j in planner.select(10)], ['build:b.h'])

class Locals(unittest.TestCase):
    """Functions with local binding share a name across files but not their rows."""

    def setUp(self):
        rows = dict(u=[['__tcf_0', 0x100, 50, 'different', 80]], v=[['__tcf_0', 0x200, 50, 'different', 80]],
                    w=[['shared', 0x300, 50, 'different', 80]])
        self.planner = rules(snapshot=SimpleNamespace(scores=rows, exact={}, builds={},
                                                      units={k: dict(origin='reference', name=k) for k in rows}),
                             _absent=dict(u={}, v={}, w={}), locals={('__tcf_0', 0x100), ('__tcf_0', 0x200)})

    def test_each_has_the_target_of_its_address(self):
        jobs = {j['unit']: j for j in self.planner.near()}
        self.assertEqual({k: bulk_work._targets(j) for k, j in jobs.items()},
                         dict(u=[('match:__tcf_0@100', digest(['__tcf_0', 80]))],
                              v=[('match:__tcf_0@200', digest(['__tcf_0', 80]))],
                              w=[('match:shared', digest(['shared', 80]))]))
        # Both are offered in one pass.
        self.assertEqual(sorted(j['unit'] for j in self.planner.select(10)), ['u', 'v', 'w'])
        # A judged try of one leaves the other at its first step.
        self.planner.note('match:__tcf_0@100', digest(['__tcf_0', 80]), '__tcf_0 80.0% to 80.0%.', step='text',
                          judged=True, difference='-a\n+b')
        self.assertEqual({j['unit']: j['step'] for j in self.planner.near()}, dict(u='informed', v='text', w='text'))

    def test_older_rows_of_a_name_of_several_local_functions_belong_to_none_of_them(self):
        # A row under the plain name can be of any function of that name. Which one was tried is unknown.
        self.planner.history['match:__tcf_0'] = [dict(stamp=digest(['__tcf_0', 80]), outcome='the instructions agree',
                                                      answer='', final=True)]
        self.assertEqual({j['unit']: j['step'] for j in self.planner.select(10)}, dict(u='text', v='text', w='text'))

    def test_only_a_local_name_of_several_functions_has_targets_of_addresses(self):
        def symbol(name, value, binding=0):
            return SimpleNamespace(name=name, value=value, binding=binding, kind=2, section=1)
        image = SimpleNamespace(symtab=[symbol('__tcf_0', 0x100), symbol('__tcf_0', 0x200), symbol('helper', 0x300),
                                        symbol('both', 0x400), symbol('both', 0x500, binding=1)], plt={}, copy_objects={})
        config = SimpleNamespace(data={}, original=lambda name: 'program', root=Path('/absent'))
        snapshot = SimpleNamespace(corpus=SimpleNamespace(config=config))
        with patch.object(bulk.ELF, 'read', return_value=image), patch.object(bulk_listing, 'Original'), \
                patch.object(bulk, 'folder', return_value=Path('/absent')), patch.object(bulk_build, 'held', return_value={}):
            planner = bulk_work.Planner(snapshot)
        # A local name of one function keeps the rows it has.
        self.assertEqual(planner.locals, {('__tcf_0', 0x100), ('__tcf_0', 0x200), ('both', 0x400)})

    def test_rows_go_to_the_target_of_the_address(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        current = bulk_work.Round(SimpleNamespace(root=root), self.planner, dict(functions_exact=0, code_bytes_exact=0))
        job = next(j for j in self.planner.near() if j['unit'] == 'v')
        self.enterContext(patch.object(bulk_work, 'log'))
        with patch.object(bulk_work, 'judge', return_value=(False, '__tcf_0 80.0% to 80.0%', {
                '__tcf_0': dict(after=80., difference='-a\n+b')})):
            current.evaluate(0, job, 'FILE: v\n<<<<<<< SEARCH\nx\n=======\ny\n>>>>>>> REPLACE\n')
        self.assertEqual(list(self.planner.history), ['match:__tcf_0@200'])


class Parts(unittest.TestCase):
    """The blocks which a failure names."""
    TEXT = 'int f()\n{\n    return 1;\n}\nint g()\n{\n    return 2;\n}\nint h()\n{\n    return 3;\n}\n'

    def setUp(self):
        self.corpus = SimpleNamespace(text={'a.cpp': self.TEXT, 'a.h': 'int x;\n'}.get)
        self.f, self.g = dict(old='    return 1;\n', new='    return 10;\n'), dict(old='    return 2;\n', new='    return 20;\n')
        self.header = dict(old='int x;\n', new='int y;\n')

    def fault(self, changes, detail, bodies=lambda name: []):
        return bulk_parts.fault(self.corpus, changes, detail, bodies)

    def test_blocks_are_placed_where_they_occur_or_by_a_line_which_occurs_once(self):
        stale = dict(old='    return 2;\n    return 9;\n', new='')
        twice = dict(old='}\nint ', new='')
        nowhere = dict(old='}\n    return 9;\n', new='')
        where = bulk_parts.places(self.corpus, {'a.cpp': [self.f, stale, twice, nowhere]})
        names = {id(self.f): 'f', id(stale): 'stale', id(twice): 'twice'}
        # A text which occurs several times is placed at each place.
        self.assertEqual([(names[id(c)], file, first, last) for c, file, first, last in where],
                         [('f', 'a.cpp', 2, 2), ('stale', 'a.cpp', 6, 7), ('twice', 'a.cpp', 3, 4),
                          ('twice', 'a.cpp', 7, 8)])
        self.assertEqual(bulk_parts.inside(where, [('a.cpp', 4, 7)]), [stale, twice])
        self.assertEqual(bulk_parts.inside(where, [('a.cpp', 0, 3)]), [self.f, twice])

    def test_a_block_which_does_not_apply_and_a_refused_file_are_left_out(self):
        stale, twice = dict(old='return 9;', new=''), dict(old='return', new='')
        later = dict(old='    return 3;\n', new='')
        changes = {'a.cpp': [self.f, stale, twice, later], 'X.txt': [dict(old='', new='y')]}
        left = self.fault(changes, 'edit does not apply: X.txt; a.cpp: this SEARCH text occurs 0 times: return 9;')
        self.assertEqual(left, [stale, twice, changes['X.txt'][0]])
        self.assertEqual(bulk_parts.without(changes, left), {'a.cpp': [self.f, later]})

    def test_a_compile_error_leaves_out_the_blocks_of_its_file(self):
        changes = {'a.h': [self.header], 'a.cpp': [self.f, self.g]}
        self.assertEqual(self.fault(changes, 'does not compile: a.h:1: error: x | a.cpp:3: error: y'), [self.header])
        self.assertEqual(self.fault(changes, 'does not compile: b.h:1: error: x'), [])
        self.assertEqual(self.fault(changes, 'does not compile: '), [])

    def test_a_function_which_broke_leaves_out_the_blocks_nearest_to_it_in_its_file(self):
        changes = {'a.h': [self.header], 'a.cpp': [self.f, self.g]}
        bodies = dict(h=[('a.cpp', 8, 11)], g=[('a.cpp', 4, 7)], x=[('b.cpp', 1, 3)]).get
        self.assertEqual(self.fault(changes, 'breaks functions which matched: h', bodies), [self.g])
        self.assertEqual(self.fault(changes, 'breaks functions which matched: g', bodies), [self.g])
        both = dict(self.f, old='    return 1;\n}\nint g()\n{\n    return 2;\n')
        self.assertEqual(self.fault({'a.cpp': [both, self.g]}, 'breaks functions which matched: g', bodies),
                         [both, self.g])
        # A function without a body in the corpus or in a file without blocks names no block.
        self.assertEqual(self.fault(changes, 'breaks functions which matched: x, y', lambda name: bodies(name) or []), [])

    def test_other_verdicts_name_no_block(self):
        for detail in ('f 50.0% to 50.0%', 'no replacement in the reply', 'packet: x'):
            self.assertEqual(self.fault({'a.cpp': [self.f]}, detail), [])


class Mixed(unittest.TestCase):
    """A reply which failed as a whole is tried again without the part at fault. The rows say what each
    function got."""

    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        texts = {'a.cpp': Parts.TEXT, 'a.h': 'int x;\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/a.cpp', 'src/a.h'})
        self.planner = rules(corpus=corpus, snapshot=SimpleNamespace(units=dict(u=dict(name='src/a.cpp')), builds={}))
        self.round = bulk_work.Round(SimpleNamespace(root=root), self.planner, dict(functions_exact=0, code_bytes_exact=0))
        self.job = dict(kind='match', target='match:u', unit='u', step='text', value=1.,
                        functions=[(1., 'f', 1, 10, 50., 'sf'), (1., 'g', 2, 10, 60., 'sg')])
        self.enterContext(patch.object(bulk_work, 'log'))
        self.calls = []

    @staticmethod
    def reply(*blocks):
        return ''.join(f'FILE: {name}\n<<<<<<< SEARCH\n{old}=======\n{new}>>>>>>> REPLACE\n' for name, old, new in blocks)

    @staticmethod
    def tried(f, g):
        return dict(f=dict(after=f, difference='-a\n+b'), g=dict(after=g, difference='-c\n+d'))

    def evaluate(self, judge, *blocks, job=None):
        def counted(planner, job, changes, area):
            self.calls.append(changes)
            return judge({name: [c['old'] for c in rows] for name, rows in changes.items()})
        with patch.object(bulk_work, 'judge', side_effect=counted):
            self.round.evaluate(0, job or self.job, self.reply(*blocks))

    def accept(self):
        with patch.object(bulk, 'accept', return_value=([0], {})):
            self.round.accept()

    def rows(self):
        return {t.removeprefix('match:'): [(r['outcome'], r['judged']) for r in rows]
                for t, rows in self.planner.history.items()}

    def test_the_part_without_a_block_which_does_not_apply_is_accepted(self):
        def judge(old):
            if '    return 2;\n    return 9;\n' in old['a.cpp']:
                raise ReconError('edit does not apply: a.cpp: this SEARCH text occurs 0 times: return 2;')
            return True, 'f 50.0% to 100.0%, g 60.0% to 60.0%', self.tried(100., 60.)
        self.evaluate(judge, ('a.cpp', '    return 1;\n', '    return 10;\n'),
                      ('a.cpp', '    return 2;\n    return 9;\n', '    return 20;\n'))
        self.assertEqual(len(self.calls), 2)
        self.accept()
        _, item, *_ = self.round.proposals[0]
        self.assertEqual(item['changes'], {'a.cpp': [dict(old='    return 1;\n', new='    return 10;\n')]})
        # The function whose own block did not apply learns that, and its first step is repeated.
        self.assertEqual(self.rows(), dict(f=[('f 50.0% to 100.0%. The reply was accepted.', True)],
                                           g=[('edit does not apply: a.cpp: this SEARCH text occurs 0 times: return 2;',
                                               False)]))
        self.assertEqual(self.planner.step('match:g', 'sg'), 'text')

    def test_the_blocks_nearest_to_a_function_which_broke_are_left_out(self):
        def judge(old):
            if '    return 2;\n' in old['a.cpp']:
                return False, 'breaks functions which matched: h', self.tried(100., 70.)
            return True, 'f 50.0% to 100.0%, g 60.0% to 60.0%', self.tried(100., 60.)
        self.evaluate(judge, ('a.cpp', '    return 1;\n', '    return 10;\n'), ('a.cpp', '    return 2;\n', '    return 20;\n'))
        self.accept()
        # The function whose block broke the other keeps the result of the trial which held its block.
        self.assertEqual(self.rows(), dict(f=[('f 50.0% to 100.0%. The reply was accepted.', True)],
                                           g=[('g 60.0% to 70.0%. breaks functions which matched: h', True)]))
        self.assertEqual(self.planner.history['match:g'][0]['after'], 70.)
        self.assertEqual(self.planner.step('match:g', 'sg'), 'informed')

    def test_the_part_must_still_be_better_and_its_functions_get_its_results(self):
        def judge(old):
            if 'a.h' in old:
                return False, 'does not compile: a.h:1: error: x'
            return False, 'f 50.0% to 50.0%, g 60.0% to 60.0%', self.tried(50., 60.)
        self.evaluate(judge, ('a.h', 'int x;\n', 'int y;\n'), ('a.cpp', '    return 1;\n', '    return 10;\n'))
        self.assertEqual((len(self.calls), self.round.proposals), (2, []))
        verdict = 'The functions of the file together did not get better.'
        self.assertEqual(self.rows(), dict(f=[(f'f 50.0% to 50.0%. {verdict}', True)],
                                           g=[(f'g 60.0% to 60.0%. {verdict}', True)]))

    def test_a_reply_gets_at_most_three_more_trials(self):
        def judge(old):
            return False, f'does not compile: {sorted(old)[0]}:1: error: x'
        self.evaluate(judge, *((f'{n}.cpp', 'x\n', 'y\n') for n in 'abcde'))
        self.assertEqual([sorted(c) for c in self.calls], [['a.cpp', 'b.cpp', 'c.cpp', 'd.cpp', 'e.cpp'],
                                                           ['b.cpp', 'c.cpp', 'd.cpp', 'e.cpp'], ['c.cpp', 'd.cpp', 'e.cpp'],
                                                           ['d.cpp', 'e.cpp']])
        # No trial scored a function, so its row says what the reply as sent did.
        self.assertEqual(self.rows()['f'], [('does not compile: a.cpp:1: error: x', False)])

    def test_a_trial_which_failed_after_blocks_were_left_out_gives_no_row(self):
        def judge(old):
            if len(old['a.cpp']) == 2:
                return False, 'breaks functions which matched: h', self.tried(80., 70.)
            return False, 'does not compile: a.cpp:3: error: a fault of the part'
        self.evaluate(judge, ('a.cpp', '    return 1;\n', '    return 10;\n'), ('a.cpp', '    return 2;\n', '    return 20;\n'))
        self.assertEqual(len(self.calls), 2)
        # The reply as sent compiled, so each function keeps its own result.
        self.assertEqual(self.rows(), dict(f=[('f 50.0% to 80.0%. breaks functions which matched: h', True)],
                                           g=[('g 60.0% to 70.0%. breaks functions which matched: h', True)]))
        self.assertEqual(self.planner.step('match:f', 'sf'), 'informed')

    def test_a_block_belongs_to_each_function_which_holds_its_text(self):
        texts = {'a.cpp': 'int f()\n{\n    return 1;\n}\nint g()\n{\n    x();\n    return 2;\n}\n'
                          'int h()\n{\n    x();\n    return 3;\n}\n'}
        self.planner.corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/a.cpp'})

        def judge(old):
            if '    x();\n' in old['a.cpp']:
                raise ReconError('edit does not apply: a.cpp: this SEARCH text occurs 2 times: x();')
            return True, 'f 50.0% to 100.0%, g 60.0% to 60.0%', self.tried(100., 60.)
        self.evaluate(judge, ('a.cpp', '    return 1;\n', '    return 10;\n'), ('a.cpp', '    return 2;\n', '    return 20;\n'),
                      ('a.cpp', '    x();\n', '    y();\n'))
        self.accept()
        # The trial without a block of g says nothing about g.
        self.assertEqual(self.rows(), dict(f=[('f 50.0% to 100.0%. The reply was accepted.', True)],
                                           g=[('edit does not apply: a.cpp: this SEARCH text occurs 2 times: x();',
                                               False)]))
        self.assertEqual(self.planner.step('match:g', 'sg'), 'text')

    def test_a_block_which_cannot_be_placed_may_belong_to_a_function_without_a_placed_block(self):
        def judge(old):
            if '}\n    return 9;\n' in old['a.cpp']:
                raise ReconError('edit does not apply: a.cpp: this SEARCH text occurs 0 times: }')
            return True, 'f 50.0% to 100.0%, g 60.0% to 60.0%', self.tried(100., 60.)
        self.evaluate(judge, ('a.cpp', '    return 1;\n', '    return 10;\n'), ('a.cpp', '}\n    return 9;\n', ''))
        self.accept()
        self.assertEqual(self.rows(), dict(f=[('f 50.0% to 100.0%. The reply was accepted.', True)],
                                           g=[('edit does not apply: a.cpp: this SEARCH text occurs 0 times: }', False)]))

    def test_the_blocks_which_the_rules_refuse_are_left_out_and_the_rest_passes_them_again(self):
        texts = {'a.cpp': Parts.TEXT}
        self.planner.corpus = self.planner.snapshot.corpus = SimpleNamespace(
            text=texts.get, closure=lambda name, overlay=None: {'src/a.cpp'})
        checked = []

        def judge(planner, job, changes, area):
            checked.append(sum(map(len, changes.values())))
            if refusal := bulk_rules.added(planner.snapshot, changes, [job['unit']]):
                return False, refusal
            return True, 'g 60.0% to 70.0%', dict(g=dict(after=70., difference='-c\n+d'))
        reply = self.reply(('a.cpp', '    return 1;\n', '    __asm__("nop");\n    return 1;\n'),
                           ('a.cpp', '    return 2;\n', '    return 20;\n'))
        with patch.object(bulk_work, 'judge', side_effect=judge):
            self.round.evaluate(0, self.job, reply)
        self.assertEqual(checked, [2, 1])
        self.accept()
        _, item, *_ = self.round.proposals[0]
        self.assertEqual(item['changes'], {'a.cpp': [dict(old='    return 2;\n', new='    return 20;\n')]})
        # The function of the refused block learns the rule, unjudged, and its next request repeats the step.
        refusal = 'rule: inline assembler `__asm__` at a.cpp:3'
        self.assertEqual(self.rows(), dict(f=[(refusal, False)], g=[('g 60.0% to 70.0%. The reply was accepted.', True)]))
        self.assertEqual(self.planner.step('match:f', 'sf'), 'text')
        shown = Earlier('test_a_repeated_first_request_shows_the_failed_reply_and_asks_for_another_approach')
        shown.setUp()
        self.addCleanup(shown.doCleanups)
        shown.planner.history = {'match:f': self.planner.history['match:f']}
        self.assertIn('Earlier reply 1 to this task was rejected: '+refusal,
                      shown.planner.prompt(dict(shown.job, step='text')))

    def test_a_rule_which_names_no_block_ends_the_trials(self):
        def judge(old):
            return False, 'rule: Kit::extra (_ZN3Kit5extraEv) at a.cpp:14 is no function of the original'
        self.planner.snapshot.corpus = SimpleNamespace(text={'a.cpp': Parts.TEXT}.get,
                                                       closure=lambda name, overlay=None: {'src/a.cpp'})
        self.evaluate(judge, ('a.cpp', '    return 1;\n', '    return 10;\n'), ('a.cpp', '    return 2;\n', '    return 20;\n'))
        self.assertEqual(len(self.calls), 1)
        self.assertEqual(self.rows()['f'], [(judge(None)[1], False)])

    def test_no_trial_without_blocks_and_none_for_build_jobs(self):
        self.evaluate(lambda old: (False, 'does not compile: a.cpp:3: error: x'), ('a.cpp', '    return 1;\n', 'x\n'))
        build = dict(kind='build', target='build:a.cpp', name='a.cpp', stamp='s', units=['u'], value=1.)

        def refused(old):
            raise ReconError('edit does not apply: a.h: this SEARCH text occurs 0 times: int z;')
        self.evaluate(refused, ('a.h', 'int z;\n', ''), ('a.cpp', '    return 1;\n', 'x\n'), job=build)
        self.assertEqual(len(self.calls), 2)


class Earlier(unittest.TestCase):
    """What a request shows of the rows of its state."""

    def setUp(self):
        texts = {'a.cpp': 'void f()\n{\n}\nvoid g()\n{\n}\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/a.cpp'},
                                 config=SimpleNamespace(root=Path('/absent'), data={}))
        self.planner = rules(corpus=corpus, original=SimpleNamespace(listing=lambda address, size: ['movl $0x1, %eax']),
                             snapshot=SimpleNamespace(units=dict(u=dict(name='src/a.cpp')),
                                                      builds=dict(u=dict(folder=Path('u')))))
        self.job = dict(kind='match', unit='u', functions=[(1., 'f', 1, 10, 50., 'sf'), (1., 'g', 2, 10, 60., 'sg')])
        image = SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, section=1) for n in 'fg'])
        self.enterContext(patch.object(bulk_work.ELF, 'read', return_value=image))
        self.enterContext(patch.object(bulk_listing, 'candidate', return_value=['movl $0x2, %eax']))

    def test_an_informed_request_shows_the_try_and_its_listing_in_place_of_a_new_approach(self):
        for name in 'fg':
            self.planner.note('match:'+name, 's'+name, f'{name} 50.0% to 50.0%. No better.', 'REPLY A', step='text',
                              judged=True, after=50., difference='-movl $0x1, %eax\n+movl $0x3, %eax')
        text = self.planner.prompt(dict(self.job, step='informed'))
        self.assertEqual(text.count('REPLY A'), 1)
        self.assertEqual(text.count('+movl $0x3, %eax'), 2)
        self.assertIn('Earlier reply 1 was tried: f 50.0% to 50.0%. No better.\nWith it this function compiled', text)
        self.assertNotIn('Take a different approach.', text)

    def test_a_session_is_shown_every_judged_try_of_the_state_and_a_newer_rejection(self):
        for n, step in enumerate(('text', 'informed'), 1):
            self.planner.note('match:f', 'sf', f'f 50.0% to {50+n}.0%. No better.', f'REPLY {n}', step=step,
                              judged=True, after=50.+n, difference=f'-movl $0x1, %eax\n+movl ${n}, %eax')
        self.planner.note('match:f', 'sf', 'rule: inline assembler `asm` at a.cpp:2', 'REPLY 3', step='informed',
                          judged=False)
        text = self.planner.prompt(dict(self.job, step='session'))
        for n in (1, 2):
            self.assertIn(f'Earlier reply {n} was tried: f 50.0% to {50+n}.0%. No better.\nWith it', text)
            self.assertIn(f'+movl ${n}, %eax', text)
        self.assertIn('Earlier reply 3 to this task was rejected: rule: inline assembler', text)
        self.assertNotIn('Take a different approach.', text)

    def test_a_repeated_first_request_shows_the_failed_reply_and_asks_for_another_approach(self):
        self.planner.note('match:f', 'sf', 'edit does not apply: a.cpp', 'REPLY B', step='text', judged=False)
        text = self.planner.prompt(dict(self.job, step='text'))
        self.assertIn('Earlier reply 1 to this task was rejected: edit does not apply: a.cpp', text)
        self.assertIn('\nEarlier reply 1:\nREPLY B\nTake a different approach.\n', text)
        self.assertNotIn('With it this function compiled', text)


class Absent(unittest.TestCase):
    """The judge finds a global or weak name only among the global and weak names of the original."""

    @staticmethod
    def symbol(name, binding=1, section=1, kind=1, value=0, size=0):
        return SimpleNamespace(name=name, binding=binding, section=section, kind=kind, value=value, size=size)

    def test_functions_which_use_a_name_the_original_does_not_hold(self):
        s = self.symbol
        original = SimpleNamespace(symtab=[s('held'), s('weak', binding=2), s('__dso_handle', binding=0),
                                           s('declared', section=0)], plt={0x100: 'puts'}, copy_objects={'stderr': {}})
        names = bulk_plan.Names(original)
        targets = dict(held=s('held', section=0), gone=s('gone', section=0), dso=s('__dso_handle', section=0),
                       puts=s('puts', section=0), stderr=s('stderr', section=0), declared=s('declared', section=0),
                       section=s('', binding=0, kind=3), static=s('counter', binding=0, section=3))
        places = dict(held=2, gone=3, dso=12, puts=13, stderr=14, declared=15, section=16, static=17)
        candidate = SimpleNamespace(
            symtab=[s('f', kind=2, value=0, size=10), s('f2', kind=2, value=0, size=10), s('g', kind=2, value=10, size=10)],
            relocations={1: [SimpleNamespace(offset=places[k], symbol=v) for k, v in targets.items()]})
        self.assertEqual(names.functions(candidate), dict(f={'gone'}, f2={'gone'}, g={'__dso_handle', 'declared'}))
        self.assertEqual([names.kind(n) for n in ('gone', '__dso_handle')], ['absent', 'local'])

    def test_a_function_with_such_a_name_is_not_offered(self):
        rows = [['f', 1, 50, 'different', 90], ['g', 2, 50, 'different', 80], ['h', 3, 50, 'different', 70],
                ['i', 4, 50, 'different', 60]]
        planner = rules(snapshot=SimpleNamespace(scores=dict(u=rows), units=dict(u=dict(origin='reference')), exact={}),
                        _absent=dict(u=dict(f=frozenset({'gone'}), h=frozenset({'__dso_handle'}),
                                            i=frozenset({'__dso_handle', 'gone'}))))
        planner.names.local = {'__dso_handle'}
        # A name which the original holds as a local symbol can still be proved or made local.
        self.assertEqual(sorted(r[1] for j in planner.near() for r in j['functions']), ['g', 'h'])


class Plan(unittest.TestCase):
    """The plan of the stage sends nothing and writes nothing."""

    def planner(self, tiers=None):
        rows = [['f', 1, 50, 'different', 50], ['g', 2, 60, 'different', 60], ['h', 3, 70, 'different', 35],
                ['i', 4, 80, 'different', 15], ['j', 5, 90, 'different', 70], ['k', 6, 100, 'different', 20],
                ['l', 7, 40, 'different', 45]]
        snapshot = SimpleNamespace(scores=dict(u=rows), units=dict(u=dict(origin='reference', name='src/a.cpp', record='33:1')),
                                   exact={}, builds=dict(u=dict(status='ok')), stale=0)
        planner = rules(snapshot=snapshot, tiers=tiers, _absent=dict(u=dict(
            j=frozenset({'gone'}), k=frozenset({'gone', '__dso_handle'}), l=frozenset({'__dso_handle'}))))
        planner.names.local = {'__dso_handle'}
        planner.prune = planner.shown = lambda job: job
        return planner

    def test_requests_follow_the_steps(self):
        self.assertEqual(bulk_plan.requests(self.planner()), {'match small informed': 1, 'match small text': 1})
        self.assertEqual(bulk_plan.requests(self.planner(dict(TIERS, small=dict(TIERS['small'], sessions=['agent'])))),
                         {'match small informed': 1, 'match small session': 1, 'match small text': 1})

    def test_the_stock_by_band_and_the_names_which_block_functions(self):
        planner = self.planner()
        # f, g and h are offered; i lies in the same bands as h, j, k and l are blocked or local.
        stock = bulk_plan.bands(planner)
        self.assertEqual(stock, {'1-64 40-60': dict(functions=2, bytes=90, offered=2, offered_bytes=90),
                                 '1-64 60-80': dict(functions=1, bytes=60, offered=1, offered_bytes=60),
                                 '65-256 0-40': dict(functions=3, bytes=250, offered=2, offered_bytes=150),
                                 '65-256 60-80': dict(functions=1, bytes=90, offered=0, offered_bytes=0)})
        self.assertEqual(bulk_plan.left_out(planner), {'name which the original does not hold': dict(functions=2,
                                                                                                     bytes=190)})
        census = bulk_plan.census(planner)
        # Only a name which the original does not hold blocks a function. Local ones are counted apart.
        self.assertEqual((census['functions'], census['bytes'], census['offered'], census['local']),
                         (2, 190, dict(functions=2, bytes=190), dict(functions=1, bytes=40,
                                                                     offered=dict(functions=1, bytes=40))))
        self.assertEqual(census['largest'], [
            dict(name='gone', kind='absent', functions=2, bytes=190, offered=2, alone=1),
            dict(name='__dso_handle', kind='local', functions=2, bytes=140, offered=2, alone=1)])

    def test_the_plan_names_the_jobs_which_a_pass_selects_from(self):
        planner = self.planner()
        with patch.object(bulk_plan, 'Measured', return_value=planner.snapshot), \
                patch.object(bulk_work, 'Planner', return_value=planner):
            report = bulk_plan.report(SimpleNamespace())
        self.assertEqual(report['selectable'], {'match small text': 1})
        self.assertEqual(report['requests'], {'match small informed': 1, 'match small text': 1})

    def test_the_plan_leaves_the_rows_of_the_stage_as_they_are(self):
        planner = self.planner()
        # The planner of a pass writes its rows to the file of the stage.
        path = planner.path = Path(self.enterContext(tempfile.TemporaryDirectory()))/'attempts.json'
        atomic_json(path, {'match:x': [dict(stamp='s', outcome='kept', answer='')]})
        saved = path.read_bytes()
        with patch.object(bulk_plan, 'Measured', return_value=planner.snapshot), \
                patch.object(bulk_work, 'Planner', return_value=planner):
            report = bulk_plan.report(SimpleNamespace())
        self.assertEqual(report['requests'], {'match small informed': 1, 'match small text': 1})
        self.assertEqual(path.read_bytes(), saved)

    KIT = sorted(bulk.remote.KITS)[0]

    def cache(self):
        """A tree, its objects and their scores as a pass of the stage writes them. Game/C.cpp has no source."""
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        for name, text in {'ref/Code/BF2/Game/A.cpp': 'int a;\n', 'ref/Code/BF2/Game/B.cpp': 'int b;\n',
                           'src/Platform/X87Compat.h': '', 'program': 'original', f'toolchains/{self.KIT}/lock': 'l',
                           f'toolchains/{self.KIT}/expect.toml': 'e',
                           f'targets/{bulk.PROGRAM}/build.json': '{"units": {}}'}.items():
            (root/name).parent.mkdir(parents=True, exist_ok=True)
            (root/name).write_text(text)
        options = dict(kit=self.KIT, compiler='g++', options=[], includes=['src'])
        units = {'33:1': dict(source='Game/A.cpp', set='cpp'), '33:2': dict(source='Game/B.cpp', set='cpp'),
                 '33:3': dict(source='Game/C.cpp', set='cpp')}
        pool = SimpleNamespace(map=lambda function, items, chunksize=1: list(map(function, items)))
        image = SimpleNamespace(symtab=[], plt={}, copy_objects={}, relocations={})
        for target in (patch.object(bulk, 'profile', return_value=dict(sets=dict(cpp=options), units=units)),
                       patch.object(bulk, '_support', return_value={}),
                       patch.object(bulk, '_processes', side_effect=lambda original=None: contextlib.nullcontext(pool)),
                       patch.object(bulk.ELF, 'read', return_value=image)):
            self.enterContext(target)
        config = SimpleNamespace(root=root, data=dict(reference=dict(commit='c'), tiers=TIERS),
                                 original=lambda name: root/'program')

        def exchange(config, kit, request, sources, work):
            (work/'unit.o').write_bytes(b'object')
            return dict(returncode=0, stdout='', stderr='')

        def judged(item):
            path, record, stamp = item
            rows = [[f'f{record}', 0x100*record, 50, 'exact' if record == 1 else 'different', 100. if record == 1 else 30.]]
            atomic_json(Path(path).with_name('score.json'), dict(stamp=stamp, rows=rows))
            return rows
        corpus = bulk.Corpus(config)
        with patch.object(bulk_console.auto_console_inventory, 'inventory', return_value={}), \
                patch.object(bulk.remote, 'exchange', exchange), patch.object(bulk, '_score', judged):
            corpus.refresh()
            found = corpus.units()
            scores = bulk.score(corpus, found, bulk.compile_all(corpus, found))
        return config, scores

    def measured(self, config, read=None):
        """The reading of the plan. The build host, the judge and the module generator refuse every request."""
        before = {p: p.read_bytes() for p in config.root.rglob('*') if p.is_file()}
        with patch.object(bulk_console.auto_console_inventory, 'inventory', side_effect=AssertionError('generated')), \
                patch.object(bulk.remote, 'exchange', side_effect=AssertionError('compiled')), \
                patch.object(bulk, '_score', side_effect=AssertionError('judged')), \
                patch.object(bulk, '_processes', side_effect=AssertionError('judged')):
            result = (read or bulk_plan.Measured)(config)
        self.assertEqual({p: p.read_bytes() for p in config.root.rglob('*') if p.is_file()}, before)
        return result

    def test_a_score_of_a_judge_host_counts_only_with_the_code_which_carried_its_rows(self):
        from recon import judge_hosts
        config, scores = self.cache()
        work = bulk.folder(config, 'objects')/'reference-33-1'
        saved = json.loads((work/'score.json').read_text())
        atomic_json(work/'score.json', dict(saved, host=judge_hosts.transport()))
        self.assertEqual((self.measured(config).scores, self.measured(config).stale), (scores, 0))
        atomic_json(work/'score.json', dict(saved, host='0'*64))
        measured = self.measured(config)
        self.assertEqual((sorted(measured.scores), measured.stale), (['reference:33:2'], 1))

    def test_the_plan_reads_only_scores_of_the_objects_which_the_cache_holds(self):
        config, scores = self.cache()
        measured = self.measured(config)
        self.assertEqual(sorted(scores), ['reference:33:1', 'reference:33:2'])
        self.assertEqual((measured.scores, measured.exact, measured.stale), (scores, {0x100: 50}, 0))
        self.assertEqual(measured.builds['reference:33:3'], dict(status='absent', folder=None))
        # A score which another object left is not read.
        work = bulk.folder(config, 'objects')/'reference-33-2'
        atomic_json(work/'score.json', dict(json.loads((work/'score.json').read_text()), stamp='old'))
        measured = self.measured(config)
        self.assertEqual((sorted(measured.scores), measured.stale), (['reference:33:1'], 1))
        # The whole plan compiles, judges, generates and writes nothing.
        with patch.object(bulk_listing, 'Original'), patch.object(bulk_build, 'held', return_value={}):
            report = self.measured(config, bulk_plan.report)
        self.assertEqual({k: report[k] for k in ('units', 'scored', 'stale', 'selectable', 'requests')},
                         dict(units=3, scored=1, stale=1, selectable={}, requests={}))

    def test_the_plan_reads_no_row_which_its_inputs_left_stale(self):
        config, scores = self.cache()
        statuses = dict.fromkeys(scores, 'stale')
        # Another rule of the score, another kit, another judge and another tree, each as the stage stamps it.
        with patch.object(bulk, 'SCORING', bulk.SCORING+1):
            measured = self.measured(config)
        self.assertEqual((measured.scores, measured.stale), ({}, 2))
        lock = config.root/f'toolchains/{self.KIT}/lock'
        lock.write_text('other')
        measured = self.measured(config)
        self.assertEqual(({k: r['status'] for k, r in measured.builds.items()}, measured.scores, measured.stale),
                         (dict(statuses, **{'reference:33:3': 'absent'}), {}, 2))
        lock.write_text('l')
        self.assertEqual(self.measured(config).scores, scores)
        # The generated modules belong to the judge, and the tree to its modules.
        with patch.object(bulk.build, 'judge_hash', return_value='other'):
            measured = self.measured(config)
        self.assertEqual((measured.scores, measured.stale), ({}, 3))
        edit = config.root/bulk.RESULTS/'edits/Game/A.cpp.json'
        edit.parent.mkdir(parents=True)
        edit.write_text(json.dumps(dict(version=1, edits=[dict(old='a', new='b')])))
        measured = self.measured(config)
        self.assertEqual((measured.scores, measured.stale), ({}, 3))

    def test_a_changed_judge_scores_every_object_again(self):
        config, scores = self.cache()
        judged = []

        def again(item):
            judged.append(item[1])
            atomic_json(Path(item[0]).with_name('score.json'), dict(stamp=item[2], rows=[]))
            return []
        corpus = bulk.Corpus(config)
        with patch.object(bulk_console.auto_console_inventory, 'inventory', return_value={}), \
                patch.object(bulk.remote, 'exchange', side_effect=AssertionError('compiled')), \
                patch.object(bulk, '_score', again):
            corpus.refresh()
            found = corpus.units()
            builds = bulk.compile_all(corpus, found)
            self.assertEqual((bulk.score(corpus, found, builds), judged), (scores, []))
            # Any changed source of the judge is another judge; the saved scores answer only their own.
            source = Path(build.__file__).resolve().parent.parent/'match'/'function.py'
            real = build.file_hash
            with patch.object(build, 'file_hash', side_effect=lambda p: 'changed' if p == source else real(p)):
                self.assertEqual(bulk.score(corpus, found, builds), {k: [] for k in scores})
        self.assertEqual(sorted(judged), [1, 2])

    def test_the_command_prints_the_plan_only_for_the_bulk_stage(self):
        config = SimpleNamespace(root=Path('/absent'))
        with patch.object(cli, 'Config', return_value=config), patch.object(cli, 'print') as shown, \
                patch.object(bulk_plan, 'report', return_value=dict(jobs={})) as report:
            self.assertEqual(cli.main(['auto', 'bulk', '--plan']), 0)
            report.assert_called_once_with(config)
            self.assertIn('"jobs"', shown.call_args[0][0])
            for args in (['status', '--plan'], ['bulk', '--plan', '--apply'], ['bulk', '--plan', '--sessions', 'm', '1'],
                         ['bulk', '--sessions', 'm', '1', '--apply']):
                self.assertEqual(cli.main(['auto']+args), 2)
            report.assert_called_once_with(config)


class Proof(unittest.TestCase):
    """Both judges on one small object: a function reads eight bytes of data, a second one follows it."""

    def score(self, size=None, **kinds):
        program, candidate, _ = data_pair(**kinds)
        if size is not None:
            index = next(n for n, s in enumerate(candidate.symbols) if s[0] == 'object')
            candidate.symbols[index] = (*candidate.symbols[index][:2], size, *candidate.symbols[index][3:])
        self.images = ELF(program.build()), ELF(candidate.build())
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        (root/'program').write_bytes(program.build())
        (root/'unit.o').write_bytes(candidate.build())
        self.enterContext(patch.multiple(bulk_rows, _original=None, _names=None, _measurement=None))
        bulk_rows.load(root/'program')
        rows = bulk._score((root/'unit.o', 1, 'stamp'))
        self.assertEqual(json.loads((root/'score.json').read_bytes()), dict(stamp='stamp', rows=rows))
        return {r[0]: r[3:] for r in rows}

    def test_data_which_only_the_unit_judge_can_place_makes_the_function_exact(self):
        for kinds in (dict(bss=True, named=True), dict(bss=True, named=True, common=True), dict(bss=True),
                      dict(writable=True)):
            with self.subTest(kinds=kinds):
                scores = self.score(**kinds)
                self.assertEqual(Judge(*self.images, 1).compare('read')['state'], 'unverified')
                rows = [c['function'] for c in compare_unit(*self.images, file_record=1)[0]['checks'] if c.get('function')]
                self.assertEqual({r['name']: r['state'] for r in rows}, dict(read='exact', tail='exact'))
                self.assertEqual(scores, dict(read=['exact', 100.0], tail=['exact', 100.0]))

    def test_a_difference_found_by_the_function_judge_stays(self):
        scores = self.score(bss=True, named=True, wrong=True)
        self.assertEqual((scores['read'][0], scores['tail']), ('different', ['exact', 100.0]))

    def test_an_object_of_another_size_proves_nothing(self):
        self.assertEqual(self.score(size=4, bss=True, named=True)['read'], ['unverified', 100.0])
        self.assertEqual(Judge(*self.images, 1).compare('read')['reason'], 'uninitialised data: requires unit verification')

    def test_the_unit_judge_runs_only_for_a_function_which_waits_for_it(self):
        with patch('match.unit.run_unit') as run:
            self.assertEqual(self.score(), dict(read=['exact', 100.0], tail=['exact', 100.0]))
        run.assert_not_called()

    def test_an_object_which_the_unit_judge_cannot_use_proves_nothing(self):
        with patch('match.unit.run_unit', side_effect=Unusable('bound')):
            self.assertEqual(self.score(bss=True, named=True)['read'], ['unverified', 100.0])

    def test_only_an_exact_function_row_of_the_same_name_and_address_is_a_proof(self):
        def row(name, address, state='exact'):
            return dict(function=dict(name=name, state=state, original=dict(address=address)))
        for check, expected in ((row('read', 0x1000), 'exact'), (row('read', 0x1008), 'unverified'),
                                (row('tail', 0x1000), 'unverified'), (row('read', 0x1000, 'unverified'), 'unverified'),
                                (dict(name='read', state='exact'), 'unverified'),
                                (dict(function=dict(name='read', state='exact')), 'unverified')):
            with self.subTest(check=check), \
                    patch('match.unit.run_unit', return_value=(None, dict(checks=[], header_copies=[check]), 1)):
                self.assertEqual(self.score(bss=True, named=True)['read'][0], expected)


class BuildJobs(unittest.TestCase):
    """Files which do not compile: what they hold back, where their errors are and when a reply got past them."""

    # Output of the corpus compilers: g++ 3.3.6 and gcc 4.2.4 write a column for some messages.
    GXX = ('Game/Main/BF2Engine.cpp:77:26: thread: No such file or directory\n'
           'Game/Main/BF2Engine.cpp:78:26: chrono: No such file or directory\n'
           "Game/Main/BF2Engine.cpp: In member function `bool \n   dice::hfe::BF2Engine::mainLoop()':\n"
           "Game/Main/BF2Engine.cpp:2204: error: no class template named `this_thread' in `\n   std'\n"
           "Game/Main/BF2Engine.cpp:2204: error: no class template named `chrono' in `std'\n")
    GCC = ('External/GameSpy/common/gsPlatformUtil.c:14:32: error: linux/gsUtilLinux.c: No such file or directory\n'
           'In file included from External/GameSpy/common/gsPlatformThread.c:17:\n'
           "External/GameSpy/common/linux/gsThreadLinux.c: In function 'gsiInterlockedIncrement':\n"
           "External/GameSpy/common/linux/gsThreadLinux.c:26: error: '__ATOMIC_SEQ_CST' undeclared (first use in "
           'this function)\n')
    TEXT = 'int f()\n{\n    auto x = 1;\n    return x;\n}\nint g()\n{\n    auto y = 2;\n    return y;\n}\n'
    BEFORE = ("a.cpp:3: error: ISO C++ forbids declaration of `x' with no type\n"
              "a.cpp:8: error: ISO C++ forbids declaration of `y' with no type\n")

    def test_messages_with_and_without_a_column_are_errors(self):
        self.assertEqual(bulk_work.errors(self.GXX), [
            ('Game/Main/BF2Engine.cpp', 77, 'thread: No such file or directory'),
            ('Game/Main/BF2Engine.cpp', 78, 'chrono: No such file or directory'),
            ('Game/Main/BF2Engine.cpp', 2204, "error: no class template named `this_thread' in ` std'"),
            ('Game/Main/BF2Engine.cpp', 2204, "error: no class template named `chrono' in `std'")])
        self.assertEqual(bulk_work.errors(self.GCC), [
            ('External/GameSpy/common/gsPlatformUtil.c', 14, 'error: linux/gsUtilLinux.c: No such file or directory'),
            ('External/GameSpy/common/linux/gsThreadLinux.c', 26,
             "error: '__ATOMIC_SEQ_CST' undeclared (first use in this function)")])

    def test_a_record_holds_back_what_no_unit_emits_and_shares_it_with_failing_candidates(self):
        def row(address, size, record=None, candidates=(), weak=False):
            index = int(record[3:]) if record else ''
            return dict(address=address, size=size, symbol_table=33, unit_table=33 if record and not weak else '',
                        unit_index='' if weak else index, emitted_index=index if weak else '',
                        unit_candidates=json.dumps([dict(table=33, index=int(c[3:]), file='x') for c in candidates])
                        if candidates else '')
        rows = [row(16, 100, '33:1'), row(16, 100, '33:1'), row(32, 40, candidates=['33:1', '33:2']),
                row(48, 30, candidates=['33:1', '33:3']), row(64, 8, '33:4', weak=True), row(80, 500, '33:1'),
                row(96, 3, candidates=['33:1', '33:3', '33:5', '33:6']), row(112, 0, '33:1'), row(128, 50, '33:2')]
        snapshot = SimpleNamespace(units=dict(a=dict(record='33:1'), b=dict(record='33:2')),
                                   builds=dict(a=dict(status='failed'), b=dict(status='ok')),
                                   scores=dict(b=[['h', 80, 500, 'exact', 100]]))
        with patch.object(bulk_build, 'derive', return_value=(rows, [], {})):
            self.assertEqual(dict(bulk_build.held(None, snapshot)), {'33:1': 155, '33:3': 15, '33:4': 8})

    def test_a_compiling_module_leaves_to_the_failing_reference_source_of_its_record_what_it_holds_back(self):
        rows = [dict(address=16, size=100, symbol_table=33, unit_table=33, unit_index=1, emitted_index='',
                     unit_candidates=''),
                dict(address=32, size=40, symbol_table=33, unit_table='', unit_index='', emitted_index='',
                     unit_candidates=json.dumps([dict(table=33, index=n, file='x') for n in (1, 2)]))]
        units = {'console:33:1': dict(record='33:1'), 'reference:33:1': dict(record='33:1'),
                 'console:33:2': dict(record='33:2'), 'reference:33:2': dict(record='33:2')}
        for failed, expected in (('reference:33:1', {'33:1': 140}), (None, {})):
            with self.subTest(failed=failed):
                snapshot = SimpleNamespace(units=units, scores={}, builds={
                    k: dict(status='failed' if k == failed else 'ok') for k in units})
                with patch.object(bulk_build, 'derive', return_value=(rows, [], {})):
                    self.assertEqual(dict(bulk_build.held(None, snapshot)), expected)

    def planner(self, weights, history=None):
        texts = {'a.cpp': self.TEXT, 'c.cpp': 'int c;\n'}
        planner = bulk_work.Planner.__new__(bulk_work.Planner)
        planner.__dict__.update(history=history or {}, weights=weights,
                                corpus=SimpleNamespace(text=texts.get, printed={}), snapshot=SimpleNamespace(
                                    units=dict(a=dict(record='33:1', origin='reference', name='src/a.cpp'),
                                               c=dict(record='33:3', origin='reference', name='src/c.cpp')),
                                    builds=dict(a=dict(status='failed', errors=self.BEFORE),
                                                c=dict(status='failed', errors='c.cpp:1: error: x\n'))))
        # Every request of these files shows the whole functions of their errors.
        planner.holds = lambda job: True
        return planner

    def test_a_build_job_weighs_what_it_holds_back_and_a_unit_which_holds_nothing_has_none(self):
        planner = self.planner({'33:1': 155})
        job, = bulk_work.Planner.blockers(planner)
        self.assertEqual((job['name'], job['units'], job['held']), ('a.cpp', ['a'], 155))
        self.assertEqual(job['stamp'], digest([self.TEXT, 'build', bulk_build.RULE]))
        # Without measured build tries a build job expects nothing. It gains what they gained, at most what it
        # holds back.
        self.assertEqual((job['expected'], job['value']), (0, 0))
        for gain, expected in ((40, 40), (1000, 155)):
            planner.model = bulk_yield.Model([dict(size=None, state='first', step='build', route=None, judged=True,
                                                   gain=gain)])
            job, = bulk_work.Planner.blockers(planner)
            self.assertAlmostEqual(job['expected'], expected)

    def test_a_target_which_the_earlier_rule_closed_is_offered_once_more(self):
        old = [dict(stamp=digest([self.TEXT, 'build']), outcome='0 of 1 files progressed.', answer='')]*3
        match = [dict(stamp='m', outcome='no better', answer='')]
        history = {'build:a.cpp': list(old), 'match:f': list(match)}
        planner = self.planner({'33:1': 155}, history)
        job, = bulk_work.Planner.blockers(planner)
        for _ in range(bulk_work.BUILD_ATTEMPTS):
            self.assertEqual(len(bulk_work.Planner.blockers(planner)), 1)
            history['build:a.cpp'].append(dict(stamp=job['stamp'], outcome='0 of 1 files progressed.', answer=''))
        self.assertEqual(bulk_work.Planner.blockers(planner), [])
        self.assertEqual((history['build:a.cpp'][:3], history['match:f']), (old, match))

    def judge(self, changes, after, status='failed', before=None, reads=('a.cpp', 'b.h'), original=('f', 'g'),
              printed=None):
        texts = {'a.cpp': self.TEXT, 'b.h': 'int h;\n',
                 'g.h': '// guarded\n#ifndef G_H\n#define G_H\nint k;\n#endif\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name, files=None: {'src/'+n for n in reads},
                                 printed=printed or {})
        planner = SimpleNamespace(
            image=SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, section=1) for n in original]),
            snapshot=SimpleNamespace(builds=dict(u=dict(status='failed', errors=before or self.BEFORE)),
                                     units=dict(u=dict(name='src/a.cpp')), corpus=corpus))
        job = dict(kind='build', units=['u'])
        area = Path(self.enterContext(tempfile.TemporaryDirectory()))
        # The rules on the objects have tests of their own. Here the source is judged by the guard of progress.
        with patch.object(bulk, 'trial', return_value=(dict(u={}), dict(u=dict(status=status, errors=after)), {})), \
                patch.object(bulk_rules, 'structure', return_value=''):
            return bulk_work.judge(planner, job, changes, area)

    def replace(self, old, new, name='a.cpp'):
        return {name: [dict(old=old, new=new)]}

    def test_a_unit_progresses_when_no_error_is_left_at_or_before_its_old_first_error(self):
        fixed = self.replace('    auto x = 1;\n', '    int x = 1;\n')
        later = ''.join(f"a.cpp:{n}: error: `z{n}' undeclared\n" for n in range(8, 15))
        # More errors than before, which the compiler shows once it gets further, are progress.
        self.assertEqual(self.judge(fixed, later), (True, '1 of 1 files progressed. '))
        self.assertTrue(self.judge(fixed, '', status='ok')[0])
        accepted, reason = self.judge(fixed, self.BEFORE)
        self.assertFalse(accepted)
        self.assertIn("an error remains at or before the old first error: a.cpp:3: error: ISO C++", reason)
        self.assertFalse(self.judge(fixed, "a.cpp:2: error: syntax error before `{' token\n")[0])
        self.assertIn('names no error place', self.judge(fixed, 'cc1plus: internal error\n')[1])

    def test_lines_which_the_reply_adds_or_removes_above_the_old_error_move_it(self):
        added = self.replace('int f()\n', '// one\n// two\nint f()\n')
        self.assertFalse(self.judge(added, "a.cpp:5: error: ISO C++ forbids declaration of `x' with no type\n")[0])
        self.assertTrue(self.judge(added, "a.cpp:6: error: `x' undeclared\n")[0])
        rewritten = self.replace('    auto x = 1;\n', '    int x;\n    x = one;\n')
        self.assertFalse(self.judge(rewritten, "a.cpp:4: error: `one' undeclared\n")[0])
        self.assertTrue(self.judge(rewritten, "a.cpp:5: error: `x' undeclared\n")[0])
        self.assertEqual([bulk_build.follow(self.TEXT, added['a.cpp'], n) for n in (1, 3, 8)], [3, 5, 10])
        removed = [dict(old='int f()\n{\n', new='int f() {\n')]
        self.assertEqual([bulk_build.follow(self.TEXT, removed, n) for n in (1, 2, 3)], [1, 1, 2])

    def test_a_first_error_in_another_file_is_progress_only_if_none_is_left_before_the_old_place(self):
        fixed = self.replace('    auto x = 1;\n', '    int x = 1;\n')
        self.assertTrue(self.judge(fixed, "b.h:1: error: `h' redeclared\n")[0])
        self.assertFalse(self.judge(fixed, "b.h:1: error: `h' redeclared\n"+self.BEFORE)[0])

    def test_a_reply_cannot_progress_by_deleting_the_failing_code(self):
        body = '{\n    auto x = 1;\n    return x;\n}\n'
        for changes, reason in (
                (self.replace('int f()\n'+body, ''), 'the reply removes the definition of f'),
                (self.replace(body, '{\n}\n'), 'the reply empties f'),
                (self.replace('int f()\n'+body, '/*int f()\n'+body+'*/\n'), 'the reply removes the definition of f'),
                (self.replace('int f()\n'+body, '#if 0\nint f()\n'+body+'#endif\n'),
                 'the reply puts f under a preprocessor condition'),
                (self.replace(body, '{\n#if 0\n    auto x = 1;\n    return x;\n#endif\n}\n'),
                 'the reply puts code of f under a preprocessor condition')):
            with self.subTest(reason=reason):
                self.assertEqual(self.judge(changes, '', status='ok'), (False, reason))
        moved = dict(self.replace('int f()\n'+body, ''), **self.replace('int h;\n', 'int h;\ninline int f()\n'+body,
                                                                         'b.h'))
        self.assertTrue(self.judge(moved, "a.cpp:3: error: `y' undeclared\n")[0])
        self.assertTrue(self.judge(self.replace('    auto x = 1;\n', '    int x = 1;\n'), '', status='ok')[0])
        # A condition around new lines excludes nothing, and a lambda is no definition.
        macro = self.replace('int f()\n', '#if DEDICATED\n#define FASTCALL\n#endif\nint f()\n')
        self.assertTrue(self.judge(macro, '', status='ok')[0])
        lambdas = {'m.cpp': 'BIND(a)\nBIND_FN(b, [](int v) { set(v); })\nBIND(c)\n'}
        changed = {'m.cpp': [dict(old='[](int v) { set(v); }', new='setB')]}
        self.assertEqual(bulk_build.deletion(changed, lambdas.get, {'m.cpp'}), '')
        self.assertEqual([r[0] for r in bulk_build._bodies('Foo::Foo(int a) : m_a(a) {}\nbool Foo::operator()(int a) '
                                                            'const { return a; }\n')], ['Foo::Foo', 'Foo::operator()'])

    def test_a_reply_which_moves_the_failing_code_moves_its_place(self):
        f, g = 'int f()\n{\n    auto x = 1;\n    return x;\n}\n', '    return y;\n}\n'
        below = {'a.cpp': [dict(old=f, new=''), dict(old=g, new=g+f)]}
        stays = ("a.cpp:3: error: ISO C++ forbids declaration of `y' with no type\n"
                 "a.cpp:8: error: ISO C++ forbids declaration of `x' with no type\n")
        accepted, reason = self.judge(below, stays)
        self.assertFalse(accepted)
        self.assertIn('a.cpp:3:', reason)
        fixed = {'a.cpp': [dict(old=f, new=''), dict(old=g, new=g+f.replace('auto', 'int'))]}
        self.assertTrue(self.judge(fixed, "a.cpp:3: error: ISO C++ forbids declaration of `y' with no type\n")[0])
        new = bulk.apply(self.TEXT, below['a.cpp'])[0]
        self.assertEqual((bulk_build.moved(self.TEXT, new, 3), bulk_build.moved(self.TEXT, new, 2)), (8, 7))
        self.assertEqual(bulk_build.moved(self.TEXT, bulk.apply(self.TEXT, fixed['a.cpp'])[0], 3), 0)

    def test_errors_count_in_the_order_in_which_the_compiler_reads_the_unit(self):
        output = ("In file included from b.h:3,\n                 from /checkout/src/a.cpp:1:\nc.h:7: error: one\n"
                  "c.h:9: error: two\nIn file included from a.cpp:1:\nb.h: In function `int k()':\n"
                  "b.h:5: error: three\n/usr/include/x.h:1: error: previous declaration\nb.h:6: error: four\n"
                  "a.cpp:4: error: five\nb.h:7: error: six\n")
        self.assertEqual([r[3] for r in bulk_build.located(output, 'a.cpp')], [
            [('a.cpp', 1), ('b.h', 3), ('c.h', 7)], [('a.cpp', 1), ('b.h', 3), ('c.h', 9)], [('a.cpp', 1), ('b.h', 5)],
            None, [('a.cpp', 1), ('b.h', 6)], [('a.cpp', 4)], None])
        fixed = self.replace('    auto x = 1;\n', '    int x = 1;\n')
        # A file which the unit reads before the old first error, here at line 1, is earlier: g++ gave up in it.
        early = "In file included from a.cpp:1:\nb.h:1: error: syntax error\nb.h:1: confused by earlier errors\n"
        self.assertIn('b.h:1: error: syntax error', self.judge(dict(fixed, **self.replace('int h;', 'int h', 'b.h')),
                                                               early)[1])
        self.assertTrue(self.judge(fixed, "In file included from a.cpp:9:\nb.h:1: error: syntax error\n")[0])
        # The old first error in a header: the main file after its include line is later, before it earlier.
        header = "In file included from a.cpp:2:\nb.h:1: error: `h' redeclared\n"+self.BEFORE
        unguarded = self.replace('int h;\n', 'extern int h;\n', 'b.h')
        self.assertTrue(self.judge(unguarded, self.BEFORE, before=header)[0])
        self.assertFalse(self.judge(unguarded, "a.cpp:1: error: one\n"+self.BEFORE, before=header)[0])
        self.assertEqual(self.judge(self.replace('int f()\n', 'int f();\nint f()\n'), self.BEFORE, before=header,
                                    reads=('a.cpp',))[1],
                         '0 of 1 files progressed. the reply stops the unit from reading b.h')
        # A first error outside the corpus: the lines of the job's file before its include count.
        system = "In file included from a.cpp:2:\n/usr/include/x.h:5: error: `size_t' undeclared\n"+self.BEFORE
        broken = self.replace('int f()\n', 'int int;\nint f()\n')
        self.assertFalse(self.judge(broken, "a.cpp:1: error: multiple types\n"+self.BEFORE, before=system)[0])
        self.assertTrue(self.judge(broken, self.BEFORE.replace(':3:', ':4:'), before=system)[0])
        renamed = self.replace('int f()\n', '#line 1 "a_impl.cpp"\nint f()\n')
        # The rules refuse the directive before the compilation.
        self.assertEqual(self.judge(renamed, "a_impl.cpp:3: error: `x' undeclared\n"),
                         (False, 'rule: directive `#line` at a.cpp:1'))

    def test_a_source_which_the_compiler_names_by_its_record_keeps_its_corpus_name(self):
        # The first line of a.cpp names the file of its record, A.cpp. The corpus here reads names in any case.
        printed, before = {'a.cpp': 'A.cpp', 'c.cpp': 'c.cpp'}, self.BEFORE.replace('a.cpp', 'A.cpp')
        self.assertEqual(bulk_work.spelled(SimpleNamespace(printed=printed)), {'A.cpp': 'a.cpp'})
        self.assertEqual(bulk_work.errors(before, {'A.cpp': 'a.cpp'}), bulk_work.errors(self.BEFORE))
        output = "In file included from A.cpp:1:\nb.h:1: error: one\nA.cpp:4: error: two\n"
        self.assertEqual([r[3] for r in bulk_build.located(output, 'a.cpp', {'A.cpp': 'a.cpp'})],
                         [[('a.cpp', 1), ('b.h', 1)], [('a.cpp', 4)]])
        planner = self.planner({'33:1': 155})
        texts = {name.casefold(): planner.corpus.text(name) for name in ('a.cpp', 'c.cpp')}
        planner.corpus = SimpleNamespace(text=lambda name: texts.get(name.casefold()), printed=printed)
        planner.snapshot.builds['a']['errors'] = before
        job, = bulk_work.Planner.blockers(planner)
        self.assertEqual(job['name'], 'a.cpp')
        # The old first error two lines further down is no progress.
        added = self.replace('int f()\n', '// one\n// two\nint f()\n')
        self.assertFalse(self.judge(added, "A.cpp:5: error: ISO C++ forbids declaration of `x' with no type\n",
                                    before=before, printed=printed)[0])
        self.assertTrue(self.judge(added, "A.cpp:6: error: `x' undeclared\n", before=before, printed=printed)[0])

    def test_a_reply_cannot_progress_by_hiding_or_stubbing_the_failing_code(self):
        for changes, reason in (
                (self.replace('    auto x = 1;\n', '    // auto x = 1;\n'), 'the reply puts code of f into a comment'),
                (self.replace('    auto x = 1;\n', '#if 0\n    auto x = 1;\n#endif\n'),
                 'the reply puts code of f under a preprocessor condition'),
                ({'a.cpp': [dict(old='{\n    auto x', new='{\n#ifdef NEVER\n    auto x'),
                            dict(old='    return x;\n', new='#endif\n    return x;\n')]},
                 'the reply puts code of f under a preprocessor condition'),
                (self.replace('    auto x = 1;\n    return x;\n', '    return 0;\n'), 'the reply empties f'),
                # The rules refuse a file which the unit does not read before the compilation.
                (dict(self.replace('int f()\n{\n    auto x = 1;\n    return x;\n}\n', ''),
                      **self.replace('', 'int f()\n{\n    return 1;\n}\n', 'unread.h')),
                 'rule: unread.h is read by no unit of the job; change only files which its units read'),
                (self.replace('int f()\n', '#define G_H\nint f()\n'), 'the reply defines the include guard of g.h')):
            with self.subTest(reason=reason):
                self.assertEqual(self.judge(changes, '', status='ok', reads=('a.cpp', 'b.h', 'g.h')), (False, reason))
        rewritten = self.replace('    auto x = 1;\n    return x;\n', '    // C++98\n    int x = 1;\n    return x;\n')
        self.assertTrue(self.judge(rewritten, '', status='ok')[0])
        own = self.replace('int h;\n', '#ifndef H_H\n#define H_H\nint h;\n#endif\n', 'b.h')
        fixed = self.replace('    auto x = 1;\n', '    int x = 1;\n')
        self.assertTrue(self.judge(dict(own, **fixed), '', status='ok')[0])

    def test_a_function_which_the_original_lacks_may_move_under_a_platform_condition(self):
        g = 'int g()\n{\n    auto y = 2;\n    return y;\n}\n'
        changes = {'a.cpp': [dict(old=g, new='#if !DEDICATED\n'+g+'#endif\n'),
                             dict(old='    auto x = 1;\n', new='    int x = 1;\n')]}
        self.assertTrue(self.judge(changes, '', status='ok', original=('f', '_ZN3Foo1hEv'))[0])
        self.assertEqual(self.judge(changes, '', status='ok', original=('f', '_ZN3Foo1gEv'))[1],
                         'the reply puts g under a preprocessor condition')
        self.assertEqual(self.judge(changes, "a.cpp:20: error: `g' undeclared\n", original=('f',))[1],
                         'the reply puts g under a preprocessor condition')

    def test_equal_messages_are_shown_once_with_their_count(self):
        found = [('a.cpp', n, 'error: e') for n in (3, 5, 9)]+[('a.cpp', 4, 'error: other'), ('b.h', 1, 'error: e')]
        self.assertEqual(bulk_build.grouped(found, 2), 'a.cpp:3: error: e [3 times, lines 3, 5, 9]\n'
                                                       'a.cpp:4: error: other\n... 1 more messages, 1 errors')

    def test_the_packet_shows_the_whole_macros_which_failing_lines_and_messages_name(self):
        texts = {'m.cpp': 'int a;\nOUTER(x)\n', 'A.h': '#define OUTER(x) \\\n    INNER(x)\n#define INNER(x) int x;\n',
                 'B.h': '// #define NAMED 0\nint b;\n#define NAMED 1\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/'+n for n in texts})
        planner = SimpleNamespace(corpus=corpus, snapshot=SimpleNamespace(
            units=dict(u=dict(name='src/m.cpp')), builds=dict(u=dict(errors="m.cpp:2: error: `NAMED' undeclared\n"))))
        self.assertEqual(bulk_work.Planner._macros(planner, dict(units=['u']), 'm.cpp', [2]),
                         [('A.h', [(1, 2), (3, 3)]), ('B.h', [(3, 3)])])

    def reference(self, files):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        for name, text in files.items():
            path = root/'ref/Code/BF2'/name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        sets = {name: dict(kit='k', compiler='cc', options=['-O2', option], includes=['src'])
                for name, option in (('c', '-D_LINUX'), ('cpp', '-DDEDICATED=1'))}
        atomic_json(root/bulk.PROFILE, dict(version=1, program=bulk.PROGRAM, sets=sets,
                                            units={'33:1': dict(set='c', source='a.c')}))
        return root

    def test_the_corpus_keeps_the_sources_which_its_sources_include(self):
        files = {'a.c': '#include "sub/b.c"\n#include "x.h"\n', 'sub/b.c': '  #include "c.c"\n', 'sub/c.c': 'int c;\n',
                 'd.c': 'int d;\n', 'x.h': '#include "x.cpp"\n', 'x.cpp': 'int x;\n', 'y.h': '#include "y.cpp"\n',
                 'y.cpp': 'int y;\n', 'External/GameSpy/common/g.c': '#include "common/linux/l.c"\n',
                 'External/GameSpy/common/linux/l.c': 'int l;\n'}
        result = bulk._reference(SimpleNamespace(root=self.reference(files)), {'a.c', 'External/GameSpy/common/g.c'})
        self.assertEqual(sorted(result), sorted(set(files)-{'d.c', 'y.cpp'}))
        self.assertEqual(result['sub/c.c'], 'int c;\n')

    def test_a_source_which_only_another_platform_includes_stays_out_of_the_corpus(self):
        # The platform alternatives of the GameSpy sources: the build defines _LINUX and DEDICATED.
        chain = ('#if defined(_X360)\n\t#include "x360/t.c"\n#elif defined(_WIN32)\n\t#include "win32/t.c"\n'
                 '#elif defined (_LINUX) // the build\n\t#include "linux/t.c"\n#elif defined(_PS2)\n'
                 '\t#include "ps2/t.c"\n#else\n\t#include "other/t.c"\n#endif\n')
        files = {'a.c': '#if !defined(NO_THREADS)\n'+chain+'#ifdef DEDICATED\n#include "d.c"\n#else\n#include "e.c"\n'
                        '#endif\n#if X > 1\n#include "f.c"\n#endif\n/*\n#endif\n*/\n#include "g.c"\n#endif\n'}
        files.update({n: 'int x;\n' for n in ('x360/t.c', 'win32/t.c', 'linux/t.c', 'ps2/t.c', 'other/t.c', 'd.c',
                                              'e.c', 'f.c', 'g.c')})
        result = bulk._reference(SimpleNamespace(root=self.reference(files)), {'a.c'})
        self.assertEqual(sorted(result), ['a.c', 'd.c', 'f.c', 'g.c', 'linux/t.c'])
        self.assertEqual(bulk._included(files['a.c'], {'_PS2'}), ['ps2/t.c', 'd.c', 'e.c', 'f.c', 'g.c'])


class JoinedSources(unittest.TestCase):
    """Reference sources placed into the object of their record enter the tree from results/bulk/joined.json."""

    MARK = '/* RECON: second source of this file record */'

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        for name, text in {'ref/Code/BF2/Game/SupplyDepot.cpp': 'int a;\n', 'ref/Code/BF2/Game/DepotTemplate.cpp': 'int t;\n',
                           'ref/Code/BF2/Lib/Free.cpp': 'int f;\n', 'src/Platform/X87Compat.h': ''}.items():
            (self.root/name).parent.mkdir(parents=True, exist_ok=True)
            (self.root/name).write_text(text)
        atomic_json(self.root/'build.json', dict(units={}))
        options = dict(kit='k', compiler='g++', options=[], includes=['src'])
        units = {'33:1': dict(source='Game/SupplyDepot.cpp', set='cpp')}
        records = {1: 'supplydepot.cpp', 2: 'Free.cpp'}
        pool = SimpleNamespace(map=lambda function, items, chunksize=1: list(map(function, items)))
        for target in (patch.object(bulk, 'profile', return_value=dict(sets=dict(cpp=options), units=units)),
                       patch.object(bulk, '_support', return_value={}),
                       patch.object(bulk, '_processes', side_effect=lambda original=None: contextlib.nullcontext(pool)),
                       patch.object(bulk.ELF, 'read', side_effect=lambda path: SimpleNamespace(symtab=[
                           SimpleNamespace(kind=4, table=33, index=n, name=name) for n, name in records.items()])),
                       patch.object(bulk_console, 'modules', return_value={}),
                       patch.object(bulk.build, 'description_path', return_value=self.root/'build.json')):
            self.enterContext(target)
        config = SimpleNamespace(root=self.root, data=dict(reference=dict(commit='c')), original=lambda name: self.root/'program')
        self.corpus = bulk.Corpus(config)

    def join(self):
        atomic_json(self.root/'results/bulk/joined.json', dict(version=1, records={
            '33:1': dict(kind='A', sources=[dict(source='Game/DepotTemplate.cpp', place='after', address=2)]),
            '33:2': dict(kind='B', sources=[dict(source='Lib/Free.cpp', place='main', address=1)])}))

    def stamp(self):
        return json.loads((self.root/'state/bulk/tree.json').read_text())['stamp']

    def text(self, name):
        return (self.root/'state/bulk/tree'/name).read_text()

    def test_a_checkout_without_the_record_keeps_the_stamp_of_its_tree(self):
        self.assertTrue(self.corpus.refresh())
        before = digest([bulk.MODULES, [('Game/SupplyDepot.cpp', 'Game/supplydepot.cpp')], bulk_convert.version(), 'c',
                         ['Game/SupplyDepot.cpp'], {}, [], [], [file_hash(self.root/'src/Platform/X87Compat.h')],
                         bulk._SELECTION, []])
        self.assertEqual(self.stamp(), before)
        self.join()
        self.assertTrue(self.corpus.refresh())
        self.assertNotEqual(self.stamp(), before)
        (self.root/'results/bulk/joined.json').unlink()
        self.assertTrue(self.corpus.refresh())
        self.assertEqual(self.stamp(), before)

    def test_a_record_which_changes_only_the_place_of_a_source_rewrites_the_tree(self):
        def record(place):
            atomic_json(self.root/'results/bulk/joined.json', dict(version=1, records={
                '33:1': dict(kind='A', sources=[dict(source='Game/DepotTemplate.cpp', place=place, address=2)])}))
        record('after')
        self.assertTrue(self.corpus.refresh())
        stamp = self.stamp()
        # The same sources in another place: the stamp follows the record, not only its sources.
        record('before')
        self.assertTrue(self.corpus.refresh())
        self.assertNotEqual(self.stamp(), stamp)
        self.assertEqual(self.text('src/Game/SupplyDepot.cpp'),
                         f'{self.MARK} #include "Game/DepotTemplate.cpp"\n#line 1 "Game/supplydepot.cpp"\nint a;\n')
        self.assertTrue(bulk.Corpus(self.corpus.config).current())
        record('after')
        self.assertFalse(bulk.Corpus(self.corpus.config).current())

    def test_a_corpus_which_only_checks_its_tree_takes_the_joined_sources(self):
        self.join()
        self.assertTrue(self.corpus.refresh())
        # A measurement which compiles nothing reads the tree as the last refresh left it.
        corpus = bulk.Corpus(self.corpus.config)
        self.assertTrue(corpus.current())
        self.assertEqual(corpus.text('Game/SupplyDepot.cpp'), 'int a;\n')
        self.assertEqual(corpus.units()['reference:33:2']['name'], 'src/Lib/Free.cpp')
        (self.root/'results/bulk/joined.json').unlink()
        self.assertFalse(bulk.Corpus(self.corpus.config).current())

    def test_joined_sources_enter_the_tree_and_the_text_excludes_their_lines(self):
        self.join()
        self.corpus.refresh()
        self.assertEqual(self.text('src/Game/SupplyDepot.cpp'),
                         f'#line 1 "Game/supplydepot.cpp"\nint a;\n\n{self.MARK} #include "Game/DepotTemplate.cpp"\n')
        self.assertEqual(self.text('src/Game/DepotTemplate.cpp'), '#line 1 "Game/supplydepot.cpp"\nint t;\n')
        self.assertEqual(self.text('src/Lib/Free.cpp'), '#line 1 "Lib/Free.cpp"\nint f;\n')
        self.assertEqual(self.corpus.text('Game/SupplyDepot.cpp'), 'int a;\n')
        files, failed = bulk.overlay(self.corpus, {'Game/SupplyDepot.cpp': [dict(old='a', new='b')],
                                                   'Game/DepotTemplate.cpp': [dict(old='int t', new='int u')]}, self.root/'area')
        self.assertEqual(failed, [])
        self.assertEqual(files['src/Game/SupplyDepot.cpp'].read_text(),
                         f'#line 1 "Game/supplydepot.cpp"\nint b;\n\n{self.MARK} #include "Game/DepotTemplate.cpp"\n')
        self.assertEqual(files['src/Game/DepotTemplate.cpp'].read_text(), '#line 1 "Game/supplydepot.cpp"\nint u;\n')
        self.assertEqual(self.corpus.units()['reference:33:2'], dict(record='33:2', name='src/Lib/Free.cpp',
                                                                     path='src/Lib/Free.cpp', set='cpp', origin='reference'))


class StrictGate(unittest.TestCase):
    """Edits without a request: no loss at all, and a gain in exact bytes or in the summed match."""

    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        texts = dict(a='one', b='two')
        corpus = SimpleNamespace(config=SimpleNamespace(root=root), text=texts.get, closure=lambda name: {name})
        self.snapshot = SimpleNamespace(
            corpus=corpus, units={k: dict(name='src/'+k, origin='reference') for k in 'ab'},
            builds={k: dict(status='ok') for k in 'ab'},
            scores=dict(a=[['f', 1, 10, 'exact', 100]], b=[['g', 2, 20, 'different', 50]]), exact={1: 10})
        self.enterContext(patch.object(bulk, 'log'))
        self.items = [dict(id=0, changes=dict(a=[dict(old='one', new='1')])),
                      dict(id=1, changes=dict(b=[dict(old='two', new='2')]))]
        self.keeps = []

    def run_gate(self, outcomes, strict=True):
        """outcomes: one {unit: (status, rows)} for each trial in turn."""
        outcomes = list(outcomes)

        def trial(snapshot, changes, area, units=None, keep=False):
            self.keeps.append(keep)
            outcome = outcomes.pop(0)
            affected = {k: snapshot.units[k] for k in changes}
            return (affected, {k: dict(status=outcome[k][0]) for k in affected},
                    {k: outcome[k][1] for k in affected if outcome[k][0] == 'ok'})
        with patch.object(bulk, 'trial', side_effect=trial):
            return bulk.accept(self.snapshot, self.items, strict=strict)

    def test_no_side_effect_is_excused(self):
        self.items = self.items[:1]
        rows = dict(a=('ok', [['f', 1, 10, 'different', 90], ['h', 3, 11, 'exact', 100]]))
        self.assertEqual(self.run_gate([rows], strict=False)[0], [0])
        accepted, rejected = self.run_gate([rows])
        self.assertEqual((accepted, rejected), ([], {0: 'loses 1 exact functions, the first f, or breaks 0 files'}))

    def test_an_edit_which_loses_nothing_and_gains_nothing_is_rejected_for_that(self):
        self.items = self.items[1:]
        same = dict(b=('ok', [['g', 2, 20, 'different', 50]]))
        self.assertEqual(self.run_gate([same], strict=False), ([1], {}))
        self.assertEqual(self.run_gate([same]), ([], {1: 'loses nothing and gains nothing'}))
        self.assertEqual(bulk.edits(self.snapshot.corpus.config), {'b': [dict(old='two', new='2')]})

    def test_a_rise_of_the_summed_match_is_a_gain_and_a_rounding_is_not(self):
        self.items = self.items[1:]
        for percentage, accepted in ((60, [1]), (50+bulk.RISE*100/20/2, [])):
            with self.subTest(percentage=percentage), patch.object(bulk, 'save_edits'):
                self.assertEqual(self.run_gate([dict(b=('ok', [['g', 2, 20, 'different', percentage]]))])[0], accepted)

    def test_a_file_which_compiled_must_still_compile(self):
        self.items = self.items[1:]
        self.assertEqual(self.run_gate([dict(b=('failed', []))]),
                         ([], {1: 'loses 0 exact functions or breaks 1 files'}))

    def test_strict_trials_use_objects_of_earlier_trials_again(self):
        self.items = self.items[1:]
        gain = dict(b=('ok', [['g', 2, 20, 'exact', 100]]))
        with patch.object(bulk, 'save_edits'):
            self.run_gate([gain], strict=False)
            self.run_gate([gain])
        self.assertEqual(self.keeps, [False, True])

    def test_a_later_proposal_must_gain_over_the_proposals_kept_before_it(self):
        # Together b breaks. Alone a gains; then b adds nothing to what a gained.
        gain = ('ok', [['f', 1, 10, 'exact', 100], ['h', 3, 11, 'exact', 100]])
        same = ('ok', [['g', 2, 20, 'different', 50]])
        outcomes = [dict(a=gain, b=('failed', [])), dict(a=gain), dict(a=gain, b=same)]
        with patch.object(bulk, 'save_edits'):
            self.assertEqual(self.run_gate(outcomes, strict=False), ([0, 1], {}))
            self.assertEqual(self.run_gate(outcomes[1:]), ([0], {1: 'loses nothing and gains nothing'}))

    def test_each_proposal_must_gain_on_its_own(self):
        self.snapshot.scores['a'].append(['h', 3, 10, 'different', 50])
        gain = ('ok', [['f', 1, 10, 'exact', 100], ['h', 3, 10, 'different', 80]])
        worse = ('ok', [['g', 2, 20, 'different', 40]])
        with patch.object(bulk, 'save_edits'):
            # Together the two gain one byte: the gain of a hides the fall of b.
            self.assertEqual(self.run_gate([dict(a=gain, b=worse)], strict=False), ([0, 1], {}))
            self.assertEqual(self.run_gate([dict(a=gain), dict(a=gain, b=worse)]),
                             ([0], {1: 'loses nothing and gains nothing'}))

    def test_a_function_exact_in_two_units_may_be_lost_in_neither(self):
        self.items = self.items[1:]
        self.snapshot.scores['b'].append(['f', 1, 10, 'exact', 100])
        rows = dict(b=('ok', [['g', 2, 20, 'different', 60], ['f', 1, 10, 'different', 95]]))
        # Unit a keeps an exact copy, so no address is lost, and the summed match rises by 1.5 bytes.
        self.assertEqual(self.run_gate([rows], strict=False)[0], [1])
        self.assertEqual(self.run_gate([rows]), ([], {1: 'loses 1 exact functions, the first f, or breaks 0 files'}))

    def test_a_function_which_appears_adds_nothing_and_one_which_vanishes_counts_as_nothing(self):
        self.items = self.items[1:]
        appears = dict(b=('ok', [['g', 2, 20, 'different', 50], ['k', 4, 30, 'different', 40]]))
        self.assertEqual(self.run_gate([appears]), ([], {1: 'loses nothing and gains nothing'}))
        self.snapshot.scores['b'].append(['k', 4, 10, 'different', 80])
        vanishes = dict(b=('ok', [['g', 2, 20, 'different', 60]]))
        self.assertEqual(self.run_gate([vanishes]), ([], {1: 'loses nothing and gains nothing'}))
        with patch.object(bulk, 'save_edits'):
            self.assertEqual(self.run_gate([dict(b=('ok', [['g', 2, 20, 'different', 95]]))])[0], [1])


if __name__ == '__main__':
    unittest.main()
