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


def binary(values, *, linked=False, runtime=False, extra_data=False, other=False):
    """One byte per function. The original includes a separate library input."""
    writer = Writer(2 if linked else 1)
    start = 0x1000 if linked else 0
    text = writer.section('.text', bytes(values), address=start, flags=6)
    if linked or not (runtime or other):
        writer.symbol('Sample.cpp', binding=0, kind=4, section=0xfff1)
        for i, name in enumerate('fgh'):
            writer.symbol(name, start+i, 1, binding=0, section=text)
    if linked or runtime:
        writer.symbol('crtstuff.c', binding=0, kind=4, section=0xfff1)
        writer.symbol('helper', start+(3 if linked else 0), 1, binding=0, section=text)
    if other:
        writer.symbol('Other.cpp', binding=0, kind=4, section=0xfff1)
        for i, name in enumerate('uvw'):
            writer.symbol(name, start+len(values)-3+i, 1, binding=0, section=text)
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
        self.baseline()

    def baseline(self):
        rows = auto_plan.measure(self.config, self.plan, self.image, self.tree, self.plan['pilot'], assisted=True)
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

    def add_second_file(self):
        key, name = '3:7', 'src/Other.cpp'
        atomic_bytes(self.root/'image', binary([1, 2, 3, 4, 5, 6, 7], linked=True, other=True))
        self.image = ELF.read(self.root/'image')
        self.plan['profile']['program_sha256'] = file_hash(self.root/'image')
        slots = {'3:8': 'u()', '3:9': 'v()', '3:10': 'w()'}
        plain = ''.join(f'static int {n}() {{ return {v}; }}\n' for n, v in zip('uvw', [5, 8, 9]))
        text, markers, rejected = auto_slots.map_slots(plain, slots)
        self.assertFalse(rejected)
        atomic_bytes(self.tree/name, text.encode())
        self.plan['units'][key] = name
        self.plan['description']['units'][key] = dict(name='Other.cpp', source=name, kind='source',
                                                      option_set='fixture', bodies=markers)
        atomic_json(self.tree/owners.MAPPING, self.plan['description'])
        self.plan['pilot'].extend(dict(unit=key, symbol=sid, prototype=prototype, address=0x1004+i, size=1)
                                  for i, (sid, prototype) in enumerate(slots.items()))
        self.enterContext(patch.object(promote, '_registered', return_value=self.plan['units']))
        first = build.compile_step

        def compiler(config, kit, command, work):
            if '/checkout/'+name not in command:
                return first(config, kit, command, work)
            (work/'unit.d').write_text('unit.o: /checkout/'+name+'\n')
            if '-c' in command:
                values = list(map(int, re.findall(r'return (\d+);', (config.root/name).read_text())))
                atomic_bytes(work/'unit.o', binary(values, other=True))
            return SimpleNamespace(returncode=0, stdout='')

        self.enterContext(patch.object(build, 'compile_step', side_effect=compiler))
        self.baseline()

    def test_disjoint_partial_files_and_upgrades_share_one_replay(self):
        self.add_second_file()
        for exact in (2, 4):
            if exact == 4:
                other = self.tree/'src/Other.cpp'
                other.write_text(other.read_text().replace('return 8;', 'return 6;'))
                self.checkpoint('return 8;', 'return 2;')
            with journal.run_lock(self.root), progress_match.publication(), \
                    patch.object(promote.whole, 'measure', wraps=promote.whole.measure) as measure:
                result = promote.run(self.config, 2, publish=True, study=dict(status='validated', winner='1'))
                self.assertEqual(result['status'], 'published', result)
                self.assertEqual(set(result['partial_units']), {OWNER, '3:7'})
                self.assertEqual(result['joint']['functions'], exact)
                self.assertEqual(measure.call_count, 2)
                build.build(self.config, auto_plan.PROGRAM)
                installed = progress_match.measure(self.config, auto_plan.PROGRAM)
                self.assertEqual(measure.call_count, 2)
                self.assertEqual(installed['functions']['exact'], exact)
                self.assertEqual(installed['partial_units'], 2)
            self.assertEqual(installed, progress_match.measure(self.config, auto_plan.PROGRAM))

    def test_later_partial_cannot_rewrite_the_first_staged_source(self):
        self.add_second_file()
        original = owners.attempt
        staged = []

        def overlap(*args, **kwargs):
            changes, desc = original(*args, **kwargs)
            staged.append(args[2].path)
            if len(staged) == 2:
                changes[staged[0]] = b'// would replace the first source\n'
            return changes, desc

        with patch.object(owners, 'attempt', side_effect=overlap), journal.run_lock(self.root):
            result = promote.run(self.config, 2, publish=True, study=dict(status='validated', winner='1'))
        self.assertEqual(result['status'], 'partial', result)
        self.assertEqual(len(staged), 2)
        self.assertEqual(len(result['accepted']), 1)
        self.assertIn('/* RECON:', (self.root/staged[0]).read_text())
        self.assertFalse((self.root/staged[1]).exists())

    def test_pending_batch_replays_the_same_pair_even_with_a_smaller_new_limit(self):
        self.add_second_file()
        original = journal.generated

        def interrupt(root, name, data):
            if name == owners.MAPPING:
                raise SystemExit
            original(root, name, data)

        with patch.object(journal, 'generated', side_effect=interrupt), journal.run_lock(self.root), \
                self.assertRaises(SystemExit):
            promote.run(self.config, 2, publish=True, study=dict(status='validated', winner='1'))
        order = auto.read(promote.pending(self.root))['order']
        self.assertEqual(set(order), {OWNER, '3:7'})
        result = self.promote()
        self.assertEqual(result['status'], 'published', result)
        self.assertEqual(result['accepted'], order)
        self.assertIsNone(promote.pending(self.root))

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

    def test_unstable_diagnostics_bound_sections_and_do_not_record_symbol_names(self):
        def source(suffix):
            writer = Writer(1)
            writer.section('.text', b'same code', flags=6)
            writer.symbol('_ZN_GLOBAL__N_private'+suffix, binding=0, section=1)
            for i in range(18):
                writer.section('.debug'+str(i), b'private'+suffix.encode())
            path = self.root/(suffix+'.o')
            atomic_bytes(path, writer.build())
            return dict(object=path, sha256=file_hash(path))

        first, second = source('A'), source('B')
        result = promote._unstable_difference(first, second)
        self.assertFalse(result['text_changed'])
        self.assertEqual(result['changed_sections'], 19)
        self.assertEqual(len(result['sections']), 12)
        self.assertEqual(result['sections'][0]['name'], '.strtab')
        self.assertEqual(result['renamed_anonymous_symbols'], 1)
        self.assertNotIn('private', str(result))
        with self.assertRaisesRegex(owners.ReconError, 'changed unstable replay object'):
            promote._unstable_difference(first, dict(second, sha256=first['sha256']))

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
        receipt, = (self.root/'state/owners/blocked').glob('*.json')
        diagnostic = auto.read(receipt)['unstable_difference']
        self.assertTrue(diagnostic['text_changed'])
        self.assertEqual(diagnostic['changed_sections'], 1)
        section, = diagnostic['sections']
        self.assertEqual(section['name'], '.text')
        for name, last in [('first', 11), ('repeat', 12)]:
            self.assertEqual(section[name], dict(size=3, sha256=sha256(bytes([1, 8, last])).hexdigest()))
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
