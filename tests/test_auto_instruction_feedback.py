"""Advice can change the next request, never the canonical winner or evidence."""
from hashlib import sha256
import json
from types import SimpleNamespace
from unittest.mock import patch

from recon import auto_instruction_feedback as feedback, chat, loop, worker_context, workers
from recon.util import digest
from support import RootCase
import test_chat
from test_auto_instruction_score import row


ORIGINAL = [row('push %ebp', '55'), row('mov %esp,%ebp', '89 e5', 1), row('ret', 'c3', 3)]
SHIFTED = [row('nop', '90')]+[dict(r, offset=r['offset']+1) for r in ORIGINAL]
UNRELATED = [row('leave', 'c9'), row('add %eax,%ecx', '01 c1', 1), ORIGINAL[2]]


def report(percent, value):
    return dict(state='different', judge_state='different', unit_state='incomplete', percentage=percent,
                facts=[], diagnostics='Original 4 bytes, candidate 5 bytes.', object_sha256=value*64,
                source_sha256='e'*64, dependencies={})


class Feedback(RootCase):
    fixture_config = test_chat.ChatTests.fixture_config

    def setUp(self):
        super().setUp()
        cfg = self.cfg = test_chat.ChatTests.fixture(self)
        raw = bytes.fromhex('55 89 e5 c3')
        target = SimpleNamespace(table=1, index=2, section=1, name='test', size=4, value=32)
        self.record = dict(coverage=True, failure='', symbol_table=1, symbol_index=2, address=32,
                           size=4, name='test', listing=dict(instructions=ORIGINAL))
        profile = dict(program_sha256=sha256(raw).hexdigest())
        image = SimpleNamespace(kind=2, section=lambda n: SimpleNamespace(address=32),
                                bytes=lambda *args: raw, data=raw)
        self.unit = SimpleNamespace(config=cfg, automatic_worker=True, program=feedback.auto_plan.PROGRAM,
                                    unit='1:1', original=image, target=target, profile=profile, source='src/A.cpp',
                                    identity={}, inputs={}, body=lambda value=b'{ return 0; }': value,
                                    measure=lambda changes: report(40, 'b') if b'1' in changes['src/A.cpp']
                                    else report(30, 'c'))
        self.compare = loop.Comparison(self.unit, report(5, 'a'), 'f')
        self.guide = feedback.start(self.compare, self.record)
        self.compare.instruction_guide = self.guide
        self.dump = self.enterContext(patch.object(feedback.auto_instruction_input, 'instructions',
                                      side_effect=lambda root, key, saved, name:
                                      SHIFTED if saved['object_sha256'][0] == 'c' else UNRELATED))

    def test_request_selects_better_alignment_without_changing_saved_winner(self):
        folder = workers.create_job(self.cfg, 'small', ['f'], trial=True)
        meta = workers.read_job(folder)
        meta['task'] = dict(context=self.compare.context)
        with (patch.object(workers, 'save_job'), patch.object(workers, 'flush_rows'),
              workers.compare_area(self.cfg) as area):
            for i in (1, 2):
                body = ('{ return '+str(i)+'; }').encode()
                workers.evaluate(self.cfg, folder, meta, 'local', 'f', i, body, self.compare, 0,
                                 area, create=True)
        results = meta['results']
        self.assertEqual(chat.best_attempt(results, 'f'), 'f/1')
        self.assertEqual(chat.best_attempt(results, 'f', self.guide), 'f/2')
        one, two = [result['evidence'] for result in results.values()]
        self.assertEqual(self.guide.choose(one, [one, two]), two)
        self.assertIn('Instruction alignment', loop.handoff(self.compare, two, ''))
        self.assertNotIn('Instruction alignment', two['diagnostics'])
        self.assertIn('extra: (none) -> +0 nop', results['f/2']['verdict'])
        self.assertFalse(workers.is_exact(results['f/2']['verdict']))
        self.assertEqual(loop.retained(self.compare, [one, two]), ('worker', one))
        self.assertEqual(max([one, two], key=loop.ranking), one)
        saved = self.compare.base/two['candidate']/'comparison.json'
        self.assertEqual(json.loads(saved.read_bytes()), report(30, 'c'))
        self.assertEqual(two['report'], digest(report(30, 'c')))
        meta.pop('task')
        text = chat.compose(self.cfg, folder, meta, ['f'], guide=self.guide)
        self.assertIn('{ return 2; }', text)
        self.assertNotIn('{ return 1; }', text)
        self.assertIn('Instruction alignment', text)
        self.assertEqual(self.dump.call_count, 2)

    def test_missing_coverage_stale_and_unusable_results_fall_back(self):
        one, two = [self.compare.evaluate(body) for body in (b'{ return 1; }', b'{ return 2; }')]
        for preferred in (dict(one, state='exact'), dict(one, state='unverified'), dict(one, context='old'),
                          dict(one, type_retry='pending'), dict(one, percentage=100), dict(one, report='bad')):
            self.assertIs(preferred, self.guide.choose(preferred, [preferred, two]))
            self.assertEqual(self.guide.feedback(preferred), '')
        self.assertIs(one, self.guide.choose(one, [one, two, dict(two, report='stale')]))
        # Resumed jobs do not depend on the presence of the optional local disassembler.
        new = feedback.start(self.compare, self.record)
        self.assertIs(one, new.choose(one, [one, two]))
        self.assertEqual(new.feedback(one), '')
        self.assertFalse(new.current(dict(report(50, 'b'), regressions=['lost'])))
        self.assertFalse(new.current(report(100, 'b')))
        self.dump.side_effect = OSError('no objdump')
        self.assertFalse(new.current(report(40, 'b')))

    def test_first_packet_is_bounded_and_reports_remain_identical(self):
        self.enterContext(patch.object(worker_context.virtual_context, 'render', return_value=''))
        self.enterContext(patch('recon.auto_similarity.section', return_value=''))
        self.enterContext(patch('recon.auto_similarity_notes.hint', return_value=''))
        first = worker_context.enrich(self.compare, 'listing\n', function=self.record)
        self.assertIn('Instruction differences for current body', first)
        self.cfg.data['chat']['packet_bytes'] = len(first.encode())-1
        self.assertNotIn('Instruction differences', worker_context.enrich(self.compare, 'listing\n',
                                                                           function=self.record))
        enabled = self.compare.evaluate(b'{ return 2; }')
        self.compare.instruction_guide = None
        self.assertEqual(enabled, self.compare.evaluate(b'{ return 2; }'))
        self.assertEqual(self.dump.call_count, 2)

    def test_rejects_mismatched_target_program_or_listing(self):
        for change in (dict(coverage=False), dict(name='other'), dict(address=31), dict(symbol_index=3),
                       dict(listing=dict(instructions=SHIFTED))):
            self.assertIsNone(feedback.start(self.compare, dict(self.record, **change)))
        self.unit.profile['program_sha256'] = 'b'*64
        self.assertIsNone(feedback.start(self.compare, self.record))
