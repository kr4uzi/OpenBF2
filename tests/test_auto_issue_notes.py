"""Synthetic compiler receipts and an interrupted automatic packet."""
import json
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_issue_notes as notes, comparison, workers
from recon.util import file_hash
from test_loop import LoopFixture, answer


def receipt(header, digest):
    path = '/checkout/'+header
    return dict(dependencies={path: dict(path=path, sha256=digest), '/usr/include/a.h': 'kit'})


class Notes(unittest.TestCase):
    def setUp(self):
        self.item = dict(symbol='3:14')
        self.note = dict(issue='a'*64, provider='3:8', unit='3:1', header='src/Core/X.h', sha256='b'*64)
        self.row = receipt(self.note['header'], self.note['sha256'])
        self.config = SimpleNamespace(issue_notes={'3:14': [self.note]})

    def test_header_bound_to_key_path_and_digest(self):
        self.assertEqual(notes.verified([self.note], self.row), [self.note])
        for row in ({}, dict(dependencies=[]), receipt('src/Other.h', 'b'*64),
                    receipt(self.note['header'], 'c'*64),
                    dict(dependencies={'/checkout/src/Core/X.h': 'kit'}),
                    dict(dependencies={'/checkout/src/Core/X.h': dict(path='/checkout/X.h', sha256='b'*64)})):
            self.assertEqual(notes.verified([self.note], row), [])

    def test_rejects_extra_text_invalid_ids_hashes_and_paths_even_with_stamps(self):
        for edit in (dict(issue='x'*64), dict(provider='3:0'), dict(unit='3:4\ntext'),
                     dict(unit=None), dict(provider='3:４'), dict(sha256='a'*63),
                     dict(previous_sha256='bad'), dict(message='raw worker text')):
            self.assertEqual(notes.verified([dict(self.note, **edit)], self.row), [])
        for name in ('src/../X.h', '/src/X.h', 'src//X.h', 'src/./X.h', 'state/X.h',
                     'src/X.cpp', 'src/X\n.h', 'src/X\\Y.h', 'src/'+'a'*161+'.h'):
            self.assertEqual(notes.verified([dict(self.note, header=name)], receipt(name, 'b'*64)), [])

    def test_previous_version_requires_its_own_receipt(self):
        self.note['previous_sha256'] = 'c'*64
        prior = receipt(self.note['header'], 'c'*64)
        self.assertIn('same compiled header', notes.hints(self.config, self.item, self.row))
        section = notes.hints(self.config, self.item, prior)
        self.assertIn('verified in provider only', section)
        self.assertIn('c'*12, section)
        self.assertIn('b'*12, section)
        self.assertEqual(notes.hints(self.config, self.item, receipt(self.note['header'], 'd'*64)), '')

    def test_optional_single_recipient_and_bounded_metadata(self):
        self.assertEqual(notes.hints(SimpleNamespace(), self.item, self.row), '')
        self.assertEqual(notes.hints(self.config, dict(symbol='3:15'), self.row), '')
        entries = self.config.issue_notes['3:14']
        entries.extend([None, self.note, dict(self.note, message='untrusted')])
        entries.extend(dict(self.note, provider=f'3:{i}') for i in range(20, 80))
        section = notes.hints(self.config, self.item, self.row)
        self.assertEqual(section.count('provider '), 3)
        self.assertIn('provider 3:21', section)
        self.assertNotIn('untrusted', section)
        self.assertLess(len(section.encode()), 1100)


class Recovery(LoopFixture):
    def test_changed_notes_do_not_refresh_saved_packet(self):
        item = dict(symbol=self.task['symbol'])
        header, sha = 'src/types.h', file_hash(self.header)
        note = dict(issue='a'*64, provider='3:8', unit='3:1', header=header, sha256=sha)
        self.config.issue_notes = {item['symbol']: [note]}
        candidate = SimpleNamespace(config=self.config, profile=self.profile, item=item,
                                    source='src/unit.cpp', body=self.source.read_bytes,
                                    plan={}, before=receipt(header, sha), original=None)
        with (patch.object(comparison.Unit, 'cross_context', create=True,
                           side_effect=lambda: auto.Candidate.cross_context(candidate)),
              patch('recon.auto_evidence.worker_links', return_value=''),
              patch('recon.auto_type_plan.hints', return_value=''),
              patch.object(workers, 'create_job', side_effect=SystemExit),
              self.assertRaises(SystemExit)):
            self.solve(pilot=True)
        self.config.issue_notes.clear()
        self.sender.responses = [answer('{ return first(7); }')]
        with patch.object(comparison.Unit, 'cross_context', create=True, side_effect=AssertionError):
            self.solve(pilot=True)
        packet = json.loads(self.sender.calls[0][0].data)['messages'][1]['content']
        self.assertIn('provider 3:8 unit 3:1 src/types.h', packet)
