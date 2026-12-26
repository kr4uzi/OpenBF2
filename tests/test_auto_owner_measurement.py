"""One private analysis may validate many objects in the same production comparison."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from discard_fixtures import CONSUMER, PROVIDER, fixture
from match import ELF, Unusable, measurement, runtime
from recon import auto_owners as owners, auto_promote as promote, build
from recon.auto_owner_measurement import Measurement
from recon.config import ReconError
from test_match_runtime import fixture as startup


class OwnerChecks(unittest.TestCase):
    def setUp(self):
        folder = TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)

    def put(self, key, data):
        path = self.root/(key.replace(':', '-')+'.o')
        path.write_bytes(data)
        return dict(unit=key, object=str(path), sha256=sha256(data).hexdigest(),
                    kind='source', status='built')

    def test_batch_checks_use_one_layout_and_preserve_every_fact(self):
        raw, a, b = fixture()
        image = ELF(raw)
        rows = {'4:'+str(i): self.put('4:'+str(i), data) for i, data in ((PROVIDER, a), (CONSUMER, b))}
        records = {'4:1': dict(bodies={'4:2': 'a'}), '4:3': dict(bodies={'4:4': 'b'})}
        by_id = {build.record_key(s): s for s in image.symtab if s.kind == 2}
        expected = {k: promote._body_check(image, by_id, rows, k, v)[1] for k, v in records.items()}
        with patch.object(measurement, 'derive', wraps=measurement.derive) as derive:
            self.assertEqual(promote._body_checks(raw, rows, records), expected)
            self.assertEqual(derive.call_count, 1)
            self.assertEqual(promote._body_checks(raw, rows, records), expected)
            self.assertEqual(derive.call_count, 2)
        rows['4:3']['sha256'] = '0'*64
        with self.assertRaisesRegex(ReconError, 'wrong compared owner'):
            promote._body_checks(raw, rows, records)

    def test_runtime_cache_requires_the_same_original_and_provider_bytes(self):
        p, provider, consumer, index, _, owner = startup()
        unit, crt = (build.record_key(p.file_record(i)) for i in (owner, index))
        rows = {unit: self.put(unit, consumer.data), crt: self.put(crt, provider.data)}
        shared = Measurement(p)
        with patch.object(owners, 'RUNTIME', crt), \
                patch.object(runtime, '_provider_proof', wraps=runtime._provider_proof) as proof:
            one = owners.compare(p, rows, unit, {}, measurement=shared)[1]
            self.assertIn('runtime', one)
            self.assertEqual(owners.compare(p, rows, unit, {}, measurement=shared)[1], one)
            self.assertEqual(proof.call_count, 1)
            rows[crt] = self.put(crt, startup(definition=1)[1].data)
            self.assertNotIn('runtime', owners.compare(p, rows, unit, {}, measurement=shared)[1])
            self.assertEqual(proof.call_count, 2)
            with self.assertRaisesRegex(Unusable, 'another program'):
                owners.compare(ELF(p.data), rows, unit, {}, measurement=shared)

    def test_spare_cores_can_compare_more_owners_without_extra_compilers(self):
        from concurrent.futures.process import BrokenProcessPool
        config = SimpleNamespace(compile_workers=4)
        for cores, count, warm, processes in ((8, 24, False, 5), (8, 24, True, 4), (4, 24, False, 3),
                                              (8, 1, False, 2), (None, 24, False, 3)):
            with self.subTest(cores=cores, count=count, warm=warm), \
                    patch.object(promote.os, 'process_cpu_count', create=True, return_value=cores), \
                    patch('concurrent.futures.ProcessPoolExecutor', side_effect=BrokenProcessPool()) as pool:
                with self.assertRaisesRegex(ReconError, 'process failed'):
                    promote._measure_pair(config, None, [], {}, dict.fromkeys(range(count)), previous={} if warm else None)
                self.assertEqual(pool.call_args.args[0], processes)
