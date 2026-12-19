"""Console admission uses the ordinary unit judge and never credits a weak-only file."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match.unit import run_unit
from match_fixtures import Writer
from recon import auto_console_admit as admit, auto_owners, auto_plan, auto_slots, build
from recon.util import atomic_json, digest


_INIT = '_ZN4dice3hfe6Module4initEv'
_HOOK = '_ZN4dice3hfe31_GLOBAL__N__ZN4dice3hfe6configE14ConsoleClass30D0Ev'
_KEY = '3:1'
_PATH = 'src/Module.cpp'
_COVERAGE = dict(constructors=1, active=1, dispatch=1, unresolved_layouts=0)


def example(kind, *, ordinary=True, code=0, binding=2):
    out = Writer(kind)
    offset = 0x100 if kind == 2 else 0
    out.section('.text', bytes([0, 0, code, 0, 0]), flags=6, address=offset)
    out.symbol('Module.cpp', binding=0, kind=4, section=0xfff1)
    if kind == 2:
        # Undelivered local functions keep this owner incomplete. They bound
        # the weak method's emission site independently of candidate bytes.
        out.symbol('local', 0x100, 1, binding=0)
        out.symbol('other', 0x104, 1, binding=0)
        out.symbol('Other.cpp', binding=0, kind=4, section=0xfff1)
    if ordinary:
        out.symbol(_INIT, offset+1, 1)
    out.symbol(_HOOK, offset+2, 1, binding=binding)
    return ELF(out.build())


class ConsoleAdmission(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(TemporaryDirectory())).resolve()
        self.cfg = SimpleNamespace(root=root, original=lambda name: root/'image')
        self.image = example(2)
        (root/'image').write_bytes(self.image.data)
        self.select = dict(number=30, hooks={'D0': '3:6'}, sizes={'D0': 1})
        self.owner = dict(unit=_KEY, file='Module.cpp', namespace='dice::hfe',
                          anchor='_ZN4dice3hfe6configE', anonymous='_GLOBAL__N__ZN4dice3hfe6configE',
                          classes={30: self.select})
        self.profile = dict(program=auto_plan.PROGRAM, judge_sha256=build.judge_hash(), kit='kit',
                            language='c++', identity={'compiler': 'fixture'}, spec={'options': []},
                            program_sha256=sha256(self.image.data).hexdigest())
        self.source = (b'namespace dice { namespace hfe {\n'
                       b'void Module::init() {}\nnamespace { class ConsoleClass30 {}; }\n} }\n')
        self.compile_fixture()

    def compile_fixture(self, **options):
        candidate = example(1, **options)
        self.judge, self.report, _ = run_unit(self.image, candidate, 1)
        path = self.cfg.root/'unit.o'
        path.write_bytes(candidate.data)
        source = '/checkout/'+_PATH
        dependency = dict(path=source, sha256=sha256(self.source).hexdigest())
        self.rows = {_KEY: dict(unit=_KEY, status='built', kind='source', object=str(path),
                               sha256=self.report['object_sha256'], dependencies={source: dependency},
                               identity=dict(self.profile['identity'], options=self.profile['spec']))}

    def preflight(self, coverage=_COVERAGE):
        return admit.preflight(self.cfg, self.image, self.owner, self.profile, self.source,
                               [self.select], self.rows, self.judge, self.report, coverage=coverage)

    def checkpoint(self):
        folder = auto_plan.folder(admit.auto_discover.owner_view(self.cfg, _KEY))
        tree = folder/'current'
        (tree/'src').mkdir(parents=True)
        item = dict(unit=_KEY, symbol='3:5', prototype='dice::hfe::Module::init()', address=257, size=1)
        marked, slots, _ = auto_slots.map_slots(self.source.decode(), {'3:5': item['prototype']})
        (tree/_PATH).write_text(marked)
        desc = dict(units={_KEY: dict(bodies=slots)})
        atomic_json(tree/'targets'/auto_plan.PROGRAM/'build.json', desc)
        plan = dict(profile=self.profile, units={_KEY: _PATH}, description=desc, pilot=[], remainder=[item])
        _, _, rows, _ = auto_owners.compare(self.image, self.rows, _KEY, {'3:5': item})
        rows['3:5']['object_sha256'] = self.report['object_sha256']
        state = dict(plan=digest(plan), results=rows)
        atomic_json(folder/'plan.json', plan)
        atomic_json(folder/'baseline.json', state)
        atomic_json(folder/'checks'/(digest(state)+'.json'), state)
        atomic_json(folder/'run.json', dict(baseline=digest(state), snapshot=digest(state),
                    files={_PATH: sha256(marked.encode()).hexdigest()}))
        return tree/_PATH

    def test_exact_weak_alone_never_creates_a_body_slot(self):
        self.compile_fixture(ordinary=False)
        result = self.preflight()
        self.assertEqual((result['weak_functions'], result['weak_bytes'], result['ordinary_functions']), (1, 1, 0))
        self.assertEqual(result['status'], 'blocked')
        self.assertEqual([b['code'] for b in result['blockers']],
                         ['ordinary_owner_slot_required', 'registration_required'])
        self.assertFalse((self.cfg.root/'state').exists())

    def test_partial_needs_ordinary_queue_and_complete_generation(self):
        result = self.preflight()
        self.assertEqual(result['ordinary_symbols'], ['3:5'])
        self.assertEqual(result['blockers'], [dict(code='registration_required')])
        self.checkpoint()
        for coverage in (None, dict(_COVERAGE, active=True), dict(_COVERAGE, dispatch=0),
                         dict(_COVERAGE, constructors=0), dict(_COVERAGE, unresolved_layouts=1)):
            self.assertEqual(self.preflight(coverage)['blockers'], [dict(
                code='incomplete_generation', selected=1, total=1)])
        self.owner['classes'][31] = dict(self.select, number=31)
        self.assertEqual(self.preflight()['blockers'][0]['total'], 2)

    def test_exact_queue_only_qualifies_for_normal_independent_replay(self):
        path = self.checkpoint()
        with patch.object(auto_owners, 'compile_tree') as compile_tree:
            result = self.preflight()
            compile_tree.assert_not_called()
        self.assertEqual((result['status'], result['scope'], result['requires']),
                         ('eligible', 'private', 'standard_owner_replay'))
        self.assertEqual(result['blockers'], [])
        self.assertFalse((self.cfg.root/'src').exists())
        path.write_text(path.read_text().replace('init', 'close'))
        self.assertEqual(self.preflight()['blockers'], [dict(code='owner_checkpoint_mismatch')])

    def test_wrong_binding_or_emission_owner_cannot_supply_a_weak_match(self):
        self.compile_fixture(binding=1)
        self.assertEqual(self.preflight()['weak_functions'], 0)
        self.compile_fixture()
        site = next(r for r in self.judge.layout if r['symbol_index'] == 6)
        site['emitted_index'] = 4
        self.assertEqual(self.preflight()['weak_functions'], 0)

    def test_source_and_object_provenance(self):
        self.source += b'// new input\n'
        self.assertEqual(self.preflight()['blockers'], [dict(code='inconsistent_comparison')])
        self.compile_fixture()
        self.rows[_KEY]['sha256'] = '0'*64
        self.assertEqual(self.preflight()['blockers'], [dict(code='inconsistent_comparison')])

    def test_missing_weak_providers_are_distinct_from_unverified_hooks(self):
        self.compile_fixture(code=1)
        with patch.object(admit.auto_partial, 'providers', return_value=set()):
            result = self.preflight()
        self.assertEqual(result['weak_functions'], 0)
        self.assertIn(dict(code='missing_weak_providers', count=1, symbols=['3:6']), result['blockers'])
        with patch.object(admit.auto_partial, 'providers', return_value={'3:6'}):
            result = self.preflight()
        self.assertEqual(result['weak_functions'], 0)
        self.assertIn(dict(code='no_bound_weak_methods'), result['blockers'])
        self.assertNotIn('missing_weak_providers', [b['code'] for b in result['blockers']])
