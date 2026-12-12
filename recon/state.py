"""Disposable WAL state backed by durable queue definitions and attempt receipts."""
from contextlib import contextmanager
import json
import os
from pathlib import Path
import socket
import sqlite3
import fcntl
import time
import uuid
from .config import ReconError
from .util import digest, dumps


class Holder:
    """An engine process identity with a kernel-owned lifetime, safe against PID reuse.

    Start is recorded when the coordinator starts; no process-list utility or
    cross-process inspection is needed. Keep this object alive while using leases.
    """
    def __init__(self, root):
        self.root = Path(root)
        self.id = dumps({'host': socket.gethostname(), 'pid': os.getpid(),
                         'start': time.time_ns()}).strip()
        folder = self.root / 'state' / 'holders'
        folder.mkdir(parents=True, exist_ok=True)
        self.path = folder / (digest(self.id) + '.lock')
        self.stream = self.path.open('a')
        fcntl.flock(self.stream, fcntl.LOCK_EX | fcntl.LOCK_NB)

    def close(self):
        self.stream.close()
        self.path.unlink(missing_ok=True)


def owner_alive(root, token):
    """Kernel lock liveness for a resource name containing a holder digest."""
    if not isinstance(token, str) or len(token) != 64 or any(c not in '0123456789abcdef' for c in token):
        return False
    path = Path(root)/'state/holders'/(token+'.lock')
    try:
        with path.open('r') as stream:
            try:
                fcntl.flock(stream, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError:
                return True
        return False
    except FileNotFoundError:
        return False


def holder_alive(root, holder):
    try:
        value = json.loads(holder)
        if value['host'] != socket.gethostname():
            return True  # Remote liveness is bounded by lease expiry.
        path = Path(root) / 'state' / 'holders' / (digest(holder) + '.lock')
        if not path.is_file():
            return False
        with path.open('a') as stream:
            try:
                fcntl.flock(stream, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError:
                return True
        return False
    except (ValueError, KeyError, TypeError):
        return False


SCHEMA = '''
CREATE TABLE IF NOT EXISTS stages (
 name TEXT PRIMARY KEY, input_hash TEXT NOT NULL, state TEXT NOT NULL,
 started REAL, finished REAL, detail TEXT NOT NULL DEFAULT '');
CREATE TABLE IF NOT EXISTS stage_outputs (
 name TEXT, path TEXT, sha256 TEXT NOT NULL, PRIMARY KEY(name,path));
CREATE TABLE IF NOT EXISTS jobs (
 id INTEGER PRIMARY KEY, kind TEXT NOT NULL, key TEXT NOT NULL,
 state TEXT NOT NULL CHECK(state IN ('todo','leased','done','parked')),
 tier INTEGER NOT NULL, attempts INTEGER NOT NULL DEFAULT 0, priority INTEGER NOT NULL,
 payload TEXT NOT NULL, holder TEXT, expiry REAL, token TEXT, result TEXT, reason TEXT,
 UNIQUE(kind,key));
CREATE TABLE IF NOT EXISTS dependencies (
 job INTEGER REFERENCES jobs(id), dependency INTEGER REFERENCES jobs(id),
 PRIMARY KEY(job,dependency), CHECK(job != dependency));
CREATE TABLE IF NOT EXISTS attempts (
 id INTEGER PRIMARY KEY, job INTEGER NOT NULL REFERENCES jobs(id), tier INTEGER NOT NULL,
 number INTEGER NOT NULL, token TEXT UNIQUE NOT NULL, result TEXT NOT NULL,
 cost TEXT NOT NULL, accepted INTEGER NOT NULL, finished REAL NOT NULL);
CREATE INDEX IF NOT EXISTS attempts_by_job ON attempts(job);
CREATE UNIQUE INDEX IF NOT EXISTS one_acceptance ON attempts(job) WHERE accepted=1;
CREATE TRIGGER IF NOT EXISTS attempts_no_update BEFORE UPDATE ON attempts
 BEGIN SELECT RAISE(ABORT,'attempt log is append-only'); END;
CREATE TRIGGER IF NOT EXISTS attempts_no_delete BEFORE DELETE ON attempts
 BEGIN SELECT RAISE(ABORT,'attempt log is append-only'); END;
CREATE TABLE IF NOT EXISTS reference_entries (
 program TEXT, address TEXT, symbol TEXT, file TEXT, start INTEGER, end INTEGER,
 evidence TEXT, PRIMARY KEY(program,address,symbol,file));
'''


class State:
    def __init__(self, root):
        self.root = Path(root)
        folder = self.root / 'state'
        folder.mkdir(parents=True, exist_ok=True)
        self.db = sqlite3.connect(folder / 'recon.db', isolation_level=None, timeout=30)
        self.db.row_factory = sqlite3.Row
        self.db.execute('PRAGMA journal_mode=WAL')
        self.db.execute('PRAGMA foreign_keys=ON')
        self.db.execute('PRAGMA synchronous=FULL')
        self.db.executescript(SCHEMA)
        # Repair the former lease-count interpretation in disposable databases.
        if self.db.execute('PRAGMA user_version').fetchone()[0] < 1:
            self.db.execute('UPDATE jobs SET attempts=(SELECT COUNT(*) FROM attempts a WHERE a.job=jobs.id AND a.accepted=0)')
            self.db.execute('PRAGMA user_version=1')

    def close(self):
        self.db.close()

    @contextmanager
    def transaction(self):
        self.db.execute('BEGIN IMMEDIATE')
        try:
            yield
            self.db.execute('COMMIT')
        except BaseException:
            self.db.execute('ROLLBACK')
            raise

    def stage_finished(self, name, inputs):
        row = self.db.execute('SELECT * FROM stages WHERE name=?', (name,)).fetchone()
        return bool(row and row['input_hash'] == inputs and row['state'] == 'done')

    def outputs_match(self, name, paths):
        from .util import file_hash
        recorded = dict(self.db.execute('SELECT path,sha256 FROM stage_outputs WHERE name=?', (name,)))
        return set(recorded) == set(paths) and all((self.root/path).is_file() and
            file_hash(self.root/path) == recorded[path] for path in paths)

    def record_outputs(self, name, paths):
        from .util import file_hash
        values = [(name, path, file_hash(self.root/path)) for path in paths]
        with self.transaction():
            self.db.execute('DELETE FROM stage_outputs WHERE name=?', (name,))
            self.db.executemany('INSERT INTO stage_outputs VALUES(?,?,?)', values)

    def stage_start(self, name, inputs):
        self.db.execute('DELETE FROM stage_outputs WHERE name=?', (name,))
        self.db.execute('INSERT INTO stages VALUES(?,?,?, ?,NULL,?) '
                        'ON CONFLICT(name) DO UPDATE SET input_hash=excluded.input_hash, '
                        'state=excluded.state,started=excluded.started,finished=NULL,detail=excluded.detail',
                        (name, inputs, 'running', time.time(), ''))

    def stage_end(self, name, state='done', detail=''):
        self.db.execute('UPDATE stages SET state=?,finished=?,detail=? WHERE name=?',
                        (state, time.time(), detail, name))

    def enqueue(self, kind, key, *, tier=0, priority=0, payload=None, dependencies=(), trial=False):
        if not isinstance(kind, str) or not kind or not isinstance(key, str) or not key:
            raise ReconError('job: kind and key must be nonempty strings')
        valid_tier = (type(tier) is int and tier >= 0) or (isinstance(tier, str) and 0 < len(tier) <= 128 and all(c.isalnum() or c in '_.-' for c in tier))
        if not valid_tier or type(priority) is not int:
            raise ReconError(f'job {kind}/{key}: invalid tier or priority')
        dependency_ids = []
        for dep in dependencies:
            if len(dep) != 2 or not all(isinstance(v, str) for v in dep):
                raise ReconError(f'job {kind}/{key}: dependency must be [kind, key]')
            row = self.db.execute('SELECT id FROM jobs WHERE kind=? AND key=?', tuple(dep)).fetchone()
            if row is None:
                raise ReconError(f'job {kind}/{key}: missing dependency {dep}')
            dependency_ids.append(row[0])
        definition = {'kind': kind, 'key': key, 'tier': tier, 'priority': priority,
                      'payload': payload or {}, 'dependencies': sorted([list(d) for d in dependencies])}
        path = self.root / 'results' / 'queue' / (digest([kind, key]) + '.json')
        existing = self.db.execute('SELECT payload FROM jobs WHERE kind=? AND key=?', (kind, key)).fetchone()
        if existing and bool(json.loads(existing['payload']).get('trial', False)) != trial:
            raise ReconError(f'job {kind}/{key}: trial mode changed; use a new key')
        if trial and path.exists():
            raise ReconError(f'job {kind}/{key}: trial has a versioned definition; use a new key')
        if path.exists() and json.loads(path.read_text()) != definition:
            raise ReconError(f'job {kind}/{key}: definition changed; use a new key')
        if trial:
            definition['payload'] = dict(definition['payload'], trial=True)
        else:
            from .journal import generated_json
            generated_json(self.root, path.relative_to(self.root).as_posix(), definition)
        with self.transaction():
            job = self._insert(definition)
            for dependency in dependency_ids:
                if job == dependency:
                    raise ReconError(f'job {kind}/{key}: self dependency')
                self.db.execute('INSERT OR IGNORE INTO dependencies VALUES(?,?)', (job, dependency))
        return job

    def _insert(self, d):
        self.db.execute('INSERT OR IGNORE INTO jobs(kind,key,state,tier,priority,payload) '
                        "VALUES(?,?,'todo',?,?,?)", (d['kind'], d['key'], d['tier'], d['priority'], dumps(d['payload'])))
        return self.db.execute('SELECT id FROM jobs WHERE kind=? AND key=?', (d['kind'], d['key'])).fetchone()[0]

    def rebuild(self):
        definitions = [json.loads(p.read_text()) for p in sorted((self.root / 'results' / 'queue').glob('*.json'))]
        with self.transaction():
            for d in definitions:
                self._insert(d)
            for d in definitions:
                job = self.db.execute('SELECT id FROM jobs WHERE kind=? AND key=?', (d['kind'], d['key'])).fetchone()[0]
                for dep in d['dependencies']:
                    row = self.db.execute('SELECT id FROM jobs WHERE kind=? AND key=?', dep).fetchone()
                    if row is None:
                        raise ReconError(f"job {d['kind']}/{d['key']}: missing dependency {dep}")
                    if row[0] == job:
                        raise ReconError(f"job {d['kind']}/{d['key']}: self dependency")
                    self.db.execute('INSERT OR IGNORE INTO dependencies VALUES(?,?)', (job, row[0]))
            cycle = self.db.execute('WITH RECURSIVE reach(a,b) AS ('
                                    'SELECT job,dependency FROM dependencies UNION '
                                    'SELECT reach.a,d.dependency FROM reach JOIN dependencies d ON reach.b=d.job) '
                                    'SELECT a FROM reach WHERE a=b LIMIT 1').fetchone()
            if cycle:
                raise ReconError(f'job dependency cycle at id {cycle[0]}')
        receipts = [json.loads(p.read_text()) for p in sorted((self.root / 'results' / 'attempts').glob('*.json'))]
        for receipt in sorted(receipts, key=lambda r: (r['kind'], r['key'], r['number'], r['token'])):
            with self.transaction():
                self._apply(receipt)

    def recover(self, now=None):
        now = time.time() if now is None else now
        with self.transaction():
            rows = self.db.execute("SELECT id,holder,expiry FROM jobs WHERE state='leased'").fetchall()
            ids = [r['id'] for r in rows if r['expiry'] <= now or not holder_alive(self.root, r['holder'])]
            for job in ids:
                self.db.execute("UPDATE jobs SET state='todo',holder=NULL,expiry=NULL,token=NULL WHERE id=?", (job,))
        return len(ids)

    def lease(self, holder, seconds, *, kind=None, key=None):
        with self.transaction():
            row = self.db.execute("SELECT * FROM jobs j WHERE (? IS NULL OR kind=?) AND (? IS NULL OR key=?) AND state='todo' AND NOT EXISTS ("
                                  "SELECT 1 FROM dependencies d JOIN jobs p ON p.id=d.dependency "
                                  "WHERE d.job=j.id AND p.state!='done') ORDER BY priority DESC,id LIMIT 1", (kind, kind, key, key)).fetchone()
            if row is None:
                return None
            token = uuid.uuid4().hex
            self.db.execute("UPDATE jobs SET state='leased',holder=?,expiry=?,token=? WHERE id=?",
                            (holder, time.time() + seconds, token, row['id']))
            return dict(self.db.execute('SELECT * FROM jobs WHERE id=?', (row['id'],)).fetchone())

    def heartbeat(self, holder, seconds):
        self.db.execute("UPDATE jobs SET expiry=? WHERE state='leased' AND holder=?", (time.time() + seconds, holder))

    def unlease(self, job):
        self.db.execute("UPDATE jobs SET state='todo',holder=NULL,expiry=NULL,token=NULL "
                        "WHERE state='leased' AND id=? AND token=?", (job['id'], job['token']))

    def release(self, holder):
        self.db.execute("UPDATE jobs SET state='todo',holder=NULL,expiry=NULL,token=NULL "
                        "WHERE state='leased' AND holder=?", (holder,))

    def accept(self, job, result, max_attempts=3, *, trial=False):
        # The coordinator owns run_lock. Git/ownership validation occurs outside
        # the write transaction; the lease is checked again before publication.
        row = self.db.execute("SELECT * FROM jobs WHERE id=? AND state='leased' AND token=? AND holder=?",
                              (job['id'], job['token'], job['holder'])).fetchone()
        if row is None:
            return False
        if bool(json.loads(row['payload']).get('trial', False)) != trial:
            raise ReconError('job: trial mode changed during acceptance')
        if trial:
            result = dict(result, trial=True)
        success = result.get('ok') is True
        failures = row['attempts'] + int(not success)
        state = 'done' if success else ('parked' if failures >= max_attempts else 'todo')
        number = self.db.execute('SELECT COUNT(*) FROM attempts WHERE job=?', (job['id'],)).fetchone()[0] + 1
        receipt = {'kind': job['kind'], 'key': job['key'], 'tier': job['tier'],
                   'number': number, 'token': job['token'], 'result': result,
                   'cost': result.get('cost', {}), 'state': state, 'finished': time.time()}
        publish = None
        if not trial:
            from .journal import prepare_generated
            publish = prepare_generated(self.root, 'results/attempts/' + job['token'] + '.json', dumps(receipt).encode())
        with self.transaction():
            row = self.db.execute("SELECT id FROM jobs WHERE id=? AND state='leased' AND token=? AND holder=?",
                                  (job['id'], job['token'], job['holder'])).fetchone()
            if row is None:
                return False
            if publish is not None:
                publish()
            self._apply(receipt)
        return True

    def _apply(self, receipt):
        row = self.db.execute('SELECT id,state FROM jobs WHERE kind=? AND key=?',
                              (receipt['kind'], receipt['key'])).fetchone()
        if row is None:
            raise ReconError(f"receipt: missing job {receipt['kind']}/{receipt['key']}")
        if self.db.execute('SELECT 1 FROM attempts WHERE token=?', (receipt['token'],)).fetchone():
            return
        if row['state'] == 'done':
            raise ReconError('receipt conflicts with an already accepted result')
        self.db.execute('INSERT INTO attempts(job,tier,number,token,result,cost,accepted,finished) VALUES(?,?,?,?,?,?,?,?)',
                        (row['id'], receipt['tier'], receipt['number'], receipt['token'], dumps(receipt['result']),
                         dumps(receipt['cost']), int(receipt['state'] == 'done'), receipt['finished']))
        self.db.execute('UPDATE jobs SET state=?,attempts=attempts+?,result=?,reason=?,holder=NULL,expiry=NULL,token=NULL WHERE id=?',
                        (receipt['state'], int(receipt['result'].get('ok') is not True), dumps(receipt['result']),
                         (receipt['result'].get('reason') or 'executor failed') if receipt['state'] == 'parked' else None, row['id']))

    def status(self):
        return {'stages': [dict(r) for r in self.db.execute('SELECT * FROM stages ORDER BY started,name')],
                'jobs': [dict(r) for r in self.db.execute('SELECT kind,state,COUNT(*) AS count FROM jobs GROUP BY kind,state ORDER BY kind,state')],
                'parked': [dict(r) for r in self.db.execute("SELECT kind,key,reason FROM jobs WHERE state='parked' ORDER BY kind,key")]}


def invalidate_stage(root, name):
    """Direct publishers invalidate successful skips before changing any output."""
    if not (Path(root)/'state/recon.db').exists():
        return
    state = State(root)
    try:
        with state.transaction():
            state.db.execute('DELETE FROM stage_outputs WHERE name=?', (name,))
            state.db.execute("UPDATE stages SET state='stale' WHERE name=? AND state='done'", (name,))
    finally:
        state.close()
