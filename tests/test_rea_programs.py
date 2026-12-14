"""Offline checkpoint and program discovery fixtures. No analysis process is launched."""
from contextlib import redirect_stderr, redirect_stdout
import csv
from hashlib import sha256
import io
import json
from pathlib import Path
from types import SimpleNamespace
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from recon import inventory, rea, rea_programs
from recon.config import ReconError
from recon.util import atomic_json, file_hash
from test_inventory_symbols import elf_image, pe_image


def checksum(data):
    return sha256(data).hexdigest()


class Programs(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.targets = self.root/'targets'
        self.targets.mkdir()
        self.programs = {}
        self.pins = []
        self.locks = {}
        self.config = SimpleNamespace(
            root=self.root, data={'programs': self.programs, 'inventory': {'case_insensitive_roots': ['windows']}},
            original=self.original, original_folder=lambda name: self.root/name)
        self.query = self.enterContext(patch.object(rea, 'query', side_effect=self.prepare))
        self.logs = self.enterContext(redirect_stderr(io.StringIO()))
        self.stdout = self.enterContext(redirect_stdout(io.StringIO()))

    def original(self, program):
        spec = self.programs[program]
        path = self.root/spec['root']/spec['file']
        if not path.is_file():
            raise ReconError('missing')
        return path

    def add(self, name, data, *, root='linux_ia32', kind='reconstruct', pinned=True, filename=None):
        filename = filename or name
        path = self.root/root/filename
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        if kind != 'peer':
            self.programs[name] = dict(root=root, file=filename)
            if pinned:
                self.pins.append(dict(root=root, file=filename, size=len(data), sha256=checksum(data),
                    format='ELF' if root.startswith('linux') else 'PE', bits=64 if root == 'linux_amd64' else 32,
                    code_sections=1, resource_only='false', **{'class': kind}))
            with (self.targets/'inventory.csv').open('w', newline='') as stream:
                rows = csv.DictWriter(stream, fieldnames=inventory.FIELDS)
                rows.writeheader()
                rows.writerows(self.pins)
        if root == 'editor':
            self.locks[filename] = f'{filename}\t{len(data)}\t{checksum(data)}\n'
            lock = self.targets/'sources/editor.lock'
            lock.parent.mkdir(exist_ok=True)
            lock.write_text(''.join(sorted(self.locks.values())))
        return path

    def cache(self, sha):
        folder = self.root/'cache/analysis'/sha/('f'*64)
        folder.mkdir(parents=True, exist_ok=True)
        archive = folder/'program-abcd-0123.gzf'
        archive.write_bytes(b'fixture')
        marker = folder/'current.json'
        atomic_json(marker, dict(version=2, target_sha256=sha, base_profile_digest='1'*64,
                    source=dict(file=archive.name, sha256=file_hash(archive), kind='initial-analysis')))
        return marker, archive

    def prepare(self, config, path, sha, args):
        self.assertIs(config, self.config)
        self.assertEqual(file_hash(path), sha)
        self.assertEqual(args, ['list-procedures', str(path), '--filter-output',
                                'operation,subject,provider,evidence_id', '--no-retain'])
        self.cache(sha)
        return dict(operation='list_procedures', subject=dict(identity=dict(sha256=sha)),
                    provider=dict(id='ghidra'), evidence_id='ev_'+'a'*64)

    def states(self, **kwargs):
        return {r['program']: r['state'] for r in rea_programs.run(self.config, **kwargs)['rows']}

    def test_inventory_only_reference_group_and_digest_dedup(self):
        data = elf_image()
        self.add('first', data)
        self.add('alias', data, kind='calibration')
        self.add('wide', elf_image(bits=64), root='linux_amd64')
        self.add('editor', pe_image(), root='editor', filename='BF2Editor.exe')
        self.add('peer', pe_image(build=3090), root='editor', filename='Example_r.dll', kind='peer')
        report = rea_programs.run(self.config)
        self.assertEqual(report['attempted'], 0)
        self.assertEqual(report['distinct'], 4)
        self.assertEqual(report['counts'], dict(pending=4, duplicate=1))
        names = {r['program']: r['group'] for r in report['rows']}
        self.assertEqual(names, {'first': 'retail', 'wide': 'retail', 'alias': 'auxiliary', 'editor': 'editor',
                                 'editor-reference-example_r.dll': 'editor-reference'})
        self.assertNotIn(str(self.root), json.dumps(report))
        self.assertFalse((self.root/'cache').exists())
        self.query.assert_not_called()
        result = rea_programs.run(self.config, programs=['first', 'alias'], limit=2)
        self.assertEqual(result['attempted'], 1)
        self.assertEqual(result['rows'][1]['duplicate_of'], 'first')
        self.assertEqual(result['rows'][1]['result'], 'prepared')
        self.assertEqual(self.states(programs=['alias'], limit=1), dict(alias='cached'))
        self.assertEqual(self.query.call_count, 1)
        self.assertIn('Preparing Ghidra checkpoint first', self.logs.getvalue())
        self.assertIn('first prepared', self.logs.getvalue())
        self.assertEqual(self.stdout.getvalue(), '')

    def test_missing_unsupported_unpinned_or_changed(self):
        data = elf_image()
        self.add('missing', data).unlink()
        self.add('unsupported', b'not an executable')
        self.add('unlisted', data, pinned=False)
        self.add('changed', data).write_bytes(data[:-1]+b'Z')
        self.add('bad-report', data)
        atomic_json(self.targets/'bad-report/identify.json', dict(sha256='0'*64))
        self.add('different', pe_image(), root='editor', filename='BF2Editor.exe')
        (self.targets/'sources/editor.lock').write_text('BF2Editor.exe\t1\t'+'a'*64+'\n')
        self.assertEqual(self.states(limit=10), {'missing': 'missing', 'unsupported': 'unsupported',
            'unlisted': 'unpinned', 'changed': 'mismatch', 'bad-report': 'mismatch', 'different': 'mismatch'})
        self.query.assert_not_called()

    def test_fallback_only_when_missing_and_identically_pinned(self):
        data = elf_image()
        target = self.add('absent', data)
        target.unlink()
        other = self.root/'cache/originals/backup/copy'
        other.parent.mkdir(parents=True)
        other.write_bytes(data[:-1]+b'x')
        self.assertEqual(self.states(), {'absent': 'missing'})
        other.write_bytes(data)
        row, source = next(rea_programs.images(self.config))
        self.assertEqual((source, row['input'], row['state']), (other, 'cache', 'pending'))
        target.write_bytes(b'changed')
        self.assertEqual(self.states(), {'absent': 'mismatch'})

    def test_cache_requires_one_matching_target_and_archive(self):
        sha = checksum(elf_image())
        self.add('first', elf_image())
        self.assertIsNone(rea_programs.checkpoint(self.root, sha))
        for key, value in (('version', 1), ('base_profile_digest', 'x'), ('target_sha256', '0'*64)):
            marker, _ = self.cache(sha)
            atomic_json(marker, json.loads(marker.read_bytes()) | {key: value})
            with self.subTest(field=key), self.assertRaises(ReconError):
                rea_programs.checkpoint(self.root, sha)
        marker, archive = self.cache(sha)
        archive.write_bytes(b'changed')
        self.assertEqual(self.states(limit=1), {'first': 'invalid-cache'})
        archive.unlink()
        self.assertEqual(self.states(limit=1), {'first': 'invalid-cache'})
        archive.symlink_to(marker)
        self.assertEqual(self.states(limit=1), {'first': 'invalid-cache'})
        self.query.assert_not_called()

    def test_limit_resume_timeout_and_cancellation(self):
        data = elf_image()
        self.add('large', pe_image(), root='windows')
        self.add('small', data)
        self.query.side_effect = subprocess.TimeoutExpired('fixture', 1)
        self.assertEqual(self.states(limit=1), {'large': 'pending', 'small': 'failed'})
        self.query.side_effect = self.prepare
        self.assertEqual(self.states(limit=1), {'large': 'prepared', 'small': 'pending'})
        result = rea_programs.run(self.config, limit=1, cancel=lambda: True)
        self.assertEqual((result['attempted'], result['status']), (0, 'cancelled'))
        self.assertEqual(self.states(limit=1), {'large': 'cached', 'small': 'prepared'})
        self.assertEqual(self.query.call_count, 3)

    def test_failed_peer_never_inherits_a_different_checkpoint(self):
        self.add('main', elf_image())
        self.add('copy', elf_image())
        self.add('peer', pe_image(), root='editor', filename='Other_r.exe', kind='peer')
        self.cache(checksum(elf_image()))
        self.query.side_effect = None
        self.query.return_value = dict(operation='list_procedures', provider=dict(id='ghidra'),
            evidence_id='ev_'+'a'*64, subject=dict(identity=dict(sha256=checksum(elf_image()))))
        report = rea_programs.run(self.config, limit=2)
        self.assertEqual((report['attempted'], report['status']), (1, 'partial'))
        self.assertEqual(report['counts'], {'cached': 1, 'duplicate': 1, 'failed': 1})
        self.query.return_value['subject']['identity']['sha256'] = checksum(pe_image())
        self.assertEqual(self.states(limit=1)['editor-reference-other_r.exe'], 'failed')

    def test_isolate_errors_and_respect_explicit_order(self):
        self.add('first', elf_image())
        self.add('second', pe_image(), root='windows')

        def fail_then_succeed(config, path, sha, args):
            if path.name == 'second':
                raise ReconError('provider failed with private detail')
            return self.prepare(config, path, sha, args)

        self.query.side_effect = fail_then_succeed
        result = rea_programs.run(self.config, programs=['second', 'first'], limit=2)
        self.assertEqual([r['state'] for r in result['rows']], ['failed', 'prepared'])
        self.assertNotIn('private detail', json.dumps(result))
        with self.assertRaises(ReconError):
            self.states(programs=['unknown'])
        with self.assertRaises(ReconError):
            self.states(limit=-1)
