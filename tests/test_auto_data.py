"""Offline ELF consumers of unresolved, external storage."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from match import ELF
from match.unit import run_unit
from match_fixtures import Writer, u32
from recon import assessment, auto_data, auto_plan, build
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash


def pair(*, alias=False, addend=0, size=4):
    p, c = Writer(2), Writer(1)
    text = p.section('.text', b'\xa1'+u32(0x2004+addend)+b'\xc3', address=0x1000, flags=6)
    bss = p.section('.bss', kind=8, flags=3, address=0x2000, size=12, align=4)
    p.symbol('Consumer.cpp', binding=0, kind=4, section=0xfff1)
    p.symbol('f', 0x1000, 6, binding=0, section=text)
    for i, owner in enumerate(('First.cpp', 'Last.cpp')):
        p.symbol(owner, binding=0, kind=4, section=0xfff1)
        p.symbol('anchor'+str(i), 0x2000+i*8, 4, binding=0, kind=1, section=bss)
    p.symbol('external', 0x2004, size, kind=1, section=bss)
    if alias:
        p.symbol('alias', 0x2005, 1, kind=1, section=bss)
    text = c.section('.text', b'\xa1'+u32(addend)+b'\xc3', flags=6)
    c.symbol('Consumer.cpp', binding=0, kind=4, section=0xfff1)
    c.symbol('f', 0, 6, binding=0, section=text)
    ref = c.symbol('external', kind=0, section=0)
    c.relocation(text, [(1, ref, 1)])
    image, obj = ELF(p.build()), ELF(c.build())
    judge, report, _ = run_unit(image, obj, 1)
    result = assessment.from_report(image, obj, image.symtab[2], judge, report)
    result.update(object_sha256=report['object_sha256'])
    task = dict(unit='4:1', symbol='4:2', address=0x1000, size=6)
    return image, obj, task, result


class Storage(unittest.TestCase):
    def test_unsupported_reference(self):
        for options, error in ((dict(alias=True), 'overlapping'), (dict(addend=1), 'addend'),
                               (dict(size=1), 'unsupported linked storage')):
            with self.subTest(**options):
                image, obj, task, row = pair(**options)
                with self.assertRaisesRegex(ReconError, error):
                    auto_data.inspect_unit(image, obj, task['unit'], [(task, row)])

    def test_saved_claim_must_replay(self):
        image, obj, task, row = pair()
        row['facts'].append('unearned')
        with self.assertRaisesRegex(ReconError, 'changed consumer comparison'):
            auto_data.inspect_unit(image, obj, task['unit'], [(task, row)])

    def queue(self):
        image, obj, task, row = pair()
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root, original=lambda _: root/'original')
        atomic_bytes(root/'original', image.data)
        state = root/'state/auto'
        source = 'src/Consumer.cpp'
        atomic_bytes(state/'current'/source, b'extern int external;')
        sha = file_hash(state/'current'/source)
        deps = build.dependency_hashes(state/'current', ['/checkout/'+source])
        row.update(source_sha256=sha, dependencies=deps)
        profile = dict(program=auto_plan.PROGRAM, program_sha256=file_hash(root/'original'),
                       judge_sha256=build.judge_hash())
        plan = dict(profile=profile, pilot=[task], remainder=[], units={'4:1': source})
        base = dict(plan=digest(plan), results={'4:2': row})
        atomic_json(state/'plan.json', plan)
        atomic_json(state/'baseline.json', base)
        atomic_json(state/'run.json', dict(files={source: sha}, baseline=digest(base)))
        cache = root/'cache/comparison'/auto_plan.PROGRAM/'objects/4-1/test'
        atomic_bytes(cache/'unit.o', obj.data)
        atomic_json(cache/'receipt.json', dict(source=sha, sha256=row['object_sha256'], dependencies=deps))
        return config, cache

    def test_read_only_replay_preserves_ambiguous_ownership(self):
        config, _ = self.queue()

        def files():
            return {p: file_hash(p) for p in config.root.rglob('*') if p.is_file()}

        before = files()
        doc = auto_data.diagnose(config)
        self.assertEqual(before, files())
        self.assertEqual(doc['scope'], 'diagnostic only')
        caller = doc['callers']['4:2']
        self.assertEqual((caller['state'], caller['percentage']), ('unverified', 100))
        self.assertEqual(caller['references'], [dict(symbol='4:7', offset=1, consumer_symbol='4:3')])
        symbol = doc['globals']['4:7']
        self.assertEqual(symbol['possible_units'], {'4:3': 'First.cpp', '4:5': 'Last.cpp'})
        self.assertEqual(symbol['gap_symbols'], ['4:7'])
        self.assertEqual((symbol['address'], symbol['size']), (0x2004, 4))

    def test_stale_inputs(self):
        for changed, reason in (('unit.o', 'changed cached object'), ('receipt.json', 'receipt'),
                                ('original', 'changed original'), ('state/auto/current/src/Consumer.cpp', 'tree')):
            with self.subTest(changed=changed):
                config, cache = self.queue()
                path = cache if changed in ('unit.o', 'receipt.json') else config.root
                atomic_bytes(path/changed, b'{}')
                with self.assertRaisesRegex(ReconError, reason):
                    auto_data.diagnose(config)
