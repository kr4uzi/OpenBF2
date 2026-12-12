import json
import os
import sqlite3
import time
from recon.state import State, Holder
from recon.config import ReconError
from support import RootCase


class StateTests(RootCase):
    def holder(self):
        if not hasattr(self, "identity"):
            self.identity=Holder(self.root);self.addCleanup(self.identity.close)
        return self.identity.id

    def state(self):
        s=State(self.root);self.addCleanup(s.close);return s

    def test_wal_stages_and_accept_once(self):
        s=self.state()
        self.assertEqual(s.db.execute('PRAGMA journal_mode').fetchone()[0],'wal')
        s.stage_start('one','a');self.assertFalse(s.stage_finished('one','a'))
        s.stage_end('one');self.assertTrue(s.stage_finished('one','a'))
        self.assertFalse(s.stage_finished('one','b'))
        s.enqueue('work','x');job=s.lease(self.holder(),10)
        self.assertTrue(s.accept(job,{'ok':True,'cost':{'usd':.01}}))
        self.assertFalse(s.accept(job,{'ok':True}))
        self.assertEqual(s.db.execute('SELECT COUNT(*) FROM attempts WHERE accepted=1').fetchone()[0],1)
        with self.assertRaisesRegex(sqlite3.IntegrityError,'append-only'):
            s.db.execute('DELETE FROM attempts')

    def test_dependencies_and_priority(self):
        s=self.state()
        s.enqueue('work','parent',priority=0)
        s.enqueue('work','child',priority=10,dependencies=[('work','parent')])
        parent=s.lease(self.holder(),10);self.assertEqual(parent['key'],'parent')
        self.assertIsNone(s.lease(self.holder(),10))
        s.accept(parent,{'ok':True})
        self.assertEqual(s.lease(self.holder(),10)['key'],'child')

    def test_expiry_dead_holder_and_heartbeat(self):
        s=self.state();s.enqueue('work','x')
        job=s.lease(self.holder(),1)
        s.heartbeat(job['holder'],10)
        self.assertEqual(s.recover(time.time()+2),0)
        self.assertEqual(s.recover(time.time()+20),1)
        self.assertFalse(s.accept(job,{'ok':True}))
        dead=json.dumps({'host':__import__('socket').gethostname(),'pid':os.getpid(),'start':'wrong process start'})
        s.lease(dead,1000);self.assertEqual(s.recover(),1)
        self.assertEqual(s.db.execute('SELECT state FROM jobs').fetchone()[0],'todo')

    def test_failures_parked_and_rebuild_from_files(self):
        s=State(self.root);s.enqueue('work','x')
        for i in range(2):
            job=s.lease(self.holder(),10);s.accept(job,{'ok':False,'reason':'no match'},2)
        self.assertEqual(s.status()['parked'][0]['reason'],'no match')
        s.close()
        for path in (self.root/'state').glob('recon.db*'):path.unlink()
        s=self.state();s.rebuild()
        self.assertEqual(s.status()['parked'][0]['reason'],'no match')
        self.assertEqual(s.db.execute('SELECT COUNT(*) FROM attempts').fetchone()[0],2)

    def test_receipt_survives_rollback_before_sql_commit(self):
        s=self.state();s.enqueue('work','x');job=s.lease(self.holder(),10)
        original=s._apply
        def fail(receipt):raise RuntimeError('crash after durable receipt')
        s._apply=fail
        with self.assertRaises(RuntimeError):s.accept(job,{'ok':True})
        s._apply=original;s.rebuild()
        self.assertEqual(s.db.execute('SELECT state FROM jobs').fetchone()[0],'done')
        self.assertEqual(s.db.execute('SELECT COUNT(*) FROM attempts WHERE accepted=1').fetchone()[0],1)

    def test_cycle_and_missing_dependency(self):
        s=self.state()
        with self.assertRaisesRegex(ReconError,'missing dependency'):
            s.enqueue('x','a',dependencies=[('x','b')])
        s.enqueue('x','a');s.enqueue('x','b',dependencies=[('x','a')])
        # Corrupt a durable definition to ensure rebuild validates cycles too.
        from recon.util import digest, atomic_json
        path=self.root/'results/queue'/(digest(['x','a'])+'.json')
        definition=json.loads(path.read_text());definition['dependencies']=[['x','b']]
        atomic_json(path,definition)
        with self.assertRaisesRegex(ReconError,'cycle'):s.rebuild()

    def test_trial_mode_cannot_change_for_queued_job_or_acceptance(self):
        s = self.state()
        s.enqueue('worker', 'trial', trial=True)
        with self.assertRaisesRegex(ReconError, 'trial mode changed'):
            s.enqueue('worker', 'trial')
        job = s.lease(self.holder(), 10)
        with self.assertRaisesRegex(ReconError, 'trial mode changed'):
            s.accept(job, {'ok': True})
        self.assertFalse((self.root/'results').exists())
        self.assertTrue(s.accept(job, {'ok': True}, trial=True))
        self.assertFalse((self.root/'results').exists())
