import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import Mock

from recon import auto_source_quality as quality, loop
from recon.config import ReconError


class SourceQuality(unittest.TestCase):
    def test_padding_is_not_a_source_correction(self):
        for body in ('char dummy[320]; return x;', 'char x[336]; (void)x; return it->second;',
                     'unsigned char tmp[64]; static_cast<void>(tmp);',
                     'if (0) { char buf[320]; buf[0] = 0; return (float)buf[0]; }',
                     'if ((false)) { use(); }', 'if (0x0) return 1;'):
            with self.subTest(body=body), self.assertRaises(ReconError):
                quality.check('{ '+body+' }')

    def test_scoped_use_and_marked_owners(self):
        quality.marked(b'class A { char a[32]; }; /* recon:s */ { char v[8]; send(v); } /* end:s */')
        quality.check('{ const char* s="if (0)"; /* char unused[320]; */ BF_ASSERT(it != files.end()); }')
        with self.assertRaises(ReconError):
            quality.marked(b'/* recon:s */ { { char v[8]; } v(); } /* end:s */')

    def test_before_compilation(self):
        with TemporaryDirectory() as tmp:
            unit = SimpleNamespace(body=Mock())
            comparison = loop.Comparison.__new__(loop.Comparison)
            comparison.base, comparison.unit, comparison.context = Path(tmp), unit, 'sample'
            result = comparison.evaluate(b'{char pad[320];return x;}')
            self.assertEqual(result['state'], 'refused')
            self.assertIn('unused local array', result['diagnostics'])
            unit.body.assert_not_called()
