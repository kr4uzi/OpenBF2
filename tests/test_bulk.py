"""Bulk corpus: conversion rules, edits, totals, line numbers, packets and the acceptance gate."""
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
from recon import (build, bulk, bulk_build, bulk_console, bulk_convert, bulk_counters, bulk_lines, bulk_listing,
                   bulk_work)
from recon.config import ReconError
from recon.util import atomic_json, digest, file_hash
from test_match_unit_data import data_pair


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
        self.enterContext(patch.multiple(bulk, _original=None, _names=None, _measurement=None))
        self.enterContext(patch('match.function.Judge', Judge))
        measurement = self.enterContext(patch('match.measurement.Measurement'))
        unit = self.enterContext(patch('match.unit.run_unit', side_effect=run_unit))
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        bulk._load('program')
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
        planner = SimpleNamespace(history={}, allowed=lambda target, stamp: True, snapshot=SimpleNamespace(
            scores=dict(u=rows), units=dict(u=dict(origin='reference', name='src/a.cpp')), exact={1: 50}))
        job, = bulk_work.Planner.near(planner)
        self.assertEqual([r[1] for r in job['functions']], ['near'])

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
        shown, whole = bulk_work._window(text, [(80, 82), (1, 90), (10, 11)], limit=60)
        self.assertFalse(whole)
        self.assertEqual(shown, '[lines 10-11]\nline 10\nline 11\n[...]\n[lines 80-82]\nline 80\nline 81\nline 82')
        self.assertEqual(bulk_work._window('short', [1]), ('short', True))

    def test_struct_definitions_are_found_by_tag_and_typedef_name(self):
        text = ('typedef struct _List *List;\nstruct _List\n{\n    int a;\n};\n'
                'typedef struct\n{\n    int b;\n} Item;\nclass Forward;\n')
        self.assertEqual(bulk_work._records(text), [(2, 5, {'_List', 'List'}), (6, 9, {'Item'})])

    def test_a_function_packet_locates_its_body_and_the_types_it_uses(self):
        texts = {'a.c': 'static void other(void)\n{\n    think(0);\n}\n\nvoid think(List list)\n{\n    list->a = 1;\n}\n',
                 'a.h': 'typedef struct _List *List;\nstruct _List\n{\n    int a;\n};\nstruct Unused { int c; };\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name: {'src/a.c', 'src/a.h'})
        found = bulk_work.Planner._locate(SimpleNamespace(corpus=corpus), 'think', dict(name='src/a.c'))
        self.assertEqual(dict(found), {'a.c': [(2, 11)], 'a.h': [(2, 5)]})

    def test_a_truncated_reply_is_an_attempt_and_a_failed_route_is_not(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root, data=dict(tiers=dict(large=dict(models=['m'])), models=dict(m=dict(
            model='x', key='k'))))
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
                self.assertEqual(bulk_work.ask(config, 'large', 'text'), expected)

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
    def judge(self, new, status='ok'):
        old = [['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 80]]
        planner = SimpleNamespace(snapshot=SimpleNamespace(scores=dict(u=old), builds=dict(u=dict(status='ok')),
                                                           corpus=SimpleNamespace(printed={})))
        job = dict(kind='match', unit='u', functions=[(1, 'g', 2, 100, 80, 's')])
        with patch.object(bulk, 'trial', return_value=(dict(u={}), dict(u=dict(status=status)), dict(u=new))):
            return bulk_work.judge(planner, job, {}, None)[0]

    def test_a_reply_must_improve_without_breaking_a_match(self):
        self.assertTrue(self.judge([['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 90]]))
        self.assertFalse(self.judge([['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 80]]))
        self.assertFalse(self.judge([['f', 1, 100, 'different', 99], ['g', 2, 100, 'exact', 100]]))
        self.assertFalse(self.judge([], status='failed'))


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
        self.enterContext(patch.multiple(bulk, _original=None, _names=None, _measurement=None))
        bulk._load(root/'program')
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
        planner = SimpleNamespace(history=history or {}, weights=weights,
                                  corpus=SimpleNamespace(text=texts.get, printed={}), snapshot=SimpleNamespace(
                                      units=dict(a=dict(record='33:1', origin='reference', name='src/a.cpp'),
                                                 c=dict(record='33:3', origin='reference', name='src/c.cpp')),
                                      builds=dict(a=dict(status='failed', errors=self.BEFORE),
                                                  c=dict(status='failed', errors='c.cpp:1: error: x\n'))))
        planner.allowed = lambda target, stamp: bulk_work.Planner.allowed(planner, target, stamp)
        return planner

    def test_a_build_job_weighs_what_it_holds_back_and_a_unit_which_holds_nothing_has_none(self):
        job, = bulk_work.Planner.blockers(self.planner({'33:1': 155}))
        self.assertEqual((job['name'], job['units'], job['value']), ('a.cpp', ['a'], 155*.25))
        self.assertEqual(job['stamp'], digest([self.TEXT, 'build', bulk_build.RULE]))

    def test_a_target_which_the_earlier_rule_closed_is_offered_once_more(self):
        old = [dict(stamp=digest([self.TEXT, 'build']), outcome='0 of 1 files progressed.', answer='')]*3
        match = [dict(stamp='m', outcome='no better', answer='')]
        history = {'build:a.cpp': list(old), 'match:f': list(match)}
        planner = self.planner({'33:1': 155}, history)
        job, = bulk_work.Planner.blockers(planner)
        for _ in range(bulk_work.ATTEMPTS):
            self.assertEqual(len(bulk_work.Planner.blockers(planner)), 1)
            history['build:a.cpp'].append(dict(stamp=job['stamp'], outcome='0 of 1 files progressed.', answer=''))
        self.assertEqual(bulk_work.Planner.blockers(planner), [])
        self.assertEqual((history['build:a.cpp'][:3], history['match:f']), (old, match))

    def judge(self, changes, after, status='failed', before=None, reads=('a.cpp', 'b.h'), original=('f', 'g'),
              printed=None):
        texts = {'a.cpp': self.TEXT, 'b.h': 'int h;\n',
                 'g.h': '// guarded\n#ifndef G_H\n#define G_H\nint k;\n#endif\n'}
        corpus = SimpleNamespace(text=texts.get, closure=lambda name, files: {'src/'+n for n in reads},
                                 printed=printed or {})
        planner = SimpleNamespace(
            image=SimpleNamespace(symtab=[SimpleNamespace(name=n, kind=2, section=1) for n in original]),
            snapshot=SimpleNamespace(builds=dict(u=dict(status='failed', errors=before or self.BEFORE)),
                                     units=dict(u=dict(name='src/a.cpp')), corpus=corpus))
        job = dict(kind='build', units=['u'])
        area = Path(self.enterContext(tempfile.TemporaryDirectory()))
        with patch.object(bulk, 'trial', return_value=(dict(u={}), dict(u=dict(status=status, errors=after)), {})):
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
        self.assertIn('line directive', self.judge(renamed, "a_impl.cpp:3: error: `x' undeclared\n")[1])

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
                (dict(self.replace('int f()\n{\n    auto x = 1;\n    return x;\n}\n', ''),
                      **self.replace('', 'int f()\n{\n    return 1;\n}\n', 'unread.h')),
                 'the reply removes the definition of f'),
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


if __name__ == '__main__':
    unittest.main()
