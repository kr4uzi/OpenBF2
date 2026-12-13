"""Cross-binary coverage and the four inline project graphics."""
from copy import deepcopy
from xml.etree import ElementTree
import unittest

from recon import progress_pages, progress_project as project


def trial(label, size, exact, near, library, todo, day):
    row = dict(platform='Example', label=label, size=size+20, code_section_bytes=size)
    counts = dict(exact=exact, near=near, library=library, todo=todo, total=exact+near+library+todo)
    match = dict(bytes=counts, functions=dict(total=5, exact=2), units=dict(complete=1, total=3),
                 regions=[dict(counts, total=size, unattributed=size-counts['total'])])
    record = dict(day=day, match=match, history=[dict(day=day, exact=exact, near=near)])
    return row, record


class ProjectTests(unittest.TestCase):
    def setUp(self):
        a, first = trial('a', 50, 10, 10, 5, 20, '2025-01-01')
        b, second = trial('b', 150, 30, 0, 5, 95, '2025-01-03')
        self.inventory = dict(a=a, b=b, c=dict(a, label='unknown', code_section_bytes=300, size=330))
        self.records = dict(a=first, b=second)

    def test_all_binaries_contribute_to_denominator_and_unmeasured_is_separate(self):
        result = project.totals(self.inventory, self.records)
        self.assertEqual(result['total'], 500)
        self.assertEqual(result['rebuilt'], 50)
        self.assertEqual(result['compared'], 50)
        self.assertEqual(result['exact'], 40)
        self.assertEqual(result['unmeasured'], 300)
        self.assertEqual(result['unattributed'], 25)
        self.assertEqual(result['todo'], 115)
        self.assertEqual(result['functions'], 4)
        self.assertEqual(result['units'], 6)
        self.assertEqual(sum(result[k] for k in project.COLORS), 500)
        invalid = deepcopy(self.records)
        invalid['a']['match']['bytes']['total'] = 100
        with self.assertRaises(ValueError):
            project.totals(self.inventory, invalid)

    def test_history_uses_latest_known_counts_once_per_binary_and_date(self):
        self.records['a']['history'] += [dict(day='2025-01-03', exact=15, near=5),
                                         dict(day='2025-01-09', exact=12, near=3)]
        self.assertEqual(project.timeline(self.records), [
            dict(day='2025-01-01', exact=10, compared=20),
            dict(day='2025-01-03', exact=45, compared=50),
            dict(day='2025-01-09', exact=42, compared=45)])
        self.records['a']['history'][0]['near'] = None
        result = project.timeline(self.records)
        self.assertIsNone(result[0]['compared'])
        self.assertEqual(result[0]['exact'], 10)
        self.assertIn('polyline', project.history(result, 500))

    def test_readme_shows_all_four_cards_and_no_class_or_default_binary(self):
        pages = {}
        text = progress_pages.overview(self.inventory, self.records, {}, pages)
        self.assertNotIn('details', text)
        self.assertIn('10.00%', text)
        self.assertEqual(set(pages), {'progress.svg', 'progress_map.svg', 'progress_image.svg', 'progress_chart.svg'})
        for name, content in pages.items():
            self.assertIn('docs/progress/'+name, text)
            ElementTree.fromstring(content)
        self.assertIn('Unmeasured', pages['progress_image.svg'])
        self.assertIn('2 / 3', pages['progress.svg'])
        self.assertIn('unknown', pages['progress_map.svg'])
        self.assertNotIn('bf2-linux-ia32', text)
        self.assertNotIn('compiler', text)

    def test_raw_byte_agreement_uses_only_compared_files_and_penalizes_trailing_bytes(self):
        images = dict(a=dict(size=80, equal=40), b=dict(size=100, equal=85))
        card = project.linked_images(self.inventory, images)
        self.assertIn('2 of 3 files compared', card)
        self.assertIn('125 equal bytes at 250 offsets', card)
        self.assertIn('50.00%', card)
        ElementTree.fromstring(card)

    def test_missing_map_is_unavailable_until_measured(self):
        self.records['a']['match']['regions'] = None
        self.assertIn('Address map unavailable', project.executable_map(self.inventory, self.records))
