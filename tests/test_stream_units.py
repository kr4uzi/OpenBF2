"""Protect the file populations, control builds and independent stream unit verdicts."""
from copy import deepcopy
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import stream_units as study, type_check
from recon.stream_source import STREAM, UTILITY, IDS, HEADER, PATH


class StreamUnitTests(unittest.TestCase):
    def test_population_follows_emission_and_omits_ambiguous_candidates(self):
        def row(symbol, binding, owner, emitted, address):
            return dict(symbol_table=33, symbol_index=symbol, binding=binding, unit_index=owner,
                        emitted_index=emitted, address=address, size=12)
        rows = [row(1, 'local', 4509, '', 16), row(2, 'weak', 4509, 4677, 32),
                row(3, 'global', 4677, '', 48), row(4, 'weak', 4677, '', 64)]
        with patch.object(study, 'derive', return_value=(rows, [], {})):
            result = study.population(None)
            self.assertEqual(set(result[STREAM]), {'33:2', '33:3'})
            self.assertEqual(set(result[UTILITY]), {'33:1'})
            for change in [dict(size=0), dict(address=37), dict(symbol_index=2)]:
                rows.append(dict(rows[2], **change))
                with self.assertRaises(ValueError):
                    study.population(None)
                rows.pop()
            rows.pop(0)
            with self.assertRaises(ValueError):
                study.population(None)

    def test_summary_cannot_promote_a_pending_reference_or_unverified_unit(self):
        scope = {'33:1': dict(name='init', address=416, size=8)}
        fn = dict(original=dict(table=33, index=1, address=416), original_size=8,
                  relocation_fields=[dict(state='equal')], differing_plain_bytes=0, differing_relocations=[])
        check = dict(check='startup', name='init', state='exact', function=fn)
        extent = dict(check='extent', name='other', state='unverified')
        report = dict(state='incomplete', counts={'unverified': 1}, checks=[check, extent])
        row = dict(name='init', state='exact', pending='waiting for data')
        unit = dict(binding_conflicts=[], functions={'33:1': row})
        result = study.summarize(scope, report, unit)
        self.assertEqual((result['supported_bytes'], result['pending']), (0, ['33:1']))
        self.assertEqual(result['unplaced'], ['other'])
        row['pending'] = None
        result = study.summarize(scope, report, unit)
        self.assertEqual((result['state'], result['supported_bytes']), ('incomplete', 8))
        check['state'] = 'different'
        self.assertEqual(study.summarize(scope, report, unit)['supported'], 0)
        check['state'] = 'exact'
        row['name'] = 'other'
        self.assertEqual(study.summarize(scope, report, unit)['supported'], 0)
        row['name'] = 'init'
        unit['binding_conflicts'].append('init')
        self.assertEqual(study.summarize(scope, report, unit)['supported'], 0)
        for bad in ([], [check, check], [dict(check, name='other')],
                    [dict(check, function=dict(fn, original_size=7))]):
            with self.assertRaises(ValueError):
                study.summarize(scope, dict(report, checks=bad), unit)

    def test_controls_include_module_and_shared_headers(self):
        item = SimpleNamespace(prefix='src/', doc=dict(units={STREAM: 'src/stream.cpp'}))
        def build(*paths):
            return dict(identity='fixed', source='file', dependencies={'/checkout/src/'+p: {} for p in paths})
        before = dict(spec='fixed', checks={'probe': dict(state='exact')},
                      builds={STREAM: build(HEADER, IDS, 'shared.h'), study.MODULE: build(HEADER, IDS)})
        after = deepcopy(before)
        after['builds'][UTILITY] = build(PATH, 'IO/Stream/IStream.h')
        def controls(data):
            return study.check_controls(item, (before, before['builds']), (data, data['builds']))
        self.assertEqual(controls(after), [])
        after['checks']['probe']['state'] = 'different'
        self.assertEqual(controls(after), ['probe'])
        for key, dep in [(STREAM, 'shared.h'), (UTILITY, PATH), (study.MODULE, IDS)]:
            bad = deepcopy(after)
            del bad['builds'][key]['dependencies']['/checkout/src/'+dep]
            with self.assertRaises(ValueError):
                controls(bad)
        after['builds'][STREAM]['identity'] = 'changed'
        with self.assertRaises(ValueError):
            controls(after)
        with self.assertRaises(ValueError):
            controls(before)

    def test_two_companions_cannot_replace_a_file_or_alias_each_other(self):
        baseline = SimpleNamespace(doc=dict(units={'1:1': 'src/one.cpp'}))
        item = SimpleNamespace(sources={'one.cpp': ''}, prefix='src/')
        sources = {**item.sources, 'two.cpp': '', 'three.cpp': ''}
        for duplicate in [('1:2', 'three.cpp'), ('1:3', 'two.cpp'), ('1:3', 'one.cpp'), ('1:1', 'three.cpp')]:
            with self.assertRaisesRegex(ValueError, 'replace'):
                type_check.measure_units(item, baseline, sources, None, [('1:2', 'two.cpp'), duplicate])
        self.assertEqual(baseline.doc['units'], {'1:1': 'src/one.cpp'})
