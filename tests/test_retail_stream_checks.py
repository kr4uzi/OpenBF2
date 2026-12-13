"""ELF definitions and PE entry points for withheld stream capability tests."""
import unittest

from match.elf import ELF
from match.pe import PE
from match_fixtures import Writer
from recon.retail_stream_checks import check
from test_match_pe import image


READ = '55 89 e5 8b 45 08 5d 8b 50 0c 85 d2 0f 95 c0 0f b6 c0 c3'
WRITE = '55 89 e5 8b 45 08 5d 8b 48 10 85 c9 0f 95 c0 0f b6 c0 c3'
PE_READ, PE_WRITE = '33 c0 39 41 0c 0f 95 c0 c3', '83 79 10 00 0f 95 c0 c3'


def fixture(linux=(READ, WRITE), windows=(PE_READ, PE_WRITE)):
    writer, code, blob = Writer(2), bytearray(128), image()
    methods = [dict(linux_slot=i, windows_slot=i, name='unused', windows_rva=0) for i in range(12)]
    for i, suffix in enumerate(('7canReadEv', '8canWriteEv')):
        name = '_ZN7Fixture'+suffix
        raw, target = bytes.fromhex(linux[i]), bytes.fromhex(windows[i])
        start = i*64
        code[start:start+len(raw)] = raw
        writer.symbol(name, 0x3000+start, len(raw))
        blob[0x200+start:0x200+start+len(target)] = target
        methods[9+i].update(name=name, windows_rva=0x1000+start)
    writer.section('.text', bytes(code), flags=6, address=0x3000)
    return ELF(writer.build()), PE(bytes(blob)), set(), methods


class CapabilityTests(unittest.TestCase):
    def test_only_two_slots_with_distinct_nonzero_fields(self):
        rows = check(*fixture())
        self.assertEqual([(r['windows_slot'], r['state']) for r in rows], [(9, 'agree'), (10, 'agree')])
        self.assertEqual([r['linux']['offset'] for r in rows], [12, 16])
        swapped = check(*fixture(windows=(PE_WRITE, PE_READ)))
        self.assertEqual([r['state'] for r in swapped], ['unresolved']*2)

    def test_boolean_constants_and_contradictions(self):
        rows = check(*fixture(('55 31 c0 89 e5 5d c3', '55 89 e5 b8 01 00 00 00 5d c3'),
                              ('32 c0 c3', '33 c0 c3')))
        self.assertEqual(rows[0]['state'], 'agree')
        self.assertEqual(rows[1]['state'], 'different')
        self.assertEqual(rows[1]['linux'], dict(kind='constant', value=True))

    def test_delegation_tracks_receivers_and_virtual_slot(self):
        body = '55 89 e5 8b 45 08 8b 40 18 89 45 08 8b 10 5d ff 62 '
        rows = check(*fixture((body+'24', body+'28'), ('8b 49 18 8b 01 ff 60 24', '8b 49 18 8b 11 ff 62 24')))
        self.assertEqual(rows[0]['state'], 'agree')
        self.assertEqual(rows[0]['windows'], dict(kind='delegate', offset=24, slot=9))
        self.assertEqual(rows[1]['state'], 'unresolved')
        wrong = check(*fixture((body+'24', WRITE), ('8b 41 18 8b 01 ff 60 24', PE_WRITE)))
        self.assertEqual(wrong[0]['state'], 'unresolved')

    def test_reject_unknown_registers_partial_paths_or_wrong_width(self):
        for linux, windows in ((READ+' 90', PE_READ), (READ.replace('85 d2', '85 c9'), PE_READ),
                               (READ, PE_READ[:-2]), (READ, PE_READ.replace('39', '38')),
                               (READ, PE_READ.replace('33 c0', '33 d2')), (READ, 'b0 ff c3')):
            with self.subTest(linux=linux, windows=windows):
                rows = check(*fixture((linux, WRITE), (windows, PE_WRITE)))
                self.assertEqual([r['state'] for r in rows], ['unresolved', 'agree'])
                self.assertTrue(rows[0]['reason'])

    def test_review_recognizes_framed_delegation_and_mismatched_slots(self):
        body = ('55 89 e5 81 ec 48 01 00 00 8b 45 08 8b 40 10 8b 10 89 04 24 '
                'ff 52 24 89 ec 5d 0f b6 c0 c3')
        win = ('8b 49 10 8b 01 ff 60 24', '8b 49 10 8b 01 ff 60 28')
        args = fixture((body, body), win)
        self.assertEqual([r['state'] for r in check(*args)], ['unresolved']*2)
        self.assertEqual([r['state'] for r in check(*args, review=True)], ['agree', 'different'])
        for old, new in [('48 01', '00 00'), ('89 04 24', '89 14 24')]:
            bad = fixture((body.replace(old, new), body), win)
            self.assertEqual(check(*bad, review=True)[0]['state'], 'unresolved')

    def test_reject_fixup_overlap_invalid_target_and_mislabeled_slot(self):
        elf, pe, _, methods = fixture()
        for field in (0xffd, 0x1000, 0x1008):
            with self.subTest(field=field):
                self.assertEqual(check(elf, pe, {field}, methods)[0]['state'], 'unresolved')
        methods[9]['windows_rva'] = 0x2000
        methods[10]['name'] = methods[9]['name']
        self.assertEqual([r['state'] for r in check(elf, pe, set(), methods)], ['unresolved']*2)

    def test_partial_duplicate_or_unmapped_slots(self):
        elf, pe, fixups, methods = fixture()
        for changed in (methods[:9]+methods[10:], methods+[methods[9]],
                        [dict(methods[0], linux_slot=9)]+methods[1:]):
            self.assertEqual(check(elf, pe, fixups, changed)[0]['state'], 'unresolved')
        del methods[9]['windows_rva']
        methods[10]['name'] = '_ZN7Unknown8canWriteEv'
        self.assertEqual([r['state'] for r in check(elf, pe, fixups, methods)], ['unresolved']*2)
