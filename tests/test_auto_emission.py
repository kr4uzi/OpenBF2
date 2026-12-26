"""Only the toolchain is simulated here. The queue checks, the comparison and the acceptance are the ordinary ones."""
from contextlib import ExitStack
from hashlib import sha256
import itertools
from pathlib import Path
import re
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF, Unusable
from match_fixtures import Writer
import recon
from recon import (auto, auto_blockers, auto_boundary, auto_dedicated, auto_discover, auto_emission as step,
                   auto_extend, auto_plan, auto_receipts, auto_recompile, auto_refill, auto_saved, auto_schedule,
                   build, comparison, emission)
from recon.config import Config, ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash


KEY, PATH, HEADER = '3:1', 'src/Shop.cpp', 'src/Shop.h'
PLACES = {'open': 0, 'sell': 1, 'close': 2}      # the order of the original is the position that each body needs
SIDS = {'open': '3:2', 'sell': '3:3', 'close': '3:4'}
SIZE, WRONG, NEAR, FAR = 4, 9, 5, 8                # bytes of a function, and values that make a body wrong
PARKED = dict(status='parked', runs=[])
DEFINITION = re.compile(r'(inline )?(?:int )?Shop::(~?\w+)\(\)[^{]*\{ (?:return (\d);)? ?\}'
                        r'|void turn_state_\w+\(((?:int turn_a\d+, )*)')


def symbol(name):
    return '_ZN4ShopD1Ev' if name.startswith('~') else '_ZN4Shop%d%sEv' % (len(name), name)


def definition(name, value=None):
    if name.startswith('~'):
        return 'Shop::~Shop() { }\n'
    slot = 'slot_'+SIDS[name].replace(':', '_')
    return 'int Shop::%s() /* recon:%s */ { return %d; } /* end:%s */\n' % (
        name, slot, PLACES[name] if value is None else value, slot)


def original():
    writer = Writer(2)
    writer.section('.text', bytes(value for value in (*PLACES.values(), 7) for _ in range(SIZE)), address=0x1000,
                   flags=6)
    writer.symbol('Shop.cpp', binding=0, kind=4, section=0xfff1)
    for name, place in PLACES.items():
        writer.symbol(symbol(name), 0x1000+SIZE*place, SIZE)
    writer.symbol(symbol('~Shop'), 0x1000+SIZE*3, SIZE, binding=2)
    return writer.build()


def emitted(text, destructor, invented):
    """An object in which a body is right only in the position of the register turn that it needs."""
    writer, code, turn = Writer(1), bytearray(), 0
    found = []
    for match in DEFINITION.finditer(text):
        inline, name, value, guards = match.groups()
        if name is None:
            turn = guards.count('turn_a')
            continue
        if inline:
            continue
        place, value = (7, 7) if name == '~Shop' else (PLACES[name], int(value))
        right = destructor if name == '~Shop' else turn == place == value
        found.append((symbol(name), len(code)))
        code += bytes([FAR]*SIZE if value == FAR else [place, place, value, place if right else WRONG])
        turn += 2 if value == 6 else 1                      # one expression consumes an extra register
    writer.section('.text', bytes(code), flags=6)
    writer.symbol('Shop.cpp', binding=0, kind=4, section=0xfff1)
    for name, place in found:
        writer.symbol(name, place, SIZE)
    if invented:                                             # the name of an unnamed namespace, new in every build
        writer.symbol('_GLOBAL__N_%d' % next(invented), 0, 0, binding=0, kind=0)
    return writer.build()


class Case(unittest.TestCase):
    text = definition('sell')+definition('open')+definition('close')
    switches = {}
    lost = refuse = False
    invented = None

    def setUp(self):
        self.enterContext(patch.object(build, 'compile_step', side_effect=self.compiler))
        self.enterContext(patch.object(build, 'kit_identity', return_value=dict(kit='fixture')))
        self.enterContext(patch.object(step, 'log'))
        self.enterContext(patch.object(auto_receipts, 'log'))
        self.enterContext(patch.object(auto_schedule, 'log'))
        self.start()

    def restart(self, text, **state):
        self.text = text
        self.start(**state)

    def start(self, **changes):
        """A queue with one measured file."""
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        data = getattr(getattr(self, 'view', None), 'data', dict(emission=dict(self.switches)))
        self.view = view = SimpleNamespace(root=root, pool_unit=KEY, original=lambda _: root/'image',
                                           data=data)
        atomic_bytes(root/'image', original())
        self.image = ELF.read(root/'image')
        spec = dict(kit='fixture', compiler='fixture', options=[], includes=['src'])
        profile = dict(program=auto_plan.PROGRAM, program_sha256=file_hash(root/'image'), fingerprint='fixture',
                       judge_sha256=build.judge_hash(), spec=spec, identity=dict(kit='fixture'), language='c++')
        items = [dict(symbol=sid, unit=KEY, address=0x1000+SIZE*PLACES[name], size=SIZE, prototype='Shop::%s()' % name)
                 for name, sid in SIDS.items()]
        slots = {sid: 'slot_'+sid.replace(':', '_') for sid in SIDS.values()}
        record = dict(bodies=slots, source=PATH, name='Shop.cpp', kind='source', option_set='fixture')
        desc = dict(version=1, defaults={}, option_sets=dict(fixture=spec), units={KEY: record})
        plan = dict(profile=profile, description=desc, units={KEY: PATH}, pilot=[], remainder=items)
        self.folder = folder = auto_plan.folder(view)
        atomic_json(folder/'current/targets'/auto_plan.PROGRAM/'build.json', desc)
        atomic_bytes(folder/'current'/PATH, self.text.encode())
        atomic_bytes(folder/'current'/HEADER, b'class Shop;\n')
        plan['files'] = comparison.source_inputs(folder/'current')
        for path in plan['files']:
            atomic_bytes(folder/'baseline'/path, (folder/'current'/path).read_bytes())
        self.builds, refuse, self.refuse = [], self.refuse, False
        rows = auto_plan.measure(view, plan, self.image, folder/'current', items, assisted=True)
        base = dict(plan=digest(plan), results=rows)
        state = dict(baseline=digest(base), snapshot=digest(base), files=comparison.source_inputs(folder/'current'),
                     checked=['baseline'], finished={}) | changes
        atomic_json(folder/'checks'/(digest(base)+'.json'), base)
        for name, value in (('plan', plan), ('baseline', base), ('run', state)):
            atomic_json(folder/(name+'.json'), value)
        self.policy = SimpleNamespace(profile=profile, scope=dict(plan['units']), mapped={}, partial={}, owners=None,
                                      covered={}, evidence={}, providers={}, live={}, graph={}, calls={},
                                      index=lambda _: None, owner=lambda *_: ({}, None))
        self.plan = plan
        self.q = self.queue()
        self.builds.clear()
        self.refuse = refuse

    def queue(self):
        return auto_schedule.Queue(self.view, self.plan, auto.read(self.folder/'run.json'), self.policy)

    def compiler(self, config, kit, command, work):
        (work/'unit.d').write_text('unit.o: /checkout/%s /checkout/%s\n' % (PATH, HEADER))
        if '-c' not in command:
            return SimpleNamespace(returncode=0, stdout='')
        text = (config.root/PATH).read_text()
        self.builds.append(text)
        atomic_bytes(work/'unit.o', emitted(text, self.lost, self.invented))
        return SimpleNamespace(returncode=int(self.refuse), stdout='')

    def displace(self):
        auto_plan.measure(self.view, self.plan, self.image, self.folder/'current', self.plan['remainder'],
                          assisted=True, replacements={HEADER: b'class Shop { };\n'})
        self.builds.clear()

    def settle(self):
        return step.settle([self.q], [self.q], self.image)

    def pause_after(self, builds):
        """The pause file appears while this many builds are done."""
        def measure(*args, **options):
            rows = real(*args, **options)
            if len(self.builds) >= builds:
                (self.folder/'pause').touch()
            return rows

        real = auto_plan.measure
        return patch.object(auto_plan, 'measure', side_effect=measure)

    def pay(self, *queues, limit=1, stopped=None, **options):
        """(folder, function) of each paid attempt. The first one ends the pass."""
        paid = []

        def process(view, plan, image, rows, state, groups, *_, **__):
            paid.extend((view.root, item['symbol']) for _, items in groups for item in items)
            raise ReconError('paid')

        with patch.object(auto, 'process', side_effect=process):
            try:
                self.assertEqual(auto_schedule.dispatch(list(queues), self.image, limit, **options), (0, stopped))
            except ReconError as error:
                self.assertEqual(str(error), 'paid')
        return paid

    def repair(self, limit=8):
        return step.run([self.q], self.image, limit)

    def states(self, q=None):
        return [(q or self.q).rows[sid]['state'] for sid in SIDS.values()]

    def current(self):
        return (self.folder/'current'/PATH).read_text()


class RepairTest(Case):
    switches = dict(repair=True)

    def test_the_order_of_the_original_makes_right_bodies_exact(self):
        self.assertEqual(self.states(), ['different', 'different', 'exact'])
        trial, = self.repair()
        self.assertEqual((trial['kind'], trial['unit'], trial['status'], trial['state']),
                         ('emission', KEY, 'accepted', 'exact'))
        self.assertEqual(self.states(), ['exact']*3)
        self.assertEqual(self.states(self.queue()), ['exact']*3)
        self.assertEqual(self.current(), definition('open')+definition('sell')+definition('close'))
        self.assertEqual(self.repair(), [])
        self.assertFalse((self.view.root/PATH).exists())

    def test_nothing_happens_without_the_local_table(self):
        for data in ({}, dict(emission=dict(positions=True)), dict(emission=dict(repair=False))):
            self.view.data = data
            self.assertEqual(self.repair(), [])
        del self.view.data
        self.assertEqual(self.repair(), [])
        self.assertEqual(self.builds, [])
        self.assertEqual(self.current(), self.text)

    def test_added_facts_alone_cannot_repair_the_file(self):
        self.restart(definition('sell', 5)+definition('open', 5)+definition('close'))
        trial, = self.repair()
        self.assertEqual((trial['status'], trial['reason']), ('rejected', 'no newly exact function'))
        self.assertEqual(self.current(), self.text)
        self.assertEqual(self.states(), ['different', 'different', 'exact'])
        self.restart(definition('open')+definition('close')+definition('sell'))
        self.assertEqual(self.states(), ['exact', 'different', 'different'])
        trial, = self.repair()
        self.assertEqual((trial['status'], trial['symbol']), ('accepted', '3:3'))

    def test_a_change_without_new_evidence_is_rejected(self):
        with patch.object(auto_plan, 'measure', side_effect=lambda *_, **__: dict(self.q.rows)):
            trial, = self.repair()
        self.assertEqual((trial['status'], trial['reason']), ('rejected', 'no newly exact function'))
        self.assertEqual(self.current(), self.text)

    def test_a_change_never_alters_a_body(self):
        other = SimpleNamespace(text=self.text.replace('return 0', 'return 8'))
        with patch.object(emission, 'change', return_value=other):
            self.assertEqual(self.repair(), [])
        self.assertEqual(self.builds, [])

    def test_a_changed_checkpoint_is_never_overwritten(self):
        state = auto.read(self.folder/'run.json') | dict(checked=['baseline', 'other'])
        atomic_json(self.folder/'run.json', state)
        with self.assertRaisesRegex(ReconError, 'changed emission checkpoint'):
            self.repair()
        self.assertEqual((self.builds, auto.read(self.folder/'run.json')), ([], state))

    def test_a_change_that_gains_nothing_is_tried_once(self):
        self.restart(definition('sell', 5)+definition('open', 5)+definition('close', 5))
        trial, = self.repair()
        self.assertEqual((trial['status'], trial['reason']), ('rejected', 'no newly exact function'))
        self.assertEqual(trial['symbol'], KEY)               # no function of the file had a trial of its own
        count = len(self.builds)
        self.assertEqual(self.repair(), [])
        self.q = self.queue()
        self.assertEqual(self.repair(), [])
        self.assertEqual(len(self.builds), count)
        self.assertEqual(self.current(), self.text)

    def test_other_inputs_allow_another_trial(self):
        def stamps(key=KEY):
            return {stamp for stamp, _ in step._texts(self.q, self.image, key, obj, self.text, items)}

        items = self.plan['remainder']
        obj = step._object(self.q, self.image, KEY, items)
        first = stamps()
        self.assertEqual((len(first), first), (1, stamps()))
        self.assertTrue(first.isdisjoint(stamps('3:9')))
        for place in (self.plan['profile'], self.plan['description'], self.q.rows[items[0]['symbol']]['dependencies']):
            with patch.dict(place, other='changed'):
                self.assertTrue(first.isdisjoint(stamps()))

    def test_a_text_that_cannot_be_compared_is_a_rejected_trial(self):
        self.refuse = True
        trial, = self.repair()
        self.assertEqual(trial['status'], 'rejected')
        self.assertIn('compiler exit 1', trial['reason'])
        self.assertEqual(self.current(), self.text)
        self.restart(self.text)
        with patch.object(auto_plan, 'measure', side_effect=Unusable('open')):
            trial, = self.repair()
        self.assertEqual((trial['status'], trial['reason'], self.current()), ('rejected', 'open', self.text))

    def test_a_definition_that_the_original_has_inline_leaves_the_turn_to_the_others(self):
        self.restart('Shop::~Shop() { }\n'+definition('open')+definition('sell')+definition('close'))
        self.assertEqual(self.states(), ['different']*3)
        self.lost = False                                    # the ordinary copy was compiled wrong
        trial, = self.repair()
        self.assertEqual((trial['status'], self.states()), ('accepted', ['exact']*3))
        self.assertTrue(self.current().startswith('inline Shop::~Shop() { }\n'))

    def test_an_object_that_a_header_trial_replaced_is_built_again(self):
        self.displace()
        trial, = self.repair()
        self.assertEqual((trial['status'], self.states()), ('accepted', ['exact']*3))

    def test_invented_names_still_require_the_exact_object_digest(self):
        self.invented = itertools.count()
        self.restart(self.text)
        self.displace()
        self.assertEqual(self.repair(), [])
        self.q = self.queue()
        self.assertEqual(self.repair(), [])
        self.assertEqual((self.builds, self.current()), ([self.text], self.text))
        self.assertIn('object digest differs', auto_receipts.log.call_args.args[2])

    def test_a_pause_while_the_object_is_built_again_ends_the_free_work(self):
        self.displace()
        with self.pause_after(1):
            self.assertEqual(self.repair(), [])
        self.assertEqual((len(self.builds), self.current()), (1, self.text))

    def test_a_file_that_is_measured_differently_without_a_change_is_left_alone(self):
        self.displace()
        other = {sid: row | dict(percentage=1) for sid, row in self.q.rows.items()}
        with patch.object(auto_plan, 'measure', return_value=other) as asked:
            self.assertEqual(self.repair(), [])
        self.assertEqual((asked.call_count, self.current()), (1, self.text))
        auto_receipts.log.assert_called_once_with(
            'Object replay', KEY, 'changed comparison results for 3:2 (percentage)', flush=True)

    def test_a_file_without_its_object_is_left_alone(self):
        for error in (comparison.CompileError('killed'), Unusable('open'), ReconError('host')):
            self.restart(self.text)
            self.displace()
            with patch.object(auto_plan, 'measure', side_effect=error):
                if str(error) == 'host':                     # an error of the build host is no property of a file
                    self.assertRaisesRegex(ReconError, 'host', self.repair)
                else:
                    self.assertEqual(self.repair(), [])
            self.assertNotIn('type_trials', self.q.state)

    def test_a_file_that_is_not_bound_stays_open_to_its_own_retry(self):
        measure = auto_plan.measure

        def unbound(*args, **options):
            return {sid: row | dict(state='unverified', judge_state='unverified', facts=[],
                                    diagnostics=auto_boundary._FAILURE)
                    for sid, row in measure(*args, **options).items()}

        self.enterContext(patch.object(auto_plan, 'measure', side_effect=unbound))
        self.enterContext(patch.object(auto_dedicated, '_enabled', return_value=True))
        self.restart(self.text)
        self.plan = plan = self.plan | dict(version=3, files=self.q.state['files'])
        base = auto.read(self.folder/'baseline.json') | dict(plan=digest(plan))
        state = self.q.state | dict(baseline=digest(base), snapshot=digest(base))
        atomic_bytes(self.folder/'baseline'/PATH, self.text.encode())
        atomic_bytes(self.folder/'baseline'/HEADER, b'class Shop;\n')
        atomic_json(self.folder/'checks'/(digest(base)+'.json'), base)
        for name, value in (('plan', plan), ('baseline', base), ('run', state)):
            atomic_json(self.folder/(name+'.json'), value)
        self.q = self.queue()
        self.assertTrue(auto_boundary._untouched(self.folder, KEY, plan))
        self.assertEqual((self.repair(), self.builds), ([], []))
        self.assertTrue(auto_boundary._untouched(self.folder, KEY, plan))

    def test_reselection_cannot_exceed_the_local_budget(self):
        queues, wrong = [], definition('sell', 5)+definition('open', 5)+definition('close', 5)
        for text, parked in ((wrong, SIDS.values()), (wrong, SIDS.values()), (self.text, ())):
            self.restart(text, finished=dict.fromkeys(parked, PARKED))
            queues.append(self.q)
        self.assertEqual([trial['status'] for trial in step.run(queues, self.image, 2)], ['rejected']*2)
        self.assertEqual(self.states(), ['different', 'different', 'exact'])
        self.assertEqual(self.pay(*queues), [(self.view.root, '3:2')])
        self.assertEqual(self.states(), ['different', 'different', 'exact'])
        self.assertEqual(queues[0].policy.emission_budget.repairs, 0)

    def test_a_source_with_synthetic_stack_padding_gets_no_repair(self):
        self.restart(self.text.replace('return 0;', 'char pad[128]; return 0;'))
        self.assertEqual(self.repair(), [])
        self.assertEqual(self.builds, [])

    def test_a_new_exact_requires_a_marked_slot(self):
        with patch.dict(self.plan['description']['units'][KEY]['bodies'], {'3:3': 'unrelated'}):
            self.assertEqual(self.repair(), [])
        self.assertEqual(self.builds, [])

    def test_a_changed_file_with_diagnostic_lines_gets_no_repair(self):
        self.restart(self.text.replace('return 0;', 'BF_ASSERT(valid); return 0;'))
        self.assertEqual(self.repair(), [])
        self.assertEqual(self.builds, [])

    def test_a_pause_prevents_acceptance_even_when_the_trial_matched(self):
        with self.pause_after(1):
            self.assertEqual(self.repair(), [])
        self.assertEqual((self.current(), len(self.builds)), (self.text, 1))
        (self.folder/'pause').unlink()
        trial, = self.repair()
        self.assertEqual((trial['status'], trial['symbols']), ('accepted', ['3:2', '3:3']))

    def test_an_accepted_repair_asks_for_another_choice(self):
        self.assertTrue(self.settle())
        self.assertEqual(self.states(), ['exact']*3)
        self.assertFalse(self.settle())

    def test_a_saved_body_is_compared_again_before_paid_work(self):
        saved, body = [], re.search(r' \*/ (.*?) /\*', definition('open'))[1].encode()
        self.enterContext(patch.object(auto_saved, 'candidates', side_effect=lambda view, plan, state, item: (
            saved if item['symbol'] == '3:2' else [])))
        self.enterContext(patch.object(auto_blockers, 'retry', side_effect=lambda view, plan, item, *_: (
            'earned' if item['symbol'] == '3:2' else None)))
        for limit, states in ((3, ['exact']*3), (0, ['different', 'exact', 'exact'])):
            self.restart(definition('sell')+definition('open', 5)+definition('close'),
                         finished={'3:2': PARKED | dict(symbol='3:2')})
            files = dict(self.q.state['files'])              # what the body was compared with, the old order
            saved[:] = [auto_saved.Saved(body, dict(candidate=sha256(body).hexdigest(), context='c'), False, files,
                                         {path: files[path] for path in (PATH, HEADER)}, (), 60., {})]
            self.policy.recompilations = auto_recompile.Replays(limit)
            self.assertEqual((self.pay(self.q), self.states()), ([], states))

    def test_every_text_is_tried_before_a_paid_attempt(self):
        self.lost = True
        self.restart('Shop::~Shop() { }\n'+self.text)
        self.refuse = True
        self.assertFalse(self.settle())
        self.assertEqual(([t['status'] for t in self.q.state['type_trials'].values()], len(self.builds)),
                         (['rejected']*3, 3))

    def test_a_refused_repair_does_not_hold_up_paid_work(self):
        self.restart(definition('sell', 5)+definition('open', 5)+definition('close', 5))
        self.assertEqual(self.pay(self.q), [(self.view.root, '3:2')])
        self.assertEqual([trial['status'] for trial in self.q.state['type_trials'].values()], ['rejected'])

    def test_evidence_that_would_be_lost_decides(self):
        self.lost = True                                     # the matcher has accepted the ordinary copy
        self.restart('Shop::~Shop() { }\n'+definition('open')+definition('sell')+definition('close'))
        trial, = self.repair()
        self.assertEqual((trial['status'], trial['state']), ('rejected', 'exact'))
        self.assertIn('lost verified evidence', trial['reason'])
        self.assertEqual((self.current(), self.repair()), (self.text, []))


class IdleTest(Case):
    switches = dict(repair=True, positions=True)

    def untouched(self, *changes):
        with ExitStack() as stack:
            for change in changes:
                stack.enter_context(change)
            self.assertEqual(self.repair(), [])
            with patch.object(auto, 'initialize', return_value=(self.q.rows, self.q.state)), (
                    patch.object(self.q, 'refresh')):        # keeps what was changed here
                self.assertFalse(self.settle())
        self.assertEqual(self.builds, [])

    def test_only_an_idle_registered_file_is_touched(self):
        self.start(finished={'3:2': PARKED, '3:3': PARKED})
        self.q.ready = [dict(symbol='3:4', unit=KEY)]
        q, plan, policy = self.q, self.plan, self.policy
        other, pin = 'src/Shop.c', q.state['files'][PATH]
        atomic_bytes(self.folder/'current'/other, self.text.encode())
        for changes in (
                [patch.object(q, 'interrupted', True)],
                [patch.object(q, 'replay', ['3:2'])],
                [patch.dict(q.state, snapshot='')],
                [patch.object(policy, 'scope', None)],
                [patch.dict(plan['profile'], program='other')],
                [patch.dict(plan, destructor_family={'D0': ''})],
                [patch.dict(plan, provisional_owner=KEY)],
                [patch.object(self.view, 'publication_pilot', True, create=True)],
                [patch.object(auto, 'paused', return_value=True)],
                [patch.dict(plan, experiments={KEY: {}})],
                [patch.dict(plan, remainder=[])],
                [patch.dict(policy.scope, clear=True)],
                [patch.object(policy, 'owners', {'3:9'})],
                [patch.object(step, '_MAX_BYTES', 10)],
                [patch.dict(q.state['files'], {PATH: '0'*64})],
                [patch.dict(q.rows['3:2'], source_sha256='0'*64)],
                [patch.dict(plan['units'], {KEY: other}), patch.dict(policy.scope, {KEY: other}),
                 patch.dict(q.state['files'], {other: pin})]):
            with self.subTest(change=getattr(changes[0], 'attribute', '') or sorted(changes[0].values)):
                self.untouched(*changes)
        file = self.folder/'current'/PATH
        file.write_text(self.text+'\n')                      # not the file that was measured
        self.untouched()
        file.write_text(self.text)
        file.rename(self.folder/'aside.cpp')
        self.untouched()
        for place in (self.folder/'aside.cpp', self.folder/'current'/other):
            file.symlink_to(place)                           # one leads out of the source tree, one does not
            self.untouched()
            file.unlink()
        (self.folder/'aside.cpp').rename(file)
        (self.folder/'current'/other).unlink()
        self.assertEqual(self.repair(0), [])
        self.assertEqual(self.builds, [])
        self.assertTrue(self.repair() and self.builds)       # and without any of that it is

    def test_production_and_partly_mapped_files_are_left_alone(self):
        for name, changes in (('mapped', {KEY: {}}), ('partial', {KEY: {}}),
                              ('live', {PATH: 'a'*64}), ('covered', {'3:2': KEY})):
            with patch.dict(getattr(self.policy, name), changes):
                self.q.refresh()
                self.assertEqual((self.repair(), self.builds), ([], []))
                self.assertFalse(self.settle())
                self.assertEqual((step.held(self.q), self.current()), ({}, self.text))
                self.assertEqual(self.builds, [])

    def test_a_pass_that_only_resumes_does_no_free_work(self):
        self.assertEqual((self.pay(self.q, resume_only=True), self.builds), ([], []))

    def test_a_pause_lets_only_the_present_build_end(self):
        self.lost = True
        text = 'Shop::~Shop() { }\n'+self.text               # three useless texts, then a look at three positions
        self.restart(text)
        self.assertTrue(self.settle())
        self.assertEqual((len(self.builds), step.held(self.q)), (6, {'3:2': 0, '3:4': 2}))
        for builds in range(1, 6):
            self.restart(text)
            with self.pause_after(builds):
                self.assertEqual(self.pay(self.q, stopped='pause file'), [])
            self.assertEqual((len(self.builds), step.held(self.q)), (builds, {}))
            (self.folder/'pause').unlink()
            self.q.policy.emission_budget = step.Budget()    # a resumed pass gets a fresh allowance
            self.assertTrue(self.settle())
            self.assertEqual(step.held(self.q), {'3:2': 0, '3:4': 2})

    def test_a_file_that_cannot_be_read_is_left_alone(self):
        self.restart('int bell /* recon:slot_3_9 */;\n'+self.text)
        self.untouched()
        self.restart(re.sub(r'/\*.*?\*/', '', self.text))     # no body is marked
        self.view.data = dict(emission=dict(positions=True))
        self.untouched()


class PositionTest(Case):
    switches = dict(positions=True)

    def look(self):
        step.settle([self.q], [self.q], self.image)
        return step.held(self.q)

    def ready(self):
        return sorted(row['symbol'] for row in self.q.ready)

    def test_bodies_that_are_right_behind_other_code_wait_for_that_code(self):
        self.assertEqual((self.ready(), step.held(self.q)), (['3:2', '3:3'], {}))
        self.assertEqual(self.look(), {'3:2': 0, '3:3': 1})
        self.assertEqual((self.ready(), self.q.deferred), ([], {'3:2': step.HELD, '3:3': step.HELD}))
        self.assertEqual(len(self.builds), 2)                # no further position once all are found
        self.assertEqual(self.states(), ['different', 'different', 'exact'])
        self.assertEqual(self.current(), self.text)
        self.assertEqual(self.queue().ready, [])             # and it is remembered

    def test_position_ledger_never_marks_a_probe_as_an_ordinary_match(self):
        from recon import auto_ledger
        self.look()
        self.policy.graph = {}
        with patch.object(auto_ledger, '_pilot_remaining', return_value=0):
            report = auto_ledger.snapshot(self.view, self.policy, [self.q], {}, [], {})
        doc = auto.read(self.view.root/auto_ledger.PATH)
        self.assertEqual(report['summary']['context_dependent'], dict(functions=2, bytes=2*SIZE))
        rows = [r for r in doc['units'][KEY]['functions'] if 'context' in r]
        self.assertEqual([r['state'] for r in rows], ['different', 'different'])
        self.assertEqual({r['context']['position'] for r in rows}, {0, 1})
        self.assertFalse(any(r['covered'] for r in rows))

    def test_only_a_real_predecessor_can_convert_probe_matches(self):
        from recon import auto_context
        self.restart(definition('open', 6)+definition('sell')+definition('close'))
        self.assertEqual(self.look(), {'3:3': 1, '3:4': 2})
        self.view.data['emission']['repair'] = True
        self.builds.clear()
        body = b'{ return 0; }'
        saved = auto_saved.Saved(body, dict(candidate=sha256(body).hexdigest()), False,
                                 {}, {}, (), 100., dict(state='different'))
        with patch.object(auto_saved, 'candidates', return_value=[saved]):
            trial, = auto_context.run([self.q], self.image, step.Budget())
        self.assertEqual((trial['status'], trial['predecessor']), ('accepted', '3:2'))
        self.assertEqual(set(trial['symbols']), {'3:3', '3:4'})
        self.assertEqual(self.states(), ['exact']*3)
        self.assertEqual(step.held(self.q), {})
        self.assertTrue(self.builds)
        self.assertTrue(all('turn_state_' not in data for data in self.builds))
        self.assertEqual(self.current(), definition('open')+definition('sell')+definition('close'))

    def earlier_definitions(self):
        from recon import auto_context
        # Both earlier expressions consume an extra register. Fixing either
        # alone still leaves close one place away from its original turn.
        text = definition('open', 6)+definition('sell', 6)+definition('close')
        self.restart(text)
        self.assertEqual(self.look(), {SIDS['close']: 2})
        self.view.data['emission']['repair'] = True
        self.builds.clear()
        budget = step.Budget()
        bodies = {SIDS['open']: b'{ return 0; }', SIDS['sell']: b'{ return 1; }'}

        def candidates(view, plan, state, item):
            body = bodies[item['symbol']]
            return [auto_saved.Saved(body, dict(candidate=sha256(body).hexdigest()), False,
                                     {}, {}, (), 90., dict(state='different'))]

        self.enterContext(patch.object(auto_saved, 'candidates', side_effect=candidates))
        for _ in bodies:
            trial, = auto_context.run([self.queue()], self.image, budget)
            self.assertEqual(trial['reason'], 'no dependent body became exact')
            self.assertEqual(self.current(), text)
        self.assertEqual(len(self.builds), 2)
        return budget

    def test_two_earlier_definitions_must_improve_together_to_restore_the_later_body(self):
        from recon import auto_context
        budget = self.earlier_definitions()
        with patch.object(auto_plan, 'measure', wraps=auto_plan.measure) as measure:
            trial, = auto_context.run([self.queue()], self.image, budget)
            self.assertEqual(measure.call_count, 2)
        self.assertEqual((trial['status'], trial['symbols']), ('accepted', [SIDS['close']]))
        self.assertEqual(set(trial['predecessors']), {SIDS['open'], SIDS['sell']})
        self.assertEqual(self.states(self.queue()), ['exact']*3)
        self.assertEqual(self.current(), ''.join(definition(name) for name in PLACES))
        self.assertTrue(all('turn_state_' not in data for data in self.builds))
        self.assertEqual(auto_context.run([self.queue()], self.image, budget), [])
        self.assertEqual(budget.repairs, 5)

    def test_group_requires_matching_measurements_and_no_header_request(self):
        from recon import auto_context
        budget = self.earlier_definitions()
        q = self.queue()
        prior = next(iter(q.state['type_trials'].values()))
        for change in (dict(measured=None), dict(reason='compiler exit 1'), dict(candidate='changed'),
                       dict(targets=[SIDS['sell']]), dict(owners=['3:9'])):
            with self.subTest(change=change), patch.dict(prior, change):
                self.assertEqual(auto_context.run([q], self.image, budget), [])
        with patch.dict(q.state['finished'], {SIDS['open']: dict(header_request='missing declaration')}):
            self.assertEqual(auto_context.run([q], self.image, budget), [])
        self.assertEqual((len(self.builds), budget.repairs), (2, 6))

    def test_group_splices_only_earlier_marked_definitions_in_source_order(self):
        from recon import auto_context
        first = definition('open', 6).replace('return', '   return')
        second = definition('sell', 6)
        changed = definition('sell').replace('return', '\n    return')

        def together(text):
            edits = {SIDS['sell']: text.replace(second, changed).encode(),
                     SIDS['open']: text.replace(first, definition('open'), 1).encode()}
            return auto_context._together(text, edits, [SIDS['close']])

        self.assertEqual(together(first+second+definition('close')),
                         (definition('open')+changed+definition('close')).encode())
        with self.assertRaisesRegex(emission.Unclear, 'follows its target'):
            together(first+definition('close')+second)
        with self.assertRaisesRegex(emission.Unclear, 'ambiguous'):
            together(first+first+second+definition('close'))

    def test_group_miss_is_remembered_even_when_only_one_predecessor_failed_to_improve(self):
        from recon import auto_context
        budget = self.earlier_definitions()
        measure = auto_plan.measure

        def lose_improvement(*args, **kwargs):
            rows = measure(*args, **kwargs)
            self.assertEqual(rows[SIDS['close']]['state'], 'exact')
            sid = SIDS['sell']
            rows[sid].update(state='different', percentage=self.q.rows[sid]['percentage'])
            return rows

        with patch.object(auto_plan, 'measure', side_effect=lose_improvement) as checked:
            trial, = auto_context.run([self.queue()], self.image, budget)
            self.assertEqual(trial['status'], 'rejected')
            self.assertIn('predecessor did not improve', trial['reason'])
            self.assertEqual(auto_context.run([self.queue()], self.image, budget), [])
            self.assertEqual(checked.call_count, 1)
        self.assertEqual((self.current(), budget.repairs), (self.text, 5))
        self.assertEqual(step.held(self.queue()), {SIDS['close']: 2})

    def saved_predecessor(self, value):
        body = ('{ return %d; }' % value).encode()
        evidence = dict(candidate=sha256(body).hexdigest(), context='old')
        saved = auto_saved.Saved(body, evidence, False, {}, {}, (), 100., dict(state='different'))
        return patch.object(auto_saved, 'candidates', side_effect=lambda *args: (
            [saved] if args[-1]['symbol'] == SIDS['open'] else []))

    def parked_predecessor(self, text):
        self.view.data['emission']['repair'] = False
        self.restart(text)
        self.assertEqual(self.look(), {'3:3': 1, '3:4': 2})
        self.view.data['emission']['repair'] = True
        self.q.state['finished'][SIDS['open']] = PARKED
        atomic_json(self.folder/'run.json', self.q.state)
        self.q.refresh()

    def test_one_measurement_for_a_miss_in_both_saved_body_paths(self):
        from recon import auto_context
        text = definition('open', 6)+definition('sell')+definition('close')
        for predecessor_first in (True, False):
            with self.subTest(predecessor_first=predecessor_first):
                self.parked_predecessor(text)
                replays = auto_recompile.Replays(1)
                budget = step.Budget()
                with self.saved_predecessor(5), patch.object(auto_plan, 'measure', wraps=auto_plan.measure) as measure:
                    if predecessor_first:
                        auto_context.run([self.q], self.image, budget)
                    replays.run([self.queue()], self.image)
                    if not predecessor_first:
                        auto_context.run([self.queue()], self.image, budget)
                    self.assertEqual(measure.call_count, 1)
                trial, = self.queue().state['type_trials'].values()
                self.assertEqual(trial['status'], 'rejected')
                self.assertEqual(trial['kind'], 'predecessor' if predecessor_first else 'saved-body')
                self.assertEqual(budget.repairs, 7 if predecessor_first else 8)
                self.assertFalse(replays.pending)
                self.assertEqual(self.current(), text)
                with self.saved_predecessor(0):
                    trial, = auto_context.run([self.queue()], self.image, budget)
                self.assertEqual(trial['status'], 'accepted')
                self.assertEqual(self.states(self.queue()), ['exact']*3)

    def test_predecessor_miss_requires_the_same_measured_inputs(self):
        from recon import auto_context
        self.parked_predecessor(definition('open', 6)+definition('sell')+definition('close'))
        with self.saved_predecessor(5):
            auto_context.run([self.q], self.image, step.Budget())
            q = self.queue()
            trial, = q.state['type_trials'].values()
            self.assertFalse(list(auto_recompile._pending(q)))
            for record, change in [(trial, dict(measured='changed')), (trial, dict(non_improving_edit=None)),
                                   (trial, dict(owners=['3:9'])), (q.state, dict(snapshot='changed')),
                                   (q.state['files'], {'src/new.h': 'new'}),
                                   (q.plan['profile'], dict(judge_sha256='changed'))]:
                with self.subTest(change=change), patch.dict(record, change):
                    self.assertEqual(len(list(auto_recompile._pending(q))), 1)
            dep = q.rows[SIDS['open']]['dependencies']['/checkout/'+HEADER]
            with patch.dict(q.state['files'], {HEADER: 'new'}), patch.dict(dep, sha256='new'):
                self.assertEqual(len(list(auto_recompile._pending(q))), 1)

    def test_improved_saved_miss_can_still_make_a_dependent_exact(self):
        from recon import auto_context
        self.parked_predecessor(definition('open', FAR)+definition('close')+definition('sell'))
        with self.saved_predecessor(6):
            replays = auto_recompile.Replays(1)
            replays.run([self.q], self.image)
            trial, = replays.trials
            self.assertEqual(trial['status'], 'rejected')
            self.assertGreater(trial['percentage'], self.q.rows[SIDS['open']]['percentage'])
            with patch.object(auto_plan, 'measure', wraps=auto_plan.measure) as measure:
                winner, = auto_context.run([self.queue()], self.image, step.Budget())
                self.assertEqual(measure.call_count, 2)
            self.assertEqual(winner['status'], 'accepted')
            self.assertEqual(winner['symbols'], [SIDS['close']])

    def test_invalid_predecessor_is_recorded_once_and_never_sent_to_the_compiler(self):
        from recon import auto_context
        self.restart(definition('open', 6)+definition('sell')+definition('close'))
        self.look()
        self.view.data['emission']['repair'] = True
        self.builds.clear()
        body = b'{ int buffer[9]; return 0; }'
        saved = auto_saved.Saved(body, dict(candidate=sha256(body).hexdigest()), False,
                                 {}, {}, (), 100., dict(state='different'))
        with patch.object(auto_saved, 'candidates', return_value=[saved]):
            self.assertEqual(auto_context.run([self.q], self.image, step.Budget()), [])
            self.assertEqual(auto_context.run([self.q], self.image, step.Budget()), [])
        self.assertFalse(self.builds)
        self.assertEqual(len(self.q.state['context_skips']), 1)
        self.assertEqual(self.current(), self.text)

    def test_a_wrong_body_keeps_its_turn_and_is_looked_at_once(self):
        self.restart(definition('sell')+definition('open', 5)+definition('close'))
        self.assertEqual(self.look(), {'3:3': 1})
        self.assertEqual((self.ready(), len(self.builds)), (['3:2'], emission.STATES))
        self.assertFalse(self.settle())
        self.assertEqual(len(self.builds), emission.STATES)
        del self.q.state['positions']['3:2']                 # another look at one body leaves the others alone
        atomic_json(self.folder/'run.json', self.q.state)
        self.assertEqual(self.look(), {'3:3': 1})
        self.assertEqual(len(self.builds), 2*emission.STATES)

    def test_a_file_is_looked_at_only_for_a_body_that_is_close(self):
        self.restart(definition('sell', FAR)+definition('open', FAR)+definition('close'))
        self.assertEqual((self.look(), self.builds), ({}, []))
        self.restart(definition('sell', FAR)+definition('open')+definition('close'))
        self.assertGreaterEqual(self.q.rows['3:2']['percentage'], step._NEAR)
        self.assertLess(self.q.rows['3:3']['percentage'], step._NEAR)
        self.assertEqual(self.look(), {'3:2': 0})
        self.assertEqual(set(self.q.state['positions']), {'3:2', '3:3'})

    def test_every_line_keeps_its_number_and_no_object_is_kept(self):
        before = sorted((self.view.root/'cache').rglob('unit.o'))
        self.look()
        self.assertTrue(all(text.count('\n') == self.text.count('\n') for text in self.builds))
        self.assertEqual(sorted((self.view.root/'cache').rglob('unit.o')), before)

    def test_nothing_is_held_without_the_local_table(self):
        for data in ({}, dict(emission=dict(positions=False))):
            self.view.data = data
            with patch.object(auto, 'initialize') as read:
                self.assertFalse(self.settle())
            read.assert_not_called()
        self.assertEqual((self.ready(), self.builds), (['3:2', '3:3'], []))
        self.view.data = dict(emission=dict(positions=True))
        self.look()
        self.view.data = {}
        self.q.refresh()
        self.assertEqual((step.held(self.q), self.ready()), ({}, ['3:2', '3:3']))

    def test_probes_survive_restart_and_elapsed_time_until_inputs_change(self):
        self.view.attribution_pass = 17
        self.view.attribution_run = 'trial'
        first = self.look()
        self.assertEqual(len(first), 2)
        self.view.attribution_pass += 100
        self.q.refresh()
        self.assertEqual((step.positions(self.q), self.look()), (first, first))
        self.assertEqual((self.ready(), len(self.builds)), ([], 2))
        self.view.attribution_pass = 17
        self.view.attribution_run = 'other'
        self.assertEqual(step.held(self.q), first)
        with patch.object(step.time, 'time', return_value=step.time.time()+100000):
            self.assertEqual(step.held(self.q), first)
        self.q.state['positions']['3:2']['position'] = 9999
        self.assertEqual(step.held(self.q), {'3:3': 1})
        self.policy.partial[KEY] = {}
        self.assertEqual(step.held(self.q), {})

    def test_a_pass_cannot_get_another_probe_by_expanding_the_catalog(self):
        config = SimpleNamespace(attribution_run='trial', attribution_pass=12)
        self.policy.config = config
        step.run([self.q], self.image, 2)
        before = self.policy.emission_budget
        self.assertTrue(self.settle())
        self.assertEqual((before.probes, before.repairs), (0, 2))
        self.restart(self.text)
        self.policy.config = config
        step.run([self.q], self.image, 2)
        self.assertIs(self.policy.emission_budget, before)
        self.assertFalse(self.settle())
        self.assertEqual(self.builds, [])
        config.attribution_pass += 1
        step.run([self.q], self.image, 2)
        self.assertTrue(self.settle())

    def test_changed_inputs_release_a_function(self):
        self.look()
        self.q.rows['3:2']['source_sha256'] = '0'*64
        self.assertEqual(step.held(self.q), {'3:3': 1})
        for place in (self.plan['profile'], self.plan['description']):
            with patch.dict(place, other='changed'):
                self.assertEqual(step.held(self.q), {})
        self.q.rows['3:3']['dependencies']['/checkout/src/New.h'] = dict(path='/checkout/src/New.h', sha256='0'*64)
        self.assertEqual(step.held(self.q), {})

    def test_right_bodies_do_not_count_as_stalled_siblings(self):
        wrong = definition('sell')+definition('open')+definition('close', 5)
        self.restart(wrong, finished={'3:2': PARKED, '3:3': PARKED})
        self.assertIn('waiting for parked functions', self.q.deferred['3:4'])
        self.assertEqual(self.look(), {})                    # nothing of this file is next for paid work
        self.assertEqual(step.run([self.q], self.image, 0), [])
        self.assertEqual(self.builds, [])
        self.assertEqual(step.run([self.q], self.image, 1), [])
        self.assertEqual((self.ready(), self.q.deferred), (['3:4'], {'3:2': step.HELD, '3:3': step.HELD}))
        count = len(self.builds)
        self.assertEqual((step.run([self.q], self.image, 1), len(self.builds)), ([], count))

    def test_only_blocked_files_are_looked_at_before_their_turn(self):
        for switches, finished in ((dict(positions=True), {'3:2': PARKED}), ({}, {'3:2': PARKED, '3:3': PARKED})):
            self.view.data = dict(emission=switches)
            self.restart(self.text, finished=finished)
            self.assertEqual((step.run([self.q], self.image, 8), self.builds), ([], []))
        self.view.data = dict(emission=dict(positions=True))
        for text, right in ((self.text, 2), (definition('sell', 5)+definition('open', 5)+definition('close'), 0)):
            queues = []
            for _ in range(2):
                self.restart(text, finished={'3:2': PARKED, '3:3': PARKED})
                queues.append(self.q)
            for looked in (1, 2):                            # a look counts, whatever it finds
                step.run(queues, self.image, 1)
                self.assertEqual([('positions' in q.state, len(step.held(q))) for q in queues],
                                 [(True, right)]*looked+[(False, 0)]*(2-looked))

    def test_a_held_function_keeps_its_blocker(self):
        report = PARKED | dict(header_request='virtual declaration in Base: need Base::open() as virtual int open()')
        self.view.data = {}
        self.restart(self.text, finished={'3:2': report})
        blockers = self.q.blockers
        self.assertEqual(list(blockers), ['3:2'])
        self.view.data = dict(emission=dict(positions=True))
        self.assertEqual(self.look(), {'3:2': 0, '3:3': 1})
        self.assertEqual((self.q.deferred['3:2'], self.q.blockers), (step.HELD, blockers))

    def test_no_paid_attempt_on_a_body_that_is_right(self):
        self.assertEqual(self.pay(self.q, limit=3), [])
        self.restart(definition('sell')+definition('open', 5)+definition('close'))
        self.assertEqual(self.pay(self.q, limit=3), [(self.view.root, '3:2')])

    def test_a_parallel_offer_gets_one_probe_in_total(self):
        queues = []
        for text in (definition('sell', 5)+definition('open', 5)+definition('close'), self.text):
            self.restart(text)
            queues.append(self.q)
        with patch.object(auto_schedule, '_select', return_value=queues):
            self.assertCountEqual(self.pay(*queues, limit=2), [(q.view.root, '3:2') for q in queues])
        self.assertEqual(step.held(queues[1]), {})
        self.assertEqual(queues[1].state.get('positions'), None)
        self.assertEqual(queues[0].policy.emission_budget.probes, 0)

    def test_after_a_hold_the_best_offer_of_all_queues_is_next(self):
        queues = []
        for text, impact in ((definition('sell', 5)+definition('open')+definition('close'), 5),
                             (definition('sell', 5)+definition('open', 5)+definition('close'), 3)):
            self.restart(text)
            self.view.issue_priority = {'3:2': impact}
            self.q.refresh()
            queues.append(self.q)
        first, other = queues
        self.assertLess(auto_schedule.rank(first.ready[0]), auto_schedule.rank(other.ready[0]))
        self.assertEqual(self.pay(*queues), [(other.view.root, '3:2')])
        self.assertEqual(list(step.held(first)), ['3:2'])

    def test_a_sibling_that_a_hold_releases_waits_behind_ordinary_work(self):
        self.restart(definition('sell', 5)+definition('open')+definition('close', 5),
                     finished={'3:2': PARKED, '3:4': PARKED})
        first = self.q
        self.enterContext(patch.object(
            auto_blockers, 'retry', side_effect=lambda view, plan, item, *_: (
                'earned' if item['symbol'] == '3:2' and view is first.view else None)))
        first.view.issue_priority = {'3:2': 9, '3:3': 8}
        first.refresh()
        self.assertEqual([row['symbol'] for row in first.ready], ['3:2'])
        self.restart(definition('sell', 5)+definition('open', 5)+definition('close'))
        self.assertEqual(self.pay(first, self.q), [(self.view.root, '3:2')])
        self.assertTrue(first.ready[0]['parked_siblings'])

    def test_a_change_renews_what_the_queues_share(self):
        self.policy.board = SimpleNamespace(refresh=lambda: seen.append('board'))
        self.policy.recompilations = SimpleNamespace(run=lambda *given: seen.append(given))
        seen, queues = [], [self.q, self.queue()]
        with patch.object(auto_refill, 'bind', side_effect=lambda *given: seen.append(given)):
            self.assertTrue(step.settle(queues, [self.q], self.image))
            self.assertFalse(step.settle(queues, [self.q], self.image))
        self.assertEqual(seen, [([self.q], self.image), (self.policy, queues), 'board'])

    def test_a_changed_checkpoint_is_never_overwritten(self):
        state = auto.read(self.folder/'run.json') | dict(checked=['baseline', 'other'])
        atomic_json(self.folder/'run.json', state)
        with self.assertRaisesRegex(ReconError, 'changed emission checkpoint'):
            step._look(self.q, self.image, KEY)
        self.assertEqual((self.builds, auto.read(self.folder/'run.json')), ([], state))
        self.assertEqual(len(self.look()), 2)                # before a paid attempt it is read again
        self.assertEqual(self.q.state['checked'], ['baseline', 'other'])

    def test_the_stored_state_tells_what_is_next(self):
        state = auto.read(self.folder/'run.json') | dict(finished={'3:2': PARKED, '3:3': PARKED})
        atomic_json(self.folder/'run.json', state)
        self.assertEqual((self.look(), self.ready(), self.builds), ({}, [], []))

    def test_a_file_that_cannot_be_compared_in_this_form_changes_nothing(self):
        self.refuse = True
        self.assertEqual((self.look(), self.ready()), ({}, ['3:2', '3:3']))
        self.assertEqual((self.look(), len(self.builds)), ({}, 1))           # and it is not asked again
        self.restart(self.text)
        with patch.object(auto_plan, 'measure', side_effect=Unusable('open')) as asked:
            self.assertEqual((self.look(), self.look(), asked.call_count), ({}, {}, 1))

    def test_a_failure_on_the_way_leaves_the_other_bodies_open(self):
        def measure(*args, **options):
            if len(self.builds) == 1:
                self.builds.append('')
                raise comparison.CompileError('killed')
            return real(*args, **options)

        real = auto_plan.measure
        with patch.object(auto_plan, 'measure', side_effect=measure):
            self.assertEqual(self.look(), {'3:2': 0})
        self.assertEqual(self.ready(), ['3:3'])
        self.assertEqual(self.look(), {'3:2': 0, '3:3': 1})


    def test_repeated_failure_after_the_first_position_has_one_retry(self):
        real = auto_plan.measure

        def measure(*args, **options):
            if len(self.builds) % 2:
                self.builds.append('')
                raise comparison.CompileError('killed')
            return real(*args, **options)

        with patch.object(auto_plan, 'measure', side_effect=measure):
            for _ in range(3):
                self.assertEqual(self.look(), {'3:2': 0})
        self.assertEqual(len(self.builds), 4)
        self.assertEqual(self.ready(), ['3:3'])


class PassTest(Case):
    switches = dict(repair=True)

    def test_an_accepted_change_is_settled_before_paid_work(self):
        self.view.publication_pilot = False
        catalog = dict(order=[], units={}, summary={})
        for name, value in (('refresh', (catalog, {}, self.image)), ('_queues', ([], {})), ('_continuation', self.q),
                            ('_graph_plans', {}), ('_providers', None), ('status', {}), ('_prerequisites', []),
                            ('log', None)):
            self.enterContext(patch.object(auto_discover, name, return_value=value))
        for name in ('auto_ledger', 'auto_issues', 'auto_recompile', 'auto_refill'):
            self.enterContext(patch.object(recon, name, create=True))
        self.enterContext(patch.object(auto_discover, 'auto_issues'))
        self.enterContext(patch.object(auto_schedule, 'Policy', return_value=self.policy))
        self.enterContext(patch.object(auto_schedule, 'rank_types'))
        self.enterContext(patch.object(auto_extend, 'extended', return_value=self.view))
        self.enterContext(patch.object(auto, 'status', return_value={}))
        paid = self.enterContext(patch.object(auto_schedule, 'dispatch', return_value=(0, None)))
        result = auto_discover.run(self.view, 1, 2, continuation=True, production=True)
        self.assertEqual([(t['kind'], t['status']) for t in result['repairs']], [('emission', 'accepted')])
        self.assertTrue(result['local_only'])
        paid.assert_not_called()


class ConfigTest(unittest.TestCase):
    def load(self, committed='', local=''):
        with tempfile.TemporaryDirectory() as folder:
            Path(folder, 'recon.toml').write_text('version = 1\n'+committed)
            Path(folder, 'recon.local.toml').write_text(local)
            return Config(folder)

    def test_the_table_belongs_to_the_local_file(self):
        table = '[emission]\nrepair = true\n'
        self.assertTrue(step.enabled(self.load(local=table), 'repair'))
        self.assertFalse(step.enabled(self.load(local=table), 'positions'))
        self.assertFalse(step.enabled(self.load(), 'repair'))
        for committed, local in ((table, ''), (table, table), ('', '[emission]\n'), ('', '[emission]\nrepair = 1\n'),
                                 ('', '[emission]\nother = true\n'), ('', 'emission = true\n')):
            with self.assertRaisesRegex(ReconError, 'emission'):
                self.load(committed, local)


if __name__ == '__main__':
    unittest.main()
