"""Synthetic global storage placements, checked references and scheduling hints."""
from hashlib import sha256
import unittest
from unittest.mock import Mock, patch

from match import ELF
from match_fixtures import Writer, u32
import test_auto_data
from recon import auto, auto_coverage, auto_globals, build
from recon.util import atomic_bytes, atomic_json, digest, file_hash


def startup(*, extra=False, displacement=4, wrong_scope=False, alias=False):
    p = Writer(2)
    code = bytes.fromhex('55b8ffff000089e583ec0889442404c7042401000000e8')+u32(displacement)
    text = p.section('.text', code+bytes.fromhex('89ec5dc3c3'), flags=6, address=0x1000)
    bss = p.section('.bss', flags=3, kind=8, address=0x2000, size=8, align=4)
    p.section('.ctors', u32(-1)+u32(0x1000)*(1+extra)+u32(0), flags=3, address=0x3000, align=4)
    p.symbol('Owner.cpp', binding=0, kind=4, section=0xfff1)
    p.symbol('_GLOBAL__I_external', 0x1000, 31, binding=0, section=text)
    if wrong_scope:
        p.symbol('Other.cpp', binding=0, kind=4, section=0xfff1)
    p.symbol('_Z41__static_initialization_and_destruction_0ii', 0x101f, 1, binding=0, section=text)
    if alias:
        p.symbol('alias', 0x1000, 31, binding=0, section=text)
    p.symbol('external', 0x2000, 4, kind=1, section=bss)
    p.symbol('peer', 0x2004, 4, kind=1, section=bss)
    return ELF(p.build())


def provider(name, *, size=4):
    obj = Writer(1)
    bss = obj.section('.bss', flags=3, kind=8, size=4, align=4)
    obj.symbol(name, 0, size, kind=1, section=bss)
    return ELF(obj.build())


class Associations(unittest.TestCase):
    def test_startup_requires_named_registered_wrapper_and_local_call(self):
        init = auto_globals._initializer
        image = startup()
        self.assertEqual(init(image, image.symtab[-2], ['5:1']),
                         dict(unit='5:1', wrapper='5:2', initializer='5:3', ctor_offset=4))
        self.assertIsNone(init(image, image.symtab[-2], ['5:9']))
        self.assertIsNone(init(image, image.symtab[-1], ['5:1']))
        for options in (dict(extra=True), dict(displacement=5), dict(wrong_scope=True), dict(alias=True)):
            with self.subTest(options):
                image = startup(**options)
                self.assertIsNone(init(image, image.symtab[-2], ['5:1']))

    def test_shared_gap_preserves_alternatives_and_minimum_runs(self):
        image = startup()
        variable = dict(possible_units={'5:1': 'Owner.cpp', '5:6': 'Mid.cpp', '5:8': 'Last.cpp'},
                        before=[5, 1], after=[5, 8], gap_symbols=['5:4', '5:5'])
        auto_globals._associate(image, {'5:5': variable}, {}, set())
        self.assertEqual(variable['members']['5:4']['initializer']['unit'], '5:1')
        self.assertIsNone(variable['initializer'])
        self.assertEqual(variable['candidates'], [
            dict(unit='5:1', required_symbols=['5:4', '5:5']),
            dict(unit='5:6', required_symbols=['5:5']),
            dict(unit='5:8', required_symbols=['5:5'])])
        symbols = {build.record_key(s): s for s in image.symtab}
        project = auto_globals._placements
        objects = {'5:1': provider('external')}
        placed = project(variable, '5:5', symbols, objects, {'5:1'})
        self.assertEqual(placed['claims'], {'5:4': '5:1'})
        self.assertEqual([r['unit'] for r in placed['candidates']], ['5:6', '5:8'])
        self.assertEqual(project(variable, '5:4', symbols, objects, {'5:1'})['candidates'], [])
        for obj, accepted in ((objects, set()), ({'5:1': provider('external', size=1)}, {'5:1'}),
                              ({'5:1': provider('peer')}, {'5:1'}),
                              ({'5:1': provider('external'), '5:6': provider('external')}, {'5:1', '5:6'})):
            with self.subTest(accepted=accepted):
                result = project(variable, '5:5', symbols, obj, accepted)
                self.assertTrue(result['conflicts'])
                self.assertFalse(result['candidates'])

    def test_direct_stores_require_checked_boundaries(self):
        p = Writer(2)
        code = b'\xa1'+u32(0x2000)+b'\x89\x1d'+u32(0x2000)+b'\xa3'+u32(0x2000)+b'\xc3'
        text = p.section('.text', code, address=0x1000, flags=6)
        p.symbol('set', 0x1000, len(code), section=text)
        image = ELF(p.build())
        db = Mock()
        db.execute.return_value.fetchall.return_value = [('key',)]
        instructions = [dict(offset=a, bytes=code[a:b].hex()) for a, b in ((0, 5), (5, 11), (11, 16), (16, 17))]
        row = dict(name='set', symbol_table=3, symbol_index=1, address=0x1000, size=len(code),
                   listing=dict(instructions=instructions))
        with patch('recon.disasm.read_function', return_value=row):
            found = auto_globals._stores(image, db, {'target': 0x2000})
            self.assertEqual([w['offset'] for w in found['target']], [5, 11])
            instructions[-1]['bytes'] = '90'
            self.assertFalse(auto_globals._stores(image, db, {'target': 0x2000}))
            instructions[-1]['bytes'] = 'c3'
            instructions[1]['offset'] = 4
            self.assertFalse(auto_globals._stores(image, db, {'target': 0x2000}))


class Replay(unittest.TestCase):
    setUp = test_auto_data.without_name_rule
    queue = test_auto_data.Storage.queue

    def test_current_consumer_and_corrupted_cached_object(self):
        config, cache = self.queue()
        before = {p: file_hash(p) for p in config.root.rglob('*') if p.is_file()}
        report = auto_globals.diagnose(config, stores=False)
        self.assertEqual(report['blockers'], [])
        self.assertEqual(report['callers']['4:2']['evidence'], 'current')
        expected = {'4:3': ['src/Consumer.cpp'], '4:5': ['src/Consumer.cpp']}
        self.assertEqual(auto_globals.prerequisites(report), expected)
        self.assertEqual(auto_coverage.providers(config), expected)
        self.assertEqual(auto_coverage.literal_providers(config), {})
        self.assertEqual(before, {p: file_hash(p) for p in config.root.rglob('*') if p.is_file()})
        with patch('recon.auto_globals._production', side_effect=ValueError('bad manifest')):
            self.assertEqual(auto_coverage.providers(config), {})
        atomic_bytes(cache/'unit.o', b'changed')
        self.assertEqual(auto_coverage.providers(config), {})
        self.assertIn('changed cached object', auto_globals.diagnose(config)['blockers'][0])

    def test_parked_requires_saved_body_and_reproduced_comparison(self):
        config, _ = self.queue()
        folder = config.root/'state/auto'
        base = auto.read(folder/'baseline.json')
        saved = base['results']['4:2']
        base['results']['4:2'] = dict(saved, state='different', percentage=10)
        identity = dict(program='bf2-linux-ia32', program_sha256=file_hash(config.root/'original'),
                        unit='4:1', symbol='4:2')
        context = digest([identity, {}, {}])
        body = b'{ return external; }'
        candidate = sha256(body).hexdigest()
        root = config.root/'state/comparisons'/context
        atomic_json(root/'baseline.json', dict(identity=identity, inputs={}, baseline={}))
        atomic_bytes(root/candidate/'body', body)
        atomic_json(root/candidate/'comparison.json', saved)
        best = dict(state='unverified', percentage=100, context=context, candidate=candidate,
                    report=digest(saved), diagnostics=saved['diagnostics'])
        state = auto.read(folder/'run.json')
        finished = {'4:2': dict(status='parked', best=best, runs=[dict(evidence=[best])])}
        atomic_json(folder/'baseline.json', base)
        atomic_json(folder/'run.json', dict(state, baseline=digest(base), finished=finished))
        report = auto_globals.diagnose(config, stores=False)
        self.assertEqual(report['callers']['4:2']['evidence'], 'parked')
        atomic_bytes(root/candidate/'body', b'{ return 0; }')
        self.assertEqual(auto_coverage.providers(config), {})

    def test_retained_observations_only_annotate_reproduced_operands(self):
        config, _ = self.queue()
        report = auto_globals.diagnose(config, stores=False)
        row = report['callers']['4:2']
        files = {row['source']: sha256(b'current trial').hexdigest()}
        comparison = dict(regressions=[], object_sha256=row['object_sha256'],
                          unresolved_storage=dict(callers={'4:2': row, '4:99': row}))
        key = digest([row['checkpoint'], files, comparison])
        folder = config.root/'state/owners/trials'/key
        atomic_bytes(folder/row['source'], b'current trial')
        atomic_json(folder/'trial.json', dict(files=files, checkpoint=row['checkpoint'], comparison=comparison))
        auto_globals._retained(config.root, report['callers'])
        self.assertEqual(row.pop('retained_trials'), [key])
        self.assertNotIn('4:99', report['callers'])
        atomic_bytes(folder/row['source'], b'changed')
        auto_globals._retained(config.root, report['callers'])
        self.assertNotIn('retained_trials', row)
