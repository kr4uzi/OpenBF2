"""Provider hints use measured object evidence and never certify a queue candidate."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import auto_partial, auto_plan, auto_weak, headers
from recon.util import digest


def object_fact(name='data', check='data', size=4, align=4):
    return 'checks '+check+' '+json.dumps(dict(name=name, size=size, alignment=align), sort_keys=True)


class WeakTests(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.config = SimpleNamespace(root=self.root)
        p = self.program = Writer(2)
        p.section('.text', bytes(8), flags=6, address=0x1000)
        p.section('.data', bytes(16), flags=3, address=0x2000)
        p.section('.bss', kind=8, size=8, flags=3, address=0x3000)
        p.symbol('member', 0x1000, 4, binding=2)
        p.symbol('data', 0x2004, 4, binding=2, kind=1, section=2)
        p.symbol('zero', 0x3000, 4, binding=2, kind=1, section=3)
        p.symbol('_ZTV3Obj', 0x2008, 8, binding=2, kind=1, section=2)
        p.symbol('strong', 0x2000, 4, binding=1, kind=1, section=2)
        self.image = ELF(p.build())
        self.pin = sha256(self.image.data).hexdigest()
        self.profile = dict(program=auto_plan.PROGRAM, program_sha256=self.pin)

    def test_accept_only_complete_evidence_for_the_original_object(self):
        facts = ['header_copies function 5:1', 'binding 5:1', object_fact(), 'binding 5:2',
                 object_fact('zero', 'bss'), 'binding 5:3', 'binding 5:4',
                 object_fact('_ZTV3Obj', 'types', 8).replace('checks', 'header_copies'),
                 object_fact('strong'), 'binding 5:5']
        row = dict(self.profile, after=dict(facts=facts, facts_sha256=digest(facts)))
        with patch.object(headers, 'accepted_units', return_value=[(None, row)]):
            self.assertEqual(auto_partial.providers(self.root, self.image), {'5:1', '5:2', '5:3', '5:4'})
            row['program_sha256'] = '0'*64
            self.assertFalse(auto_partial.providers(self.root, self.image))

    def test_binding_and_content_must_agree_in_one_unit(self):
        symbols = auto_partial.WeakSymbols(self.image)
        for facts in ([object_fact()], ['binding 5:2'], [object_fact(size=8), 'binding 5:2'],
                      [object_fact(align=8), 'binding 5:2'], [object_fact(check='bss'), 'binding 5:2'],
                      ['checks types {', 'binding 5:4'], ['checks function 5:2', 'binding 5:2']):
            with self.subTest(facts=facts):
                self.assertFalse(list(auto_partial.bound(facts, symbols)))
        self.program.symbol('data', 0x2000, 4, binding=2, kind=1, section=2)
        symbols = auto_partial.WeakSymbols(ELF(self.program.build()))
        self.assertFalse(list(auto_partial.bound([object_fact(), 'binding 5:2'], symbols)))

    def queue(self, key, path, facts, state):
        item = dict(unit=key, symbol=key+'0')
        plan = dict(profile=self.profile, pilot=[], remainder=[item], units={key: path})
        row = dict(state=state, object_sha256='a'*64, source_sha256='b'*64,
                   facts=[f'unit {key} {self.pin}', *facts])
        return SimpleNamespace(view=self.config, state=dict(files={path: row['source_sha256']}), plan=plan,
                               rows={item['symbol']: row}, replay=[], interrupted=False)

    def test_current_rejections_prioritize_distinct_eligible_providers_only(self):
        path = 'src/Waiting.cpp'
        facts = ['checks function 5:1', 'binding 5:1', object_fact(), 'binding 5:2']
        consumer = self.queue('5:8', path, facts, 'exact')
        provider = self.queue('5:9', 'src/Lead.cpp', facts, 'different')
        policy = SimpleNamespace(scope={'5:8': path, '5:9': 'src/Lead.cpp'}, mapped={}, profile=self.profile,
                                 owners=None)
        folder = self.root/'state/owners/blocked'
        folder.mkdir(parents=True)
        record = folder/('c'*64+'.json')
        trial = dict(kind='source', state='incomplete', tasks=[], regressions=[], exact=1, partial={},
                     weak_differences=['5:1', '5:2'], object_sha256='a'*64)
        blocked = dict(source=path, status='blocked', total=1, exact=1, reason='no complete, regression-free owner',
                       trials=[trial], missing_weak=['5:1', '5:2'])

        def leads():
            record.write_text(json.dumps(blocked))
            return auto_weak.plan(self.config, [consumer, provider], policy, self.image)

        self.assertEqual(leads(), {'5:9': [path]})
        self.assertFalse(auto_partial.providers(self.root, self.image))
        with patch.object(auto_partial, 'accepted', return_value={'5:1', '5:2'}):
            self.assertFalse(leads())
        policy.mapped = {'5:9': {}}
        self.assertFalse(leads())
        policy.mapped = {}
        trial['object_sha256'] = 'f'*64
        self.assertFalse(leads())
        trial['object_sha256'] = 'a'*64
        trial['regressions'] = ['5:1']
        self.assertFalse(leads())
        trial['regressions'] = []
        blocked['missing_weak'] = ['5:2']
        self.assertEqual(leads(), {'5:9': [path]})
        row = provider.rows['5:90']
        row['facts'].remove('binding 5:2')
        self.assertFalse(leads())
        blocked['missing_weak'] = ['5:1']
        self.assertEqual(leads(), {'5:9': [path]})
        row['source_sha256'] = 'd'*64
        self.assertFalse(leads())

    def test_exact_bytes_are_shared_across_outstanding_symbols_and_deduplicated(self):
        from recon import auto_discover
        from unittest.mock import Mock
        function = ['checks function 5:1', 'binding 5:1']
        data = [object_fact(), 'binding 5:2']
        a = self.queue('5:6', 'src/A.cpp', [], 'exact')
        b = self.queue('5:7', 'src/B.cpp', [], 'exact')
        first = self.queue('5:8', 'src/First.cpp', function + function, 'different')
        both = self.queue('5:9', 'src/Both.cpp', function + data, 'different')
        queues = [a, b, first, both]
        policy = SimpleNamespace(scope={}, mapped={}, covered={}, profile=self.profile, owners=None, providers={})
        for q in queues:
            policy.scope.update(q.plan['units'])
            q.refresh = Mock()
        folder = self.root/'state/owners/blocked'
        folder.mkdir(parents=True)
        for q, size, missing in ((a, 90, ['5:1', '5:2']), (b, 20, ['5:1'])):
            item, = q.plan['remainder']
            item.update(address=100, size=size)
            trial = dict(kind='source', state='incomplete', tasks=[], regressions=[], exact=1, partial={},
                         weak_differences=missing, object_sha256='a'*64)
            blocked = dict(source=policy.scope[item['unit']], status='blocked', total=1, exact=1,
                           reason='no complete, regression-free owner', trials=[trial], missing_weak=missing)
            (folder/(digest(blocked)+'.json')).write_text(json.dumps(blocked))

        def update():
            auto_discover._providers(self.config, queues, policy, self.image)
            self.assertEqual(self.config.weak_yields, policy.weak_yields)
            return policy.weak_yields

        self.assertEqual(update(), {'5:6': 45, '5:7': 20, '5:8': 65, '5:9': 110})
        self.assertEqual(self.config.weak_providers, {'5:8': ['src/A.cpp', 'src/B.cpp'],
                                                       '5:9': ['src/A.cpp', 'src/B.cpp']})
        with patch.object(auto_partial, 'accepted', return_value={'5:2'}):
            self.assertEqual(update(), {'5:6': 90, '5:7': 20, '5:8': 110, '5:9': 110})
        policy.covered = {'5:70': '5:7'}
        self.assertEqual(update(), {'5:6': 45, '5:8': 45, '5:9': 90})
        a.interrupted = True
        self.assertEqual(update(), {})
        policy.profile = dict(self.profile, program_sha256='c'*64)
        self.assertEqual(update(), {})

    def test_do_not_count_aliases_and_unverified_slots(self):
        owner = SimpleNamespace(items={sid: dict(address=pos, size=length) for sid, pos, length in
            [('a', 1, 10), ('b', 8, 8), ('c', 16, 20), ('d', 36, 4), ('e', 40, 4)]},
            rows={sid: dict(state='different' if sid == 'c' else 'exact') for sid in 'abcde'})
        self.assertEqual(auto_weak._bytes(owner, {'d': 'unverified'}, {'e': 'present'}), 15)

    def test_additional_bound_code_is_unique_uncovered_and_shared_only_once(self):
        copies = ['header_copies function 5:1', 'binding 5:1']
        consumers = {path: SimpleNamespace(items={'ordinary': dict(address=50, size=6)},
                                          rows={'ordinary': dict(state='exact', facts=copies.copy())})
                     for path in ('one', 'two')}
        requests = [(p, {'5:2'}, {}) for p in consumers]

        def extra(accepted=(), covered=()):
            return auto_weak._bound_bytes(self.image, consumers, requests, set(accepted), set(covered))

        self.assertEqual(extra(), {'one': 2, 'two': 2})
        self.assertFalse(extra(accepted=['5:1']))
        self.assertFalse(extra(covered=['5:1']))
        self.assertFalse(extra(covered=['ordinary']))
        self.assertFalse(extra(accepted=['5:2']))
        consumers['two'].rows['ordinary']['facts'].append('checks function 5:1')
        self.assertEqual(extra(), {'one': 4, 'two': 0})
        self.program.symbol('alias', 0x1000, 4, binding=2)
        self.image = ELF(self.program.build())
        self.assertEqual(extra(), {'one': 0, 'two': 0})

    def test_inline_family_can_need_fewer_providers_than_the_retained_object(self):
        from recon import auto_advance, auto_owners, auto_promote
        image = Writer(2)
        image.section('.text', bytes(16), flags=6, address=0x1000)
        for i, member in enumerate(('one', 'two', 'three', 'four')):
            image.symbol(f'_ZN1A{len(member)}{member}Ev', 0x1000+4*i, 4, binding=2)
        self.image = ELF(image.build())
        symbols = auto_partial.WeakSymbols(self.image)
        self.pin = self.profile['program_sha256'] = symbols.program
        path = 'src/A.cpp'
        q = self.queue('3:6', path, [], 'exact')
        q.plan['remainder'][0].update(address=100, size=48)
        first = self.queue('3:7', 'src/B.cpp', ['checks function 3:1', 'binding 3:1'], 'exact')
        second = self.queue('3:8', 'src/C.cpp', ['checks function 3:2', 'binding 3:2'], 'exact')
        for queue in (q, first, second):
            item, = queue.plan['remainder']
            queue.plan['description'] = dict(option_sets={'opt': {}}, units={item['unit']: dict(option_set='opt')})
            queue.state['snapshot'] = 'checked'
            queue.rows[item['symbol']]['dependencies'] = {}
        policy = SimpleNamespace(scope={'3:6': path, '3:7': 'src/B.cpp', '3:8': 'src/C.cpp'},
                                 mapped={}, profile=self.profile, owners=None, live={})
        owner, = auto_weak._measured([q], policy, symbols)
        rules, storage, _ = auto_promote._rules()
        key = auto_promote._inputs(owner, {}, auto_advance.COMPLETION_TRIALS, rules, storage, {})
        record = self.root/'state/owners/blocked'/(key.stamp+'.json')
        record.parent.mkdir(parents=True)
        source = dict(state='incomplete', tasks=[], regressions=[], exact=1, partial={}, new_matches={},
                      counts=dict(exact=20), weak_differences=['3:1', '3:2', '3:3', '3:4'], object_sha256='a'*64)
        inline = dict(source, kind='inline-family', counts=dict(exact=18), object_sha256='b'*64,
                      weak_differences=['3:1', '3:2', '3:4'])
        best = dict(source, counts=dict(exact=36), object_sha256='c'*64)
        retained = auto_owners._retain(self.config, owner, {path: b'private'}, best)
        detail = dict(source=path, status='blocked', total=1, exact=1, reason='no complete, regression-free owner',
                      trials=[dict(source, kind='source'), inline, dict(best, kind='combined')],
                      missing_weak=['3:1', '3:2', '3:3'], retained=retained)
        accepted = {'3:4'}
        with patch.object(auto_partial, 'providers', return_value=accepted):
            blocked = auto_promote._rejection(owner, detail, dict(units={}), {}, self.root)

        def plan():
            record.write_text(json.dumps(blocked))
            with patch.object(auto_partial, 'accepted', return_value=accepted):
                auto_weak.plan(self.config, [q, first, second], policy, self.image)
            return {t['symbol'] for t in policy.weak_tasks}

        self.assertEqual(plan(), {'3:1', '3:2'})
        self.assertEqual(policy.weak_yields['3:6'], 24)
        group, = self.config.weak_groups
        self.assertEqual(group[:3], (48, path, {'3:1': {'3:7'}, '3:2': {'3:8'}}))
        ready = [(o, None) for o in auto_weak._measured([first, second], policy, symbols)]
        unrelated = (SimpleNamespace(key='3:9'), None)
        self.assertEqual(auto_weak.together(self.config, [unrelated, *ready], 2), [*ready, unrelated])
        self.assertEqual(accepted, {'3:4'})
        self.assertEqual(blocked['missing_weak'], ['3:1', '3:2', '3:3'])
        for change in (dict(regressions=['lost']), dict(partial={'3:60': 'different'}),
                       dict(object_sha256=''), dict(object_sha256=best['object_sha256']),
                       dict(weak_differences=['3:1', '3:9']), dict(weak_differences=['3:4']),
                       dict(state='failed'), dict(new_matches={'3:61': 12}), dict(kind='startup')):
            with self.subTest(change=change), patch.dict(inline, change):
                self.assertEqual(plan(), {'3:1', '3:2', '3:3'})
                self.assertFalse(self.config.weak_groups)
        with patch.dict(blocked):
            del blocked['build_mappings']
            self.assertEqual(plan(), {'3:1', '3:2', '3:3'})
        accepted.add('3:2')
        self.assertFalse(plan())
        accepted.remove('3:2')
        (self.root/retained/path).write_bytes(b'changed')
        self.assertFalse(plan())

    def test_only_the_current_compiler_input_stamp_supplies_demand(self):
        from recon import auto_advance, auto_promote
        path = 'src/A.cpp'
        waiting = self.queue('5:6', path, [], 'exact')
        provider = self.queue('5:8', 'src/B.cpp', ['checks function 5:1', 'binding 5:1'], 'different')
        waiting.plan['description'] = dict(option_sets={'opt': {}}, units={'5:6': dict(option_set='opt')})
        waiting.plan['remainder'][0].update(address=100, size=48)
        waiting.state['snapshot'] = 'checked'
        waiting.rows['5:60']['dependencies'] = {'/checkout/src/A.h': dict(path='/checkout/src/A.h', sha256='d'*64)}
        policy = SimpleNamespace(scope={'5:6': path, '5:8': 'src/B.cpp'}, mapped={}, profile=self.profile,
                                 owners=None, live={'src/A.h': 'd'*64})
        owner, = auto_weak._measured([waiting], policy, auto_partial.WeakSymbols(self.image))
        rules, storage, _ = auto_promote._rules()
        _, _, stamp = auto_promote._inputs(owner, policy.live, auto_advance.COMPLETION_TRIALS, rules, storage, {})
        trial = dict(kind='source', state='incomplete', tasks=[], regressions=[], exact=1, partial={},
                     weak_differences=['5:1'], object_sha256='a'*64)
        blocked = dict(source=path, status='blocked', total=1, exact=1, reason='no complete, regression-free owner',
                       trials=[trial], missing_weak=['5:1'])
        folder = self.root/'state/owners/blocked'
        folder.mkdir(parents=True)
        (folder/(stamp+'.json')).write_text(json.dumps(blocked))
        (folder/('c'*64+'.json')).write_text(json.dumps(dict(blocked, missing_weak=[])))
        self.assertEqual(auto_weak.plan(self.config, [waiting, provider], policy, self.image), {'5:8': [path]})
        self.assertEqual(policy.weak_yields['5:8'], 48)
        policy.live['src/A.h'] = 'e'*64
        self.assertFalse(auto_weak.plan(self.config, [waiting, provider], policy, self.image))
        self.assertEqual(policy.weak_yields, {})
