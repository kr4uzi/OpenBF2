"""Dependency specialists share capped design receipts and can only propose verified private edits."""
from hashlib import sha256
from io import BytesIO
import json
from types import SimpleNamespace as Record
from unittest.mock import Mock, patch

import test_auto_class_family as classes
import test_auto_class_work as design
import test_auto_ref_family as providers
import test_auto_interface_variants as variants
import test_http_chat as http
from recon import auto_class_work, auto_plan, auto_specialist as repair, usage
from recon.util import atomic_json
from support import RootCase


class Specialist(RootCase):
    def setUp(self):
        super().setUp()
        cfg = self.cfg = http.HttpTests.fixture(self)
        cfg.data['run'].update(http_only=True, parallel_jobs=12, class_jobs=2, class_budget=1,
                               dependency_share_percent=15)
        cfg.local.setdefault('run', {})['dependency_share_percent'] = 15
        cfg.data['tiers']['design'] = dict(models=['direct'], attempts=1, batch=1)
        cfg.data['spending'] = dict(daily_limits={'fixture-key': 1.0})
        cfg.validate()
        design.auto_supervise._configure(cfg)
        cfg.publication_pilot = False
        self.service = cfg.class_service = auto_class_work.Service(cfg, 2, 'direct')
        packet = dict(kind='declaration', classes=['demo::Base'], header=classes.BASE.decode(),
                      symbol='3:1', target='demo::Base::state() const', snapshot='current',
                      pin=sha256(classes.BASE).hexdigest())
        self.q = Record(state={'snapshot': 'current', 'files': {'src/Base.h': packet['pin']}},
                        replay=[], interrupted=False, policy=Record(mapped={}, partial={}))
        self.job = repair.Job(self.q, {'symbol': '3:1', 'unit': '3:2'}, 'src/Base.h', packet, 256)
        self.answer = json.dumps({'class': 'demo::Base', 'anchor': 'virtual int state() const;',
                                  'declaration': 'virtual unsigned int state() const;'})

    def test_registry_requires_a_current_pin_and_the_original_load(self):
        image = variants.binary(True)
        target, = image.functions['_ZNK4dice3hfe7Example14queryInterfaceEj']
        registry = variants.variants.REGISTRY
        files = {registry: variants._IDS, 'src/Example.cpp': variants._SOURCE.encode()}
        policy = Record(sources={registry: variants._LIVE})
        inputs = {'relative': dict(path='/checkout/'+registry, sha256=sha256(variants._IDS).hexdigest())}
        body = '{ return IID_Example; }'
        proposal = repair._registry(image, target, body, files, inputs, policy)
        self.assertIn(b'extern const unsigned int IID_Example;', proposal)
        self.assertIsNone(repair._registry(image, target, body, files, {}, policy))
        self.assertIsNone(repair._registry(image, target, '{ return CID_Unused; }', files, inputs, policy))
        other = variants.binary(True, address=0x2004)
        self.assertIsNone(repair._registry(other, other.function(target.name), body, files, inputs, policy))

    def test_scoped_declaration_never_adds_a_body_or_changes_the_method_identity(self):
        edits = repair._validate(self.job, self.answer)
        self.assertEqual(edits, {self.job.path: classes.BASE.replace(b'int state', b'unsigned int state')})
        self.assertIsNone(repair._validate(self.job, '{}'))
        for value in ('virtual unsigned int other();', 'virtual unsigned int state() const { return 7; }',
                      '#define X', 'int state;'):
            with self.assertRaises(repair._ERRORS):
                repair._validate(self.job, json.dumps(dict(json.loads(self.answer), declaration=value)))
        self.q.state['snapshot'] = 'another'
        self.assertFalse(self.job.inputs())

    def test_provider_moves_only_the_named_definition_and_refuses_synthetic_bodies(self):
        job = self.job
        job.packet.update(kind='provider', current='{ return m_count; }', header=providers._HEADER)
        source = Record(path='src/Example.cpp', clean=Mock())
        job.provider = source, '_ZN4dice3hfe7Example6getRefEv', providers._TEXT, set()
        edits = repair._validate(job, json.dumps({'body': '{ return this->m_count; }'}))
        self.assertIn(b'int getRef() { return this->m_count; }', edits[job.path])
        self.assertNotIn(b'Example::getRef', edits[source.path])
        self.assertEqual(edits[source.path].count(b'\n'), providers._TEXT.count('\n'))
        source.clean.assert_called_once()
        for body in ('{ return m_count; }', '{ return 1; } int f() {}', '{ int buf[10]; return 1; }',
                     '{ if (false) return 7; return 0; }', '{ return __LINE__; }', '{ asm("nop"); }'):
            with self.assertRaises(repair._ERRORS):
                repair._validate(job, json.dumps(dict(body=body)))

    def test_helper_preserves_header_diagnostics_and_refuses_variable_shifts(self):
        events = repair.auto_type_events
        self.job.packet.update(kind='helper', header=events._DECL+'\n'+events._REGISTRY+'\n')
        body = '{ unsigned int x = gameEventRegistry->getHighestEventId(); return x >> 1; }'
        edits = repair._validate(self.job, json.dumps(dict(body=body)))
        self.assertIn(b'inline unsigned int', edits[self.job.path])
        with self.assertRaises(ValueError):
            repair._validate(self.job, json.dumps(dict(body=body.replace('>> 1', '>> x'))))
        for shift in ('>>= 1', '<<=31U', '>> 12u', '<< 9'):
            self.assertTrue(repair._validate(self.job, json.dumps(dict(body=body.replace('>> 1', shift)))))
        for shift in ('>>= x', '<<= 0', '>>=32', '>>= 1+x', '>> 1.0', '<<= 1u * x', '>>= -1'):
            with self.assertRaises(ValueError):
                repair._validate(self.job, json.dumps(dict(body=body.replace('>> 1', shift))))
        self.job.packet['header'] += 'BF_ASSERT(x);\n'
        with self.assertRaises(ValueError):
            repair._validate(self.job, json.dumps(dict(body=body)))

    def test_provider_feedback_excludes_the_anchor_score(self):
        feedback = repair._feedback(dict(kind='reference-family', state='exact', percentage=100,
                                         binding=True, content=False, reason='incorrect body'))
        self.assertEqual(feedback, dict(kind='reference-family', binding=True, content=False,
                                        reason='incorrect body'))

    def test_paid_response_feedback_and_two_attempt_limit_survive_restart(self):
        queue = self.job.queue
        opener = http.Opener(http.Response(http.completion(self.answer)))
        original = auto_class_work._request

        def send(*args, **kwargs):
            return original(*args, opener=opener, **kwargs)

        folder, packet, replay = repair._next(self.job, self.service)
        self.assertIsNone(replay)
        with patch.object(auto_class_work, '_request', side_effect=send):
            answer = repair._request(self.service, folder, packet)
        self.assertEqual(answer, self.answer)
        self.assertEqual(len(usage.rows(self.cfg)), 1)
        self.assertIn('Resolve one Linux', opener.calls[0][0].data.decode())
        restored = auto_class_work.Service(self.cfg, 2, 'direct')
        self.assertEqual(repair._next(self.job, restored)[2], answer)
        key = repair._stamp(self.job, repair._validate(self.job, answer))
        rejection = dict(specialist=self.job.key, kind='class-declaration', status='rejected',
                         measured='new comparison', percentage=97.0, reason='target remains unresolved')
        queue.state['type_trials'] = {key: rejection}
        other, packet, replay = repair._next(self.job, restored)
        self.assertNotEqual(other, folder)
        self.assertEqual(packet['compiler']['percentage'], 97)
        self.assertEqual(packet['rejected'], answer)
        self.assertIsNone(replay)
        atomic_json(other/'packet.json', packet)
        atomic_json(other/'answer.json', dict(reply=dict(status='completed', answer=answer)))
        self.assertIsNone(repair._next(self.job, restored))
        self.assertEqual(len(opener.calls), 1)

    def test_pending_delivery_and_insufficient_reservations_cannot_send(self):
        folder, packet, _ = repair._next(self.job, self.service)
        with patch.object(usage, 'request_bound', return_value=2), patch.object(auto_class_work, '_request') as send:
            self.assertIsNone(repair._request(self.service, folder, packet))
            send.assert_not_called()
        atomic_json(folder/'request.json', dict(chat_pending=True))
        self.assertIsNone(repair._next(self.job, self.service))

    def test_regression_or_active_recovery_blocks_specialist_and_recheck_precedes_build(self):
        board = Record(policy=Record(config=self.cfg, owners=None, profile={}), queues=[self.q], refresh=Mock())
        with (patch.object(repair.auto_type_plan, '_identity'),
              patch.object(repair, 'candidates', side_effect=lambda *a: (j for j in [self.job])),
              patch.object(self.job, 'inputs', side_effect=[False, True, True]),
              patch.object(repair, '_request', return_value=self.answer) as send,
              patch.object(repair, '_check', return_value=dict(status='rejected')) as check):
            for prop in (dict(interrupted=True), dict(replay=['3:1'])):
                with patch.dict(vars(self.q), prop):
                    self.assertFalse(repair.run(board, object(), []))
            self.assertFalse(repair.run(board, object(), [dict(status='accepted')]))
            self.cfg.publication_pilot = True
            self.assertFalse(repair.run(board, object(), []))
            self.cfg.publication_pilot = False
            send.assert_not_called()
            self.assertFalse(repair.run(board, object(), []))
            check.assert_not_called()
            self.assertEqual(repair.run(board, object(), []), [dict(unit='3:2', status='rejected')])
            check.assert_called_once()
            board.refresh.assert_called_once()

    def test_alternate_consumers_for_one_issue_remain_visible(self):
        members = [dict(symbol=sid, state='waiting') for sid in ('3:1', '3:2')]
        group = dict(id='same', status='open', header='src/Base.h', label='state',
                     blocked_bytes=256, members=members)
        self.q.state['finished'] = {m['symbol']: dict(header_request='state') for m in members}
        board = Record(queues=[], issues=[group], lookup=dict.fromkeys(self.q.state['finished'], self.q))
        with patch.object(repair.auto_issue_tasks, 'declaration_inputs', return_value={'Base.h': 'known'}):
            plans = repair._plans(board)
        self.assertEqual([offer[2][0] for _, offer in plans], ['3:1', '3:2'])

    def test_over_budget_offer_cannot_hide_a_cheaper_job_or_saved_answer(self):
        board = Record(policy=Record(config=self.cfg, owners=None, profile={}), queues=[self.q], refresh=Mock())
        other = dict(self.job.packet, symbol='3:2')
        with (patch.object(repair.auto_type_plan, '_identity'),
              patch.object(repair, 'candidates', side_effect=lambda *a: iter_jobs()),
              patch.object(self.job, 'inputs', return_value=True),
              patch.object(repair, '_available', return_value=1),
              patch.object(repair, '_bound', side_effect=[2, 0.5, 2]),
              patch.object(repair, '_next', side_effect=[
                  ('a', other, None), ('b', self.job.packet, None),
                  ('a', other, None), ('b', self.job.packet, self.answer)]),
              patch.object(repair, '_request', return_value=self.answer) as send,
              patch.object(repair, '_check', return_value=dict(status='rejected')) as check):
            def iter_jobs():
                yield self.job
                yield self.job
            self.assertTrue(repair.run(board, object(), []))
            self.assertTrue(repair.run(board, object(), []))
            send.assert_called_once_with(self.service, 'b', self.job.packet)
            self.assertEqual(check.call_count, 2)

    def test_real_error_reaches_retry_even_after_long_include_stack(self):
        warnings = b'In file included from /checkout/src/Fire.h:73: warning: offsetof\n' * 200
        error = b"/checkout/src/Example.h:75: error: `\n   IID_IBase' undeclared (first use this function)\n"
        message = auto_plan._compiler_message(BytesIO(warnings + error + b'x' * 8000))
        self.assertEqual(len(message), 4096)
        reason = ('queue build failed 3:2 compiler exit 1\n'+message)[:1024]
        feedback = repair._feedback(dict(kind='reference-family', reason=reason))
        self.assertIn("IID_IBase' undeclared", feedback['reason'])
        self.assertIn('Example.h:75: error:', feedback['reason'])
        self.assertLessEqual(len(feedback['reason']), 512)
        self.assertEqual(auto_plan._compiler_message(BytesIO(warnings + error), selecting=True),
                         (warnings + error).decode())
        self.assertEqual(auto_plan._compiler_message(BytesIO(b'compiler failure')), 'compiler failure')

    def test_retry_uses_the_named_member_instruction_differences(self):
        feedback = repair._feedback(dict(kind='reference-family', state='exact', percentage=100,
                                         binding=True, content=False, instructions='mov -> add\n'+'a' * 1500))
        self.assertNotIn('percentage', feedback)
        self.assertTrue(feedback['instructions'].startswith('mov -> add'))
        self.assertLessEqual(len(feedback['instructions']), 1280)

    def test_paid_batch_waits_for_replays_and_limits_each_owner_to_one_offer(self):
        def candidate(unit):
            return Record(item=dict(unit=unit))

        work = [candidate(i) for i in [1, 1, 2, 3, 4]]
        paid = ('folder', {}, None)
        saved = ('folder', {}, self.answer)
        with (patch.object(repair, '_available', return_value=2),
              patch.object(repair, '_bound', return_value=0.1),
              patch.object(repair, '_next', side_effect=[paid, saved, saved, saved, saved])):
            batch = repair._batch(iter(work), self.service, 2)
            self.assertEqual([x[0].item['unit'] for x in batch], [1, 2])
            self.assertTrue(all(x[3] for x in batch))
        with (patch.object(repair, '_available', return_value=2),
              patch.object(repair, '_bound', return_value=0.1),
              patch.object(repair, '_next', return_value=paid)):
            batch = repair._batch(iter(work), self.service, 8)
            self.assertEqual([x[0].item['unit'] for x in batch], [1, 2])

    def test_only_verified_previous_failure_allows_a_paid_followup_after_reprojection(self):
        job = self.job
        job.packet.update(kind='provider', current='{ return m_count; }', header=providers._HEADER)
        source = Record(path='src/Example.cpp', clean=Mock())
        job.provider = source, '_ZN4dice3hfe7Example6getRefEv', providers._TEXT, set()
        answer = json.dumps({'body': '{ return this->m_count; }'})
        other = json.dumps({'body': '{ return (*this).m_count; }'})
        first, packet, _ = repair._next(job, self.service)
        atomic_json(first/'packet.json', packet)
        atomic_json(first/'answer.json', dict(reply=dict(status='completed', answer=answer)))
        key = repair._stamp(job, repair._validate(job, answer))
        original = dict(specialist=job.key, kind='reference-family', status='rejected',
                        reason='compiler exit 1\nunknown name')
        receipts = job.queue.state['type_trials'] = {key: original}
        second, packet, _ = repair._next(job, self.service)
        atomic_json(second/'packet.json', packet)
        atomic_json(second/'answer.json', dict(reply=dict(status='completed', answer=other)))
        receipts[key] = dict(original, reason='different bytes', measured='new comparison')
        self.assertIsNone(repair._next(job, self.service))
        receipts['prior'] = original
        self.assertEqual(repair._next(job, self.service)[2], other)
        for field in ('snapshot', 'symbol', 'header', 'rejected'):
            atomic_json(second/'packet.json', packet | {field: 'tampered'})
            self.assertIsNone(repair._next(job, self.service))

    def test_rejected_local_variant_does_not_hide_a_saved_provider(self):
        job = self.job
        job.packet.update(kind='provider', previous=[], current='{ return m_count; }', header=providers._HEADER)
        source = Record(path='src/Example.cpp', clean=Mock())
        job.provider = source, '_ZN4dice3hfe7Example6getRefEv', providers._TEXT, set()
        answer = json.dumps({'body': '{ return this->m_count; }'})
        first, packet, _ = repair._next(job, self.service)
        atomic_json(first/'packet.json', packet)
        atomic_json(first/'answer.json', dict(reply=dict(status='completed', answer=answer)))
        local = dict(kind='reference-family', members=['3:1'], reason='different bytes', status='rejected')
        job.packet['previous'] = [repair._feedback(local)]
        receipts = job.queue.state['type_trials'] = {'local': local}
        self.assertIsNone(repair._next(job, self.service))
        receipts['prior'] = dict(local, specialist=job.key, reason='compiler exit 1')
        self.assertEqual(repair._next(job, self.service)[2], answer)
        # Advisory changes cannot substitute a different snapshot or an unverified rejection.
        with patch.dict(job.packet, snapshot='other'):
            changed, _, saved = repair._next(job, self.service)
            self.assertNotEqual(first, changed)
            self.assertIsNone(saved)
        original = repair.auto.read(first/'packet.json')
        atomic_json(first/'packet.json', dict(original, snapshot='other'))
        self.assertIsNone(repair._next(job, self.service))
        atomic_json(first/'packet.json', original)
        with patch.dict(local, members=['3:2']):
            self.assertIsNone(repair._next(job, self.service))
        with patch.dict(receipts['prior'], members=['3:2']):
            self.assertIsNone(repair._next(job, self.service))
        job.packet['previous'].append(dict(reason='unrecorded'))
        self.assertIsNone(repair._next(job, self.service))

    def test_batch_runs_separate_checks_but_stops_after_acceptance(self):
        board = Record(policy=Record(config=self.cfg, owners=None, profile={}), queues=[self.q], refresh=Mock())
        work = [repair.Job(self.q, {'symbol': '3:1', 'unit': unit}, self.job.path,
                           self.job.packet, 256) for unit in ('3:2', '3:3', '3:4')]
        with (patch.object(repair.auto_type_plan, '_identity'),
              patch.object(repair, 'candidates', side_effect=lambda *a: (j for j in work)),
              patch.object(repair, '_next', return_value=('folder', {}, self.answer)),
              patch.object(repair.Job, 'inputs', return_value=True),
              patch.object(repair, '_request') as send,
              patch.object(repair, '_check', side_effect=[dict(status='rejected'), dict(status='accepted')]) as check):
            rows = repair.run(board, object(), [])
        self.assertEqual([row['unit'] for row in rows], ['3:2', '3:3'])
        self.assertEqual(check.call_count, 2)
        board.refresh.assert_called_once()
        send.assert_not_called()
