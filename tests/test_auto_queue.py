"""Exercise queue recovery and accounting without a compiler or paid adapter."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match_fixtures import Writer
from recon import auto
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest, file_hash


def usage(cost=None, tokens=None):
    return dict(tier='small', attempts=1, cost=cost, tokens=tokens,
                unknown_cost_runs=int(cost is None), unknown_token_runs=int(tokens is None))


class AutoQueue(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root, original=lambda _: root/'original')
        self.queue = root/'state/auto'
        self.source = 'src/Test.cpp'
        self.current = self.queue/'current'/self.source
        self.frozen = self.queue/'baseline'/self.source
        self.runfile = self.queue/'run.json'
        self.unit = '3:1'
        image = Writer(2)
        image.section('.text', b'\xc3'*32, address=0x1000, flags=6)
        image.symbol('Test.cpp', kind=4, binding=0, section=0xfff1)
        symbols = {}
        items = []
        for i in range(4):
            name = 'f'+str(i)
            index = image.symbol(name, 0x1000+8*i, i+1, binding=0)
            sid = '3:'+str(index)
            symbols[sid] = name+'()'
            items.append(dict(unit=self.unit, symbol=sid, prototype=symbols[sid], size=i+1))
        self.config.original('').write_bytes(image.build())
        text = ''.join('static int '+name+' { return 1; }\n' for name in symbols.values())
        marked, slots, missing = auto.auto_slots.map_slots(text, symbols)
        self.assertFalse(missing)
        atomic_bytes(self.frozen, marked.encode())
        record = dict(kind='source', name='Test.cpp', source=self.source, bodies=slots)
        desc = dict(version=1, defaults={}, option_sets={}, units={self.unit: record})
        profile = dict(program=auto.auto_plan.PROGRAM, program_sha256=file_hash(root/'original'),
                       status='candidate', language='c++', fingerprint='test')
        self.plan = dict(profile=profile, description=desc, files={self.source: file_hash(self.frozen)},
                         units={self.unit: self.source}, pilot=items[:3], remainder=items[3:])
        self.base = {sid: dict(state=state, unit_state='incomplete', facts=['existing'], dependencies={},
                               source_sha256=file_hash(self.frozen))
                     for sid, state in zip(symbols, ('different', 'unverified', 'exact', 'different'))}
        atomic_json(self.queue/'plan.json', self.plan)
        atomic_json(self.queue/'baseline.json', dict(plan=digest(self.plan), results=self.base))
        self.enterContext(patch.object(auto, 'log'))
        self.enterContext(patch.object(auto.auto_camera, 'UNIT', self.unit))
        self.camera = self.enterContext(patch.object(auto.auto_camera, 'candidate',
                                                    side_effect=lambda cfg, src: '// revised\n'+src))
        self.enterContext(patch.object(auto.auto_plan, 'freeze', return_value=(self.plan, None)))
        self.measure = self.enterContext(patch.object(auto.auto_plan, 'measure', side_effect=self.replay))
        self.solve = self.enterContext(patch.object(auto.loop, '_solve', side_effect=self.accept))

    def replay(self, config, plan, image, tree, selected, *, assisted, replacements, unit_counts=None):
        self.assertTrue(assisted)
        self.assertEqual(selected, self.plan['pilot']+self.plan['remainder'])
        content = replacements.get(self.source, self.current.read_bytes())
        rows = deepcopy(self.base)
        for sid, row in rows.items():
            row['source_sha256'] = sha256(content).hexdigest()
            marker = plan['description']['units'][self.unit]['bodies'][sid]
            if ('/* recon:'+marker+' */ { return 2; }').encode() in content:
                row['state'] = 'exact'
        return rows

    def accept(self, config, task, unit, **options):
        self.assertTrue(options['pilot'])
        self.assertEqual(options['queue'], digest(self.plan))
        body = b'{ return 2; }'
        after = dict(unit.before, state='exact', source_sha256=sha256(unit.body(body)).hexdigest())
        best = dict(context=digest(task), candidate=sha256(body).hexdigest(), report=digest(after))
        folder = config.root/'state/comparisons'/best['context']/best['candidate']
        atomic_bytes(folder/'body', body)
        atomic_json(folder/'comparison.json', after)
        return dict(symbol=task['symbol'], status='exact', best=best, runs=[usage(0.25, 20)])

    def interrupt(self, *, after, checkpoint=False):
        if not checkpoint:
            auto.run(self.config, verify=True)

        def crash(path, data):
            if path != self.current:
                return atomic_bytes(path, data)
            if after:
                atomic_bytes(path, data)
            raise KeyboardInterrupt

        with patch.object(auto, 'atomic_bytes', side_effect=crash), self.assertRaises(KeyboardInterrupt):
            auto.run(self.config, pilot=True)
        self.assertIn('pending', auto.read(self.runfile))

    def test_recover_before_source_write(self):
        self.interrupt(after=False)
        self.assertNotIn('return 2;', self.current.read_text())
        self.check_resume()

    def test_recover_after_source_write_without_staged_copy(self):
        self.interrupt(after=True)
        (self.queue/'next.cpp').unlink()
        self.check_resume()

    def check_resume(self):
        resumed = auto.run(self.config, pilot=True)
        self.assertNotIn('last_dispatch', resumed)
        self.assertEqual(resumed['pilot']['outcomes'], {'exact': 1})
        self.assertEqual(resumed['pilot']['exact_bytes'], 4)
        self.assertEqual(resumed['pilot']['known_cost'], 0.25)
        self.assertEqual(resumed['pilot']['unknown_cost_runs'], 0)
        self.assertEqual(resumed['pilot']['unverified'], 1)
        self.assertEqual(resumed['remainder']['pending'], 1)
        self.assertEqual(self.current.read_text().count('return 2;'), 1)
        self.assertEqual(file_hash(self.frozen), self.plan['files'][self.source])
        self.assertNotIn('pending', auto.read(self.runfile))
        self.assertFalse((self.queue/'next.cpp').exists())
        self.assertEqual(auto.run(self.config, pilot=True), resumed)
        self.solve.assert_called_once()

    def test_checkpoint_resume_does_not_repeat_initial_edit(self):
        auto.initialize(self.config, self.plan)
        self.interrupt(after=False, checkpoint=True)
        self.solve.assert_not_called()
        status = auto.run(self.config, verify=True)
        self.assertEqual(status['pilot']['pending'], 1)
        self.assertEqual(self.current.read_text().count('// revised'), 1)
        self.camera.assert_called_once()
        self.solve.assert_not_called()
        state = auto.read(self.runfile)
        self.assertFalse(state['finished'])
        path = self.queue/'checks'/(state['snapshot']+'.json')
        atomic_json(path, dict(plan=digest(self.plan), results=self.base))
        with self.assertRaisesRegex(ReconError, 'checkpoint'):
            auto.status(self.config)

    def test_damaged_stage_or_foreign_source_cannot_be_published(self):
        self.interrupt(after=False)
        before = self.current.read_bytes()
        (self.queue/'next.cpp').write_bytes(b'bad')
        with self.assertRaisesRegex(ReconError, 'pending body'):
            auto.run(self.config)
        self.assertEqual(self.current.read_bytes(), before)
        self.current.write_bytes(b'foreign')
        with self.assertRaisesRegex(ReconError, 'source changed'):
            auto.run(self.config)
        self.assertEqual(self.current.read_bytes(), b'foreign')
        self.solve.assert_called_once()

    def test_between_job_edits_and_changed_baseline_stop_before_dispatch(self):
        auto.run(self.config, verify=True)
        rows, state = auto.initialize(self.config, self.plan)
        item = self.plan['pilot'][0]
        self.current.with_suffix('.h').write_text('class Shadow {};\n')
        with self.assertRaisesRegex(ReconError, 'changed inputs'):
            auto.dispatch(self.config, self.plan, state, item, rows[item['symbol']])
        with self.assertRaisesRegex(ReconError, 'unexpected isolated source edit'):
            auto.run(self.config)
        self.base[item['symbol']]['facts'].append('foreign fact')
        atomic_json(self.queue/'baseline.json', dict(plan=digest(self.plan), results=self.base))
        with self.assertRaisesRegex(ReconError, 'baseline'):
            auto.status(self.config)
        with self.assertRaisesRegex(ReconError, 'baseline'):
            auto.run(self.config)
        self.solve.assert_not_called()

    def test_acceptance_checks_source_and_report_hashes_and_prior_facts(self):
        auto.run(self.config, verify=True)
        rows, state = auto.initialize(self.config, self.plan)
        first = self.plan['pilot'][0]
        unit = auto.Candidate(self.config, self.plan, first, rows[first['symbol']])
        for change in ('body', 'report', 'source', 'loss', 'regression', 'different'):
            with self.subTest(change=change):
                report = self.accept(self.config, unit.task, unit, pilot=True, queue=digest(self.plan))
                best = report['best']
                folder = self.config.root/'state/comparisons'/best['context']/best['candidate']
                path = folder/'comparison.json'
                result = auto.read(path)
                if change == 'body':
                    (folder/'body').write_bytes(b'{ return 3; }')
                else:
                    result.update({'report': dict(extra=True), 'source': dict(source_sha256='other'),
                                   'loss': dict(facts=[]), 'regression': dict(regressions=['lost']),
                                   'different': dict(state='different')}[change])
                    atomic_json(path, result)
                    if change != 'report':
                        best['report'] = digest(result)
                with self.assertRaises(ReconError):
                    auto.integrate(unit, state, report)
                self.assertEqual(file_hash(self.current), state['files'][self.source])
                self.assertNotIn('pending', auto.read(self.runfile))

    def test_budget_stop_and_resume_account_partial_attempts_once(self):
        paused = dict(symbol='3:2', status='budget', reason='daily limit', runs=[usage()])
        parked = dict(symbol='3:2', status='parked', runs=[usage(), usage(0.5, 42)],
                      best=dict(state='different', percentage=100))
        self.solve.side_effect = [paused, parked]
        status = auto.run(self.config, pilot=True)
        self.assertEqual(status['stopped'], 'daily limit')
        self.assertEqual(status['pilot']['pending'], 1)
        self.assertIsNone(status['pilot']['known_cost'])
        self.assertEqual(status['pilot']['unknown_cost_runs'], 1)
        result = auto.run(self.config, pilot=True)
        self.assertNotIn('stopped', result)
        row = result['pilot']
        self.assertEqual((row['attempts'], row['known_cost'], row['known_tokens']), (2, 0.5, 42))
        self.assertEqual((row['unknown_cost_runs'], row['unknown_token_runs']), (1, 1))
        self.assertEqual((row['exact'], row['exact_bytes'], row['pending']), (1, 3, 0))
        self.assertEqual(row['outcomes'], {'parked': 1})

    def test_pause_limit_and_recheck_do_not_redispatch(self):
        pause = self.queue/'pause'
        pause.touch()
        self.assertEqual(auto.run(self.config)['stopped'], 'pause file')
        self.solve.assert_not_called()
        pause.unlink()
        first = auto.run(self.config, limit=1)
        self.assertEqual(first['checked'], ['pilot'])
        self.assertEqual(first['remainder']['pending'], 1)
        both = auto.run(self.config)
        self.assertEqual(both['checked'], ['pilot', 'remainder'])
        self.assertEqual(both['remainder']['exact'], 1)
        self.assertEqual(auto.run(self.config, verify=True), both)
        self.assertEqual(self.solve.call_count, 2)
        self.camera.assert_called_once()
        self.measure.side_effect = None
        self.measure.return_value = self.base
        with self.assertRaisesRegex(ReconError, 'lost verified'):
            auto.run(self.config, verify=True)
        self.assertEqual(auto.status(self.config), both)

    def test_live_accounting_keeps_unknown_cost_separate_from_completed_jobs(self):
        auto.run(self.config, verify=True)
        state = auto.read(self.runfile)
        sid = self.plan['pilot'][0]['symbol']
        state['active'] = dict(pid=1, phase='pilot', symbol=sid)
        atomic_json(self.runfile, state)
        program = self.plan['profile']['program_sha256']
        key = auto.loop.session_key(program, sid, True, queue=digest(self.plan))
        self.assertNotEqual(key, auto.loop.session_key(program, sid, True))
        self.assertNotEqual(key, auto.loop.session_key(program, sid, False))
        atomic_json(self.config.root/'state/loops'/(key+'.json'), dict(jobs={'small': 'active'}))
        metadata = dict(task=dict(request=dict(symbol=sid), model='fixture'), tier='small', trial=True,
                        status='running', runs=[dict(cost=0.25, tokens=20, status='completed'),
                                                dict(status='running')], results={'one': {}})
        with patch.object(auto.workers, 'read_job', return_value=metadata):
            result = auto.status(self.config)
            job = result['last_dispatch']['jobs']['small']
            self.assertEqual((job['attempts'], job['runs'], job['cost'], job['unknown_cost_runs']), (1, 2, 0.25, 1))
            self.assertIsNone(result['pilot']['known_cost'])
            metadata['trial'] = False
            with self.assertRaisesRegex(ReconError, 'inconsistent queue job'):
                auto.status(self.config)
