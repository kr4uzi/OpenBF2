"""Build and ledger tests use invented ELF images and a replaceable compile step."""
from contextlib import redirect_stdout
import copy
import hashlib
import io
import json
import os
import struct
from pathlib import Path
import tempfile
import threading
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF, Unusable
from match.__main__ import main
from match.contributions import gap_symbol, linker_padding
from match.linker import linker_sections
from match.ownership import check_boundaries
from match.unit import compare_unit
from recon import auto_build, build, buildcheck
from recon.config import ReconError
from recon.util import atomic_json
from match_fixtures import Writer
from test_boundaries import fixture

from match import all as judge


def images(values=(1, 2), repeated=False, dynamic=False):
    p = Writer(2)
    pt = p.section('.text', bytes((1, 2)), flags=6, address=0x1000)
    objects, records = {}, []
    for n, value in enumerate(values):
        name = 'same.cpp' if repeated else f'u{n}.cpp'
        record = p.symbol(name, binding=0, kind=4, section=0xfff1)
        records.append(record)
        p.symbol('f'+str(n), 0x1000+n, 1, binding=0, section=pt)
        o = Writer(1); ot = o.section('.text', bytes([value]), flags=6)
        o.symbol(name, binding=0, kind=4, section=0xfff1)
        o.symbol('f'+str(n), 0, 1, binding=0, section=ot)
        objects[name] = o.build()
    if dynamic:
        first = len(p.symbols)
        for name, kind in (('.dynamic', 6), ('.got', 1), ('.interp', 1), ('.hash', 5),
                           ('.gnu.version', 0x6fffffff), ('.dynstr', 3)):
            section = p.section(name, bytes(4), kind=kind, flags=3, address=0x4000+len(p.sections)*16)
            p.symbol('_DYNAMIC' if name == '.dynamic' else '_GLOBAL_OFFSET_TABLE_' if name == '.got' else '',
                     p.sections[section]['address'], 0, kind=1 if name == '.dynamic' else 0,
                     binding=0, section=section)
        # Linker definitions precede file scopes, as unowned local symbols do.
        p.symbols[1:] = p.symbols[first:]+p.symbols[1:first]
        records = [n for n, s in enumerate(p.symbols) if s[4] == 4]
    return ELF(p.build()), objects, records


class LinkerRepairs(unittest.TestCase):
    def test_missing_interp_record_is_required_without_its_object(self):
        p = Writer(2)
        pt = p.section('.text', b'\x01\x02', flags=6, address=0x1000)
        objects = {}
        for n in range(2):
            name = f'u{n}.cpp'
            record = p.symbol(name, binding=0, kind=4, section=0xfff1)
            p.symbol('f'+str(n), 0x1000+n, 1, binding=0, section=pt)
            o = Writer(1); ot = o.section('.text', bytes([n+1]), flags=6)
            o.symbol(name, binding=0, kind=4, section=0xfff1)
            o.symbol('f'+str(n), 0, 1, binding=0, section=ot)
            objects[record] = ELF(o.build())
        interp = p.section('.interp', b'/lib/ld\0', flags=2, address=0x2000)
        missing = p.symbol('interp.c', binding=0, kind=4, section=0xfff1)
        p.symbol('__invoke_dynamic_linker__', 0x2000, 8, binding=0, kind=1, section=interp)
        program = ELF(p.build())
        reports = [compare_unit(program, obj, file_record=r)[0] for r, obj in objects.items()]
        joint, code = check_boundaries(program, reports, all_units=True, objects=objects)
        self.assertEqual(code, 1, joint)
        self.assertNotIn('.interp', joint['linker_made']['sections'])
        self.assertTrue(any(r.get('name') == 'interp.c' for r in joint['coverage']))
        with tempfile.TemporaryDirectory() as temporary:
            manifest = []
            for r, obj in objects.items():
                path = Path(temporary)/str(r); path.write_bytes(obj.data)
                manifest.append(dict(unit=judge.key(program.symtab[0].table, r), kind='source', status='built',
                                     object=str(path), sha256=hashlib.sha256(obj.data).hexdigest()))
            result = judge.measure(program, manifest)
        self.assertEqual(result['joint']['state'], 'partial')
        self.assertIn(dict(unit=judge.key(program.symtab[0].table, missing), name='interp.c'),
                      result['joint']['uncovered'])

    def test_layout_owned_global_in_listed_section_disables_exemption(self):
        p = Writer(2); sec = p.section('.got', bytes(3), address=0x2000)
        p.symbol('owner.c', binding=0, kind=4, section=0xfff1)
        p.symbol('left', 0x2000, 1, binding=0, kind=1, section=sec)
        p.symbol('right', 0x2002, 1, binding=0, kind=1, section=sec)
        p.symbol('middle', 0x2001, 1, kind=1, section=sec)
        self.assertNotIn(sec, linker_sections(ELF(p.build())))

    def test_file_scoped_labels_also_require_the_missing_record(self):
        for symbol_kind in (0, 3, 6):
            with self.subTest(kind=symbol_kind):
                p = Writer(2); sec = p.section('.interp', bytes(4), address=0x2000)
                p.symbol('interp.c', binding=0, kind=4, section=0xfff1)
                p.symbol('label', 0x2000, 0, kind=symbol_kind, binding=0, section=sec)
                program = ELF(p.build())
                result = judge.measure(program, [])
                self.assertEqual(result['joint']['state'], 'partial')
                self.assertEqual([r['name'] for r in result['joint']['uncovered']], ['interp.c'])
                result, code = check_boundaries(program, [], all_units=True, objects={})
                self.assertEqual(code, 1)
                self.assertTrue(any(r.get('name') == 'interp.c' for r in result['coverage']))

    def test_definition_in_differently_named_input_disables_exemption(self):
        p, _, _ = images(dynamic=True)
        o = Writer(1); sec = o.section('.data', bytes(4))
        o.symbol('_DYNAMIC', 0, 4, kind=1, section=sec)
        made = linker_sections(p, [ELF(o.build())])
        self.assertFalse(any(p.section(i).name == '.dynamic' for i in made))

    def test_dynamic_sections_close_without_reports_and_list_symbols(self):
        p, objects, records = images(dynamic=True)
        objs = {r: ELF(b) for r, b in zip(records, objects.values())}
        reports = [compare_unit(p, objs[r], file_record=r)[0] for r in records]
        result, code = check_boundaries(p, reports, all_units=True, objects=objs)
        self.assertEqual(code, 0, result)
        self.assertEqual(result['linker_made']['count'], 6)
        self.assertIn('_DYNAMIC', result['linker_made']['names'])
        self.assertIn('_GLOBAL_OFFSET_TABLE_', result['linker_made']['names'])
        self.assertFalse(any(r.get('name') == '.got' for r in result['contributions']))

    def test_same_named_allocated_input_disables_exemption_even_empty(self):
        p, _, _ = images(dynamic=True)
        o = Writer(1); o.section('.got', flags=3)
        made = linker_sections(p, [ELF(o.build())])
        got = next(i for i, s in enumerate(p.sections) if s.name == '.got')
        self.assertNotIn(got, made)
        # Output type must agree, and an ordinary section is never linker-made.
        p.sections[got].kind = 8
        self.assertNotIn(got, linker_sections(p))

    def test_joint_does_not_hide_an_objects_dynamic_contribution(self):
        p, objects, records = images(dynamic=True)
        mapping = {r: ELF(b) for r, b in zip(records, objects.values())}
        o = Writer(1); ot = o.section('.text', b'\x01', flags=6)
        o.symbol('u0.cpp', binding=0, kind=4, section=0xfff1)
        o.symbol('f0', 0, 1, binding=0, section=ot)
        o.section('.got', bytes(4), flags=3)
        mapping[records[0]] = ELF(o.build())
        reports = [compare_unit(p, mapping[r], file_record=r)[0] for r in records]
        result, code = check_boundaries(p, reports, all_units=True, objects=mapping)
        self.assertEqual(code, 1, result)
        self.assertNotIn('.got', result['linker_made']['sections'])
        self.assertTrue(any(c['state'] == 'open' for c in result['contributions']))

    def test_gap_symbol_ignores_special_tls_and_other_sections(self):
        from match.elf import Symbol
        p, _, _ = images(dynamic=True)
        section = 1
        for sec, kind in ((0, 0), (0xfff1, 0), (0xfff2, 1), (section, 6), (2, 0)):
            p.symtab.append(Symbol('decoy', 0x1000, 8, 1, kind, sec, 8, 100))
        self.assertIsNone(gap_symbol(p, section, 0x1002, 0x1004))
        p.symtab.append(Symbol('real label', 0x1002, 0, 0, 0, section, 8, 101))
        self.assertEqual(gap_symbol(p, section, 0x1002, 0x1004).name, 'real label')

    def test_tls_segment_offsets_veto_alignment_padding(self):
        for name, kind in (('.tdata', 1), ('.tbss', 8)):
            with self.subTest(section=name):
                p = Writer(2)
                sec = p.section(name, bytes(16) if kind == 1 else b'', kind=kind,
                                size=16, flags=0x403, address=0x4010)
                p.symbol('foreign', 0x15, 1, kind=6, section=sec)
                blob = bytearray(p.build())
                # An appended PT_TLS uses a different base from this section.
                offset = len(blob)
                blob.extend(struct.pack('<8I', 7, 0, 0x4000, 0, 0, 0x20, 4, 4))
                struct.pack_into('<I', blob, 28, offset)
                struct.pack_into('<HH', blob, 42, 32, 1)
                program = ELF(bytes(blob))
                self.assertFalse(linker_padding(program, sec, 0x4014, 0x4018, 8))
                self.assertEqual(gap_symbol(program, sec, 0x4014, 0x4018).name, 'foreign')
                program.symtab[-1].value = 0x13
                program.symtab[-1].size = 2
                self.assertFalse(linker_padding(program, sec, 0x4014, 0x4018, 8))
                program.tls_address = None
                self.assertTrue(linker_padding(program, sec, 0x4014, 0x4018, 8))

    def test_extra_python_object_without_report_refused(self):
        p, reports, objects, records = fixture()
        mapping = {records['a.cpp']: objects['a.cpp'], records['b.cpp']: objects['b.cpp']}
        with self.assertRaisesRegex(Unusable, 'exactly'):
            check_boundaries(p, [reports['a.cpp']], objects=mapping)


class BuildLedgerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(); self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.p, self.objects, self.records = images()
        self.program = self.root/'program'; self.program.write_bytes(self.p.data)
        self.config = SimpleNamespace(root=self.root, original=lambda _: self.program)
        self.desc = build.refresh(self.p)
        self.desc['option_sets']['default'] = dict(kit='fixture', compiler='cc', options=['-O2'], includes=[])
        self.desc['defaults'] = {'c': 'default', 'c++': 'default'}
        for unit in self.desc['units'].values():
            unit['source'] = unit['name']
            (self.root/unit['source']).write_text('base')
        (self.root/'header.h').write_text('header')
        self.description = self.root/'description.json'
        self.calls = []
        self.identity = dict(kit='fixture', image='image', rootfs='rootfs')
        self.fail = set()

    def fake_compile(self, config, kit, argv, work):
        source = argv[argv.index('-c' if '-c' in argv else '-E')+1]
        name = Path(source).name; self.calls.append(name)
        if name in self.fail:
            return SimpleNamespace(returncode=1, stdout='compile failed')
        data = self.objects[name]
        if (self.root/name).read_text() != 'base':
            obj = ELF(data); blob = bytearray(data); blob[obj.section(1).offset] += 7; data = bytes(blob)
        (work/'unit.o').write_bytes(data)
        dependencies = [source]+(['/checkout/header.h'] if name == 'u0.cpp' else [])
        (work/'unit.d').write_text('unit.o: '+' '.join(dependencies)+'\n')
        return SimpleNamespace(returncode=0, stdout='compiler output')

    def build(self, **kw):
        atomic_json(self.description, self.desc)
        with patch.object(build, 'compile_step', self.fake_compile):
            return build.build(self.config, 'mini', description=self.description,
                               identity_fn=lambda *_: self.identity, **kw)

    def measure(self, manifest):
        return judge.measure(self.p, manifest['units'])

    def test_build_observer_counts_source_outcomes_once(self):
        seen = []
        self.config.automatic_build = lambda key, status: seen.append((key, status))
        for i in range(3):
            if i == 2:
                self.fail.add('u0.cpp')
            rows = self.build()['units']
            self.assertEqual(seen, [(row['unit'], row['status']) for row in rows
                                    if row['status'] in ('cached', 'built', 'failed')])
            self.assertIn(('built', 'cached', 'failed')[i], [status for _, status in seen])
            seen.clear()

    def test_parallel_units_share_one_identity_and_keep_manifest_order(self):
        config = SimpleNamespace(root=self.root, original=self.config.original, kit_config=self.config)
        self.config.compile_workers = 4
        self.config.build_locks = {}
        scans = threading.Barrier(2, timeout=5)

        def compiler(c, kit, command, work):
            if '-E' in command:
                scans.wait()
            return self.fake_compile(c, kit, command, work)

        atomic_json(self.description, self.desc)
        with patch.object(build, 'compile_step', compiler), patch.object(
                build, 'kit_identity', return_value=self.identity) as identity:
            for status in ('built', 'cached'):
                rows = auto_build.compile_units(config, 'mini', units=list(self.desc['units']),
                    description=self.description, manifest=self.root/'manifest.json', cache=self.root/'objects')['units']
                self.assertEqual([r['unit'] for r in rows], list(self.desc['units']))
                self.assertEqual([r['status'] for r in rows], [status]*2)
                identity.assert_called_once()
                identity.reset_mock()
        self.assertEqual(len(self.calls), 6)

    def test_installed_build_matches_serial_with_empty_records_and_shared_cache(self):
        image = Writer(2)
        section = image.section('.text', bytes((1, 2)), flags=6, address=0x1000)
        for i in range(2):
            image.symbol(f'u{i}.cpp', binding=0, kind=4, section=0xfff1)
            image.symbol(f'f{i}', 0x1000+i, 1, binding=0, section=section)
        for name in ('missing.cpp', 'missing.c'):
            image.symbol(name, binding=0, kind=4, section=0xfff1)
        self.program.write_bytes(image.build())
        mapping = build.description_path(self.config, 'mini')
        atomic_json(mapping, self.desc)
        original = mapping.read_bytes()
        self.config.compile_workers = 2
        scans = threading.Barrier(2, timeout=5)

        def compiler(c, kit, command, work):
            if '-E' in command:
                scans.wait()
            return self.fake_compile(c, kit, command, work)

        with (patch.object(build, 'compile_step', compiler),
              patch.object(build, 'kit_identity', return_value=self.identity) as identity):
            cold = auto_build.installed(self.config, 'mini', unchanged=lambda: True)
            self.assertEqual([r['status'] for r in cold['units']], ['built', 'built', 'no source', 'no source'])
            identity.assert_called_once()
            warm = auto_build.installed(self.config, 'mini', unchanged=lambda: True)
            self.assertEqual(identity.call_count, 2)
        self.assertEqual(len(self.calls), 6)
        self.assertEqual([r['status'] for r in warm['units']], ['cached', 'cached', 'no source', 'no source'])
        self.assertEqual(mapping.read_bytes(), original)
        self.assertEqual(json.loads((self.root/'cache/build/mini/manifest.json').read_text()), warm)
        with (patch.object(build, 'compile_step', self.fake_compile),
              patch.object(build, 'kit_identity', return_value=self.identity)):
            self.assertEqual(build.build(self.config, 'mini'), warm)
        self.assertEqual(len(self.calls), 8)

    def test_changed_installation_does_not_replace_manifest(self):
        mapping = build.description_path(self.config, 'mini')
        manifest = self.root/'cache/build/mini/manifest.json'
        atomic_json(manifest, {'previous': True})
        self.config.compile_workers = 2
        for change in ('source', 'mapping', 'program'):
            self.program.write_bytes(self.p.data)
            atomic_json(mapping, self.desc)
            answers = iter([True, change != 'source'])

            def compiler(c, kit, command, work):
                if '-E' in command and 'u0.cpp' in ' '.join(command):
                    if change == 'mapping':
                        atomic_json(mapping, dict(self.desc, updated=True))
                    if change == 'program':
                        self.program.write_bytes(images(repeated=True)[0].data)
                return self.fake_compile(c, kit, command, work)

            with (self.subTest(change=change), patch.object(build, 'compile_step', compiler),
                  patch.object(build, 'kit_identity', return_value=self.identity),
                  self.assertRaises(ReconError)):
                auto_build.installed(self.config, 'mini', unchanged=lambda: next(answers))
            self.assertEqual(json.loads(manifest.read_text()), {'previous': True})

    def test_installed_group_failure_is_reported_once_and_blocks_an_object(self):
        atomic_json(build.description_path(self.config, 'mini'), self.desc)
        self.config.compile_workers = 2
        seen = []
        self.config.automatic_build = lambda key, status: seen.append((key, status))
        self.fail.add('u0.cpp')
        with (patch.object(build, 'compile_step', self.fake_compile),
              patch.object(build, 'kit_identity', return_value=self.identity)):
            result = auto_build.installed(self.config, 'mini', unchanged=lambda: True)
        failed, built = result['units']
        self.assertEqual((failed['status'], failed['object'], failed['sha256']), ('failed', '', ''))
        self.assertCountEqual(seen, [(failed['unit'], 'failed'), (built['unit'], 'built')])

    def test_refresh_preserves_manual_values_and_repeated_names(self):
        p, _, _ = images(repeated=True)
        desc = build.refresh(p)
        self.assertEqual(len(desc['units']), 2)
        next(iter(desc['units'].values())).update(source='custom.cpp', option_set='special', note='keep')
        refreshed = build.refresh(p, desc)
        self.assertEqual(desc, refreshed)
        self.assertEqual(json.dumps(refreshed, sort_keys=True), json.dumps(build.refresh(p, refreshed), sort_keys=True))

    def test_cache_content_dependencies_options_image_and_object_digest(self):
        a = self.build(); self.assertEqual([r['status'] for r in a['units']], ['built']*2)
        self.assertEqual([r['status'] for r in self.build()['units']], ['cached']*2)
        header = self.root/'header.h'
        stamp = header.stat()
        os.utime(header, ns=(stamp.st_atime_ns, stamp.st_mtime_ns+1000000000))
        self.assertEqual([r['status'] for r in self.build()['units']], ['cached']*2)
        header.write_text('new header')
        os.utime(header, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        b = self.build(); self.assertEqual([r['status'] for r in b['units']], ['built', 'cached'])
        self.assertEqual([r['sha256'] for r in a['units']], [r['sha256'] for r in b['units']])
        self.desc['option_sets']['default']['options'] = ['-O1']
        self.assertEqual([r['status'] for r in self.build()['units']], ['built']*2)
        self.identity['image'] = 'another image'
        c = self.build(); self.assertEqual([r['status'] for r in c['units']], ['built']*2)
        Path(c['units'][0]['object']).write_bytes(b'partial')
        self.assertEqual([r['status'] for r in self.build()['units']], ['built', 'cached'])

    def test_compile_failure_other_units_and_logs_and_source_absence(self):
        self.fail.add('u0.cpp')
        result = self.build()
        self.assertEqual([r['status'] for r in result['units']], ['failed', 'built'])
        self.assertIn('compile failed', Path(result['units'][0]['log']).read_text())
        self.fail.clear()
        self.assertEqual([r['status'] for r in self.build()['units']], ['built', 'cached'])
        next(iter(self.desc['units'].values()))['source'] = ''
        result = self.build(); measured = self.measure(result)
        self.assertEqual(result['units'][0]['status'], 'no source')
        self.assertEqual(measured['joint']['state'], 'partial')
        self.assertEqual(measured['ledger'][0]['state'], 'todo')
        self.assertTrue(measured['joint']['uncovered'])

    def test_interrupt_before_receipt_never_reuses_partial_object(self):
        with patch.object(build, 'atomic_json', side_effect=KeyboardInterrupt):
            with self.assertRaises(KeyboardInterrupt): self.build()
        self.assertEqual([r['status'] for r in self.build()['units']], ['built']*2)

    def test_unit_selection_and_dependency_escaping(self):
        selection = [next(iter(self.desc['units']))]
        self.assertEqual(len(self.build(units=selection)['units']), 1)
        self.assertEqual(build.dependencies('unit.o: /checkout/a\\ b.h \\\n /kit/one\\#two /kit/$$x\n'),
                         ['/checkout/a b.h', '/kit/$x', '/kit/one#two'])
        with self.assertRaises(ReconError): build.dependencies('nothing')

    def test_a_seeded_command_runs_in_the_source_folder_and_names_the_source_from_there(self):
        spec = dict(compiler='cc', options=['-O2'], includes=['src', 'include'])
        self.assertEqual(build.command(spec, 'src/a/u0.cpp'),
                         ['cc', '-O2', '-I', '/checkout/src', '-I', '/checkout/include', '-MD', '-MF', 'unit.d',
                          '-MT', 'unit.o', '-c', '/checkout/src/a/u0.cpp', '-o', 'unit.o'])
        self.assertEqual(build.command(spec, 'src/a/u0.cpp', '12345678'),
                         ['sh', '-c', 'cd /checkout/src && exec "$@"', 'compile', 'cc', '-O2',
                          '-frandom-seed=12345678', '-I', '/checkout/src', '-I', '/checkout/include', '-MD', '-MF',
                          '/work/unit.d', '-MT', 'unit.o', '-c', 'a/u0.cpp', '-o', '/work/unit.o'])
        with self.assertRaises(ReconError):
            build.command(spec, 'landed/a/u0.cpp', '12345678')
        self.assertEqual(build.dependencies('unit.o: a/u0.cpp /checkout/a.h ../b.h\n', '/checkout/src/'),
                         ['/checkout/a.h', '/checkout/src/../b.h', '/checkout/src/a/u0.cpp'])

    def test_a_seeded_unit_is_built_cached_and_rebuilt_for_another_seed(self):
        key = next(iter(self.desc['units']))
        (self.root/'src/a').mkdir(parents=True)
        (self.root/'src/a/u0.cpp').write_text('base')
        (self.root/'src/a/near.h').write_text('near')
        self.desc['units'][key].update(source='src/a/u0.cpp', seed='12345678')
        commands = []

        def compile_step(config, kit, command, work):
            commands.append(command)
            (work/'unit.o').write_bytes(self.objects['u0.cpp'])
            (work/'unit.d').write_text('unit.o: a/u0.cpp a/near.h /checkout/header.h\n')
            return SimpleNamespace(returncode=0, stdout='')

        def run():
            atomic_json(self.description, self.desc)
            with patch.object(build, 'compile_step', compile_step):
                return build.build(self.config, 'mini', units=[key], description=self.description,
                                   identity_fn=lambda *_: self.identity)['units'][0]
        row = run()
        self.assertEqual(row['status'], 'built')
        self.assertEqual(commands, [build.command(self.desc['option_sets']['default'], 'src/a/u0.cpp', '12345678')[:-4]
                                    + [step, 'a/u0.cpp', '-o', '/work/unit.'+suffix]
                                    for step, suffix in (('-E', 'i'), ('-c', 'o'))])
        self.assertEqual({k: v['path'] for k, v in row['dependencies'].items()},
                         {'/checkout/'+n: '/checkout/'+n for n in ('src/a/u0.cpp', 'src/a/near.h', 'header.h')})
        self.assertEqual(run()['status'], 'cached')
        (self.root/'src/a/near.h').write_text('changed')
        self.assertEqual(run()['status'], 'built')
        self.desc['units'][key]['seed'] = '87654321'
        self.assertEqual(run()['status'], 'built')
        del self.desc['units'][key]['seed']
        commands.clear()
        # Without a seed the compiler is not started in the source folder, so a relative name has no origin.
        self.assertEqual(run()['status'], 'failed')
        self.assertEqual(commands, [['cc', '-O2', '-MD', '-MF', 'unit.d', '-MT', 'unit.o', '-E',
                                     '/checkout/src/a/u0.cpp', '-o', 'unit.i']])

    def test_header_shadowing_and_removal_in_each_search_location(self):
        selection = [next(iter(self.desc['units']))]
        unit = self.desc['units'][selection[0]]
        for location in ('source', 'earlier include', 'including header'):
            with self.subTest(location=location), tempfile.TemporaryDirectory(dir=self.root) as temporary:
                base = Path(temporary)
                src, early, headers, late = [base/n for n in ('src', 'early', 'headers', 'late')]
                for folder in (src, early, headers, late): folder.mkdir()
                source = src/'u0.cpp'; source.write_text('include')
                outer = headers/'outer.h'; outer.write_text('nested include')
                (late/'pick.h').write_text('1')
                unit['source'] = str(source.relative_to(self.root))
                self.desc['option_sets']['default']['includes'] = [
                    str(folder.relative_to(self.root)) for folder in (early, headers, late)]
                shadow = {'source': src, 'earlier include': early, 'including header': headers}[location]/'pick.h'
                def compile_step(config, kit, command, work):
                    including = outer if location == 'including header' else source
                    chosen = next(folder/'pick.h' for folder in (including.parent, early, headers, late)
                                  if (folder/'pick.h').exists())
                    o = Writer(1); sec = o.section('.text', bytes([int(chosen.read_text())]), flags=6)
                    o.symbol('u0.cpp', binding=0, kind=4, section=0xfff1)
                    o.symbol('f0', 0, 1, binding=0, section=sec)
                    (work/'unit.o').write_bytes(o.build())
                    deps = [source, chosen]+([outer] if location == 'including header' else [])
                    (work/'unit.d').write_text('unit.o: '+' '.join('/checkout/'+str(p.relative_to(self.root)) for p in deps))
                    return SimpleNamespace(returncode=0, stdout='')
                atomic_json(self.description, self.desc)
                with patch.object(build, 'compile_step', compile_step):
                    def run():
                        return build.build(self.config, 'mini', units=selection, description=self.description,
                                           identity_fn=lambda *_: self.identity)['units'][0]
                    first = run(); self.assertEqual(first['status'], 'built', first)
                    self.assertEqual(run()['status'], 'cached')
                    shadow.write_text('2')
                    changed = run(); self.assertEqual(changed['status'], 'built', changed)
                    self.assertNotEqual(first['sha256'], changed['sha256'])
                    self.assertEqual(run()['status'], 'cached')
                    shadow.unlink()
                    removed = run(); self.assertEqual(removed['status'], 'built', removed)
                    self.assertEqual(removed['sha256'], first['sha256'])
                    self.assertEqual(run()['status'], 'cached')
                    # Equal bytes at a new spelling can still change __FILE__.
                    shadow.symlink_to(late/'pick.h')
                    self.assertEqual(run()['status'], 'built')
                    self.assertEqual(run()['status'], 'cached')

    def test_header_changed_during_compile_never_gets_receipt(self):
        selection = [next(iter(self.desc['units']))]
        atomic_json(self.description, self.desc)
        def compile_step(config, kit, command, work):
            result = self.fake_compile(config, kit, command, work)
            if '-c' in command:
                (self.root/'header.h').write_text('changed during compile')
            return result
        with patch.object(build, 'compile_step', compile_step):
            row = build.build(self.config, 'mini', units=selection, description=self.description,
                              identity_fn=lambda *_: self.identity)['units'][0]
        self.assertEqual(row['status'], 'failed', row)
        self.assertIn('dependencies changed during compile', row['reason'])
        self.assertFalse(list((self.root/'cache/build').rglob('receipt.json')))
        self.assertEqual(self.build(units=selection)['units'][0]['status'], 'built')

    def test_dependency_set_changed_during_compile_never_gets_receipt(self):
        selection = [next(iter(self.desc['units']))]
        atomic_json(self.description, self.desc)
        def compile_step(config, kit, command, work):
            result = self.fake_compile(config, kit, command, work)
            if '-c' in command:
                (self.root/'shadow.h').write_text('new shadow')
                path = work/'unit.d'
                path.write_text(path.read_text().replace('/checkout/header.h', '/checkout/shadow.h'))
            return result
        with patch.object(build, 'compile_step', compile_step):
            row = build.build(self.config, 'mini', units=selection, description=self.description,
                              identity_fn=lambda *_: self.identity)['units'][0]
        self.assertEqual(row['status'], 'failed', row)
        self.assertIn('dependencies changed during compile', row['reason'])
        self.assertFalse(list((self.root/'cache/build').rglob('receipt.json')))

    def test_dependency_paths_normalise_inside_checkout_and_refuse_escape(self):
        (self.root/'sub').mkdir()
        self.assertEqual(build.dependency_hashes(self.root, ['/checkout/sub/../header.h']),
                         {'/checkout/sub/../header.h': dict(path='/checkout/header.h',
                                                         sha256=build.file_hash(self.root/'header.h'))})
        with self.assertRaises(ReconError):
            build.dependency_hashes(self.root, ['/checkout/sub/../../outside.h'])
        with self.assertRaises(ReconError):
            build.dependency_hashes(self.root, ['/checkout/../kit/header.h'])
        (self.root/'escape').symlink_to(self.root.parent, target_is_directory=True)
        with self.assertRaises(ReconError):
            build.dependency_hashes(self.root, ['/checkout/escape/outside.h'])
        (self.root/'sub/deeper').mkdir()
        (self.root/'sub/header.h').write_text('nested')
        (self.root/'alias').symlink_to('sub/deeper', target_is_directory=True)
        self.assertEqual(build.dependency_hashes(self.root, ['/checkout/alias/../header.h']),
                         {'/checkout/alias/../header.h': dict(path='/checkout/sub/header.h',
                                                           sha256=build.file_hash(self.root/'sub/header.h'))})
        for name in ('//checkout/header.h', '///checkout/header.h', '/./checkout/header.h',
                     '/kit/../checkout/header.h', '//./checkout/alias/../header.h',
                     '/kit/../checkout/alias/../header.h'):
            with self.subTest(name=name):
                nested = 'alias' in name
                self.assertEqual(build.dependency_hashes(self.root, [name]),
                    {name: dict(path='/checkout/'+('sub/' if nested else '')+'header.h',
                                sha256=build.file_hash(self.root/('sub/header.h' if nested else 'header.h')))})
        for name in ('//work/header.h', '/kit/../work/header.h', '//checkout/../kit/header.h',
                     '/./checkout/escape/outside.h'):
            with self.subTest(name=name), self.assertRaises(ReconError):
                build.dependency_hashes(self.root, [name])

    def test_process_alias_dependencies_are_refused_before_kit_classification(self):
        for name in ('/proc/self/root/checkout/header.h', '/proc/self/cwd/header.h',
                     '/proc/123/root/checkout/header.h', '//proc/123/cwd/header.h',
                     '/kit/../proc/self/root/checkout/header.h', '/proc/self/root/usr/include/header.h'):
            with self.subTest(name=name), self.assertRaisesRegex(ReconError, '/proc'):
                build.dependency_hashes(self.root, [name])

    def test_normalized_checkout_header_edit_rebuilds_and_compile_race_fails(self):
        selection = [next(iter(self.desc['units']))]
        atomic_json(self.description, self.desc)
        for spelling in ('//checkout/header.h', '///checkout/header.h', '/./checkout/header.h',
                         '/kit/../checkout/header.h'):
            with self.subTest(spelling=spelling):
                mutate = False
                def compile_step(config, kit, command, work):
                    result = self.fake_compile(config, kit, command, work)
                    path = work/'unit.d'
                    path.write_text(path.read_text().replace('/checkout/header.h', spelling))
                    if mutate and '-c' in command:
                        (self.root/'header.h').write_text('during compile')
                    return result
                with patch.object(build, 'compile_step', compile_step):
                    def run():
                        return build.build(self.config, 'mini', units=selection, description=self.description,
                                           identity_fn=lambda *_: self.identity)['units'][0]
                    self.assertEqual(run()['status'], 'built')
                    self.assertEqual(run()['status'], 'cached')
                    (self.root/'header.h').write_text(spelling)
                    self.assertEqual(run()['status'], 'built')
                    self.assertEqual(run()['status'], 'cached')
                    (self.root/'header.h').write_text('before compile')
                    mutate = True
                    row = run()
                    self.assertEqual(row['status'], 'failed', row)
                    self.assertIn('dependencies changed during compile', row['reason'])

    def test_compile_accepts_dependency_that_climbs_within_checkout(self):
        (self.root/'sub').mkdir()
        selection = [next(iter(self.desc['units']))]
        original = self.fake_compile
        def compile_step(config, kit, command, work):
            result = original(config, kit, command, work)
            path = work/'unit.d'
            path.write_text(path.read_text().replace('/checkout/header.h', '/checkout/sub/../header.h'))
            return result
        atomic_json(self.description, self.desc)
        with patch.object(build, 'compile_step', compile_step):
            def run():
                return build.build(self.config, 'mini', units=selection, description=self.description,
                                   identity_fn=lambda *_: self.identity)['units'][0]
            self.assertEqual(run()['status'], 'built')
            self.assertEqual(run()['status'], 'cached')

    def test_description_wrong_types_are_unusable(self):
        key = next(iter(self.desc['units']))
        cases = [('units', key, field, bad) for field in ('option_set', 'input', 'member')
                 for bad in (None, [], {}, 1)]
        cases += [('option_sets', 'default', field, bad) for field in ('options', 'includes')
                  for bad in (None, 'text', {}, [1], [[]])]
        for section, entry, field, bad in cases:
            with self.subTest(section=section, field=field, bad=bad):
                desc = copy.deepcopy(self.desc); desc[section][entry][field] = bad
                atomic_json(self.description, desc)
                with self.assertRaises(ReconError):
                    build.build(self.config, 'mini', description=self.description)
        for bad in (None, [], 'text', {'c++': []}, {'c++': {}}):
            with self.subTest(defaults=bad):
                desc = copy.deepcopy(self.desc); desc['defaults'] = bad
                with self.assertRaises(ReconError): build.validate_description(desc)

    def test_a_seed_is_a_short_word_of_letters_and_digits(self):
        key = next(iter(self.desc['units']))
        for seed, valid in (('12345678', True), ('0llllllj8', True), ('', False), ('a b', False), ('1'*17, False),
                            ('1\n', False), ('-x', False), (1, False), (None, False), (['1'], False)):
            with self.subTest(seed=seed):
                desc = copy.deepcopy(self.desc); desc['units'][key]['seed'] = seed
                if valid:
                    self.assertIs(build.validate_description(desc), desc)
                else:
                    with self.assertRaises(ReconError): build.validate_description(desc)

    def test_gate_reports_library_kind_and_other_unsupported_states(self):
        measured = self.measure(self.build())
        ledger, units = self.root/'ledger.csv', self.root/'units.csv'
        def findings(stored):
            ledger.write_text(judge.csv_text(stored['ledger'], judge.LEDGER_FIELDS))
            units.write_text(judge.csv_text(stored['units'], judge.UNIT_FIELDS))
            return judge.regressions(measured, ledger, units)
        for actual in ('todo', 'near', 'exact'):
            with self.subTest(actual=actual):
                measured['ledger'][0]['state'] = actual
                stored = copy.deepcopy(measured); stored['ledger'][0]['state'] = 'library'
                self.assertIn('kind mismatch', findings(stored)[0])
        for actual in ('no source', 'failed', 'unverified', 'different', 'complete'):
            with self.subTest(unit=actual):
                measured['units'][0]['verdict'] = actual
                stored = copy.deepcopy(measured); stored['units'][0].update(kind='library', verdict='library')
                self.assertTrue(any('kind mismatch' in f for f in findings(stored)))
        stored = copy.deepcopy(measured); stored['units'][0]['verdict'] = 'different'
        self.assertIn('unit '+stored['units'][0]['unit'], findings(stored))
        measured['ledger'][0]['state'] = 'library'
        measured['units'][0].update(kind='library', verdict='library')
        stored = copy.deepcopy(measured); stored['ledger'][0]['state'] = 'todo'
        stored['units'][0].update(kind='source', verdict='unverified')
        self.assertEqual(sum('kind mismatch' in f for f in findings(stored)), 2)
        measured['ledger'][0]['state'] = 'todo'
        stored = copy.deepcopy(measured); stored['ledger'][0]['state'] = 'near'
        self.assertTrue(any(f.startswith('function f0 ') for f in findings(stored)))

    def test_cli_gate_library_mismatches_exit_one(self):
        manifest = self.root/'cache/build/mini/manifest.json'
        ledger, units = self.root/'ledger.csv', self.root/'units.csv'
        args = ['all', '--program', str(self.program), '--manifest', str(manifest),
                '--ledger', str(ledger), '--units', str(units), '--check']
        first_unit = next(iter(self.desc['units'].values()))
        for state in ('exact', 'near', 'todo'):
            with self.subTest(state=state):
                (self.root/'u0.cpp').write_text('change' if state == 'near' else 'base')
                first_unit['source'] = '' if state == 'todo' else 'u0.cpp'
                measured = self.measure(self.build())
                self.assertEqual(measured['ledger'][0]['state'], state)
                measured['ledger'][0]['state'] = 'library'
                measured['units'][0].update(kind='library', verdict='library')
                ledger.write_text(judge.csv_text(measured['ledger'], judge.LEDGER_FIELDS))
                units.write_text(judge.csv_text(measured['units'], judge.UNIT_FIELDS))
                with redirect_stdout(io.StringIO()) as output:
                    self.assertEqual(main(args), 1)
                self.assertIn('function f0 ', output.getvalue())
                self.assertIn('unit '+next(iter(self.desc['units'])), output.getvalue())
                self.assertEqual(output.getvalue().count('kind mismatch'), 2)

    def test_ledger_base_change_check_and_determinism(self):
        result = self.measure(self.build())
        self.assertEqual(result['joint']['state'], 'closed', result['joint'])
        self.assertTrue(all(r['state'] == 'exact' for r in result['ledger']))
        self.assertTrue(all(r['verdict'] == 'complete' for r in result['units']))
        ledger, units = self.root/'ledger.csv', self.root/'units.csv'
        ledger.write_text(judge.csv_text(result['ledger'], judge.LEDGER_FIELDS))
        units.write_text(judge.csv_text(result['units'], judge.UNIT_FIELDS))
        self.assertEqual(judge.regressions(result, ledger, units), [])
        self.assertEqual(result, self.measure(self.build()))
        (self.root/'u0.cpp').write_text('change')
        changed = self.measure(self.build())
        self.assertEqual(changed['ledger'][0]['state'], 'near')
        self.assertLess(changed['ledger'][0]['percentage'], 100)
        self.assertEqual(changed['ledger'][1], result['ledger'][1])
        self.assertEqual(changed['units'][0]['verdict'], 'different')
        self.assertIn('f0', judge.regressions(changed, ledger, units)[0])

    def test_cli_check_writes_nothing_and_does_not_trust_digests(self):
        self.build()
        manifest = self.root/'cache/build/mini/manifest.json'
        args = ['all', '--program', str(self.program), '--manifest', str(manifest), '--ledger',
                str(self.root/'ledger.csv'), '--units', str(self.root/'units.csv'),
                '--progress', str(self.root/'progress.md')]
        with redirect_stdout(io.StringIO()): self.assertEqual(main(args), 0)
        before = {p: p.read_bytes() for p in self.root.rglob('*') if p.is_file()}
        with redirect_stdout(io.StringIO()) as output: self.assertEqual(main(args+['--check']), 0)
        self.assertIn('0 overclaims', output.getvalue())
        self.assertEqual(before, {p: p.read_bytes() for p in self.root.rglob('*') if p.is_file()})
        result = json.loads(manifest.read_text()); result['units'][0]['sha256'] = '0'*64
        atomic_json(manifest, result)
        with redirect_stdout(io.StringIO()): self.assertEqual(main(args), 2)

    def test_library_archive_member_extraction_is_cached_by_kit_identity(self):
        unit = next(iter(self.desc['units'].values()))
        unit.update(kind='library', source='', input='/kit/libstart.a', member='start.o')
        atomic_json(self.description, self.desc)
        calls = []
        def compile_step(config, kit, command, work):
            calls.append(command)
            if command[0] == 'sh':
                self.assertEqual(command, ['sh', '-c', 'exec \"$@\" > unit.o', 'extract',
                                           'ar', 'p', '/kit/libstart.a', 'start.o'])
                (work/'unit.o').write_bytes(self.objects['u0.cpp'])
                return SimpleNamespace(returncode=0, stdout='extract diagnostics')
            return self.fake_compile(config, kit, command, work)
        with patch.object(build, 'compile_step', compile_step):
            a = build.build(self.config, 'mini', description=self.description, identity_fn=lambda *_: self.identity)
            b = build.build(self.config, 'mini', description=self.description, identity_fn=lambda *_: self.identity)
        self.assertEqual([r['status'] for r in a['units']], ['library', 'built'])
        self.assertEqual([r['status'] for r in b['units']], ['library', 'cached'])
        self.assertEqual(len(calls), 4)  # extraction, scan/compile, cached scan
        self.assertEqual(self.measure(a)['joint']['state'], 'closed')

    def test_missing_function_is_todo_even_when_unit_has_object(self):
        result = self.build()
        obj = Writer(1); obj.section('.text', b'\x01', flags=6)
        obj.symbol('u0.cpp', binding=0, kind=4, section=0xfff1)
        row = result['units'][0]; data = obj.build()
        Path(row['object']).write_bytes(data); row['sha256'] = hashlib.sha256(data).hexdigest()
        self.assertEqual(self.measure(result)['ledger'][0]['state'], 'todo')

    def test_empty_manifest_all_todo_and_partial_and_library_other_inputs(self):
        measured = judge.measure(self.p, [])
        self.assertTrue(all(r['state'] == 'todo' for r in measured['ledger']))
        self.assertEqual(measured['joint']['state'], 'partial')
        result = self.build(); result['units'][0].update(kind='library', status='library')
        measured = self.measure(result)
        self.assertEqual(measured['joint']['state'], 'closed', measured['joint'])
        self.assertEqual(measured['ledger'][0]['state'], 'library')


class MiniTargetTests(unittest.TestCase):
    def test_five_scenarios_with_fake_compile_and_four_file_fixture(self):
        from support import PACKAGE_ROOT
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root/'tests/fixtures/unit'; source.mkdir(parents=True)
            for path in (PACKAGE_ROOT/'tests/fixtures/unit').iterdir():
                (source/path.name).write_bytes(path.read_bytes())
            p = Writer(2); pt = p.section('.text', bytes([1, 2, 3, 4]), address=0x1000, flags=6)
            for n, name in enumerate(buildcheck.unitcheck.FILES):
                p.symbol(name, binding=0, kind=4, section=0xfff1)
                p.symbol('unit_one' if n == 0 else 'f'+str(n), 0x1000+n, 1,
                         binding=0, section=pt)
            program = p.build()
            calls = []
            def compile_step(config, kit, command, work):
                name = Path(command[command.index('-c' if '-c' in command else '-E')+1]).name
                calls.append(name)
                text = (config.root/name).read_text()
                if 'this is a compile error' in text:
                    return SimpleNamespace(returncode=1, stdout='error')
                n = buildcheck.unitcheck.FILES.index(name)
                o = Writer(1)
                ot = o.section('.text', bytes([n+1+(7 if name == 'alpha.cpp' and
                                      'int unit_one(int x) { return x + 9; }' in text else 0)]), flags=6)
                o.symbol(name, binding=0, kind=4, section=0xfff1)
                o.symbol('unit_one' if n == 0 else 'f'+str(n), 0, 1, binding=0, section=ot)
                (work/'unit.o').write_bytes(o.build())
                deps = ['/checkout/'+name]+(['/checkout/shared.h'] if name != 'omega.cpp' else [])
                (work/'unit.d').write_text('unit.o: '+' '.join(deps))
                return SimpleNamespace(returncode=0, stdout='')
            with patch.object(build, 'compile_step', compile_step), patch.object(build, 'kit_identity',
                    return_value=dict(kit='fixture', image='fixture', rootfs='fixture')):
                checks, text = buildcheck.run(SimpleNamespace(root=root), 'fixture', 'cc', program)
            self.assertEqual(len(checks), 8)
            self.assertTrue(all(ok for _, ok in checks), checks)
            self.assertIn('mini changed ledger check exits 1', text)
            self.assertNotIn(str(root), text)
            self.assertEqual(list((root/'cache/work').iterdir()), [])


class LedgerCoverageTests(unittest.TestCase):
    def test_missing_anchorless_record_is_named_partial(self):
        for data in (False, True):
            p, reports, objects, records = fixture(middle=True, data=data)
            with tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary); manifest = []
                for name, obj in objects.items():
                    if name == 'middle.cpp': continue
                    path = root/(name+'.o'); path.write_bytes(obj.data)
                    manifest.append(dict(unit=judge.key(p.symtab[0].table, records[name]), kind='source',
                                         status='built', object=str(path), sha256=hashlib.sha256(obj.data).hexdigest()))
                result = judge.measure(p, manifest)
                self.assertEqual(result['joint']['state'], 'partial', result['joint'])
                self.assertTrue(any(r['name'] == 'middle.cpp' for r in result['joint']['uncovered']), result['joint'])

    def test_gate_caps_output_and_refuses_nonfinite_percentage(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary); p, objects, records = images()
            program = root/'program'; program.write_bytes(p.data)
            manifest = root/'manifest.json'; manifest.write_text('{"version":1,"units":[]}')
            rows = [dict(name='claim'+str(n), file_record='', address=f'0x{n:08x}', unit='',
                         size=1, state='exact', percentage=100) for n in range(45)]
            ledger, units = root/'ledger.csv', root/'units.csv'
            ledger.write_text(judge.csv_text(rows, judge.LEDGER_FIELDS))
            units.write_text(judge.csv_text([], judge.UNIT_FIELDS))
            args = ['all', '--program', str(program), '--manifest', str(manifest), '--ledger', str(ledger),
                    '--units', str(units), '--check']
            with redirect_stdout(io.StringIO()) as output: self.assertEqual(main(args), 1)
            self.assertEqual(len(output.getvalue().splitlines()), 41)
            self.assertIn('45 overclaims', output.getvalue())
            rows[0]['percentage'] = 'nan'
            ledger.write_text(judge.csv_text(rows, judge.LEDGER_FIELDS))
            with redirect_stdout(io.StringIO()): self.assertEqual(main(args), 2)

    def test_repeated_library_file_records_keep_explicit_scope(self):
        p = Writer(2); pt = p.section('.text', b'\x01\x02', flags=6, address=0x1000)
        objects, records = [], []
        for n in range(2):
            records.append(p.symbol('startup.c', binding=0, kind=4, section=0xfff1))
            p.symbol('private', 0x1000+n, 1, binding=0, section=pt)
            o = Writer(1); ot = o.section('.text', bytes([n+1]), flags=6)
            o.symbol('startup.c', binding=0, kind=4, section=0xfff1)
            o.symbol('private', 0, 1, binding=0, section=ot)
            objects.append(o.build())
        program = ELF(p.build())
        with tempfile.TemporaryDirectory() as temporary:
            manifest = []
            for record, data in zip(records, objects):
                path = Path(temporary)/str(record); path.write_bytes(data)
                manifest.append(dict(unit=judge.key(program.symtab[0].table, record), kind='library',
                                     status='library', object=str(path), sha256=hashlib.sha256(data).hexdigest()))
            result = judge.measure(program, manifest)
            self.assertEqual(result['joint']['state'], 'closed', result['joint'])
            self.assertEqual([r['state'] for r in result['ledger']], ['library', 'library'])
            self.assertNotEqual(result['ledger'][0]['file_record'], result['ledger'][1]['file_record'])
