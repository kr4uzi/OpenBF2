"""Ensure independent observations cannot promote a method into a production match."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.coff import COFF
from match.pe import PE
from match.windows import compare
from recon import retail
from recon.__main__ import parser
from recon.util import file_hash
from test_match_coff import obj, symbol
from test_match_pe import image


def declaration(name='timeRemaining'):
    return dict(method=name, state='unique', candidates=[dict(symbol='3:5')],
                owner='dice::hfe::Vote', stack_bytes=0)


def association(start=0x1000):
    return dict(state='corroborated', body=dict(rva=start, size=4, stack_bytes=0), linux_symbol='3:5')


def evidence(role='timeRemaining', address=0x1000):
    return dict(state='corroborated', windows=dict(sites={role: dict(site_rva=address, site_size=4)}),
                linux=dict(sites={role: dict(symbol='3:5')}))


class RetailTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.exe = self.root/'fixture'
        self.exe.write_bytes(image())
        self.config = SimpleNamespace(root=self.root, original=lambda program: self.exe)
        self.folder = self.root/'targets'/retail.PROGRAM
        self.folder.mkdir(parents=True)
        self.sha = file_hash(self.exe)

    def test_original_is_pinned(self):
        record = self.folder/'identify.json'
        record.write_text(json.dumps(dict(sha256=self.sha)))
        pe, sha = retail._original(self.config, retail.PROGRAM, PE)
        self.assertEqual((pe.data, sha), (image(), self.sha))
        self.exe.write_bytes(image()+b'x')
        with self.assertRaisesRegex(ValueError, 'identification'):
            retail._original(self.config, retail.PROGRAM, PE)

    def test_wrappers_agree_or_conflict_and_interior_is_not_an_entry(self):
        for role in ('issueVote', 'timeRemaining'):
            methods, clock = dict(f=declaration(role)), evidence(role)
            same = retail._evidence(methods, dict(f=association()), clock)['f']
            self.assertEqual((same['state'], len(same['sources'])), ('corroborated', 2))
            other = retail._evidence(methods, dict(f=association(0x1001)), clock)['f']
            self.assertEqual(other['state'], 'conflict')
            independent = retail._evidence(methods, {}, clock)['f']
            self.assertEqual(independent['state'], 'unresolved' if role == 'issueVote' else 'corroborated')
            tie = retail._evidence(methods, dict(f=dict(state='ambiguous')), clock)['f']
            self.assertEqual(tie['state'], 'ambiguous')

    def test_exclude_wrong_symbols_return_widths_and_all_overlapping_spans(self):
        methods = {name: declaration() for name in 'abcde'}
        claims = {name: association(0x1000+3*i) for i, name in enumerate(methods)}
        claims['d']['linux_symbol'] = '3:2'
        claims['e']['body']['stack_bytes'] = 4
        rows = retail._evidence(methods, claims, dict(state='unresolved'))
        self.assertTrue(all(r['state'] == 'conflict' for r in rows.values()))
        self.assertFalse(retail.ranges(dict(program_sha256=self.sha, methods=rows))['functions'])

    def test_discovery_is_independent_of_old_locations_and_exports_only_hints(self):
        args = parser().parse_args(['retail', retail.PROGRAM, '--check-hints'])
        self.assertTrue(args.check_hints)
        rows = retail._evidence(dict(f=declaration()), dict(f=association()), evidence())
        report = dict(program_sha256=self.sha, summary=dict(corroborated=1, conflicts=0),
                      declarations=dict(summary={}), methods=rows)
        for stage in ('event', 'clock', 'graph', 'matrix', 'buffer'):
            report[stage] = dict(state='corroborated')
        with patch.object(retail, 'discover', return_value=report):
            result = retail.run(self.config)
            self.assertNotIn('crosscheck', result)
            self.assertEqual(result['status'], 'provisional')
            path = self.root/result['ranges']
            data = path.read_bytes()
            changed = json.loads(data)
            changed['functions']['f']['size'] = 5
            (self.folder/'three-hints.json').write_text(json.dumps(changed))
            checked = retail.run(self.config, check_hints=True)
            self.assertEqual(checked['status'], 'conflict')
            self.assertEqual(checked['crosscheck']['different'], ['f'])
            self.assertEqual(checked['ranges'], result['ranges'])
            self.assertEqual(path.read_bytes(), data)
        candidate = COFF(obj(b'AAAA', symbol(b'f'), selection=1))
        (row,), status = compare(PE.read(self.exe), candidate, name='f', hints=data)
        self.assertEqual((status, row['percentage'], row['state']), (1, 100, 'unverified'))
        self.assertFalse(row['verified_boundary'])

    def test_reject_rebound_comparison(self):
        proposed = dict(program_sha256=self.sha, functions={})
        for prior in ([], {}, dict(version=1, program_sha256='0'*64, functions={}),
                      dict(version=1, program_sha256=self.sha, functions=dict(f=dict(rva=True, size=4)))):
            with self.assertRaises(ValueError):
                retail.crosscheck(proposed, prior)
        with self.assertRaises(ValueError):
            json.loads('{"a":1,"a":2}', object_pairs_hook=retail._unique)
