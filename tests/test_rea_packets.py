"""Synthetic analysis CLI and injected replies for automatic worker packets."""
import json
from unittest.mock import Mock, patch

from recon import auto, comparison, loop, rea, rea_index, rea_types, worker_context, workers
from test_http_chat import Response, completion
from test_loop import LoopFixture, answer
from test_rea import AnalysisFixture


class TierDecisions(AnalysisFixture):
    def setUp(self):
        super().setUp()
        self.config.data = {'chat': {'packet_bytes': 65536}}
        self.path = self.config.root/'state/session.json'
        self.unit = object.__new__(auto.Candidate)
        self.unit.config, self.unit.profile, self.unit.item = self.config, self.profile, self.item

    def packet(self, tier, text='base'):
        session = json.loads(self.path.read_bytes()) if self.path.is_file() else {}
        return loop.tier_packet(self.config, self.unit, session, self.path, tier, text)

    def test_small_and_medium_first_use_collect_once_then_reuse_for_later_tiers(self):
        code = 'start\n'+'return 1;\n'*260+'middle\n'+'return 2;\n'*260+'end'
        self.result['normalized_result'] = code
        command = self.install_fake_provider()
        for n, tier in enumerate(('small', 'medium'), 1):
            self.unit.item = dict(self.item, symbol='3:'+str(n))
            self.path.unlink(missing_ok=True)
            with (patch.object(rea, 'query', wraps=rea.query) as query,
                  patch.object(rea_index, 'packet', create=True, return_value='INDEX DATA'),
                  patch.object(rea_types, 'inspect', return_value={}),
                  patch.object(rea_types, 'format_hints', return_value='TYPE DATA')):
                packet = self.packet(tier)
                self.assertIn('Unverified decompiler observations', packet)
                self.assertIn('TYPE DATA', packet)
                self.assertIn('INDEX DATA', packet)
                self.assertEqual('Intervening lines omitted' in packet, tier == 'small')
                self.assertEqual(code in packet, tier == 'medium')
                self.assertEqual(self.packet(tier), packet)
                self.assertIn(code, self.packet('large'))
                query.assert_called_once()
        command.unlink()

    def test_byte_headroom_and_legacy_omissions_are_frozen(self):
        self.config.data['chat']['packet_bytes'] = 8
        self.path.parent.mkdir()
        self.path.write_text(json.dumps(dict(medium_analysis='', analysis='old')))
        with patch.object(rea, 'worker_section', return_value='éé') as render:
            self.assertEqual(self.packet('medium'), 'base')
            self.assertEqual(self.packet('large'), 'baseold')
            self.assertEqual(self.packet('design'), 'baseold')
            render.assert_not_called()
            self.assertEqual(self.packet('small', 'àà'), 'ààéé')
            self.assertEqual(self.packet('small', 'àà'), 'ààéé')
            render.assert_called_once_with(self.config, self.unit.profile, self.unit.item, code_limit=4096, limit=4)
            self.assertEqual(self.packet('alternate', 'abcdefgh'), 'abcdefgh')
            self.config.data['chat']['packet_bytes'] = 65536
            self.assertEqual(self.packet('alternate', 'abcdefgh'), 'abcdefgh')
            render.assert_called_once()

    def test_absent_hook_does_not_change_nonautomatic_packets(self):
        packet = loop.tier_packet(self.config, object(), {}, self.path, 'small', 'source')
        self.assertEqual(packet, 'source')
        self.assertFalse(self.path.exists())


class AutomaticPackets(LoopFixture):
    def test_independent_budgets_reach_every_tier_and_replay_keeps_the_packets(self):
        tiers = self.config.data['tiers'] = {}
        for tier, bound in [('small', 128), ('medium', 256), ('large', None), ('design', None)]:
            for settings in (self.config.data, self.config.local):
                settings['models'][tier] = dict(settings['models']['direct'])
            tiers[tier] = dict(models=[tier], attempts=1, batch=1)
            if bound:
                tiers[tier]['max_code_bytes'] = bound
        self.config.validate()
        self.sender.responses = [answer('{ return first(8); }'), answer('{ return first(9); }'),
                                 Response(completion('## F1\n```header\nstruct Missing;\n```\n')),
                                 answer('{ return first(7); }')]
        source = dict(commit=self.commit, file='unit.cpp', lines=[1, 1]), b'{ return first(6); }'
        read = Mock(side_effect=lambda **kw: '\nUNVERIFIED CODE '+str(kw['code_limit'])+'\nTYPE CONTEXT\n')
        with (patch.object(worker_context, 'pinned_body', return_value=source),
              patch.object(comparison.Unit, 'analysis_context', create=True, new=read)):
            result = self.solve(pilot=True)
            self.assertEqual(result['status'], 'exact')
            self.assertEqual([r['tier'] for r in result['runs']], list(tiers))
            self.assertEqual([c.kwargs['code_limit'] for c in read.call_args_list], [4096, 8192, 32768])
            packets = []
            for row, call, limit in zip(result['runs'], self.sender.calls, (4096, 8192, 32768, 32768), strict=True):
                path, = (self.root/'state/jobs'/row['job']).glob('packet/*/packet.md')
                packets.append((path, path.read_bytes()))
                text = json.loads(call[0].data)['messages'][1]['content']
                self.assertIn(path.read_text(), text)
                self.assertIn('UNVERIFIED CODE '+str(limit), text)
                self.assertIn('TYPE CONTEXT', text)
                self.assertIn('Unverified reference body', text)
                self.assertIn('first(6)', text)
            read.side_effect = AssertionError('re-rendered published analysis')
            self.assertEqual(self.solve(pilot=True), result)
            self.assertEqual(len(self.sender.calls), 4)
            for path, original in packets:
                self.assertEqual(path.read_bytes(), original)

    def test_interruption_after_decision_restores_the_original_section(self):
        self.sender.responses = [answer('{ return first(7); }')]
        with (patch.object(comparison.Unit, 'analysis_context', create=True, return_value='INITIAL EVIDENCE'),
              patch.object(workers, 'create_job', side_effect=SystemExit),
              self.assertRaises(SystemExit)):
            self.solve(pilot=True)
        self.assertFalse(self.sender.calls)
        with patch.object(comparison.Unit, 'analysis_context', create=True, side_effect=AssertionError):
            self.assertEqual(self.solve(pilot=True)['status'], 'exact')
        self.assertIn('INITIAL EVIDENCE', json.loads(self.sender.calls[0][0].data)['messages'][1]['content'])
