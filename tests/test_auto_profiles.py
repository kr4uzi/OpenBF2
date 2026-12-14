"""Offline registration, disjointness and the locked compiler selection."""
from copy import deepcopy
import json
from types import SimpleNamespace
from unittest.mock import patch

from dice_fixtures import DiceCase
from recon import auto_profiles, comparison, profiles
from recon.config import Config, ReconError
from recon.util import atomic_json, digest, file_hash
from support import PACKAGE_ROOT, RootCase


class RegistrationTests(RootCase):
    def setUp(self):
        super().setUp()
        self.config = Config(self.root)

    def test_manifest_accounts_for_every_revealed_and_reserved_symbol(self):
        doc = json.loads((PACKAGE_ROOT/auto_profiles.PATH).read_bytes())
        self.assertEqual(doc['eligibility'], auto_profiles.RULE)
        self.assertEqual(doc['eligible'], auto_profiles.CHECKS)
        self.assertEqual(set(doc['revealed_in_discovery']), {'dice.json', 'stream-profile.json', 'auto-profile.json'})
        for name, holdout in doc['revealed_in_discovery'].items():
            old = profiles.plan((PACKAGE_ROOT/auto_profiles.PATH).with_name(name))
            self.assertEqual(holdout, old['holdout'])
            self.assertEqual(old['anchors'], doc['study']['anchors'])
        for unit, excluded in auto_profiles.OMITTED.items():
            self.assertEqual(doc['omitted'][unit], {'33:'+str(i): why for i, why in excluded.items()})

    def test_changed_registration_or_cached_input_is_never_replaced(self):
        data = {'cache/extended/input.cpp': b'fixture'}
        doc = dict(version=1)
        path = self.root/auto_profiles.PATH
        atomic_json(path, doc)
        with patch.object(auto_profiles, '_declaration', return_value=(doc, data)):
            self.assertEqual(auto_profiles._registered(self.config, True), doc)
            source = self.root/'cache/extended/input.cpp'
            source.write_text('changed')
            with self.assertRaisesRegex(ReconError, 'changed compiler input'):
                auto_profiles._registered(self.config, True)
            self.assertEqual(source.read_text(), 'changed')
            atomic_json(path, dict(version=2))
            with self.assertRaisesRegex(ReconError, 'registered'):
                auto_profiles._registered(self.config, False)

    def test_unlisted_method_overlap_and_revealed_owner_fail_closed(self):
        def probe(n, unit, kind):
            return dict(address=32*n, size=25, binding='global', unit=unit, kind=kind)

        train = {str(i): probe(i, str(i % 12), 'accessor') for i in range(100)}
        test, rows = {}, []
        for u, groups in auto_profiles.CHECKS.items():
            for kind, group in groups.items():
                for sid in group:
                    test[str(sid)] = probe(sid, u, kind)
            for sid in [*auto_profiles.OMITTED[u], *(i for group in groups.values() for i in group)]:
                rows.append(dict(symbol_table=33, symbol_index=sid, unit_index=int(u.split(':')[1]), binding='global'))
        study = SimpleNamespace(doc=dict(anchors=list(train)[:12]),
            discovery=SimpleNamespace(doc=dict(units={str(i): None for i in range(12)}), dice=train),
            holdout=SimpleNamespace(doc=dict(units=auto_profiles.UNITS), dice=test))
        auto_profiles._coverage(study, rows)
        with self.assertRaisesRegex(ReconError, 'wrapper methods'):
            auto_profiles._coverage(study, rows[:-1])
        changed = deepcopy(study)
        changed.holdout.dice[next(iter(test))]['address'] = 1
        with self.assertRaisesRegex(ReconError, 'overlapping'):
            auto_profiles._coverage(changed, rows)
        changed = deepcopy(study)
        changed.discovery.doc['units'][next(iter(auto_profiles.UNITS))] = changed.discovery.doc['units'].pop('0')
        with self.assertRaisesRegex(ReconError, 'independent'):
            auto_profiles._coverage(changed, rows)

    def test_dispatch_is_only_for_the_registered_path(self):
        task = dict(profile=auto_profiles.PATH, experiment='1')
        unit = SimpleNamespace(config=self.config, task=task, unit='33:1', pilot=False)
        with patch.object(auto_profiles, 'select') as extended, patch.object(profiles, 'select') as original:
            comparison.Unit.select(unit)
            extended.assert_called_once_with(self.config, '1', '33:1', pilot=False)
            original.assert_not_called()
            task['profile'] = 'other/extended.json'
            comparison.Unit.select(unit)
            original.assert_called_once()
            self.assertEqual(extended.call_count, 1)

    def test_limit_and_cxx98_translations(self):
        for bad in (0, True, 5, -1):
            with self.assertRaisesRegex(ReconError, 'limit'):
                auto_profiles.run(self.config, bad)
        text = 'virtual ~Console() = default;\nvoid f() override;\nfor (auto it = lines.begin();;) {}'
        self.assertEqual(auto_profiles._adapt(text), 'virtual ~Console() {}\nvoid f();\n'
                         'for (std::list<std::string>::const_iterator it = lines.begin();;) {}')


class LockedSearchTests(DiceCase):
    """Use the real ranking, replay, and eligibility gates on generated ELF files."""

    def setUp(self):
        super().setUp()
        self.discovery['axes'] = dict(settings=[['-O2'], ['-O3'], ['-Os']])
        doc = dict(version=2, anchors=self.anchors, worker_includes=['src', 'include'])
        for name, manifest in [('discovery', self.discovery), ('holdout', self.holdout)]:
            path = self.root/(name+'.json')
            atomic_json(path, manifest)
            doc[name] = dict(path=path.name, sha256=file_hash(path))
        atomic_json(self.root/'targets/test/dice.json', doc)
        self.enterContext(patch.object(auto_profiles, '_prepare',
                                       side_effect=lambda config, publish: profiles.prepare(config, doc)))
        self.unit = next(iter(self.discovery['units']))

    def test_budget_limits_unseen_builds_and_locks_before_validation(self):
        first = auto_profiles.run(self.config, 1)
        self.assertEqual((first['phase'], first['completed']), ('discovery', 1))
        chosen = auto_profiles.run(self.config, 2)
        self.assertEqual(chosen['phase'], 'selected')
        self.assertEqual(chosen['winner'], '1')
        self.assertEqual(chosen['tied'], ['1', '3'])
        self.assertEqual(len(self.compiles), 9)
        with self.assertRaisesRegex(ReconError, 'validated'):
            auto_profiles.select(self.config, '1', self.unit)
        measured = auto_profiles.run(self.config, 1)
        self.assertEqual((measured['phase'], measured['status']), ('evaluated', 'validated'), measured)
        self.assertEqual(auto_profiles.select(self.config, '1', self.unit)['spec']['includes'], ['src', 'include'])
        self.assertEqual(auto_profiles.run(self.config, 4), measured)
        self.assertEqual(len(self.compiles), 11)
        with self.assertRaisesRegex(ReconError, 'scope'):
            auto_profiles.select(self.config, '1', next(iter(self.holdout['units'])))
        with self.assertRaisesRegex(ReconError, 'selected'):
            auto_profiles.select(self.config, '3', self.unit)

    def test_failure_is_terminal_and_replay_rejects_forged_success(self):
        self.objects['unit3.cpp'] = self.o3['unit3.cpp']
        report = auto_profiles.run(self.config, 4)
        self.assertEqual((report['status'], report['holdout']['exact']), ('measured', 11))
        self.assertEqual(auto_profiles.run(self.config, 4), report)
        self.assertEqual(len(self.compiles), 11)
        with self.assertRaisesRegex(ReconError, 'validated'):
            auto_profiles.select(self.config, '1', self.unit)
        self.assertEqual(auto_profiles.select(self.config, '1', self.unit, pilot=True)['status'], 'measured')
        path = self.root/report['evidence']/'validation.json'
        saved = json.loads(path.read_bytes())['result']
        saved['status'] = 'validated'
        atomic_json(path, dict(result=saved, fingerprint=digest([path.parent.name, 'validation', saved])))
        with self.assertRaisesRegex(ReconError, 'stale'):
            auto_profiles.select(self.config, '1', self.unit)
