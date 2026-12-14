"""Exercise instruction boundaries and call correspondence on synthetic linked code."""
import struct
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.pe import PE
from recon import retail_calls as calls, retail_graph as graph
from test_match_pe import image


def program(raw):
    data = image()
    data[0x200:0x200+len(raw)] = raw
    return PE(data)


class TraceTests(unittest.TestCase):
    def test_branch_and_call_multiplicity_without_immediate_false_positive(self):
        # A call opcode in a constant, two reachable calls and two return arms.
        raw = bytes.fromhex('b8 e8 00 00 00 74 08 e8 34 00 00 00 c2 04 00 e8 2c 00 00 00 c2 04 00')
        body = calls.trace(program(raw), 0x1000)
        self.assertEqual(body['calls'], [(0x1007, 0x1040), (0x100f, 0x1040)])
        self.assertEqual(body['returns'], [(0x100c, 4), (0x1014, 4)])
        self.assertEqual(body['size'], len(raw))
        self.assertEqual(body['covered'], len(raw))

    def test_reject_overlaps_unsupported_flow_and_unexplained_gaps(self):
        for code in ('74 01 b8 90 90 90 90 c3', 'ff e0', 'eb fe', 'ea', 'eb 02 00 00 c3',
                     '74 03 c2 04 00 c3', 'e8 00 20 00 00 c3', 'eb fc', 'f3 90 c3'):
            with self.subTest(code=code), self.assertRaises(ValueError):
                calls.trace(program(bytes.fromhex(code)), 0x1000)
        for end in (b'\x8b', b'\xe8', b'\xe8\x21', b'\x8b\x04', b'\x0f'):
            with self.assertRaises(ValueError):
                calls.trace(program(bytes(128-len(end))+end), 0x1080-len(end))

    def test_reachable_padding_and_address_lengths(self):
        raw = bytes.fromhex('8b 84 24 04 00 00 00 f3 a5 3a c0 eb 03 8d 49 00 c3')
        result = calls.trace(program(raw), 0x1000)
        self.assertEqual((result['padding'], result['covered']), ([(0x100d, 3)], 14))

    def test_switch_checks_bounds_relocations_and_distinct_targets(self):
        data = bytearray(96)
        data[:12] = bytes.fromhex('83 f8 03 77 07 ff 24 85 40 10 40 00')
        data[12:17] = b'\xc3'*5
        struct.pack_into('<4I', data, 64, *range(0x40100d, 0x401011))
        relocations = {0x1008, 0x1040, 0x1044, 0x1048, 0x104c}
        row = calls.trace(program(data), 0x1000, relocations)
        self.assertEqual(row['switches'][0]['cases'], list(range(0x100d, 0x1011)))
        for field in relocations:
            with self.assertRaises(ValueError):
                calls.trace(program(data), 0x1000, relocations-{field})
        for pos, byte in ((64, 14), (2, 4), (4, 0)):
            other = data.copy()
            other[pos] = byte
            with self.assertRaises(ValueError):
                calls.trace(program(other), 0x1000, relocations)

    def test_indexed_calls_are_verified_against_image(self):
        raw = bytes.fromhex('e8 05 00 00 00 e9 07 00 00 00')
        fn = SimpleNamespace(name='name', kind=2, section=1, size=10, value=100, table=3, index=8)
        elf = SimpleNamespace(section=lambda n: SimpleNamespace(address=100), bytes=lambda *_: raw)
        data = [dict(offset=i, bytes=raw[i:i+5].hex()) for i in (0, 5)]
        record = dict(coverage=True, symbol_table=3, symbol_index=8, address=100, size=10,
                      listing=dict(instructions=data, inside_instruction_jumps=[]))
        with patch.object(calls.disasm, 'read_function', return_value=record):
            self.assertEqual(calls.linux_calls(elf, True, fn), [(100, 110), (105, 117)])
            for field, value in (('coverage', False), ('symbol_index', 4), ('size', 5)):
                with patch.dict(record, {field: value}), self.assertRaises(ValueError):
                    calls.linux_calls(elf, True, fn)
            for change in (dict(offset=6), dict(bytes='c3')):
                with patch.dict(data[1], change), self.assertRaises(ValueError):
                    calls.linux_calls(elf, True, fn)
            data.pop()
            with self.assertRaises(ValueError):
                calls.linux_calls(elf, True, fn)


def method(address, width):
    return dict(state='unique', candidates=[dict(address=address, symbol='3:4')], stack_bytes=width)


class AssociationTests(unittest.TestCase):
    def test_compare_per_caller_multiplicities_not_physical_order(self):
        rows = [dict(linux=[(1, 21), (2, 22)], windows=[(3, 6000), (4, 5)]),
                dict(linux=[(6, 21), (7, 21)], windows=[(8, 5), (9, 5), (10, 6000)])]
        found = graph.associate(rows, dict(first=method(21, 4), second=method(22, 4)),
                                {i: dict(rva=i, stack_bytes=4) for i in (5, 6000)})
        self.assertEqual(found['first']['body']['rva'], 5)
        self.assertEqual(found['second']['state'], 'unresolved')

    def test_many_to_one_and_one_to_many_remain_ambiguous(self):
        callers = [dict(linux=[(1, 20), (2, 21)], windows=[(3, 5), (4, 9000)])]
        methods = dict(first=method(20, 4), second=method(21, 4))
        bodies = {i: dict(rva=i, stack_bytes=4) for i in (5, 9000)}
        for subset in (bodies, {5: bodies[5]}):
            result = graph.associate(callers, methods, subset)
            self.assertTrue(all(x['state'] == 'ambiguous' and 'body' not in x for x in result.values()))
        bodies[9000]['stack_bytes'] = methods['second']['stack_bytes'] = 8
        result = graph.associate(callers, methods, bodies)
        self.assertEqual(result['second']['body']['rva'], 9000)
        self.assertEqual(result['first']['body']['rva'], 5)

    def test_callee_needs_corresponding_interior_site_or_shared_tally(self):
        bodies = {i: dict(rva=i, size=20, calls=[]) for i in (100, 200, 300)}
        methods = {r: dict(method=r) for r in ('issueVote', 'voteComplete', 'getVoteCount')}
        rows = {r: dict(candidates=[b], body=bodies[b], state='corroborated')
                for r, b in zip(methods, bodies)}
        graph._refine(None, None, rows, methods, bodies, None, {})
        self.assertEqual([rows[r]['state'] for r in methods], ['unresolved', 'unresolved', 'corroborated'])
        site = dict(site_rva=115, site_size=6)
        clock = dict(state='corroborated', windows=dict(sites=dict(issueVote=site)))
        graph._refine(None, None, rows, methods, bodies, None, clock)
        self.assertEqual(rows['issueVote']['state'], 'unresolved')
        site['site_size'] = 5
        bodies[300]['calls'] = bodies[200]['calls'] = [(301, 350)]
        graph._refine(None, None, rows, methods, bodies, None, clock)
        self.assertTrue(all(r['state'] == 'corroborated' for r in rows.values()))
