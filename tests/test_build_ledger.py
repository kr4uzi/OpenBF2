"""Build and ledger tests use invented ELF images and a replaceable compile step."""
from contextlib import redirect_stdout
import copy
import hashlib
import io
import json
import os
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF, Unusable
from match.__main__ import main
from match.contributions import gap_symbol, linker_padding
from match.linker import linker_sections
from match.ownership import check_boundaries
from match.unit import compare_unit
from recon import build, buildcheck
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
        for name, kind in (('.dynamic', 6), ('.got', 1), ('.interp', 1), ('.hash', 5),
                           ('.gnu.version', 0x6fffffff), ('.dynstr', 3)):
            section = p.section(name, bytes(4), kind=kind, flags=3, address=0x4000+len(p.sections)*16)
            p.symbol('_DYNAMIC' if name == '.dynamic' else '_GLOBAL_OFFSET_TABLE_' if name == '.got' else '',
                     p.sections[section]['address'], 0, kind=1 if name == '.dynamic' else 0,
                     binding=0, section=section)
    return ELF(p.build()), objects, records


class LinkerRepairs(unittest.TestCase):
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
        source = argv[argv.index('-c')+1]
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
        self.assertEqual(len(calls), 2)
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
                name = Path(command[command.index('-c')+1]).name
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
