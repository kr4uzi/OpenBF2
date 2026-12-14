"""Pilot transport and recovery with an invented ELF and offline responses."""
from unittest.mock import patch

from recon import chat, comparison, journal, loop, usage
import stream_pilot
from test_loop import LoopFixture, answer


class StreamPilotTests(LoopFixture):
    def pilot(self, send=False, source_first=False):
        with journal.run_lock(self.root):
            unit = comparison.Unit(self.config, self.task, pilot=True)
            function, packet = unit.packet()
            (self.root/'packet.md').write_text(packet)
            compare = loop.Comparison(unit, unit.measure(), function)
            with patch.object(stream_pilot, 'prepare', return_value=(compare, packet)):
                name = 'write' if source_first else 'skip'
                return stream_pilot.run(self.config, name, send, source_first=source_first)

    def test_separate_targets_and_whole_source_body(self):
        self.assertFalse(set(stream_pilot.TARGETS) & set(stream_pilot.SOURCE_FIRST))
        signature = 'int T::f()'
        raw = b'int T::f()\n{\n    if (x)\n    {\n        return x;\n    }\n    return 3;\n}\n'
        marked, body = stream_pilot.mark(raw, signature, True)
        self.assertIn(b'return 3;', body)
        self.assertEqual(marked.replace(b'/* recon:target */ ', b'').replace(b' /* end:target */', b''), raw)
        original, stub = stream_pilot.mark(raw, signature, False)
        self.assertEqual(stub, b'{ return 0; }')
        self.assertNotIn(b'return 3;', original)

    def test_source_match_skips_even_route_selection(self):
        self.source.write_text(self.source.read_text().replace('first(0)', 'first(7)'))
        with patch('recon.workers.tier_for', side_effect=AssertionError('selected a model')):
            report = self.pilot(True, source_first=True)
        self.assertEqual(report['worker']['runs'], 0)
        self.assertEqual(report['retained'], 'source')
        self.assertEqual(report['best']['state'], 'exact')
        self.assertFalse(self.sender.calls)
        self.assertFalse(usage.rows(self.config))

    def test_source_retained_on_tie_with_replay(self):
        self.sender.responses = [answer('{ return first(8); }') for _ in range(2)]
        self.assertEqual(self.pilot(source_first=True)['retained'], 'source')
        report = self.pilot(True, source_first=True)
        self.assertEqual(report['retained'], 'source')
        self.assertNotEqual(report['best']['candidate'], report['worker_best']['candidate'])
        self.assertEqual(self.pilot(True, source_first=True), report)
        self.assertEqual(len(self.sender.calls), 2)

    def test_worker_improvement_is_rechecked_without_publication(self):
        self.sender.responses = [answer('{ return first(7); }')]
        report = self.pilot(True, source_first=True)
        self.assertEqual(report['retained'], 'worker')
        self.assertEqual(report['best']['state'], 'exact')
        self.assertEqual(report['worker']['runs'], 1)
        self.assertFalse(report['published'])
        self.assertIn('return first(0)', self.source.read_text())

    def test_dry_run_and_resume_saved_response(self):
        self.assertEqual(self.pilot()['baseline'], 'different')
        self.assertFalse(self.sender.calls)
        self.sender.responses = [answer('{ return first(7); }')]
        with patch.object(chat, 'parse', side_effect=SystemExit), self.assertRaises(SystemExit):
            self.pilot(True)
        result = self.pilot(True)
        self.assertEqual(result['best']['state'], 'exact')
        self.assertEqual(self.pilot(True), result)
        self.assertEqual(len(self.sender.calls), 1)
        row, = usage.rows(self.config)
        self.assertTrue(row['trial'] and row['pilot'])
        self.assertFalse((self.root/'results').exists())
        self.assertIn('return first(0)', self.source.read_text())
        self.task['declarations'] += ' int changed();'
        with self.assertRaisesRegex(ValueError, 'saved pilot differs'):
            self.pilot(True)
        self.assertEqual(len(self.sender.calls), 1)

    def test_three_attempts_without_escalation(self):
        self.config.data['tiers']['small']['attempts'] = 5
        self.sender.responses = [answer('{ return first(8); }') for _ in range(3)]
        result = self.pilot(True)
        self.assertEqual(result['worker']['runs'], 3)
        self.assertEqual(result['best']['state'], 'different')
        self.assertEqual(self.pilot(True), result)
        self.assertEqual(len(self.sender.calls), 3)
        self.assertEqual(len(usage.rows(self.config)), 3)
