"""Bounded direct text requests. Credentials stay in memory, outside request records."""
import ipaddress
import json
import math
import os
import random
import re
import socket
import ssl
import sys
import time
import tomllib
import uuid
from datetime import timezone
from email.utils import parsedate_to_datetime
from http.client import HTTPException, HTTPSConnection
from urllib import error, parse, request

from .config import ReconError
from .lifetime import CommandInterrupted

# Wire spelling and service-specific rules live here, separate from the worker loop.
# tier names the field of request and reply which selects a service tier. tiers maps each tier an entry may
# ask to the error code of a limit response which refuses it for capacity. Only tiers which cost at most the
# normal prices are listed, so that the normal prices bound every charge. batches says how a batch of the protocol
# takes its requests: in the call which creates it, or as an uploaded file of lines for one model.
PROTOCOLS = {
    'chat-completions': dict(path='/v1/chat/completions', auth='Authorization', prefix='Bearer ',
                             bound='max_completion_tokens', reasoning='reasoning_effort',
                             answer='choices', message='message', text='content', stop='finish_reason',
                             truncated='length', input='prompt_tokens', output='completion_tokens',
                             details='prompt_tokens_details', cached='cached_tokens', limits=(429,),
                             tier='service_tier', tiers=dict(flex='flex_unavailable'), batches='file'),
    'messages': dict(path='/v1/messages', auth='x-api-key', prefix='', version='anthropic-version',
                     bound='max_tokens', reasoning='output_config', effort='effort', answer='content',
                     text='text', stop='stop_reason', truncated='max_tokens', input='input_tokens',
                     output='output_tokens', cached='cache_read_input_tokens', write='cache_creation_input_tokens',
                     limits=(429, 529), batches='requests'),
}
WIRE = dict(model='model', messages='messages', role='role', content='content', system='system',
            user='user', usage='usage', temperature='temperature', type='type', text='text',
            cache='cache_control', ephemeral='ephemeral', error='error', message='message', code='code')
HTTP_KEYS = {'protocol', 'endpoint', 'key', 'key_env', 'max_output_tokens', 'temperature',
             'headers', 'cache', 'price_input', 'price_output', 'price_cached', 'interface',
             'batch', 'batch_price', 'service_tier', 'service_tier_price'}
MAX_RESPONSE_OVERHEAD = 1024 * 1024
MAX_ERROR_BYTES = 8192
MAX_SENDS = 3
# Sends of one request which the service may refuse because its tier lacks capacity. They cost nothing.
MAX_TIER_SENDS = 5
# Seconds before the second send to such a tier, if the refusal names no delay. Each refusal doubles it.
TIER_BACKOFF = 1
# The share of an entry's time limit which must remain after such a delay for a further send.
TIER_TIME_SHARE = .5
# Seconds between two looks at the hold of the stage which sends, while a request waits for its next send to a tier.
HOLD_SECONDS = 1
KEEPALIVE_SECONDS = 15
CONNECT_SECONDS = 8
SLOW_CONNECT_SECONDS = 2
CONNECT_WAIT_SECONDS = 5
MAX_CONNECTS = 6


def endpoint(settings):
    try:
        url = parse.urlsplit(settings['endpoint'])
        loopback = url.hostname == 'localhost'
        if url.hostname and not loopback:
            try:
                loopback = ipaddress.ip_address(url.hostname).is_loopback
            except ValueError:
                pass
        if (url.scheme != 'https' and not (url.scheme == 'http' and loopback) or
                not url.hostname or url.username is not None or url.password is not None or
                url.query or url.fragment or url.port == 0):
            raise ValueError()
        path = PROTOCOLS[settings['protocol']]['path']
        if url.path not in ('', '/', path):
            raise ValueError()
        return parse.urlunsplit((url.scheme, url.netloc, path, '', ''))
    except (KeyError, ValueError):
        raise ReconError('http endpoint: expected HTTPS service URL (HTTP loopback allowed for tests)') from None


def validate(settings, local, label):
    if settings.get('protocol') not in PROTOCOLS:
        raise ReconError(label+'.protocol: unsupported request format')
    endpoint(settings)
    for field in ('key_env', 'effort'):
        if field in settings and (not isinstance(settings[field], str) or not settings[field].strip()):
            raise ReconError(label+'.'+field+': expected nonempty string')
    if 'max_output_tokens' in settings and (type(settings['max_output_tokens']) is not int or
                                           not 1 <= settings['max_output_tokens'] <= 10**7):
        raise ReconError(label+'.max_output_tokens: expected integer in 1..10000000')
    if settings['protocol'] == 'messages' and 'max_output_tokens' not in settings:
        raise ReconError(label+'.max_output_tokens: required for this protocol')
    if 'temperature' in settings and (type(settings['temperature']) not in (int, float) or
                                       not math.isfinite(settings['temperature']) or not 0 <= settings['temperature'] <= 2):
        raise ReconError(label+'.temperature: expected finite number in 0..2')
    if 'cache' in settings and (type(settings['cache']) is not bool or settings['protocol'] != 'messages'):
        raise ReconError(label+'.cache: expected boolean for messages protocol')
    if 'interface' in settings and (not isinstance(settings['interface'], str) or
                                    not re.fullmatch('[A-Za-z0-9_.-]{1,15}', settings['interface']) or
                                    local.get('interface') != settings['interface']):
        raise ReconError(label+'.interface: expected local network interface name')
    headers = settings.get('headers', {})
    if not isinstance(headers, dict) or any(not isinstance(k, str) or not k or
            any(c not in "!#$%&'*+-.^_`|~0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ" for c in k) or
            not isinstance(v, str) or any(ord(c) < 32 or ord(c) > 126 for c in v)
            for k, v in headers.items()):
        raise ReconError(label+'.headers: expected fixed HTTP header strings')
    if {k.lower() for k in headers} & {'authorization', 'x-api-key', 'host', 'content-length',
                                      'content-type', 'transfer-encoding', 'connection'}:
        raise ReconError(label+'.headers: reserved header')
    version = PROTOCOLS[settings['protocol']].get('version')
    if version and not any(k.lower() == version and v.strip() for k, v in headers.items()):
        raise ReconError(label+'.headers: protocol version header required')
    for field in ('price_input', 'price_output', 'price_cached'):
        value = settings.get(field)
        if (type(value) not in (int, float) or not math.isfinite(value) or value < 0 or
                local.get(field) != value):
            raise ReconError(label+'.'+field+': expected nonnegative finite local price per million tokens')
    if 'batch' in settings and (type(settings['batch']) is not bool or
                                'batches' not in PROTOCOLS[settings['protocol']] or
                                local.get('batch') is not settings['batch']):
        raise ReconError(label+'.batch: expected local boolean for a protocol with batches')
    if settings.get('batch') and 'max_output_tokens' not in settings:
        raise ReconError(label+'.max_output_tokens: required for batches')
    if 'batch_price' in settings or settings.get('batch'):
        value = settings.get('batch_price')
        if (type(value) not in (int, float) or not math.isfinite(value) or not 0 < value <= 1 or
                local.get('batch_price') != value):
            raise ReconError(label+'.batch_price: expected local fraction of the normal prices, above 0 and at most 1')
    if 'service_tier' in settings:
        tiers = PROTOCOLS[settings['protocol']].get('tiers', {})
        if 'batch' in settings:
            raise ReconError(label+'.service_tier: not together with batch')
        if (not isinstance(settings['service_tier'], str) or settings['service_tier'] not in tiers or
                local.get('service_tier') != settings['service_tier']):
            raise ReconError(label+'.service_tier: expected local reduced-price tier of the protocol: '
                             + (', '.join(sorted(tiers)) or 'none'))
    if 'service_tier_price' in settings or 'service_tier' in settings:
        value = settings.get('service_tier_price')
        if (type(value) not in (int, float) or not math.isfinite(value) or not 0 < value <= 1 or
                local.get('service_tier_price') != value):
            raise ReconError(label+'.service_tier_price: expected local fraction of the normal prices, '
                             'above 0 and at most 1')


def credentials(config, settings):
    """Do not retain parser diagnostics: a malformed line can contain a credential."""
    if (settings.get('model', '').startswith('replace-with-') or
            settings.get('endpoint', '').startswith('https://replace-with-')):
        raise ReconError('http: replace the local model and service endpoint placeholders')
    path = config.root/'keys.local.toml'
    keys = {}
    try:
        if path.exists():
            with path.open('rb') as stream:
                data = tomllib.load(stream)
            keys = data.get('keys', {})
            if set(data) != {'keys'} or not isinstance(keys, dict) or any(
                    not isinstance(v, str) or not v for v in keys.values()):
                raise ValueError()
    except (OSError, ValueError):
        raise ReconError('keys.local.toml: cannot read key table') from None
    secrets = list(keys.values())
    for entry in config.data.get('models', {}).values():
        value = os.environ.get(entry.get('key_env', ''), '')
        if value:
            secrets.append(value)
    value = keys.get(settings['key'])
    if value is None:
        value = os.environ.get(settings.get('key_env', ''), '')
    if not value:
        raise ReconError('missing key '+settings['key']+' in keys.local.toml or configured environment')
    if any(ord(c) < 33 or ord(c) > 126 for c in value):
        raise ReconError('keys.local.toml: key must be printable header text')
    return value, secrets


def redact(value, secrets):
    if isinstance(value, str):
        for secret in sorted(set(secrets), key=len, reverse=True):
            if secret:
                value = value.replace(secret, '[REDACTED]')
        return value
    if isinstance(value, dict):
        return {redact(k, secrets): redact(v, secrets) for k, v in value.items()}
    if isinstance(value, list):
        return [redact(v, secrets) for v in value]
    return value


def payload(settings, fixed, text):
    spec = PROTOCOLS[settings['protocol']]
    body = {WIRE['model']: settings['model']}
    user = {WIRE['role']: WIRE['user'], WIRE['content']: text}
    if settings['protocol'] == 'chat-completions':
        body[WIRE['messages']] = [{WIRE['role']: WIRE['system'], WIRE['content']: fixed}, user]
    else:
        system = fixed
        if settings.get('cache', False):
            system = [{WIRE['type']: WIRE['text'], WIRE['text']: fixed,
                       WIRE['cache']: {WIRE['type']: WIRE['ephemeral']}}]
        body.update({WIRE['system']: system, WIRE['messages']: [user]})
    if 'max_output_tokens' in settings:
        body[spec['bound']] = settings['max_output_tokens']
    if 'temperature' in settings:
        body[WIRE['temperature']] = settings['temperature']
    if 'effort' in settings:
        body[spec['reasoning']] = (settings['effort'] if settings['protocol'] == 'chat-completions'
                                    else {spec['effort']: settings['effort']})
    if 'service_tier' in settings and 'tier' in spec:
        body[spec['tier']] = settings['service_tier']
    return body


def decode(settings, data):
    spec = PROTOCOLS[settings['protocol']]
    counts = data.get(WIRE['usage'], {})
    def count(key, source=counts):
        value = source.get(key)
        if value is not None and (type(value) is not int or not 0 <= value < 10**12):
            raise ValueError('invalid token count')
        return value
    inp, out = count(spec['input']), count(spec['output'])
    cached = count(spec['cached'], counts.get(spec['details'], {}) if 'details' in spec else counts)
    written = count(spec['write']) if 'write' in spec else None
    if settings['protocol'] == 'chat-completions':
        choice = data[spec['answer']][0]
        stop = choice.get(spec['stop'])
        answer = '' if stop == spec['truncated'] else choice[spec['message']][spec['text']]
        if inp is not None and (cached or 0) > inp:
            raise ValueError('invalid cached count')
    else:
        stop = data.get(spec['stop'])
        answer = '' if stop == spec['truncated'] else ''.join(
            b[spec['text']] for b in data[spec['answer']] if b.get(WIRE['type']) == WIRE['text'])
        if inp is not None:
            inp += (cached or 0)+(written or 0)
    if not isinstance(answer, str):
        raise ValueError('invalid answer text')
    if stop is not None and (not isinstance(stop, str) or len(stop) > 128):
        raise ValueError('invalid stop reason')
    served = None
    if 'service_tier' in settings:
        # The reply names the tier which served the request. Any other value, or none, costs the normal prices.
        served = data.get(spec['tier']) if 'tier' in spec else None
        if not isinstance(served, str) or not re.fullmatch('[A-Za-z0-9_.-]{1,64}', served):
            served = None
    cost = None
    if inp is not None and out is not None:
        cost = ((inp-(cached or 0))*settings['price_input'] +
                (cached or 0)*settings['price_cached'] + out*settings['price_output'])/1_000_000
        if served is not None and served == settings['service_tier']:
            cost *= settings['service_tier_price']
    result = dict(answer=answer, status='truncated' if stop == spec['truncated'] else 'completed',
                  stop_reason=stop, input_tokens=inp, output_tokens=out, cached_tokens=cached,
                  cache_write_tokens=written, tokens=inp+out if inp is not None and out is not None else None, cost=cost)
    if 'service_tier' in settings:
        result.update(service_tier=settings['service_tier'], service_tier_served=served)
    return result


class NoRedirect(request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


class NotSent(OSError):
    """The connection failed before any byte of the request left."""


def _through(interface):
    """A replacement for socket.create_connection that ignores the default route."""
    def create(address, timeout, source_address=None):
        failure = OSError('no address')
        for family, kind, protocol, _, target in socket.getaddrinfo(*address, type=socket.SOCK_STREAM):
            sock = socket.socket(family, kind, protocol)
            try:
                sock.settimeout(timeout)
                if hasattr(socket, 'SO_BINDTODEVICE') and sys.platform != 'darwin':
                    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BINDTODEVICE, interface.encode())
                else:
                    # IPV6_BOUND_IF and IP_BOUND_IF of <netinet6/in6.h> and <netinet/in.h>.
                    level, option = ((socket.IPPROTO_IPV6, 125) if family == socket.AF_INET6
                                     else (socket.IPPROTO_IP, 25))
                    sock.setsockopt(level, option, socket.if_nametoindex(interface))
                sock.connect(target)
                return sock
            except OSError as exc:
                sock.close()
                failure = exc
        raise failure
    return create


class _Connection(HTTPSConnection):
    def __init__(self, *args, interface=None, **options):
        super().__init__(*args, **options)
        if interface:
            self._create_connection = _through(interface)

    def connect(self):
        # Nothing has been sent yet, so a stalled or refused setup is simply repeated.
        # A slow setup shows a congested line, on which a request can get stuck half sent.
        started, allowed = time.monotonic(), self.timeout
        for attempt in range(1, MAX_CONNECTS+1):
            left = allowed-(time.monotonic()-started) if isinstance(allowed, (int, float)) else CONNECT_SECONDS
            self.timeout = max(.01, min(CONNECT_SECONDS, left))
            begun = time.monotonic()
            try:
                super().connect()
                if time.monotonic()-begun > SLOW_CONNECT_SECONDS:
                    raise TimeoutError()
                break
            except OSError as exc:
                # Only the socket: close() would also drop the state of the request being sent.
                if self.sock:
                    self.sock.close()
                    self.sock = None
                if attempt == MAX_CONNECTS or left <= CONNECT_SECONDS and isinstance(allowed, (int, float)):
                    raise NotSent(type(exc).__name__) from exc
                time.sleep(CONNECT_WAIT_SECONDS)
        if isinstance(allowed, (int, float)):
            self.timeout = max(.01, allowed-(time.monotonic()-started))
            self.sock.settimeout(self.timeout)
        # An answer takes minutes without a byte. Some networks cut such a silent connection.
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_KEEPALIVE, 1)
        for name in ('TCP_KEEPIDLE', 'TCP_KEEPALIVE', 'TCP_KEEPINTVL'):
            if hasattr(socket, name):
                self.sock.setsockopt(socket.IPPROTO_TCP, getattr(socket, name), KEEPALIVE_SECONDS)


class _Secure(request.HTTPSHandler):
    def __init__(self, context, interface=None):
        super().__init__(context=context)
        self.options = dict(context=context, interface=interface)

    def https_open(self, req):
        return self.do_open(_Connection, req, **self.options)


def make_opener(interface=None):
    return request.build_opener(request.ProxyHandler({}), NoRedirect(),
                                _Secure(ssl.create_default_context(), interface))


def retry_after(value):
    try:
        seconds = float(value)
        if not math.isfinite(seconds):
            return None
    except (TypeError, ValueError):
        try:
            date = parsedate_to_datetime(value)
            if date.tzinfo is None:
                date = date.replace(tzinfo=timezone.utc)
            seconds = date.timestamp()-time.time()
        except (TypeError, ValueError, OverflowError):
            return None
    return min(86400, max(0, seconds))


def retry_after_ms(value):
    """The seconds of a delay given in milliseconds, or None unless it is a finite number of at least 0."""
    try:
        seconds = float(value)/1000
    except (TypeError, ValueError):
        return None
    if not math.isfinite(seconds) or seconds < 0:
        return None
    return min(86400, seconds)


# The share of a backoff delay which is added at random. Replaceable, like wait_before, in tests.
jitter = random.random


def held(config):
    """True if the stage which sends holds the requests of its entries with a reduced-price tier: its
    automatic_held, such as the pause marker of the bulk stage or a stopping coordinator. Another stage has none."""
    hold = getattr(config, 'automatic_held', None)
    return hold is not None and bool(hold())


def wait_before(config, seconds):
    """Wait before the next send to a tier which lacked capacity. Cancelled parallel work and a held stage end the
    wait."""
    cancelled = getattr(config, 'automatic_cancelled', None)
    wait = cancelled.wait if cancelled is not None else time.sleep
    if getattr(config, 'automatic_held', None) is None:
        wait(seconds)
        return
    end = time.monotonic()+seconds
    while (not (cancelled is not None and cancelled.is_set()) and not held(config)
           and (left := end-time.monotonic()) > 0):
        wait(min(left, HOLD_SECONDS))


def read_chunk(response, limit, deadline):
    remaining = deadline-time.monotonic()
    if remaining <= 0:
        raise TimeoutError()
    # A read deadline also covers a peer sending small chunks indefinitely.
    sock = getattr(getattr(getattr(response, 'fp', None), 'raw', None), '_sock', None)
    if sock is not None:
        sock.settimeout(remaining)
    return getattr(response, 'read1', response.read)(limit)


def read_response(response, bound, deadline, *, truncate=False):
    chunks, size = [], 0
    while size <= bound:
        chunk = read_chunk(response, min(65536, bound+1-size), deadline)
        if not chunk:
            return b''.join(chunks)
        size += len(chunk)
        chunks.append(chunk)
    if truncate:
        return b''.join(chunks)[:bound]
    raise ValueError('response byte limit exceeded')


def error_detail(response, secrets, deadline):
    """Bounded and redacted (message, error type) of a refused request. The type is None if not reported."""
    return refusal(response, secrets, deadline)[:2]


def refusal(response, secrets, deadline):
    """error_detail() and the code of the error member of a JSON body, or None. A code elsewhere is no code."""
    try:
        raw = read_response(response, MAX_ERROR_BYTES+max(map(len, secrets), default=0), deadline, truncate=True)
    except (OSError, error.URLError, HTTPException):
        raw = b'response body unavailable'
    message, kind, code = raw.decode('utf-8', errors='replace'), None, None
    try:
        parsed = json.loads(message)
        detail = parsed.get(WIRE['error'], parsed)
        message = detail.get(WIRE['message'], message) if isinstance(detail, dict) else str(detail)
        if isinstance(detail, dict) and isinstance(detail.get(WIRE['type']), str):
            kind = redact(detail[WIRE['type']], secrets)[:128]
        if isinstance(parsed.get(WIRE['error']), dict) and isinstance(parsed[WIRE['error']].get(WIRE['code']), str):
            code = parsed[WIRE['error']][WIRE['code']]
    except (ValueError, AttributeError):
        pass
    return redact(str(message), secrets).encode()[:MAX_ERROR_BYTES].decode('utf-8', errors='ignore'), kind, code


def send(config, name, fixed, text, *, opener=None, trial=False, receive=None, slot=None, output_limit=None):
    """Return the command adapter's result shape; the opener is injectable offline."""
    from contextlib import nullcontext
    # Advisory class jobs share the same network ceiling as body workers.
    # Recheck the reservation and cutoff after waiting for a free slot.
    with getattr(config, 'automatic_http_slots', nullcontext()):
        return _send(config, name, fixed, text, opener=opener, trial=trial, receive=receive,
                     slot=slot, output_limit=output_limit)


def _send(config, name, fixed, text, *, opener, trial, receive, slot, output_limit):
    from . import workers as w
    from .usage import guarded, budget_reason, cutoff_reason, at_maximum
    settings = config.data['models'][name]
    if output_limit is not None:
        settings = dict(settings, max_output_tokens=min(output_limit, settings['max_output_tokens']))
    w.resolved(config, name, config.root, trial=trial)
    parallel = slot is not None and hasattr(config, 'automatic_cancelled')
    capped = slot is not None and slot.reserved_cost is not None
    if not parallel and w.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
        raise ReconError('models.'+name+': paused')
    secret, secrets = credentials(config, settings)
    spec = PROTOCOLS[settings['protocol']]
    started = time.monotonic()
    deadline = started+settings['time_limit']
    result = dict(status='failed', tokens=None, cost=None, seconds=0, key_name=settings['key'], reached=False)
    interrupted = None
    headers = dict(settings.get('headers', {}))
    headers.update({'Content-Type': 'application/json', spec['auth']: spec['prefix']+secret})
    wire = payload(settings, fixed, text)
    req = request.Request(endpoint(settings), data=json.dumps(wire).encode(), headers=headers, method='POST')
    # Record no request body: packets already belong to the job; credentials never do.
    result['request_headers'] = redact(headers, secrets)
    if 'service_tier' in settings:
        result.update(service_tier=settings['service_tier'], service_tier_served=None)
    tier = spec.get('tiers', {}).get(settings.get('service_tier'))
    # attempt counts the repetitions after server and network failures, refused the sends which the tier
    # refused for capacity and free the sends which cost nothing: those and the ones which never opened.
    attempt = refused = free = 0
    try:
        sender = opener if opener is not None else make_opener(*[settings[k] for k in ('interface',) if k in settings])
        while True:
            if parallel or capped:
                # A peer may have lost a response, reached a provider limit
                # or requested cancellation during preparation or backoff.
                reason = budget_reason(config, name, slot=slot)
                if not reason and w.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
                    reason = 'models.'+name+': paused'
                if parallel and config.automatic_cancelled.is_set():
                    reason = 'worker interrupted'
            else:
                reason = cutoff_reason(config, settings['key'])
            if not reason and tier is not None and held(config):
                # A held stage sends nothing more to a tier which answers when it has capacity.
                reason = 'worker interrupted'
            if reason:
                result.update(status='budget', sends=attempt+refused, reason=reason)
                if not attempt:
                    result.update(tokens=0, cost=0)
                break
            result['sends'] = attempt+refused+1
            transient = False
            later = None
            response = None
            try:
                remaining = deadline-time.monotonic()
                if remaining <= 0:
                    raise TimeoutError()
                try:
                    open_request = sender.open if hasattr(sender, 'open') else sender
                    opened = time.time()
                    response = open_request(req, timeout=remaining)
                except error.HTTPError as exc:
                    response = exc
                status = response.code
                result.update(reached=True, http_status=status)
                if status != 200:
                    limited = status in spec['limits']
                    message, kind, code = refusal(response, secrets, deadline)
                    unavailable = limited and tier is not None and code == tier
                    if limited and not unavailable:
                        result['status'] = 'limited'
                        w.pause(config, name, retry_after(response.headers.get('Retry-After')))
                    if kind is not None:
                        result['service_error'] = kind
                    result.update(error_class='http', reason=f'HTTP {status}: '+message)
                    if unavailable:
                        # The tier lacks capacity. Such a send costs nothing, so the request waits and repeats
                        # within its time limit: as long as the service says, else growing with jitter.
                        refused += 1
                        free += 1
                        named = retry_after_ms(response.headers.get('retry-after-ms'))
                        if named is None:
                            named = retry_after(response.headers.get('Retry-After'))
                        later = TIER_BACKOFF*2**(refused-1)*(1+jitter()) if named is None else named
                        again = (refused < MAX_TIER_SENDS and
                                 str(response.headers.get('x-should-retry', '')).strip().lower() != 'false')
                    elif limited:
                        break
                    else:
                        # A local cost hold admits one send. Never reuse it for
                        # another charge after a server error of unknown cost.
                        transient = not capped and 500 <= status <= 599
                        if not transient:
                            break
                else:
                    raw = read_response(response, config.data['chat']['answer_bytes']*6+MAX_RESPONSE_OVERHEAD, deadline)
                    result.update(decode(settings, json.loads(raw)))
                    for field in ('error_class', 'reason', 'service_error'):
                        result.pop(field, None)
                    if len(result['answer'].encode()) > config.data['chat']['answer_bytes']:
                        raise ValueError('answer byte limit exceeded')
                    break
            except (error.URLError, OSError, HTTPException) as exc:
                unsent = isinstance(getattr(exc, 'reason', None), NotSent)
                result.update(error_class='network', reason='network request failed: '
                              + (str(exc.reason) if unsent else type(exc).__name__))
                if not unsent:
                    result['delivery_uncertain'] = True
                else:
                    free += 1
                    if free == result['sends']:
                        # No send of the request can have been charged.
                        result.update(tokens=0, cost=0)
                # A lost response might already have incurred a charge.
                transient = unsent or not guarded(config, settings['key'])
            except (ValueError, KeyError, IndexError, TypeError, AttributeError):
                result.update(status='failed', error_class='response', reason='invalid or oversized HTTP response')
                break
            finally:
                if response is not None:
                    response.close()
            if later is not None:
                # A further send needs a share of the time limit after its delay, so that it can be answered.
                least = settings['time_limit']*TIER_TIME_SHARE
                if again and deadline-time.monotonic()-later >= least:
                    wait_before(config, later)
                    if deadline-time.monotonic() >= least:
                        continue
                # It ends as a limit: the entry pauses and the other entries of its tier go on. Requests which
                # opened before the pause was set met the same refusal and do not lengthen it.
                result['status'] = 'limited'
                w.pause(config, name, named, started=opened)
                break
            wait = 2**attempt
            if not transient or attempt+1 == MAX_SENDS or deadline-time.monotonic() <= wait:
                break
            time.sleep(wait)
            attempt += 1
        if refused and free == result['sends'] and result['status'] in ('limited', 'budget'):
            # The tier refused the request for its capacity, and none of its sends was charged.
            result.update(tokens=0, cost=0, tier_unavailable=True)
    except (KeyboardInterrupt, CommandInterrupted) as exc:
        if refused and free == result.get('sends'):
            # Between sends to a tier which lacked capacity no request is open and none was charged.
            result.update(status='interrupted', tokens=0, cost=0, tier_unavailable=True)
        elif result['status'] != 'completed':
            result.update(status='interrupted', delivery_uncertain=True)
        interrupted = exc
    except Exception as exc:
        result.update(status='failed', error_class='transport', reason='HTTP transport failed: '+type(exc).__name__)
    finally:
        result['seconds'] = round(time.monotonic()-started, 6)
        if result['status'] != 'completed':
            result.pop('answer', None)
        result = redact(result, secrets)
        if slot is not None:
            if result.get('sends') and result['cost'] is None:
                result = at_maximum(config, result, settings['key'], slot.reserved_cost)
            slot.settled(result)
        if receive is not None and result['status'] == 'completed':
            # Persist this answer before even the local scheduler is advanced.
            receive(result)
        if result['status'] not in ('limited', 'budget'):
            w.clear_pause(config, name)
    return result, interrupted


def check(config, name, *, opener=None):
    """A paid probe uses the same accounting and daily guard as a worker request."""
    from . import workers as w
    from .usage import budget_reason, check_capacity, record_usage
    w.resolved(config, name, config.root, trial=True)
    settings = config.data['models'][name]
    if settings['kind'] != 'chat':
        raise ReconError('model check: requires a chat entry')
    reason = budget_reason(config, name)
    if reason:
        return dict(status='budget', reason=reason, reached=False, seconds=0, tokens=None, cost=None)
    if w.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
        raise ReconError('models.'+name+': paused')
    folder = config.root/'state/model-checks'/('check-'+uuid.uuid4().hex)
    metadata = dict(tier='check', trial=True, runs=[])
    check_capacity(config, folder, metadata, name, [])
    record = dict(model=name, model_value=settings['model'], kind='chat', functions=[],
                  exact_functions=0, started=time.time(), status='running')
    if settings.get('transport', 'http') == 'http':
        record['key_name'] = settings['key']
    metadata['runs'].append(record)
    folder.mkdir(parents=True)
    w.atomic_json(folder/'check.json', metadata)
    if settings.get('transport', 'http') == 'http':
        result, interrupted = send(config, name, 'Answer with the word ready.',
                                   'answer with the word ready', opener=opener, trial=True)
    else:
        from .chat import command
        result, interrupted = command(config, name, 'answer with the word ready', trial=True)
        result['reached'] = result['status'] == 'completed'
    if 'answer' in result:
        result['answer'] = result['answer'].encode()[:512].decode('utf-8', errors='ignore')
    record.update(result)
    w.atomic_json(folder/'check.json', metadata)
    record_usage(config, folder, metadata)
    if interrupted:
        raise interrupted
    return result
