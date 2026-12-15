"""Source comments label open work. Only the unit and production comparisons decide credit."""
from unittest import TestCase
from unittest.mock import patch

from recon import auto_partial as partial
from recon.config import ReconError


class Markers(TestCase):
    def setUp(self):
        self.key = '3:15'
        self.slots = {'3:1': 'slot_3_1', '3:2': 'slot_3_2', '3:3': 'slot_3_3'}
        self.pending = {'3:2': 'different', '3:3': 'unverified'}
        self.text = '#include "A.h"\n'+''.join(
            f'int f{i}() /* recon:{slot} */ {{return __LINE__;}} /* end:{slot} */\n'
            for i, slot in enumerate(self.slots.values()))

    def check(self, text):
        return partial.validate_marks(text, self.key, self.slots, self.pending)

    def test_markup_preserves_line_numbers_and_slot_contents(self):
        text = partial.mark(self.text, self.key, self.slots, self.pending)
        self.assertTrue(self.check(text))
        self.assertEqual(len(self.text.splitlines()), len(text.splitlines()))
        self.assertNotIn('RECON:', text.splitlines()[1])
        self.assertIn('RECON: different 3:2', text.splitlines()[2])
        self.assertIn('RECON: unverified 3:3', text.splitlines()[3])
        for invalid in (self.text, text.replace('3:2', '3:1'), text.replace('partial', 'complete'),
                        text.replace('unverified', 'different'), text+'/* RECON: different 3:2 */ ',
                        text.replace('end:slot_3_1', 'end:slot_3_3')):
            self.assertFalse(self.check(invalid))
        for invalid in (self.text*2, text, self.text.replace('/* recon:slot_3_1 */', '"/* recon:slot_3_1 */"')):
            with self.assertRaises(ReconError):
                partial.mark(invalid, self.key, self.slots, self.pending)

    def test_no_verified_slot_or_claiming_a_verdict_is_refused(self):
        for invalid in (self.pending | {'3:1': 'different'}, {'3:1': 'exact'}, {'3:9': 'different'}):
            with self.assertRaises(ReconError):
                partial.mark(self.text, self.key, self.slots, invalid)
        labelled = partial.mark(self.text, self.key, self.slots, {})
        self.assertTrue(partial.validate_marks(labelled, self.key, self.slots, {}))
        self.assertEqual(labelled.count('RECON:'), 1)

    def test_fresh_binding_and_match_are_both_required(self):
        states = {'3:1': 'exact', **self.pending}
        results = {sid: dict(state=state, unit_state='incomplete', facts=[], percentage=100)
                   for sid, state in states.items()}
        report = dict(state='incomplete')
        with patch.object(partial.type_check, 'unit_facts'), patch.object(partial.type_check, 'supported') as supported:
            supported.return_value = True
            for value in ['checks function 3:1', 'binding 3:1']:
                self.assertIsNone(partial.classify(None, report, results))
                results['3:1']['facts'].append(value)
            self.assertEqual(partial.classify(None, report, results), self.pending)
            supported.return_value = False
            self.assertIsNone(partial.classify(None, report, results))
            results['3:1']['state'] = 'unverified'
            self.assertIsNone(partial.classify(None, report, results))

    def test_an_upgrade_requires_a_strict_gain_or_unit_completion(self):
        self.assertFalse(partial.improves(self.pending, self.pending))
        self.assertFalse(partial.improves(self.pending, {'3:1': 'different'}))
        self.assertFalse(partial.improves({}, {}))
        self.assertTrue(partial.improves(self.pending, {'3:2': 'different'}))
        self.assertTrue(partial.improves({}, None))
        self.assertTrue(partial.improves(None, self.pending))
