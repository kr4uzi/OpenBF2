"""The advisory index is private, optional, versioned and independent of match credit."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import (__main__ as cli, auto_evidence as hints, auto_schedule as schedule, correspondence,
                   editor_index, rea)
from recon.config import ReconError
from recon.util import atomic_json, digest, file_hash


class Evidence(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root, local={}, original=lambda _: root/'program')
        self.config.original(None).write_bytes(b'original')
        self.sha = file_hash(root/'program')
        self.profile = dict(program=hints.PROGRAM, program_sha256=self.sha)
        self.pins = dict(images={hints.PROGRAM: self.sha, 'client': 'b'*64, 'game_r.exe': 'c'*64})
        self.item = dict(unit='3:1', symbol='3:9', address=100, size=8, prototype='int T::get()')
        self.entry = dict(confidence='high', ambiguity=[], basis=['unique slot'],
                          linux=dict(self.item, program=hints.PROGRAM, sha256=self.sha),
                          retail=dict(program='client', rva=20, sha256='b'*64),
                          editor=dict(program='game_r.exe', rva=32, sha256='c'*64))
        self.index = dict(summary=dict(editor=1), images=[dict(kind='editor', name='game_r.exe',
                          assertions=[dict(path='Game/T.cpp', line=65, expression='a != 0'),
                                      dict(path='Game/T.cpp', line=72, expression='unrelated')])])
        self.pin_inputs = hints._pins
        self.read = self.enterContext(patch.object(hints, '_pins', return_value=self.pins))
        self.build = self.enterContext(patch.object(editor_index, 'build', return_value=self.index))
        self.join = self.enterContext(patch.object(correspondence, 'build', return_value={'3:9': [self.entry]}))
        self.types = self.enterContext(patch.object(hints, '_types', return_value={}))

    def test_pins_checksum_and_missing_inputs(self):
        self.assertEqual(hints.current(self.config, self.profile), {})
        doc = hints.build_index(self.config)
        self.assertEqual(hints.current(self.config, self.profile), doc)
        self.assertEqual(hints.current(self.config, dict(self.profile, program_sha256='x')), {})
        self.read.return_value = dict(self.pins, source_lock='other')
        self.assertFalse(hints.current(self.config, self.profile))
        self.read.return_value = self.pins
        atomic_json(self.config.root/hints.HINTS, dict(doc, links={}, checksum=digest(doc)))
        self.assertFalse(hints.current(self.config, self.profile))
        atomic_json(self.config.root/hints.HINTS, dict(doc, checksum=digest(doc)))
        atomic_json(self.config.root/hints.INDEX, {})
        self.assertFalse(hints.current(self.config, self.profile))
        self.assertFalse((self.config.root/'src').exists())
        self.assertFalse((self.config.root/'results').exists())

    def test_listing_replacement_invalidates_identity_even_with_unchanged_manifest(self):
        root = self.config.root
        database = root/'cache/disasm/listing.sqlite'
        atomic_json(database, {'example': 'one'})
        atomic_json(root/'targets'/hints.PROGRAM/'disasm.json', dict(database='cache/disasm/listing.sqlite'))
        for program in (hints.PROGRAM, 'bf2-client', 'bf2-w32ded'):
            atomic_json(root/'targets'/program/'identify.json', dict(sha256=self.sha))
        atomic_json(root/'targets/sources/editor.lock', {})
        self.config.data = dict(sources=dict(editor=dict(output='cache/originals/editor')))
        with patch.object(hints.extract, 'read_lock', return_value={}), \
                patch.object(hints.editor_units, 'read', return_value={}):
            first = self.pin_inputs(self.config)
            atomic_json(database, {'example': 'two'})
            second = self.pin_inputs(self.config)
        self.assertEqual(first['listing'], second['listing'])
        self.assertNotEqual(first['database'], second['database'])

    def test_changed_inputs_cannot_replace_cache(self):
        hints.build_index(self.config)
        path = self.config.root/hints.HINTS
        before = file_hash(path)
        self.read.side_effect = [self.pins, {}]
        with self.assertRaisesRegex(ReconError, 'changed inputs'):
            hints.build_index(self.config)
        self.assertEqual(file_hash(path), before)

    def test_cold_automatic_pass_is_optional_and_new_types_do_not_reindex_windows(self):
        self.assertEqual(hints.ensure(self.config), {})
        self.build.assert_not_called()
        self.config.local = dict(sources=dict(editor=dict(path='configured')))
        first = hints.ensure(self.config)
        self.assertEqual(first['associations'], {'high': 1})
        self.assertEqual(hints.ensure(self.config), first)
        self.types.assert_called_once()
        path = rea.path(self.config, self.sha, '3:9')
        atomic_json(path, {})
        self.types.return_value = {'3:9': dict(item=self.item, cache_sha256=file_hash(path),
                                               program_sha256=self.sha, counts=dict(calls=1))}
        self.assertEqual(hints.ensure(self.config)['procedures'], 1)
        self.build.assert_called_once()
        doc = hints.current(self.config, self.profile)
        self.assertTrue(hints.strength(self.config, doc, self.item)['type_evidence'])
        atomic_json(path, dict(changed=True))
        self.assertFalse(hints.strength(self.config, doc, self.item)['type_evidence'])
        self.read.side_effect = ReconError('missing inputs')
        self.assertEqual(hints.ensure(self.config)['status'], 'unavailable')

    def test_advisory_confidence_requires_consistent_locations_and_owned_identity(self):
        doc = hints.build_index(self.config)
        def confidence(item=None):
            return hints.strength(self.config, doc, item or self.item)['correspondence']
        self.assertEqual(confidence(), 'high')
        for field in self.item:
            self.assertIsNone(confidence(dict(self.item, **{field: 'different'})))
        for side in ('linux', 'editor', 'retail'):
            original = self.entry[side]['sha256']
            self.entry[side]['sha256'] = 'wrong'
            self.assertIsNone(confidence())
            self.entry[side]['sha256'] = original
        self.entry['ambiguity'] = ['shared']
        self.assertIsNone(confidence())
        self.entry.update(ambiguity=[], confidence='low')
        self.assertIsNone(confidence())
        self.entry.update(confidence='medium')
        self.assertEqual(confidence(), 'medium')
        rows = doc['links']['3:9']
        rows.append(dict(self.entry, retail=dict(self.entry['retail'], rva=22)))
        self.assertIsNone(confidence())
        rows[-1] = self.entry
        self.assertEqual(hints.draft_support(self.config, doc, dict(remainder=[self.item])),
                         dict(correspondence='medium', linked=1))
        self.entry['linux']['unit'] = None
        self.assertFalse(hints.links(doc, self.item))

    def test_worker_section_bounded_and_source_specific(self):
        self.entry['basis'] = ['untrusted ``` text']
        hints.build_index(self.config)
        args = self.config, self.profile, self.item, 'src/Game/T.cpp', b'{ return a!=0; }'
        text = hints.worker_links(*args)
        self.assertIn('game_r.exe', text)
        self.assertIn('````json', text)
        self.assertIn('file_only', text)
        self.assertNotIn('unrelated', text)
        self.assertNotIn('file_only', hints.worker_links(*args[:3], 'src/Other/T.cpp', args[-1]))
        self.assertEqual(hints.worker_links(*args, limit=20), '')

    def test_header_cost_dominates_confidence_then_type_evidence(self):
        base = dict(symbol='3:9', unresolved=1, headers=2, size=10, calls=1)
        high = dict(base, correspondence='high', calls=4)
        medium = dict(base, correspondence='medium')
        typed = dict(base, type_evidence=True)
        easier = dict(base, unresolved=0)
        self.assertEqual(sorted([base, high, typed, medium, easier], key=schedule.rank),
                         [easier, high, medium, typed, base])
        doc = hints.build_index(self.config)
        policy = SimpleNamespace(config=self.config, evidence=doc, live={})
        plan = dict(units={'3:1': 'src/Test.cpp'}, files={'src/Test.cpp': 'sha'})
        self.assertLess(schedule.draft_priority(dict(plan, remainder=[self.item]), '3:1', policy),
                        schedule.draft_priority(plan, '3:1', policy))

    def test_cli_reports_unresolved_without_running_workers(self):
        with patch.object(cli, 'Config', return_value=self.config), patch.object(cli, 'print') as out:
            self.assertEqual(cli.main(['auto', 'evidence', '--symbol', '3:4']), 0)
            self.assertIn('"links": []', out.call_args.args[0])
            for bad in (['--limit', '1'], ['--apply'], ['--symbol', '../bad']):
                self.assertEqual(cli.main(['auto', 'evidence', *bad]), 2)
        self.build.assert_called_once()
