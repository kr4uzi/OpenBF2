"""Weak copies are grouped by retained identity. Controls grant no production credit."""
from copy import deepcopy
from pathlib import Path
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import Mock, patch

from recon import auto_templates as templates
from recon.config import ReconError


class Templates(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = NS(root=self.root, original=lambda _: self.root/'image')
        self.group = dict(symbol='3:9', owner='3:1', name='helper', linked_size=42,
                          copies={'3:1': 40, '3:2': 47})
        self.queues = {key: NS(key=key, verify=Mock(), path='src/F'+key[-1]+'.cpp',
                               rows={'object': key}, plan={'key': key}) for key in self.group['copies']}
        self.before = {k: dict(helper=dict(state='different'), complete=False, lost=[], foreign_literals=[])
                       for k in self.queues}
        self.before['3:2']['foreign_literals'] = [dict(owner='3:1', symbol='3:9')]

    def test_unique_weak_identity_requires_whole_section_and_attribution(self):
        fn = NS(name='helper', kind=2, binding=2, value=0, size=47, visibility=0, section=4)
        obj = NS(symtab=[fn], functions={'helper': [fn]},
                 section=lambda _: NS(name='.gnu.linkonce.t.helper', kind=1, flags=6, size=47))
        kept = NS(name='helper', kind=2, binding=2, table=3, index=9, size=42, visibility=0)
        image = NS(functions={'helper': [kept]}, file_record=lambda i: NS(table=3, index=i))
        row = dict(unit_basis='bounded', unit_candidates='', emitted_index=1)
        def copies():
            return list(templates._copies(image, {(3, 9): row}, obj))
        self.assertEqual(copies(), [(kept, '3:1', 47)])
        for change in (dict(unit_basis='inferred'), dict(unit_candidates='3:2')):
            with patch.dict(row, change):
                self.assertEqual(copies(), [])
        with patch.object(fn, 'size', 40):
            self.assertEqual(copies(), [])
        with patch.object(fn, 'binding', 1):
            self.assertEqual(copies(), [])
        image.functions['helper'].append(kept)
        self.assertEqual(copies(), [])

    def test_regression_in_consumer_overrides_retained_hit(self):
        rows = deepcopy(self.before)
        rows['3:1']['helper']['state'] = 'exact'
        self.assertEqual(templates._outcome(self.group, self.before, rows), 'needs owner replay')
        rows['3:2']['lost'] = ['3:21']
        self.assertEqual(templates._outcome(self.group, self.before, rows), 'regression')
        del rows['3:2']
        with self.assertRaisesRegex(ReconError, 'missing template consumer'):
            templates._outcome(self.group, self.before, rows)

    def test_cached_groups_cover_all_copies_and_track_receipt_changes(self):
        def run():
            return templates._control(self.config, None, self.queues, self.group, None)
        with patch.object(templates, '_measure', side_effect=lambda o, *_: self.before[o.key]) as measure:
            self.assertEqual(run(), (self.before, True))
            self.assertEqual(run(), (self.before, False))
            self.assertEqual(measure.call_count, 2)
            self.queues['3:2'].rows['object'] = 'new'
            self.assertEqual(run(), (self.before, True))
            self.assertEqual(measure.call_count, 4)
            self.queues['3:2'].rows['object'] = '3:2'
            for path in (self.root/'state/auto-templates').glob('*.json'):
                path.write_text(path.read_text().replace('different', 'exact'))
            with self.assertRaisesRegex(ReconError, 'changed template control'):
                run()

    def test_bounded_search_skips_old_settings_and_rechecks_waiting_literal(self):
        self.enterContext(patch.object(templates.auto_coverage, 'literal_providers',
                                      return_value={'3:1': ['src/F2.cpp']}))
        self.enterContext(patch.object(templates.owners, 'candidates', return_value=self.queues.values()))
        self.enterContext(patch.object(templates.ELF, 'read'))
        self.enterContext(patch.object(templates, 'groups', return_value=({'3:9': self.group}, [])))
        with patch.object(templates, '_measure', side_effect=lambda o, *_: self.before[o.key]) as measure:
            result = templates.run(self.config)
            self.assertEqual(result['experiments'], 1)
            self.assertEqual(measure.call_count, 4)
            self.assertEqual(templates.run(self.config)['experiments'], 1)
            self.assertEqual(measure.call_count, 6)
            self.before['3:2']['foreign_literals'][0]['symbol'] = '3:10'
            self.queues['3:2'].rows['object'] = 'changed'
            self.assertEqual(templates.run(self.config)['experiments'], 0)
            self.assertEqual(measure.call_count, 8)
        for invalid in (0, True, 1+len(templates.CONTROLS)):
            with self.assertRaises(ReconError):
                templates.run(self.config, invalid)
