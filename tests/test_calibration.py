"""Invented ELF32 compiler output exercises the real cache and independent judge."""
from copy import deepcopy
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch
import json

from match import ELF
from match_fixtures import Writer, u32
from recon import build, calibration
from recon.config import Config, ReconError
from recon.lifetime import CommandInterrupted
from recon.util import atomic_json, file_hash
from support import PACKAGE_ROOT, RootCase


class CalibrationTests(RootCase):
    def setUp(self):
        super().setUp()
        self.configure('[originals]\nia32="."\n[programs.test]\nroot="ia32"\nfile="linked"')
        self.config = Config(self.root)
        self.path = self.root/'study.json'
        self.program = self.root/'linked'
        self.kit = 'gcc336-i386'
        self.driver = self.root/'cache/toolchains'/self.kit/'rootfs/usr/bin/g++-3.3'
        self.driver.parent.mkdir(parents=True)
        self.driver.write_bytes(b'invented driver')
        kit = self.root/'toolchains'/self.kit
        kit.mkdir(parents=True)
        (kit/'lock').write_bytes(b'invented lock')
        (kit/'expect.toml').write_text('compiler="g++-3.3"\nlanguage="c++"\n'
                                       'compiler_version="fixture v1"\ncomment="fixture"')
        for name in ('codec.cpp', 'logic.cpp', 'types.h', 'vendor.patch'):
            (self.root/name).write_text('test input '+name)
        self.make_images()
        self.doc = dict(version=1, program='test', program_sha256=file_hash(self.program), kit=self.kit,
                        language='c++', macros=['TEST=1'], includes=[], options=['-fno-pic'],
                        axes=dict(optimization=[['-O1'], ['-O2'], ['-O3']]),
                        units={self.codec: 'codec.cpp', self.logic: 'logic.cpp'},
                        pins={f: file_hash(self.root/f) for f in ('codec.cpp', 'logic.cpp', 'types.h', 'vendor.patch')},
                        library=dict(name='codec', version='1', identity='confirmed', coverage='whole',
                                     files=['codec.cpp'], functions=20, assumptions='fixture', patches=['vendor.patch'],
                                     evidence='fixture', explanations={}),
                        probes=[dict(symbol=s, unit=self.logic, kind=k, evidence='fixture')
                                for s, k in zip(self.symbols, sorted(calibration.PROBE_KINDS)*2)])
        self.doc['probes'][-1]['kind'] = 'call'
        self.compiles = []
        self.version = SimpleNamespace(returncode=0, stdout='fixture v1\n')
        runner = patch.object(calibration.toolchains, 'run', return_value=self.version)
        self.addCleanup(runner.stop)
        runner.start()
        self.identity = dict(kit=self.kit, image='example', rootfs='example')
        self.start_patch('kit_identity', return_value=self.identity)
        self.start_patch('compile_step', side_effect=self.compile_step)

    def start_patch(self, name, **kw):
        replace = patch.object(build, name, **kw)
        self.addCleanup(replace.stop)
        replace.start()

    def make_images(self, *, wrong=0, probes_wrong=False, pic=False, callee=2):
        program = Writer(2)
        # The first two symbols are aliases. The first eligible function
        # addresses a second local function through R_386_32.
        lib = u32(0x1004)+bytes(range(1, 20))
        # p11 calls p0. The linker displacement refers back to p0 at offset 0.
        dice = bytes(range(70, 81))+b'\xe8'+u32(-16)+bytes(14)
        pt = program.section('.text', lib+dice, address=0x1000, flags=6)
        program.section('.comment', b'fixture\0', flags=0)
        self.objects = {}
        changed = bytes([255]*wrong)+lib[4+wrong:]
        obj = Writer(1)
        ot = obj.section('.text', bytes(4)+changed, flags=6)
        file = program.symbol('codec.cpp', kind=4, section=0xfff1, binding=0)
        obj.symbol('codec.cpp', kind=4, section=0xfff1, binding=0)
        symbols = []
        for i, offset in enumerate([0, 0, *range(4, 23)]):
            size = 1 if offset else 4
            symbols.append(program.symbol('lib'+str(i), 0x1000+offset, size, section=pt, binding=0))
            obj.symbol('lib'+str(i), offset, size, section=ot, binding=0)
        obj.relocation(ot, [(0, 4, 3 if pic else 1)])
        obj.section('.comment', b'fixture\0', flags=0)
        self.objects['codec.cpp'] = obj.build()
        second = program.symbol('logic.cpp', kind=4, section=0xfff1, binding=0)
        obj = Writer(1)
        dice = dice[:12]+u32(-4)+dice[16:]
        ot = obj.section('.text', b'?'+dice[1:] if probes_wrong else dice, flags=6)
        obj.symbol('logic.cpp', kind=4, section=0xfff1, binding=0)
        probes = []
        for i in range(12):
            size = len(dice)-i if i == 11 else 1
            probes.append(program.symbol('p'+str(i), 0x1000+len(lib)+i, size, section=pt, binding=0))
            obj.symbol('p'+str(i), i, size, section=ot, binding=0)
        obj.relocation(ot, [(12, callee, 2)])
        obj.section('.comment', b'fixture\0', flags=0)
        self.objects['logic.cpp'] = obj.build()
        self.program.write_bytes(program.build())
        table = ELF.read(self.program).symtab[0].table
        self.codec, self.logic = f'{table}:{file}', f'{table}:{second}'
        self.symbols = [f'{table}:{n}' for n in probes]
        self.library = [f'{table}:{n}' for n in symbols]

    def compile_step(self, config, kit, command, work):
        self.assertEqual(kit, self.kit)
        self.assertEqual(command[0], 'g++-3.3')
        self.assertIn('-DTEST=1', command)
        self.assertEqual((config.root/'types.h').read_bytes(), (self.root/'types.h').read_bytes())
        self.assertFalse((config.root/'seed').exists())
        filename = command[-3]
        (work/'unit.d').write_text('unit.o: '+filename+' /checkout/types.h')
        if '-c' in command:
            self.compiles.append(filename)
            if '-O1' in command:
                return SimpleNamespace(returncode=1, stdout='fixture compile failure')
            (work/'unit.o').write_bytes(self.objects[Path(filename).name])
        return SimpleNamespace(returncode=0, stdout='')

    def run_search(self, limit=2):
        atomic_json(self.path, self.doc)
        return calibration.flagsearch(self.config, self.path, limit)

    def select(self, **kw):
        return calibration.select(self.config, self.path, '2', self.logic, **kw)

    def test_bound_resume_provenance_and_revalidation(self):
        report = self.run_search(1)
        self.assertEqual(report['completed'], 1, report)
        self.assertEqual(report['status'], 'blocked')
        base = self.root/report['evidence']
        failure = json.loads((base/'1.json').read_text())['result']
        self.assertIn('fixture compile failure', failure['builds'][self.logic]['diagnostics'])
        self.assertEqual(self.select(pilot=True)['status'], 'candidate')
        with self.assertRaisesRegex(ReconError, 'validated'):
            self.select()
        report = self.run_search(1)
        self.assertEqual(report['completed'], 2)
        self.assertEqual(report['status'], 'validated', report)
        self.assertEqual(self.compiles, ['/checkout/codec.cpp', '/checkout/logic.cpp']*2)
        profile = self.select()
        self.assertEqual(len(self.compiles), 4)  # Selected replay uses the build cache.
        self.assertEqual(profile['compiler_sha256'], file_hash(self.driver))
        self.assertEqual(profile['pins'], self.doc['pins'])
        self.assertEqual(profile['spec']['options'], ['-fno-pic', '-O2', '-DTEST=1'])
        measured = json.loads((base/'2.json').read_text())['result']
        self.assertIn('/checkout/types.h', measured['builds'][self.logic]['dependencies'])
        self.assertEqual(measured['scores']['probes']['exact'], 12)
        known = measured['scores']['library']
        self.assertEqual((known['symbols'], known['eligible'], known['exact'], known['exact_bytes']),
                         (21, 20, 20, 23))
        self.assertEqual(self.run_search()['completed'], 3)
        self.assertEqual(self.run_search()['completed'], 3)
        self.assertEqual(len(self.compiles), 6)
        self.assertFalse((self.root/'results').exists())

    def test_scoped_override_staleness_and_forged_verdict(self):
        self.doc['override'] = dict(unit=self.logic, source='src/logic.cpp', evidence='file-specific probes')
        report = self.run_search()
        self.assertEqual(self.select()['override']['source'], 'src/logic.cpp')
        with self.assertRaisesRegex(ReconError, 'override'):
            calibration.select(self.config, self.path, '2', self.codec)
        with patch.object(build, 'judge_hash', return_value='different'):
            with self.assertRaisesRegex(ReconError, 'validated'):
                self.select()
        self.identity['image'] = 'different'
        with self.assertRaisesRegex(ReconError, 'validated'):
            self.select()
        self.identity['image'] = 'example'
        (self.root/'types.h').write_text('change')
        with self.assertRaisesRegex(ReconError, 'changed input'):
            self.select()
        (self.root/'types.h').write_text('test input types.h')
        path = self.root/report['evidence']/'2.json'
        receipt = json.loads(path.read_text())
        receipt['result']['scores']['probes']['exact'] = 999
        atomic_json(path, receipt)
        with self.assertRaisesRegex(ReconError, 'corrupt experiment'):
            self.select()
        self.program.write_bytes(b'different input')
        with self.assertRaisesRegex(ReconError, 'original SHA'):
            self.select(pilot=True)

    def test_library_threshold_residuals_and_source_identity(self):
        self.make_images(wrong=1)
        self.assertEqual(self.run_search()['status'], 'measured')
        lib = self.doc['library']
        lib['explanations'][self.library[2]] = 'one fixture byte changed'
        measured = self.run_search()
        self.assertEqual(measured['status'], 'validated', measured)
        self.assertEqual(measured['experiments']['2']['scores']['library']['exact'], 19)
        lib['identity'] = 'uncertain'
        self.assertEqual(self.run_search()['status'], 'measured')
        lib.update(identity='confirmed', coverage='subset')
        self.assertEqual(self.run_search()['status'], 'measured')
        lib.update(coverage='whole', functions=21)
        self.assertEqual(self.run_search()['status'], 'measured')
        self.make_images(wrong=2)
        lib.update(functions=20)
        lib['explanations'][self.library[3]] = 'second fixture byte changed'
        self.assertEqual(self.run_search()['status'], 'measured')

    def test_unsupported_fields_do_not_qualify_as_explained_mismatches(self):
        self.make_images(pic=True)
        for key in self.library[:2]:
            self.doc['library']['explanations'][key] = 'not comparable'
        report = self.run_search()
        self.assertEqual(report['status'], 'measured')
        result = json.loads((self.root/report['evidence']/'2.json').read_text())['result']
        self.assertEqual(result['checks'][self.library[0]]['state'], 'unsupported')
        self.assertFalse(result['scores']['library']['passed'])

    def test_no_listing_subset_or_getters_only_validation(self):
        self.make_images(probes_wrong=True)
        report = self.run_search()
        self.assertEqual(report['status'], 'measured')
        self.assertEqual(report['experiments']['2']['scores']['probes']['exact'], 11)
        with self.assertRaisesRegex(ReconError, 'validated'):
            self.select()
        self.assertEqual(self.select(pilot=True)['status'], 'measured')
        self.make_images()
        original = deepcopy(self.doc)
        for row in self.doc['probes']:
            row['kind'] = 'accessor'
        self.assertEqual(self.run_search()['status'], 'measured')
        self.doc = original
        self.doc['probes'].pop()
        self.assertEqual(self.run_search()['status'], 'measured')
        self.doc['library']['files'] = ['unlinked.cpp']
        self.assertIn('component absent', self.run_search()['reason'])

    def test_compiler_stamp_driver_and_scope(self):
        self.version.stdout = 'another release'
        self.assertIn('version mismatch', self.run_search()['reason'])
        self.assertEqual(self.compiles, [])
        self.version.stdout = 'fixture v1'
        self.objects['codec.cpp'] = self.objects['codec.cpp'].replace(b'fixture', b'changed')
        report = self.run_search()
        self.assertEqual(report['status'], 'blocked')
        self.assertIn('compiler stamp', report['experiments']['2']['failures'][self.codec])
        with self.assertRaisesRegex(ReconError, 'blocked profile'):
            self.select(pilot=True)
        with self.assertRaisesRegex(ReconError, 'library units'):
            calibration.select(self.config, self.path, '2', self.codec, pilot=True)
        self.doc['program_sha256'] = file_hash(self.driver)
        self.assertIn('original SHA-256', self.run_search()['reason'])

    def test_swapped_callee_and_missing_alias_do_not_verify(self):
        self.make_images(callee=3)
        self.objects['codec.cpp'] = self.objects['codec.cpp'].replace(b'lib1\0', b'gone\0')
        self.doc['library']['explanations'][self.library[1]] = 'missing alias'
        report = self.run_search()
        self.assertEqual(report['status'], 'measured')
        scores = report['experiments']['2']['scores']
        self.assertFalse(scores['library']['passed'])
        self.assertEqual(scores['library']['exact'], 19)
        self.assertEqual(scores['probes']['exact'], 11)
        result = json.loads((self.root/report['evidence']/'2.json').read_text())['result']
        field, = result['checks'][self.symbols[-1]]['differing_relocations']
        self.assertEqual((field['original_target'], field['candidate_target']), ('p0', 'p1'))

    def test_shared_and_windows_targets_block_before_compilation(self):
        image = self.program.read_bytes()
        for data, message in ((image[:16]+b'\x03'+image[17:], 'non-PIC'), (b'MZ', 'PE/COFF')):
            self.program.write_bytes(data)
            self.doc['program_sha256'] = file_hash(self.program)
            report = self.run_search()
            self.assertEqual(report['status'], 'blocked')
            self.assertIn(message, report['reason'])
        self.assertFalse(self.compiles)

    def test_interrupted_search_replays_completed_combinations_and_cache(self):
        def interrupt(config, kit, command, work):
            if '-O2' in command and '-c' in command and command[-3].endswith('logic.cpp'):
                raise CommandInterrupted()
            return self.compile_step(config, kit, command, work)
        with patch.object(build, 'compile_step', side_effect=interrupt):
            with self.assertRaises(CommandInterrupted):
                self.run_search()
        self.assertEqual(self.run_search(limit=1)['status'], 'validated')
        self.assertEqual(self.compiles, ['/checkout/codec.cpp', '/checkout/logic.cpp']*2)
        self.driver.write_text('different installed driver')
        with self.assertRaisesRegex(ReconError, 'validated'):
            self.select()

    def test_mislabelled_probe_repeated_symbol_and_missing_library_unit(self):
        self.doc['probes'][-1]['kind'] = 'accessor'  # Only p11 has a checked call.
        report = self.run_search()
        self.assertFalse(report['experiments']['2']['scores']['probes']['diverse'])
        self.doc['probes'][-1]['kind'] = 'call'
        self.doc['probes'].append(self.doc['probes'][0])
        self.assertIn('repeated probe', self.run_search()['reason'])
        self.doc['probes'].pop()
        del self.doc['units'][self.codec]
        report = self.run_search()
        self.assertEqual(report['status'], 'measured')
        self.assertEqual(report['experiments']['2']['scores']['library']['missing_units'], [self.codec])
        self.doc['library']['assignments'] = {self.library[1]: dict(unit=self.logic, evidence='moved')}
        self.assertIn('contradicts ownership', self.run_search()['reason'])

    def test_library_settings_are_independent(self):
        self.doc['library']['settings'] = dict(options=['-O3'], macros=['TEST=1'], includes=[])
        report = self.run_search()
        self.assertEqual(report['status'], 'validated', report)
        self.assertEqual(self.compiles.count('/checkout/codec.cpp'), 1)
        self.assertEqual(self.compiles.count('/checkout/logic.cpp'), 2)
        self.assertEqual(self.select()['spec']['options'], ['-fno-pic', '-O2', '-DTEST=1'])

    def test_empty_candidate_explicit_limit_and_input_restrictions(self):
        self.doc.pop('library')
        self.doc.update(units={}, pins={}, probes=[])
        report = self.run_search()
        self.assertEqual(report['status'], 'blocked')
        self.assertEqual(self.select(pilot=True)['status'], 'candidate')
        self.assertFalse(self.compiles)
        with self.assertRaisesRegex(ReconError, 'positive limit'):
            self.run_search(0)
        for option in ('-fPIC', 'other.cpp', '-Iexternal', '-o', '-B/usr/bin'):
            self.doc['options'] = [option]
            with self.assertRaisesRegex(ReconError, 'unsupported'):
                self.run_search()
        example = PACKAGE_ROOT/'docs/calibration.example.json'
        self.assertEqual(calibration.flagsearch(self.config, example, 1)['total'], 2048)
        self.path.write_text('{"probes":[],"probes":[]}')
        with self.assertRaisesRegex(ReconError, 'duplicate manifest field'):
            calibration.flagsearch(self.config, self.path, 1)
