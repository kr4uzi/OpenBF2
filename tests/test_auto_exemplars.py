"""Production exemplars require the current joint proof and checked function slots."""
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_exemplars as examples
from recon.util import digest, file_hash
import test_auto_published


class Exemplars(unittest.TestCase):
    def setUp(self):
        f = self.fixture = test_auto_published.PublishedTest()
        self.addCleanup(f.doCleanups)
        f.setUp()
        self.sha = f.profile['program_sha256']
        self.enterContext(patch.object(examples.auto_serialization, 'PROGRAM_SHA', self.sha))
        symbols = {i: SimpleNamespace(table=33, index=i, kind=2, section=1, size=6,
                                      name='_ZN1A3getEv' if i == 10 else '') for i in range(10, 14)}
        self.image = SimpleNamespace(data=b'program', tables={33: symbols})
        self.read = self.enterContext(patch.object(examples.ELF, 'read', return_value=self.image))
        self.expected = (('33:10', '_ZN1A3getEv', 'src/A.cpp', '{ return 1; }'),
                         ('33:11', '', 'src/B.cpp', '{ return 1; }'))

    def lookup(self):
        return examples.candidates(self.fixture.config, self.sha)

    def test_exact_slots_only_and_cached_immutable_result(self):
        f = self.fixture
        f.partial()
        f.reseal()
        first = self.lookup()
        self.assertEqual(first, self.expected)
        self.assertIs(first, self.lookup())
        self.read.assert_called_once()
        self.assertEqual(examples.candidates(f.config, '0'*64), ())

    def test_live_source_dependency_original_and_receipt_changes_invalidate(self):
        f = self.fixture
        proof = f.store(f.proof)
        for path in (f.root/'src/A.cpp', f.root/'src/t.h', f.root/'original', proof, f.root/f.mapping):
            with self.subTest(path=path):
                self.assertEqual(self.lookup(), self.expected)
                data = path.read_bytes()
                path.write_bytes(data+b' ')
                self.assertEqual(self.lookup(), ())
                path.write_bytes(data)
        (f.root/'state').mkdir(exist_ok=True)
        (f.root/'state/journal.json').write_text('{}')
        self.assertEqual(self.lookup(), ())

    def test_unjudged_slot_cannot_supply_a_body(self):
        f = self.fixture
        after = f.proof['units'][0]['after']
        after['facts'].remove('checks function 33:10')
        after['facts_sha256'] = digest(after['facts'])
        f.store(f.proof)
        self.assertEqual(self.lookup(), ())

    def test_synthetic_frame_and_source_comments_do_not_enter_examples(self):
        f = self.fixture
        for row, body in zip(f.proof['units'], ('char unused[320]; return 1;', '/* ignored */ return 1;')):
            path = f.root/row['source']
            path.write_text(path.read_text().replace('return 1;', body))
            sha = file_hash(path)
            after = row['after']
            after['source_sha256'] = sha
            after['dependencies']['/checkout/'+row['source']]['sha256'] = sha
            group = 'outputs' if row['source'] in f.proof['outputs'] else 'before'
            f.proof[group][row['source']] = sha
        f.store(f.proof)
        result = self.lookup()
        self.assertEqual(len(result), 1)
        self.assertEqual(result[0][0], '33:11')
        self.assertNotIn('ignored', result[0][-1])

    def test_failed_or_changed_read_never_yields_advice(self):
        f = self.fixture
        f.store(f.proof)
        self.image.data = b'different'
        self.assertEqual(self.lookup(), ())
        self.image.data = b'program'
        with patch.object(examples, '_snapshot', side_effect=['old', 'changed']):
            self.assertEqual(self.lookup(), ())
