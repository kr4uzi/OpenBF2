"""Static hints leave source locations, evidence and slot recognition untouched."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_assert_lines, auto_partial, auto_similarity_notes as notes
from recon.config import ReconError
from test_auto_assert_lines import BODY, CONFIG, FILE, ROWS


SID = '33:39785'
SLOTS = {SID: 'slot_33_39785', '33:26823': 'slot_33_26823'}
PAIRS = {SID: ('dice::hfe::MapInfo::setFromDataBlock(const void*, unsigned int)',
               '33:24', 'dice::hfe::Other::setFromDataBlock(const void*, unsigned int)', 8, 11),
         '33:26823': ('dice::hfe::MapInfo::updateNetBuffer()', '33:28', 'dice::hfe::Other::updateNetBuffer()', 7, 7)}


class Comments(unittest.TestCase):
    def annotate(self, data, rows=PAIRS):
        return notes.annotate(data, SLOTS, rows, {'33:24': 'src/Game/Other.cpp'})

    def test_assertions_still_identified_in_both_orders_without_line_drift(self):
        for newline in (b'\n', b'\r\n'):
            for extra in (b'', b'\n'):
                text = BODY.replace(b'\nvoid', b'\n'+extra+b'void').replace(b'\n', newline)
                with patch.object(auto_assert_lines, '_records', return_value=ROWS):
                    asserted = auto_assert_lines.annotate(CONFIG, FILE, text)
                    changed = self.annotate(asserted)
                    self.assertEqual(changed, auto_assert_lines.annotate(CONFIG, FILE, self.annotate(text)))
                self.assertEqual(changed.count(b'RECON_SIMILAR'), 2)
                self.assertIn(b'src/Game/Other.cpp [8/11] */', changed)
                self.assertIn(b'// BF2_r.exe line 55', changed)
                self.assertIn(b'// BF2_r.exe line 89', changed)
                self.assertEqual(changed, self.annotate(changed))
                self.assertEqual(changed.count(newline), text.count(newline))
                for i, line in enumerate(asserted.splitlines(True)):
                    if b'BF_ASSERT' in line or b'slot_' in line:
                        self.assertEqual(changed.splitlines(True)[i], line)

    def test_partial_marks_and_body_are_unchanged(self):
        partial = {SID: 'different'}
        data = auto_partial.mark(BODY.decode(), '33:10', SLOTS, partial).encode()
        changed = self.annotate(data)
        self.assertIn(b'RECON_SIMILAR 33:39785', changed)
        self.assertTrue(auto_partial.validate_marks(changed.decode(), '33:10', SLOTS, partial))
        for slot in SLOTS.values():
            start, end = [f'/* {tag}:{slot} */'.encode() for tag in ('recon', 'end')]
            self.assertEqual(data.partition(start)[2].partition(end)[0],
                             changed.partition(start)[2].partition(end)[0])

    def test_wrong_owner_comment_injection_and_unbound_slots_are_skipped(self):
        target, peer, label, common, total = PAIRS[SID]
        for pair in ((target.replace('MapInfo', 'Shadow'), peer, label, common, total),
                     (target, peer, '*/\n#error', common, total), (target, SID, label, common, total)):
            self.assertEqual(BODY, self.annotate(BODY, {SID: pair}))
        for data in (BODY+BODY, BODY.replace(b'/* recon:', b'/* other:'),
                     BODY.replace(b'void MapInfo', b'__FILE__ void MapInfo')):
            self.assertEqual(data, self.annotate(data, {SID: PAIRS[SID]}))

    def test_report_and_staged_changes_are_separate(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root)
        desc = dict(units={'33:10': dict(kind='source', source=FILE, bodies=SLOTS)})
        files = {FILE: BODY}
        mapping = root/'targets'/notes.auto_plan.PROGRAM/'build.json'
        mapping.parent.mkdir(parents=True)
        mapping.write_text(json.dumps(desc))
        with patch.object(notes, '_index', return_value=PAIRS):
            self.assertEqual(notes.report(config)['methods'], 2)
            path = root/notes.PATH
            self.assertIn('MapInfo::setFromDataBlock', path.read_text())
            self.assertFalse((root/FILE).exists())
            path.write_text('/* RECON_SIMILAR forged */')
            staged = notes.stage(config, files, desc)
            self.assertNotIn(b'forged', staged[FILE])
            self.assertEqual(staged[FILE].count(b'RECON_SIMILAR'), 2)
            self.assertEqual(files[FILE], BODY)
            unit = SimpleNamespace(config=config, program=notes.auto_plan.PROGRAM,
                                   item=dict(symbol=SID, prototype=PAIRS[SID][0]))
            self.assertIn('RECON_SIMILAR', notes.hint(unit, 1000))
            self.assertFalse(notes.hint(unit, 100))
        with patch.object(notes, '_index', side_effect=ReconError('stale')):
            self.assertEqual(notes.stage(config, files, desc), files)
            self.assertFalse(notes.hint(unit, 1000))
            notes.refresh(config)
