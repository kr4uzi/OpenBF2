"""Preparation safety with synthetic blobs. No compiler or originals required."""
from hashlib import sha256
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import prepare_tinyxml as study


class PreparationTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.enterContext(patch.object(study, 'ROOT', self.root))

    def test_publish_preserves_files_and_refuses_links(self):
        path = Path('cache/fixture')
        study.publish(path, b'original')
        study.publish(path, b'original')
        with self.assertRaisesRegex(ValueError, 'different local file'):
            study.publish(path, b'changed')
        self.assertEqual((self.root/path).read_bytes(), b'original')
        (self.root/'alias').symlink_to('cache')
        (self.root/'dangling').symlink_to('missing')
        for name in ('alias/fixture', 'dangling', '../escape'):
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'linked path'):
                study.publish(name, b'original')

    def test_snapshot_checks_each_generation_before_publishing(self):
        name = 'fixture.cpp'
        pin = lambda data: sha256(data).hexdigest()
        doc = dict(pins={name: pin(b'base')}, units={'1:2': name}, library=dict(identity='uncertain'))
        base = json.dumps(doc).encode()
        study.publish(study.BASE, base)
        study.publish(study.PATCH, b'api')
        study.publish(study.IMPLICIT_PATCH, b'implicit')
        self.enterContext(patch.multiple(study, BASE_SHA256=pin(base), PATCH_SHA256=pin(b'api'),
                                         EDITED={name: pin(b'api')}, IMPLICIT_SHA256=pin(b'implicit'),
                                         IMPLICIT_EDITS={name: pin(b'implicit')}))
        # Each synthetic patch replaces the file. A missed intermediate
        # check could allow the second patch to hide the wrong first output.
        commands = self.enterContext(patch.object(study, 'subprocess'))
        commands.check_output.return_value = b'base'
        commands.run.side_effect = lambda _, **kw: Path(kw['cwd'], name).write_bytes(kw['input'])
        with patch.object(study, 'EDITED', {name: pin(b'wrong')}):
            with self.assertRaisesRegex(ValueError, 'digest mismatch'):
                study.prepare(implicit=True)
        self.assertFalse((self.root/'cache').exists())
        original = self.root/study.prepare()
        before = original.read_bytes()
        revised = self.root/study.prepare(implicit=True)
        self.assertEqual(original.read_bytes(), before)
        generated = json.loads(revised.read_bytes())
        self.assertEqual(generated['library']['patches'], [study.PATCH, study.IMPLICIT_PATCH])
        self.assertEqual(generated['library']['identity'], 'uncertain')
        self.assertEqual((self.root/generated['units']['1:2']).read_bytes(), b'implicit')
        for path, expected in generated['pins'].items():
            self.assertEqual(pin((self.root/path).read_bytes()), expected)
        (self.root/study.IMPLICIT_PATCH).write_bytes(b'changed')
        with self.assertRaisesRegex(ValueError, 'digest mismatch'):
            study.prepare(implicit=True)
