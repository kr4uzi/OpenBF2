"""Cross-binary coverage and the inline project graphics."""
from copy import deepcopy
from xml.etree import ElementTree
import unittest

from recon import progress_pages, progress_project as project, progress_units as units


def trial(label, size, exact, near, library, todo, day):
    row = dict(platform='Example', label=label, size=size+20, code_section_bytes=size)
    counts = dict(exact=exact, near=near, library=library, todo=todo, total=exact+near+library+todo)
    match = dict(bytes=counts, functions=dict(total=5, exact=2),
                 units=dict(complete=1, total=3, different=1, unverified=0, failed=0, no_source=1, library=0),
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

    def test_readme_shows_all_cards_and_no_class_or_default_binary(self):
        pages = {}
        text = progress_pages.overview(self.inventory, self.records, {}, pages)
        self.assertNotIn('details', text)
        self.assertIn('10.00%', text)
        self.assertEqual(set(pages), {'progress.svg', 'progress_map.svg', 'progress_image.svg',
                                      'progress_chart.svg', 'progress_units.svg'})
        for name, content in pages.items():
            self.assertIn('docs/progress/'+name, text)
            ElementTree.fromstring(content)
        self.assertIn('Unmeasured', pages['progress_image.svg'])
        self.assertIn('2 / 3', pages['progress.svg'])
        self.assertIn('unknown', pages['progress_map.svg'])
        self.assertNotIn('bf2-linux-ia32', text)
        self.assertNotIn('compiler', text)

    def test_file_scopes_estimates_and_unknown_counts_have_separate_denominators(self):
        self.inventory['c']['file_records'] = 5
        self.inventory['win'] = dict(c_cpp_objects=47, reference=dict(unresolved=81, retail_paths=3,
                                                                     shared_paths=2, paths=5))
        self.inventory['large'] = {}
        self.records['b']['match']['units'].update(no_source=0, library=1)
        actual = units.totals(self.inventory, self.records)
        self.assertEqual(actual, dict(complete=2, unresolved=2, library=1, no_source=1, unmeasured=5,
                                      scopes=11, known=3, estimated=1, objects=47, unknown=1))
        panel = units.chart(actual)
        self.assertIn('2 / 11 complete', panel)
        self.assertIn('Project total unknown', panel)
        self.assertIn('47 C/C++ objects', panel)
        self.assertIn('unmeasured', units.caption(self.inventory['c'], None))
        self.assertIn('estimate', units.caption(self.inventory['win'], None))
        self.assertEqual(units.caption({}, None), 'Unknown')
        detail = '\n'.join(units.detail(self.inventory['win'], None))
        self.assertIn('47 C/C++ objects', detail)
        self.assertIn('81 editor objects', detail)
        self.assertIn('| 3 | 5 | 2 |', detail)
        reference_chart = units.chart(actual, self.inventory)
        self.assertIn('3 · only in _r', reference_chart)
        self.assertIn('2 · shared with retail', reference_chart)
        self.assertIn('81 reference C/C++ objects', reference_chart)
        self.inventory['win']['reference']['shared_paths'] = None
        self.assertIn('5 · unknown overlap', units.chart(actual, self.inventory))
        self.inventory['win'].pop('reference')
        self.assertEqual(units.totals(self.inventory, self.records), actual)
        self.inventory['a']['file_records'] = 2
        with self.assertRaisesRegex(ValueError, 'file record count'):
            units.totals(self.inventory, self.records)

    def test_partial_units_are_separate_from_complete_and_unresolved_in_mixed_snapshots(self):
        legacy = units.totals(self.inventory, self.records)
        self.assertNotIn('partial', legacy)
        self.records['a']['match']['partial_units'] = 1
        counts = units.totals(self.inventory, self.records)
        self.assertEqual(counts, dict(legacy, partial=1, unresolved=1))
        panel = units.chart(counts)
        ElementTree.fromstring(panel)
        self.assertIn('2 / 6 complete', panel)
        self.assertIn('Partial · 1 file scope', panel)
        index = progress_pages.index(self.inventory, self.records, {})
        self.assertIn('Exact function symbols', index)
        self.assertIn('Earlier measurements', index)
        self.assertEqual(index.count('1 / 3 complete, 1 partial'), 1)
        self.assertNotIn('0 partial', index)
        self.records['a']['match']['partial_units'] = 0
        overview = progress_pages.overview(self.inventory, self.records, {}, {})
        self.assertIn('Measured partial units** · 0', overview)
        self.assertIn('4 of 10 measured function symbols', overview)
        self.assertEqual(units.totals(self.inventory, self.records), dict(legacy, partial=0))

    def test_unknown_counts_alone_cannot_show_a_zero_percent_unit_rate(self):
        counts = units.totals(dict(win=dict(c_cpp_objects=10), other={}), {})
        self.assertEqual(counts['scopes'], 0)
        self.assertEqual(counts['unknown'], 1)
        panel = units.chart(counts)
        ElementTree.fromstring(panel)
        self.assertNotIn('0 / 0', panel)
        self.assertNotIn('0.00%', panel)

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
