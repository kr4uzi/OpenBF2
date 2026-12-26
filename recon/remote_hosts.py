"""Several build hosts: which host takes a request, the waiting time of a host without a reply, the resending
of a request and the one kit identity of the hosts.

Only the coordinator uses this module. With one configured host nothing here runs: the transport sends each
request to that host and never again. With several, a transport failure (remote.Unreachable) marks the host as
down for a waiting time and the same request goes once to each other host which is up, because a compile builds
in a fresh folder of the host and changes nothing else. A reply of a host, a refusal included, is never sent
again. After a time-out the host shows its identity on a fresh connection: if it does, the time-out was the
request's own. A host which is down takes one request after its waiting time; it shows its kit identity again
first. With no host up, a request goes to the host whose waiting time ends first, as with one host.
"""
from hashlib import sha256
import json
import os
import sys
import tempfile
import threading
import time

from . import lifetime, remote
from .config import ReconError
from .output import status as log

# A host without a reply waits this long before it takes a request again, twice as long after each further
# failure in a row, at most BOUND_SECONDS.
WAIT_SECONDS = 10
BOUND_SECONDS = 300
# After a time-out, the bound of the identity request on a fresh connection which tells a slow request from a
# host without a reply.
PROBE_SECONDS = 60
# The reference identity of each kit and pins, kept for later processes below the coordinator's root.
STORE = 'cache/build-hosts'

_lock = threading.Lock()
_states = {}


def state(config):
    """The state of the configured hosts in this process."""
    from . import remote_pool
    key = remote_pool._key(config)
    with _lock:
        if key not in _states:
            _states[key] = Hosts(remote.hosts(config), config.root/STORE)
        return _states[key]


class Hosts:
    def __init__(self, settings, store=None):
        self.settings = [dict(host) for host in settings]
        self.names = [f'build_host[{number}] {host["host"]}' for number, host in enumerate(settings)]
        self.store = store
        self.lock = threading.Lock()
        count = len(settings)
        # Transport failures in a row, the end of the waiting time, and whether a returning host has its one
        # request.
        self.failures, self.until, self.trial = [0]*count, [0.0]*count, [False]*count
        # The kits for which a host has shown the reference identity since its last transport failure.
        self.checked = [set() for _ in range(count)]
        # kit: (identity, the host which showed it first)
        self.references = {}

    def usable(self, number, now):
        """Up, or past its waiting time and without its one request."""
        with self.lock:
            return not self.failures[number] or now >= self.until[number] and not self.trial[number]

    def begin(self, number):
        """Whether the request is the one request of a returning host, or None if the host can no longer take it."""
        with self.lock:
            if not self.failures[number]:
                return False
            if time.monotonic() < self.until[number] or self.trial[number]:
                return None
            self.trial[number] = True
            return True

    def earliest(self, tried):
        """With no host up: the untried host whose waiting time ends first, ties in configured order."""
        with self.lock:
            return min((n for n in range(len(self.names)) if n not in tried), key=lambda n: (self.until[n], n))

    def returns(self, tried, now):
        """The earliest end of a waiting time among the other hosts, or infinity."""
        with self.lock:
            return min((self.until[n] for n in range(len(self.names))
                        if n not in tried and self.failures[n] and now < self.until[n]), default=float('inf'))

    def once(self, request, files, work, timeout):
        """Fresh connections: the first host in configured order which is up, then each other one which is up."""
        tried, failure = set(), None
        while True:
            now = time.monotonic()
            number = next((n for n in range(len(self.names)) if n not in tried and self.usable(n, now)), None)
            if number is None:
                if failure is not None:
                    raise failure
                number, trial = self.earliest(tried), False
            else:
                trial = self.begin(number)
                if trial is None:
                    continue
            tried.add(number)
            host = self.settings[number]
            reply, error = self.attempt(
                number, trial, lambda message, inputs, output: remote.once(host, message, inputs, output, timeout),
                request, files, work,
                lambda message: remote.once(host, message, {}, None, min(timeout, PROBE_SECONDS)))
            if error is None:
                return reply
            failure = failure or error

    def attempt(self, number, trial, call, request, files, work, probe):
        """The request on one host after its identity check for the kit: (reply, None), or (None, error) after a
        transport failure. call(message, files, work) sends one message to that host, probe(message) sends one
        over a fresh connection."""
        kit = request['kit']
        try:
            try:
                if request['action'] != 'identity' and kit not in self.checked[number]:
                    self.check(number, kit, request['pins'],
                               call(dict(action='identity', kit=kit, pins=request['pins']), {}, None))
                reply = call(request, files, work)
                if request['action'] == 'identity':
                    self.check(number, kit, request['pins'], reply)
            except remote.Unreachable as error:
                if lifetime.stopping.is_set():
                    raise
                if isinstance(error, remote.TimedOut) and self.answers(number, kit, request['pins'], probe):
                    # The host answers: the time-out is the request's own, as with one host.
                    self.answered(number, trial)
                    trial = False
                    raise
                self.lost(number, trial, error)
                return None, error
        except BaseException:
            self.end(number, trial)
            raise
        self.answered(number, trial)
        return reply, None

    def answers(self, number, kit, pins, probe):
        """Whether the host shows the reference identity on a fresh connection."""
        try:
            reply = probe(dict(action='identity', kit=kit, pins=pins))
        except remote.Unreachable:
            return False
        self.check(number, kit, pins, reply)
        return True

    def check(self, number, kit, pins, reply):
        """The first host which answers for a kit sets the reference identity. Another one stops."""
        value = remote.checked_identity(kit, reply.get('identity', {}))
        with self.lock:
            if kit not in self.references:
                self.references[kit] = self.stored(kit, pins, value, self.names[number])
            reference, first = self.references[kit]
            if value != reference:
                raise ReconError(f'build_host: {self.names[number]} reports another identity of {kit} than {first}')
            self.checked[number].add(kit)

    def stored(self, kit, pins, value, name):
        """The reference of an earlier process for the kit and its pins, or else this one, which is kept."""
        if self.store is None:
            return value, name
        key = sha256(json.dumps(pins, sort_keys=True).encode()).hexdigest()[:16]
        path = self.store/f'{kit}-{key}.json'
        written = False
        if not path.exists():
            path.parent.mkdir(parents=True, exist_ok=True)
            handle, temporary = tempfile.mkstemp(dir=path.parent, prefix='.'+path.name)
            try:
                with os.fdopen(handle, 'w') as stream:
                    json.dump(dict(kit=kit, pins=pins, identity=value, host=name), stream, sort_keys=True)
                # Only the first process creates the file.
                os.link(temporary, path)
                written = True
            except FileExistsError:
                pass
            finally:
                os.unlink(temporary)
        try:
            record = json.loads(path.read_text())
            if record['kit'] != kit or record['pins'] != pins:
                raise ValueError(kit)
            reference = remote.checked_identity(kit, record['identity'])
            first = str(record['host'])
        except (OSError, ValueError, KeyError, TypeError, ReconError):
            raise ReconError(f'build_host: invalid stored identity of {kit} in {STORE}/{path.name}') from None
        return reference, first if written else f'{first} in {STORE}/{path.name}'

    def lost(self, number, trial, error):
        with self.lock:
            counted = trial or not self.failures[number]
            if counted:
                self.failures[number] += 1
                wait = min(BOUND_SECONDS, WAIT_SECONDS*2**(self.failures[number]-1))
                self.until[number] = time.monotonic()+wait
            if trial:
                self.trial[number] = False
            self.checked[number].clear()
        if counted:
            log(f'Build host {self.names[number]} gave no reply, waits {wait} s:', error, file=sys.stderr, flush=True)

    def answered(self, number, trial):
        with self.lock:
            back = self.failures[number] > 0
            self.failures[number] = 0
            if trial:
                self.trial[number] = False
        if back:
            log(f'Build host {self.names[number]} answers again', file=sys.stderr, flush=True)

    def end(self, number, trial):
        if trial:
            with self.lock:
                self.trial[number] = False
