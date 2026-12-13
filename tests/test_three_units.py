"""Offline pilot invariants. These invented inputs cannot establish a game profile."""
from pathlib import Path
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch

import three_units as pilot
from recon.util import atomic_json, digest


def observation(exact, *, facts=(), pending=()):
    return dict(verified=[i for i in exact if i not in pending],
                checks={i: dict(state='exact' if i in exact else 'different') for i in range(10)},
                facts={'u': dict(unit_state='incomplete', facts=list(facts))})


class PilotTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name).resolve()

    def test_new_gains_cannot_replace_a_probe_a_binding_or_a_fact(self):
        old = observation([1, 2], facts=['base'])
        new = observation([1, 2, 3], facts=['base'])
        self.assertTrue(pilot.compare(old, new)['keep'])
        for candidate in (observation([1, 3, 4], facts=['base']),
                          observation([1, 2, 3], facts=['base'], pending=[2]),
                          observation([1, 2, 3]), observation([1, 2], facts=['base'])):
            self.assertFalse(pilot.compare(old, candidate)['keep'])
        new['checks'].pop(9)
        with self.assertRaisesRegex(ValueError, 'membership'):
            pilot.compare(old, new)

    def test_threshold_counts_all_attributed_starts_and_reports_members_separately(self):
        entries = {i: dict(unit='u', address=100+3*i, size=4,
                           binding='global' if i < 5 else 'weak') for i in range(10)}
        with patch.dict(pilot.inputs.UNITS, {'u': ('Example.cpp', [])}, clear=True):
            seven = pilot.totals(entries, observation(range(7)))
            six = pilot.totals(entries, observation(range(7), pending=[4]))
            self.assertTrue(seven['linux_threshold'])
            self.assertFalse(six['linux_threshold'])
            self.assertEqual(seven['members']['functions'], 5)
            self.assertEqual(six['members']['exact'], 4)
            self.assertEqual(seven['total']['functions'], 10)
            self.assertEqual(seven['total']['code_bytes'], 31)
            self.assertEqual(seven['total']['exact_bytes'], 22)
            self.assertEqual(seven['units']['u'], seven['total'])
            self.assertEqual(seven['complete'], [])

    def test_saved_candidate_tree_rejects_extra_changed_and_linked_files(self):
        sources = {'sub/file.cpp': 'int f();'}
        relative = pilot.save_tree(self.root, sources)
        self.assertEqual(relative, 'candidates/'+digest(sources))
        self.assertEqual(pilot.save_tree(self.root, sources), relative)
        folder = self.root/relative
        extra = folder/'shadow.h'
        extra.write_text('new')
        with self.assertRaises(ValueError):
            pilot.save_tree(self.root, sources)
        extra.unlink()
        source = folder/'sub/file.cpp'
        source.write_text('changed')
        with self.assertRaises(ValueError):
            pilot.save_tree(self.root, sources)
        source.unlink()
        source.symlink_to(self.root/'missing')
        with self.assertRaises(ValueError):
            pilot.save_tree(self.root, sources)

    def test_include_is_added_only_when_absent(self):
        sources = {'A.cpp': '#include <iostream>\n', 'B.cpp': '// body\n', 'C.h': '// shared\n'}
        with patch.dict(pilot.inputs.UNITS, {'a': ('A.cpp', []), 'b': ('B.cpp', [])}, clear=True):
            generated = pilot.inputs.streams(sources)
            self.assertEqual(generated, {**sources, 'B.cpp': '#include <iostream>\n// body\n'})
            self.assertEqual(generated, pilot.inputs.streams(generated))

    def test_replay_requires_original_inputs_and_recomputed_checks(self):
        sources = {'example.cpp': 'int f();'}
        pins = pilot.pins(sources)
        name, = pins
        path = self.root/'measure.json'
        search = NS(doc=dict(units={'u': name}), inputs={'identity': {}}, config=NS())
        manifest = dict(search.doc, pins=pins)
        claimed = dict(search.inputs, manifest=manifest)
        origin = '/checkout/'+name
        deps = {origin: dict(path=origin, sha256=pins[name])}
        result = dict(spec={}, status='measured', scores={}, checks={'f': {}},
                      builds={'u': dict(identity={'options': {}}, source=origin, dependencies=deps)})
        def write():
            atomic_json(path, dict(inputs=claimed, fingerprint=digest([digest(claimed), result]), result=result))
        write()
        with patch.object(pilot.calibration, 'spec', return_value={}), \
             patch.object(pilot.type_check, '_objects', return_value={'u': 1}), \
             patch.object(pilot.calibration, 'gates', return_value=({}, {'f': {}})):
            self.assertEqual(pilot.replay(search, sources, path)[0], result)
            with self.assertRaisesRegex(ValueError, 'measurement'):
                pilot.replay(search, {'example.cpp': 'int g();'}, path)
            result['checks']['f'] = {'state': 'exact'}
            write()
            with self.assertRaisesRegex(ValueError, 'independent'):
                pilot.replay(search, sources, path)
            deps[origin]['sha256'] = 'changed'
            write()
            with self.assertRaisesRegex(ValueError, 'dependency'):
                pilot.replay(search, sources, path)

    def test_stop_saves_only_baseline_and_rejects_replaced_measurement(self):
        config = NS(root=self.root)
        search = NS(fingerprint='a'*64, config=config)
        with patch.object(pilot.inputs, 'prepare', return_value=(search, {})), \
             patch.object(pilot, 'measure', return_value=observation([])) as measure:
            self.assertEqual(pilot.run(config, True), 130)
            self.assertEqual(measure.call_count, 1)
        root = self.root/'state/three-units'/search.fingerprint
        self.assertTrue((root/'baseline.json').exists())
        self.assertFalse((root/'report.json').exists())
        folder = root/'baseline'/digest({})
        atomic_json(folder/'timing.json', {'measurement': 'old'})
        atomic_json(folder/'measurement.json', {'result': 'changed'})
        with self.assertRaisesRegex(ValueError, 'measurement'):
            pilot.measure(None, search, {}, 'baseline', root)
