"""The batch endpoint of the messages protocol: many requests in one short call, polled and downloaded later.

This module only talks to the service. Reservations, records and receipts live in bulk_batch.
"""
from contextlib import contextmanager
from datetime import datetime
from http.client import HTTPException
import json
import re
import time
from urllib import error, parse, request

from . import http_chat
from .config import ReconError


# One call transfers at most a few dozen packets or a short description.
CALL_SECONDS = 120
DOWNLOAD_SECONDS = 900
PAGE = 100
PAGES = 50
PRICES = ('price_input', 'price_output', 'price_cached')
_ID = re.compile(r'[A-Za-z0-9_-]{1,128}')


class Unanswered(Exception):
    """A call without a usable answer. If uncertain, the service can still have executed it."""

    def __init__(self, reason, *, uncertain=True, status=None, retry_after=None):
        super().__init__(reason)
        self.reason, self.uncertain, self.status, self.retry_after = reason, uncertain, status, retry_after


def route(settings):
    """Models with equal routes can share a batch. None means open connections."""
    if not settings.get('batch'):
        return None
    return (http_chat.endpoint(settings), settings['key'], sorted(settings['headers'].items()),
            settings.get('interface'))


def discounted(settings):
    """Settings with the prices of a batch. Open connections of the same model keep the normal prices."""
    return dict(settings, **{field: settings[field]*settings['batch_price'] for field in PRICES})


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


class Client:
    """Short calls with the key, headers and network interface of one model entry.

    The key is sent to its endpoint's host only.
    """

    def __init__(self, config, name, opener=None):
        settings = config.data['models'][name]
        secret, self.secrets = http_chat.credentials(config, settings)
        spec = http_chat.PROTOCOLS[settings['protocol']]
        self.base = http_chat.endpoint(settings)+'/batches'
        self.headers = dict(settings['headers'], **{'Content-Type': 'application/json',
                                                    spec['auth']: spec['prefix']+secret})
        self.sender = opener if opener is not None else http_chat.make_opener(
            *[settings[k] for k in ('interface',) if k in settings])
        self.answer_bytes = config.data['chat']['answer_bytes']*6+http_chat.MAX_RESPONSE_OVERHEAD

    @contextmanager
    def _call(self, url, body=None):
        """An open response of status 2xx. Every failure, also while it is read, becomes Unanswered."""
        response = None
        try:
            req = request.Request(url, data=None if body is None else json.dumps(body).encode(),
                                  headers=self.headers, method='GET' if body is None else 'POST')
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

    def create(self, requests):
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
            count, rest, chunk = 0, b'', True
            while chunk:
                chunk = http_chat.read_chunk(response, 65536, deadline)
                *rows, rest = (rest+chunk+(b'' if chunk else b'\n')).split(b'\n')
                for row in filter(bytes.strip, rows):
                    count += 1
                    value = json.loads(row)
                    if (count > batch['total'] or not isinstance(value['custom_id'], str)
                            or not isinstance(value['result'], dict)):
                        raise ValueError('batch results')
                    yield value['custom_id'], http_chat.redact(value['result'], self.secrets)
                if len(rest) > self.answer_bytes:
                    raise ValueError('batch result size')
