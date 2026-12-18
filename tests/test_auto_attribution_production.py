"""Published measurements, using a local invented executable and no model or compiler."""
from hashlib import sha256
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF, all as whole
from match_fixtures import Writer
from recon import auto_attribution_production as production, auto_dashboard, build, progress, progress_match
from recon.util import atomic_json


PROGRAM = production.PROGRAM
MAPPING = 'targets/'+PROGRAM+'/build.json'


def binary(linked, data):
    p = Writer(2 if linked else 1)
    base = 0x1000 if linked else 0
    p.section('.text', data, flags=6, address=base)
    p.symbol('Probe.cpp', binding=0, kind=4, section=0xfff1)
    p.symbol('mapped', base, 3, binding=0)
    p.symbol('extra', base+3, 3, binding=0)
    return p.build()


class ProductionTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.original = self.root/'program'
        self.original.write_bytes(binary(True, b'ABCxyz'))
        self.image = ELF.read(self.original)
        self.cfg = SimpleNamespace(root=self.root, original=lambda _: self.original,
                                   attribution_run='one', attribution_pass=1)
        self.source = self.root/'src/Probe.cpp'
        self.source.parent.mkdir()
        self.source.write_text('int mapped() /* recon:slot */ { return 1; } /* end:slot */\n')
        desc = self.desc = build.refresh(self.image)
        desc['option_sets']['fixture'] = dict(kit='fixture', compiler='cc', options=[], includes=['src'])
        desc['defaults']['c++'] = 'fixture'
        desc['units']['3:1'].update(source='src/Probe.cpp', bodies={'3:2': 'slot'})
        atomic_json(self.root/MAPPING, desc)
        self.dashboard = self.root/progress.DATA
        self.dashboard.parent.mkdir(parents=True)
        self.storage = self.root/production._PATH
        self.publication = dict(status='pushed', commit='a'*40)

    def compile(self, data):
        def fake(config, kit, command, work):
            (work/'unit.o').write_bytes(binary(False, data))
            (work/'unit.d').write_text('unit.o: /checkout/src/Probe.cpp\n')
            return SimpleNamespace(returncode=0, stdout='')

        with patch.object(build, 'compile_step', fake):
            return build.build(self.cfg, PROGRAM, identity_fn=lambda *_: dict(
                kit='fixture', image='fixture-id', rootfs='a'*64))['units']

    def page(self, summary):
        record = dict(judge=build.judge_hash(), match=summary)
        self.dashboard.write_text(progress.encode({PROGRAM: record}, {}))

    def stage(self, *, predecessor=True):
        with production.observing(), progress_match.publication():
            rows = self.compile(b'XXXxyz')
            self.page(progress_match.measure(self.cfg, PROGRAM))
            inputs = auto_dashboard._inputs(self.root)
            if predecessor:
                baseline = {MAPPING: (self.root/MAPPING).read_bytes(), 'src/Probe.cpp': self.source.read_bytes()}
                production.preimage(self.cfg, self.image, baseline, whole.measure(self.image, rows))
            self.source.write_text(self.source.read_text().replace('return 1', 'return 2'))
            rows = self.compile(b'ABCxyz')
            files = {'src/Probe.cpp': self.source.read_bytes()}
            progress_match.proposal(PROGRAM, self.image, rows, files, self.desc)
            with patch.object(whole, 'measure', side_effect=AssertionError('unexpected extra judge run')):
                self.page(progress_match.measure(self.cfg, PROGRAM))
            production.stage(self.cfg, inputs, auto_dashboard._inputs(self.root))

    def test_only_successful_delivery_counts_and_recovery_keeps_original_pass(self):
        self.stage()
        self.assertEqual(production.events(self.cfg), [])
        production.published(self.cfg, dict(status='blocked'))
        self.assertFalse(production.events(self.cfg))
        self.cfg.attribution_pass = 2
        production.published(self.cfg, self.publication)
        production.published(self.cfg, self.publication)
        event, = production.events(self.cfg, 'one')
        self.assertEqual(event['pass'], 1)
        self.assertEqual(event['commit'], self.publication['commit'])
        self.assertEqual(event['new_symbols'], ['3:2'])
        self.assertEqual(event['new_intervals'], [[0x1000, 0x1003]])
        self.assertEqual(event['new_bytes'], 3)
        self.assertEqual(event['baseline']['bytes'], 3)
        self.assertEqual(event['symbols']['3:2']['body_sha256'], sha256(b'{ return 2; }').hexdigest())
        self.assertEqual(event['symbols']['3:3'], dict(unit='3:1', address=0x1003, size=3, body_sha256=None))
        self.assertNotIn('return 2', json.dumps(event))
        self.assertFalse(production.events(self.cfg, 'other'))

    def test_missing_predecessor_cannot_credit_existing_work(self):
        self.stage(predecessor=False)
        production.published(self.cfg, None)
        event, = production.events(self.cfg)
        for key in ('baseline', 'new_symbols', 'new_intervals', 'new_bytes', 'commit'):
            self.assertIsNone(event[key])
        self.source.write_text('changed')
        self.assertFalse(production.events(self.cfg))

    def test_next_publication_uses_the_installed_predecessor_even_after_restart(self):
        self.stage()
        production.published(self.cfg, self.publication)
        first, = production.events(self.cfg)
        self.cfg.attribution_run = 'two'
        with production.observing(), progress_match.publication():
            before = auto_dashboard._inputs(self.root)
            self.source.write_text(self.source.read_text()+'// Changed source\n')
            self.compile(b'ABCxyz')
            self.page(progress_match.measure(self.cfg, PROGRAM))
            production.stage(self.cfg, before, auto_dashboard._inputs(self.root))
        production.published(self.cfg, dict(status='pushed', commit='b'*40))
        second, = production.events(self.cfg, 'two')
        self.assertEqual(second['baseline']['inputs'], first['inputs'])
        self.assertEqual(second['new_symbols'], [])
        self.assertEqual(second['new_intervals'], [])
        self.assertEqual(second['new_bytes'], 0)
        self.assertEqual(production.events(self.cfg), [first, second])

    def test_telemetry_write_failure_does_not_change_the_measured_dashboard(self):
        with patch.object(production, '_write', side_effect=OSError('unavailable')):
            self.stage()
            production.published(self.cfg, self.publication)
        self.assertFalse(production.events(self.cfg))
        self.assertEqual(production._dashboard(self.root)['functions']['exact'], 2)

    def test_dashboard_and_private_checksums_guard_the_chain(self):
        self.stage()
        old = self.dashboard.read_bytes()
        self.dashboard.write_text('{}')
        production.published(self.cfg, self.publication)
        self.assertFalse((self.storage/'latest.json').exists())
        self.dashboard.write_bytes(old)
        production.published(self.cfg, self.publication)
        self.assertEqual(len(production.events(self.cfg)), 1)
        path = self.storage/(production._head(self.storage)+'.json')
        doc = json.loads(path.read_bytes())
        doc['event']['new_bytes'] = 999
        atomic_json(path, doc)
        self.assertFalse(production.events(self.cfg))

    def test_aliases_are_symbols_but_overlapping_bytes_count_once(self):
        p = Writer(2)
        p.section('.text', b'abcde', flags=6, address=16)
        for name in ('alias', 'second', '', ''):
            p.symbol(name, 16, 5)
        ledger = [dict(name=name, unit='3:4', address='0x10', size=5, state='exact')
                  for name in ('alias', 'second', '', '')]
        self.assertEqual(set(production._symbols(ELF(p.build()), ledger, {}, dict(units={}))),
                         {'3:1', '3:2', '3:3', '3:4'})
        ledger.append(dict(name='overlap', address='0x12', size=1, state='todo'))
        spans = []
        coverage, _ = progress_match._coverage(ledger, set(), 8, exact_ranges=spans)
        self.assertEqual(coverage['exact'], 4)
        self.assertEqual(spans, [[16, 18], [19, 21]])
        self.assertEqual(production._subtract(spans, [[17, 20]]), [[16, 17], [20, 21]])
