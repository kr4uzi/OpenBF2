"""Admit and upgrade a mapped source using the real unit and joint matchers."""
from hashlib import sha256
import re
from types import SimpleNamespace
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import (auto, auto_owners as owners, auto_plan, auto_promote as promote,
                   auto_slots, build, comparison, headers, journal, ownership_profile,
                   progress_match, stream_units)
from recon.util import atomic_bytes, atomic_json, digest, file_hash
from support import RootCase


SOURCE = 'src/Sample.cpp'
OWNER, RUNTIME = '3:1', '3:5'
SLOTS = {'3:2': 'f()', '3:3': 'g()', '3:4': 'h()'}
DATA = 'static const char sample[] = "unlocated";\n'


def binary(values, *, linked=False, runtime=False, extra_data=False):
    """One byte per function. The original includes a separate library input."""
    writer = Writer(2 if linked else 1)
    start = 0x1000 if linked else 0
    text = writer.section('.text', bytes(values), address=start, flags=6)
    if not runtime:
        writer.symbol('Sample.cpp', binding=0, kind=4, section=0xfff1)
        for i, name in enumerate('fgh'):
            writer.symbol(name, start+i, 1, binding=0, section=text)
    if linked or runtime:
        writer.symbol('crtstuff.c', binding=0, kind=4, section=0xfff1)
        writer.symbol('helper', start+len(values)-1, 1, binding=0, section=text)
    if extra_data:
        writer.section('.rodata', b'unlocated')
    return writer.build()


class PartialAdmission(RootCase):
    def setUp(self):
        super().setUp()
        self.config = SimpleNamespace(root=self.root, extended_queue=True, original=lambda _: self.root/'image')
        self.folder = auto_plan.folder(self.config)
        self.tree = self.folder/'current'
        self.compiles = 0
        atomic_bytes(self.root/'image', binary([1, 2, 3, 4], linked=True))
        self.image = ELF.read(self.root/'image')
        library = binary([4], runtime=True)
        spec = dict(kit='fixture', compiler='fixture', options=[], includes=['src'])
        identity = dict(kit='fixture', image='offline', rootfs='a'*64)
        profile = dict(status='validated', program=auto_plan.PROGRAM, program_sha256=file_hash(self.root/'image'),
                       spec=spec, kit='fixture', identity=identity, language='c++', pins={},
                       judge_sha256=build.judge_hash(), fingerprint='fixture', experiment='1',
                       compiler_sha256='compiler')
        for module in (owners, promote, auto_plan.stream_stage):
            self.enterContext(patch.object(module, 'RUNTIME', RUNTIME))
        self.enterContext(patch.object(stream_units, 'runtime_input', return_value='/kit/crtbegin.o'))
        self.enterContext(patch.object(stream_units, 'CRT_SHA', sha256(library).hexdigest()))
        self.enterContext(patch.object(build, 'kit_identity', return_value=identity))
        self.enterContext(patch.object(ownership_profile, 'select', return_value=profile))
        self.enterContext(patch.object(promote, '_registered', return_value={OWNER: SOURCE}))

        def compiler(config, kit, command, work):
            if command[0] == 'sh':
                atomic_bytes(work/'unit.o', library)
            else:
                (work/'unit.d').write_text('unit.o: /checkout/'+SOURCE+'\n')
                if '-c' in command:
                    self.compiles += 1
                    source = (config.root/SOURCE).read_text()
                    values = list(map(int, re.findall(r'return (\d+);', source)))
                    self.assertEqual(len(values), len(SLOTS))
                    atomic_bytes(work/'unit.o', binary(values, extra_data=DATA in source))
            return SimpleNamespace(returncode=0, stdout='')

        self.enterContext(patch.object(build, 'compile_step', side_effect=compiler))
        desc = dict(version=1, option_sets=dict(fixture=spec), defaults={},
                    units={RUNTIME: dict(name='crtstuff.c', kind='library', source='',
                                         input='/kit/crtbegin.o', option_set='fixture')})
        journal.generated_json(self.root, owners.MAPPING, desc)
        plain = ''.join(f'static int {name}() {{ return {value}; }}\n' for name, value in zip('fgh', [1, 8, 9]))
        text, slots, rejected = auto_slots.map_slots(plain, SLOTS)
        self.assertFalse(rejected)
        atomic_bytes(self.tree/SOURCE, text.encode())
        desc['units'][OWNER] = dict(name='Sample.cpp', source=SOURCE, kind='source',
                                    option_set='fixture', bodies=slots)
        atomic_json(self.tree/owners.MAPPING, desc)
        items = [dict(unit=OWNER, symbol=sid, prototype=prototype, address=0x1000+i, size=1)
                 for i, (sid, prototype) in enumerate(SLOTS.items())]
        self.plan = dict(description=desc, units={OWNER: SOURCE}, pilot=items, remainder=[], profile=profile)
        rows = auto_plan.measure(self.config, self.plan, self.image, self.tree, items, assisted=True)
        base = dict(plan=digest(self.plan), results=rows)
        atomic_json(self.folder/'plan.json', self.plan)
        atomic_json(self.folder/'baseline.json', base)
        atomic_json(self.folder/'checks'/(digest(base)+'.json'), base)
        atomic_json(self.folder/'run.json', dict(baseline=digest(base), snapshot=digest(base), finished={},
                                                files=comparison.source_inputs(self.tree)))

    def promote(self, *, publish=True):
        with journal.run_lock(self.root):
            return promote.run(self.config, publish=publish, study=dict(status='validated', winner='1'))

    def checkpoint(self, before, after):
        state = auto.read(self.folder/'run.json')
        prior = auto.latest(self.folder, auto.read(self.folder/'baseline.json'), state)
        path = self.tree/SOURCE
        text = path.read_text()
        self.assertEqual(text.count(before), 1)
        path.write_text(text.replace(before, after))
        state['files'] = comparison.source_inputs(self.tree)
        auto.checkpoint(self.config, self.plan, self.image, state, prior)

    def test_parallel_replay_preserves_the_real_judges_verdict(self):
        serial = self.promote(publish=False)
        self.config.compile_workers = 2
        parallel = self.promote(publish=False)
        self.assertEqual(serial['status'], 'verified', serial)
        self.assertEqual(parallel, serial)

    def test_partial_admission_then_incremental_upgrade_and_completion(self):
        self.assertEqual(self.promote(publish=False)['status'], 'verified')
        self.assertFalse((self.root/SOURCE).exists())
        steps = [(None, {'3:3': 'different', '3:4': 'different'}), (8, {'3:4': 'different'}), (9, None)]
        for n, (replace, pending) in enumerate(steps, 1):
            with self.subTest(exact=n):
                if replace:
                    self.checkpoint(f'return {replace};', f'return {n};')
                partial = pending is not None
                result = self.promote()
                self.assertEqual(result['status'], 'published', result)
                self.assertEqual(result['accepted'], [OWNER])
                self.assertEqual(result['partial_units'], [OWNER] if partial else [])
                self.assertEqual(result['joint']['functions'], n)
                self.assertEqual(result['joint']['complete'], int(not partial))
                record = auto.read(self.root/owners.MAPPING)['units'][OWNER]
                self.assertEqual(record.get('partial'), pending)
                source = (self.root/SOURCE).read_text()
                self.assertEqual(source.count('\n'), 3)
                self.assertEqual('/* RECON: partial '+OWNER+' */' in source, partial)
                for sid, slot in record['bodies'].items():
                    self.assertIn('/* recon:'+slot+' */', source)
                    self.assertEqual('/* RECON: different '+sid+' */' in source, sid in (pending or {}))
                receipt, = auto.read(self.root/result['receipt'])['units']
                self.assertEqual(receipt['after']['unit_state'], 'incomplete' if partial else 'complete')
                if partial:
                    self.assertEqual(receipt['exact_symbols'], sorted(SLOTS.keys()-pending.keys()))
                else:
                    self.assertNotIn('/* RECON:', source)
                build.build(self.config, auto_plan.PROGRAM)
                counts = progress_match.measure(self.config, auto_plan.PROGRAM)
                self.assertEqual(counts['functions']['exact'], n)
                self.assertEqual(counts['partial_units'], int(partial))
                self.assertEqual(counts['units']['complete'], int(not partial))
                before = self.compiles
                self.assertEqual(self.promote()['status'], 'current')
                self.assertEqual(self.compiles, before)
                self.assertEqual(len(list(headers.accepted_units(self.root))), n)

    def test_all_functions_exact_with_unverified_data_still_needs_a_unit_match(self):
        self.checkpoint('static int f()', DATA+'static int f()')
        self.checkpoint('return 8;', 'return 2;')
        self.checkpoint('return 9;', 'return 3;')
        result = self.promote()
        self.assertEqual(result['status'], 'published', result)
        self.assertEqual(result['partial_units'], [OWNER])
        self.assertEqual(auto.read(self.root/owners.MAPPING)['units'][OWNER]['partial'], {})
        source = (self.root/SOURCE).read_text()
        self.assertTrue(source.startswith('/* RECON: partial '+OWNER+' */'))
        self.assertEqual(source.count('/* RECON:'), 1)
        build.build(self.config, auto_plan.PROGRAM)
        counts = progress_match.measure(self.config, auto_plan.PROGRAM)
        self.assertEqual(counts['functions']['exact'], 3)
        self.assertEqual(counts['units']['complete'], 0)
        self.assertEqual(counts['partial_units'], 1)
        before = self.compiles
        self.assertEqual(self.promote()['status'], 'current')
        self.assertEqual(self.compiles, before)
        self.checkpoint(DATA, '')
        complete = self.promote()
        self.assertEqual(complete['status'], 'published', complete)
        self.assertEqual(complete['joint']['complete'], 1)
        self.assertNotIn('partial', auto.read(self.root/owners.MAPPING)['units'][OWNER])
        self.assertNotIn('/* RECON:', (self.root/SOURCE).read_text())

    def test_interrupted_upgrade_replays_the_original_partial_preimage(self):
        self.assertEqual(self.promote()['status'], 'published')
        self.checkpoint('return 8;', 'return 2;')
        original = journal.generated

        def interrupt(root, name, data):
            if name == owners.MAPPING:
                raise SystemExit
            original(root, name, data)

        with patch.object(journal, 'generated', side_effect=interrupt), self.assertRaises(SystemExit):
            self.promote()
        self.assertIsNotNone(promote.pending(self.root))
        self.assertIn('return 2;', (self.root/SOURCE).read_text())
        self.assertIn('3:3', auto.read(self.root/owners.MAPPING)['units'][OWNER]['partial'])
        result = self.promote()
        self.assertEqual(result['status'], 'published', result)
        self.assertIsNone(promote.pending(self.root))
        self.assertEqual(auto.read(self.root/owners.MAPPING)['units'][OWNER]['partial'], {'3:4': 'different'})
        self.assertEqual(len(list(headers.accepted_units(self.root))), 2)

    def test_conflicting_weak_copy_waits_for_a_provider(self):
        before = promote._live(self.root)
        with patch.object(owners.auto_partial, 'weak_differences', return_value=['3:8']):
            result = self.promote()
            self.assertTrue(result['local_rejections'])
            self.assertEqual(result['owners'][OWNER]['missing_weak'], ['3:8'])
            self.assertEqual(promote._live(self.root), before)
            builds = self.compiles
            self.assertEqual(self.promote()['status'], 'current')
            self.assertEqual(self.compiles, builds)
            with patch.object(owners.auto_partial, 'providers', return_value={'3:8'}):
                self.assertEqual(self.promote()['status'], 'published')

    def test_discard_conflict_is_deferred_without_overwriting_production(self):
        from recon.config import ReconError
        before = promote._live(self.root)
        with patch.object(promote, '_production', side_effect=ReconError('owner: conflicting joint object evidence')):
            result = self.promote()
        self.assertEqual(result['status'], 'blocked')
        self.assertTrue(result['local_rejections'])
        self.assertEqual(promote._live(self.root), before)
        self.assertIsNone(promote.pending(self.root))
        self.assertEqual(self.promote()['status'], 'current')

    def test_unstable_partial_is_deferred_only_after_a_fresh_repeat(self):
        before = promote._live(self.root)
        compiler = build.compile_step
        built = []

        def unstable(config, kit, command, work):
            result = compiler(config, kit, command, work)
            if command[0] != 'sh' and '-c' in command and '/* RECON: partial' in (config.root/SOURCE).read_text():
                built.append((config.root/SOURCE).read_bytes())
                atomic_bytes(work/'unit.o', binary([1, 8, 10+len(built)]))
            return result

        with patch.object(build, 'compile_step', side_effect=unstable):
            result = self.promote()
        self.assertEqual(result['status'], 'blocked')
        self.assertTrue(result['local_rejections'])
        self.assertEqual(len(built), 2)
        self.assertEqual(built[0], built[1])
        self.assertEqual(len(set(result['owners'][OWNER]['unstable_objects'])), 2)
        self.assertEqual(promote._live(self.root), before)
        self.assertIsNone(promote.pending(self.root))
        count = self.compiles
        self.assertEqual(self.promote()['status'], 'current')
        self.assertEqual(self.compiles, count)
        self.checkpoint('return 8;', 'return 2;')
        self.assertEqual(self.promote()['status'], 'published')

    def test_lost_exact_body_during_independent_upgrade_replay_blocks_installation(self):
        self.assertEqual(self.promote()['status'], 'published')
        before = promote._live(self.root)
        self.checkpoint('return 8;', 'return 2;')
        original = owners.attempt

        def drift(*args, **kwargs):
            changes, mapping = original(*args, **kwargs)
            changes[SOURCE] = changes[SOURCE].replace(b'return 1;', b'return 7;')
            return changes, mapping

        with patch.object(owners, 'attempt', side_effect=drift):
            result = self.promote()
        self.assertEqual(result['status'], 'blocked', result)
        self.assertIn('partial', result['reason'])
        self.assertNotIn('local_rejections', result)
        self.assertEqual(promote._live(self.root), before)
        self.assertIsNone(promote.pending(self.root))
        self.assertEqual(len(list(headers.accepted_units(self.root))), 1)
