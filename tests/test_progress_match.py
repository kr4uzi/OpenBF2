"""Independent measurements on invented ELF files. No kit or compiler."""
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import build, progress_match
from recon.config import ReconError
from recon.util import atomic_json, file_hash


class ProgressTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name).resolve()
        self.original = self.root/'secret-original'
        self.config = SimpleNamespace(root=self.root, original=lambda name: self.original)
        self.description = self.root/'targets/mini/build.json'
        self.manifest = self.root/'cache/build/mini/manifest.json'
        self.objects = {}
        p = Writer(2)
        text = p.section('.text', b'abcdefg', flags=6, address=0x1000)
        for offset, data, name in ((0, b'abc', 'secret.cpp'), (3, b'defg', 'runtime.c')):
            p.symbol(name, binding=0, kind=4, section=0xfff1)
            p.symbol('secret'+str(offset), 0x1000+offset, len(data), binding=0, section=text)
            obj = Writer(1)
            code = obj.section('.text', data, flags=6)
            obj.symbol(name, binding=0, kind=4, section=0xfff1)
            obj.symbol('secret'+str(offset), 0, len(data), binding=0, section=code)
            self.objects[name] = obj
        self.program = p
        self.original.write_bytes(p.build())

    def snapshot(self, **kwargs):
        return progress_match.measure(self.config, 'mini', **kwargs)

    def fixture(self, **unit):
        (self.root/'src').mkdir()
        (self.root/'src/secret.cpp').write_text('source')
        (self.root/'src/shared.h').write_text('header')
        desc = build.refresh(ELF.read(self.original))
        desc['option_sets']['fixture'] = dict(kit='fixture', compiler='cc', options=['-O2'], includes=['src'])
        desc['defaults'] = {'c++': 'fixture', 'c': 'fixture'}
        source, library = desc['units'].values()
        source.update(unit, source='src/secret.cpp')
        library.update(kind='library', input='/lib/secret.a', member='runtime.o')
        atomic_json(self.description, desc)

        def fake_compile(config, kit, command, work):
            # A seeded compilation runs in the source folder and names its files from there.
            seeded = command[3:4] == ['compile']
            name = 'runtime.c' if command[0] == 'sh' and not seeded else 'secret.cpp'
            (work/'unit.o').write_bytes(self.objects[name].build())
            (work/'unit.d').write_text('unit.o: secret.cpp shared.h\n' if seeded else
                                       'unit.o: /checkout/src/secret.cpp /checkout/src/shared.h\n')
            return SimpleNamespace(returncode=0, stdout='secret compiler output')

        with patch.object(build, 'compile_step', fake_compile):
            return build.build(self.config, 'mini', identity_fn=lambda *_: dict(
                kit='fixture', image='secret-id', rootfs='a'*64))

    def test_empty_checkout_fresh_joint_summary_and_vtable_denominator(self):
        data = self.program.section('.rodata', bytes(12), address=0x2000)
        for name in ('_ZTV1A', '_ZTV1B'):
            self.program.symbol(name, 0x2000, 12, kind=1, section=data)
        self.original.write_bytes(self.program.build())
        before = set(self.root.rglob('*'))
        result = self.snapshot()
        self.assertEqual(before, set(self.root.rglob('*')))
        self.assertEqual(result['program_sha256'], file_hash(self.original))
        self.assertEqual(result['input'], 'no-source')
        self.assertEqual(result['functions'], dict(total=2, todo=2, exact=0, near=0, library=0))
        self.assertEqual(result['units']['no_source'], 2)
        self.assertEqual(result['partial_units'], 0)
        self.assertEqual(result['joint'], dict(state='partial', uncovered=2))
        self.assertEqual(result['vtables'], dict(total=1, exact=None))
        self.assertEqual(len(result['heatmap']), 256)
        self.assertEqual(sum(b['symbols'] for b in result['heatmap']), 2)
        self.assertEqual(sum(b['total'] for b in result['heatmap']), 7)
        self.assertNotIn('secret', json.dumps(result))

    def proposed(self, rows):
        files = {p.relative_to(self.root).as_posix(): p.read_bytes() for p in (self.root/'src').iterdir()}
        return progress_match.proposal('mini', ELF.read(self.original), rows, files,
                                       json.loads(self.description.read_bytes()))

    def test_reuse_only_identical_joint_inputs_once_in_the_same_publication(self):
        rows = self.fixture()['units']
        # The production manifest includes an empty source record which
        # is absent in the proposal, and may record an object cache hit.
        self.program.symbol('unknown.cpp', binding=0, kind=4, section=0xfff1)
        self.original.write_bytes(self.program.build())
        manifest = json.loads(self.manifest.read_bytes())
        manifest['program_sha256'] = file_hash(self.original)
        manifest['units'][0]['status'] = 'cached'
        manifest['units'].append(dict(unit='3:5', status='no source', kind='source',
                                      option_set='fixture', object='', sha256=''))
        atomic_json(self.manifest, manifest)
        reference = self.snapshot()
        with progress_match.publication():
            report = self.proposed(rows)
            report['ledger'].clear()
            with patch.object(progress_match.judge, 'measure', wraps=progress_match.judge.measure) as fresh:
                self.assertEqual(self.snapshot(), reference)
                fresh.assert_not_called()
                self.assertEqual(self.snapshot(), reference)
                fresh.assert_called_once()
        with progress_match.publication():
            self.proposed(rows)
        with patch.object(progress_match.judge, 'measure', wraps=progress_match.judge.measure) as fresh:
            self.assertEqual(self.snapshot(), reference)
            fresh.assert_called_once()

    def test_changed_inputs_force_fresh_measurement_and_bad_receipts_still_fail(self):
        rows = self.fixture()['units']
        reference = self.snapshot()
        other = self.root/'src/Extra.h'
        for scenario in ('source', 'judge', 'manifest', 'dependencies', 'mapping', 'identity'):
            with self.subTest(scenario=scenario), progress_match.publication():
                staged = [r.copy() for r in rows]
                if scenario in ('identity', 'dependencies'):
                    staged[0][scenario] = {}
                self.proposed(staged)
                original = self.description.read_bytes()
                if scenario == 'source':
                    other.write_text('new header')
                if scenario == 'mapping':
                    self.description.write_bytes(original+b'\n')
                options = dict(manifest=self.manifest) if scenario == 'manifest' else {}
                judge = 'changed' if scenario == 'judge' else build.judge_hash()
                with patch.object(build, 'judge_hash', return_value=judge), \
                        patch.object(progress_match.judge, 'measure', wraps=progress_match.judge.measure) as fresh:
                    self.assertEqual(self.snapshot(**options), reference)
                    fresh.assert_called_once()
                other.unlink(missing_ok=True)
                self.description.write_bytes(original)
        with progress_match.publication():
            self.proposed(rows)
            Path(rows[0]['object']).with_name('receipt.json').write_text('{}')
            with self.assertRaisesRegex(ReconError, 'receipts'):
                self.snapshot()

    def test_different_installed_object_gets_its_own_joint_comparison(self):
        staged = self.fixture()['units']
        with progress_match.publication():
            self.assertEqual(self.proposed(staged)['functions_exact'], 1)
            unit = Path(staged[0]['object'])
            receipt = unit.with_name('receipt.json')
            self.objects['secret.cpp'].sections[1]['data'] = b'axx'
            unit.write_bytes(self.objects['secret.cpp'].build())
            digest = file_hash(unit)
            atomic_json(receipt, dict(json.loads(receipt.read_bytes()), sha256=digest))
            installed = json.loads(self.manifest.read_bytes())
            installed['units'][0]['sha256'] = digest
            atomic_json(self.manifest, installed)
            self.assertEqual(self.snapshot()['functions']['exact'], 0)

    def test_source_and_library_and_manifest_privacy(self):
        self.fixture()
        before = {p: file_hash(p) for p in self.root.rglob('*') if p.is_file()}
        result = self.snapshot(cells=2)
        self.assertEqual(result['input'], 'manifest')
        self.assertEqual(result['functions'], dict(total=2, exact=1, near=0, todo=0, library=1))
        self.assertEqual(result['bytes'], dict(total=7, exact=3, near=0, todo=0, library=4))
        self.assertEqual(result['units']['complete'], 1)
        self.assertEqual(result['partial_units'], 0)
        self.assertEqual(result['joint'], dict(state='closed', uncovered=0))
        self.assertEqual(result['heatmap'][0]['exact'], 3)
        self.assertEqual(result['heatmap'][0]['library'], 1)
        self.assertEqual(len(result['regions']), 128)
        self.assertEqual(sum(b['exact'] for b in result['regions']), 3)
        self.assertEqual(sum(b['library'] for b in result['regions']), 4)
        self.assertIsNone(result['vtables'])
        self.assertEqual(result, self.snapshot(manifest=self.manifest.relative_to(self.root), cells=2))
        self.assertEqual(before, {p: file_hash(p) for p in self.root.rglob('*') if p.is_file()})
        payload = json.dumps(result)
        self.assertEqual(result, json.loads(payload))
        for value in ('secret', 'runtime.c', str(self.root), 'fixture', '/checkout', '0x1000'):
            self.assertNotIn(value, payload)

    def test_a_seeded_object_is_evidence_only_for_the_seed_of_its_description(self):
        rows = self.fixture(seed='90054001')['units']
        self.assertEqual(rows[0]['status'], 'built')
        self.assertEqual(self.snapshot()['functions'], dict(total=2, exact=1, near=0, todo=0, library=1))
        description = json.loads(self.description.read_bytes())
        for change in (dict(seed='90054002'), {}):
            with self.subTest(change=change):
                units = dict(description['units'])
                key = next(k for k, u in units.items() if u.get('seed'))
                units[key] = dict({k: v for k, v in units[key].items() if k != 'seed'}, **change)
                atomic_json(self.description, dict(description, units=units))
                with self.assertRaises(ReconError):
                    self.snapshot()

    def test_incomplete_library_and_near_source_do_not_inflate_coverage(self):
        self.objects['runtime.c'].sections[1]['data'] = b'xxxx'
        self.objects['secret.cpp'].sections[1]['data'] = b'axx'
        self.fixture()
        result = self.snapshot()
        self.assertEqual(result['functions']['library'], 1)
        self.assertEqual(result['partial_units'], 0)
        self.assertEqual(result['bytes'], dict(total=7, exact=0, near=3, todo=4, library=0))
        self.assertEqual(sum(b['todo'] for b in result['regions']), 4)
        self.assertEqual(sum(b['library'] for b in result['regions']), 0)

    def test_exact_functions_in_one_incomplete_source_count_one_partial_unit(self):
        program, obj = Writer(2), Writer(1)
        for image, address, data in ((program, 0x1000, b'abcdefg'), (obj, 0, b'ab')):
            text = image.section('.text', data, flags=6, address=address)
            image.symbol('secret.cpp', binding=0, kind=4, section=0xfff1)
            for offset in range(3 if image is program else 2):
                image.symbol('f'+str(offset), address+offset, 1, binding=0, section=text)
        program.symbol('runtime.c', binding=0, kind=4, section=0xfff1)
        program.symbol('secret3', 0x1003, 4, binding=0, section=1)
        self.original.write_bytes(program.build())
        self.objects['secret.cpp'] = obj
        self.fixture()
        result = self.snapshot()
        self.assertEqual(result['functions'], dict(total=4, exact=2, near=0, todo=1, library=1))
        self.assertEqual(result['units']['complete'], 0)
        self.assertEqual(result['units']['different'], 1)
        self.assertEqual(result['partial_units'], 1)
        self.assertEqual(result['bytes']['exact'], 2)

    def test_unverified_data_prevents_completion_even_when_every_body_matches(self):
        self.objects['secret.cpp'].section('.rodata', b'unknown')
        self.fixture()
        result = self.snapshot()
        self.assertEqual(result['functions']['exact'], 1)
        self.assertEqual(result['units']['unverified'], 1)
        self.assertEqual(result['units']['complete'], 0)
        self.assertEqual(result['partial_units'], 1)

    def test_regions_use_executable_section_bytes_in_address_order(self):
        # Four bytes precede the seven function bytes. Another 117 follow.
        # The sections intentionally appear out of address order in the ELF.
        self.program.section('.tail', bytes(117), flags=6, address=0x5000)
        self.program.section('.plt', bytes(4), flags=6, address=0x400)
        self.program.section('.rodata', bytes(80), flags=2, address=0x2000)
        self.program.section('.bss', kind=8, size=32, flags=6, address=0x3000)
        self.original.write_bytes(self.program.build())
        result = self.snapshot(cells=3)
        self.assertEqual(result['bytes']['total'], 7)
        self.assertEqual(len(result['heatmap']), 3)
        unattributed = dict(total=1, exact=0, near=0, library=0, todo=0, unattributed=1)
        todo = dict(unattributed, unattributed=0, todo=1)
        self.assertEqual(result['regions'], [unattributed]*4+[todo]*7+[unattributed]*117)

    def test_regions_refuse_overlapping_or_missing_executable_ranges(self):
        ledger = [dict(address='0x10', size=8, state='exact')]
        for ranges in ([], [(16, 20)], [(16, 22), (20, 24)]):
            with self.assertRaises(ValueError):
                progress_match._coverage(ledger, set(), 2, ranges)

    def test_old_inputs_and_experimental_objects_rejected(self):
        doc = self.fixture()
        row = doc['units'][0]
        obj = Path(row['object'])
        for path in (self.original, self.root/'src/secret.cpp', self.root/'src/shared.h', obj,
                     obj.with_name('receipt.json'), self.description):
            with self.subTest(path=path):
                data = path.read_bytes()
                path.write_bytes(data+b'!')
                with self.assertRaisesRegex(ReconError, '^Production measurement'):
                    self.snapshot()
                path.write_bytes(data)
        other = self.root/'cache/calibration/unit.o'
        other.parent.mkdir()
        other.write_bytes(obj.read_bytes())
        row['object'] = str(other)
        atomic_json(self.manifest, doc)
        with self.assertRaises(ReconError):
            self.snapshot()

    def test_wrong_original_duplicate_keys_and_changed_input_during_read(self):
        doc = self.fixture()
        atomic_json(self.manifest, dict(doc, program_sha256='0'*64))
        with self.assertRaises(ReconError):
            self.snapshot()
        self.manifest.write_text('{"version": 1, '+json.dumps(doc)[1:])
        with self.assertRaises(ReconError):
            self.snapshot()
        atomic_json(self.manifest, doc)
        independent = progress_match.judge.measure

        def change_source(*args, **kwargs):
            result = independent(*args, **kwargs)
            (self.root/'src/secret.cpp').write_text('changed')
            return result

        with patch.object(progress_match.judge, 'measure', change_source):
            with self.assertRaisesRegex(ReconError, 'inputs changed'):
                self.snapshot()

    def test_absent_manifest_with_mapped_inputs(self):
        self.fixture()
        self.manifest.unlink()
        (self.root/'src/secret.cpp').unlink()
        (self.root/'src/shared.h').unlink()
        with self.assertRaises(ReconError):
            self.snapshot()

    def test_partial_build_cannot_replace_a_full_target(self):
        doc = self.fixture()
        for subset in ([], doc['units'][:1], doc['units'][1:]):
            atomic_json(self.manifest, dict(doc, units=subset))
            with self.assertRaises(ReconError):
                self.snapshot()

    def test_missing_or_unsupported_measurement_fails_closed(self):
        for count in (True, 0, 4097):
            with self.assertRaises(ReconError):
                self.snapshot(cells=count)
        with self.assertRaises(ReconError):
            self.snapshot(manifest='missing')
        (self.root/'src').mkdir()
        (self.root/'src/a.cpp').write_text('source')
        with self.assertRaises(ReconError):
            self.snapshot()
        (self.root/'src/a.cpp').unlink()
        self.original.write_bytes(self.objects['secret.cpp'].build())
        with self.assertRaises(ReconError):
            self.snapshot()

    def test_aliases_partial_overlaps_and_gaps(self):
        def row(start, size, state):
            return dict(address=hex(start), size=size, state=state, unit='u')
        ledger = [row(10, 6, 'exact'), row(10, 6, 'exact'), row(12, 1, 'todo'), row(14, 4, 'near'),
                  row(90, 8, 'library'), row(91, 1, 'exact'), row(99, 0, 'todo')]
        counts, bins = progress_match._coverage(ledger, {'u'}, 4)
        self.assertEqual(counts, dict(total=16, exact=3, near=4, todo=2, library=7))
        self.assertEqual([b['total'] for b in bins], [4]*4)
        self.assertEqual([b['symbols'] for b in bins], [3, 1, 2, 1])
        self.assertEqual([b['exact'] for b in bins], [3, 0, 0, 0])
        for key in counts:
            self.assertEqual(sum(b[key] for b in bins), counts[key])
        sizes, detail, regions = progress_match._coverage(ledger, {'u'}, 4, [(90, 206), (8, 20)])
        self.assertEqual((sizes, detail), (counts, bins))
        self.assertEqual(sum(b['unattributed'] for b in regions), 112)
        for key in ('exact', 'near', 'todo', 'library'):
            self.assertEqual(sum(b[key] for b in regions), counts[key])
        self.assertEqual([i for i, b in enumerate(regions) if b['exact']], [2, 3, 5])
        self.assertEqual([i for i, b in enumerate(regions) if b['todo']], [4, 13])
