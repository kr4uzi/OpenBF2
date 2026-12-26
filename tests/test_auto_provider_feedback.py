"""A provider comparison can advise on a different symbol than its measured anchor."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from match import ELF
from match_fixtures import Writer
from recon import auto_plan, auto_provider_feedback as feedback, auto_repair
from recon.util import atomic_json
from test_auto_instruction_score import row


def binary(linked, *, binding=2, duplicate=False):
    image = Writer(2 if linked else 1)
    address = 0x9000 if linked else 0
    code = bytes.fromhex('b8 07 00 00 00 c3' if linked else 'b8 04 00 00 00 c3')
    image.section('.text', code+b'\xc3', flags=6, address=address)
    image.symbol('provider', address, len(code), binding=binding)
    if duplicate:
        image.symbol('provider', address, len(code), binding=binding)
    image.symbol('anchor', address+len(code), 1)
    return ELF(image.build())


class ProviderFeedback(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.cfg = SimpleNamespace(root=self.root)
        self.image = binary(True)
        self.profile = dict(program=auto_plan.PROGRAM, program_sha256=sha256(self.image.data).hexdigest())
        self.unit = '3:8'
        self.base = self.root/'cache/comparison'/auto_plan.PROGRAM/'objects/3-8/trial'
        self.base.mkdir(parents=True)
        self.blob = binary(False).data
        self.report = dict(object_sha256=sha256(self.blob).hexdigest(), source_sha256='a'*64, dependencies={},
                           state='exact', percentage=100, facts=['binding 3:1'])
        self.object = self.base/'unit.o'
        self.object.write_bytes(self.blob)
        atomic_json(self.base/'receipt.json', dict(sha256=self.report['object_sha256'],
                                                  source=self.report['source_sha256'], dependencies={}))
        self.record = dict(coverage=True, failure='', symbol_table=3, symbol_index=1, name='provider',
                           address=0x9000, size=6, listing=dict(instructions=[
                               row('mov $0x7,%eax', 'b8 07 00 00 00'), row('ret', 'c3', 5)]))
        self.db = Mock()
        self.open = self.enterContext(patch.object(feedback.disasm, 'open_index', return_value=self.db))
        self.read = self.enterContext(patch.object(feedback.disasm, 'read_function', return_value=self.record))
        self.dump = self.enterContext(patch.object(feedback.auto_instruction_input, '_dump', return_value=[
            dict(address=0, bytes=bytes.fromhex('b8 04 00 00 00'), section='.text', text='mov $0x4,%eax'),
            dict(address=5, bytes=b'\xc3', section='.text', text='ret')]))

    def differences(self, member='3:1'):
        return feedback.differences(self.cfg, self.profile, self.image, self.unit, member, self.report)

    def test_trial_uses_weak_member_in_fresh_object_even_with_exact_anchor(self):
        item = dict(unit=self.unit, symbol='3:2')
        plan = dict(pilot=[], remainder=[item], profile=self.profile)
        proposal = dict(kind='reference-family', type='specialist provider', members=['3:1'], changes={})
        before = {'3:2': dict(state='exact', percentage=100, facts=[], dependencies={})}
        after = {'3:2': self.report}
        unchanged = deepcopy(after)
        with (patch.object(auto_plan, 'folder', return_value=self.root),
              patch.object(auto_plan, 'measure', return_value=after)):
            result = auto_repair._check_edits(self.cfg, plan, self.image, dict(files={}, finished={}),
                                              before, 'key', item, proposal, SimpleNamespace(inputs={}), {})
        self.assertEqual('rejected', result['status'])
        self.assertFalse(result['content'])
        self.assertTrue(result['binding'])
        self.assertIn('constant: +0 mov $0x7,%eax -> +0 mov $0x4,%eax', result['instructions'])
        self.assertNotIn('percentage', result)
        self.assertNotIn('state', result)
        self.assertEqual(after, unchanged)
        self.read.assert_called_once_with(self.db, 'provider')
        self.db.close.assert_called_once()
        self.dump.assert_called_once_with(self.blob, '.text', 0, 6)

    def test_wrong_symbol_program_or_incomplete_listing_never_advises(self):
        for sid in ('3:2', '3:99', '3:-1', '3:01', 'bad'):
            self.assertIsNone(self.differences(sid))
        for changes in (dict(coverage=False), dict(name='other'), dict(symbol_index=2), dict(address=0),
                        dict(listing=dict(instructions=[row('ret', 'c3')]))):
            self.read.return_value = self.record | changes
            self.assertIsNone(self.differences())
        self.read.return_value = self.record
        self.open.return_value = None
        self.assertIsNone(self.differences())
        self.open.return_value = self.db
        self.profile['program_sha256'] = '0'*64
        self.assertIsNone(self.differences())
        for self.image in (binary(True, binding=1), binary(True, duplicate=True)):
            self.profile['program_sha256'] = sha256(self.image.data).hexdigest()
            self.assertIsNone(self.differences())
        self.dump.assert_not_called()

    def test_wrong_receipt_missing_object_or_incomplete_dump_never_advises(self):
        self.dump.return_value.pop()
        self.assertIsNone(self.differences())
        self.dump.assert_called_once()
        self.report['dependencies'] = {'extra': 'changed'}
        self.assertIsNone(self.differences())
        self.report['dependencies'] = {}
        self.object.write_bytes(self.blob+b'x')
        self.assertIsNone(self.differences())
        self.object.unlink()
        self.assertIsNone(self.differences())
        self.dump.assert_called_once()

    def test_later_immediate_mismatch_visible_even_after_a_relocated_reference(self):
        expected = [row('cmp 0x110,%edx', '3b 15 10 01 00 00', i*6,
                        inferred=['inferred constant: item']) for i in range(50)]
        actual = [row('cmp 0x0,%edx', '3b 15 00 00 00 00', inferred=['R_386_32: item'])]
        actual.extend(row('cmp $0x10,%edx', '81 fa 10 00 00 00', i*6) for i in range(1, 50))
        advice = feedback.auto_instruction_score.align(expected, actual)
        text = feedback._samples(expected, actual, advice)
        self.assertIn('reference to immediate: +6 cmp 0x110,%edx -> +6 cmp $0x10,%edx', text)
        self.assertLessEqual(len(text), 1280)
