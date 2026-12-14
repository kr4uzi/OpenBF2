"""Two invented ELF units exercise header publication. No historical compiler runs."""
import json
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import build, calibration, comparison, headers, journal
from recon.config import Config, ReconError
from recon.util import atomic_json, file_hash
from support import RootCase, git


class HeaderTests(RootCase):
    def setUp(self):
        super().setUp()
        self.configure('[originals]\nia32="."\n[programs.test]\nroot="ia32"\nfile="linked"')
        self.config = Config(self.root)
        for folder in ('src', 'include', 'state'):
            (self.root/folder).mkdir()
        self.header = self.root/'include/shared.h'
        self.header.write_text('struct Shared {};\n')
        self.proposal = self.root/'state/proposal.h'
        self.proposal.write_text('struct Shared { int value; };\n')
        self.request = self.root/'state/header.json'
        linked = Writer(2)
        linked.section('.text', b'\xc3\xc3', address=0x1000, flags=6)
        for offset, name in enumerate(('a.cpp', 'b.cpp')):
            linked.symbol(name, binding=0, kind=4, section=0xfff1)
            linked.symbol('f', 0x1000+offset, 1, binding=0)
            (self.root/'src'/name).write_text('#include "shared.h"\nstatic void f() {}\n')
        original = self.root/'linked'
        original.write_bytes(linked.build())
        self.original_hash = file_hash(original)
        program = ELF.read(original)
        desc = build.refresh(program)
        units = []
        self.names = {}
        for unit, entry in desc['units'].items():
            name = entry['name']
            self.names[unit] = name
            entry['source'] = 'src/'+name
            table, index = unit.split(':')
            units.append(dict(program='test', unit=unit, profile='profile.json',
                              experiment='1', symbol=f'{table}:{int(index)+1}'))
        atomic_json(self.root/'targets/test/build.json', desc)
        self.doc = dict(header='include/shared.h', before_sha256=file_hash(self.header),
                        proposal='state/proposal.h', units=units)
        git(self.root, 'add', 'src', 'include', 'targets')
        git(self.root, 'commit', '-qm', 'mapped sources')
        self.identity = dict(kit='fixture', image='offline', rootfs='fixture')
        self.status, self.fingerprint = 'validated', 'fixture'
        self.pins = {}
        self.calls = []
        for replace in (patch.object(calibration, 'select', side_effect=self.select),
                        patch.object(build, 'kit_identity', return_value=self.identity),
                        patch.object(build, 'compile_step', side_effect=self.compile)):
            self.addCleanup(replace.stop)
            replace.start()

    def select(self, config, path, experiment, unit, *, pilot):
        self.assertFalse(pilot)
        spec = dict(kit='fixture', compiler='fixture', options=[], includes=['include'])
        return dict(status=self.status, fingerprint=self.fingerprint, program='test', pins=self.pins,
                    program_sha256=self.original_hash, unit_name=self.names[unit], language='c++',
                    spec=spec, identity=self.identity, compiler_sha256='fixture')

    def compile(self, config, kit, command, work):
        source = command[-3]
        name = Path(source).name
        header = 'src/shared.h' if (config.root/'src/shared.h').exists() else 'include/shared.h'
        text = (config.root/header).read_text()
        self.calls.append((name, header))
        (work/'unit.d').write_text(f'unit.o: {source} /checkout/{header}\n')
        if '-c' in command:
            second = name == 'b.cpp'
            if second and 'bad_source' in text:
                return SimpleNamespace(returncode=1, stdout='fixture diagnostic')
            if second and 'edit_real_source' in text:
                (self.root/'src/a.cpp').write_text('unrelated edit')
            obj = Writer(1)
            obj.section('.text', b'\xcc' if second and 'regress' in text else b'\xc3', flags=6)
            obj.symbol(name, binding=0, kind=4, section=0xfff1)
            obj.symbol('f', 0, 1, binding=int(second and 'wrong_binding' in text))
            (work/'unit.o').write_bytes(obj.build())
        return SimpleNamespace(returncode=0, stdout='')

    def apply(self):
        atomic_json(self.request, self.doc)
        with journal.run_lock(self.root):
            return headers.apply_header(self.config, self.request)

    def test_new_include_shadows_old_header_for_both_units(self):
        self.doc.update(header='src/shared.h', before_sha256=None)
        result = self.apply()
        self.assertEqual(result['status'], 'applied')
        self.assertEqual(set(self.calls), {(n, h) for n in self.names.values()
                                          for h in ('include/shared.h', 'src/shared.h')})
        saved = json.loads((self.root/result['receipt']).read_bytes())
        self.assertTrue(saved['applied'])
        self.assertEqual(saved['after_sha256'], file_hash(self.root/'src/shared.h'))
        self.assertEqual(len(saved['units']), 2)
        for row in saved['units']:
            self.assertTrue(any(' function ' in fact for fact in row['after']['facts']))
            self.assertIn('/checkout/include/shared.h', row['before']['dependencies'])
            self.assertIn('/checkout/src/shared.h', row['after']['dependencies'])
        self.assertEqual(self.apply()['status'], 'already-applied')
        self.fingerprint = 'stale'
        with self.assertRaisesRegex(ReconError, 'stale'):
            self.apply()

    def test_second_unit_failure_stops_publication(self):
        for text, message in [('regress', 'regression'), ('wrong_binding', 'unverified'),
                              ('bad_source', 'fixture diagnostic')]:
            with self.subTest(text=text), self.assertRaisesRegex(ReconError, message):
                self.proposal.write_text('struct '+text+' {};\n')
                self.apply()
        self.assertEqual(file_hash(self.header), self.doc['before_sha256'])
        self.assertFalse((self.root/'results').exists())

    def test_fail_closed_on_incomplete_selection_invalid_profile_or_stale_preimage(self):
        item = self.doc['units'].pop()
        with self.assertRaisesRegex(ReconError, 'all mapped'):
            self.apply()
        self.doc['units'].append(item)
        self.status = 'measured'
        with self.assertRaisesRegex(ReconError, 'validated'):
            self.apply()
        self.doc['before_sha256'] = '0'*64
        with self.assertRaisesRegex(ReconError, 'preimage'):
            self.apply()
        self.assertFalse(self.calls)

    def test_foreign_work_survives_late_edit(self):
        self.proposal.write_text('struct edit_real_source {};\n')
        with self.assertRaisesRegex(ReconError, 'stale|changed'):
            self.apply()
        self.assertEqual((self.root/'src/a.cpp').read_text(), 'unrelated edit')
        self.assertEqual(file_hash(self.header), self.doc['before_sha256'])
        self.assertFalse((self.root/'results').exists())

    def test_baseline_must_still_prove_a_prior_receipt(self):
        unit = comparison.Unit(self.config, self.doc['units'][1])
        measured = unit.measure()
        self.assertEqual(measured['state'], 'exact')
        atomic_json(self.root/'results/functions/earlier.json', dict(identity=unit.identity, after=measured))
        self.header.write_text('struct regress {};\n')
        git(self.root, 'add', 'include', 'results')
        git(self.root, 'commit', '-qm', 'different baseline')
        self.doc['before_sha256'] = file_hash(self.header)
        with self.assertRaisesRegex(ReconError, 'baseline lost verified facts'):
            self.apply()
        self.assertEqual(file_hash(self.header), self.doc['before_sha256'])
        self.assertFalse((self.root/'results/headers').exists())

    def test_new_header_facts_survive_later_edits_without_function_receipts(self):
        self.header.write_text('struct regress {};\n')
        git(self.root, 'add', 'include')
        git(self.root, 'commit', '-qm', 'incomplete source')
        self.doc['before_sha256'] = file_hash(self.header)
        first = self.apply()
        rows = json.loads((self.root/first['receipt']).read_bytes())['units']
        self.assertEqual((rows[1]['before']['state'], rows[1]['after']['state']), ('different', 'exact'))
        self.doc['before_sha256'] = file_hash(self.header)
        self.proposal.write_text('struct Shared { int value, other; };\n')
        second = self.apply()
        self.assertEqual({str(path.relative_to(self.root)) for path, _ in headers.accepted_units(self.root)},
                         {first['receipt'], second['receipt']})
        self.assertFalse((self.root/'results/functions').exists())
        self.header.write_text('struct regress_again {};\n')
        git(self.root, 'add', 'include', 'results')
        git(self.root, 'commit', '-qm', 'changed baseline')
        self.doc['before_sha256'] = file_hash(self.header)
        with self.assertRaisesRegex(ReconError, 'baseline lost verified facts'):
            self.apply()
        self.assertEqual(file_hash(self.header), self.doc['before_sha256'])

    def test_pending_function_integration_blocks_a_header_edit(self):
        session = self.root/'state/loops/unit.json'
        atomic_json(session, dict(pending=dict(identity=dict(source='src/b.cpp'))))
        with self.assertRaisesRegex(ReconError, 'pending function integration'):
            self.apply()
        self.assertFalse(self.calls)
        self.assertEqual(file_hash(self.header), self.doc['before_sha256'])
        atomic_json(session, dict(integrated=file_hash(self.root/'src/b.cpp')))
        self.assertEqual(self.apply()['status'], 'applied')

    def test_unmapping_an_accepted_unit_does_not_bypass_its_checks(self):
        self.apply()
        removed = self.doc['units'].pop()
        description = self.root/'targets/test/build.json'
        units = json.loads(description.read_bytes())
        units['units'][removed['unit']]['source'] = ''
        atomic_json(description, units)
        git(self.root, 'add', 'include', 'results', 'targets')
        git(self.root, 'commit', '-qm', 'dropped mapping')
        self.doc['before_sha256'] = file_hash(self.header)
        self.proposal.write_text('struct regress {};\n')
        with self.assertRaisesRegex(ReconError, 'missing source mapping'):
            self.apply()
        self.assertEqual(file_hash(self.header), self.doc['before_sha256'])

    def test_edit_cannot_invalidate_its_own_calibration(self):
        self.pins['include/shared.h'] = file_hash(self.header)
        with self.assertRaisesRegex(ReconError, 'pinned calibration'):
            self.apply()
        self.assertFalse(self.calls)

    def test_unused_header_has_no_comparison_evidence(self):
        self.doc.update(header='include/unused.h', before_sha256=None)
        with self.assertRaisesRegex(ReconError, 'no mapped unit used'):
            self.apply()
        self.assertFalse((self.root/'include/unused.h').exists())

    def test_forbidden_proposal_and_output_paths(self):
        self.proposal.write_text('#pragma pack(1)\n')
        with self.assertRaisesRegex(ReconError, 'preprocessor'):
            self.apply()
        self.proposal.unlink()
        self.proposal.symlink_to(self.header)
        with self.assertRaisesRegex(ReconError, 'without links'):
            self.apply()
        self.doc['header'] = 'src/a.cpp'
        with self.assertRaisesRegex(ReconError, 'expected a header'):
            self.apply()
        result = self.cli('worker', 'header', 'state/header.json')
        self.assertEqual(result.returncode, 2)
        self.assertIn('expected a header', result.stderr)

    def test_interrupt_at_source_publication_then_resume(self):
        publish = journal.generated
        def interrupt(root, name, data):
            if name == self.doc['header']:
                raise KeyboardInterrupt
            publish(root, name, data)
        with patch.object(journal, 'generated', side_effect=interrupt), self.assertRaises(KeyboardInterrupt):
            self.apply()
        self.assertEqual(file_hash(self.header), self.doc['before_sha256'])
        self.assertEqual(list(headers.accepted_units(self.root)), [])
        with self.assertRaisesRegex(ReconError, 'pending header'):
            headers.refuse_pending_header(self.root)
        self.assertEqual(self.apply()['status'], 'applied')
        self.assertEqual(self.apply()['status'], 'already-applied')
        self.assertEqual(len(list((self.root/'results/headers').glob('*.json'))), 1)

    def test_interrupt_after_publication_requires_measured_replay(self):
        publish = journal.generated
        def interrupt(root, name, data):
            if name.startswith('results/headers/') and json.loads(data)['applied']:
                raise KeyboardInterrupt
            publish(root, name, data)
        with patch.object(journal, 'generated', side_effect=interrupt), self.assertRaises(KeyboardInterrupt):
            self.apply()
        self.assertEqual(file_hash(self.header), file_hash(self.proposal))
        self.assertEqual(list(headers.accepted_units(self.root)), [])
        with self.assertRaisesRegex(ReconError, 'pending header'):
            headers.refuse_pending_header(self.root)
        self.fingerprint = 'stale'
        with self.assertRaisesRegex(ReconError, 'stale'):
            self.apply()
        self.assertEqual(list(headers.accepted_units(self.root)), [])
        self.fingerprint = 'fixture'
        self.assertEqual(self.apply()['status'], 'already-applied')
        headers.refuse_pending_header(self.root)
        self.assertEqual(len(list(headers.accepted_units(self.root))), 2)
