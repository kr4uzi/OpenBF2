"""Shared causes: names the original lacks, written empty destructors, dictated renames and the step."""
from pathlib import Path
import re
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_plan, bulk_shared, bulk_work


def symbol(name, value=0, size=0, binding=1, kind=0, section=1):
    return SimpleNamespace(name=name, value=value, size=size, binding=binding, kind=kind, section=section)


class Names(unittest.TestCase):
    """The original holds global, weak, linked and copied names; one name only as a local symbol."""

    def setUp(self):
        program = SimpleNamespace(symtab=[symbol('held', binding=1), symbol('weak', binding=2),
                                          symbol('__dso_handle', binding=0), symbol('imported', section=0)],
                                  plt={0x10: 'puts'}, copy_objects={'environ': None})
        self.names = bulk_plan.Names(program)

    def test_a_name_is_held_local_or_absent(self):
        self.assertEqual({'held', 'weak', 'puts', 'environ'} <= self.names.held, True)
        self.assertEqual([self.names.kind(n) for n in ('__dso_handle', 'imported', 'missing')],
                         ['local', 'absent', 'absent'])

    def test_each_function_and_its_aliases_use_the_names_of_their_relocations(self):
        functions = [symbol('f', 0, 16, kind=2), symbol('alias', 0, 16, kind=2), symbol('g', 16, 8, kind=2)]
        relocations = {1: [SimpleNamespace(offset=4, symbol=symbol('missing')),
                           SimpleNamespace(offset=8, symbol=symbol('held')),
                           SimpleNamespace(offset=10, symbol=symbol('.text', kind=3)),
                           SimpleNamespace(offset=12, symbol=symbol('own', binding=0)),
                           SimpleNamespace(offset=20, symbol=symbol('__dso_handle'))],
                       2: [SimpleNamespace(offset=0, symbol=symbol('data'))]}
        found = self.names.functions(SimpleNamespace(symtab=functions, relocations=relocations))
        self.assertEqual(found, dict(f={'missing'}, alias={'missing'}, g={'__dso_handle'}))


class Census(unittest.TestCase):
    def test_every_copy_counts_and_exact_functions_are_left_out(self):
        snapshot = SimpleNamespace(
            scores=dict(a=[['f', 1, 10, 'different', 50], ['e', 3, 7, 'exact', 100]],
                        b=[['f', 1, 10, 'different', 70], ['g', 2, 20, 'different', 10]]),
            builds=dict(a=dict(folder=Path('a')), b=dict(folder=Path('b'))), exact={3: 7})
        used = dict(a=dict(f={'_ZTV1X'}, e={'_ZTV1X'}), b=dict(f={'_ZTV1X'}, g={'_ZTV1X', '__dso_handle'}))
        names = SimpleNamespace(functions=lambda image: image,
                                kind=lambda n: 'local' if n == '__dso_handle' else 'absent')
        with patch.object(bulk_shared.ELF, 'read', side_effect=lambda path: used[path.parent.name]):
            found = bulk_shared.census(snapshot, names)
        self.assertEqual(found, {'_ZTV1X': ({1: 10, 2: 20}, {'a', 'b'}), '__dso_handle': ({2: 20}, {'b'})})
        self.assertEqual(bulk_shared.blocked({'_ZTV1X': found['_ZTV1X']}, names), {1: 10, 2: 20})
        self.assertEqual(bulk_shared.blocked({'__dso_handle': found['__dso_handle']}, names), {})


class Classes(unittest.TestCase):
    TEXT = ('namespace dice {\nnamespace hfe {\n'
            'class IThing : public IBase\n{\npublic:\n    virtual void f() = 0;\nprotected:\n    ~IThing() {}\n};\n'
            'class Quiet\n{\n    virtual ~Quiet() { /* nothing */ }\n};\n'
            'class Inline\n{\n    inline ~Inline() {\n    }\n};\n'
            'class Busy\n{\n    ~Busy() { count(); }\n};\n'
            'class Split\n{\n    ~Split();\n};\nSplit::~Split() {}\n'
            'namespace other {\nclass IThing\n{\n    ~IThing() {}\n};\n}\n'
            'class Outer\n{\n    class IThing\n    {\n        ~IThing() {}\n    };\n};\n'
            'template <class T> class Box\n{\n    ~Box() {}\n};\n'
            'void local()\n{\n    struct Quiet { ~Quiet() {} };\n}\n'
            '}\n}\n'
            'extern "C" {\nstruct Plain { ~Plain() {} };\n}\n')

    def forms(self, *parts):
        text = bulk_shared.masked(self.TEXT)
        return [(self.TEXT[s:e], form) for s, e, form in bulk_shared.written(text, bulk_shared.classes(text), parts)]

    def test_a_class_is_named_by_its_namespaces_and_enclosing_classes(self):
        self.assertEqual(self.forms('dice', 'hfe', 'IThing'), [('~IThing() {}', 'plain')])
        self.assertEqual(len(self.forms('dice', 'hfe', 'other', 'IThing')), 1)
        self.assertEqual(len(self.forms('dice', 'hfe', 'Outer', 'IThing')), 1)
        self.assertEqual(self.forms('Plain'), [('~Plain() {}', 'plain')])
        self.assertEqual(self.forms('IThing'), [])

    def test_an_empty_body_may_hold_space_and_comments_and_a_statement_is_not_empty(self):
        self.assertEqual(self.forms('dice', 'hfe', 'Quiet'), [('virtual ~Quiet() { /* nothing */ }', 'virtual')])
        self.assertEqual(self.forms('dice', 'hfe', 'Inline'), [('inline ~Inline() {\n    }', 'plain')])
        self.assertEqual([f for _, f in self.forms('dice', 'hfe', 'Busy')], ['other'])

    def test_a_declaration_and_an_outside_definition_are_written_destructors(self):
        self.assertEqual([f for _, f in self.forms('dice', 'hfe', 'Split')], ['other', 'other'])

    def test_templates_and_local_classes_are_never_named(self):
        self.assertEqual(self.forms('dice', 'hfe', 'Box'), [])
        self.assertEqual(self.forms('dice', 'hfe', 'local', 'Quiet'), [])

    def test_symbols_of_a_class(self):
        self.assertEqual(bulk_shared.symbols(('dice', 'hfe', 'IBase')),
                         ('_ZTVN4dice3hfe5IBaseE', '_ZN4dice3hfe5IBaseD0Ev', '_ZN4dice3hfe5IBaseD1Ev',
                          '_ZN4dice3hfe5IBaseD2Ev'))
        self.assertEqual(bulk_shared.symbols(('X',))[:2], ('_ZTV1X', '_ZN1XD0Ev'))
        for name in ('_ZTVN4dice3hfe5IBaseE', '_ZN4dice3hfe5IBaseD2Ev'):
            self.assertEqual(bulk_shared.owner(name), ('dice', 'hfe', 'IBase'))
        self.assertEqual(bulk_shared.owner('_ZTV1X'), ('X',))
        for name in ('_ZTVN4dice3hfe4ListIiEE', '_ZN4dice3hfe5IBase6addRefEv', '_ZTVN12_GLOBAL__N_a1XE',
                     '_ZTVSt9exception', 'plain', '_ZN4dice3hfe5IBaseC1Ev'):
            self.assertIsNone(bulk_shared.owner(name), name)


class Removal(unittest.TestCase):
    def test_the_lines_stay_and_the_old_text_occurs_once(self):
        text = 'class A\n{\n    virtual ~A()\n    {\n    }  // gone\n    int a;\n};\n'
        start = text.index('virtual')
        change = bulk_shared.removal(text, start, text.index('}')+1)
        result, stale = bulk.apply(text, [change])
        self.assertEqual((stale, result), ([], 'class A\n{\n    \n\n  // gone\n    int a;\n};\n'))
        self.assertEqual(result.count('\n'), text.count('\n'))

    def test_a_repeated_line_takes_the_lines_before_it(self):
        text = 'a\n    ~X() {}\nb\n    ~X() {}\n'
        start = text.rindex('~X')
        self.assertEqual(bulk_shared.removal(text, start, start+7), dict(old='b\n    ~X() {}', new='b\n    '))
        self.assertIsNone(bulk_shared.removal('    ~X() {}\n    ~X() {}', 0, 11))


class Candidates(unittest.TestCase):
    """Evidence from the census, the original's names and the text the reference units include."""

    TEXTS = {'I.h': 'namespace n {\nclass IA\n{\nprotected:\n    ~IA() {}\n};\nclass IB\n{\n    virtual ~IB() {}\n};\n'
                    'class IC\n{\n    ~IC() {}\n};\n}\n',
             'Two.h': 'namespace n {\nclass ID\n{\n    ~ID() {}\n};\n}\n',
             'Copy.h': 'namespace n {\nclass ID\n{\n    ~ID() {}\n};\n}\n',
             'u.cpp': '#include "I.h"\n', 'v.cpp': '#include "Two.h"\n#include "Copy.h"\n'}

    def setUp(self):
        closures = {'src/u.cpp': {'src/u.cpp', 'src/I.h', 'include/x.h'},
                    'src/v.cpp': {'src/v.cpp', 'src/Two.h', 'src/Copy.h'}, 'console/m.cpp': {'console/m.cpp'}}
        corpus = SimpleNamespace(text=self.TEXTS.get, closure=closures.get)
        self.snapshot = SimpleNamespace(corpus=corpus, units=dict(
            u=dict(name='src/u.cpp', origin='reference'), v=dict(name='src/v.cpp', origin='reference'),
            m=dict(name='console/m.cpp', origin='console')))
        self.names = SimpleNamespace(held={'_ZN1n2ICD1Ev'}, local={'_ZTV1L'},
                                     kind=lambda n: 'local' if n == '_ZTV1L' else 'absent')

    def test_not_virtual_forms_come_first_then_the_blocked_bytes(self):
        found = {'_ZTVN1n2IAE': ({1: 10}, {'u'}), '_ZN1n2IAD1Ev': ({2: 5}, {'u', 'm'}),
                 '_ZTVN1n2IBE': ({3: 900}, {'u'}), '_ZTVN1n2ICE': ({4: 50}, {'u'}), '_ZTVN1n2IDE': ({5: 70}, {'v'}),
                 '_ZTV1L': ({6: 80}, {'u'})}
        result = bulk_shared.candidates(self.snapshot, self.names, found)
        # IC: the original holds one of its destructors. ID: two written destructors. L: a local name.
        self.assertEqual([(c['id'], c['virtual'], c['file'], sorted(c['functions']), sorted(c['units']))
                          for c in result],
                         [('destructor:n::IA', False, 'I.h', [1, 2], ['m', 'u']),
                          ('destructor:n::IB', True, 'I.h', [3], ['u'])])
        text, stale = bulk.apply(self.TEXTS['I.h'], result[0]['changes']['I.h'])
        self.assertEqual((stale, text.count('\n'), '~IA' in text, '~IB' in text), ([], 15, False, True))

    def test_the_stamp_follows_the_text_of_the_file(self):
        found = {'_ZTVN1n2IAE': ({1: 10}, {'u'})}
        first, = bulk_shared.candidates(self.snapshot, self.names, found)
        self.TEXTS = dict(self.TEXTS, **{'I.h': self.TEXTS['I.h']+'int a;\n'})
        self.snapshot.corpus.text = self.TEXTS.get
        second, = bulk_shared.candidates(self.snapshot, self.names, found)
        self.assertEqual(first['changes'], second['changes'])
        self.assertNotEqual(first['stamp'], second['stamp'])

    def test_files_of_units_of_another_origin_are_named(self):
        self.snapshot.units['l'] = dict(name='src/Landed.cpp', origin='landed')
        self.snapshot.corpus.inputs = lambda unit: {'src/Landed.cpp': None, 'src/I.h': None}
        self.assertEqual(bulk_shared.foreign(self.snapshot),
                         {'console/m.cpp': 'm', 'Landed.cpp': 'l', 'I.h': 'l'})


class Planner:
    allowed = bulk_work.Planner.allowed

    def __init__(self):
        self.image, self.history = None, {}

    def note(self, target, stamp, outcome, answer='', final=False):
        row = dict(stamp=stamp, outcome=outcome, **(dict(final=True) if final else {}))
        self.history.setdefault(target, []).append(row)


class Step(unittest.TestCase):
    """The step tries each candidate alone, first on its own units if many units include the file."""

    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.reach = dict(a={'u'}, b={'u', 'v'}, c={f'w{n}' for n in range(bulk_shared.PROBE_UNITS+1)})
        self.snapshot = SimpleNamespace(corpus=SimpleNamespace(config=SimpleNamespace(root=root)), builds={}, scores={},
                                        affected=lambda changes: {k: {} for k in self.reach[next(iter(changes))]})
        self.items = []
        self.others = {}
        self.planner = Planner()
        self.calls = []
        self.outcome = dict(probe=None, gate=True)
        self.renamed = []
        for target in (patch.object(bulk_plan, 'Names'), patch.object(bulk_shared, 'census'),
                       patch.object(bulk_shared, 'blocked', return_value={}), patch.object(bulk_shared, 'log'),
                       patch.object(bulk_shared, 'candidates', side_effect=lambda *a: list(self.items)),
                       patch.object(bulk_shared, 'renames', side_effect=lambda *a: list(self.renamed)),
                       patch.object(bulk_shared, 'foreign', side_effect=lambda snapshot: self.others),
                       patch.object(bulk, 'trial', side_effect=self.trial),
                       patch.object(bulk, 'refusal', side_effect=lambda *a: self.outcome['probe']),
                       patch.object(bulk, 'accept', side_effect=self.accept)):
            self.enterContext(target)

    def item(self, file, units=('u',)):
        return dict(id='destructor:'+file, file=file, changes={file: [dict(old='~X() {}', new='')]},
                    units=set(units), stamp='s-'+file)

    def trial(self, snapshot, changes, area, units=None, keep=False):
        units = sorted(snapshot.affected(changes) if units is None else units)
        self.calls.append(('trial', next(iter(changes)), units, keep, area.name))
        return {k: {} for k in units}, {}, {}

    def accept(self, snapshot, proposals, strict=False):
        item, = proposals
        self.calls.append(('accept', item['id'], strict))
        return ([item['id']], {}) if self.outcome['gate'] else ([], {item['id']: 'loses nothing and gains nothing'})

    def test_a_small_candidate_goes_alone_to_the_strict_gate(self):
        self.items = [self.item('a')]
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 1)
        # The trial after the gate takes its objects and scores, for the candidates after it.
        self.assertEqual(self.calls, [('accept', 'destructor:a', True), ('trial', 'a', ['u'], True, 'gate')])

    def test_a_large_candidate_is_first_tried_on_the_units_which_use_its_names(self):
        self.items = [self.item('c', units=('w0', 'w1', 'elsewhere'))]
        self.outcome['probe'] = 'loses 1 exact functions, the first f, or breaks 0 files'
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 0)
        self.assertEqual(self.calls, [('trial', 'c', ['w0', 'w1'], True, 'gate')])
        row, = self.planner.history['destructor:c']
        self.assertEqual(row, dict(stamp='s-c', final=True,
                                   outcome=self.outcome['probe']+' in the 2 units which use its names'))
        self.outcome['probe'] = None
        self.planner.history.clear()
        self.calls.clear()
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 1)
        self.assertEqual([c[0] for c in self.calls], ['trial', 'accept', 'trial'])

    def test_a_refusal_is_final_until_the_text_changes(self):
        self.items = [self.item('a')]
        self.outcome['gate'] = False
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 0)
        self.assertEqual(self.planner.history['destructor:a'][0]['outcome'], 'loses nothing and gains nothing')
        self.calls.clear()
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 0)
        self.assertEqual(self.calls, [])
        self.items = [dict(self.item('a'), stamp='changed')]
        bulk_shared.align(self.snapshot, self.planner)
        self.assertEqual(self.calls, [('accept', 'destructor:a', True)])

    def test_a_file_which_another_origin_reads_is_never_tried(self):
        self.items = [self.item('a')]
        self.others = {'a': 'console:33:1'}
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 0)
        self.assertEqual((self.calls, self.planner.history), ([], {}))

    def test_units_which_an_edit_of_the_pass_changed_wait_for_the_next_measurement(self):
        self.items = [self.item('a'), self.item('b')]
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 1)
        self.assertEqual([c[:2] for c in self.calls], [('accept', 'destructor:a'), ('trial', 'a')])
        self.assertEqual(self.planner.history, {})

    def test_candidates_beyond_the_bound_of_the_pass_wait(self):
        self.items = [self.item('c', units=('w0',)), self.item('a')]
        self.outcome['gate'] = False
        with patch.object(bulk_shared, 'PASS_UNITS', bulk_shared.PROBE_UNITS+1):
            bulk_shared.align(self.snapshot, self.planner)
        # The first candidate of a pass is tried whatever its size.
        self.assertEqual([c[:2] for c in self.calls], [('trial', 'c'), ('accept', 'destructor:c')])
        self.assertEqual(list(self.planner.history), ['destructor:c'])

    def rename(self, *files):
        return dict(id='rename:old:new', changes={f: [dict(old='old', new='new')] for f in files}, units={'u'},
                    stamp='s-rename')

    def test_a_rename_is_one_proposal_over_all_its_files_after_the_destructors(self):
        self.items, self.renamed = [self.item('a')], [self.rename('b', 'a')]
        proposals = []

        def accept(snapshot, items, strict=False):
            proposals.append(items)
            return self.accept(snapshot, items, strict)
        bulk.accept.side_effect = accept
        self.reach['b'] = {'v'}
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 2)
        self.assertEqual([c[1] for c in self.calls if c[0] == 'accept'], ['destructor:a', 'rename:old:new'])
        self.assertEqual(sorted(proposals[1][0]['changes']), ['a', 'b'])

    def test_a_rename_which_changes_a_file_another_origin_reads_is_never_tried(self):
        self.renamed = [self.rename('b', 'a')]
        self.others = {'a': 'landed:33:1'}
        self.assertEqual(bulk_shared.align(self.snapshot, self.planner), 0)
        self.assertEqual((self.calls, self.planner.history), ([], {}))


class Pass(unittest.TestCase):
    """The step with the real strict gate. Each candidate is judged against the edits accepted before it."""

    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        texts = {f'{k}.h': f'class {k}\n{{\n    virtual ~{k}() {{}}\n}};\n' for k in 'AB'}
        units = {k: dict(name=f'src/{k}.cpp', origin='reference') for k in 'ab'}
        self.snapshot = SimpleNamespace(
            corpus=SimpleNamespace(config=SimpleNamespace(root=root), text=texts.get), units=units,
            builds={k: dict(status='ok') for k in units},
            affected=lambda changes: {n[0].lower(): units[n[0].lower()] for n in changes})
        self.items = [dict(id='destructor:'+k, changes={f'{k}.h': [dict(old=f'    virtual ~{k}() {{}}', new='    ')]},
                           units={k.lower()}, stamp='s'+k) for k in 'AB']
        self.after, self.planner = {}, Planner()

        def trial(snapshot, changes, area, units=None, keep=False):
            affected = snapshot.affected(changes)
            return affected, {k: dict(status='ok') for k in affected}, {k: self.after[k] for k in affected}
        for target in (patch.object(bulk, 'trial', side_effect=trial), patch.object(bulk, 'log'),
                       patch.object(bulk_shared, 'log'), patch.object(bulk_plan, 'Names'),
                       patch.object(bulk_shared, 'census'), patch.object(bulk_shared, 'blocked', return_value={}),
                       patch.object(bulk_shared, 'candidates', side_effect=lambda *a: list(self.items)),
                       patch.object(bulk_shared, 'renames', return_value=[]),
                       patch.object(bulk_shared, 'foreign', return_value={})):
            self.enterContext(target)

    def run_step(self, before, after):
        self.snapshot.scores, self.snapshot.exact = before, bulk.exact(before)
        self.after.update(after)
        return bulk_shared.align(self.snapshot, self.planner)

    def outcomes(self):
        return {k: rows[-1]['outcome'] for k, rows in self.planner.history.items()}

    def test_a_function_exact_in_two_units_stays_exact_in_both(self):
        before = dict(a=[['f', 1, 10, 'exact', 100], ['g', 2, 20, 'different', 50]],
                      b=[['f', 1, 10, 'exact', 100], ['h', 3, 20, 'different', 50]])
        # Each edit makes f 95 % equal in its own unit and raises the other function there.
        after = dict(a=[['f', 1, 10, 'different', 95], ['g', 2, 20, 'different', 60]],
                     b=[['f', 1, 10, 'different', 95], ['h', 3, 20, 'different', 60]])
        self.assertEqual(self.run_step(before, after), 0)
        lost = 'loses 1 exact functions, the first f, or breaks 0 files'
        self.assertEqual(self.outcomes(), {'destructor:A': lost, 'destructor:B': lost})
        self.assertEqual(bulk.edits(self.snapshot.corpus.config), {})

    def test_a_later_candidate_gains_only_what_the_earlier_ones_left(self):
        # A makes f exact in a. B makes f exact in b as well and lowers h there.
        before = dict(a=[['f', 1, 10, 'different', 90]],
                      b=[['f', 1, 10, 'different', 90], ['h', 3, 20, 'different', 50]])
        after = dict(a=[['f', 1, 10, 'exact', 100]], b=[['f', 1, 10, 'exact', 100], ['h', 3, 20, 'different', 40]])
        self.assertEqual(self.run_step(before, after), 1)
        self.assertEqual(self.outcomes(), {'destructor:B': 'loses nothing and gains nothing'})
        self.assertEqual(sorted(bulk.edits(self.snapshot.corpus.config)), ['A.h'])

    def test_the_log_names_functions_of_the_original_which_no_unit_emits_any_more(self):
        self.items = self.items[:1]
        before = dict(a=[['f', 1, 10, 'different', 90], ['d', 5, 8, 'different', 60]],
                      b=[['h', 3, 20, 'different', 50]])
        self.assertEqual(self.run_step(before, dict(a=[['f', 1, 10, 'exact', 100]])), 1)
        bulk_shared.log.assert_any_call('Bulk shared', 'destructor:A', 'accepted; no unit emits 1 functions of the '
                                        'original any more, the first d', flush=True)


class Blocks(unittest.TestCase):
    def test_each_block_has_a_kind_and_the_classes_are_those_of_kind_class(self):
        text = bulk_shared.masked('namespace a {\nclass B { void f() { if (x) { } } };\n}\nextern "C" { int g; }\n')
        kinds = [(kind, scope) for _, _, kind, scope in bulk_shared.blocks(text)]
        self.assertEqual(kinds, [('other', None), ('other', None), ('class', ('a', 'B')), ('namespace', ('a',)),
                                 ('extern', ())])
        self.assertEqual([scope for _, _, scope in bulk_shared.classes(text)], [('a', 'B')])


class Forms(unittest.TestCase):
    def test_names_are_split_into_prefix_components_and_parameters(self):
        self.assertEqual(bulk_shared.split('gpiGetPeer'), ('', ('gpiGetPeer',), ''))
        self.assertEqual(bulk_shared.split('_ZN4dice3hfe5world9ladderMapE'),
                         ('_ZN', ('dice', 'hfe', 'world', 'ladderMap'), ''))
        self.assertEqual(bulk_shared.split('_ZNK4dice4anim7Trigger4nameEv'),
                         ('_ZNK', ('dice', 'anim', 'Trigger', 'name'), 'v'))
        self.assertEqual(bulk_shared.split('_Z3fooi'), ('_Z', ('foo',), 'i'))
        for name in ('_ZTVN4dice3hfe5IBaseE', '_ZN4dice3hfe5IBaseD2Ev', '_ZN4dice3hfe5EventC1Ev',
                     '_ZN4dice3hfe6python9buildArgsIiEENS1_5PyRefERKT_', '_ZNSt6vectorIiSaIiEE5clearEv',
                     '_ZN12_GLOBAL__N_a1xE', '_ZGVZN1a1fEvE1x', '_ZN1aplERKS_', 'a.b'):
            self.assertIsNone(bulk_shared.split(name), name)

    def test_a_rename_keeps_the_scope_or_makes_a_static_member_of_a_class_in_the_namespace(self):
        form = bulk_shared.form
        self.assertEqual(form('gpiGetPeerByProfile', 'gpiGetConnectedPeer'), 'scope')
        self.assertEqual(form('_ZN1a3Foo3oldEi', '_ZN1a3Foo3newEi'), 'scope')
        self.assertEqual(form('_ZN1a7managerE', '_ZN1a7Manager10m_instanceE'), 'member')
        self.assertEqual(form('manager', '_ZN7Manager10m_instanceE'), 'member')
        # Other parameters, another constness, another namespace, a member which becomes a variable.
        for name, other in (('_ZN1a3Foo3oldEi', '_ZN1a3Foo3newEf'), ('_ZN1a3Foo3getEv', '_ZNK1a3Foo3setEv'),
                            ('_ZN1a7managerE', '_ZN1b7Manager10m_instanceE'), ('_ZN1a3Foo1xE', '_ZN1a1xE'),
                            ('_ZN1a7managerEv', '_ZN1a7Manager10m_instanceE'), ('_ZN1a1xE', '_ZN1a1xE')):
            self.assertIsNone(form(name, other), (name, other))


class Image:
    """A linked program: names at addresses and the bytes of one code section."""

    def __init__(self, base, code, names, plt=()):
        self.base, self.code = base, code
        self.symtab = [symbol(n, value=a, kind=1, binding=b) for n, a, b in names]
        self.plt = dict(plt)

    def at(self, address, size):
        if not self.base <= address <= self.base+len(self.code)-size:
            raise bulk_shared.Unusable('outside')
        return 1, address-self.base

    def bytes(self, section, offset, size):
        return self.code[offset:offset+size]


class Places(unittest.TestCase):
    """Each relocation to an absent name is laid beside the original at the same offset of the function."""

    def setUp(self):
        # mov n1, %eax; call n2; mov n4, %edx; mov n3, %ecx; mov n5, %eax; ret
        code = bytes.fromhex('a100000000') + bytes.fromhex('e8fcffffff') + bytes.fromhex('8b1508000000') + \
            bytes.fromhex('8b0d00000000') + bytes.fromhex('a100000000') + b'\xc3'
        fields = [SimpleNamespace(offset=1, kind=1, symbol=symbol('n1')),
                  SimpleNamespace(offset=6, kind=2, symbol=symbol('n2')),
                  SimpleNamespace(offset=12, kind=1, symbol=symbol('n4')),
                  SimpleNamespace(offset=18, kind=1, symbol=symbol('n3')),
                  SimpleNamespace(offset=23, kind=1, symbol=symbol('n5')),
                  SimpleNamespace(offset=0, kind=0, symbol=symbol('ignored'))]
        self.object = SimpleNamespace(symtab=[symbol('f', 0, len(code), kind=2)], relocations={1: fields},
                                      section=lambda index: SimpleNamespace(name='.text'),
                                      bytes=lambda index, offset, size: code[offset:offset+size])
        self.starts = [(0, ''), (5, ''), (10, ''), (16, ''), (22, ''), (27, '')]
        self.address = address = 0x1000
        # The original refers to X, calls puts, loads 8 bytes past nothing held, uses another instruction for n3
        # and then refers to X again.
        original = (bytes.fromhex('a1') + (0x2000).to_bytes(4, 'little') + bytes.fromhex('e8')
                    + (0x3000-(address+10)).to_bytes(4, 'little', signed=True)
                    + bytes.fromhex('8b15') + (0x4008).to_bytes(4, 'little') + bytes.fromhex('8b0500000000')
                    + bytes.fromhex('a1') + (0x2000).to_bytes(4, 'little') + b'\xc3')
        self.image = Image(address, original, [('X', 0x2000, 1), ('L', 0x4000, 0)], plt={0x3000: 'puts'})
        self.snapshot = SimpleNamespace(builds=dict(u=dict(folder=Path('u'))), exact={},
                                        scores=dict(u=[['f', address, len(original), 'different', 50]]))

    def test_the_original_names_the_target_where_the_function_agrees_up_to_the_place(self):
        wanted = {'n1', 'n2', 'n3', 'n4', 'n5'}
        found = {n: ({self.address: 28}, {'u'}) for n in wanted}
        with patch.object(bulk_shared.ELF, 'read', return_value=self.object), \
                patch.object(bulk_shared.bulk_listing, '_dump', return_value=self.starts) as dump:
            evidence = bulk_shared.places(self.snapshot, self.image, found, wanted)
        # n5 has the original's instruction, but the function differs before it.
        self.assertEqual(evidence, {n: {(answer, self.address): 1} for n, answer in (
            ('n1', frozenset({'X'})), ('n2', frozenset({'puts'})), ('n4', frozenset()), ('n3', None), ('n5', None))})
        self.assertEqual(dump.call_args.args, (Path('u/unit.o'), 0, 28, '.text'))

    def test_an_exact_function_is_left_out(self):
        self.snapshot.exact = {0x1000: 28}
        with patch.object(bulk_shared.ELF, 'read', return_value=self.object):
            self.assertEqual(bulk_shared.places(self.snapshot, self.image, {'n1': ({}, {'u'})}, {'n1'}), {})

    def test_one_held_name_beside_the_original_in_two_functions_or_at_most_places_dictates_a_rename(self):
        x, y = frozenset({'X'}), frozenset({'Y'})
        evidence = dict(most={(x, 1): 3, (None, 2): 2}, two={(x, 1): 1, (x, 2): 1, (None, 3): 5},
                        thin={(x, 1): 1, (None, 1): 4}, differ={(x, 1): 1, (y, 2): 1}, none={(None, 1): 2},
                        empty={(x, 1): 1, (frozenset(), 2): 1}, alias={(frozenset({'X', 'Y'}), 1): 1})
        self.assertEqual(bulk_shared.dictated(evidence), dict(most='X', two='X'))


class Rewrite(unittest.TestCase):
    def test_lines_which_occur_once_hold_the_new_text_and_changes_on_one_line_are_joined(self):
        text = 'int a;\nf(a);\n{\nf(a);\n}\n'
        at = [m.start() for m in re.finditer(r'\ba\b', text)]
        changes = bulk_shared.rewrite(text, [(p, p+1, 'b') for p in at]+[(0, 0, 'static ')])
        # The first f(a) takes the line above it, which holds a change already. The second takes its brace.
        self.assertEqual(changes, [dict(old='int a;\nf(a);', new='static int b;\nf(b);'),
                                   dict(old='{\nf(a);', new='{\nf(b);')])
        result, stale = bulk.apply(text, changes)
        self.assertEqual((stale, result), ([], 'static int b;\nf(b);\n{\nf(b);\n}\n'))

    def test_a_text_without_a_unique_place_gives_none(self):
        self.assertIsNone(bulk_shared.rewrite('f(a);\nf(a);', [(2, 3, 'b')]))


class Conditions(unittest.TestCase):
    def test_conditional_groups_are_found_but_the_include_guard(self):
        text = ('#ifndef A_H\n#define A_H\nint a;\n#if !DEDICATED\nint b;\n#else\nint c;\n#endif // client\n'
                '#ifdef X\n#if 0\nint d;\n#endif\n#endif\n#endif /* A_H */\n')
        groups = bulk_shared.conditions(text)
        self.assertEqual([d for _, _, d in groups], ['#if !DEDICATED', '#if 0', '#ifdef X'])
        self.assertEqual([text[s:e].count('\n') for s, e, _ in groups], [4, 2, 4])
        # A guard holds the rest of the file; another group with the same form is none.
        self.assertEqual([d for _, _, d in bulk_shared.conditions('#ifndef B\n#define B\n#endif\nint b;\n')],
                         ['#ifndef B'])
        self.assertEqual(bulk_shared.conditions('#if !defined(C)\n#define C 1\nint c;\n#endif\n'), [])


class SameScope(unittest.TestCase):
    TEXTS = {'p.h': 'GPIPeer * oldPeer(int id);\n', 'p.c': '#include "p.h"\n/* oldPeer */\n'
             'GPIPeer * oldPeer(int id) { return find("oldPeer", id); }\n', 'q.c': 'void q() { oldPeer(1); }\n'}

    def test_the_identifier_is_replaced_in_the_code_of_every_file(self):
        changes, reason = bulk_shared.same_scope(self.TEXTS, 'oldPeer', 'newPeer')
        self.assertIsNone(reason)
        texts = {f: bulk.apply(t, changes.get(f, []))[0] for f, t in self.TEXTS.items()}
        self.assertEqual(texts['p.c'], '#include "p.h"\n/* oldPeer */\n'
                                       'GPIPeer * newPeer(int id) { return find("oldPeer", id); }\n')
        self.assertEqual((texts['p.h'], texts['q.c']), ('GPIPeer * newPeer(int id);\n', 'void q() { newPeer(1); }\n'))

    def test_a_new_name_which_is_written_already_a_directive_or_no_use_give_a_reason(self):
        for texts, reason in ((dict(self.TEXTS, **{'r.c': 'int newPeer;\n'}), 'newPeer is already written in r.c'),
                              (dict(self.TEXTS, **{'r.c': '#define P oldPeer\n'}),
                               'oldPeer is written in a directive of r.c'),
                              ({'r.c': '/* oldPeer */\n'}, 'no file writes oldPeer'),
                              (dict(self.TEXTS, **{'q.c': '#if !DEDICATED\nvoid q() { oldPeer(1); }\n#endif\n'}),
                               'oldPeer is written under #if !DEDICATED in q.c')):
            self.assertEqual(bulk_shared.same_scope(texts, 'oldPeer', 'newPeer'), (None, reason))


class Member(unittest.TestCase):
    """A variable at namespace scope becomes a static data member of a class in that namespace."""

    TEXTS = {'Manager.h': 'namespace n {\nclass Manager\n{\npublic:\n    void run();\n'
                          '    static Manager *m_instance;\n};\nextern Manager* manager;\n}\n',
             'Manager.cpp': '#include "Manager.h"\nnamespace n {\nManager* manager = 0;\n'
                            'void Manager::run() { if (manager) manager->run(); }\n}\n',
             'User.cpp': '#include "Manager.h"\nnamespace m {\n// manager\n'
                         'void f() { if (n::manager) n::manager->run(); }\n}\n',
             'Other.cpp': 'const char* s = "manager";\n'}

    def member(self, texts=None, closure=None):
        return bulk_shared.member(texts or self.TEXTS, closure or (lambda f: {f, 'Manager.h'}), ('n',), 'manager',
                                  'Manager', 'm_instance')

    def result(self, changes, texts=None):
        texts = texts or self.TEXTS
        result = {}
        for file, text in texts.items():
            result[file], stale = bulk.apply(text, changes.get(file, []))
            self.assertEqual((stale, result[file].count('\n')), ([], text.count('\n')))
        return result

    def test_the_declaration_goes_the_definition_and_the_uses_name_the_member(self):
        changes, reason = self.member()
        self.assertIsNone(reason)
        self.assertEqual(sorted(changes), ['Manager.cpp', 'Manager.h', 'User.cpp'])
        texts = self.result(changes)
        self.assertEqual(texts['Manager.h'], 'namespace n {\nclass Manager\n{\npublic:\n    void run();\n'
                                             '    static Manager *m_instance;\n};\n\n}\n')
        self.assertEqual(texts['Manager.cpp'],
                         '#include "Manager.h"\nnamespace n {\nManager* Manager::m_instance = 0;\n'
                         'void Manager::run() { if (Manager::m_instance) Manager::m_instance->run(); }\n}\n')
        self.assertIn('if (n::Manager::m_instance) n::Manager::m_instance->run();', texts['User.cpp'])

    def test_the_class_must_declare_the_member_with_the_type_of_the_variable(self):
        # The edit adds no declaration.
        for old, new, reason in (('    static Manager *m_instance;\n', '', 'class Manager does not declare m_instance'),
                                 ('Manager *m_instance', 'int m_instance', 'class Manager already writes m_instance')):
            with self.subTest(reason=reason):
                header = self.TEXTS['Manager.h'].replace(old, new)
                self.assertEqual(self.member(dict(self.TEXTS, **{'Manager.h': header})), (None, reason))

    def test_an_external_declaration_over_two_lines_keeps_both_lines(self):
        header = self.TEXTS['Manager.h'].replace('extern Manager* manager;', 'extern Manager*\n    manager;')
        texts = dict(self.TEXTS, **{'Manager.h': header})
        changes, reason = self.member(texts)
        self.assertIsNone(reason)
        self.assertNotIn('manager', self.result(changes, texts)['Manager.h'])

    def test_a_use_under_a_conditional_gives_no_candidate(self):
        texts = dict(self.TEXTS, **{'User.cpp': '#include "Manager.h"\n#if !DEDICATED\nvoid f() { n::manager = 0; }\n'
                                                '#endif\n'})
        self.assertEqual(self.member(texts), (None, 'manager is written under #if !DEDICATED in User.cpp'))

    def test_doubt_gives_no_candidate(self):
        cases = (
            ({'Manager.h': self.TEXTS['Manager.h'].replace(
                'class Manager\n', 'inline int k() { return manager != 0; }\nclass Manager\n')},
             'manager is used before class Manager in Manager.h'),
            ({'User.cpp': 'void f() { x.manager = 0; }\n'}, 'manager is a member in User.cpp'),
            ({'User.cpp': 'namespace k { extern int manager; }\n'}, 'User.cpp declares manager in another namespace'),
            ({'User.cpp': 'namespace n { extern Thing* manager; }\n'}, 'manager is declared with 2 types'),
            ({'User.cpp': '#define M manager\n'}, 'manager is written in a directive of User.cpp'),
            ({'User.cpp': 'namespace n { class Manager { }; }\n'}, 'the corpus defines class Manager 2 times'),
            ({'User.cpp': 'namespace n { Manager* Manager::m_instance = 0; }\n'},
             'Manager::m_instance is already written in the corpus'),
            ({'Other.cpp': 'namespace n { class X { Manager* manager; }; }\n'},
             'manager is written in the body of a class in Other.cpp'))
        for change, reason in cases:
            with self.subTest(reason=reason):
                self.assertEqual(self.member(dict(self.TEXTS, **change)), (None, reason))
        self.assertEqual(self.member(closure=lambda f: {f}), (None, 'Manager.cpp does not include Manager.h'))


class Renames(unittest.TestCase):
    """The step builds one candidate for each rename which the original's code dictates and a form fits."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        for name, text in Member.TEXTS.items():
            (self.root/'src'/name).parent.mkdir(parents=True, exist_ok=True)
            (self.root/'src'/name).write_text('#line 1 "'+name+'"\n'+text)
        corpus = SimpleNamespace(root=self.root, closure=lambda name: {name, 'src/Manager.h'},
                                 text=lambda name: (self.root/'src'/name).read_text().partition('\n')[2])
        self.snapshot = SimpleNamespace(corpus=corpus)
        self.names = SimpleNamespace(kind=lambda n: 'local' if n == 'local' else 'absent')
        self.found = {'_ZN1n7managerE': ({1: 10, 2: 30}, {'u'}), 'other': ({3: 50}, {'u'}), 'local': ({4: 9}, {'u'}),
                      '_ZTVN1n1XE': ({5: 7}, {'u'})}
        self.evidence = {'_ZN1n7managerE': {(frozenset({'_ZN1n7Manager10m_instanceE'}), 1): 2},
                         'other': {(frozenset({'another'}), 3): 1}}
        self.enterContext(patch.object(bulk_shared, 'log'))

    def renames(self):
        with patch.object(bulk_shared, 'places', side_effect=lambda s, i, f, wanted: (
                self.wanted.append(wanted) or {n: v for n, v in self.evidence.items() if n in wanted})):
            self.wanted = []
            return bulk_shared.renames(self.snapshot, self.names, None, self.found)

    def test_a_dictated_rename_with_a_form_becomes_one_candidate_largest_first(self):
        found = self.renames()
        self.assertEqual(self.wanted, [{'_ZN1n7managerE', 'other'}])
        # other -> another: the corpus writes neither, so no change is possible.
        self.assertEqual([(c['id'], sorted(c['changes']), c['functions'], c['units']) for c in found],
                         [('rename:_ZN1n7managerE:_ZN1n7Manager10m_instanceE',
                           ['Manager.cpp', 'Manager.h', 'User.cpp'], {1: 10, 2: 30}, {'u'})])
        bulk_shared.log.assert_any_call('Bulk shared rename', 'other', 'to', 'another', 'has no candidate:',
                                        'no file writes other', flush=True)

    def test_the_stamp_follows_the_text_of_the_changed_files(self):
        first, = self.renames()
        (self.root/'src/Other.cpp').write_text('#line 1 "Other.cpp"\nint unrelated;\n')
        self.assertEqual(self.renames()[0]['stamp'], first['stamp'])
        # A line outside the changed ones: the changes stay and the stamp follows the text.
        path = self.root/'src/User.cpp'
        path.write_text(path.read_text()+'int unrelated;\n')
        second, = self.renames()
        self.assertEqual(second['changes'], first['changes'])
        self.assertNotEqual(second['stamp'], first['stamp'])


if __name__ == '__main__':
    unittest.main()
