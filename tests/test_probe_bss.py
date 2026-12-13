"""Local storage proofs used by the calibration function gate."""
import unittest

from match import ELF
from match.function import Judge
from match.unit import ProbeJudge
from recon.calibration import score
from test_match_unit_data import data_pair


def pair(*, gap=False, alias=False, binding=0, visibility=0, wrong=False, shift=0):
    p, o, section = data_pair(bss=True, wrong=wrong)
    for obj, base in ((p, 0x4000), (o, 0)):
        obj.symbol('first', base, 4, kind=1, binding=0, section=section)
        if not gap:
            obj.symbol('second', base+4+(shift if obj is p else 0), 4, kind=1,
                       binding=binding, section=section, visibility=visibility if obj is p else 0)
    if alias:
        p.symbol('alias', 0x4000, 4, kind=1, binding=0, section=section)
    return ELF(p.build()), ELF(o.build())


class ProbeStorageTests(unittest.TestCase):
    def test_file_local_storage_with_complete_named_contribution(self):
        p, o = pair()
        self.assertEqual(Judge(p, o, 1).compare('read')['state'], 'unverified')
        judge = ProbeJudge(p, o, 1)
        result = judge.compare('read')
        self.assertEqual(result['state'], 'exact', result)
        self.assertEqual(judge.compare('read'), result)
        self.assertEqual(result['bss_evidence'][0]['extent'], 8)
        self.assertEqual(result['bss_evidence'][0]['name'], 'first')
        table = p.file_record(1).table
        unit = f'{table}:1'
        key = f'{table}:2'
        entry = dict(name='read', unit=unit, symbol=key, address=0x1000, size=6, binding='local')
        totals, checks = score({key: entry}, p, {unit: o})
        self.assertEqual(totals['exact_bytes'], 6)
        self.assertEqual(checks[key], result)

    def test_unproved_contribution_cannot_settle_reference(self):
        for mode in (dict(gap=True), dict(alias=True), dict(binding=1), dict(visibility=2), dict(shift=-1)):
            with self.subTest(**mode):
                p, o = pair(**mode)
                result = ProbeJudge(p, o, 1).compare('read')
                self.assertEqual(result['state'], 'unverified', result)
                self.assertNotIn('bss_evidence', result)

    def test_wrong_object_and_missing_scope_are_not_accepted(self):
        p, o = pair(wrong=True)
        self.assertEqual(ProbeJudge(p, o, 1).compare('read')['state'], 'different')
        self.assertNotEqual(ProbeJudge(p, o, 2).compare('read')['state'], 'exact')

    def test_anonymous_and_common_stay_unverified(self):
        for args in (dict(bss=True), dict(bss=True, common=True)):
            with self.subTest(**args):
                p, o, _ = data_pair(**args)
                judge = ProbeJudge(ELF(p.build()), ELF(o.build()), 1)
                self.assertEqual(judge.compare('read')['state'], 'unverified')
