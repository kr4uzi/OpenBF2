"""Existing bodies must earn their result before a paid job can start."""
import json
import sqlite3
from types import SimpleNamespace
from unittest.mock import patch

from recon import comparison, journal, loop, usage, worker_context, workers
from recon.config import ReconError
from support import git
from test_loop import LoopFixture, answer


class ContextTests(LoopFixture):
    def seed(self, body):
        return patch.object(worker_context, 'pinned_body', return_value=(
            dict(file='Code/BF2/unit.cpp', lines=[1, 1], commit=self.commit), body))

    def test_local_expression_can_finish_without_a_model_after_a_reference_miss(self):
        candidate = dict(observation='ev_'+'a'*64, rule='expression'), b'{ return first(7); }'
        self.config.data['tiers'].clear()
        with (self.seed(b'{ return first(9); }'),
              patch.object(comparison.Unit, 'automatic_worker', True, create=True),
              patch('recon.auto_expression.propose', return_value=candidate)):
            report = self.solve(pilot=True)
        self.assertEqual((report['status'], report['runs']), ('exact', []))
        self.assertEqual(report['reference']['earlier']['evidence']['state'], 'different')
        self.assertEqual(report['reference']['observation'], candidate[0]['observation'])
        self.assertIn('first(0)', self.source.read_text())
        self.assertFalse(self.sender.calls)
        self.assertFalse(usage.rows(self.config))

    def test_exact_reference_does_not_trigger_an_expression_attempt(self):
        with (self.seed(b'{ return first(7); }'),
              patch.object(comparison.Unit, 'automatic_worker', True, create=True),
              patch('recon.auto_expression.propose', side_effect=AssertionError)):
            self.assertEqual(self.solve(pilot=True)['status'], 'exact')

    def test_exact_mapped_pilot_skips_even_without_model_configuration(self):
        self.source.write_text(self.source.read_text().replace('first(0)', 'first(7)'))
        self.config.data['tiers'].clear()
        result = self.solve(pilot=True)
        self.assertEqual((result['status'], result['baseline'], result['runs']), ('exact', 'exact', []))
        self.assertFalse(self.sender.calls)
        self.assertFalse(usage.rows(self.config))

    def test_unverified_source_parks_before_paid_work(self):
        self.source.write_text(self.source.read_text().replace('first(0)', 'unsupported(7)'))
        report = self.solve(pilot=True)
        self.assertEqual((report['baseline'], report['status']), ('unverified', 'parked'))
        self.assertTrue(report['reason'])
        self.assertFalse(self.sender.calls)

    def test_reference_match_uses_publication_gate_and_no_worker(self):
        with self.seed(b'{ return first(7); }'):
            report = self.solve(pilot=True)
            self.assertEqual((report['retained'], report['status'], report['runs']), ('reference', 'exact', []))
            self.assertIn('first(0)', self.source.read_text())
            self.assertFalse((self.root/'results').exists())
            with patch.object(journal, 'generated', side_effect=SystemExit), self.assertRaises(SystemExit):
                self.solve()
            self.assertIn('first(0)', self.source.read_text())
            # A new header hash invalidates the saved comparison context.
            self.header.write_text(self.header.read_text()+'\n')
            git(self.root, 'add', 'src')
            git(self.root, 'commit', '-qm', 'header')
            report = self.solve()
        self.assertEqual((report['retained'], report['status'], report['runs']), ('reference', 'exact', []))
        self.assertIn('first(7)', self.source.read_text())
        receipt, = (self.root/'results/functions').glob('*.json')
        self.assertEqual(json.loads(receipt.read_bytes())['after']['state'], 'exact')
        self.assertFalse(self.sender.calls)
        self.assertFalse(usage.rows(self.config))

    def test_current_body_reference_and_slot_map_survive_retry_and_escalation(self):
        self.sender.responses = [answer('{ return first(8); }'), answer('{ return first(8); }')]
        with self.seed(b'{ return first(9); }'), patch.object(
                worker_context.virtual_context, 'render', return_value='## Example slot map\n'):
            report = self.solve(pilot=True)
        self.assertEqual(report['retained'], 'worker')
        self.assertEqual(report['reference']['evidence']['state'], 'different')
        self.assertEqual(report['runs'][0]['attempts'], 2)
        packets = [json.loads(call[0].data)['messages'][1]['content'] for call in self.sender.calls]
        packets += [p.read_text() for p in (self.root/'state/jobs').glob('*/packet/*/packet.md')]
        self.assertEqual(len(packets), 4)
        for packet in packets:
            for text in ('Measured current body', 'first(0)', 'Unverified reference body', 'first(9)',
                         'plain bytes differ', 'Example slot map'):
                self.assertIn(text, packet)
        with patch.object(worker_context, 'pinned_body', side_effect=AssertionError):
            self.assertEqual(report, self.solve(pilot=True))
        self.assertEqual(len(self.sender.calls), 2)

    def test_escalation_reuses_the_initial_packet_and_detects_edits(self):
        self.sender.responses = [answer('{ return first(8); }') for _ in range(2)]
        create = workers.create_job
        def stop(config, tier, *args, **kwargs):
            if tier == 'large':
                raise SystemExit
            return create(config, tier, *args, **kwargs)
        with patch.object(workers, 'create_job', stop), self.assertRaises(SystemExit):
            self.solve(pilot=True)
        saved, = (self.root/'state/comparisons').glob('*/*.md')
        original = saved.read_bytes()
        saved.write_bytes(original+b'changed')
        with self.assertRaisesRegex(ReconError, 'changed saved function packet'):
            self.solve(pilot=True)
        saved.write_bytes(original)
        with patch.object(worker_context, 'enrich', side_effect=AssertionError):
            self.assertEqual(self.solve(pilot=True)['status'], 'exact')
        self.assertEqual(len(self.sender.calls), 2)

    def test_bounded_context_keeps_whole_sections_and_preserves_listing(self):
        unit = comparison.Unit(self.config, self.task, pilot=True)
        function, packet = unit.packet()
        compare = loop.Comparison(unit, unit.measure(), function)
        self.config.data['chat']['packet_bytes'] = len(packet.encode())+80
        text = worker_context.enrich(compare, packet)
        self.assertTrue(text.startswith(packet))
        self.assertIn('Omitted', text)
        self.assertNotIn('first(0)', text)
        self.assertLessEqual(len(text.encode()), self.config.data['chat']['packet_bytes'])

    def test_retention_excludes_regressions_and_prefers_source_on_a_tie(self):
        unit = comparison.Unit(self.config, self.task, pilot=True)
        compare = loop.Comparison(unit, unit.measure(), unit.packet()[0])
        other = compare.evaluate(b'{ return first(8); }')
        self.assertEqual(loop.retained(compare, [other])[0], 'source')
        with patch.object(loop.assessment, 'regressions', return_value=['prior fact']):
            with patch.object(unit, 'measure', return_value=dict(compare.baseline, percentage=99.99)):
                regressing = compare.evaluate(b'{ return first(3); }')
        self.assertEqual(loop.retained(compare, [regressing])[0], 'source')

    def test_pinned_index_requires_correct_method_file_range_and_body_slot(self):
        reference = self.root/'Code/BF2/unit.cpp'
        reference.parent.mkdir(parents=True)
        reference.write_text('namespace app {\nint Unit::size(int n) const\n{ return n + 7; }\n}\n')
        git(self.root, 'add', 'Code')
        git(self.root, 'commit', '-qm', 'pinned')
        self.config.data['reference']['commit'] = git(self.root, 'rev-parse', 'HEAD')
        reference.write_text('uncommitted content')
        function = dict(prototype='app::Unit::size(int) const')
        self.source.write_text('namespace app {\nint Unit::size(int n) const\n'
                               '/* recon:body */ { return 0; } /* end:body */\n}\n')
        def mapped():
            unit = comparison.Unit(self.config, self.task, pilot=True)
            unit.target = SimpleNamespace(name='_ZNK3app4Unit4sizeEi', value=256)
            return unit
        (self.root/'state').mkdir(exist_ok=True)
        db = sqlite3.connect(self.root/'state/recon.db')
        self.addCleanup(db.close)
        db.execute('CREATE TABLE reference_entries(program,address,symbol,file,start,end)')
        db.execute("INSERT INTO reference_entries VALUES('test','0x100','app::Unit::size(int) const',"
                   "'Code/BF2/unit.cpp',2,3)")
        db.commit()
        info, body = worker_context.pinned_body(mapped(), function)
        self.assertEqual((info['lines'], body), ([2, 3], b'{ return n + 7; }'))
        self.source.write_text('namespace app {\nint Unit::size(int n) const\n{ return 0; }\n'
                               'int Unit::other() /* recon:body */ { return 0; } /* end:body */\n}\n')
        with self.assertRaisesRegex(ValueError, 'mapped body'):
            worker_context.pinned_body(mapped(), function)
        db.execute('UPDATE reference_entries SET end=4')
        db.commit()
        with self.assertRaisesRegex(ValueError, 'indexed reference lines'):
            worker_context.pinned_body(mapped(), function)
        db.execute("UPDATE reference_entries SET address='0x101'")
        db.commit()
        with self.assertRaisesRegex(ValueError, 'missing or ambiguous'):
            worker_context.pinned_body(mapped(), function)
