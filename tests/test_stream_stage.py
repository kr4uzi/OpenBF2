"""The staging check rebuilds an exact, isolated source set without granting credit."""
from copy import deepcopy
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

from recon import build, calibration, profiles, stream_stage as stage, stream_units
from recon.config import Config, ReconError
from recon.util import digest, file_hash
from support import RootCase


class StreamStageTests(RootCase):
    def setUp(self):
        super().setUp()
        self.config = Config(self.root)
        self.profile = dict(program_sha256='image', identity={'kit': 'compiler'},
                            spec={'includes': ['src', 'include']}, status='measured')
        self.hashes = {'src/'+name: 'hash-'+name for name in stage.stream_tree.PINS}
        self.rows, self.expected = [], {}
        for k, name in {**stage.FILES, stage.RUNTIME: 'crtbegin.o'}.items():
            path = self.root/Path(name).name
            path.write_text(k)
            item = dict(unit=k, status='built', kind='source', option_set='streams', object=str(path), sha256=file_hash(path),
                        identity=dict(self.profile['identity'], options=self.profile['spec']))
            if k == stage.RUNTIME:
                item.update(status='library', kind='library')
                self.enterContext(patch.object(stream_units, 'CRT_SHA', item['sha256']))
            else:
                self.expected[k] = item['sha256']
                item['dependencies'] = {'/kit/file.h': 'kit'}
                sources = ['src/'+name, 'src/Core/IBase.h', 'src/IO/Stream/IStream.h']
                if name.endswith('MemStream.cpp'):
                    sources.extend(['src/Core/Debug.h', 'src/Core/Ids.h', 'src/IO/Stream/MemStream.h'])
                for n in sources:
                    item['dependencies']['/checkout/'+n] = dict(path='/checkout/'+n, sha256=self.hashes[n])
            self.rows.append(item)
        self.manifest = dict(program_sha256='image', units=self.rows)

    def verify(self, manifest):
        return stage.verify(manifest, self.profile, self.expected, self.hashes)

    def test_fresh_complete_build_and_no_changed_objects(self):
        self.assertEqual(set(self.verify(self.manifest)), stage.FILES.keys() | {stage.RUNTIME})
        for i, row in enumerate(self.rows):
            for changes in (dict(sha256='stale'), dict(identity={}), dict(status='cached'),
                            dict(kind='unknown'), dict(option_set='other'),
                            dict(object=self.rows[(i+1) % 3]['object'])):
                trial = deepcopy(self.manifest)
                trial['units'][i].update(changes)
                with self.subTest(unit=row['unit'], change=changes), self.assertRaises(ReconError):
                    self.verify(trial)
        for missing in (self.rows[:2], self.rows[1:], self.rows + [self.rows[0]]):
            with self.assertRaisesRegex(ReconError, 'population'):
                self.verify(dict(self.manifest, units=missing))
        with self.assertRaisesRegex(ReconError, 'executable'):
            self.verify(dict(self.manifest, program_sha256='other'))

    def test_each_unit_must_actually_include_shared_headers(self):
        for i in (0, 1):
            for key in ('/checkout/src/Core/IBase.h', '/checkout/src/IO/Stream/IStream.h'):
                trial = deepcopy(self.manifest)
                del trial['units'][i]['dependencies'][key]
                with self.assertRaisesRegex(ReconError, 'dependency'):
                    self.verify(trial)
        self.rows[1]['dependencies']['/checkout/src/Foreign.h'] = 'kit'
        with self.assertRaisesRegex(ReconError, 'dependency'):
            self.verify(self.manifest)

    def test_missing_shadowed_and_drifted_inputs(self):
        deps = self.rows[0]['dependencies']
        key = next(k for k in deps if k.endswith('.cpp'))
        for data in (dict(path='/checkout/other.cpp', sha256='source'),
                     dict(path=key, sha256='changed'), 'kit'):
            deps[key] = data
            with self.assertRaisesRegex(ReconError, 'dependency|unused'):
                self.verify(self.manifest)
        with self.assertRaisesRegex(ReconError, 'unexpected stream input'):
            stage.sources(self.config, dict(pins={}))

    def test_requires_same_profile_and_discovery_objects_for_both_units(self):
        validation = dict(holdout=dict(passed=False))
        evidence = dict(builds={k: dict(sha256=v) for k, v in self.expected.items()})
        decision = dict(winner='1', evidence={'1': digest(evidence)})
        study = SimpleNamespace(key='study', discovery=SimpleNamespace(program='image'))
        self.enterContext(patch.object(profiles, 'prepare', return_value=study))
        self.enterContext(patch.object(profiles, 'ranking', return_value=({}, decision)))
        self.enterContext(patch.object(profiles, 'locked', return_value=validation))
        self.enterContext(patch.object(calibration, 'evidence', return_value=evidence))

        def select(config, plan, number, key, *, pilot):
            return dict(self.profile, unit_name=Path(stage.FILES[key]).name,
                        fingerprint=digest([study.key, validation]))

        with patch.object(profiles, 'select', side_effect=select) as choices:
            with self.assertRaisesRegex(ReconError, 'inconsistent'):
                stage.run(self.config, pilot=False)
            choices.reset_mock()
            self.assertEqual(stage.selected(self.config, True)[2], self.expected)
            self.assertEqual([call.args[3] for call in choices.call_args_list], list(stage.FILES))
            decision['evidence']['1'] = 'stale'
            with self.assertRaisesRegex(ReconError, 'discovery evidence'):
                stage.selected(self.config, True)
        self.assertFalse((self.root/'src').exists())
        self.assertFalse((self.root/'results').exists())

    def test_default_rejects_without_staging(self):
        with patch.object(stage, 'selected', side_effect=ReconError('validated profile required')) as selector, \
                patch.object(build, 'build') as compiler, self.assertRaisesRegex(ReconError, 'validated'):
            stage.run(self.config, pilot=False)
        selector.assert_called_once_with(self.config, False)
        compiler.assert_not_called()
        self.assertFalse((self.root/'state').exists())
