"""Registration and synthetic compiler integration for component lifetime validation."""
import json
from types import SimpleNamespace
from unittest.mock import patch

from dice_fixtures import DiceCase
from recon import auto_discover, auto_profiles, comparison, component_corpus as corpus
from recon import ownership_profile as study, profiles
from recon.config import Config, ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash
from support import PACKAGE_ROOT, RootCase


class Registration(RootCase):
    def test_enrollment_requires_reproduced_plan_and_baseline(self):
        config = Config(self.root)
        key, path = '33:535', 'src/Game/Example.cpp'
        self.assertNotIn(key, study.PRIOR_MEASUREMENTS)
        folder = self.root/'state/auto-pool/units'/key
        source = folder/'baseline'/path
        atomic_bytes(source, b'int f() { return 0; }')
        plan = dict(units={key: path}, files={path: file_hash(source)}, remainder=[dict(unit=key, symbol='33:2')])
        def checkpoint():
            base = dict(plan=digest(plan), results={'33:2': dict(source_sha256=file_hash(source),
                                                                  object_sha256='a'*64)})
            atomic_json(folder/'plan.json', plan)
            atomic_json(folder/'baseline.json', base)
            atomic_json(folder/'checks'/(digest(base)+'.json'), base)
            atomic_json(folder/'run.json', dict(checked=['baseline'], baseline=digest(base), snapshot=digest(base)))

        with patch.object(auto_discover, 'discover', return_value=({}, {key: (plan, {})}, None)) as discover:
            self.assertEqual(study.enrolled(config), {})
            discover.assert_not_called()
            checkpoint()
            self.assertEqual(study.enrolled(config), {key: path})
            with patch.object(auto_discover, 'RESERVED', {key}):
                self.assertEqual(study.enrolled(config), {})
            atomic_json(folder/'plan.json', dict(plan, files={}))
            self.assertEqual(study.enrolled(config), {})
            atomic_json(folder/'plan.json', plan)
            atomic_json(folder/'baseline.json', dict(plan='changed'))
            self.assertEqual(study.enrolled(config), {})
            plan['experiments'] = {key: 'override'}
            checkpoint()
            self.assertEqual(study.enrolled(config), {})
            del plan['experiments']
            checkpoint()
            (folder/'run.json').unlink()
            self.assertEqual(study.enrolled(config), {})
            checkpoint()
            source.write_bytes(b'changed')
            self.assertEqual(study.enrolled(config), {})

    def test_fixed_corpus_and_separate_units(self):
        record = json.loads((PACKAGE_ROOT/study.PATH).read_bytes())
        prior = json.loads((PACKAGE_ROOT/auto_profiles.PATH).read_bytes())
        self.assertEqual(record['prior_sha256'], digest(prior))
        self.assertEqual(record['study']['anchors'], prior['study']['anchors'])
        self.assertEqual(record['eligible'], corpus.CHECKS)
        self.assertEqual(record['eligibility'], corpus.RULE)
        self.assertEqual(len(record['required_controls']), 12)
        self.assertEqual(len(record['corrected_files']), 3)
        self.assertTrue(set(corpus.UNITS) <= auto_discover.RESERVED)
        self.assertTrue(set(corpus.UNITS).isdisjoint(study.PRIOR_MEASUREMENTS | profiles._REVEALED | set(auto_profiles.UNITS)))
        self.assertEqual(len({s for g in corpus.CHECKS.values() for ids in g.values() for s in ids}), 14)

    def test_only_output_overload_is_changed(self):
        signature = 'Console::ResultType LocalConsole::executeLine(const std::string& line, std::string& result)'
        call = '    return static_cast<ResultType>(m_parser.handleCommand(line, result, static_cast<AccessType>(2)));'
        body = (signature+'\n{\n'+call+'\n}\n').encode()
        other = body.replace(b', std::string& result', b'')
        result = study._forwarder(other+body)
        self.assertTrue(result.startswith(other))
        self.assertEqual(result.count(b'Parser& parser = m_parser;'), 1)
        self.assertIn(b'parser.handleCommand(line, result,', result)
        for source in (other, body+body, body.replace(b'2', b'1')):
            with self.assertRaises(ReconError):
                study._forwarder(source)

    def test_pinned_source_and_policy_drift(self):
        config = Config(self.root)
        record, inputs = dict(study='example'), {'cache/component.cpp': b'int i;'}
        atomic_json(self.root/study.PATH, record)
        with patch.object(study, 'declaration', return_value=(record, inputs, {})):
            self.assertEqual(study._registered(config, True), (record, {}))
            (self.root/'cache/component.cpp').write_bytes(b'unexpected')
            with self.assertRaisesRegex(ReconError, 'input'):
                study._registered(config, True)
            atomic_json(self.root/study.PATH, {})
            with self.assertRaisesRegex(ReconError, 'registration'):
                study._registered(config, False)

    def test_exact_path_routing(self):
        task = dict(profile=study.PATH, experiment='1')
        view = SimpleNamespace(config=Config(self.root), unit='33:1', task=task, pilot=False)
        with patch.object(study, 'select') as selected, patch.object(profiles, 'select') as original:
            comparison.Unit.select(view)
            selected.assert_called_once_with(view.config, '1', view.unit, pilot=False)
            task['profile'] = 'elsewhere/ownership.json'
            comparison.Unit.select(view)
            original.assert_called_once()
            self.assertEqual(selected.call_count, 1)


class Selection(DiceCase):
    def setUp(self):
        super().setUp()
        self.discovery['axes'] = dict(settings=[['-O2'], ['-O3'], ['-Os']])
        doc = dict(version=2, anchors=self.anchors, worker_includes=['src', 'include'])
        for name, manifest in [('discovery', self.discovery), ('holdout', self.holdout)]:
            path = self.root/(name+'.json')
            atomic_json(path, manifest)
            doc[name] = dict(path=path.name, sha256=file_hash(path))
        atomic_json(self.root/'targets/test/dice.json', doc)
        self.units = list(self.discovery['units'])[:2]
        self.controls = [p['symbol'] for p in self.discovery['probes']
                         if p['unit'] in self.units and p['symbol'] not in self.anchors][:12]

        def prepare(config, write=False):
            prepared = profiles.prepare(config, doc)
            prepared.controls = self.controls
            return prepared
        self.enterContext(patch.object(study, 'prepare', side_effect=prepare))
        self.enterContext(patch.object(auto_profiles, 'UNITS', self.units))

    def test_enrollment_never_opens_the_holdout_or_pilot(self):
        reserved = next(iter(self.holdout['units']))
        extra = '33:85'
        with patch.object(study, 'enrolled') as check:
            with self.assertRaisesRegex(ReconError, 'scope'):
                study.select(self.config, '1', reserved)
            with self.assertRaisesRegex(ReconError, 'scope'):
                study.select(self.config, '1', extra, pilot=True)
            check.assert_not_called()
            check.return_value = {extra: 'src/Other.cpp'}
            with self.assertRaisesRegex(ReconError, 'enrollment'):
                study.select(self.config, '1', extra)

    def test_only_winner_is_replayed_on_new_files(self):
        for bound in (0, -1, 5, True):
            with self.assertRaises(ReconError):
                study.run(self.config, bound)
        initial = study.run(self.config, 3)
        self.assertEqual((initial['phase'], initial['tied']), ('selected', ['1', '3']))
        self.assertEqual(len(self.compiles), 9)
        self.assertTrue((self.root/initial['evidence']/'selection.json').exists())
        with self.assertRaisesRegex(ReconError, 'validated'):
            study.select(self.config, '1', self.units[0])
        result = study.run(self.config, 1)
        self.assertEqual(result['status'], 'validated', result)
        self.assertEqual(len(self.compiles), 11)
        self.assertEqual(study.run(self.config, 4), result)
        self.assertEqual(study.select(self.config, '1', self.units[0])['status'], 'validated')
        with self.assertRaisesRegex(ReconError, 'scope'):
            study.select(self.config, '1', next(iter(self.holdout['units'])))
        with self.assertRaisesRegex(ReconError, 'selected'):
            study.select(self.config, '3', self.units[0])

    def test_controls_block_before_validation(self):
        with patch.object(study, '_controls', return_value={self.controls[0]: 'different'}):
            report = study.run(self.config, 4)
        self.assertEqual(report['status'], 'blocked')
        self.assertIn('corrected control', report['reason'])
        self.assertEqual(len(self.compiles), 9)
        self.assertFalse((self.root/report['evidence']/'validation.json').exists())

    def test_miss_does_not_switch_or_allow_production(self):
        self.objects['unit3.cpp'] = self.o3['unit3.cpp']
        report = study.run(self.config, 4)
        self.assertEqual((report['status'], report['holdout']['exact']), ('measured', 11))
        self.assertEqual(study.run(self.config, 4), report)
        self.assertEqual(len(self.compiles), 11)
        with self.assertRaisesRegex(ReconError, 'validated'):
            study.select(self.config, '1', self.units[0])
        self.assertEqual(study.select(self.config, '1', self.units[0], pilot=True)['status'], 'measured')
        path = self.root/report['evidence']/'validation.json'
        saved = json.loads(path.read_bytes())['result']
        saved['status'] = 'validated'
        atomic_json(path, dict(result=saved, fingerprint=digest([path.parent.name, 'validation', saved])))
        with self.assertRaisesRegex(ReconError, 'stale'):
            study.select(self.config, '1', self.units[0])
