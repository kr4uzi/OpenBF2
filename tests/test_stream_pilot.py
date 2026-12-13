"""Pilot transport and recovery with an invented ELF and offline responses."""
from unittest.mock import patch

from recon import chat, comparison, journal, loop, usage
import stream_pilot
from test_loop import LoopFixture, answer


class StreamPilotTests(LoopFixture):
    def pilot(self, send=False):
        with journal.run_lock(self.root):
            unit = comparison.Unit(self.config, self.task, pilot=True)
            function, packet = unit.packet()
            (self.root/'packet.md').write_text(packet)
            compare = loop.Comparison(unit, unit.measure(), function)
            with patch.object(stream_pilot, 'prepare', return_value=(compare, packet)):
                return stream_pilot.run(self.config, 'skip', send)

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
