"""Line hints require a unique marked procedure and verified original diagnostics."""
import unittest
from unittest.mock import patch
from types import SimpleNamespace

from recon import auto_assert_lines as lines, auto_serialization as serial
from recon.config import ReconError


FILE = serial.MAP
BODY = b'''namespace dice { namespace hfe {
void MapInfo::setFromDataBlock(const void* data, unsigned int size)
/* recon:slot_33_39785 */ {
    BF_ASSERT(bs.getErrorStatus() == io::BSNoError);
} /* end:slot_33_39785 */
void MapInfo::updateNetBuffer()
/* recon:slot_33_26823 */ {
    BF_ASSERT(bs.getErrorStatus() == io::BSNoError);
} /* end:slot_33_26823 */
} }
'''
ROWS = {(FILE, 'setFromDataBlock', '33:39785'): [(lines.serial.STATUS, 55)],
        (FILE, 'updateNetBuffer', '33:26823'): [(lines.serial.STATUS, 89)]}
CONFIG = SimpleNamespace(original_folder=lambda key: None)


class Comments(unittest.TestCase):
    def annotate(self, data, path=FILE):
        with patch.object(lines, '_records', return_value=ROWS):
            return lines.annotate(CONFIG, path, data)

    def test_same_expression_in_two_functions_preserves_line_endings_and_slots(self):
        for body in (BODY, BODY.replace(b'\n', b'\r\n')):
            result = self.annotate(body)
            self.assertEqual(result.count(b'\n'), body.count(b'\n'))
            expected = body.replace(b'BSNoError);', b'BSNoError); // BF2_r.exe line 55', 1)
            expected = expected.replace(b'BSNoError);\r', b'BSNoError); // BF2_r.exe line 89\r')
            expected = expected.replace(b'BSNoError);\n', b'BSNoError); // BF2_r.exe line 89\n')
            self.assertEqual(result, expected)
            with patch.object(lines, '_records') as read:
                self.assertEqual(lines.edits(CONFIG, {FILE: result}), {})
                read.assert_not_called()

    def test_ambiguous_or_unrelated_calls_never_get_a_line(self):
        one = BODY.split(b'void MapInfo::updateNetBuffer')[0]+b'}}\n'
        call = b'BF_ASSERT(bs.getErrorStatus() == io::BSNoError);'
        for data in (one+one, one.replace(b'39785', b'39786'), one.replace(b'const void*', b'void*'),
                     one.replace(b'MapInfo::', b'Another::'), one.replace(b'hfe', b'other'),
                     one.replace(call, call+b' // user comment'), one.replace(call, b'// '+call),
                     one.replace(call, call+b'\n    '+call), one.replace(b' == ', b' != '),
                     one.replace(call, b'#if ENABLED\n'+call+b'\n#endif'),
                     one.replace(call, b'/*\n'+call+b'\n*/')):
            with self.subTest(data=data):
                self.assertEqual(self.annotate(data), data)
        self.assertEqual(self.annotate(one, serial.CLIENT), one)

    def test_unavailable_evidence_leaves_source_alone(self):
        for error in (ReconError('wrong image'), OSError('missing'), ValueError('bad diagnostic')):
            with patch.object(lines, '_image', side_effect=error):
                self.assertEqual(lines.edits(CONFIG, {FILE: BODY}), {})

    def test_original_stream_expression_translation_is_reviewed(self):
        row = dict(method='read', expression='mData && buffer != 0', kind=3, line=33, linux_symbol='33:13234')
        with patch.object(lines, '_image', return_value=None), \
                patch.object(lines.streams, 'verified', return_value=dict(sites=[row])):
            result = lines._records(CONFIG, {lines._STREAM})
            self.assertEqual(result[lines._STREAM, 'read', '33:13234'], [('m_buffer && dest != 0', 33)])
            row['expression'] = 'mData && buffer == 0'
            with self.assertRaises(ValueError):
                lines._records(CONFIG, {lines._STREAM})
