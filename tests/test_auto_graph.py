"""Only local synthetic graph records. Never run an analyzer."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_graph as graph, disasm, rea, rea_index
from recon.config import ReconError
from recon.util import atomic_json, digest, file_hash


class Graph(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root, original=lambda _: root/'image')
        (root/'image').write_bytes(b'image')
        self.db = root/'cache/disasm/listing'
        self.db.parent.mkdir(parents=True)
        self.db.write_bytes(b'listing')
        sha = file_hash(root/'image')
        self.profile = dict(program='sample', program_sha256=sha)
        atomic_json(disasm.index_path(self.config, 'sample'),
                    dict(database='cache/disasm/listing', sha256=sha, logic_version=disasm.LOGIC_VERSION,
                         symbols_logic_version=disasm.symbols.LOGIC_VERSION))
        self.item = dict(symbol='2:5', unit='2:1', prototype='A::f()', address=40, size=80)
        self.path = rea_index._path(self.config, self.profile, self.item)
        self.cache = rea.path(self.config, sha, '2:5')
        atomic_json(self.cache, dict(test=True))
        analysis = file_hash(self.cache)
        incoming = [dict(symbol=s, kind='call') for s in ('2:5', '2:8', '2:8')]
        outgoing = [dict(symbol='2:4', kind='call'), dict(symbol='2:4', kind='jump'),
                    dict(kind='call PLT', name='f'), dict(kind='jump PLT', name='f')]
        unresolved = [dict(kind='indirect call'), dict(kind='indirect jump'), dict(kind='call')]
        core = dict(symbol='2:5', unit='2:1', listing_sha256='a'*64,
                    incoming=incoming, outgoing=outgoing, unresolved=unresolved, accesses=[],
                    counts=dict(incoming=3, outgoing=4, unresolved=3, accesses=0))
        observed = dict(state='observed', program_sha256=sha, symbol='2:5', unit='2:1',
                        listing_sha256=core['listing_sha256'], cache_sha256=analysis)
        self.row = dict(core=core, pins=rea_index._pins(self.config, self.profile), item=digest(self.item),
                        analysis_sha256=analysis, pseudocode=observed)
        self.save()
        self.enterContext(patch.object(rea, 'collect', side_effect=AssertionError('analyzer invoked')))

    def save(self):
        atomic_json(self.path, dict(self.row, checksum=digest(self.row)))

    def read(self):
        return graph.signals(self.config, self.profile, [dict(self.item, rank=4), self.item])

    def test_direct_edges_are_discarded_on_truncation_or_missing_input(self):
        edges = {'old': set()}
        signals = graph.signals(self.config, self.profile, [self.item], direct=edges)
        self.assertEqual(edges, {'2:5': {'2:4'}})
        self.assertEqual(signals, self.read())
        core = self.row['core']
        core['counts']['outgoing'] = rea_index.LIMIT+1
        core['outgoing'] = [dict(symbol='2:4', kind='call')]*rea_index.LIMIT
        self.save()
        self.assertTrue(graph.signals(self.config, self.profile, [self.item], direct=edges)['2:5']['truncated'])
        self.assertFalse(edges)
        self.path.unlink()
        edges['old'] = set()
        self.assertFalse(graph.signals(self.config, self.profile, [self.item], direct=edges))
        self.assertFalse(edges)

    def test_neighbours_not_sites_or_self_and_late_cache_invalidation(self):
        before = self.path.read_bytes()
        with patch.object(rea_index, 'build', side_effect=AssertionError('rebuilt on read')):
            result = self.read()
            self.assertEqual(result, {'2:5': dict(callers=1, callees=2, indirect=2, unresolved=3,
                                                  accesses=0, ghidra=True, truncated=False)})
            self.assertNotIn(str(self.config.root), json.dumps(result))
            self.cache.write_bytes(b'changed')
            self.assertEqual(self.read(), {'2:5': dict(result['2:5'], ghidra=False)})
            self.assertEqual(self.path.read_bytes(), before)
            self.db.write_bytes(b'different')
            self.assertEqual(self.read(), {})

    def test_missing_changed_and_ambiguous_targets(self):
        other = dict(self.item, symbol='2:7')
        wrong = dict(self.item, size=20)
        self.assertEqual(graph.signals(self.config, self.profile, [other, self.item]), self.read())
        self.assertFalse(graph.signals(self.config, self.profile, [wrong]))
        self.assertFalse(graph.signals(self.config, self.profile, [wrong, self.item]))
        self.row['core']['symbol'] = '2:7'
        self.save()
        self.assertFalse(self.read())
        self.path.unlink()
        self.assertFalse(self.read())

    def test_corrupt_and_truncated_samples(self):
        core = self.row['core']
        core['counts']['unresolved'] = 130
        self.save()
        self.assertFalse(self.read())
        core['unresolved'] = [dict(kind='indirect call')]*rea_index.LIMIT
        self.save()
        result = self.read()['2:5']
        self.assertTrue(result['truncated'])
        self.assertEqual((result['indirect'], result['unresolved']), (rea_index.LIMIT, 130))
        atomic_json(self.path, dict(self.row, checksum='0'*64))
        self.assertEqual(self.read(), {})

    def test_fresh_prefix_costs_no_slots_and_missing_graphs_precede_hint_updates(self):
        self.row.update(revision=None, headers_sha256=digest({}))
        self.save()
        late = dict(self.item, symbol='2:9')
        with patch.object(rea_index, 'build', return_value=dict(indexed=1, reused=0)) as build:
            info = graph.prepare(self.config, self.profile, [self.item, late], limit=1)
            build.assert_called_once_with(self.config, self.profile, [late])
            self.assertEqual(info, dict(requested=2, indexed=2, selected=1, reused=1, deferred=0))
            build.reset_mock()
            info = graph.prepare(self.config, self.profile, [self.item], limit=1)
            build.assert_not_called()
            self.assertEqual((info['reused'], info['selected'], info['deferred']), (1, 0, 0))
            self.cache.write_bytes(b'changed')
            info = graph.prepare(self.config, self.profile, [self.item, late], limit=1)
            build.assert_called_once_with(self.config, self.profile, [late])
            self.assertEqual(info['deferred'], 1)
            build.reset_mock()
            graph.prepare(self.config, self.profile, [self.item], limit=1)
            build.assert_called_once_with(self.config, self.profile, [self.item])

    def test_refresh_on_changed_declarations_and_reject_moving_pins(self):
        self.row.update(revision=None, headers_sha256=digest({}))
        self.save()
        with patch.object(rea_index, 'build', return_value=dict(indexed=1)) as build:
            for field in ('revision', 'headers_sha256'):
                with patch.dict(self.row, {field: 'old'}):
                    self.save()
                graph.prepare(self.config, self.profile, [self.item])
                build.assert_called_once_with(self.config, self.profile, [self.item])
                build.reset_mock()
            with patch.object(rea_index, '_pins', side_effect=[self.row['pins'], {}]):
                info = graph.prepare(self.config, self.profile, [self.item])
            self.assertEqual((info['status'], info['deferred']), ('unavailable', 1))
            build.assert_not_called()

    def test_explicit_preparation_is_bounded_and_deduplicates(self):
        items = [self.item, dict(self.item, decoration=True), dict(self.item, symbol='2:7')]
        with patch.object(rea_index, 'build', return_value=dict(indexed=1, reused=1)) as build:
            for bound in (-1, True, 1025):
                with self.assertRaises(ReconError):
                    graph.prepare(self.config, self.profile, items, limit=bound)
            empty = graph.prepare(self.config, self.profile, items, limit=0)
            self.assertEqual(empty['deferred'], 2)
            build.assert_not_called()
            result = graph.prepare(self.config, self.profile, items, limit=1)
            self.assertEqual(result, dict(requested=2, selected=1, deferred=1, indexed=1, reused=1))
            build.assert_called_once_with(self.config, self.profile, [self.item])
