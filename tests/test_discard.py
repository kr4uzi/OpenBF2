"""Only replaying the original and both matching objects can settle the consumer."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
import unittest

from discard_fixtures import (ADDRESS, CONSUMER, LITERAL, PROVIDER, TAIL_CONSUMER,
                              TAIL_PROVIDER, fixture)
from match import ELF, Unusable
from match.all import measure
from match.ownership import check_boundaries
from match.unit import compare_unit


def pair(fault='', *, tail=False):
    program, provider, consumer = map(ELF, fixture(fault, tail=tail))
    objects = {TAIL_PROVIDER: provider, TAIL_CONSUMER: consumer} if tail else {PROVIDER: provider, CONSUMER: consumer}
    if fault == 'ambiguous':
        objects = {PROVIDER: provider, CONSUMER+1: consumer}
    reports = [compare_unit(program, obj, file_record=i)[0] for i, obj in objects.items()]
    return program, objects, reports


class JointDiscard(unittest.TestCase):
    def test_no_span_or_credit_for_the_unselected_copy(self):
        p, objects, reports = pair()
        saved = deepcopy(reports)
        self.assertEqual([r['state'] for r in reports], ['complete', 'incomplete'])
        self.assertEqual(reports[1]['counts']['unverified'], 1)
        joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
        self.assertEqual((code, joint['state']), (0, 'closed'), joint)
        self.assertEqual(joint['reports'], [])
        proof, = joint['discarded']
        self.assertEqual((proof['unit'], proof['owner']), ([4, CONSUMER], [4, PROVIDER]))
        self.assertEqual((proof['size'], proof['kept_size']), (10, 3))
        self.assertEqual(proof['references'], [dict(symbol=[4, 4], offset=1)])
        self.assertEqual(proof['owner_sha256'], reports[0]['object_sha256'])
        self.assertEqual(proof['object_sha256'], reports[1]['object_sha256'])
        self.assertEqual(proof['literal']['sha256'], sha256(LITERAL).hexdigest())
        self.assertEqual(proof['literal']['relocations'], [4])
        self.assertNotIn('address', proof['literal'])
        self.assertEqual(proof['literal']['provider']['address'], ADDRESS)
        self.assertEqual(proof['literal']['provider']['references'], [dict(symbol=[4, 2], offset=1)])
        self.assertEqual(proof['extents'], [])
        kept, = joint['weak_symbols']
        self.assertEqual(kept['definitions'], [dict(unit=[4, PROVIDER], state='exact'),
                                                dict(unit=[4, CONSUMER], state='different')])
        self.assertEqual(saved, reports)
        self.assertEqual(compare_unit(p, objects[CONSUMER], file_record=CONSUMER), (saved[1], 1))
        self.assertEqual(check_boundaries(p, reports[::-1], objects=objects)[0]['discarded'], [proof])

    def test_reports_and_stale_or_absent_inputs_cannot_grant_a_proof(self):
        p, objects, reports = pair()
        for docs, supplied in ((reports, None), (reports[1:], {CONSUMER: objects[CONSUMER]})):
            joint, code = check_boundaries(p, docs, objects=supplied)
            self.assertEqual((code, joint['discarded']), (1, []))
        for index in range(2):
            stale = deepcopy(reports)
            stale[index]['discarded'] = [{'unit': [4, CONSUMER]}]
            joint, code = check_boundaries(p, stale, objects=objects)
            self.assertEqual((code, joint['discarded']), (1, []))
            self.assertTrue(any(r['reason'] == 'stale report' for r in joint['reports']))
        with self.assertRaisesRegex(Unusable, 'digest'):
            check_boundaries(p, reports, objects=pair('provider')[1])

    def test_require_the_correct_weak_copy_and_the_same_complete_verified_string(self):
        for fault in ('provider', 'string', 'extra', 'alias', 'flags', 'alignment', 'renamed',
                      'relative', 'interior', 'named', 'code alias', 'code alignment', 'extra bytes',
                      'early', 'caller', 'redirect', 'hidden', 'provider suffix', 'duplicate section',
                      'duplicate atom', 'section call', 'ambiguous'):
            with self.subTest(fault=fault):
                p, objects, reports = pair(fault)
                joint, code = check_boundaries(p, reports, objects=objects)
                self.assertEqual((code, joint['discarded']), (1, []), joint)

    def test_extent_exclusion_is_independent_and_does_not_own_the_global(self):
        p, objects, reports = pair(tail=True)
        joint, code = check_boundaries(p, reports, objects=objects, all_units=True)
        self.assertEqual(code, 1)
        proof, = joint['discarded']
        extent, = proof['extents']
        self.assertEqual(extent['symbol']['name'], 'orphan')
        self.assertEqual(extent['exclusion']['size'], 6)
        self.assertIn(extent['symbol'], [r['symbol'] for r in joint['coverage'] if 'symbol' in r])
        for fault in ('zero separator', 'tail name'):
            p, objects, reports = pair(fault, tail=True)
            self.assertFalse(check_boundaries(p, reports, objects=objects)[0]['discarded'])

    def test_ledger_counts_the_linked_helper_once_and_requires_both_objects(self):
        p, objects, _ = pair()
        with tempfile.TemporaryDirectory() as temp:
            manifest = []
            for i, obj in objects.items():
                path = Path(temp)/str(i)
                path.write_bytes(obj.data)
                manifest.append(dict(unit='4:'+str(i), kind='source', status='built', object=str(path),
                                     sha256=sha256(obj.data).hexdigest()))
            result = measure(p, manifest)
            alone = measure(p, manifest[1:])
        self.assertEqual((result['units_complete'], result['functions_exact'], result['code_bytes_exact']),
                         (2, 3, 15))
        self.assertEqual([r['failing_checks'] for r in result['units']], ['[]', '[]'])
        helper, = [r for r in result['ledger'] if r['name'] == 'copy']
        self.assertEqual((helper['unit'], helper['size'], helper['state']), ('4:1', 3, 'exact'))
        self.assertEqual(alone['units_complete'], 0)
        self.assertEqual(alone['units'][1]['verdict'], 'unverified')
        self.assertFalse(alone['joint']['discarded'])
