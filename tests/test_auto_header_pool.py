"""Synthetic compiler inputs only. No checkout state, host or compiler needed."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_header_pool as pool
from recon.config import ReconError
from recon.util import atomic_json, digest


def fixture(*sizes, relocation=False):
    obj = Writer(1)
    section = obj.section('.data', b''.join(map(u32, sizes)), align=4, flags=3)
    index = obj.symbol(pool.SIZES, 0, 4*len(sizes), kind=1, section=section)
    if relocation:
        obj.relocation(section, [(0, index, 1)])
    return obj.build()


class HeaderSurvey(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root, data=dict(reference=dict(commit='a'*40)))
        self.profile = dict(kit='example', program='bf2-linux-ia32', identity=dict(kit='example'),
                            spec=dict(compiler='cxx', kit='example', options=['-DDEDICATED=1'],
                                      includes=['src', 'include']))
        self.files = {'Sample.h': b'namespace ns { struct Example { int value; }; }\n'}
        self.receipt = self.root/pool.PATH

    def test_inventory_uses_pins_checks_closures_and_rejects_external_dependencies(self):
        files = self.files | {'User.h': b'#include "Sample.h"\n', 'Bad.h': b'#include "Unknown.h"\n',
                              'External/Other.h': b'int x;\n', 'Other.h': b'#include "External/Other.h"\n'}
        pinned = {'Sample.h': b'struct Replacement {};\n'}
        values, closures, skipped = pool.inventory(self.profile, files, pinned)
        self.assertEqual(values['Sample.h'], pinned['Sample.h'])
        self.assertEqual(closures, {'Sample.h': ['Sample.h'], 'User.h': ['Sample.h', 'User.h']})
        self.assertEqual(set(skipped), {'Bad.h', 'Other.h'})
        self.assertEqual(files['Sample.h'], self.files['Sample.h'])
        self.assertFalse(self.receipt.exists())

    def test_probe_binds_real_dependencies_and_reads_only_static_sizes(self):
        def compile_step(view, kit, command, work):
            self.assertEqual(command[:6], ['cxx', '-DDEDICATED=1', '-I', '/checkout/src', '-I', '/checkout/include'])
            self.assertIn('sizeof(::ns::Example)', (view.root/pool.UNIT).read_text())
            (work/'unit.d').write_text('unit.o: '+command[-3]+' /checkout/src/Sample.h /usr/include/sys.h')
            (work/'unit.o').write_bytes(fixture(4))
            return SimpleNamespace(returncode=0)

        files = self.files | {'Unused.h': b'// clipped'}
        with patch.object(pool.build, 'compile_step', side_effect=compile_step):
            row = pool.probe(self.config, self.profile, 'Sample.h', files)
        self.assertEqual(row['sizes'], {'ns::Example': 4})
        self.assertEqual(row['headers'], {'src/Sample.h': sha256(self.files['Sample.h']).hexdigest()})
        self.assertEqual(row['object_sha256'], sha256(fixture(4)).hexdigest())
        self.assertFalse((self.root/'src').exists())
        self.assertFalse(list((self.root/'cache/work').iterdir()))

    def test_failed_size_probe_can_retain_dependency_only(self):
        def compile_step(view, kit, command, work):
            if 'sizeof' in (view.root/pool.UNIT).read_text():
                return SimpleNamespace(returncode=1, stdout='invalid class')
            (work/'unit.d').write_text('unit.o: '+command[-3]+' /checkout/src/Sample.h')
            (work/'unit.o').write_bytes(fixture(99))
            return SimpleNamespace(returncode=0)

        with patch.object(pool.build, 'compile_step', side_effect=compile_step) as compiler:
            row = pool.probe(self.config, self.profile, 'Sample.h', self.files)
        self.assertEqual(compiler.call_count, 2)
        self.assertEqual(row['sizes'], {})
        self.assertEqual(row['size_failure'], 'invalid class')
        self.assertEqual(row['status'], 'compiled')

    def test_missing_source_dependency_and_infrastructure_errors_stop_the_run(self):
        def compile_step(view, kit, command, work):
            (work/'unit.d').write_text('unit.o: /checkout/src/Sample.h')
            return SimpleNamespace(returncode=0)

        with patch.object(pool.build, 'compile_step', side_effect=compile_step), self.assertRaises(ReconError):
            pool.probe(self.config, self.profile, 'Sample.h', self.files)
        failure = SimpleNamespace(returncode=255, stdout='host unavailable')
        with patch.object(pool.build, 'compile_step', return_value=failure) as compiler, self.assertRaises(ReconError):
            pool.probe(self.config, self.profile, 'Sample.h', self.files)
        compiler.assert_called_once()

    def test_malformed_sizes_and_ambiguous_classes_are_excluded(self):
        for obj in (fixture(0), fixture(4, 4), fixture(4, relocation=True)):
            with self.assertRaises(ReconError):
                pool._sizes(ELF(obj), ['Example'])
        self.assertEqual(pool._classes(self.files['Sample.h']*2), [])
        self.assertEqual(pool._classes(self.files['Sample.h']), ['ns::Example'])

    def test_receipts_reuse_only_matching_observations(self):
        row = dict(status='compiled', headers={'src/Sample.h': sha256(self.files['Sample.h']).hexdigest()},
                   object_sha256='a'*64, source_sha256='b'*64, sizes={'ns::Example': 4})
        self.enterContext(patch.object(pool, '_pins', return_value=(self.profile, {})))
        self.enterContext(patch.object(pool.type_inventory, 'headers', return_value=('a'*40, self.files)))
        self.enterContext(patch.object(pool.build, 'kit_identity', return_value=self.profile['identity']))
        compiler = self.enterContext(patch.object(pool, 'probe', return_value=row))
        self.enterContext(patch('builtins.print'))
        self.assertEqual(pool.run(self.config)['candidates'], 1)
        self.assertFalse(self.receipt.exists())
        compiler.assert_not_called()
        summary = pool.run(self.config, compile=True, limit=1)
        self.assertEqual(summary['headers'], 1)
        self.assertEqual(pool.observed(self.config, self.profile), row['headers'])
        name = '/checkout/src/Sample.h'
        deps = {name: dict(path=name, sha256=row['headers']['src/Sample.h'])}
        item = dict(prototype='ns::Example::flag()')
        self.assertIn('sizeof(ns::Example) = 4', pool.hints(self.config, self.profile, item, deps))
        self.assertFalse(pool.hints(self.config, self.profile, dict(prototype='ns::Examples::flag()'), deps))
        deps[name]['sha256'] = 'f'*64
        self.assertFalse(pool.hints(self.config, self.profile, item, deps))
        self.assertEqual(pool.run(self.config, compile=True), summary)
        compiler.assert_called_once()
        self.assertEqual(pool.observed(self.config, dict(self.profile, kit='changed')), {})
        doc = json.loads(self.receipt.read_bytes())
        doc['headers']['src/Sample.h'] = 'd'*64
        atomic_json(self.receipt, doc)
        self.assertEqual(pool.observed(self.config, self.profile), {})
        doc.pop('checksum')
        atomic_json(self.receipt, dict(doc, checksum=digest(doc)))
        self.assertEqual(pool.observed(self.config, self.profile), {})

    def test_bounded_resumes_pass_a_failed_header_and_reopen_changed_inputs(self):
        files = self.files | {'A.h': b'struct First {};\n'}
        self.enterContext(patch.object(pool, '_pins', return_value=(self.profile, {})))
        self.enterContext(patch.object(pool.type_inventory, 'headers', return_value=('a'*40, files)))
        self.enterContext(patch.object(pool.build, 'kit_identity', return_value=self.profile['identity']))
        compiler = self.enterContext(patch.object(pool, 'probe', return_value=dict(status='failed', reason='bad')))
        self.enterContext(patch('builtins.print'))
        for count in (1, 2, 2):
            self.assertEqual(pool.run(self.config, compile=True, limit=1)['attempted'], count)
            self.assertEqual(compiler.call_count, count)
        files['A.h'] = b'struct First {int x;};\n'
        pool.run(self.config, compile=True, limit=1)
        self.assertEqual([call.args[2] for call in compiler.call_args_list], ['A.h', 'Sample.h', 'A.h'])
        self.assertFalse(pool.observed(self.config, self.profile))

    def test_refuses_linked_receipt_and_unverified_kit(self):
        self.enterContext(patch.object(pool, '_pins', return_value=(self.profile, {})))
        self.enterContext(patch.object(pool.type_inventory, 'headers', return_value=('a'*40, self.files)))
        self.enterContext(patch.object(pool.build, 'kit_identity', return_value={}))
        self.enterContext(patch('builtins.print'))
        with self.assertRaisesRegex(ReconError, 'identity differs'):
            pool.run(self.config, compile=True)
        self.receipt.parent.mkdir(parents=True)
        self.receipt.symlink_to(self.root/'target.json')
        self.assertEqual(pool.observed(self.config, self.profile), {})
        with self.assertRaisesRegex(ReconError, 'linked'):
            pool.run(self.config, compile=True)
        self.assertFalse((self.root/'target.json').exists())

    def test_supervised_refresh_discards_stale_profile_and_prioritizes_shared_inputs(self):
        files = self.files | {'A.h': b'struct First {};\n', 'Unused.h': b'struct Other {};\n'}
        hashes = {'src/'+n: sha256(value).hexdigest() for n, value in files.items()}
        drafts = {'a': (dict(files={'src/A.h': hashes['src/A.h'], 'src/Sample.h': hashes['src/Sample.h']}), {}),
                  'b': (dict(files={'src/Sample.h': hashes['src/Sample.h'], 'src/Unused.h': '0'*64}), {})}
        self.enterContext(patch.object(pool, '_pins', return_value=(self.profile, {})))
        self.enterContext(patch.object(pool.type_inventory, 'headers', return_value=('a'*40, files)))
        self.enterContext(patch.object(pool.build, 'kit_identity', return_value=self.profile['identity']))

        def result(config, profile, name, inputs):
            return dict(status='compiled', headers={'src/'+name: hashes['src/'+name]},
                        object_sha256='1'*64, source_sha256='2'*64, sizes={})

        compiler = self.enterContext(patch.object(pool, 'probe', side_effect=result))
        with patch.object(pool.remote, 'pool', side_effect=AssertionError('nested pool')):
            self.assertEqual(pool.refresh(self.config, drafts, 1)['refreshed'], 1)
            self.assertEqual(list(pool.observed(self.config, self.profile)), ['src/Sample.h'])
            self.assertEqual(pool.refresh(self.config, drafts, 1)['refreshed'], 1)
            self.assertEqual(pool.refresh(self.config, drafts, 1)['refreshed'], 0)
            self.profile['judge_sha256'] = 'f'*64
            self.assertEqual(pool.observed(self.config, self.profile), {})
            self.assertEqual(pool.refresh(self.config, drafts, 1)['headers'], 1)
            self.assertEqual(list(pool.observed(self.config, self.profile)), ['src/Sample.h'])
        self.assertEqual([call.args[2] for call in compiler.call_args_list], ['Sample.h', 'A.h', 'Sample.h'])
