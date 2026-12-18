"""Production object reuse with a synthetic compiler and independent output trees."""
from copy import deepcopy
from pathlib import Path
from unittest.mock import patch

from recon import auto, auto_incremental, auto_owners as owners, auto_plan, build, stream_units
from recon.config import ReconError
from test_auto_bootstrap import BootstrapFixture


class Incremental(BootstrapFixture):
    source, runtime = '5:6', '5:1'

    def setUp(self):
        super().setUp()
        self.enterContext(patch.object(owners, 'RUNTIME', self.runtime))
        self.desc = auto.read(auto_plan.folder(self.config)/'plan.json')['description']
        self.files = {'src/'+k: v.encode() for k, v in self.files.items()}
        self.files['src/sub/other'] = b''
        self.events = []
        self.config.production_counts = lambda *event: self.events.append(event)
        self.cache = auto_incremental.ProductionObjects()
        self.base = self.make('first', baseline=True)
        self.start = self.compiles

    def make(self, name, **opts):
        return self.cache.compile(self.config, self.root/name, self.files, self.desc, self.profile, **opts)

    def hits(self, *, baseline=False):
        return self.cache.reusable(self.files, self.desc, self.profile, baseline=baseline, force=())

    def test_hot_build_uses_private_bytes_and_writes_complete_manifest(self):
        Path(self.base[self.source]['object']).unlink()
        self.base[self.source]['dependencies'].clear()
        self.profile['unit_name'] = 'another.cpp'
        hot = self.make('again', baseline=True)
        self.assertEqual(self.compiles, self.start)
        self.assertEqual(self.events, [('baseline', 2, 0), ('baseline', 0, 2)])
        self.assertEqual(list(hot), [self.runtime, self.source])
        self.assertEqual([r['status'] for r in hot.values()], ['library', 'cached'])
        self.assertEqual(len(hot[self.source]['dependencies']), 2)
        self.assertEqual(Path(hot[self.source]['object']).read_bytes(), self.obj.data)
        self.assertEqual(auto.read(self.root/'again/manifest.json')['units'], list(hot.values()))

    def test_unrelated_file_only_invalidates_the_baseline(self):
        self.files['src/new.cpp'] = b'int x;'
        self.assertFalse(self.hits(baseline=True))
        self.assertEqual(self.hits(), set(self.base))
        self.make('proposal', force={self.source})
        self.assertEqual(self.events[-1], ('proposal', 1, 1))
        self.assertEqual(self.compiles, self.start+1)
        self.make('replacement', baseline=True)
        self.assertEqual(self.events[-1], ('baseline', 2, 0))

    def test_rebuilds_consumer_of_changed_header_or_source(self):
        for i, name in enumerate(('src/X.h', 'src/MemStream.cpp')):
            with patch.dict(self.files, {name: self.files[name]+b'\n'}):
                rows = self.make('changed'+str(i))
            self.assertEqual(rows[self.source]['status'], 'built')
            self.assertEqual(self.events[-1], ('proposal', 1, 1))
        self.assertEqual(self.compiles, self.start+2)
        del self.files['src/X.h']
        self.assertEqual(self.hits(), {self.runtime})

    def test_new_include_paths_and_shadowing(self):
        for path in ('src/new/other.h', 'src/thing.gch', 'src/new.pch'):
            with self.subTest(path=path), patch.dict(self.files, {path: b''}):
                self.assertFalse(self.hits())
        for path in ('src/sub/X.h', 'src/sub/x.H'):
            with self.subTest(path=path), patch.dict(self.files, {path: b''}):
                self.assertEqual(self.hits(), {self.runtime})
        self.cache.rows[self.source][0]['dependencies']['/kit/include/string'] = 'kit'
        self.files['src/string'] = b''
        self.assertEqual(self.hits(), {self.runtime})

    def test_volatile_tokens_in_unchanged_dependencies(self):
        for code in (b'__DATE__', b'__TI\\\nME__', b'__TI\\ \nME__', b'__TI\\\rME__',
                     b'__TIMESTAMP__', b'__has_include', b'a ## b'):
            with self.subTest(code=code):
                self.files['src/X.h'] = code
                self.cache.remember(self.base, self.files, self.desc, self.profile)
                self.assertEqual(self.hits(), {self.runtime})

    def test_mapping_settings_and_identity(self):
        with patch.dict(self.desc['units'][self.source], dict(bodies={})):
            self.assertEqual(self.hits(), {self.runtime})
        with patch.dict(self.desc['units'][self.source], dict(option_set='other')):
            self.assertEqual(self.hits(), {self.runtime})
        with patch.dict(self.profile, dict(fingerprint='different')):
            self.assertFalse(self.hits())
        with patch.object(build, 'kit_identity', return_value={}):
            with self.assertRaisesRegex(ReconError, 'compiler'):
                self.make('changed')
        with patch.object(stream_units, 'runtime_input', return_value='other'):
            with self.assertRaisesRegex(ReconError, 'runtime provider'):
                self.make('runtime')
        (self.root/'image').write_bytes(b'changed')
        with self.assertRaisesRegex(ReconError, 'original'):
            self.make('original')

    def test_corrupt_bytes_or_dependencies_fail_closed(self):
        rows = deepcopy(self.base)
        rows[self.source]['sha256'] = 'wrong'
        with self.assertRaisesRegex(ReconError, 'during capture'):
            self.cache.remember(rows, self.files, self.desc, self.profile)
        with patch.object(build, 'dependency_hashes', return_value={}):
            with self.assertRaisesRegex(ReconError, 'dependencies'):
                self.make('broken')
        self.cache.rows[self.source] = (self.cache.rows[self.source][0], b'bad')
        with self.assertRaisesRegex(ReconError, 'changed reused'):
            self.make('corrupt')
        self.assertEqual(len(self.events), 1)
