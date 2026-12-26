"""The batch endpoints of the chat protocols: many requests in one short call, polled and downloaded later.

A protocol takes the requests of a batch in the call which creates it, or as an uploaded file of lines for one
model. This module only talks to the service. Reservations, records and receipts live in bulk_batch.
"""
from contextlib import contextmanager
from datetime import datetime
from http.client import HTTPException
import json
import math
import re
import time
from urllib import error, parse, request
import uuid

from . import http_chat
from .config import ReconError


# One call transfers at most a few dozen packets or a short description.
CALL_SECONDS = 120
DOWNLOAD_SECONDS = 900
PAGE = 100
PAGES = 50
PRICES = ('price_input', 'price_output', 'price_cached')
# Uploaded files: the paths beside the path of the requests, the time within which the service ends a batch
# and the most lines of one file.
FILES, BATCHES, WINDOW, LINES = '/v1/files', '/v1/batches', '24h', 50000
# How a batch of an uploaded file ends, and the uncharged result of every request which a batch that ended
# early did not run.
ENDED = ('completed', 'failed', 'expired', 'cancelled')
REST = dict(
    expired=dict(type='expired', error=dict(type='batch_expired', message='the batch expired before the request ran')),
    cancelled=dict(type='canceled',
                   error=dict(type='batch_cancelled', message='the batch was cancelled before the request ran')))
_ID = re.compile(r'[A-Za-z0-9_-]{1,128}')


class Unanswered(Exception):
    """A call without a usable answer. If uncertain, the service can still have executed it."""

    def __init__(self, reason, *, uncertain=True, status=None, retry_after=None):
        super().__init__(reason)
        self.reason, self.uncertain, self.status, self.retry_after = reason, uncertain, status, retry_after


class Refused(Exception):
    """The service checked a batch and ran none of its requests."""

    def __init__(self, reason):
        super().__init__(reason)
        self.reason = reason


def _kind(settings):
    return http_chat.PROTOCOLS[settings['protocol']]['batches']


def route(settings):
    """Models with equal routes can share a batch. None means open connections."""
    if not settings.get('batch'):
        return None
    shared = (http_chat.endpoint(settings), settings['key'], sorted(settings.get('headers', {}).items()),
              settings.get('interface'))
    # An uploaded file holds the requests of one model.
    return shared+(settings['model'],) if _kind(settings) == 'file' else shared


def discounted(settings):
    """Settings with the prices of a batch. Open connections of the same model keep the normal prices."""
    return dict(settings, **{field: settings[field]*settings['batch_price'] for field in PRICES})


def client(config, name, opener=None):
    """The batch client for the protocol of one model entry."""
    return (FileClient if _kind(config.data['models'][name]) == 'file' else Client)(config, name, opener)


def _origin(url):
    try:
        parts = parse.urlsplit(url)
        return parts.scheme, parts.hostname, parts.port or dict(http=80, https=443).get(parts.scheme), parts.username
    except ValueError:
        return None


def _description(value):
    """One checked batch: {id, ended, created, total, results, archived}."""
    if not _ID.fullmatch(value['id']):
        raise ValueError('batch id')
    counts, results = value['request_counts'].values(), value.get('results_url')
    if any(type(n) is not int or n < 0 for n in counts) or not isinstance(results, (str, type(None))):
        raise ValueError('batch description')
    return dict(id=value['id'], ended=value['processing_status'] == 'ended', total=sum(counts),
                created=datetime.fromisoformat(value['created_at']).timestamp(),
                results=results, archived=bool(value.get('archived_at')))


def _name(value):
    """A checked id of a batch or of a file."""
    if not isinstance(value, str) or not _ID.fullmatch(value):
        raise ValueError('id')
    return value


def _listed(value):
    """One batch of a listing: {id, created, source}. Batches of other programs are listed too."""
    created, source = value['created_at'], value.get('input_file_id')
    if type(created) not in (int, float) or not math.isfinite(created):
        raise ValueError('batch time')
    return dict(id=_name(value['id']), created=created, source=source if isinstance(source, str) else None)


def _failure(value):
    """Why the service ran no request of a batch."""
    try:
        first = value['errors']['data'][0]
        return ': '.join(str(first[key]) for key in ('code', 'message') if first.get(key))[:300] or 'the batch failed'
    except (KeyError, IndexError, TypeError, AttributeError):
        return 'the batch failed'


def _state(value):
    """One checked batch of an uploaded file: _listed() and {ended, total, files, archived, refused, rest}.

    files: [(id, least lines)], total: the least number of lines of all files. A completed batch has a line for
    every request. Of a batch which ended early only the answers are known to exist, in their own file, and
    only these are charged. refused is the reason of a batch of which no request ran.
    """
    status, counts = value['status'], value.get('request_counts') or {}
    numbers = {key: counts.get(key, 0) for key in ('total', 'completed')}
    if not isinstance(status, str) or any(type(n) is not int or n < 0 for n in numbers.values()):
        raise ValueError('batch description')
    answers = 0 if status == 'completed' else numbers['completed']
    files = [(_name(value[key]), least) for key, least in (('output_file_id', answers), ('error_file_id', 0))
             if value.get(key) is not None]
    return dict(_listed(value), ended=status in ENDED, total=numbers['total'] if status == 'completed' else answers,
                files=files, archived=False, refused=_failure(value) if status == 'failed' else None,
                rest=REST.get(status))


def _outcome(value):
    """The result of one line of a file of results, in the form of the results of the other protocol.

    Only an answer of status 200 can be charged. Its body is decoded like the answer of an open connection.
    """
    response, failure = value.get('response'), value.get('error')
    if isinstance(response, dict):
        body = response.get('body')
        if response.get('status_code') == 200:
            return dict(type='succeeded', message=body)
        detail = body.get('error') if isinstance(body, dict) else None
        detail = detail if isinstance(detail, dict) else {}
        return dict(type='errored', error=dict(type=str(detail.get('type') or f'HTTP {response.get("status_code")}'),
                                               message=str(detail.get('message') or 'the request failed')))
    if isinstance(failure, dict):
        kind = 'expired' if failure.get('code') == 'batch_expired' else 'errored'
        return dict(type=kind, error=dict(type=str(failure.get('code')), message=str(failure.get('message') or kind)))
    raise ValueError('batch result')


class _Calls:
    """Short calls with the key, headers and network interface of one model entry.

    The key is sent to its endpoint's host only.
    """

    def __init__(self, config, name, opener=None):
        settings = config.data['models'][name]
        secret, self.secrets = http_chat.credentials(config, settings)
        self.spec = http_chat.PROTOCOLS[settings['protocol']]
        self.endpoint = http_chat.endpoint(settings)
        self.headers = dict(settings.get('headers', {}), **{'Content-Type': 'application/json',
                                                           self.spec['auth']: self.spec['prefix']+secret})
        self.sender = opener if opener is not None else http_chat.make_opener(
            *[settings[k] for k in ('interface',) if k in settings])
        self.answer_bytes = config.data['chat']['answer_bytes']*6+http_chat.MAX_RESPONSE_OVERHEAD

    @contextmanager
    def _call(self, url, body=None, form=None):
        """An open response of status 2xx. Every failure, also while it is read, becomes Unanswered.

        Without a body the call reads. A body is sent as JSON, or as it is with the content type form.
        """
        response = None
        try:
            headers = dict(self.headers, **{'Content-Type': form}) if form else self.headers
            data = body if form or body is None else json.dumps(body).encode()
            req = request.Request(url, data=data, headers=headers, method='GET' if body is None else 'POST')
            try:
                response = self.sender.open(req, timeout=CALL_SECONDS)
            except error.HTTPError as exc:
                response = exc
            if not 200 <= response.code < 300:
                message, _ = http_chat.error_detail(response, self.secrets, time.monotonic()+CALL_SECONDS)
                raise Unanswered(f'HTTP {response.code}: {message[:300]}', status=response.code,
                                 uncertain=not 300 <= response.code < 500,
                                 retry_after=http_chat.retry_after(response.headers.get('Retry-After')))
            yield response
        except (OSError, HTTPException) as exc:
            unsent = isinstance(getattr(exc, 'reason', None), http_chat.NotSent)
            raise Unanswered('network: '+(str(exc.reason) if unsent else type(exc).__name__),
                             uncertain=not unsent) from None
        except (ValueError, KeyError, TypeError, AttributeError):
            raise Unanswered('invalid or oversized response') from None
        finally:
            if response is not None:
                response.close()

    def _json(self, response):
        return json.loads(http_chat.read_response(response, http_chat.MAX_RESPONSE_OVERHEAD,
                                                  time.monotonic()+CALL_SECONDS))

    def _rows(self, response, deadline):
        """The lines of an open response which are not empty, each bounded by the size of one answer."""
        rest, chunk = b'', True
        while chunk:
            chunk = http_chat.read_chunk(response, 65536, deadline)
            *rows, rest = (rest+chunk+(b'' if chunk else b'\n')).split(b'\n')
            yield from filter(bytes.strip, rows)
            if len(rest) > self.answer_bytes:
                raise ValueError('batch result size')


class Client(_Calls):
    """Batches which take their requests in the call that creates them."""

    uploads = False

    def __init__(self, config, name, opener=None):
        super().__init__(config, name, opener)
        self.base = self.endpoint+'/batches'

    def create(self, requests, source=None):
        """requests: {custom id: message body}. Return the id of the new batch."""
        body = dict(requests=[dict(custom_id=name, params=params) for name, params in requests.items()])
        with self._call(self.base, body) as response:
            return _description(self._json(response))['id']

    def retrieve(self, identity):
        with self._call(self.base+'/'+identity) as response:
            batch = _description(self._json(response))
            if batch['id'] != identity:
                raise ValueError('another batch')
            return batch

    def since(self, start):
        """Every batch created after a time, newest first."""
        cursor = ''
        for _ in range(PAGES):
            with self._call(f'{self.base}?limit={PAGE}{cursor}') as response:
                page = self._json(response)
                batches = [_description(value) for value in page['data']]
                if page['has_more'] and not batches:
                    raise ValueError('empty page')
            for batch in batches:
                if batch['created'] < start:
                    return
                yield batch
            if not page['has_more']:
                return
            cursor = '&after_id='+batches[-1]['id']
        raise Unanswered('too many batches to search')

    def results(self, batch):
        """Iterate over (custom id, redacted result) in the order of the service, one bounded line at a time."""
        if batch['results'] is None:
            raise Unanswered('no results available')
        if _origin(batch['results']) != _origin(self.base):
            raise ReconError('batch: results on another host refused')
        return self._lines(batch)

    def _lines(self, batch):
        deadline = time.monotonic()+DOWNLOAD_SECONDS
        with self._call(batch['results']) as response:
            for count, row in enumerate(self._rows(response, deadline), 1):
                value = json.loads(row)
                if (count > batch['total'] or not isinstance(value['custom_id'], str)
                        or not isinstance(value['result'], dict)):
                    raise ValueError('batch results')
                yield value['custom_id'], http_chat.redact(value['result'], self.secrets)


class FileClient(_Calls):
    """Batches which take their requests as an uploaded file of lines for one model.

    Every address is built from the endpoint of the entry, also those of the files of results.
    """

    uploads = True

    def __init__(self, config, name, opener=None):
        super().__init__(config, name, opener)
        self.path = self.spec['path']
        root = self.endpoint[:-len(self.path)]
        self.files, self.base = root+FILES, root+BATCHES

    def upload(self, requests):
        """requests: {custom id: request body}. Store them as one file and return its id.

        No batch exists before create() is called. So no failure of this call leaves anything open: a refusal
        keeps its status, and every other failure can be tried again.
        """
        content = b''.join(json.dumps(dict(custom_id=name, method='POST', url=self.path, body=body)).encode()+b'\n'
                           for name, body in requests.items())
        boundary = uuid.uuid4().hex
        while boundary.encode() in content:
            boundary = uuid.uuid4().hex
        parts = (f'--{boundary}\r\nContent-Disposition: form-data; name="purpose"\r\n\r\nbatch\r\n'
                 f'--{boundary}\r\nContent-Disposition: form-data; name="file"; filename="requests.jsonl"\r\n'
                 'Content-Type: application/jsonl\r\n\r\n').encode(), content, f'\r\n--{boundary}--\r\n'.encode()
        try:
            with self._call(self.files, b''.join(parts), 'multipart/form-data; boundary='+boundary) as response:
                return _name(self._json(response)['id'])
        except Unanswered as exc:
            refused = exc.status is not None and 300 <= exc.status < 500
            raise Unanswered(exc.reason, uncertain=False, status=exc.status if refused else None,
                             retry_after=exc.retry_after) from None

    def create(self, requests, source=None):
        """Create the batch of an uploaded file. Return its id."""
        with self._call(self.base, dict(input_file_id=source, endpoint=self.path, completion_window=WINDOW)) as response:
            return _name(self._json(response)['id'])

    def retrieve(self, identity):
        with self._call(self.base+'/'+identity) as response:
            batch = _state(self._json(response))
            if batch['id'] != identity:
                raise ValueError('another batch')
            return dict(batch, refused=http_chat.redact(batch['refused'], self.secrets))

    def since(self, start):
        """Every batch created after a time: {id, created, source}. The order of the service is not relied on."""
        cursor, ordered, last = '', True, math.inf
        for _ in range(PAGES):
            with self._call(f'{self.base}?limit={PAGE}{cursor}') as response:
                page = self._json(response)
                batches = [_listed(value) for value in page['data']]
                if page['has_more'] and not batches:
                    raise ValueError('empty page')
            for batch in batches:
                ordered, last = ordered and batch['created'] <= last, batch['created']
                if batch['created'] >= start:
                    yield batch
            # A listing from new to old ends the search at the first older batch.
            if not page['has_more'] or start == math.inf or ordered and last < start:
                return
            cursor = '&after='+batches[-1]['id']
        raise Unanswered('too many batches to search')

    def results(self, batch):
        """Iterate over (custom id, redacted result) of every file of results, one bounded line at a time."""
        deadline, count = time.monotonic()+DOWNLOAD_SECONDS, 0
        for name, least in batch['files']:
            rows = 0
            with self._call(f'{self.files}/{name}/content') as response:
                for row in self._rows(response, deadline):
                    rows, count = rows+1, count+1
                    value = json.loads(row)
                    if count > LINES or not isinstance(value['custom_id'], str):
                        raise ValueError('batch results')
                    yield value['custom_id'], http_chat.redact(_outcome(value), self.secrets)
            if rows < least:
                # A download which ended early at the end of a line.
                raise Unanswered('incomplete results')
