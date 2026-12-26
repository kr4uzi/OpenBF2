"""The include of <iostream> where the original file holds its stream object: places, offers, notes and the gate."""
import contextlib
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_context, bulk_iostream, bulk_lines, bulk_work


class Notes:
    """The attempts of a planner without the original program."""
    allowed, note = bulk_work.Planner.allowed, bulk_work.Planner.note

    def __init__(self, root, image):
        self.history, self.path, self.image = {}, root/'attempts.json', image


def symbol(name, scope, kind=1, binding=0, value=0, size=0):
    return SimpleNamespace(name=name, scope=scope, kind=kind, binding=binding, value=value, size=size, section=1)


SOURCE = ' \n#include "A.h"\n#include "B.h"\n\nint f() { return 1; }\n'


class Places(unittest.TestCase):
    def test_the_places_come_in_their_order_and_take_free_lines(self):
        text = ' \n#include "A.h"\n\n#define X 1\n\n#include "B.h"\n#include <vector>\n\nint f() { return 1; }\n'
        found = bulk_iostream.places(text, 'Game/A.cpp')
        self.assertEqual([p[0] for p in found], ['first', 'own', 'other', 'last'])
        texts = [bulk_iostream.insert(text, row, after) for _, row, after in found]
        # No line moves where a free line stands at the place.
        self.assertEqual([t.count('\n') for t in texts], [text.count('\n')]*4)
        self.assertEqual([t.split('\n').index(bulk_iostream.LINE) for t in texts], [0, 2, 4, 7])

    def test_places_which_lead_to_the_same_place_are_given_once(self):
        # The header of the file comes first, so the place after it is the place before the first other include.
        found = bulk_iostream.places(SOURCE, 'Game/A.cpp')
        self.assertEqual([p[0] for p in found], ['first', 'own', 'last'])
        # Without a header of the same name there is none after it.
        self.assertEqual([p[0] for p in bulk_iostream.places(SOURCE, 'Game/C.cpp', 'src/Game/c.cpp')],
                         ['first', 'last'])
        # The record can spell the name of the file differently.
        self.assertEqual([p[0] for p in bulk_iostream.places(SOURCE, 'Game/Alpha.cpp', 'src/Game/a.cpp')],
                         ['first', 'own', 'last'])

    def test_an_include_under_a_condition_moves_the_place_out_of_its_group(self):
        text = ('#if _WIN32\n#include <windows.h>\n#endif\n#include "A.h"\n#ifdef _LINUX\n#include <unistd.h>\n#endif\n'
                'int f();\n')
        self.assertEqual([p[:2] for p in bulk_iostream.places(text, 'B.cpp')], [('first', 0), ('last', 7)])

    def test_a_header_takes_the_include_inside_its_guard(self):
        text = '#ifndef A_H\n#define A_H\n\n#include "Base.h"\nclass A {};\n#endif\n'
        place, row, after = bulk_iostream.places(text, 'A.h')[0]
        self.assertEqual((place, row), ('first', 3))
        self.assertEqual(bulk_iostream.insert(text, row, after).split('\n')[2], bulk_iostream.LINE)
        bare = '#ifndef A_H\n#define A_H\n\nclass A {};\n#endif\n'
        self.assertEqual(bulk_iostream.insert(bare, *bulk_iostream.places(bare, 'A.h')[0][1:]).split('\n')[2],
                         bulk_iostream.LINE)

    def test_without_a_free_line_a_line_directive_keeps_every_number(self):
        text = '#include "A.h"\n#include "B.h"\nint f() { assert(0); return __LINE__; }\n'
        new = bulk_iostream.insert(text, 1)
        self.assertEqual(new.split('\n')[1:3], [bulk_iostream.LINE, '#line 2'])
        numbers = dict(zip(new.split('\n'), bulk_lines.numbering(new)))
        self.assertEqual({row: n for row, n in zip(text.split('\n'), bulk_lines.numbering(text))},
                         {row: numbers[row] for row in text.split('\n')})

    def test_the_include_at_the_end_of_a_file_keeps_its_final_line_break(self):
        # The last include is the last line, or the condition around it ends the file.
        for text in ('#include "A.h"\nint f() { return 1; }\n\n#include "a.inl"\n',
                     '#include "A.h"\n#ifdef X\n#include "a.inl"\n#endif\n'):
            place, row, after = bulk_iostream.places(text, 'C.cpp')[-1]
            new = bulk_iostream.insert(text, row, after)
            self.assertEqual((place, new), ('last', text+bulk_iostream.LINE+'\n'))
            self.assertEqual(bulk.apply(text, [bulk_iostream.changes(text, new)]), (new, []))
            # The register places can still write their stub at the end of the file.
            self.assertTrue(bulk_context.insert(new, {bulk_context.END: 'S'}).endswith(bulk_iostream.LINE+'\nS\n'))

    def test_a_line_within_a_comment_or_after_a_continued_line_is_not_free(self):
        text = '/* one\n\n*/\n#define X \\\n\n#include "A.h"\n'
        rows = bulk_iostream._rows(text)
        self.assertEqual([free for _, free, _ in rows], [False, False, False, False, False, False, True])

    def test_the_include_takes_the_free_line_next_to_the_include_it_follows_or_precedes(self):
        # The notes are kept by the text after the insertion, so the line which the include takes is fixed.
        text = '#include "A.h"\n\n\n#include "B.h"\n'
        self.assertEqual(bulk_iostream.insert(text, 1, after=True).split('\n').index(bulk_iostream.LINE), 1)
        self.assertEqual(bulk_iostream.insert(text, 3).split('\n').index(bulk_iostream.LINE), 2)

    def test_an_include_within_braces_gives_no_place(self):
        # Braces of directives, also on their continued lines, are no code.
        text = ('#include "A.h"\n#define OPEN {\n#define WIDE \\\n  {\nnamespace n {\n#include "Z.inl"\n}\n'
                '#include "B.h"\nnamespace m {\n#include "Y.inl"\n}\n')
        self.assertEqual(bulk_iostream._depths(bulk_iostream._rows(text)), [0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0])
        self.assertEqual(bulk_iostream.places(text, 'C.cpp'), [('first', 0, False), ('last', 8, True)])

    def test_the_replacement_occurs_once_and_leads_to_the_target(self):
        text = '\n#include "A.h"\n\n#include "A.h"\n'
        for row in (0, 2):
            new = bulk_iostream.insert(text, row)
            change = bulk_iostream.changes(text, new)
            self.assertEqual(text.count(change['old']), 1)
            self.assertEqual(bulk.apply(text, [change]), (new, []))


class Step(unittest.TestCase):
    """Units a and b of files whose original holds the stream object, c of a file without it."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.texts = {'a.cpp': SOURCE, 'b.cpp': SOURCE.replace('A.h', 'Bee.h'), 'c.cpp': SOURCE, 'A.h': '',
                      'B.h': '', 'Bee.h': ''}
        self.closures = {'src/a.cpp': {'src/a.cpp', 'src/A.h', 'src/B.h'},
                         'src/b.cpp': {'src/b.cpp', 'src/Bee.h', 'src/B.h'},
                         'src/c.cpp': {'src/c.cpp', 'src/A.h', 'src/B.h'}}
        corpus = SimpleNamespace(config=SimpleNamespace(root=self.root), text=self.texts.get,
                                 closure=lambda name: self.closures.get(name, {name}))
        self.units = {k: dict(name=f'src/{k}.cpp', path=f'src/{k}.cpp', origin='reference', set='cpp', record=r)
                      for k, r in (('a', '9:1'), ('b', '9:2'), ('c', '9:3'))}
        self.snapshot = SimpleNamespace(corpus=corpus, units=self.units, exact={1: 8},
                                        builds={k: dict(status='ok', folder=self.root/k) for k in self.units},
                                        scores={'a': [['f', 1, 8, 'exact', 100]], 'b': [], 'c': []})
        # The trial compiles reference units only.
        self.snapshot.affected = lambda names: {
            k: u for k, u in self.units.items()
            if u['origin'] == 'reference' and {'src/'+n for n in names} & self.closures.get(u['name'], {u['name']})}
        for key in self.units:
            self.object(key, 100)
        image = SimpleNamespace(symtab=[
            symbol(bulk_iostream.OBJECT, (9, 1)), symbol(bulk_iostream.OBJECT, (9, 2)),
            symbol('__tcf_0', (9, 1), kind=2, value=20, size=16), symbol('__tcf_0', (9, 2), kind=2, value=40, size=16),
            symbol('_GLOBAL__I_g', (9, 2), kind=2, value=50, size=31)])
        self.planner = Notes(self.root, image)
        self.objects = {}

        def read(path):
            if not path.is_file():
                raise FileNotFoundError(path)
            return SimpleNamespace(symtab=self.objects.get(path.parent.name, []))
        self.enterContext(patch.object(bulk_iostream.ELF, 'read', side_effect=read))
        self.enterContext(patch.object(bulk, 'scoring', side_effect=lambda config: contextlib.nullcontext()))
        self.enterContext(patch.object(bulk_iostream, 'log'))

    def object(self, key, size):
        """The object of a unit, of this size."""
        (self.root/key).mkdir(exist_ok=True)
        (self.root/key/'unit.o').write_bytes(bytes(size))

    def add(self, key, record, name, origin='reference', status='ok', scores=(), object=True):
        """Another unit of a file whose original holds the stream object and its generated functions."""
        self.units[key] = dict(name=name, path=name, origin=origin, set='cpp', record=record)
        self.snapshot.builds[key] = dict(status=status, folder=self.root/key)
        self.snapshot.scores[key] = list(scores)
        self.planner.image.symtab += [symbol(bulk_iostream.OBJECT, tuple(map(int, record.split(':')))),
                                      symbol('__tcf_0', tuple(map(int, record.split(':'))), kind=2,
                                             value=100+len(self.units), size=16)]
        if object:
            self.object(key, 100)

    def step(self, works=lambda key, text: True, refuse=None, lose=(), gate_lose=(), breaks=lambda key, text: False,
             close=50):
        """One pass. A unit gains its __tcf_0 where `works` holds for its text after the trial; its build fails
        where `breaks` does. Its exact function falls to `close` percent where `lose` names it, and in the trials
        of the gate also where `gate_lose` does. Without `refuse` the gate of the stage decides; with it the gate
        refuses these proposals."""
        tried = []

        def trial(snapshot, changes, area, units=None, keep=False):
            if area.name != 'gate':
                tried.append(sorted(changes))
            affected = snapshot.affected(changes)
            scores, builds = {}, {}
            for key in affected:
                name = self.units[key]['name'].removeprefix('src/')
                text, _ = bulk.apply(self.texts[name], changes.get(name, []))
                builds[key] = dict(status='failed' if breaks(key, text) else 'ok')
                if builds[key]['status'] != 'ok':
                    # A failed build has no scores.
                    continue
                gone = key in lose or area.name == 'gate' and key in gate_lose
                rows = [r[:3]+['different', close] if gone and r[3] == 'exact' else r for r in snapshot.scores[key]]
                if works(key, text):
                    rows.append(['__tcf_0', 20 if key == 'a' else 40, 16, 'exact', 100])
                scores[key] = rows
            return affected, builds, scores

        def gate(snapshot, items):
            if refuse is None:
                return real(snapshot, items)
            return [i['id'] for i in items if i['id'] not in refuse], {i['id']: refuse[i['id']] for i in items
                                                                     if i['id'] in refuse}
        real = bulk.accept
        with patch.object(bulk, 'trial', side_effect=trial), patch.object(bulk, 'accept', side_effect=gate) as accept, \
                patch.object(bulk, 'save_edits') as self.saved, patch.object(bulk, 'log'):
            count = bulk_iostream.align(self.snapshot, self.planner)
        return count, tried, [i['id'] for i in accept.call_args[0][1]] if accept.called else None

    def notes(self):
        return {k: [r['outcome'] for r in rows] for k, rows in self.planner.history.items()}

    def test_units_of_files_with_the_stream_object_get_the_include_at_the_first_place(self):
        self.assertEqual([row[:2] for row in bulk_iostream.candidates(self.snapshot, self.planner.image)],
                         [('b', 'b.cpp'), ('a', 'a.cpp')])
        count, tried, offered = self.step()
        self.assertEqual((count, tried, offered), (2, [['a.cpp', 'b.cpp']], ['iostream:b.cpp', 'iostream:a.cpp']))
        self.assertEqual(self.planner.history, {})

    def test_an_object_which_holds_the_stream_object_or_a_source_with_the_include_is_left_alone(self):
        self.objects['a'] = [symbol(bulk_iostream.OBJECT, None)]
        self.texts['b.cpp'] = '#include <iostream>\n'+self.texts['b.cpp']
        self.assertEqual(bulk_iostream.candidates(self.snapshot, self.planner.image), [])
        self.assertEqual(self.step(), (0, [], None))

    def test_a_generated_main_source_without_text_of_its_own_takes_no_include(self):
        # The main source of joined sources of kind C: the tree writes it anew from its record, so an edit of it
        # would not last.
        self.add('d', '9:4', 'src/d.cpp')
        self.texts['d.cpp'] = ''
        self.assertEqual([row[:2] for row in bulk_iostream.candidates(self.snapshot, self.planner.image)],
                         [('b', 'b.cpp'), ('a', 'a.cpp')])
        count, tried, offered = self.step()
        self.assertEqual((count, tried, offered), (2, [['a.cpp', 'b.cpp']], ['iostream:b.cpp', 'iostream:a.cpp']))
        self.assertEqual(self.planner.history, {})

    def test_a_place_without_a_gain_or_with_a_loss_gives_way_to_the_next_one(self):
        # The include works for a only after its own header, and b loses its exact function at both of its places:
        # B.h is its own header, and the place after it is also the last one.
        self.snapshot.scores['b'] = [['g', 3, 8, 'exact', 100]]
        self.snapshot.exact[3] = 8
        count, tried, offered = self.step(works=lambda key, text: key == 'a' and text.split('\n')[2] == bulk_iostream.LINE,
                                          lose={'b'})
        self.assertEqual((count, offered), (1, ['iostream:a.cpp']))
        self.assertEqual(tried, [['a.cpp', 'b.cpp'], ['a.cpp', 'b.cpp']])
        self.assertEqual(self.notes(), {'iostream:a.cpp': ['first: no function becomes exact'],
                                 'iostream:b.cpp': ['first: loses 1 exact functions or breaks 0 files',
                                                    'own: loses 1 exact functions or breaks 0 files']})

    def test_a_second_pass_proposes_nothing_which_was_tried(self):
        never = dict(works=lambda key, text: False)
        self.assertEqual(self.step(**never)[0], 0)
        count, tried, offered = self.step(**never)
        self.assertEqual((count, tried, offered), (0, [], None))
        self.assertTrue(all(r.get('final') for rows in self.planner.history.values() for r in rows))
        # A changed text gets its offers again.
        self.texts['a.cpp'] += '// More.\n'
        self.assertEqual(self.step(**never)[1][0], ['a.cpp'])

    def test_a_refusal_of_the_gate_keeps_nothing_of_the_refused_proposal_and_is_final(self):
        # The gate of the stage finds that a loses its exact function, which the trial of the step did not show.
        count, _, offered = self.step(gate_lose={'a'})
        self.assertEqual((count, offered), (1, ['iostream:b.cpp', 'iostream:a.cpp']))
        _, saved = self.saved.call_args[0]
        self.assertEqual(list(saved), ['b.cpp'])
        self.assertEqual([(r['outcome'], r.get('final')) for r in self.planner.history['iostream:a.cpp']],
                         [('first: loses 1 exact functions or breaks 0 files', True)])
        self.assertNotIn('iostream:b.cpp', self.planner.history)
        # The next pass offers the next place of a. The accepted edit put the include into b.
        self.texts['b.cpp'] = bulk.apply(self.texts['b.cpp'], saved['b.cpp'])[0]
        self.assertEqual(self.step(gate_lose={'a'})[1], [['a.cpp']])
        self.saved.assert_not_called()
        self.assertEqual(len(self.planner.history['iostream:a.cpp']), 2)

    def test_a_proposal_which_the_gate_did_not_try_alone_comes_again(self):
        count, _, _ = self.step(refuse={'iostream:a.cpp': 'conflicts with other edits, not tried alone'})
        self.assertEqual((count, self.planner.history), (1, {}))

    def test_a_pass_tries_a_bounded_number_of_units_with_the_most_open_bytes_first(self):
        with patch.object(bulk_iostream, 'UNITS', 1):
            self.assertEqual(self.step(), (1, [['b.cpp']], ['iostream:b.cpp']))

    def test_a_shared_header_comes_once_no_unit_has_another_place(self):
        self.texts['Bee.h'] = '#ifndef BEE_H\n#define BEE_H\n\n#endif\n'
        # B.h is read by c, whose original file has no stream object. Only b reads Bee.h.
        with patch.object(bulk_iostream, 'SHARED', 1):
            self.assertEqual(self.step(works=lambda key, text: False)[0], 0)
            count, tried, offered = self.step(works=lambda key, text: True)
        self.assertEqual(tried, [['Bee.h']])
        self.assertEqual((count, offered), (1, ['iostream:Bee.h']))
        _, saved = self.saved.call_args[0]
        self.assertEqual(saved['Bee.h'][0]['new'].split('\n')[0], bulk_iostream.LINE)

    def test_failed_builds_c_sources_and_generated_modules_are_no_candidates(self):
        # A failed build has no object.
        self.add('f', '9:6', 'src/f.cpp', status='failed', object=False)
        self.add('d', '9:4', 'src/d.c')
        self.add('e', '9:5', 'console/e.cpp', origin='console')
        self.texts.update({'f.cpp': SOURCE, 'd.c': SOURCE, 'console/e.cpp': SOURCE})
        self.assertEqual([row[0] for row in bulk_iostream.candidates(self.snapshot, self.planner.image)], ['b', 'a'])

    def test_a_unit_without_open_bytes_is_not_tried(self):
        # The generated function of a is exact through another unit.
        self.snapshot.scores['c'] = [['__tcf_0', 20, 16, 'exact', 100]]
        self.snapshot.exact[20] = 16
        self.assertEqual(bulk_iostream.candidates(self.snapshot, self.planner.image)[-1], ('a', 'a.cpp', 0))
        self.assertEqual(self.step(), (1, [['b.cpp']], ['iostream:b.cpp']))

    def test_open_bytes_per_byte_of_object_come_first_and_records_installed_elsewhere_last(self):
        # b has more open bytes, a more of them per byte of its object.
        self.object('a', 10)
        self.object('b', 1000)
        self.assertEqual([row[0] for row in bulk_iostream.candidates(self.snapshot, self.planner.image)], ['a', 'b'])
        # The generated module of the record of a has more exact bytes, so an installation takes it.
        self.add('console:9:1', '9:1', 'console/a.cpp', origin='console', scores=[['g', 5, 100, 'exact', 100]])
        self.assertEqual([row[0] for row in bulk_iostream.candidates(self.snapshot, self.planner.image)], ['b', 'a'])

    def test_a_broken_build_closes_the_place_and_the_next_one_follows(self):
        # b has no exact function to lose: its broken build alone closes the place.
        count, tried, offered = self.step(breaks=lambda key, text: key == 'b' and text.startswith(bulk_iostream.LINE))
        self.assertEqual((count, offered), (2, ['iostream:a.cpp', 'iostream:b.cpp']))
        self.assertEqual(tried, [['a.cpp', 'b.cpp'], ['b.cpp']])
        self.assertEqual(self.notes(), {'iostream:b.cpp': ['first: loses 0 exact functions or breaks 1 files']})

    def test_a_loss_which_the_gate_would_excuse_closes_the_place(self):
        # b gains 16 bytes and its exact function of 8 bytes stays 95 % equal: the gate excuses such a loss.
        self.snapshot.scores['b'] = [['g', 3, 8, 'exact', 100]]
        self.snapshot.exact[3] = 8
        count, tried, offered = self.step(works=lambda key, text: key == 'b', lose={'b'}, close=95)
        self.assertEqual((count, offered), (0, None))
        self.assertEqual(self.notes()['iostream:b.cpp'], ['first: loses 1 exact functions or breaks 0 files',
                                                          'own: loses 1 exact functions or breaks 0 files'])

    def test_a_shared_header_waits_while_a_unit_has_a_place(self):
        self.texts['Bee.h'] = '#ifndef BEE_H\n#define BEE_H\n\n#endif\n'
        never = dict(works=lambda key, text: False)
        with patch.object(bulk_iostream, 'SHARED', 1):
            self.step(**never)
            # A changed text of a gives it its places again.
            self.texts['a.cpp'] += '// More.\n'
            self.assertEqual(self.step(**never)[1], [['a.cpp']]*3)
            self.assertEqual(self.step(**never)[1], [['Bee.h']])
            # Once the header was tried in vain, no other header comes.
            self.closures['src/b.cpp'].add('src/Cee.h')
            self.texts['Cee.h'] = '#ifndef CEE_H\n#define CEE_H\n\n#endif\n'
            self.assertEqual(self.step(**never), (0, [], None))

    def test_a_unit_of_a_file_without_the_stream_object_refuses_its_headers_also_while_it_fails(self):
        # c reads Bee.h. Once it compiles again, an include there would give it a stream object which its
        # original file lacks.
        self.closures['src/c.cpp'].add('src/Bee.h')
        self.snapshot.builds['c']['status'] = 'failed'
        with patch.object(bulk_iostream, 'SHARED', 1):
            self.assertIsNone(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}))
            self.closures['src/c.cpp'] = {'src/c.cpp'}
            self.assertEqual(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}), 'B.h')
            # A failing unit of a file with the object does not count among the readers.
            self.snapshot.builds['b']['status'] = 'failed'
            self.assertEqual(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}), 'A.h')
            # A failing unit without its source reads nothing.
            self.units['g'] = dict(name='src/g.cpp', path='src/g.cpp', origin='reference', set='cpp', record='9:9')
            self.snapshot.builds['g'] = dict(status='failed', folder=self.root/'g')
            closure = self.snapshot.corpus.closure

            def missing(name):
                if name == 'src/g.cpp':
                    raise FileNotFoundError(name)
                return closure(name)
            self.snapshot.corpus.closure = missing
            self.assertEqual(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}), 'A.h')

    def test_a_shared_header_without_text_is_closed_by_a_final_note(self):
        # Bee.h is empty: no replacement of whole lines leads to the include.
        never = dict(works=lambda key, text: False)
        with patch.object(bulk_iostream, 'SHARED', 1):
            self.step(**never)
            self.assertEqual(self.step(**never), (0, [], None))
            self.assertEqual(self.step(**never), (0, [], None))
        self.assertEqual([(r['outcome'], r.get('final')) for r in self.planner.history['iostream:Bee.h']],
                         [('shared: no unique place', True)])

    def test_a_shared_header_is_read_by_few_units_and_by_no_generated_module_and_can_be_written(self):
        # A landed unit compiles the files of the checkout, so it does not read the header of the tree.
        self.add('landed:9:8', '9:8', 'src/l.cpp', origin='landed')
        self.closures['src/l.cpp'] = {'src/l.cpp', 'src/Bee.h'}
        # Only b reads Bee.h, fewer than SHARED units.
        self.assertIsNone(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}))
        with patch.object(bulk_iostream, 'SHARED', 1):
            self.assertEqual(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}), 'Bee.h')
            with patch.object(bulk_iostream, 'UNITS', 0):
                self.assertIsNone(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}))
            # The trial cannot overlay a landed file.
            self.closures['src/b.cpp'] = {'src/b.cpp', 'src/B.h', 'src/Platform/X87Compat.h'}
            self.assertIsNone(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}))
            # It does not compile a generated module which reads the header.
            self.closures['src/b.cpp'] = {'src/b.cpp', 'src/B.h', 'src/Bee.h'}
            self.add('console:9:7', '9:7', 'console/m.cpp', origin='console')
            self.closures['console/m.cpp'] = {'console/m.cpp', 'src/Bee.h'}
            self.assertIsNone(bulk_iostream.shared(self.snapshot, self.planner.image, {'a', 'b'}))


class Loop(unittest.TestCase):
    def test_a_pass_of_the_loop_runs_the_step_after_the_shared_causes_and_before_the_register_places(self):
        calls, summary = [], dict(functions_exact=1, code_bytes_exact=8)
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()

        def step(name, count):
            return patch.object(getattr(bulk_work, name), 'align', side_effect=lambda s, p: calls.append(name) or count)
        with patch.object(bulk, 'measure', side_effect=lambda config: calls.append('measure') or (None, summary)), \
                patch.object(bulk_work, 'Planner'), patch.object(bulk_work.auto_advance, '_paused', return_value=False), \
                step('bulk_lines', 0), step('bulk_counters', 0), step('bulk_join', 0), step('bulk_shared', 0), \
                step('bulk_iostream', 1), step('bulk_context', 0), step('bulk_place', 0):
            bulk_work.advance(SimpleNamespace(root=root))
        self.assertEqual(calls, ['measure', 'bulk_lines', 'bulk_counters', 'bulk_join', 'bulk_shared', 'bulk_iostream',
                                 'measure', 'bulk_context', 'bulk_place'])


if __name__ == '__main__':
    unittest.main()
