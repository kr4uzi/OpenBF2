"""The automatic loop keeps revealed measurements separate from fresh probes."""
from copy import deepcopy
from types import SimpleNamespace
from unittest.mock import patch

import prepare_auto_profile as prepare
from recon import profiles
from recon.config import Config, ReconError
from recon.util import atomic_json, digest, file_hash
from support import RootCase


class AutoProfileTests(RootCase):
    def setUp(self):
        super().setUp()
        self.config = Config(self.root)
        self.path = self.root/'targets/bf2-linux-ia32/auto-profile.json'

        def rows(start, count, owners):
            return [dict(unit=owners[i % len(owners)], symbol=f'33:{start+i}',
                         kind='accessor', evidence='fixture') for i in range(count)]

        def manifest(probes, search=False):
            units = {p['unit']: 'snapshot/u'+p['unit'].split(':')[1]+'.cpp' for p in probes}
            return dict(version=1, program='bf2-linux-ia32', program_sha256='a'*64,
                        kit='gcc336-i386', language='c++', options=['-fno-pic'],
                        includes=['snapshot'], macros=[], units=units, probes=probes,
                        pins={p: digest(p) for p in units.values()},
                        axes=dict(settings=[['-O2'], ['-O3']]) if search else {})

        train = rows(100, 55, ['33:1', '33:2', '33:3', '33:4', '33:5'])
        original = rows(200, 12, ['33:6', '33:4677'])
        exposed = rows(300, 12, ['33:2990', '33:2996'])
        plan = dict(version=2, anchors=[p['symbol'] for p in train[:12]], worker_includes=['src'],
                    discovery=self.save('train', manifest(train, True)),
                    holdout=self.save('original', manifest(original)))
        atomic_json(self.path.with_name('dice.json'), plan)
        stream = train + original + rows(28427, 1, ['33:4509'])
        parent = dict(plan, discovery=self.save('stream', manifest(stream, True)),
                      holdout=self.save('exposed', manifest(exposed)))
        atomic_json(self.path.with_name('stream-profile.json'), parent)
        _, self.first, _ = profiles.auto_discovery(self.config)
        self.last = manifest(rows(400, 20, ['33:91', '33:119']))
        self.doc = dict(parent, discovery=self.save('all', self.first), holdout=self.save('fresh', self.last))
        atomic_json(self.path, self.doc)
        self.enterContext(patch.object(profiles, '_METADATA_HOLDOUT', self.doc['holdout']['sha256']))

    def save(self, name, value):
        path = self.root/(name+'.json')
        atomic_json(path, value)
        return dict(path=path.name, sha256=file_hash(path))

    def test_all_eighty_are_in_discovery_and_only_discovery_is_in_scope(self):
        scope = profiles._registration(self.config, self.doc, self.first, self.last, self.path)
        self.assertEqual(scope, self.first['units'].keys())
        self.assertEqual(len(scope), 10)
        self.assertEqual(len(self.first['probes']), 80)
        self.assertIn('33:2990', scope)
        self.assertIn('33:2996', scope)
        study = SimpleNamespace(scope=scope, discovery=SimpleNamespace(doc=self.first))
        with patch.object(profiles, 'prepare', return_value=study):
            for unit in self.last['units']:
                with self.assertRaisesRegex(ReconError, 'outside discovery scope'):
                    profiles.select(self.config, self.path, '1', unit)

    def test_changing_registered_component_cannot_recycle_prior_measurements(self):
        changed = deepcopy(self.first)
        changed['probes'].pop()
        shuffled = deepcopy(self.first)
        shuffled['axes']['settings'].reverse()
        modified = deepcopy(self.last)
        modified['probes'][0]['symbol'] = '33:1'
        for key, component, reason in [('discovery', changed, 'changed the prior'),
                                       ('discovery', shuffled, 'changed the prior'),
                                       ('holdout', modified, 'metadata property sets')]:
            doc = dict(self.doc)
            doc[key] = self.save('substitution', component)
            atomic_json(self.path, doc)
            with patch.object(profiles.calibration, 'prepare') as build:
                report = profiles.flagsearch(self.config, self.path, 5)
                build.assert_not_called()
            self.assertIn(reason, report['reason'])

    def test_copied_profile_and_stale_prior_manifest_are_rejected(self):
        copy = self.root/'copy.json'
        atomic_json(copy, self.doc)
        with self.assertRaisesRegex(ReconError, 'registered target plan'):
            profiles.prepare(self.config, self.doc, path=copy)
        (self.root/'exposed.json').write_text('{}')
        with self.assertRaisesRegex(ReconError, 'changed study declaration'):
            profiles.auto_discovery(self.config)

    def test_property_selection_excludes_bulk_input_and_keeps_vector_and_string_methods(self):
        rows = []
        for index, cls, properties in [
                (119, 'MapInfo', [('GameMode', 'RKSs'), ('LevelPath', 'RKSs'), ('MapName', 'RKSs'),
                                  ('MaxNumberOfPlayers', 'i'), ('ChallengeOrdinal', 'i'), ('CommanderEnabled', 'b')]),
                (91, 'DemoAvailableInfo', [('Url', 'RKSs'), ('MapName', 'RKSs')])]:
            methods = ['C1Ev', '16setFromDataBlockEPKvj', '12getNetBufferEv', '16getNetBufferSizeEv']
            for field, arg in properties:
                methods.extend([f'{len(field)+3}get{field}Ev', f'{len(field)+3}set{field}E{arg}'])
            for suffix in methods:
                rows.append(dict(symbol_table=33, unit_index=index, symbol_index=len(rows),
                                 binding='global', name=f'_ZN4dice3hfe{len(cls)}{cls}'+suffix))
        probes = prepare.properties(rows)
        kinds = [p['kind'] for p in probes]
        self.assertEqual((kinds.count('accessor'), kinds.count('call'), kinds.count('container')), (11, 5, 4))
        self.assertEqual([p['symbol'] for p in probes[:2]], ['33:2', '33:3'])
        with self.assertRaisesRegex(ValueError, 'property population'):
            prepare.properties(rows[:-1])
