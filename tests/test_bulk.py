"""Bulk corpus: conversion rules, edits, totals, line numbers, packets and the acceptance gate."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_convert, bulk_counters, bulk_lines, bulk_listing, bulk_work
from recon.config import ReconError
from recon.util import atomic_json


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
            def __init__(self, program, candidate, record):
                self.functions = {s.name: s for s in program.symtab if s.kind == 2 and s.section}

            def compare(self, name):
                s = self.functions.get(name)
                if s is None:
                    return dict(state='unusable', original_size=None, reason='function missing from .symtab')
                return dict(state='exact', original=dict(address=s.value), original_size=s.size, percentage=100.0)
        self.enterContext(patch.multiple(bulk, _original=None, _names=None))
        self.enterContext(patch('match.function.Judge', Judge))
        folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        bulk._load('program')
        rows = bulk._score((str(folder/'unit.o'), 7, 'stamp'))
        self.assertEqual(rows, [['f', 0x100, 16, 'exact', 100.0]])
        self.assertEqual(json.loads((folder/'score.json').read_text()), dict(stamp='stamp', rows=rows))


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
        planner = SimpleNamespace(corpus=corpus, snapshot=SimpleNamespace(units=dict(u=dict(name='src/m.cpp'))))
        self.assertEqual(bulk_work.Planner._macros(planner, dict(units=['u']), 'm.cpp', [2]), [('A.h', [2])])
        self.assertEqual(bulk_work.Planner._macros(planner, dict(units=['u']), 'm.cpp', [1]), [])


class Judgement(unittest.TestCase):
    def judge(self, new, status='ok'):
        old = [['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 80]]
        planner = SimpleNamespace(snapshot=SimpleNamespace(scores=dict(u=old), builds=dict(u=dict(status='ok'))))
        job = dict(kind='match', unit='u', functions=[(1, 'g', 2, 100, 80, 's')])
        with patch.object(bulk, 'trial', return_value=(dict(u={}), dict(u=dict(status=status)), dict(u=new))):
            return bulk_work.judge(planner, job, {}, None)[0]

    def test_a_reply_must_improve_without_breaking_a_match(self):
        self.assertTrue(self.judge([['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 90]]))
        self.assertFalse(self.judge([['f', 1, 100, 'exact', 100], ['g', 2, 100, 'different', 80]]))
        self.assertFalse(self.judge([['f', 1, 100, 'different', 99], ['g', 2, 100, 'exact', 100]]))
        self.assertFalse(self.judge([], status='failed'))


if __name__ == '__main__':
    unittest.main()
