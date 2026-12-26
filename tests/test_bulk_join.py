"""Sources placed into the object of their original file record: mapping, place, tree, census, gate, memory and bound."""
from concurrent.futures import ProcessPoolExecutor
import contextlib
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import Unusable
from recon import bulk, bulk_console, bulk_join, bulk_place, bulk_rows, bulk_work, judge_hosts
from recon.config import ReconError
from recon.util import atomic_json
import local_judges


MARK = bulk_join.MARK


def symbol(name, value, size=10, binding=1, scope=None, table=33, index=0, kind=2):
    return SimpleNamespace(name=name, value=value, size=size, binding=binding, scope=scope, table=table,
                           index=index, kind=kind, section=1)


def original(functions, layout, objects=(), names=None):
    """An original of functions with their layout rows {symbol index: (basis, record index, candidates)}."""
    result = bulk_join.Original.__new__(bulk_join.Original)
    result.names = names or {f'33:{n}': f'File{n}.cpp' for n in range(1, 10)}
    result.rows = {}
    for s in functions:
        basis, index, candidates = layout.get(s.index, ('ambiguous', '', ()))
        result.rows[(33, s.index)] = dict(
            unit_basis=basis, unit_table=33 if index != '' else '', unit_index=index,
            unit_candidates=json.dumps([dict(table=33, index=c, file='') for c in candidates]) if candidates else '')
    result._index([*functions, *objects])
    result.ownership = SimpleNamespace(claim=lambda key, definitions: [])
    return result


def certain(evidence, **row):
    """A census row whose class follows from its evidence."""
    found, owner, owners = bulk_join.classify(evidence)
    return dict(row, evidence=evidence, record=owner, owners=owners, **{'class': found})


class Mapping(unittest.TestCase):
    """The record of a source follows from the original's addresses, their layout rows and the names of its
    static initialisation functions alone."""

    def classify(self, program, symbols):
        return bulk_join.classify(program.evidence(symbols))

    def test_every_established_owner_naming_one_record_is_certain(self):
        program = original([symbol('_ZN1A1fEv', 0x100, index=1), symbol('helper', 0x110, 6, 0, (33, 4), index=2)],
                           {1: ('anchored', 4, ())})
        self.assertEqual(self.classify(program, [('_ZN1A1fEv', 1, 2, 9), ('helper', 0, 2, 6)]),
                         ('certain', '33:4', {'33:4': 16}))

    def test_owners_of_several_records_spread_the_source(self):
        program = original([symbol('f', 0x100, 10, index=1), symbol('g', 0x200, 30, index=2)],
                           {1: ('anchored', 4, ()), 2: ('bounded', 5, ())})
        self.assertEqual(self.classify(program, [('f', 1, 2, 10), ('g', 1, 2, 30)]),
                         ('spread', None, {'33:4': 10, '33:5': 30}))

    def test_a_function_between_records_which_excludes_the_owner_spreads_the_source(self):
        program = original([symbol('f', 0x100, 10, index=1), symbol('g', 0x900, 30, index=2)],
                           {1: ('anchored', 4, ()), 2: ('ambiguous', '', (6, 7))})
        evidence = program.evidence([('f', 1, 2, 10), ('g', 1, 2, 30)])
        self.assertEqual(bulk_join.classify(evidence), ('spread', None, {'33:4': 10}))
        self.assertEqual(bulk_join.foreign(dict(evidence=evidence), '33:4')['name'], 'g')
        program.rows[(33, 2)]['unit_candidates'] = json.dumps([dict(table=33, index=c, file='') for c in (4, 5)])
        self.assertEqual(self.classify(program, [('f', 1, 2, 10), ('g', 1, 2, 30)]), ('certain', '33:4', {'33:4': 10}))

    def test_without_an_owner_the_one_record_left_by_the_candidates_adjoins_and_is_no_candidate(self):
        program = original([symbol('f', 0x100, index=1), symbol('g', 0x200, index=2)],
                           {1: ('ambiguous', '', (4, 5)), 2: ('ambiguous', '', (5, 6))})
        self.assertEqual(self.classify(program, [('f', 1, 2, 10), ('g', 1, 2, 10)]), ('adjoining', '33:5', {}))
        self.assertEqual(self.classify(program, [('f', 1, 2, 10)]), ('unknown', None, {}))
        snapshot = SimpleNamespace(corpus=SimpleNamespace(modules={}, profile=dict(units={}), joined={}), units={},
                                   builds={}, exact={})
        rows = {f'{c}.cpp': dict(record='33:5' if c == 'adjoining' else None, record_name='File5.cpp', evidence=[],
                                 **{'class': c}) for c in ('adjoining', 'unknown', 'spread', 'does not compile')}
        self.assertEqual(bulk_join.candidates(snapshot, program, rows), [])
        self.assertEqual(bulk_join.decide(snapshot, program, rows, 'adjoining.cpp'), (None, 'adjoining'))

    def test_weak_functions_and_names_of_several_files_say_nothing(self):
        program = original([symbol('f', 0x100, index=1), symbol('_ZN1T3getEv', 0x300, binding=2, index=2),
                            symbol('local', 0x400, binding=0, scope=(33, 7), index=3),
                            symbol('local', 0x500, binding=0, scope=(33, 8), index=4)],
                           {1: ('anchored', 4, ()), 2: ('anchored', 9, ())})
        symbols = [('f', 1, 2, 10), ('_ZN1T3getEv', 2, 2, 10), ('_ZN1T3getEv', 1, 2, 10), ('local', 0, 2, 10)]
        self.assertEqual(self.classify(program, symbols), ('certain', '33:4', {'33:4': 10}))

    def test_a_local_object_names_its_one_file_scope(self):
        program = original([], {}, objects=[symbol('s_table', 0x9000, binding=0, scope=(33, 6), kind=1)])
        self.assertEqual(self.classify(program, [('s_table', 0, 1, 4), ('__FUNCTION__.12', 0, 1, 4)]),
                         ('certain', '33:6', {'33:6': 0}))

    def test_the_static_initialisation_function_of_a_record_names_the_file_of_its_first_global_name(self):
        functions = [symbol('_ZN1B1fEv', 0x100, index=1), symbol('_GLOBAL__I__ZN1B1fEv', 0x900, binding=0,
                                                                  scope=(33, 5), index=2)]
        program = original(functions, {1: ('ambiguous', '', (4, 5)), 2: ('record', 5, ())})
        self.assertEqual(self.classify(program, [('_ZN1B1fEv', 1, 2, 10)]), ('certain', '33:5', {'33:5': 0}))
        # The name of a weak definition is no first global name, and a name carried by two records tells nothing.
        self.assertEqual(self.classify(program, [('_ZN1B1fEv', 2, 2, 10)]), ('unknown', None, {}))
        program._index([*functions, symbol('_GLOBAL__I__ZN1B1fEv', 0x990, binding=0, scope=(33, 6), index=3)])
        self.assertEqual(self.classify(program, [('_ZN1B1fEv', 1, 2, 10)]), ('unknown', None, {}))

    def test_a_record_is_its_index_also_where_two_records_share_the_file_name(self):
        names = {'33:2': 'Bundle.cpp', '33:3': 'Bundle.cpp'}
        program = original([symbol('_ZN4Anim6Bundle4stepEv', 0x100, index=1)], {1: ('anchored', 3, ())}, names=names)
        cls, record, _ = bulk_join.classify(program.evidence([('_ZN4Anim6Bundle4stepEv', 1, 2, 10)]))
        self.assertEqual((cls, record), ('certain', '33:3'))
        snapshot = SimpleNamespace(corpus=SimpleNamespace(modules={}, profile=dict(units={}), joined={}), units={})
        census = {'Anim/Bundle.cpp': dict(record=record, record_name=names[record], **{'class': cls})}
        self.assertEqual(bulk_join.kind(snapshot, census, 'Anim/Bundle.cpp'), 'B')

    def test_the_kind_follows_from_the_record_and_its_other_sources(self):
        corpus = SimpleNamespace(modules={'33:9': ('M.cpp', '')}, profile=dict(units={'33:1': {}}), joined={})
        snapshot = SimpleNamespace(corpus=corpus, units={})
        rows = {'A/x.cpp': dict(record='33:1'), 'A/y.cpp': dict(record='33:9'), 'A/File4.cpp': dict(record='33:4'),
                'A/z.cpp': dict(record='33:5'), 'B/z.cpp': dict(record='33:5'), 'A/w.cpp': dict(record='33:6')}
        for row in rows.values():
            row.update(record_name=f'File{row["record"][3:]}.cpp', **{'class': 'certain'})
        self.assertEqual({s: bulk_join.kind(snapshot, rows, s) for s in rows},
                         {'A/x.cpp': 'A', 'A/y.cpp': 'console module', 'A/File4.cpp': 'B', 'A/z.cpp': 'C',
                          'B/z.cpp': 'C', 'A/w.cpp': 'C'})


class Place(unittest.TestCase):
    def test_a_source_goes_to_the_side_where_all_of_its_functions_lie(self):
        main = {0x200: 10, 0x300: 10}
        self.assertEqual(bulk_join.side({0x400: 5, 0x500: 5}, main), 'after')
        self.assertEqual(bulk_join.side({0x100: 7}, main), 'before')
        # On both sides or between, no line before or after the main text agrees with the original.
        self.assertIsNone(bulk_join.side({0x100: 7, 0x400: 9}, main))
        self.assertIsNone(bulk_join.side({0x100: 9, 0x250: 3}, main))
        self.assertIsNone(bulk_join.side({0x250: 3}, main))
        self.assertEqual(bulk_join.split({0x100: 7, 0x250: 3, 0x400: 9}, main), (7, 3, 9))

    def test_the_static_initialisation_must_agree_and_alone_tells_the_place_without_main_functions(self):
        main = {0x200: 10, 0x300: 10}
        self.assertEqual(bulk_join.side({0x100: 7}, main, 'source'), 'before')
        self.assertIsNone(bulk_join.side({0x100: 7}, main, 'main'))
        self.assertIsNone(bulk_join.side({0x400: 7}, main, 'source'))
        self.assertIsNone(bulk_join.side({0x250: 3}, main, 'source'))
        self.assertEqual(bulk_join.side({0x400: 4}, {}, 'main'), 'after')
        self.assertIsNone(bulk_join.side({0x400: 4}, {}))
        program = original([symbol('_GLOBAL__I__ZN1A1xE', 0x390, binding=0, scope=(33, 4), index=1)], {})
        self.assertEqual(bulk_join.first(program, '33:4', {'_ZN1A1xE', 'g'}, {'h'}), 'source')
        self.assertEqual(bulk_join.first(program, '33:4', {'g'}, {'_ZN1A1xE'}), 'main')
        self.assertIsNone(bulk_join.first(program, '33:4', {'_ZN1A1xE'}, {'_ZN1A1xE'}))
        self.assertIsNone(bulk_join.first(program, '33:5', {'_ZN1A1xE'}, {'h'}))

    def test_the_main_source_tells_the_place_but_not_with_the_functions_of_the_file(self):
        functions = [symbol('f', 0x100, index=1), symbol('main', 0x200, index=2), symbol('g', 0x300, index=3)]
        program = original([*functions, symbol('_GLOBAL__I_f', 0x400, binding=0, scope=(33, 4), index=4)],
                           {n: ('anchored', 4, ()) for n in (1, 2, 3)} | {4: ('record', 4, ())})
        corpus = SimpleNamespace(modules={}, profile=dict(units={'33:4': dict(source='Main.cpp')}), joined={})
        snapshot = SimpleNamespace(corpus=corpus, units={}, builds={'reference:33:4': dict(status='ok')},
                                   scores={'reference:33:4': [['main', 0x200, 10, 'exact', 100],
                                                              ['_GLOBAL__I_f', 0x400, 10, 'different', 50]]})
        self.assertEqual(bulk_join.located(snapshot, program, '33:4'), {0x200: 10})
        rows = {'S.cpp': certain(program.evidence([('f', 1, 2, 10), ('main', 1, 2, 10)]), names=['f', 'main'],
                                 record_name='File4.cpp')}
        with patch.object(bulk_join, 'defines', return_value={'main', 'g'}):
            self.assertEqual(bulk_join.decide(snapshot, program, rows, 'S.cpp'), ('A', 'before'))
            # The static initialisation of the record names a function of the main source: its text comes first.
            program._index([*functions, symbol('_GLOBAL__I_g', 0x400, binding=0, scope=(33, 4), index=4)])
            self.assertEqual(bulk_join.decide(snapshot, program, rows, 'S.cpp'),
                             (None, 'no place before or after the functions of the record'))
        rows['S.cpp']['evidence'] = program.evidence([('main', 1, 2, 10)])
        with patch.object(bulk_join, 'defines', return_value={'main', 'g'}):
            self.assertEqual(bulk_join.decide(snapshot, program, rows, 'S.cpp'),
                             (None, 'the main source defines all its functions'))
        with patch.object(bulk_join, 'defines', return_value=None):
            self.assertEqual(bulk_join.decide(snapshot, program, rows, 'S.cpp'),
                             (None, 'the unit of the record has no object'))

    def test_a_further_source_of_a_generated_main_must_not_lie_between_its_sources(self):
        program = original([symbol('f', 0x100, index=1), symbol('g', 0x200, index=2), symbol('h', 0x300, index=3)],
                           {n: ('anchored', 4, ()) for n in (1, 2, 3)})
        corpus = SimpleNamespace(modules={}, profile=dict(units={}), joined={'33:4': dict(kind='C')})
        snapshot = SimpleNamespace(corpus=corpus, units={}, builds={'reference:33:4': dict(status='ok')},
                                   scores={'reference:33:4': [['f', 0x100, 10, 'exact', 100], ['h', 0x300, 10, 'exact', 100]]})
        rows = {'S.cpp': certain(program.evidence([('g', 1, 2, 10)]), names=['g'], record_name='File4.cpp')}
        with patch.object(bulk_join, 'defines', return_value={'f', 'h'}):
            self.assertEqual(bulk_join.decide(snapshot, program, rows, 'S.cpp'),
                             (None, 'no place before or after the functions of the record'))
        snapshot.scores['reference:33:4'].pop()
        with patch.object(bulk_join, 'defines', return_value={'f'}):
            self.assertEqual(bulk_join.decide(snapshot, program, rows, 'S.cpp'), ('C', 'after'))


class Fixture(unittest.TestCase):
    """A reference of one listed source, a header and four unlisted sources, converted as the corpus does."""

    RECORDS = {1: 'Main.cpp', 2: 'Bundle.cpp', 3: 'Bundle.cpp', 4: 'Dummy.cpp', 5: 'main.cpp'}
    FILES = {'Game/Main.cpp': '#include "Main.h"\nint main_a;\n', 'Game/Main.h': 'int header;\n',
             'Game/Extra.cpp': 'int extra;\n', 'Game/Early.cpp': 'int early;\n', 'Anim/Bundle.cpp': 'int bundle;\n',
             'Sound/Null.cpp': 'int null;\n'}

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        for name, text in self.FILES.items():
            self.reference(name, text)
        (self.root/'src/Platform').mkdir(parents=True)
        (self.root/'src/Platform/X87Compat.h').write_text('')
        atomic_json(self.root/'build.json', dict(units={}))
        options = dict(kit='k', compiler='g++', options=[], includes=['src'])
        self.profile = dict(sets=dict(cpp=options, c=options), units={'33:1': dict(source='Game/Main.cpp', set='cpp')})
        self.modules = {}
        pool = SimpleNamespace(map=lambda function, items, chunksize=1: list(map(function, items)))
        for target in (patch.object(bulk, 'profile', return_value=self.profile),
                       patch.object(bulk, '_support', return_value={}),
                       patch.object(bulk, '_processes', side_effect=lambda original=None: contextlib.nullcontext(pool)),
                       patch.object(bulk.ELF, 'read', side_effect=lambda path: SimpleNamespace(symtab=[
                           SimpleNamespace(kind=4, table=33, index=n, name=name) for n, name in self.RECORDS.items()])),
                       patch.object(bulk_console, 'modules', side_effect=lambda *a: self.modules),
                       patch.object(bulk.build, 'description_path', return_value=self.root/'build.json'),
                       patch.object(bulk_join, 'log')):
            self.enterContext(target)
        self.config = SimpleNamespace(root=self.root, data=dict(reference=dict(commit='c')),
                                      original=lambda name: self.root/'program')
        self.corpus = bulk.Corpus(self.config)

    def reference(self, name, text):
        (self.root/'ref/Code/BF2'/name).parent.mkdir(parents=True, exist_ok=True)
        (self.root/'ref/Code/BF2'/name).write_text(text)

    def join(self, records):
        atomic_json(self.root/bulk_join.RECORD, dict(version=1, records=records))

    def tree(self, name):
        return (self.root/'state/bulk/tree/src'/name).read_text()

    JOINED = {'33:1': dict(kind='A', sources=[dict(source='Game/Extra.cpp', place='after', address=0x300),
                                              dict(source='Game/Early.cpp', place='before', address=0x100)]),
              '33:3': dict(kind='B', sources=[dict(source='Anim/Bundle.cpp', place='main', address=0x500)]),
              '33:4': dict(kind='C', main='Sound/Dummy.cpp',
                           sources=[dict(source='Sound/Null.cpp', place='after', address=0x600)])}


class Tree(Fixture):
    def test_a_joined_source_enters_the_tree_with_its_marked_line_and_the_path_of_its_record(self):
        self.join(self.JOINED)
        self.assertTrue(self.corpus.refresh())
        self.assertEqual(self.tree('Game/Main.cpp'),
                         f'{MARK} #include "Game/Early.cpp"\n#line 1 "Game/Main.cpp"\n#include "Main.h"\nint main_a;\n'
                         f'\n{MARK} #include "Game/Extra.cpp"\n')
        self.assertEqual(self.tree('Game/Extra.cpp'), '#line 1 "Game/Main.cpp"\nint extra;\n')
        self.assertEqual(self.tree('Game/Early.cpp'), '#line 1 "Game/Main.cpp"\nint early;\n')
        self.assertEqual(self.tree('Anim/Bundle.cpp'), '#line 1 "Anim/Bundle.cpp"\nint bundle;\n')
        self.assertEqual(self.tree('Sound/Dummy.cpp'), f'#line 1 "Sound/Dummy.cpp"\n\n{MARK} #include "Sound/Null.cpp"\n')
        self.assertEqual(self.tree('Sound/Null.cpp'), '#line 1 "Sound/Dummy.cpp"\nint null;\n')
        self.assertEqual([self.corpus.text(n) for n in ('Game/Main.cpp', 'Sound/Dummy.cpp', 'Game/Extra.cpp')],
                         ['#include "Main.h"\nint main_a;\n', '', 'int extra;\n'])
        self.assertEqual(self.corpus.closure('src/Game/Main.cpp'),
                         {'src/Game/Main.cpp', 'src/Game/Main.h', 'src/Game/Extra.cpp', 'src/Game/Early.cpp'})
        self.assertEqual(self.corpus.closure('src/Sound/Dummy.cpp'), {'src/Sound/Dummy.cpp', 'src/Sound/Null.cpp'})
        # The tree follows from the record alone: without it, the sources leave the tree again.
        (self.root/bulk_join.RECORD).unlink()
        self.assertTrue(self.corpus.refresh())
        self.assertEqual(self.tree('Game/Main.cpp'), '#line 1 "Game/Main.cpp"\n#include "Main.h"\nint main_a;\n')
        self.assertFalse((self.root/'state/bulk/tree/src/Game/Extra.cpp').exists())
        self.assertFalse((self.root/'state/bulk/tree/src/Sound/Dummy.cpp').exists())

    def test_records_without_a_reference_unit_get_one(self):
        self.join(self.JOINED)
        self.corpus.refresh()
        units = self.corpus.units()
        self.assertEqual(units['reference:33:3'], dict(record='33:3', name='src/Anim/Bundle.cpp', path='src/Anim/Bundle.cpp',
                                                       set='cpp', origin='reference'))
        self.assertEqual(units['reference:33:4'], dict(record='33:4', name='src/Sound/Dummy.cpp', path='src/Sound/Dummy.cpp',
                                                       set='cpp', origin='reference'))
        self.assertEqual(sorted(units), ['reference:33:1', 'reference:33:3', 'reference:33:4'])

    def test_edits_of_a_main_source_and_of_a_joined_source_apply_and_reach_the_unit(self):
        self.join(self.JOINED)
        for name, old, new in (('Game/Main.cpp', 'main_a', 'main_b'), ('Game/Extra.cpp', 'extra', 'extra_b')):
            atomic_json(self.root/bulk.RESULTS/'edits'/(name+'.json'), dict(version=1, edits=[dict(old=old, new=new)]))
        self.corpus.refresh()
        self.assertIn('int main_b;\n\n'+MARK, self.tree('Game/Main.cpp'))
        self.assertEqual(self.tree('Game/Extra.cpp'), '#line 1 "Game/Main.cpp"\nint extra_b;\n')
        area = self.root/'area'
        files, failed = bulk.overlay(self.corpus, {'Game/Main.cpp': [dict(old='main_b', new='main_c')],
                                                   'Game/Extra.cpp': [dict(old='extra_b', new='extra_c')]}, area)
        self.assertEqual(failed, [])
        self.assertEqual(files['src/Game/Main.cpp'].read_text(), self.tree('Game/Main.cpp').replace('main_b', 'main_c'))
        self.assertEqual(files['src/Game/Extra.cpp'].read_text(), '#line 1 "Game/Main.cpp"\nint extra_c;\n')
        snapshot = bulk.Snapshot.__new__(bulk.Snapshot)
        snapshot.corpus, snapshot.units, snapshot.builds = self.corpus, self.corpus.units(), {}
        self.assertEqual(sorted(snapshot.affected(['Game/Extra.cpp'])), ['reference:33:1'])
        self.assertEqual(sorted(snapshot.affected(['Sound/Null.cpp'])), ['reference:33:4'])

    def test_a_generated_name_which_differs_only_in_case_is_refused(self):
        self.join({'33:5': dict(kind='C', main='Game/main.cpp',
                                sources=[dict(source='Sound/Null.cpp', place='after', address=1)])})
        with self.assertRaisesRegex(ReconError, 'collides with Game/main.cpp'):
            self.corpus.refresh()

    def test_an_invalid_record_stops_the_refresh(self):
        for records in ({'33:4': dict(kind='C', sources=[dict(source='Game/Extra.cpp', place='after', address=1)])},
                        {'33:1': dict(kind='A', sources=[dict(source='Game/Extra.cpp', place='main', address=1)])}):
            with self.subTest(records=records):
                self.join(records)
                with self.assertRaises(ReconError):
                    self.corpus.refresh()

    def test_a_record_which_no_longer_fits_the_corpus_is_left_out_and_removed_by_the_next_pass(self):
        for record, row, why in (
                ('33:1', dict(kind='B', sources=[dict(source='Game/Extra.cpp', place='main', address=1)]),
                 'a unit of another kind'),
                ('33:2', dict(kind='A', sources=[dict(source='Game/Early.cpp', place='after', address=1)]),
                 'a unit of another kind'),
                ('33:6', dict(kind='B', sources=[dict(source='Game/Early.cpp', place='main', address=1)]),
                 'no file record of this key'),
                ('33:1', dict(kind='A', sources=[dict(source='Game/Main.cpp', place='after', address=1)]),
                 'a listed source')):
            with self.subTest(record=record, why=why):
                self.join({record: row})
                self.corpus.refresh()
                self.assertEqual((self.corpus.joined, self.corpus.left), ({}, {record: why}))
                self.assertEqual(self.tree('Game/Main.cpp'), '#line 1 "Game/Main.cpp"\n#include "Main.h"\nint main_a;\n')
        # A record which gets a console module or a listed source after its placement leaves the tree.
        self.join(self.JOINED)
        self.modules.update({'33:1': ('Game/MainConsole.cpp', ''), '33:3': ('Anim/BundleConsole.cpp', '')})
        self.profile['units']['33:7'] = dict(source='Sound/Null.cpp', set='cpp')
        self.corpus.refresh()
        self.assertEqual((self.corpus.joined, self.corpus.left),
                         ({}, {'33:1': 'a console module', '33:3': 'a console module', '33:4': 'a listed source'}))
        self.assertFalse((self.root/'state/bulk/tree/src/Game/Extra.cpp').exists())
        snapshot = SimpleNamespace(corpus=self.corpus)
        planner = SimpleNamespace(image=None)
        with patch.object(bulk_join, 'Original'), patch.object(bulk_join, 'census', return_value=({}, 0)):
            self.assertEqual(bulk_join.align(snapshot, planner), 0)
        self.assertEqual(bulk_join.read(self.config), {})


class Census(Fixture):
    """Each unlisted source compiles alone once for its own text and the rules, at most CENSUS in a call."""

    def setUp(self):
        super().setUp()
        self.reference('Game/Inline.cpp', 'int inlined;\n')
        self.reference('Game/Main.h', '#include "Inline.cpp"\nint header;\n')
        self.corpus.refresh()
        self.snapshot = SimpleNamespace(corpus=self.corpus)
        self.compiled = []
        self.enterContext(patch.object(bulk_join.remote, 'pins', return_value={}))

    def census(self):
        def compile_alone(corpus, converted, area):
            self.compiled.append(sorted(converted))
            return {n: dict(status='failed', errors='x.cpp:1: error: no', folder=None) for n in converted}
        with patch.object(bulk_join, 'compile_alone', side_effect=compile_alone):
            rows, waiting = bulk_join.census(self.snapshot, original([], {}), self.root/'join')
        return sorted(rows), waiting

    def test_sources_which_a_file_of_the_tree_includes_are_not_unlisted(self):
        self.assertEqual(sorted(bulk_join.unlisted(self.config, self.profile, {})),
                         ['Anim/Bundle.cpp', 'Game/Early.cpp', 'Game/Extra.cpp', 'Sound/Null.cpp'])
        self.assertNotIn('Game/Extra.cpp', bulk_join.unlisted(self.config, self.profile, self.JOINED))

    def test_a_source_compiles_again_for_its_own_text_but_not_for_a_header(self):
        names = ['Anim/Bundle.cpp', 'Game/Early.cpp', 'Game/Extra.cpp', 'Sound/Null.cpp']
        self.assertEqual(self.census(), (names, 0))
        self.assertEqual(self.census(), (names, 0))
        self.reference('Game/Main.h', '#include "Inline.cpp"\nint header2;\n')
        self.assertEqual(self.census(), (names, 0))
        atomic_json(self.root/bulk.RESULTS/'edits/Game/Extra.cpp.json', dict(version=1, edits=[dict(old='extra', new='x')]))
        self.assertEqual(self.census(), (names, 0))
        self.assertEqual(self.compiled, [names, ['Game/Extra.cpp']])

    def test_a_call_compiles_at_most_the_bound_and_a_pass_tries_nothing_while_sources_wait(self):
        with patch.object(bulk_join, 'CENSUS', 3):
            self.assertEqual(self.census(), (['Anim/Bundle.cpp', 'Game/Early.cpp', 'Game/Extra.cpp'], 1))
            self.assertEqual(self.census()[1], 0)
        self.assertEqual(self.compiled, [['Anim/Bundle.cpp', 'Game/Early.cpp', 'Game/Extra.cpp'], ['Sound/Null.cpp']])
        planner = SimpleNamespace(image=None)
        with patch.object(bulk_join, 'Original'), patch.object(bulk_join, 'census', return_value=({}, 1)), \
                patch.object(bulk_join, 'candidates', side_effect=AssertionError):
            self.assertEqual(bulk_join.align(self.snapshot, planner), 0)


class Gate(Fixture):
    """One candidate on an overlay. Compilation, scores and the unit judge are given."""

    SOURCE = 'Game/Extra.cpp'

    def setUp(self):
        super().setUp()
        self.corpus.refresh()
        self.area = self.root/'state/bulk/join'
        (self.area/'tree/Game').mkdir(parents=True)
        (self.area/'tree'/self.SOURCE).write_text('#line 1 "Game/Extra.cpp"\nint extra;\n')
        (self.area/'tree/Game/Main.cpp').write_text('#line 1 "Game/Main.cpp"\nint main_a;\n')
        # The main source defines g in record 33:1; the candidate defines f after it.
        self.program = original([symbol('g', 0x100, index=1), symbol('f', 0x200, 20, index=2),
                                 symbol('h', 0x700, 8, index=3), symbol('k', 0x050, 8, index=4)],
                                {1: ('anchored', 1, ()), 2: ('anchored', 1, ()), 3: ('bounded', 4, ()),
                                 4: ('anchored', 3, ())})
        self.rows = {self.SOURCE: self.row()}
        self.snapshot = bulk.Snapshot.__new__(bulk.Snapshot)
        self.snapshot.corpus, self.snapshot.units = self.corpus, self.corpus.units()
        self.snapshot.builds = {'reference:33:1': dict(status='ok', folder=self.root/'before', object_sha256='a')}
        self.snapshot.scores = {'reference:33:1': [['g', 0x100, 10, 'exact', 100]]}
        self.snapshot.exact = bulk.exact(self.snapshot.scores)
        self.history = {}
        self.planner = SimpleNamespace(history=self.history, path=self.root/'state/bulk/attempts.json')
        self.planner.allowed = lambda target, stamp: bulk_work.Planner.allowed(self.planner, target, stamp)
        self.planner.note = lambda *a, **k: bulk_work.Planner.note(self.planner, *a, **k)
        self.enterContext(patch.object(bulk, '_shared', SimpleNamespace(map=map)))
        self.enterContext(patch.object(bulk_join, 'defines', side_effect=lambda snapshot, record: {'g'} if record == '33:1'
                                       else None))
        self.enterContext(patch.object(bulk_join, '_globals', return_value={('g', 2)}))

    def row(self, names=('f',), record_name='Main.cpp'):
        """The census row of a source with global functions of the original and one weak function."""
        functions = [[n, 1, s.value, s.size] for n in names for s in self.program.functions[n]]
        return certain(self.program.evidence([(n, 1, 2, 10) for n in names]), names=list(names),
                       functions=functions+[['_ZN1T3getEv', 2, 0x900, 4]], globals=[[n, 2] for n in names],
                       record_name=record_name)

    def run_gate(self, after, now, then=None, status='ok', candidate=None, misplaced=False, others=None):
        """after: scores of the record's unit; now and then: exact addresses of the unit judge after and before."""
        sent = []

        def compile_all(corpus, units, overlay=None, area=None):
            sent.append((sorted(units), {n: p.read_text() for n, p in overlay.items()}))
            return {k: dict(status=status if k == 'reference:'+candidate_[1] else 'failed',
                            folder=self.root/'after', object_sha256='b', errors='x.cpp:1: error: no') for k in units}

        def judged(items):
            reason = 'misplaced function: claim is not an adjoining prefix, suffix or contiguous run' if misplaced else ''
            rows = dict(f=['exact', '', False] if 0x200 in now else ['different', reason, False])
            result = [dict(reason='', exact=now, rows=rows)]
            return result+([dict(reason='', exact=then if then is not None else {0x100: 10}, rows={})] if len(items) > 1 else [])
        candidate_ = candidate or (self.SOURCE, '33:1', 'after', 'A')
        with patch.object(bulk, 'compile_all', side_effect=compile_all), \
                patch.object(bulk, 'score', side_effect=lambda corpus, units, builds: {
                    k: after if k == 'reference:'+candidate_[1] else (others or {}).get(k, []) for k in units
                    if builds[k]['status'] == 'ok'}), \
                patch.object(bulk_join, 'judged', side_effect=judged):
            table = bulk_join.replay(self.snapshot, self.planner, [candidate_], self.rows, self.program, self.area)
        return table, sent

    def test_a_gain_in_both_views_is_kept_in_the_record_alone(self):
        table, sent = self.run_gate([['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'exact', 100]],
                                    {0x100: 10, 0x200: 20})
        self.assertEqual([(r['decision'], r['reason']) for r in table], [('kept', '')])
        units, files = sent[0]
        self.assertEqual(units, ['reference:33:1'])
        self.assertEqual(files['src/Game/Main.cpp'],
                         f'#line 1 "Game/Main.cpp"\n#include "Main.h"\nint main_a;\n\n{MARK} #include "Game/Extra.cpp"\n')
        self.assertEqual(files['src/Game/Extra.cpp'], '#line 1 "Game/Main.cpp"\nint extra;\n')
        self.assertEqual(bulk_join.read(self.config), {'33:1': dict(kind='A', sources=[
            dict(source=self.SOURCE, place='after', address=0x200)])})
        self.assertEqual((table[0]['corpus'], table[0]['unit']), (
            dict(before=[1, 10], after=[2, 30], lost=[0, 0]), dict(before=[1, 10], after=[2, 30], lost=[0, 0])))
        self.assertEqual(table[0]['verdicts'], {'exact': [1, 20], 'not reported': [1, 4]})
        self.assertEqual(self.history, {})
        self.assertFalse((self.root/bulk.RESULTS/'edits').exists())
        # Until the next measurement the record waits, and a kept source is no candidate again.
        self.assertEqual(self.run_gate([], {})[0], [])
        self.assertEqual(self.run_gate([], {}, candidate=('Game/Early.cpp', '33:1', 'before', 'A'))[0], [])

    def refused(self, *args, **kwargs):
        table, sent = self.run_gate(*args, **kwargs)
        self.assertEqual(bulk_join.read(self.config), {})
        self.assertEqual([r['final'] for r in self.history['join:'+self.SOURCE]], [True])
        return table[0], sent

    def test_a_candidate_which_the_census_does_not_give_is_refused_before_any_compilation(self):
        for candidate, reason in (((self.SOURCE, '33:1', 'before', 'A'), 'the census gives 33:1 A after'),
                                  ((self.SOURCE, '33:4', 'after', 'C'), 'the census gives 33:1 A after')):
            with self.subTest(candidate=candidate):
                table, sent = self.run_gate([], {}, candidate=candidate)
                self.assertEqual((table[0]['reason'], sent), (reason, []))
        self.rows[self.SOURCE] = self.row(names=('f', 'h'))
        self.history.clear()
        row, sent = self.refused([], {})
        self.assertEqual((row['reason'], sent), ('the census gives the source no place: spread: h in 33:4', []))
        self.rows[self.SOURCE]['class'] = 'unknown'
        self.assertEqual(self.run_gate([], {}, candidate=(self.SOURCE, '33:4', 'after', 'A'))[0][0]['reason'],
                         'the census gives the source no place: unknown: f in 33:1')

    def test_a_source_which_defines_the_function_of_a_placeholder_refuses_before_any_compilation(self):
        rows = [dict(unit='reference:33:9', file='Game/Nine.cpp', names=['k', 'f'], line='x')]
        atomic_json(self.root/bulk_place.RECORD, dict(version=1, placeholders=rows))
        row, sent = self.refused([], {})
        self.assertEqual((row['reason'], sent), ('the source defines the function of a placeholder: f', []))
        # A placeholder of another function leaves the candidate to the gate.
        self.history.clear()
        atomic_json(self.root/bulk_place.RECORD, dict(version=1, placeholders=[dict(rows[0], names=['k'])]))
        table, _ = self.run_gate([['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'exact', 100]],
                                 {0x100: 10, 0x200: 20})
        self.assertEqual([(r['decision'], r['reason']) for r in table], [('kept', '')])

    def test_a_claim_which_the_unit_judge_would_reject_refuses_before_any_compilation(self):
        gap = dict(section=1, kind=2)
        self.program.ownership = SimpleNamespace(claim=lambda key, definitions: [dict(
            gap=gap, side='before', valid=False, claimed=[dict(name='f', address=0x200), dict(name='g', address=0x100)],
            left=[dict(name='n', address=0x150), dict(name='o', address=0x050)])])
        row, sent = self.refused([], {})
        self.assertEqual((row['reason'], row['expected_misplaced'], sent),
                         ('the unit judge would find 1 functions misplaced: their gap holds 1 functions which the '
                          'object does not define, first n', [1, 20], []))

    def test_an_exact_function_lost_in_the_corpus_refuses(self):
        row, _ = self.refused([['g', 0x100, 10, 'different', 90], ['f', 0x200, 20, 'exact', 100]], {0x200: 20}, {})
        self.assertEqual(row['reason'], 'loses 1 exact functions of its units or breaks 0 files, first g')

    def test_a_function_lost_in_its_unit_refuses_also_where_another_unit_keeps_it_exact(self):
        self.snapshot.scores['reference:33:9'] = [['g', 0x100, 10, 'exact', 100]]
        self.snapshot.exact = bulk.exact(self.snapshot.scores)
        row, _ = self.refused([['g', 0x100, 10, 'different', 90], ['f', 0x200, 20, 'exact', 100]], {0x200: 20}, {})
        self.assertEqual((row['reason'], row['corpus']['lost']),
                         ('loses 1 exact functions of its units or breaks 0 files, first g', [1, 10]))

    def test_a_compiling_file_which_fails_refuses(self):
        self.snapshot.builds['reference:33:9'] = dict(status='ok', folder=self.root/'nine', object_sha256='c')
        self.snapshot.affected = lambda names: {k: self.snapshot.units['reference:33:1'] for k in
                                                ('reference:33:1', 'reference:33:9')}
        row, _ = self.refused([['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'exact', 100]], {0x100: 10, 0x200: 20})
        self.assertEqual(row['reason'], 'loses 0 exact functions of its units or breaks 1 files')

    def test_an_exact_function_lost_in_the_view_of_the_unit_judge_refuses(self):
        row, _ = self.refused([['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'exact', 100]], {0x200: 20})
        self.assertEqual((row['reason'], row['unit']['lost']), ('loses 1 functions which the unit judge counts exact', [1, 10]))

    def test_no_gain_in_the_corpus_refuses(self):
        row, _ = self.refused([['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'different', 80]], {0x100: 10, 0x200: 20})
        self.assertEqual(row['reason'], 'no gain in the corpus')

    def test_no_gain_in_the_view_of_the_unit_judge_refuses(self):
        row, _ = self.refused([['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'exact', 100]], {0x100: 10})
        self.assertEqual(row['reason'], "no gain in the unit judge's view")

    def test_a_function_of_the_source_which_the_unit_judge_finds_misplaced_refuses_despite_gains(self):
        row, _ = self.refused([['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'exact', 100]], {0x100: 10, 0x300: 5},
                              misplaced=True)
        self.assertEqual((row['reason'], row['misplaced_exact'], row['verdicts']['misplaced'], row['unit_gain']),
                         ('the unit judge finds 1 functions of the source misplaced', [1, 20], [1, 20], 5))

    def test_a_unit_which_does_not_compile_refuses(self):
        row, _ = self.refused([], {}, status='failed')
        self.assertEqual(row['reason'], 'the unit of the record does not compile: error: no')

    def test_a_name_which_differs_only_in_case_from_a_file_of_the_reference_is_refused(self):
        source = 'Game/main.cpp'
        self.rows[source] = dict(self.rows[self.SOURCE])
        (self.area/'tree'/source).write_text('#line 1 "x"\nint x;\n')
        table, sent = self.run_gate([], {}, candidate=(source, '33:1', 'after', 'A'))
        self.assertEqual((table[0]['reason'], sent),
                         ('the name Game/main.cpp equals a file of the reference or differs from one only in case', []))
        self.reference('Sound/dummy.cpp', 'int d;\n')
        (self.area/'tree/Sound').mkdir()
        (self.area/'tree/Sound/Null.cpp').write_text('#line 1 "Sound/Null.cpp"\nint null;\n')
        self.rows['Sound/Null.cpp'] = self.row(record_name='Dummy.cpp')
        self.rows['Sound/Null.cpp'].update(record='33:4', evidence=[dict(e, record='33:4') for e in
                                                                    self.rows['Sound/Null.cpp']['evidence']])
        table, sent = self.run_gate([], {}, candidate=('Sound/Null.cpp', '33:4', 'after', 'C'))
        self.assertEqual((table[0]['reason'], sent),
                         ('the name Sound/Dummy.cpp equals a file of the reference or differs from one only in case', []))

    def test_a_record_without_a_unit_compiles_the_source_as_its_unit(self):
        self.rows['Anim/Bundle.cpp'] = self.row(record_name='Bundle.cpp')
        self.rows['Anim/Bundle.cpp'].update(record='33:3', evidence=[dict(e, record='33:3') for e in
                                                                     self.rows['Anim/Bundle.cpp']['evidence']])
        (self.area/'tree/Anim').mkdir()
        (self.area/'tree/Anim/Bundle.cpp').write_text('#line 1 "Anim/Bundle.cpp"\nint bundle;\n')
        table, sent = self.run_gate([['f', 0x200, 20, 'exact', 100]], {0x200: 20},
                                    candidate=('Anim/Bundle.cpp', '33:3', 'main', 'B'))
        self.assertEqual([r['decision'] for r in table], ['kept'])
        self.assertEqual(sent[0][0], ['reference:33:3'])
        self.assertEqual(table[0]['unit']['before'], [0, 0])
        self.assertEqual(bulk_join.read(self.config)['33:3']['kind'], 'B')

    def test_a_generated_main_source_holds_the_line_of_a_source_of_another_name(self):
        self.rows['Sound/Null.cpp'] = self.row(record_name='Dummy.cpp')
        self.rows['Sound/Null.cpp'].update(record='33:4', evidence=[dict(e, record='33:4') for e in
                                                                    self.rows['Sound/Null.cpp']['evidence']])
        (self.area/'tree/Sound').mkdir()
        (self.area/'tree/Sound/Null.cpp').write_text('#line 1 "Sound/Null.cpp"\nint null;\n')
        table, sent = self.run_gate([['f', 0x200, 20, 'exact', 100]], {0x200: 20},
                                    candidate=('Sound/Null.cpp', '33:4', 'after', 'C'))
        self.assertEqual([r['decision'] for r in table], ['kept'])
        self.assertEqual(sent[0][1]['src/Sound/Dummy.cpp'], f'#line 1 "Sound/Dummy.cpp"\n\n{MARK} #include "Sound/Null.cpp"\n')
        self.assertEqual(bulk_join.read(self.config)['33:4'], dict(kind='C', main='Sound/Dummy.cpp', sources=[
            dict(source='Sound/Null.cpp', place='after', address=0x200)]))

    def test_a_refusal_is_final_for_its_stamp_and_a_changed_source_or_main_text_is_tried_again(self):
        self.refused([['g', 0x100, 10, 'exact', 100]], {0x100: 10})
        table, sent = self.run_gate([['g', 0x100, 10, 'exact', 100]], {0x100: 10})
        self.assertEqual((table, sent), ([], []))
        (self.area/'tree'/self.SOURCE).write_text('#line 1 "Game/Extra.cpp"\nint extra2;\n')
        table, _ = self.run_gate([['g', 0x100, 10, 'exact', 100]], {0x100: 10})
        self.assertEqual(len(table), 1)
        self.assertEqual(self.run_gate([['g', 0x100, 10, 'exact', 100]], {0x100: 10})[0], [])
        tree = self.root/'state/bulk/tree/src/Game/Main.cpp'
        tree.write_text(tree.read_text().replace('main_a', 'main_b'))
        self.assertEqual(len(self.run_gate([['g', 0x100, 10, 'exact', 100]], {0x100: 10})[0]), 1)

    def test_a_record_takes_one_candidate_in_a_pass(self):
        self.rows['Game/Early.cpp'] = dict(self.rows[self.SOURCE])
        (self.area/'tree/Game/Early.cpp').write_text('#line 1 "Game/Early.cpp"\nint early;\n')
        after = [['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'exact', 100]]
        with patch.object(bulk, 'compile_all', side_effect=lambda corpus, units, overlay=None, area=None: {
                k: dict(status='ok', folder=self.root/'after', object_sha256='b') for k in units}), \
                patch.object(bulk, 'score', side_effect=lambda corpus, units, builds: {k: after for k in units}), \
                patch.object(bulk_join, 'judged', return_value=[dict(reason='', exact={0x100: 10, 0x200: 20}, rows={}),
                                                                dict(reason='', exact={0x100: 10}, rows={})]):
            table = bulk_join.replay(self.snapshot, self.planner, [(self.SOURCE, '33:1', 'after', 'A'),
                                                                    ('Game/Early.cpp', '33:1', 'after', 'A')],
                                     self.rows, self.program, self.area)
        self.assertEqual([r['source'] for r in table], [self.SOURCE])

    def test_without_a_shared_pool_the_step_opens_its_own_for_the_unit_judge_and_none_within_one(self):
        after = [['g', 0x100, 10, 'exact', 100], ['f', 0x200, 20, 'exact', 100]]
        opened, judged = [], []

        def pool(function, items):
            judged.append((function, [item[1] for item in items]))
            return [dict(reason='', exact={0x100: 10, 0x200: 20}, rows={}), dict(reason='', exact={0x100: 10}, rows={})]

        @contextlib.contextmanager
        def scoring(config):
            opened.append(config)
            with patch.object(bulk, '_shared', SimpleNamespace(map=pool)):
                yield
        for shared in (None, SimpleNamespace(map=pool)):
            with self.subTest(shared=shared):
                opened.clear()
                judged.clear()
                self.planner.history.clear()
                with patch.object(bulk, '_shared', shared), patch.object(bulk, 'scoring', scoring), \
                        patch.object(bulk, 'compile_all', side_effect=lambda corpus, units, overlay=None, area=None: {
                            k: dict(status='ok', folder=self.root/'after', object_sha256='b') for k in units}), \
                        patch.object(bulk, 'score',
                                     side_effect=lambda corpus, units, builds: dict.fromkeys(units, after)):
                    table = bulk_join.replay(self.snapshot, self.planner, [(self.SOURCE, '33:1', 'after', 'A')],
                                             self.rows, self.program, self.area)
                    self.assertIs(bulk._shared, shared)
                self.assertEqual(opened, [] if shared else [self.config])
                self.assertEqual(judged, [(bulk_join._judged, [1, 1])])
                self.assertEqual([r['decision'] for r in table], ['kept'])
                (self.root/bulk_join.RECORD).unlink()


class LocalJudges(unittest.TestCase):
    """The unit judge of a trial runs in the local judge processes of the pass, never on a judge host."""

    def setUp(self):
        self.objects = local_judges.Objects(self.enterContext(tempfile.TemporaryDirectory()))
        self.expected = self.objects.expected(bulk_join._judged)
        # Exact, unverified and different functions, and an object which the judge cannot use.
        self.assertEqual([len(r['exact']) for r in self.expected], [2, 1, 1, 1, 0])
        self.assertTrue(self.expected[-1]['reason'])

    def test_the_processes_of_the_pass_hold_the_original_and_its_measurement(self):
        with local_judges.scoring(self.objects.config()) as shared:
            self.assertIsInstance(shared, ProcessPoolExecutor)
            self.assertEqual(bulk_join.judged(self.objects.items), self.expected)
        self.assertEqual(self.objects.scores(), [])

    def test_with_judge_hosts_the_unit_judge_never_reaches_a_host_and_saves_no_score(self):
        with local_judges.scoring(self.objects.config(hosts=True)) as shared:
            self.assertIsInstance(shared, judge_hosts.Dispatcher)
            host, = shared.hosts
            self.assertEqual((host.dropped, host.greeted), (None, 1))
            self.assertEqual(bulk_join.judged(self.objects.items), self.expected)
            self.assertEqual((shared.runs, host.count, shared.audited, shared.copies), (0, 0, 0, 0))
        self.assertEqual(self.objects.scores(), [])

    def test_a_judge_process_reads_the_original_and_the_measurement_of_its_load(self):
        original, measurement = object(), object()
        with patch.multiple(bulk_rows, _original=original, _measurement=measurement), \
                patch('match.unit.run_unit', side_effect=Unusable('stop')) as run:
            self.assertEqual(bulk_join._judged(self.objects.items[0])['reason'], 'stop')
        self.assertIs(run.call_args.args[0], original)
        self.assertIs(run.call_args.kwargs['_measurement'], measurement)

    def test_the_unit_judge_needs_the_judge_processes_of_a_pass(self):
        with self.assertRaisesRegex(RuntimeError, 'scoring'):
            bulk_join.judged(self.objects.items)


class Bound(unittest.TestCase):
    def test_a_pass_tries_at_most_the_bound_of_allowed_candidates_of_distinct_records(self):
        found = [(f'S{n}.cpp', f'33:{n // 2}', 'after', 'A') for n in range(40)]
        refused = {'join:S0.cpp'}
        planner = SimpleNamespace(allowed=lambda target, stamp: target not in refused, image=None)
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        snapshot = SimpleNamespace(corpus=SimpleNamespace(config=SimpleNamespace(root=root), profile=dict(units={})))
        with patch.object(bulk_join, 'Original'), patch.object(bulk_join, 'census', return_value=({}, 0)), \
                patch.object(bulk_join, 'candidates', return_value=found), \
                patch.object(bulk_join, 'converted', return_value='text'), \
                patch.object(bulk_join, 'replay', return_value=[dict(decision='kept'), dict(decision='refused')]) as replay:
            self.assertEqual(bulk_join.align(snapshot, planner), 1)
        chosen = replay.call_args.args[2]
        self.assertEqual(len(chosen), bulk_join.BOUND)
        self.assertEqual([c[0] for c in chosen][:3], ['S1.cpp', 'S2.cpp', 'S4.cpp'])
        self.assertEqual(len({c[1] for c in chosen}), len(chosen))


class Marks(unittest.TestCase):
    def test_the_line_of_a_joined_source_is_no_mark_of_an_installation(self):
        from recon import bulk_marks
        text = f'{MARK} #include "Game/Early.cpp"\n#line 1 "Game/Main.cpp"\nint f()\n{{\n}}\n'
        marked = bulk_marks.annotate(text, {text.index('{'): '/* RECON: different 33:9 */'}, '33:1')
        self.assertTrue(marked.startswith(f'/* RECON: partial 33:1 */ {MARK} #include "Game/Early.cpp"\n'))
        self.assertEqual(bulk_marks.strip(marked), text)
        self.assertEqual(bulk._INCLUDE.findall(marked), ['Game/Early.cpp'])
        with self.assertRaises(ReconError):
            bulk_marks.annotate(marked, {}, '33:1')


class Record(unittest.TestCase):
    def test_the_record_is_sorted_and_its_sources_in_address_order(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        config = SimpleNamespace(root=root)
        bulk_join.save(config, {'33:9': dict(kind='A', sources=[dict(source='b.cpp', place='after', address=9),
                                                                dict(source='a.cpp', place='before', address=3)]),
                                '33:10': dict(kind='B', sources=[dict(source='c.cpp', place='main', address=1)])})
        value = json.loads((root/bulk_join.RECORD).read_text())
        self.assertEqual(list(value['records']), ['33:10', '33:9'])
        self.assertEqual([s['source'] for s in value['records']['33:9']['sources']], ['a.cpp', 'b.cpp'])
        self.assertEqual(bulk_join.read(config), value['records'])

    def test_an_invalid_record_is_refused(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        config = SimpleNamespace(root=root)
        for row in (dict(kind='A', sources=[dict(source='a.cpp', place='main', address=1)]),
                    dict(kind='B', sources=[dict(source='a.cpp', place='main', address=1)]*2),
                    dict(kind='C', sources=[dict(source='a.cpp', place='after', address=1)]),
                    dict(kind='D', sources=[dict(source='a.cpp', place='after', address=1)]),
                    dict(kind='A', sources=[dict(source='../a.cpp', place='after', address=1)])):
            with self.subTest(row=row):
                atomic_json(root/bulk_join.RECORD, dict(version=1, records={'33:1': row}))
                with self.assertRaises(ReconError):
                    bulk_join.read(config)


if __name__ == '__main__':
    unittest.main()
