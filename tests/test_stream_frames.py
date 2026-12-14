"""Keep the frame diagnostic subordinate to the independent function and unit checks."""
from copy import deepcopy
from types import SimpleNamespace as Row
import unittest
from unittest.mock import patch

import stream_frames as frames


class FrameTests(unittest.TestCase):
    def test_control_audit_confines_variable_suffix_to_string_tables(self):
        def obj(first=b'abc123', second=None, *, body=b'code', name='.strtab', flags=0):
            label = b'_GLOBAL__N__path_test_source.cpp'
            text = label+first+b'3foo\0'+label+(second or first)+b'3bar\0'
            return Row(data=body+text, sections=[Row(kind=3, flags=flags, name=name,
                                                     offset=len(body), size=len(text))])

        original, fresh = obj(), obj(b'Zz0405')
        saved = fresh.data
        self.assertIsNone(frames.control_difference(original, original, '/path/test-source.cpp'))
        self.assertEqual(frames.control_difference(original, fresh, '/path/test-source.cpp'),
                         dict(anonymous_namespace_labels=2))
        self.assertEqual(fresh.data, saved)
        for bad in (obj(body=b'edit'), obj(second=b'DIFFER'), obj(name='.text', first=b'Zz0405'),
                    obj(b'ABC000', flags=2), obj(b'ABC!00'), obj(body=b'longer')):
            with self.assertRaises(ValueError):
                frames.control_difference(original, bad, '/path/test-source.cpp')
        with self.assertRaises(ValueError):
            frames.control_difference(original, fresh, '/another.cpp')

    def test_reservation_requires_a_known_entry_and_complete_operand(self):
        for code, value in [('55 89 e5 8b 45 0c 5d 8b 40 08 c3', 0),
                            ('55 31 c0 89 e5 83 ec 18', 24),
                            ('55 89 e5 81 ec 48 01 00 00', 328),
                            ('55 31 c0 89 e5 81 ec 78 01 00 00', 376)]:
            with self.subTest(code=code):
                raw = bytes.fromhex(code)
                self.assertEqual(frames.reservation(raw), value)
                for bad in (raw[:-1], raw[1:], b'\x90'+raw):
                    with self.assertRaises(ValueError):
                        frames.reservation(bad)
        for invalid in ('83 ec fc', '81 ec ff ff ff ff', '83 ec 02', '83 c4 18'):
            with self.assertRaises(ValueError):
                frames.reservation(bytes.fromhex('55 89 e5 '+invalid))

    def test_site_mapping_is_bijective_and_predicates_must_agree(self):
        rows = [dict(method=name, linux_symbol='1:'+str(i), kind=3, expression=expression)
                for i, (name, expression) in enumerate([
                    ('read', 'mData && buffer != 0'), ('write', 'mData && buffer != 0'),
                    ('beginRead', 'mData && buffer != 0'), ('beginWrite', 'mData && buffer != 0'),
                    ('setMaxSize', '!mData'), ('endRead', 'result != 0'), ('endWrite', 'result != 0')])]
        evidence = dict(linux_sha256='image', sites=rows)
        frames.check_sites(evidence, 'image')
        with self.assertRaises(ValueError):
            frames.check_sites(evidence, 'changed')
        for change in (dict(kind=6), dict(method='endWrite'), dict(linux_symbol='1:1'),
                       dict(expression='mData || buffer != 0'), dict(expression='result != 0')):
            bad = deepcopy(evidence)
            bad['sites'][0].update(change)
            with self.subTest(change=change), self.assertRaises(ValueError):
                frames.check_sites(bad, 'image')

    def test_equal_reservations_do_not_award_a_match(self):
        name = '_ZN4dice3hfe2io9MemStream4readEPvj'
        symbol = Row(table=1, index=7, address=0, value=0, size=6, binding=1, section=1)
        image = Row(function=lambda _: symbol, bytes=lambda *_: bytes.fromhex('55 89 e5 83 ec 18'))
        facts = dict(functions={'1:7': dict(state='unverified', pending='binding', name=name)},
                     binding_conflicts=[])
        site = dict(linux_symbol='1:7', method='read', linux_frame=24)
        result = dict(state='unverified', percentage=100.0)
        counts = dict(code_bytes=6, exact=0)
        with patch.object(frames.calibration, 'score', return_value=(counts, {'1:7': result})):
            report = frames.observations(image, image, '1:1', facts, [site])
            self.assertEqual(report['counts']['exact'], 0)
            self.assertEqual(report['methods']['read']['state'], 'unverified')
            result.update(state='exact')
            with self.assertRaisesRegex(ValueError, 'disagree'):
                frames.observations(image, image, '1:1', facts, [site])
            with self.assertRaisesRegex(ValueError, 'different original'):
                frames.observations(image, image, '1:1', facts, [dict(site, method='write')])
            counts.update(code_bytes=5)
            with self.assertRaisesRegex(ValueError, 'overlapping'):
                frames.observations(image, image, '1:1', facts, [site])
