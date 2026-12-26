"""Judge hosts: the comparison of corpus objects and of measured units on configured machines beside the
local judge processes.

The table judge_hosts of recon.local.toml lists the machines; without it nothing here runs. Each host runs
`workers` judge workers (recon/judge_worker.py), one per SSH connection, which stay open while a pass lasts.
The local processes and the workers pull the next object from one queue, the biggest first. A host which
cannot be reached, fails, is too slow or answers anything unexpected is dropped for the run with one line,
and its open objects are judged elsewhere. The client writes the score of an object of a host as the local
processes write theirs. A share of the objects of each host is judged again here. A difference drops the
host, and every object which it judged in the run is judged again.

The units of a production measurement (recon/progress_parallel.py) use the same dispatcher: an item names a
unit request of recon/unit_results.py in place of the record number, nothing is saved, and the answer is the
plain result of the unit, compressed.
"""
from collections import deque
from contextlib import contextmanager
import hashlib
import heapq
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import threading
import time
import zlib

from . import build, judge_worker, remote
from .config import AUDIT_PERCENT
from .judge_worker import JSON, ZLIB, Refused
from .output import status as log
from .util import file_hash

ROWS = Path(__file__).with_name('bulk_rows.py')
UNITS = Path(__file__).with_name('unit_results.py')
# From the start of the SSH connection to the answer of the worker, upload of the original included.
START_SECONDS = 240
# A host has this long for an object: ten minutes and ten minutes per million bytes. One worker needs up to
# about four minutes per million bytes for big objects; small ones take seconds.
ITEM_SECONDS = 600
ITEM_SECONDS_PER_MB = 600
# A local process without other work also judges an object which a host has held this long. The first rows
# are taken, and the later ones are compared with them.
LATE_SECONDS = 30
CLOSE_SECONDS = 10


class Failed(Exception):
    """A host which can no longer be used in this run."""


def settings(config):
    """The validated table judge_hosts, or None without configured hosts."""
    value = getattr(config, 'data', {}).get('judge_hosts')
    return value if isinstance(value, dict) and value.get('hosts') else None


def argv(host, code):
    """The SSH command which starts one worker, at a lower priority than other work there.

    Keepalive messages end a connection whose network is gone within a minute. -S keeps the site code of the
    host (.pth files, sitecustomize) out of the worker, which needs the standard library only.
    """
    command = remote.ssh_command(host, 'exec nice -n 10 python3 -I -S -B -c '+shlex.quote(code))
    return command[:1]+['-o', 'ServerAliveInterval=15', '-o', 'ServerAliveCountMax=4']+command[1:]


def bundle(root, original):
    """The start frame: the worker, the rows and unit modules, the match package which judge_hash covers, the original."""
    package = Path(build.__file__).resolve().parent.parent/'match'
    files = {'match/'+p.name: p.read_bytes().decode('utf-8') for p in sorted(package.glob('*.py'))}
    files['bulk_rows.py'] = ROWS.read_bytes().decode('utf-8')
    files['unit_results.py'] = UNITS.read_bytes().decode('utf-8')
    files['judge_worker.py'] = Path(judge_worker.__file__).read_bytes().decode('utf-8')
    return dict(protocol=judge_worker.PROTOCOL, root=root, files=files, original=original)


def expected(program):
    """The hashes which a worker must report before any of its rows is accepted."""
    return dict(judge=build.judge_hash(), rows=file_hash(ROWS), units=file_hash(UNITS),
                worker=file_hash(judge_worker.__file__), original=file_hash(program))


def transport():
    """The hash of the code between the rows of a worker and a saved score: the worker and this client. A saved
    score of a host with another value is judged again."""
    return hashlib.sha256((file_hash(judge_worker.__file__)+file_hash(__file__)).encode()).hexdigest()


def stop_pool(pool):
    """End the local judge processes at once. A copy of an object which a host held long is of no use any more
    once its call has returned, and is not waited for."""
    terminate = getattr(pool, 'terminate_workers', None)
    if terminate is not None:
        terminate()
        return
    # Before Python 3.14: shutdown forgets the processes.
    processes = list((getattr(pool, '_processes', None) or {}).values())
    pool.shutdown(wait=False, cancel_futures=True)
    for process in processes:
        try:
            if process.is_alive():
                process.terminate()
        except ValueError:
            pass


def audited(stamp, percent):
    """Whether this computer judges the object of a stamp again. The stamp alone decides."""
    value = int.from_bytes(hashlib.sha256(('audit '+stamp).encode()).digest()[:8], 'big')
    return value*100 < percent*2**64


def _order(stamp):
    return hashlib.sha256(('audit '+stamp).encode()).digest()


def item_seconds(size):
    return ITEM_SECONDS+ITEM_SECONDS_PER_MB*size/1e6


def _valid(rows):
    return type(rows) is list and all(type(r) is list and len(r) == 5 and all(
        v is None or type(v) in (str, int, float) for v in r) for r in rows)


class Channel:
    """One worker behind one SSH connection."""

    def __init__(self, command):
        self.errors = tempfile.TemporaryFile()
        self.serial = 0
        self.closer = None
        # The runtime providers which this worker has received.
        self.providers = set()
        try:
            self.process = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                            stderr=self.errors)
        except OSError as error:
            self.errors.close()
            raise Failed('cannot start SSH: '+str(error)) from None

    @contextmanager
    def deadline(self, seconds, what):
        """Ends the connection when the answer takes longer. A broken connection becomes Failed."""
        expired = threading.Event()

        def stop():
            expired.set()
            self.kill()
        timer = threading.Timer(seconds, stop)
        timer.daemon = True
        timer.start()
        try:
            yield
        except (EOFError, OSError, ValueError, Refused) as error:
            if expired.is_set():
                raise Failed(f'no answer within {seconds:.0f} s for {what}') from None
            raise Failed(self.reason(error)) from None
        finally:
            timer.cancel()
        if expired.is_set():
            raise Failed(f'no answer within {seconds:.0f} s for {what}')

    def reason(self, error):
        detail = ''
        try:
            status = self.process.wait(timeout=2)
        except subprocess.TimeoutExpired:
            status = None
        try:
            end = self.errors.seek(0, os.SEEK_END)
            self.errors.seek(max(0, end-400))
            detail = ' '.join(self.errors.read(400).decode('utf-8', 'replace').split())
        except (OSError, ValueError):
            pass
        text = str(error) if isinstance(error, Refused) else 'connection ended'+(f' with status {status}' if status else '')
        return text+(': '+detail if detail else '')

    def receive(self, kinds=(JSON,)):
        kind, value = judge_worker.read(self.process.stdout, kinds)
        if kind == ZLIB:
            value = judge_worker.parse(judge_worker.unpack(ZLIB, value, judge_worker.MAX_JSON))
        if isinstance(value, dict) and 'error' in value:
            raise Failed('worker error: '+str(value['error'])[:300])
        if not isinstance(value, dict):
            raise Failed('unexpected answer')
        return value

    def start(self, start, program, stored):
        """The greeting of the worker. stored() is called once the original is in the store of the host."""
        with self.deadline(START_SECONDS, 'the start'):
            judge_worker.write(self.process.stdin, JSON, start)
            value = self.receive()
            if value == dict(need='original'):
                data = Path(program).read_bytes()
                if hashlib.sha256(data).hexdigest() != start['original']['sha256']:
                    raise Failed('the original changed during the run')
                judge_worker.write(self.process.stdin, ZLIB, zlib.compress(data, 1))
                value = self.receive()
            if value != dict(have='original'):
                raise Failed('unexpected answer at the start')
            stored()
            return self.receive()

    def judge(self, path, record):
        """The rows of one object, after the worker confirmed its hash. A unit request gives its plain result."""
        if type(record) is dict:
            return self.unit(path, record)
        data = Path(path).read_bytes()
        sha256 = hashlib.sha256(data).hexdigest()
        self.serial += 1
        with self.deadline(item_seconds(len(data)), Path(path).parent.name):
            judge_worker.write(self.process.stdin, JSON, dict(item=self.serial, record=record, sha256=sha256,
                                                              size=len(data)))
            judge_worker.write(self.process.stdin, ZLIB, zlib.compress(data, 1))
            value = self.receive()
        if set(value) != {'item', 'sha256', 'rows'} or value['item'] != self.serial or value['sha256'] != sha256:
            raise Failed('answer for another object')
        if not _valid(value['rows']):
            raise Failed('invalid rows')
        return value['rows']

    def unit(self, path, request):
        """The plain result of one unit. A runtime provider which the worker lacks goes with the request."""
        data = Path(path).read_bytes()
        sha256 = hashlib.sha256(data).hexdigest()
        if sha256 != request['sha256']:
            raise ValueError('the object changed during the measurement')
        unit, provider, extra = dict(request), None, None
        if unit['runtime'] is not None:
            runtime = dict(unit['runtime'])
            where = runtime.pop('path')
            unit['runtime'] = runtime
            if runtime['sha256'] not in self.providers:
                extra = Path(where).read_bytes()
                if hashlib.sha256(extra).hexdigest() != runtime['sha256']:
                    raise ValueError('the runtime provider changed during the measurement')
                provider = dict(sha256=runtime['sha256'], size=len(extra))
        self.serial += 1
        with self.deadline(item_seconds(len(data)), 'unit '+str(request['record'])):
            judge_worker.write(self.process.stdin, JSON, dict(item=self.serial, sha256=sha256, size=len(data),
                                                              unit=unit, provider=provider))
            judge_worker.write(self.process.stdin, ZLIB, zlib.compress(data, 1))
            if extra is not None:
                judge_worker.write(self.process.stdin, ZLIB, zlib.compress(extra, 1))
            value = self.receive((JSON, ZLIB))
        if provider is not None:
            self.providers.add(provider['sha256'])
        if set(value) != {'item', 'sha256', 'result'} or value['item'] != self.serial or value['sha256'] != sha256:
            raise Failed('answer for another object')
        return value['result']

    def kill(self):
        try:
            self.process.kill()
        except OSError:
            pass

    def end_input(self):
        """Close the input of the worker in a thread of its own. A write of another thread to a host which reads
        no more holds the stream until the connection ends; the close must not wait for it."""
        if self.closer is None:
            self.closer = threading.Thread(target=self._close_input, daemon=True)
            self.closer.start()

    def _close_input(self):
        try:
            self.process.stdin.close()
        except (OSError, ValueError):
            pass

    def close(self, wait=CLOSE_SECONDS):
        """End of input ends the worker. One which does not end is killed."""
        self.end_input()
        try:
            self.process.wait(timeout=wait)
        except subprocess.TimeoutExpired:
            self.kill()
            try:
                self.process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                pass
        self.closer.join(5)
        for stream in (self.process.stdout, self.errors):
            try:
                stream.close()
            except OSError:
                pass


class _Host:
    def __init__(self, settings):
        self.settings = settings
        self.label = settings['host']
        self.stored = False
        self.dropped = None
        self.channels = []
        self.judged = []
        self.audits = 0
        self.count = 0
        self.greeted = 0


class _Run:
    """One call of map: its items, accepted rows and the place which judged each."""

    def __init__(self, sequence, function, items):
        self.sequence, self.function, self.items = sequence, function, items
        self.results, self.hosts, self.waiting = {}, {}, 0
        # Objects which a host holds, with the time it took them, and those of them which are judged here too.
        self.flight, self.copied = {}, set()
        # The hosts of which an object of this call is judged again here.
        self.audited = set()
        self.error = None
        self.finished = False


class Dispatcher:
    """In place of the local process pool: map(function, items) judges every item here or on a host.

    function is the local judge, items are (path of unit.o, record number, stamp). save(path, stamp, rows,
    host=None) writes the score of an item; host is the transport() of rows of a host. rows(item) judges an item
    without saving: a late copy runs it, so that a copy which ends after its call writes nothing; without it a
    copy runs function. For the units of a measurement an item names a unit request in place of the record
    number, save is None, check(item, result) refuses an invalid result of a host by an exception, and the
    lines go to stream.
    """

    def __init__(self, config, program, pool, local, save, check=None, stream=None, rows=None):
        value = settings(config)
        self.program, self.pool, self.save, self.rows = str(program), pool, save, rows
        self.transport = transport()
        self.check, self.stream = check, stream
        self.percent = value.get('audit_percent', AUDIT_PERCENT)
        self.expected = expected(program)
        self.original = dict(sha256=self.expected['original'], size=os.stat(program).st_size)
        self.ready = threading.Condition()
        self.queue, self.audits, self.runs, self.active = [], deque(), 0, []
        self.closed = False
        self.audited = self.copies = 0
        self.hosts = [_Host(dict(h)) for h in value['hosts']]
        # The places start with the first object, so that a pass which judges nothing connects to no host.
        self.threads = [threading.Thread(target=self._local, daemon=True) for _ in range(local)]
        for host in self.hosts:
            self.threads += [threading.Thread(target=self._remote, args=(host, n), daemon=True)
                             for n in range(host.settings['workers'])]
        self.started = False

    def __enter__(self):
        return self

    def start(self):
        with self.ready:
            if not self.started:
                self.started = True
                for thread in self.threads:
                    thread.start()

    def __exit__(self, *error):
        self.close()

    # --- the work ----------------------------------------------------------------------------------

    def map(self, function, items):
        items = list(items)
        if not items:
            return []
        current = expected(self.program)
        self.start()
        with self.ready:
            if current != self.expected:
                for host in self.hosts:
                    self._drop(host, 'the judge, the rows module or the original changed during the run')
            self.runs += 1
            run = _Run(self.runs, function, items)
            self.active.append(run)
            for index, item in enumerate(items):
                heapq.heappush(self.queue, (-_size(item[0]), run.sequence, index, run))
            self.ready.notify_all()
            try:
                while True:
                    if run.error is not None:
                        raise run.error
                    if len(run.results) == len(items) and not run.waiting and not self._require(run):
                        return [run.results[n] for n in range(len(items))]
                    self.ready.wait(5)
            finally:
                run.finished = True
                self.active.remove(run)
                self.queue = [entry for entry in self.queue if entry[3] is not run]
                heapq.heapify(self.queue)
                self.audits = deque(entry for entry in self.audits if entry[0] is not run)

    def _require(self, run):
        """Queue the audit which a host still needs in this call: one object of each host at least, the smallest,
        so that the call waits least for it. The stamps choose the others."""
        added = False
        for host in self.hosts:
            mine = [n for n, h in run.hosts.items() if h is host]
            if mine and host not in run.audited:
                index = min(mine, key=lambda n: (_size(run.items[n][0]), _order(run.items[n][2])))
                self._audit(run, index, host)
                added = True
        return added

    def _audit(self, run, index, host):
        host.audits += 1
        run.audited.add(host)
        run.waiting += 1
        self.audits.append((run, index, host))
        self.ready.notify_all()

    def _late(self):
        """The object which a host has held longest, if longer than LATE_SECONDS and not judged here yet."""
        now, found = time.monotonic(), None
        for run in self.active:
            for index, (taken, _) in run.flight.items():
                if (now-taken >= LATE_SECONDS and index not in run.copied and index not in run.results
                        and (found is None or taken < found[0])):
                    found = taken, run, index
        return found and found[1:]

    def _local(self):
        while True:
            with self.ready:
                while True:
                    if self.closed:
                        return
                    if self.audits:
                        (run, index, host), kind = self.audits.popleft(), 'audit'
                        break
                    if self.queue:
                        entry = heapq.heappop(self.queue)
                        run, index, host, kind = entry[3], entry[2], None, 'item'
                        break
                    late = self._late()
                    if late:
                        (run, index), host, kind = late, None, 'copy'
                        run.copied.add(index)
                        self.copies += 1
                        break
                    self.ready.wait(5)
            function = self.rows if kind == 'copy' and self.rows is not None else run.function
            try:
                rows = self.pool.submit(function, run.items[index]).result()
            except Exception as error:
                with self.ready:
                    run.error = run.error or error
                    self.ready.notify_all()
                continue
            with self.ready:
                if kind == 'item':
                    run.results[index] = rows
                elif kind == 'audit':
                    run.waiting -= 1
                    self.audited += 1
                    if run.hosts.get(index) is host and _text(rows) != _text(run.results[index]):
                        self._condemn(host, run, index, rows)
                elif index in run.results:
                    # The host answered first: this is an audit of its rows, also after the call returned them.
                    holder = run.hosts.get(index)
                    if holder is not None:
                        self.audited += 1
                        run.audited.add(holder)
                        if _text(rows) != _text(run.results[index]):
                            self._condemn(holder, run, index, rows)
                elif not run.finished:
                    if function is self.rows and self.save is not None:
                        path, _, stamp = run.items[index]
                        try:
                            self.save(path, stamp, rows)
                        except OSError as error:
                            run.error = run.error or error
                    run.results[index] = rows
                self.ready.notify_all()

    def _remote(self, host, number):
        with self.ready:
            while number and not self.closed and host.dropped is None and not host.stored:
                self.ready.wait()
            if self.closed or host.dropped is not None:
                return
        channel = None
        try:
            key = Path(host.settings['identity_file'])
            if not key.is_file():
                raise Failed('missing SSH identity file')
            channel = Channel(argv(host.settings, judge_worker.LOADER))
            with self.ready:
                host.channels.append(channel)
                if self.closed or host.dropped is not None:
                    channel.kill()
                    return
            hello = channel.start(bundle(host.settings['root'], self.original), self.program,
                                  lambda: self._stored(host))
            self._greeting(hello)
        except Exception as error:
            with self.ready:
                if not self.closed:
                    self._drop(host, str(error) if isinstance(error, Failed) else 'unexpected '+repr(error)[:200])
            return
        with self.ready:
            host.greeted += 1
        while True:
            with self.ready:
                while not self.closed and host.dropped is None and not self.queue:
                    self.ready.wait()
                if self.closed or host.dropped is not None:
                    return
                entry = heapq.heappop(self.queue)
                run, index = entry[3], entry[2]
                run.flight[index] = time.monotonic(), host
            path, record, stamp = run.items[index]
            try:
                rows = channel.judge(path, record)
                if self.check is not None:
                    self.check(run.items[index], rows)
            except Exception as error:
                with self.ready:
                    run.flight.pop(index, None)
                    self._return(run, index, entry)
                    if not self.closed:
                        self._drop(host, str(error) if isinstance(error, Failed) else 'unexpected '+repr(error)[:200])
                    self.ready.notify_all()
                return
            with self.ready:
                run.flight.pop(index, None)
                self.ready.notify_all()
                if host.dropped is not None:
                    self._return(run, index, entry)
                    return
                if run.finished:
                    continue
                if index in run.results:
                    # This computer answered first; the rows of the host are compared with its rows.
                    if _text(rows) != _text(run.results[index]):
                        self._condemn(host, run, index, run.results[index])
                    continue
                try:
                    if self.save is not None:
                        self.save(path, stamp, rows, self.transport)
                except OSError as error:
                    run.error = run.error or error
                    continue
                run.results[index], run.hosts[index] = rows, host
                host.judged.append((run, index))
                host.count += 1
                if audited(stamp, self.percent):
                    self._audit(run, index, host)

    def _return(self, run, index, entry):
        """Under the lock. An object which a host gave up goes back to the queue, unless it is judged here."""
        if not run.finished and index not in run.results and index not in run.copied:
            heapq.heappush(self.queue, entry)

    def _stored(self, host):
        with self.ready:
            host.stored = True
            self.ready.notify_all()

    def _greeting(self, hello):
        found = {k: hello.get(k) for k in self.expected}
        if hello.get('hello') != judge_worker.PROTOCOL or found != self.expected:
            differ = sorted(k for k in self.expected if found[k] != self.expected[k]) or ['protocol']
            raise Failed('the host runs another '+', '.join(differ))
        try:
            version = tuple(int(part) for part in str(hello.get('python')).split('.')[:2])
        except ValueError:
            version = ()
        if version < (3, 11):
            raise Failed('Python 3.11 or newer is required, the host has '+str(hello.get('python'))[:40])

    # --- dropping --------------------------------------------------------------------------------

    def _drop(self, host, reason, loud=False):
        """Under the lock. The host takes no further object in this run. Its connections end."""
        if host.dropped is not None:
            return
        # Text of a host reaches the terminal without its control characters.
        reason = ''.join(c if c.isprintable() else '?' for c in reason)
        host.dropped = reason
        for channel in host.channels:
            channel.kill()
        if loud:
            log('JUDGE HOST', host.label, 'DROPPED:', reason, flush=True, file=self.stream)
        else:
            log('Judge host', host.label, 'dropped for this run:', reason, flush=True, file=self.stream)
        self.ready.notify_all()

    def _condemn(self, host, run, index, rows):
        """Under the lock. The rows of a host differ from the local ones for one object."""
        again = removed = 0
        for other, number in host.judged:
            path = other.items[number][0]
            if other.finished:
                if self.save is not None:
                    _forget(path)
                    removed += 1
            elif number == index and other is run:
                # The rows of here replace those of the host, also in its saved score: a late copy saves nothing.
                if self.save is not None:
                    try:
                        self.save(path, other.items[number][2], rows)
                    except OSError:
                        _forget(path)
                other.results[number] = rows
                other.hosts.pop(number)
            else:
                if self.save is not None:
                    _forget(path)
                del other.results[number]
                other.hosts.pop(number)
                heapq.heappush(self.queue, (-_size(path), other.sequence, number, other))
                again += 1
        host.judged = []
        for entry in [e for e in self.audits if e[2] is host]:
            self.audits.remove(entry)
            entry[0].waiting -= 1
        self._drop(host, f'its rows differ from the rows of this computer for {Path(run.items[index][0]).parent.name}; '
                         f'{again} objects of this run are judged again elsewhere, {removed} saved scores removed', loud=True)

    # --- end -------------------------------------------------------------------------------------

    def close(self):
        with self.ready:
            self.closed = True
            self.ready.notify_all()
            channels = [c for host in self.hosts for c in host.channels]
        for channel in channels:
            channel.end_input()
        end = time.monotonic()+CLOSE_SECONDS
        for channel in channels:
            channel.close(max(0.1, end-time.monotonic()))
        for thread in self.threads if self.started else ():
            thread.join(timeout=max(0.1, end-time.monotonic()))
        judged = sum(h.count for h in self.hosts)
        if judged or any(h.dropped for h in self.hosts):
            each = ', '.join(f'{h.label} {h.count}' for h in self.hosts)
            log(f'Judge hosts: {judged} objects judged on hosts ({each}), {self.audited} of them judged again here, '
                f'{self.copies} late ones judged here as well, '
                f'{sum(h.dropped is not None for h in self.hosts)} of {len(self.hosts)} hosts dropped', flush=True,
                file=self.stream)


def _size(path):
    try:
        return os.stat(path).st_size
    except OSError:
        return 0


def _text(rows):
    return json.dumps(rows)


def _forget(path):
    """A saved score from a host which is no longer trusted."""
    try:
        Path(path).with_name('score.json').unlink(missing_ok=True)
    except OSError:
        pass
