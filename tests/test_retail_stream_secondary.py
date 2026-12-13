"""Synthetic secondary prefixes. No game images or compiler are required."""
from dataclasses import replace
import unittest
from unittest.mock import patch

from match.pe import PE
from match_fixtures import u32
from recon import retail_stream_secondary as secondary
from test_match_pe import image, TABLE
from test_retail_stream_interface import fixture


def inputs(*, duplicate=False, writable=False):
    evidence, _ = fixture()
    table = evidence.describe('_ZTVN4dice3hfe2io5ProbeE')
    primary, group = table['groups']
    slots = secondary.interface(evidence, 'Probe')['slots']
    methods = [dict(slot, windows_rva=0x1060+i) for i, slot in enumerate(slots)]
    blob = image()
    if writable:
        blob[TABLE+36:TABLE+40] = u32(0xc0000040)
    group['slots'] = []
    targets = []
    for i, method in enumerate(methods):
        destination = method['windows_rva']
        blob[0x260+i] = 0xc3
        if i == 11:  # inherited flushWrite in both tables
            group['slots'].append(primary['slots'][i])
            targets.append(destination)
            continue
        original = evidence.program.function(method['name'])
        thunk = replace(original, name='_ZThn4_'+original.name[2:], value=0x1300+i, index=100+i)
        evidence.methods[thunk.value].append(thunk)
        group['slots'].append(evidence.slot(i, thunk.value))
        start = 0x1000+8*i
        op = ('83 e9 04', '83 c1 fc', '8d 49 fc')[i % 3]
        blob[0x200+8*i:0x208+8*i] = bytes.fromhex(op+' e9')+u32(destination-start-8)
        targets.append(start)
    fixups, tables = set(), []
    for rva in ([0x2280, 0x22c0] if duplicate else [0x2280]):
        tables.append((rva, targets.copy()))
        fixups.update(range(rva, rva+48, 4))
        pos = rva-0x2000+0x400
        blob[pos:pos+48] = b''.join(u32(0x400000+t) for t in targets)
    return evidence, table, blob, fixups, methods, tables


def assess(evidence, table, blob, fixups, methods, tables):
    with patch.object(evidence, 'describe', return_value=table):
        return secondary.check(evidence, 'Probe', PE(bytes(blob)), fixups, methods, tables)


class SecondaryTests(unittest.TestCase):
    def test_complete_prefix_and_inherited_direct_slot(self):
        row, = assess(*inputs())
        self.assertEqual(row['state'], 'agree', row)
        self.assertEqual((row['this_adjustment'], row['windows_table_rva']), (-4, 0x2280))
        self.assertEqual(row['adjusted_slots'], list(range(11)))
        self.assertEqual(row['direct_slots'], [11])

    def test_competing_or_missing_prefix(self):
        row, = assess(*inputs(duplicate=True))
        self.assertEqual((row['state'], row['matches']), ('unresolved', 2))
        self.assertNotIn('windows_table_rva', row)
        row, = assess(*inputs(writable=True))
        self.assertEqual((row['state'], row['matches']), ('unresolved', 0))

    def test_reject_wrong_thunk_pointer_or_adjustment(self):
        for change in ('register', 'delta', 'jump', 'target', 'cycle', 'relocation', 'missing', 'direct', 'unbound'):
            with self.subTest(change=change):
                items = inputs()
                _, _, blob, fixups, methods, tables = items
                if change in ('register', 'delta', 'jump', 'target'):
                    blob[0x200+dict(register=1, delta=2, jump=3, target=4)[change]] ^= 1
                elif change == 'cycle':
                    methods[0]['windows_rva'] = 0x1000
                    blob[0x204:0x208] = u32(-8)
                elif change == 'relocation':
                    fixups.add(0x1007)
                elif change == 'missing':
                    fixups.remove(0x2284)
                elif change == 'direct':
                    methods[11]['windows_rva'] -= 1
                else:
                    blob[0x680] ^= 1
                row, = assess(*items)
                self.assertEqual(row['state'], 'unresolved')

    def test_reject_unsupported_linux_evidence(self):
        for change in ('aliased', 'wrong_target', 'adjustment', 'short', 'projection'):
            with self.subTest(change=change):
                items = inputs()
                slots = items[1]['groups'][1]['slots']
                targets = slots[0]['targets']
                if change == 'aliased':
                    targets.append(targets[0])
                elif change == 'wrong_target':
                    targets[0]['target_name'] = slots[1]['targets'][0]['target_name']
                elif change == 'adjustment':
                    targets[0]['this_adjustment'] = -8
                elif change == 'short':
                    slots.pop()
                else:
                    items[4][1]['linux_slot'] = 0
                row, = assess(*items)
                self.assertEqual(row['state'], 'unresolved')
