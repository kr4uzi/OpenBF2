"""The registration and Linux table identify hypotheses before any scoring."""
from contextlib import redirect_stderr
from io import StringIO
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import retail_holdout as study
from recon.__main__ import parser
from recon.util import file_hash
from test_retail_event import windows_fixture
from test_retail_serialization import fixture


HEADER = b"""namespace dice { namespace hfe {
class Example : public GameEvent {
public:
    virtual int getType() const; // 42
};
}}
"""


def proposal():
    return dict(state='proposed', interface=dict(getter_slot=0), targets=[0x1050],
                registration=dict(number_rva=0x2030), methods=[])


class EvaluationTests(unittest.TestCase):
    def test_mutually_exclusive_with_manual_hints(self):
        cmd = ['retail', 'bf2-w32ded', '--event-holdout']
        self.assertTrue(parser().parse_args(cmd).event_holdout)
        with redirect_stderr(StringIO()), self.assertRaises(SystemExit):
            parser().parse_args(cmd+['--check-hints'])
        with redirect_stderr(StringIO()), self.assertRaises(SystemExit):
            parser().parse_args(cmd+['--event-review'])

    def test_declarations_ignore_numeric_comments(self):
        self.assertEqual(study.declaration(HEADER, 'Example'),
                         study.declaration(HEADER.replace(b'42', b'17'), 'Example'))
        for old, new in [(b' const', b''), (b'Example', b'Other'), (b'GameEvent', b'Unrelated')]:
            with self.subTest(change=old), self.assertRaises(ValueError):
                study.declaration(HEADER.replace(old, new), 'Example')
        with self.assertRaisesRegex(ValueError, 'conditional'):
            study.declaration(b'#if 0\n'+HEADER+b'#endif\n', 'Example')
        derived = HEADER.replace(b'GameEvent', b'Middle')
        self.assertEqual(study.declaration(derived, 'Example', review=True)['base'], 'Middle')
        with self.assertRaisesRegex(ValueError, 'unsupported base'):
            study.declaration(derived.replace(b'public Middle', b'private Middle'), 'Example', review=True)

    def test_missing_headers_are_retained_and_answers_are_hidden(self):
        with (patch.object(study.type_inventory, 'headers', return_value=('abc', {})),
              patch.object(study.retail_tables, 'predict', return_value=proposal()) as predict,
              patch.object(study.retail_interface, 'number', side_effect=AssertionError),
              patch.object(study.retail_serialization, 'train', side_effect=AssertionError)):
            obj = study.predictions(None, None, None, None)
        self.assertEqual(set(obj['classes']), set(study.COHORT))
        self.assertTrue(all(r['state'] == 'unresolved' for r in obj['classes'].values()))
        self.assertEqual(predict.call_count, 1)

    def checks(self, rows, numbers, **kwargs):
        pe = windows_fixture(**kwargs)
        with patch.object(study.retail_interface, 'number', side_effect=numbers):
            return study.getters(None, pe, study.highlow(pe), rows)

    def test_hidden_address_and_value_must_both_agree(self):
        row = proposal()
        for changes, expected in [({}, 'agree'), (dict(number=43), 'different'),
                                  (dict(missing=0x1051), 'unresolved'), (dict(getter='c3'), 'unresolved')]:
            with self.subTest(changes=changes):
                checks, _ = self.checks({'a': row}, [42], **changes)
                self.assertEqual(checks['a']['state'], expected)
        row['registration']['number_rva'] += 4
        self.assertEqual(self.checks({'a': row}, [42])[0]['a']['state'], 'different')

    def test_wrong_class_repeated_or_unavailable_number(self):
        rows = dict(a=proposal(), b=dict(state='unresolved', reason='no anchor'))
        results, controls = self.checks(rows, [42, 43])
        self.assertEqual(controls, dict(tested=1, agreements=[]))
        self.assertEqual(results['a']['state'], 'agree')
        self.assertEqual(results['b']['state'], 'unresolved')
        results, controls = self.checks(rows, [42, 42])
        self.assertEqual(controls['agreements'], [['a', 'b']])
        self.assertEqual(results['a']['state'], 'unresolved')
        results, _ = self.checks(rows, [42, ValueError('no number')])
        self.assertEqual(results['a']['state'], 'unresolved')

    def test_relocated_return_or_value_cannot_corroborate_getter(self):
        pe = windows_fixture()
        for unexpected in (0x1055, 0x2030, 0x202e):
            with self.subTest(field=unexpected), self.assertRaisesRegex(ValueError, 'HIGHLOW'):
                study._load(study.Cursor(pe, study.highlow(pe) | {unexpected}), proposal())

    def test_controls_do_not_overwrite_predictions_or_drop_missing_classes(self):
        elf, pe, methods, read = fixture()
        predictions = dict(development=dict(methods=methods[:2]),
                           classes=dict(a=dict(proposal(), methods=methods[2:]),
                                        b=dict(state='unresolved')))
        before = json.dumps(predictions)
        with (patch.object(study.disasm, 'read_function', read),
              patch.object(study, 'getters', return_value=({}, dict(tested=0, agreements=[])))):
            report = study.score(SimpleNamespace(program=elf), object(), pe, set(), predictions)
        self.assertEqual(json.dumps(predictions), before)
        summary = report['summary']
        self.assertEqual(summary['serialization'], dict(total=4, agree=2, different=0, unresolved=2))
        self.assertEqual(summary['swapped'], dict(total=4, agree=0, different=2, unresolved=2))

    def test_report_repeated_or_development_addresses(self):
        elf, pe, methods, read = fixture()
        shared = [dict(methods[2], windows_rva=methods[0]['windows_rva']), methods[3]]
        predictions = dict(development=dict(methods=methods[:2]),
                           classes=dict(a=dict(proposal(), methods=methods[2:]),
                                        b=dict(proposal(), methods=shared)))
        with (patch.object(study.disasm, 'read_function', read),
              patch.object(study, 'getters', return_value=({}, dict(tested=0, agreements=[])))):
            report = study.score(SimpleNamespace(program=elf), object(), pe, set(), predictions)
        self.assertEqual(report['summary']['unique_entries'], 3)
        self.assertEqual(report['summary']['shared_with_development'], 1)
        self.assertEqual(report['summary']['distinct_new_serializers'], 2)

    def test_prediction_snapshot_precedes_reveal_and_is_hash_bound(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        sample = dict(classes={'a': proposal()}, development=dict(methods=[]))
        config = SimpleNamespace(root=root)
        original = study.score

        def inspect(*args):
            path = root/'state/retail'/study.digest(args[-1])/'predictions.json'
            self.assertEqual(json.loads(path.read_text())['classes'], sample['classes'])
            self.assertEqual(file_hash(path), path.parent.name)
            self.assertNotIn('getters', json.loads(path.read_text()))
            return original(*args)

        with (patch.object(study.retail, '_original', return_value=(windows_fixture(), 'sha')),
              patch.object(study, 'TypeEvidence', return_value=SimpleNamespace(program=None)),
              patch.object(study, 'predictions', return_value=sample),
              patch.object(study, 'score', side_effect=inspect),
              patch.object(study.retail_interface, 'number', return_value=42),
              patch.object(study.retail_serialization, 'train', side_effect=ValueError('no calibration')),
              patch.object(study.disasm, 'open_index', return_value=None)):
            result = study.run(config)
            review = study.run(config, review=True)
        for path in ('predictions', 'evaluation'):
            self.assertNotEqual(result[path], review[path])
            self.assertEqual(json.loads((root/review[path]).read_text())['cohort_use'], 'post-hoc')
            self.assertNotIn('cohort_use', json.loads((root/result[path]).read_text()))
        report = json.loads((root/result['evaluation']).read_text())
        self.assertEqual(result['status'], 'provisional')
        self.assertEqual(report['predictions_sha256'], file_hash(root/result['predictions']))
        self.assertIn('index_gap', report)
        self.assertEqual(report['summary']['serialization']['unresolved'], 2)
        self.assertEqual({p.name for p in root.rglob('*.json')}, {'predictions.json', 'evaluation.json'})
