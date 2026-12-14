"""Fixed-setting declaration checks with a synthetic parent, no builds."""
from hashlib import sha256
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import prepare_tinyxml_game as game


class TinyXMLGameTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.enterContext(patch.object(game.study, 'ROOT', self.root))
        self.source = Path('cache/implicit.json')
        self.parent = dict(axes={'options': [['-O2'], ['-O3']]}, macros=[], options=['-falign-functions=16'],
                           probes=[], pins={'a.cpp': 'a'*64}, units={'1:2': 'a.cpp'},
                           library=dict(identity='uncertain', coverage='subset', functions=205,
                                        assumptions='default RTTI and exception settings'))
        data = json.dumps(self.parent).encode()
        game.study.publish(self.source, data)
        self.prepare = self.enterContext(patch.object(game.study, 'prepare', return_value=self.source))
        self.enterContext(patch.object(game, 'IMPLICIT_SHA256', sha256(data).hexdigest()))

    def test_exactly_one_setting_same_corpus(self):
        out = self.root/game.prepare()
        self.prepare.assert_called_once_with(implicit=True)
        doc = json.loads(out.read_bytes())
        self.assertEqual(json.loads((self.root/self.source).read_bytes()), self.parent)
        for key in ('pins', 'units', 'probes'):
            self.assertEqual(doc[key], self.parent[key])
        for key in ('identity', 'coverage', 'functions'):
            self.assertEqual(doc['library'][key], self.parent['library'][key])
        self.assertIn('exceptions disabled', doc['library']['assumptions'])
        self.assertEqual(doc['axes'], {})
        self.assertEqual(doc['macros'], ['DEDICATED=1'])
        self.assertEqual(doc['options'], ['-fno-pic', '-fno-omit-frame-pointer', '-fno-strict-aliasing',
                                          '-march=i686', '-fno-exceptions', '-O2'])
        self.assertEqual(self.root/game.prepare(), out)

    def test_refuse_parent_drift_or_replacing_local_results(self):
        (self.root/self.source).write_bytes(b'{}')
        with self.assertRaisesRegex(ValueError, 'digest mismatch'):
            game.prepare()
        self.assertFalse((self.root/game.OUTPUT).exists())
        (self.root/self.source).write_text(json.dumps(self.parent))
        game.study.publish(game.OUTPUT, b'keep')
        with self.assertRaisesRegex(ValueError, 'different local file'):
            game.prepare()
        self.assertEqual((self.root/game.OUTPUT).read_bytes(), b'keep')
