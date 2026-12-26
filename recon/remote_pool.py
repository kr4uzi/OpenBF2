"""Process-scoped persistent SSH channels for an explicitly selected build host."""
import base64
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import zlib

from recon import remote
from recon.config import ReconError
from recon.lifetime import CommandInterrupted, command_signals
from recon.util import file_hash


# Each frame holds one ordinary gzip exchange, including its digest table.
# Leave room for the transfer header and the gzip worst-case expansion.
_MAX_REQUEST = 544*remote.MIB
_MAX_REPLY = sum(remote.OUTPUTS.values())+32*remote.MIB
_lock = threading.Lock()
_active = {}


def _key(config):
    return os.getpid(), config.root, tuple(tuple(sorted(host.items())) for host in remote.hosts(config))


def current(config):
    with _lock:
        return _active.get(_key(config))


@contextmanager
def pool(config, workers):
    if type(workers) is not int or not 0 <= workers <= 4:
        raise ReconError('build_host: expected zero to four SSH workers')
    if not workers or not remote.enabled(config):
        yield None
        return
    key = _key(config)
    with _lock:
        shared = _active.get(key)
        if shared is None:
            hosts = [host.copy() for host in remote.hosts(config)]
            if len(hosts) > 1:
                from recon import remote_hosts
                shared = _active[key] = _Pool(hosts, workers, remote_hosts.state(config))
            else:
                shared = _active[key] = _Pool(hosts, workers)
        elif shared.size != workers:
            raise ReconError('build_host: conflicting active worker counts')
        shared.owners += 1
    try:
        yield shared
    finally:
        with _lock:
            shared.owners -= 1
            close = not shared.owners
            if close:
                del _active[key]
        if close:
            shared.close()


def _bootstrap():
    # The checkout on the kit host need not contain these adapters. Only
    # trusted coordinator modules are supplied, never source or CLI arguments.
    modules = ['remote', 'remote_runner', 'remote_pool']
    payload = {name: Path(__file__).with_name(name+'.py').read_text(encoding='utf-8') for name in modules}
    encoded = base64.b64encode(zlib.compress(json.dumps(payload).encode())).decode('ascii')
    return f"""import base64, json, recon, sys, types, zlib
for name, source in json.loads(zlib.decompress(base64.b64decode('{encoded}'))).items():
    module = types.ModuleType('recon.'+name)
    module.__package__ = 'recon'
    sys.modules[module.__name__] = module
    setattr(recon, name, module)
    exec(compile(source, '<'+module.__name__+'>', 'exec'), module.__dict__)
recon.remote_pool.main()
"""


def _send(stream, message, files, limit):
    with tempfile.TemporaryFile() as frame:
        remote.pack(frame, message, files)
        size = frame.tell()
        if size > limit:
            raise ReconError('build_host: oversized SSH frame')
        frame.seek(0)
        stream.write(size.to_bytes(8, 'big'))
        shutil.copyfileobj(frame, stream, remote.MIB)
        stream.flush()


def _receive(stream, frame, limit):
    header = stream.read(8)
    if not header:
        return False
    remaining = int.from_bytes(header, 'big')
    if len(header) != 8 or not 0 < remaining <= limit:
        raise ReconError('build_host: invalid SSH frame length')
    while remaining:
        data = stream.read(min(remaining, remote.MIB))
        if not data:
            # On the coordinator: the connection ended before the reply.
            raise remote.Unreachable('build_host: truncated SSH frame')
        frame.write(data)
        remaining -= len(data)
    frame.seek(0)
    return True


def _changes(files, previous):
    manifest, changed = {}, {}
    for name, size, checksum in remote.inventory(files, inputs=True):
        if name.startswith('sources/'):
            manifest[name] = [size, checksum]
            if previous.get(name) == manifest[name]:
                continue
        changed[name] = files[name]
    return manifest, changed


def _fingerprint(manifest):
    return hashlib.sha256(json.dumps(manifest, sort_keys=True, separators=(',', ':')).encode()).hexdigest()


def _delta(previous, manifest):
    # Unchanged hashes dominated the compressed request on large trees.
    updates = {name: row for name, row in manifest.items() if previous.get(name) != row}
    return dict(updates=updates, removed=sorted(previous.keys()-manifest.keys()), digest=_fingerprint(manifest))


def _expand(previous, delta):
    if (not isinstance(delta, dict) or not isinstance(delta.get('updates'), dict)
            or not isinstance(delta.get('removed'), list)):
        raise ReconError('build_host: invalid manifest update')
    result = previous.copy()
    for name in delta['removed']:
        if not isinstance(name, str) or name not in result or name in delta['updates']:
            raise ReconError('build_host: invalid manifest removal')
        del result[name]
    result.update(delta['updates'])
    if _fingerprint(result) != delta.get('digest'):
        raise ReconError('build_host: source manifest digest mismatch')
    return result


class _Channel:
    def __init__(self, host, number=0):
        self.number = number
        self.sent = {}
        self.serial = 0
        self.errors = tempfile.TemporaryFile()
        try:
            self.process = subprocess.Popen(remote.ssh(host, _bootstrap()), stdin=subprocess.PIPE,
                                            stdout=subprocess.PIPE, stderr=self.errors)
        except BaseException:
            self.errors.close()
            raise

    def exchange(self, request, files, work, timeout):
        manifest, changed = _changes(files, self.sent)
        self.serial += 1
        previous = self.sent if request.get('sources') else {}
        request = dict(request, manifest=_delta(previous, manifest), serial=self.serial)
        expired = threading.Event()

        def stop():
            expired.set()
            self.process.kill()

        timer = threading.Timer(timeout, stop)
        timer.daemon = True
        timer.start()
        try:
            _send(self.process.stdin, request, changed, _MAX_REQUEST)
            with tempfile.TemporaryFile() as frame:
                if not _receive(self.process.stdout, frame, _MAX_REPLY):
                    raise EOFError
                response = remote.response(frame, request['pins'], work, serial=self.serial)
            if request.get('sources'):
                self.sent = manifest
            sent = manifest.keys() & changed.keys()
            stats = dict(requests=1, files_sent=len(sent), files_reused=len(manifest)-len(sent),
                         bytes_sent=sum(manifest[name][0] for name in sent))
            for name in ('container_starts', 'warm_commands', 'identity_checks', 'identity_reuses'):
                stats[name] = response['stats'][name]
            return response, stats
        except (EOFError, OSError) as error:
            if expired.is_set():
                raise remote.TimedOut('build_host: SSH operation timed out') from error
            try:
                status = self.process.wait(timeout=1)
            except subprocess.TimeoutExpired:
                status = None
            end = self.errors.seek(0, os.SEEK_END)
            self.errors.seek(max(0, end-1024))
            detail = self.errors.read(1024).decode('utf-8', 'replace').strip()
            reason = f'SSH exit {status}' if status else 'SSH channel closed'
            # SSH still running after an error of this side (a missing input, a full disk) is no lost host.
            lost = remote.ended(status) and (status is not None or isinstance(error, (EOFError, ConnectionError)))
            failure = remote.Unreachable if lost else ReconError
            raise failure('build_host: '+reason+': '+(detail or str(error))) from error
        finally:
            timer.cancel()
            timer.join()


def _shutdown(channels, *, check=True, timeout=25):
    # Start teardown on every host helper before waiting on any one of them.
    # Never let a subprocess exception print the host, SSH argv or helper code.
    deadline = time.monotonic()+timeout
    interrupted = reason = None
    for channel in channels:
        try:
            channel.process.stdin.close()
        except OSError:
            reason = 'SSH input stream closed unexpectedly'
        except BaseException as error:
            interrupted = error
    for channel in channels:
        process = channel.process
        try:
            status = process.wait(timeout=max(0, deadline-time.monotonic()))
            if status:
                reason = 'SSH helper exited with status '+str(status)
        except subprocess.TimeoutExpired:
            reason = 'SSH helper shutdown timed out'
        except OSError:
            reason = 'SSH helper shutdown failed'
        except BaseException as error:
            interrupted = error
        try:
            if process.poll() is None:
                process.kill()
                process.wait(timeout=5)
        except (OSError, subprocess.TimeoutExpired):
            reason = 'SSH helper could not be reaped'
        except BaseException as error:
            interrupted = error
        finally:
            process.stdout.close()
            channel.errors.close()
    if interrupted is not None:
        raise interrupted
    if check and reason:
        raise ReconError('build_host: '+reason)


class _Pool:
    def __init__(self, hosts, size, health=None):
        # size channels for each host. health: the state of several hosts (remote_hosts.Hosts), None for one.
        self.hosts, self.size, self.health = hosts, size, health
        self.ready = threading.Condition()
        self.owners = self.busy = 0
        self.loads = [0]*len(hosts)
        self.idle = []
        self.closed = False
        self.stats = dict(requests=0, ssh_starts=0, files_sent=0, files_reused=0, bytes_sent=0,
                          container_starts=0, warm_commands=0, identity_checks=0, identity_reuses=0)
        # Completed requests, transport failures, and requests taken after a transport failure of another host.
        self.host_stats = [dict(requests=0, failures=0, resends=0) for _ in hosts]

    def _take(self, tried, failure, timeout):
        """A free channel of the host with the fewest busy channels among the untried hosts which are up."""
        deadline = time.monotonic()+timeout
        with self.ready:
            while True:
                if self.closed:
                    raise ReconError('build_host: SSH pool is closed')
                now = time.monotonic()
                up = [n for n in range(len(self.hosts))
                      if n not in tried and (self.health is None or self.health.usable(n, now))]
                forced = not up
                if forced:
                    if failure is not None:
                        raise failure
                    # No host is up: the request goes to the host which returns first, as with one host.
                    up = [self.health.earliest(tried)]
                free = sorted((n for n in up if self.loads[n] < self.size), key=lambda n: (self.loads[n], n))
                if free:
                    # None: another request took the one request of a returning host meanwhile.
                    trial = False if self.health is None or forced else self.health.begin(free[0])
                    if trial is not None:
                        number = free[0]
                        break
                    continue
                if now >= deadline:
                    if failure is not None:
                        raise failure
                    raise ReconError('build_host: no SSH worker available before timeout')
                wake = deadline if self.health is None else min(deadline, self.health.returns(tried, now))
                self.ready.wait(wake-now)
            channel = next((c for c in reversed(self.idle) if c.number == number), None)
            if channel is not None:
                self.idle.remove(channel)
            self.busy += 1
            self.loads[number] += 1
            if failure is not None:
                self.host_stats[number]['resends'] += 1
        return number, trial, channel

    def exchange(self, request, files, work, timeout):
        tried, failure = set(), None
        while True:
            number, trial, channel = self._take(tried, failure, timeout)
            tried.add(number)
            clean = False

            def call(message, inputs, output, bound=timeout):
                nonlocal channel
                if channel is None:
                    channel = _Channel(self.hosts[number], number)
                    with self.ready:
                        self.stats['ssh_starts'] += 1
                result, stats = channel.exchange(message, inputs, output, bound)
                with self.ready:
                    for key, value in stats.items():
                        self.stats[key] += value
                    self.host_stats[number]['requests'] += 1
                return result

            def probe(message):
                # A fresh channel in place of the one which timed out.
                nonlocal channel
                from recon import remote_hosts
                ended, channel = channel, None
                if ended is not None:
                    _shutdown([ended], check=False, timeout=5)
                return call(message, {}, None, min(timeout, remote_hosts.PROBE_SECONDS))

            try:
                if self.health is None:
                    result, error = call(request, files, work), None
                else:
                    result, error = self.health.attempt(number, trial, call, request, files, work, probe)
                clean = error is None
                if clean:
                    return result
            except remote.Unreachable:
                with self.ready:
                    self.host_stats[number]['failures'] += 1
                raise
            finally:
                try:
                    if channel is not None and not clean:
                        _shutdown([channel], check=False, timeout=25 if self.health is None else 5)
                finally:
                    with self.ready:
                        if clean:
                            self.idle.append(channel)
                        self.busy -= 1
                        self.loads[number] -= 1
                        self.ready.notify_all()
            # The other channels of a host without a reply are likely broken as well.
            with self.ready:
                self.host_stats[number]['failures'] += 1
                stale = [c for c in self.idle if c.number == number]
                self.idle = [c for c in self.idle if c.number != number]
            _shutdown(stale, check=False, timeout=5)
            failure = failure or error

    def release(self):
        with self.ready:
            idle, self.idle = self.idle, []
        _shutdown(idle, check=False)

    def close(self):
        with self.ready:
            self.closed = True
            self.ready.notify_all()
            self.ready.wait_for(lambda: not self.busy)
        _shutdown(self.idle)


def _restore(base, previous, files, manifest):
    """Construct an exact new tree. An omitted name means deletion, never implicit reuse."""
    if (not isinstance(manifest, dict) or len(manifest) > 50000
            or any(name.startswith('sources/') and name not in manifest for name in files)):
        raise ReconError('build_host: invalid source snapshot')
    for name in manifest:
        if not remote.safe_name(name) or not name.startswith('sources/'):
            raise ReconError('build_host: invalid source snapshot name')
        if name not in files:
            old = previous/name
            if old.resolve() != old or not old.is_file():
                raise ReconError('build_host: missing cached source')
            remote.regular(old)
            new = base/name
            new.parent.mkdir(parents=True, exist_ok=True)
            old.replace(new)
            files[name] = new
    measured = {name: [size, checksum] for name, size, checksum in remote.inventory(files, inputs=True)
                if name.startswith('sources/')}
    if measured != manifest:
        raise ReconError('build_host: changed source snapshot')


def _installation(config, kit):
    """Detect replaced or edited installation inputs without rehashing all kit binaries."""
    cache = config.root/'cache/toolchains'/kit
    root = cache/'rootfs'
    stamp = hashlib.sha256((cache/'built.json').read_bytes())
    paths = [root, *root.rglob('*')]
    paths.extend(config.root/'cache/downloads'/(entry.sha256+'.deb')
                 for entry in remote.toolchains.read_lock(config.root/'toolchains'/kit/'lock'))
    for path in sorted(paths):
        info = path.lstat()
        stamp.update(repr((str(path), info.st_dev, info.st_ino, info.st_mode, info.st_size,
                           info.st_mtime_ns, info.st_ctime_ns)).encode())
    return stamp.digest()


def _identity(config, cache, kit, actual, *, inspect):
    stamp = _installation(config, kit)
    if kit not in cache:
        identity = remote.host_identity(config, kit)
        if _installation(config, kit) != stamp:
            raise ReconError('build_host: kit changed during validation')
        cache[kit] = actual, stamp, identity
    else:
        recorded, old, identity = cache[kit]
        if recorded != actual or old != stamp:
            raise ReconError('build_host: kit changed during session')
        if inspect:
            tag = remote.toolchains.image_tag(config, kit)
            result = remote.toolchains.engine(config, ['image', 'inspect', '--format', '{{.Id}}', tag],
                                               capture_output=True, text=True)
            if result.returncode or result.stdout.strip() != identity['image']:
                raise ReconError('build_host: image changed during session')
    return identity


def serve(stream, output):
    from recon.remote_runner import Runner, supported
    config = remote.Config('.')
    if remote.enabled(config):
        raise ReconError('build_host: nested remote execution is disabled')
    parent = config.root/'cache/work'
    parent.mkdir(parents=True, exist_ok=True)
    identities = {}
    with tempfile.TemporaryDirectory(dir=parent, prefix='remote-pool-') as temp, Runner(config) as runner:
        previous = Path(temp)/'previous'
        previous.mkdir()
        retained = {}
        serial = 0
        while True:
            with tempfile.TemporaryDirectory(dir=temp) as folder, tempfile.TemporaryFile() as frame:
                if not _receive(stream, frame, _MAX_REQUEST):
                    return
                base = Path(folder)
                request, files = remote.unpack(frame, base)
                serial += 1
                if request['serial'] != serial:
                    raise ReconError('build_host: request sequence mismatch')
                kit = request['kit']
                actual = remote.pins(config, kit)
                if request['pins'] != actual:
                    raise ReconError('build_host: differing kit lock or expectations')
                manifest = _expand(retained if request.get('sources') else {}, request['manifest'])
                _restore(base, previous, files, manifest)
                identity = None
                cached = kit in identities
                if 'original' not in files:
                    warm = request.get('sources') and supported(kit, request['command'])
                    identity = _identity(config, identities, kit, actual, inspect=not warm)
                before = runner.stats.copy()
                reply, results = remote.execute(config, request, files, base, runner=runner, identity=identity)
                if request.get('sources'):
                    shutil.rmtree(previous/'sources', ignore_errors=True)
                    (base/'sources').replace(previous/'sources')
                    retained = manifest
                stats = dict(container_starts=runner.stats['starts']-before['starts'],
                             warm_commands=runner.stats['commands']-before['commands'],
                             identity_checks=int(identity is not None and not cached),
                             identity_reuses=int(identity is not None and cached))
                _send(output, dict(reply, serial=serial, stats=stats), results, _MAX_REPLY)


def main():
    try:
        with command_signals():
            serve(sys.stdin.buffer, sys.stdout.buffer)
    except CommandInterrupted:
        sys.exit(130)
    except (OSError, ReconError, RuntimeError, KeyError, ValueError, EOFError) as error:
        sys.exit(str(error))
