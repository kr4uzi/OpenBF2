"""Engine-owned command evidence and tier separation, including HTTP workers."""
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import comparison, rea
from recon.config import ReconError
from recon.util import atomic_json, file_hash
from test_loop import LoopFixture, answer


class AnalysisFixture(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        binary = root/'test file'
        binary.write_bytes(b'fixture')
        self.sha = file_hash(binary)
        self.item = dict(symbol='3:1', unit='3:2', address=4096, size=12)
        self.config = SimpleNamespace(root=root, local={}, original=lambda _: binary)
        self.profile = dict(program='test', program_sha256=self.sha)
        self.result = dict(evidence_id='ev_'+'a'*64, provider=dict(id='ghidra'),
                           subject=dict(identity=dict(sha256=self.sha)),
                           parameters=dict(procedure='ram:0x1000'), operation='procedure_pseudo_code',
                           normalized_result='int f() { return 7; }')
        self.path = rea.path(self.config, self.sha, '3:1')

    def install_fake_provider(self):
        command = self.config.root/'provider.py'
        command.write_text("import sys, json, os\n"
                           "assert sys.argv[1] == 'decompile' and sys.argv[2].endswith('test file')\n"
                           "assert sys.argv[3:] == ['ram:0x1000','--provider','ghidra','--json','--detail','complete']\n"
                           "assert os.path.isdir(os.environ['REA_GHIDRA_CHECKPOINT_DIR'])\n"
                           "assert os.environ['MARK'] == 'enabled' and 'MODEL_KEY' not in os.environ\n"
                           "print("+repr(json.dumps(self.result))+")\n")
        self.config.local['rea'] = dict(command=[sys.executable, str(command)], env=dict(MARK='enabled'))
        return command


class Analysis(AnalysisFixture):
    def test_cli_and_cache(self):
        command = self.install_fake_provider()
        with patch.dict('os.environ', MODEL_KEY='hidden'):
            section = rea.expert(self.config, self.profile, self.item)
        self.assertIn('return 7;', section)
        self.assertIn(self.result['evidence_id'], section)
        command.unlink()
        self.assertEqual(rea.expert(self.config, self.profile, self.item), section)

    def test_provider_file_address_owner_and_size_must_agree(self):
        for changes in [dict(provider=dict(id='other')), dict(subject=dict(identity=dict(sha256='x'))),
                        dict(parameters=dict(procedure='ram:0x1010')), dict(evidence_id='bogus'),
                        dict(operation='unrelated')]:
            atomic_json(self.path, dict(item=self.item, sha256=self.sha, result=self.result | changes))
            with self.assertRaises(ReconError):
                rea.expert(self.config, self.profile, self.item)
        atomic_json(self.path, dict(item=self.item, sha256=self.sha, result=self.result))
        for change in [dict(size=13), dict(unit='3:3')]:
            with self.assertRaises(ReconError):
                rea.expert(self.config, self.profile, self.item | change)

    def test_large_procedure_keeps_two_bounded_sections_with_an_explicit_gap(self):
        code = 'start\n'+'return 7;\n'*2400+'middle\n'+'return 8;\n'*2400+'end'
        atomic_json(self.path, dict(item=self.item, sha256=self.sha,
                                    result=dict(self.result, normalized_result=code)))
        packet = rea.section(self.config, self.sha, self.item)
        self.assertIn('start', packet)
        self.assertIn('end', packet)
        self.assertIn('Intervening lines omitted', packet)
        self.assertNotIn('middle', packet)
        self.assertLess(len(packet.encode()), 32768)

    def test_explicit_cache_only_mode_with_bounded_lines_and_type_context(self):
        from recon import auto, rea_index, rea_types
        unit = object.__new__(auto.Candidate)
        unit.profile, unit.config, unit.item = self.profile, self.config, self.item
        self.config.local['rea'] = dict(command=['unused'], on_demand=False)
        with patch.object(rea, 'collect', side_effect=AssertionError('cold start')), \
                patch.object(rea_index, 'packet', create=True, return_value=''), \
                patch.object(rea_types, 'inspect', return_value={}) as inspect, \
                patch.object(rea_types, 'format_hints', return_value='TYPE DATA'):
            self.assertEqual(unit.analysis_context(code_limit=4096, limit=8192), '')
            inspect.assert_not_called()
            text = 'start\n'+'return 1;\n'*400+'middle\n'+'return 2;\n'*400+'end'
            atomic_json(self.path, dict(item=self.item, sha256=self.sha,
                                        result=dict(self.result, normalized_result=text)))
            small = unit.analysis_context(code_limit=4096, limit=8192)
            self.assertIn('Intervening lines omitted', small)
            self.assertNotIn('middle', small)
            self.assertIn('TYPE DATA', small)
            self.assertIn('middle', unit.analysis_context(code_limit=32768, limit=36864))
            self.assertLess(len(small.encode()), 4096)

    def test_optional_absent_oversized_or_failed(self):
        self.assertFalse(rea.expert(self.config, self.profile, self.item))
        self.config.local['rea'] = dict(command=[sys.executable, '-c', 'raise SystemExit(4)'])
        self.assertFalse(rea.expert(self.config, self.profile, self.item))
        for text in (None, 'x'*32769):
            atomic_json(self.path, dict(item=self.item, sha256=self.sha,
                                        result=dict(self.result, normalized_result=text)))
            self.assertFalse(rea.expert(self.config, self.profile, self.item))


class TierEvidence(LoopFixture):
    def test_small_and_escalated_packets_have_local_analysis(self):
        self.sender.responses = [answer('{ return first(8); }') for _ in range(2)]
        with patch.object(comparison.Unit, 'analysis_context', create=True, return_value='LOCAL ANALYSIS') as read:
            report = self.solve(pilot=True)
            self.assertEqual(self.solve(pilot=True), report)
        self.assertEqual([c.kwargs['code_limit'] for c in read.call_args_list], [4096, 32768])
        self.assertEqual([r['tier'] for r in report['runs']], ['small', 'large'])
        for row in report['runs']:
            folder = self.root/'state/jobs'/row['job']
            packet, = folder.glob('packet/*/packet.md')
            self.assertIn('LOCAL ANALYSIS', packet.read_text())

    def test_local_replay_can_finish_before_adapter(self):
        with patch.object(comparison.Unit, 'prior_body', create=True,
                          new=(dict(prior='previous'), b'{ return first(7); }')):
            result = self.solve(pilot=True)
        self.assertEqual(result['status'], 'exact')
        self.assertEqual(result['reference']['prior'], 'previous')
        self.assertFalse(result['runs'])
        self.assertFalse(self.sender.calls)


class MediumEvidence(LoopFixture):
    def test_cached_observation_in_http_request_and_separate_expert_slot(self):
        config = self.config
        config.data['tiers'] = dict(medium=config.data['tiers']['small'], large=config.data['tiers']['large'])
        self.sender.responses = [answer('{ return first(8); }') for _ in range(2)]
        with patch.object(comparison.Unit, 'analysis_context', create=True, side_effect=['MEDIUM', 'DEEP']) as read, \
                patch.object(comparison.Unit, 'cross_context', create=True, return_value='OTHER BUILD') as links:
            result = self.solve(pilot=True)
            self.assertEqual(self.solve(pilot=True), result)
        self.assertEqual([row['tier'] for row in result['runs']], ['medium', 'large'])
        self.assertEqual([c.kwargs['code_limit'] for c in read.call_args_list], [8192, 32768])
        links.assert_called_once()
        self.assertEqual(len(self.sender.calls), 2)
        for request, _ in self.sender.calls:
            text = json.loads(request.data)['messages'][1]['content']
            self.assertIn('MEDIUM', text)
            self.assertIn('OTHER BUILD', text)
            self.assertNotIn('DEEP', text)
        packet, = (self.root/'state/jobs'/result['runs'][-1]['job']).glob('packet/*/packet.md')
        self.assertIn('DEEP', packet.read_text())
        self.assertNotIn('MEDIUM', packet.read_text())
        self.assertIn('OTHER BUILD', packet.read_text())

    def test_empty_or_over_budget_medium_does_not_block_expert_context(self):
        from recon import loop
        session, path = {}, self.root/'state/session.json'
        self.config.data['chat']['packet_bytes'] = 10
        unit = SimpleNamespace(analysis_context=lambda **kw: 'é'*5)
        packet = loop.tier_packet(self.config, unit, session, path, 'medium', 'ab')
        self.assertEqual(packet, 'ab')
        self.assertEqual(json.loads(path.read_text()), dict(medium_analysis=''))
        unit.analysis_context = lambda **kw: self.fail('re-read frozen context')
        self.assertEqual(loop.tier_packet(self.config, unit, session, path, 'medium', 'ab'), 'ab')
        unit.analysis_context = lambda **kw: 'deep'
        self.assertEqual(loop.tier_packet(self.config, unit, session, path, 'large', 'ab'), 'abdeep')
        unit.analysis_context = lambda **kw: self.fail('re-read expert context')
        self.assertEqual(loop.tier_packet(self.config, unit, session, path, 'design', 'ab'), 'abdeep')
        unit.analysis_context = lambda **kw: 'short'
        self.assertEqual(loop.tier_packet(self.config, unit, session, path, 'small', 'ab'), 'abshort')
