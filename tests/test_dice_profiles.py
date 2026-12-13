"""Discovery order, withheld units, and revalidation independent of library status."""
import json
from unittest.mock import patch

from dice_fixtures import DiceCase
from match import ELF
from recon import build, headers, journal, profiles
from support import git
from recon.config import ReconError
from recon.lifetime import CommandInterrupted
from recon.util import atomic_json, digest, file_hash


class DiceProfileTests(DiceCase):
    def setUp(self):
        super().setUp()
        self.path = self.root/'dice.json'
        self.train = next(iter(self.discovery['units']))
        self.test = next(iter(self.holdout['units']))
        self.freeze()

    def freeze(self):
        doc = dict(version=2, anchors=self.anchors, worker_includes=['src', 'include'])
        for label in ('discovery', 'holdout'):
            path = self.root/(label+'.json')
            atomic_json(path, getattr(self, label))
            doc[label] = dict(path=path.name, sha256=file_hash(path))
        atomic_json(self.root/'targets/test/dice.json', doc)
        atomic_json(self.path, doc)

    def search(self, limit=3):
        return profiles.flagsearch(self.config, self.path, limit)

    def select(self, experiment='1', unit=None, *, pilot=False):
        return profiles.select(self.config, self.path, experiment, unit or self.train, pilot=pilot)

    def test_limit_includes_validation_and_replay_is_stable(self):
        report = self.search(1)
        self.assertEqual(report.get('phase'), 'discovery', report)
        self.assertEqual((report['completed'], report['total']), (1, 3))
        self.assertNotIn('winner', report)
        folder = self.root/report['evidence']
        picked = self.search(1)
        self.assertEqual(picked['phase'], 'selected')
        self.assertEqual(picked['winner'], '1')
        self.assertEqual(picked['experiments']['2']['scores']['probes']['exact'], 51)
        self.assertTrue((folder/'selection.json').is_file())
        self.assertFalse((folder/'validation.json').exists())
        self.assertEqual(len(self.compiles), 6)
        self.assertFalse(any(c[-3].endswith(('unit3.cpp','unit4.cpp')) for c in self.compiles))
        with self.assertRaisesRegex(ReconError, 'validated game profile'):
            self.select()
        result = self.search(1)
        self.assertEqual(result['status'], 'validated', result)
        self.assertEqual(result['holdout']['exact'], 12)
        self.assertTrue(result['anchors']['passed'])
        self.assertEqual(len(self.compiles), 8)
        self.assertTrue(all('-O2' in c for c in self.compiles[-2:]))
        self.assertEqual(self.search(1), result)
        self.assertEqual(self.select()['scope'], 'game')
        self.assertEqual(self.select(unit=self.test)['status'], 'validated')
        self.assertEqual(len(self.compiles), 8)
        with self.assertRaisesRegex(ReconError, 'outside measured game scope'):
            self.select(unit='3:999')
        with self.assertRaisesRegex(ReconError, 'selected discovery'):
            self.select('2')

    def test_holdout_failure_never_reselects_or_publishes(self):
        self.objects['unit3.cpp'] = self.o3['unit3.cpp']
        report = self.search()
        self.assertEqual(report['winner'], '1')
        self.assertEqual(report['holdout']['exact'], 11)
        self.assertFalse(report['holdout']['passed'])
        self.assertEqual(report['status'], 'measured')
        with self.assertRaisesRegex(ReconError, 'validated game'):
            self.select()
        self.assertEqual(self.select(pilot=True)['status'], 'measured')
        self.assertEqual(self.search(3), report)
        self.assertEqual(len(self.compiles), 8)

    def test_anchor_failure_preserves_all_scores(self):
        self.objects['unit0.cpp'] = self.o3['unit0.cpp']
        report = self.search()
        self.assertEqual(report['anchors']['exact'], 11)
        self.assertTrue(report['holdout']['passed'])
        self.assertEqual(report['status'], 'measured')
        self.assertEqual(report['experiments']['1']['scores']['probes']['exact'], 53)

    def test_match_selected_without_peeking_at_tied_holdout(self):
        for i in range(3):
            self.o3[f'unit{i}.cpp'] = self.objects[f'unit{i}.cpp']
        self.objects['unit4.cpp'] = self.o3['unit4.cpp']
        report = self.search()
        self.assertEqual(report['tied'], ['1', '2'])
        self.assertEqual(report['winner'], '1')
        self.assertFalse(report['holdout']['passed'])
        self.assertEqual(len(self.compiles), 8)

    def test_rehashed_forgery_does_not_authorize_publication(self):
        self.objects['unit3.cpp'] = self.o3['unit3.cpp']
        result = self.search()
        folder = self.root/result['evidence']
        path = folder/'validation.json'
        row = json.loads(path.read_bytes())
        row['result']['status'] = 'validated'
        row['fingerprint'] = digest([folder.name, 'validation', row['result']])
        atomic_json(path, row)
        with self.assertRaisesRegex(ReconError, 'stale game profile'):
            self.select()

    def test_selection_lock_and_stale_source(self):
        report = self.search()
        path = self.root/report['evidence']/'selection.json'
        row = json.loads(path.read_bytes())
        row['winner'] = '2'
        atomic_json(path, row)
        self.assertIn('changed frozen selection', self.search()['reason'])
        (self.root/'unit4.cpp').write_text('new candidate')
        self.assertIn('changed input', self.search()['reason'])

    def test_no_second_search_or_library_and_no_unit_leakage(self):
        self.holdout['axes'] = {'other': [['-O2']]}
        self.freeze()
        self.assertIn('without another search', self.search()['reason'])
        self.holdout['axes'] = {}
        self.holdout['macros'] = ['NDEBUG']
        self.freeze()
        self.assertIn('target and settings', self.search()['reason'])
        self.holdout['macros'] = []
        self.holdout['pins']['copy.h'] = self.discovery['pins']['unit0.cpp']
        self.freeze()
        self.assertIn('both sets', self.search()['reason'])
        self.assertFalse(self.compiles)

    def test_changed_manifest_cannot_reuse_selection(self):
        self.search(1)
        self.discovery['axes']['tuning'].reverse()
        atomic_json(self.root/'discovery.json', self.discovery)
        self.assertIn('changed study declaration', self.search()['reason'])
        self.assertEqual(len(self.compiles), 3)

    def test_insufficient_or_duplicate_probes_fail_before_build(self):
        self.discovery['probes'] = self.discovery['probes'][:49]
        self.freeze()
        self.assertIn('insufficient', self.search()['reason'])
        self.anchors[-1] = self.anchors[0]
        self.freeze()
        with self.assertRaisesRegex(ReconError, 'distinct anchors'):
            self.search()
        self.assertFalse(self.compiles)

    def test_interrupt_after_selection_and_resume(self):
        with patch.object(profiles, 'validate', side_effect=CommandInterrupted()):
            with self.assertRaises(CommandInterrupted):
                self.search()
        self.assertEqual(len(self.compiles), 6)
        result = self.search(1)
        self.assertEqual(result['status'], 'validated')
        self.assertEqual(len(self.compiles), 8)

    def test_original_profiles_still_use_combined_gates(self):
        path = self.root/'discovery.json'
        self.assertEqual(profiles.flagsearch(self.config, path, 1)['status'], 'measured')
        with self.assertRaisesRegex(ReconError, 'validated profile'):
            profiles.select(self.config, path, '1', self.train)

    def test_replaced_anchor_or_repeated_setting_is_rejected(self):
        plan = json.loads(self.path.read_bytes())
        plan['anchors'][0] = self.discovery['probes'][15]['symbol']
        atomic_json(self.path, plan)
        self.assertIn('registered target plan', self.search()['reason'])
        self.discovery['axes']['tuning'] = [['-O2'], ['-O2']]
        self.freeze()
        self.assertIn('distinct competing', self.search()['reason'])
        self.assertFalse(self.compiles)

    def test_header_uses_validated_game_scope_and_live_includes(self):
        self.assertEqual(self.search()['status'], 'validated')
        profile = self.select()
        self.assertEqual(profile['spec']['includes'], ['src', 'include'])
        (self.root/'src').mkdir()
        (self.root/'include').mkdir()
        header = self.root/'include/shared.h'
        header.write_text('struct Current {};\n')
        (self.root/'src/unit0.cpp').write_text('#include "shared.h"\n')
        desc = build.refresh(ELF.read(self.program))
        desc['units'][self.train]['source'] = 'src/unit0.cpp'
        atomic_json(self.root/'targets/test/build.json', desc)
        git(self.root, 'add', 'src', 'include', 'targets', 'toolchains')
        git(self.root, 'commit', '-qm', 'mapped game source')
        request = self.root/'state/header.json'
        (self.root/'state/proposal.h').write_text('struct Current { int field; };\n')
        task = dict(program='test', profile='targets/test/dice.json', experiment='1',
                    unit=self.train, symbol=self.anchors[0])
        atomic_json(request, dict(header='include/shared.h', before_sha256=file_hash(header),
                                  proposal='state/proposal.h', units=[task]))

        def compile_unit(config, kit, command, work):
            result = self.compile_step(config, kit, command, work)
            if command[-3] == '/checkout/src/unit0.cpp':
                self.assertIn('/checkout/include', command)
                (work/'unit.d').write_text('unit.o: /checkout/src/unit0.cpp /checkout/include/shared.h\n')
            return result

        with patch.object(build, 'compile_step', side_effect=compile_unit), journal.run_lock(self.root):
            result = headers.apply_header(self.config, request)
        self.assertEqual(result['status'], 'applied')
        self.assertIn('int field', header.read_text())
