"""Only revalidated same-object examples and actual pinned inputs qualify as hints."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_class_examples as examples, auto_experiment, auto_slots, build, worker_context
from support import git, RootCase


class Siblings(RootCase):
    def setUp(self):
        super().setUp()
        ref = self.root/'Code/BF2/Panel.cpp'
        ref.parent.mkdir(parents=True)
        reference = '''namespace app {
int Panel::size() { return count; }
int Panel::read() { return oldValue; }
int Other::read() { return unrelated; }
int Panel::zero() { char tmp[99]; return 0; }
}
'''
        ref.write_text(reference)
        git(self.root, 'add', 'Code')
        git(self.root, 'commit', '-qm', 'reference')
        revision = git(self.root, 'rev-parse', 'HEAD')
        ref.write_text('uncommitted source')
        self.prototypes = {
            '3:2': 'app::Panel::size()', '3:3': 'app::Panel::read()',
            '3:4': 'app::Other::read()', '3:5': 'app::Panel::zero()'}
        text = reference.replace('oldValue', 'newValue /* unrelated guidance */')
        source, slots, errors = auto_slots.map_slots(text, self.prototypes)
        self.assertFalse(errors)
        root = self.root/'state/auto'
        filename = 'src/Panel.cpp'
        self.file = root/'current'/filename
        self.file.parent.mkdir(parents=True)
        self.file.write_text(source)
        (root/'run.json').write_text('{}')
        self.plan = dict(units={'3:1': filename}, revision=revision, reference=sha256(reference.encode()).hexdigest())
        self.rows = {}
        symbols, items = [], []
        for sid, prototype in self.prototypes.items():
            n = int(sid[2:])
            symbols.append(SimpleNamespace(name='_ZN3app5'+('Other' if n == 4 else 'Panel')+'4'+prototype[-6:-2]+'Ev',
                                           index=n, table=3, kind=2, value=100*n, size=6))
            items.append(dict(unit='3:1', symbol=sid, address=100*n, size=6, prototype=prototype))
            state = 'different' if n == 2 else 'exact'
            self.rows[sid] = dict(state=state, judge_state=state, object_sha256='1'*64,
                                  facts=['binding '+sid, 'checks function '+sid])
        cfg = SimpleNamespace(root=self.root, data=dict(reference=dict(commit=revision)))
        self.unit = SimpleNamespace(config=cfg, item=items[0], unit='3:1', plan=self.plan,
                                    before=self.rows['3:2'], record=dict(bodies=slots), source=filename,
                                    source_root=root/'current', target=symbols[0], original=SimpleNamespace(symtab=symbols),
                                    body=lambda: b'{ return count; }')
        self.pin()
        self.enterContext(patch.object(examples.auto_publish, '_queue', return_value=(self.plan, items, self.rows)))

    def test_member_replay_reprojects_only_the_pinned_dedicated_branch(self):
        ref = self.root/'Code/BF2/Panel.cpp'
        source = b"""namespace app {
#if DEDICATED
int Panel::size() { return count; }
#else
int Panel::size() { return other; }
#endif
}
"""
        ref.write_bytes(source)
        git(self.root, 'add', 'Code')
        git(self.root, 'commit', '-qm', 'server branches')
        revision = git(self.root, 'rev-parse', 'HEAD')
        self.unit.config.data['reference']['commit'] = revision
        profile = dict(program='bf2-linux-ia32', spec=dict(options=['-DDEDICATED=1']))
        self.plan.update(revision=revision, reference=sha256(source).hexdigest(), profile=profile)
        self.assertEqual(examples._pinned(self.unit, self.prototypes), source)
        result = examples._pinned(self.unit, self.prototypes, dedicated=True)
        self.assertIn(b'return count;', result)
        self.assertNotIn(b'return other;', result)
        self.plan['reference'] = '0'*64
        self.assertEqual(examples._pinned(self.unit, self.prototypes, dedicated=True), b'')

    def pin(self):
        self.unit.inputs = {self.unit.source: sha256(self.file.read_bytes()).hexdigest()}
        deps = build.dependency_hashes(self.unit.source_root, ['/checkout/'+self.unit.source])
        for row in self.rows.values():
            row.update(source_sha256=self.unit.inputs[self.unit.source], dependencies=deps)

    def test_exact_correction_from_same_class_and_pinned_commit(self):
        same, hints = examples.context(self.unit)
        self.assertTrue(same)
        self.assertEqual(len(hints), 1)
        self.assertIn('app::Panel::read()', hints[0])
        self.assertIn('return oldValue;', hints[0])
        self.assertIn('return newValue', hints[0])
        self.assertNotIn('unrelated', hints[0])
        self.assertNotIn('tmp[99]', hints[0])
        self.plan['reference'] = '0'*64
        same, hints = examples.context(self.unit)
        self.assertFalse(same)
        self.assertNotIn('oldValue', hints[0])

    def test_mismatched_pin_measured_object_or_binding_excludes_sibling(self):
        for change in (dict(object_sha256='0'*64), dict(source_sha256='0'*64), dict(facts=[]),
                       dict(state='different'), dict(judge_state='unverified'), dict(dependencies={})):
            with self.subTest(change=change), patch.dict(self.rows['3:3'], change):
                self.assertEqual(examples.context(self.unit), (True, []))
        self.file.write_text(self.file.read_text()+'\n')
        self.assertEqual(examples.context(self.unit), (False, []))

    def test_changed_slot_cannot_supply_a_different_body(self):
        self.file.write_text(self.file.read_text().replace('slot_3_3', 'swap').replace(
            'slot_3_4', 'slot_3_3').replace('swap', 'slot_3_4'))
        self.pin()
        self.assertEqual(examples.context(self.unit), (True, []))


class Context(unittest.TestCase):
    def setUp(self):
        self.unit = SimpleNamespace(config=SimpleNamespace(data=dict(chat=dict(packet_bytes=3000))),
                                    original=None, target=None, body=lambda: b'{ return x; }')
        self.compare = SimpleNamespace(unit=self.unit, baseline=dict(state='different', percentage=10, diagnostics='x'))
        self.enterContext(patch.object(worker_context.virtual_context, 'render', return_value='## Virtual slots\n'))

    def packet(self, reference=None):
        return worker_context.enrich(self.compare, 'listing\n', reference, function={'id': 42})

    def test_pinned_current_only_when_supplied_and_same(self):
        with patch.object(worker_context, 'pinned_body', return_value=(dict(commit='pinned'), self.unit.body())):
            ref = worker_context.reference(self.compare, {})
        packet = self.packet(ref)
        self.assertTrue(auto_experiment.evidence(packet)['reference'])
        self.assertEqual(packet.count('return x;'), 1)
        self.assertFalse(auto_experiment.evidence(self.packet())['reference'])
        self.unit.config.data['chat']['packet_bytes'] = 106
        omitted = self.packet(ref)
        self.assertIn('Omitted', omitted)
        self.assertFalse(auto_experiment.evidence(omitted)['reference'])
        self.unit.config.data['chat']['packet_bytes'] = 3000
        self.unit.body = lambda: b'{ return y; }'
        self.assertFalse(auto_experiment.evidence(self.packet(ref))['reference'])

    def test_context_before_optional_evidence_and_no_partial_examples(self):
        self.unit.class_examples = lambda: (True, ['é'*65+'\n', 'x'*1400])
        self.unit.cross_context = lambda: 'other evidence\n'
        text = self.packet()
        self.assertTrue(auto_experiment.evidence(text)['reference'])
        self.assertLess(text.index('Measured methods'), text.index('Virtual slots'))
        self.assertLess(text.index('Measured methods'), text.index('other evidence'))
        self.assertNotIn('x'*10, text)
        self.unit.config.data['chat']['packet_bytes'] = len(text.encode())-70
        short = self.packet()
        self.assertNotIn('é', short)
        self.assertLessEqual(len(short.encode()), self.unit.config.data['chat']['packet_bytes'])

    def test_no_padding_scaffolding_or_unbounded_examples(self):
        for bad in ('char b[100]; (void)b;', 'if (0) log();', 'volatile int x = 1;', 'return byte23;',
                    'return reinterpret_cast<T*>(this);', 'return this + 8;', 'return '+('x'*450)+';'):
            with self.subTest(body=bad):
                self.assertFalse(examples._example(('{ '+bad+' }').encode()))
