"""Keep one batch of bulk requests from its reservation until its answers were used.

The record state/bulk/batch.json is written before the batch is sent and removed after its answers were
evaluated. Until then the reservations of its requests count as reserved cost, also after a restart. Every
request of a batch which the service created keeps its usage row, and its own job folder and receipt unless
its result is one which the service does not charge. A batch which was not created leaves no job folder and no
usage row.
"""
import json
import math
import shutil
import time
import uuid

from . import build, http_batch, http_chat, usage, workers
from .bulk_work import JOBS, _settle
from .config import ReconError
from .output import status as log
from .util import atomic_json


POLL_SECONDS = 30
# The service ends every batch within 24 hours.
WAIT_SECONDS = 25*3600
# The service has finished or dropped a request this long after its connection was lost.
SETTLE_SECONDS = 900
# Tolerated difference between the clocks of this computer and the service.
CLOCK_SECONDS = 86400
# Refusals which end by themselves: a slow transfer, a conflict and a rate limit.
PASSING = (408, 409, 429)
# Results which the service does not charge.
UNCHARGED = ('errored', 'canceled', 'expired')


def read(config):
    path = config.root/usage.BATCH
    return json.loads(path.read_bytes()) if path.is_file() else None


def _update(config, record, **fields):
    record.update(fields)
    atomic_json(config.root/usage.BATCH, record)


def _folder(config, request):
    return build.tree_path(config.root, JOBS+'/'+request['id'])


def _waiting(config, record):
    """{id: (request, job data)} of all requests without a settled answer."""
    result = {}
    for request in record['requests']:
        path = _folder(config, request)/'request.json'
        data = json.loads(path.read_bytes()) if path.is_file() else {}
        if 'chat_pending' in data:
            result[request['id']] = request, data
    return result


def answer(config, request):
    """The stored reply of one request, or None if the service delivered none."""
    path = _folder(config, request)/'answer.json'
    saved = json.loads(path.read_bytes()) if path.is_file() else {}
    return saved['reply'] if saved.get('receipt') == request['receipt'] else None


def close(config):
    """Every answer was used. A request whose answer is not settled is left to the recovery of lost requests.

    A settled request which the service did not charge keeps its usage row and gives up its job folder, so that
    an outage of the service uses no entries of the cap.
    """
    with usage.accounting:
        for request in read(config)['requests']:
            folder = _folder(config, request)
            if (answer(config, request) or {}).get('status') in UNCHARGED:
                data = json.loads((folder/'request.json').read_bytes())
                if 'chat_pending' not in data:
                    # A kill can fall between the settled job data and its usage row.
                    usage.record_usage(config, folder, data)
                    shutil.rmtree(folder)
        (config.root/usage.BATCH).unlink()


# --- send --------------------------------------------------------------------------------------

def send(config, items, claim):
    """Reserve and send one batch. Return (is open, reason).

    items: [dict(model, system, text, tier, job)], most valuable first, all of one route. The first ones
    which fit under the spending limit and the cap of job folders are sent. claim(item) debits the job limit of
    the supervisor.
    """
    names = list(dict.fromkeys(item['model'] for item in items))
    for name in names:
        workers.resolved(config, name, config.root)
    client = http_batch.client(config, names[0])
    pauses = workers.scheduling(config)['pauses']
    if any(pauses.get(name, {}).get('until', 0) > time.time() for name in names):
        return False, 'model route paused'
    try:
        # No job is claimed and nothing is reserved while the service is out of reach. A lost batch is found by
        # this listing only.
        next(client.since(math.inf), None)
    except http_batch.Unanswered as error:
        return False, _refusal(config, names, error)
    with usage.accounting:
        if read(config):
            raise ReconError('batch: another one is open')
        bodies, reason = _reserve(config, items, claim)
        if not bodies:
            return False, reason
        record = read(config)
        # From here on the batch can exist.
        _update(config, record, sent=time.time())
    log('Bulk batch', len(bodies), 'of', len(items), 'requests, reserved cost',
        round(math.fsum(r['hold'] for r in record['requests']), 2), flush=True)
    for attempt in range(http_chat.MAX_SENDS):
        try:
            if client.uploads and not record.get('source'):
                # The record names the file before its batch can exist: a batch of unknown id is found by it.
                _update(config, record, source=client.upload(bodies))
            identity = client.create(bodies, record.get('source'))
        except http_batch.Unanswered as error:
            if error.uncertain:
                log('Bulk batch', 'delivery unknown,', error.reason, flush=True)
                return True, None
            if error.status is None and attempt+1 < http_chat.MAX_SENDS:
                time.sleep(2**attempt)
                continue
            _release(config, record)
            return False, _refusal(config, names, error)
        _update(config, record, id=identity)
        for name in names:
            workers.clear_pause(config, name)
        return True, None


def _refusal(config, names, error):
    """Why the service created no batch. A rate limit pauses the models."""
    if error.status == 429:
        for name in names:
            workers.pause(config, name, error.retry_after)
        return 'response limited: '+error.reason
    if error.status and not error.uncertain and error.status not in PASSING:
        return 'the service refuses batches: '+error.reason
    return 'response failed: '+error.reason


def _reserve(config, items, claim):
    """Write the record and the job folders. Return ({id: message body}, reason if there is none)."""
    models = config.data['models']
    key = models[items[0]['model']]['key']
    bodies = [http_chat.payload(models[i['model']], i['system'], i['text']) for i in items]
    holds = [usage.request_bound(http_batch.discounted(models[i['model']]), body) for i, body in zip(items, bodies)]
    # The service can run and charge a batch until a day after it was sent. A spending cutoff before then refuses it.
    if reason := (usage.budget_reason(config, items[0]['model'], reserve=holds[0])
                  or usage.cutoff_reason(config, key, ahead=WAIT_SECONDS)):
        return {}, reason
    spent = usage.spending(config)['keys'].get(key, {})
    used = [spent.get('cost') or 0, spent.get('reserved_cost', 0)]
    while 'limit' in spent and math.fsum(used+holds) > spent['limit']:
        holds.pop()
    # Each request needs a job folder, and the spending view reads a bounded number of them.
    room = workers.MAX_ENTRIES-len(usage.entries(config))
    if room < 1:
        raise ReconError('worker spending: manifest cap reached; archive state before continuing')
    del holds[room:]
    result, requests, jobs, extra = {}, [], [], 0
    for item, body, hold in zip(items, bodies, holds):
        if not claim(item):
            break
        settings = models[item['model']]
        identity, receipt = 'bulk-'+uuid.uuid4().hex, uuid.uuid4().hex
        run = dict(model=item['model'], model_value=settings['model'], kind='chat', started=time.time(),
                   status='running', key_name=settings['key'], functions=[], exact_functions=0, seconds=0)
        data = dict(tier=item['tier'], trial=False, runs=[])
        request = dict(id=identity, receipt=receipt, hold=hold, model=item['model'], job=item['job'])
        extra += usage.check_capacity(config, _folder(config, request), data, item['model'], [], extra=extra)
        data.update(chat_pending=dict(run=0, receipt=receipt, hold=hold), runs=[run])
        requests.append(request)
        jobs.append(data)
        result[identity] = body
    if requests:
        # The record comes first: a job folder without it would count as a lost request.
        _update(config, dict(requests=requests, sent=None, id=None, foreign=[], ended=False))
        for request, data in zip(requests, jobs):
            atomic_json(_folder(config, request)/'request.json', data)
    return result, None


def _release(config, record):
    """The batch does not exist. Its requests cost nothing and leave no job folder and no usage row."""
    with usage.accounting:
        for request in record['requests']:
            folder = _folder(config, request)
            if folder.is_dir():
                shutil.rmtree(folder)
        # The record goes last: a job folder without it would count as a lost request.
        close(config)


# --- receive -----------------------------------------------------------------------------------

def collect(config, stopped):
    """Wait for the open batch and settle all its answers. Return None, or the reason why there are none yet."""
    record = read(config)
    if record['sent'] is None:
        _release(config, record)
        return 'response failed: interrupted before the batch was sent'
    if record['ended']:
        return None
    for request in record['requests']:
        if 'batch_price' not in config.data['models'].get(request['model'], {}):
            raise ReconError(f'models.{request["model"]}: keep this batch entry until its open batch is received')
    client = http_batch.client(config, record['requests'][0]['model'])
    if not record['id'] and 'lost' not in record:
        # The process or the connection ended while the batch was sent.
        _update(config, record, lost=time.time())
    shown = None
    while True:
        try:
            state = _retrieve(config, client, record) if record['id'] else _find(config, client, record)
        except http_batch.Unanswered as error:
            state = 'service not available, '+error.reason
        except http_batch.Refused as error:
            log('Bulk batch', record['id'], 'refused,', error.reason, flush=True)
            _release(config, record)
            return 'the service refuses batches: '+error.reason
        if record['ended']:
            log('Bulk batch', record['id'], 'ended', flush=True)
            return None
        if state is None:
            _release(config, record)
            return 'response failed: the service never received the batch'
        if state != shown:
            log('Bulk batch', state, flush=True)
            shown = state
        if time.time() >= record['sent']+WAIT_SECONDS:
            return 'batch still open after its time limit: '+state
        for _ in range(POLL_SECONDS//2):
            if stopped():
                return 'batch still open'
            time.sleep(2)


def _find(config, client, record):
    """Look for a batch of unknown id. Return a state, or None if it is proven not to exist.

    Only the results of an ended batch show its request ids. Absence is proven by a complete listing without
    an unexplained batch of this size, after the service had time to process the lost request. The batch of an
    uploaded file is known by the id of its file instead.
    """
    settled = time.time() >= record['lost']+SETTLE_SECONDS
    if client.uploads:
        # The batch of an uploaded file names its file. No batch was created before the record named the file.
        if not record.get('source'):
            return None
        for batch in client.since(record['sent']-CLOCK_SECONDS):
            if batch['source'] == record['source']:
                _update(config, record, id=batch['id'])
                return 'found again as '+batch['id']
        return None if settled else 'has no known id and is not listed yet'
    ids, unfinished = {r['id'] for r in record['requests']}, 0
    for batch in client.since(record['sent']-CLOCK_SECONDS):
        if batch['total'] != len(ids) or batch['id'] in record['foreign']:
            continue
        if not batch['ended']:
            unfinished += 1
            continue
        lines = client.results(batch)
        first, _ = next(lines, (None, None))
        lines.close()
        if first is None:
            raise http_batch.Unanswered('empty results')
        if first in ids:
            _update(config, record, id=batch['id'])
            return 'found again as '+batch['id']
        _update(config, record, foreign=record['foreign']+[batch['id']])
    if unfinished:
        return f'has no known id, {unfinished} unfinished batches of its size'
    return None if settled else 'has no known id and is not listed yet'


def _retrieve(config, client, record):
    """Return the state of the batch. When it has ended, settle every answer before the record says so."""
    batch = client.retrieve(record['id'])
    if not batch['ended']:
        return record['id']+' is in progress'
    if batch.get('refused'):
        raise http_batch.Refused(batch['refused'])
    waiting = _waiting(config, record)
    if waiting and not batch['archived']:
        lines = 0
        for identity, result in client.results(batch):
            lines += 1
            if identity in waiting:
                _receive(config, record, *waiting.pop(identity), result)
        if waiting and lines < batch['total']:
            raise http_batch.Unanswered('incomplete results')
        # A batch which ended early did not run the requests without a result.
        for request, data in waiting.values() if batch.get('rest') else ():
            _receive(config, record, request, data, batch['rest'])
    _update(config, record, ended=True)


def _receive(config, record, request, data, result):
    """Store one answer, then settle its reservation with the reported cost."""
    kind = result.get('type')
    reply = dict(status='failed', tokens=None, cost=None, key_name=data['runs'][0]['key_name'],
                 seconds=round(max(0, time.time()-record['sent']), 6))
    if kind in UNCHARGED:
        # These are not charged. A request rejected as invalid is told apart by its error type.
        detail = result.get('error')
        while isinstance(detail, dict) and 'error' in detail:
            detail = detail['error']
        detail = detail if isinstance(detail, dict) else {}
        reply.update(status=kind, tokens=0, cost=0, error_class='batch', service_error=str(detail.get('type'))[:128],
                     reason=str(detail.get('message') or kind)[:1000])
    else:
        try:
            decoded = http_chat.decode(http_batch.discounted(config.data['models'][request['model']]), result['message'])
            reply.update(decoded)
            if len(reply['answer'].encode()) > config.data['chat']['answer_bytes']:
                raise ValueError('answer byte limit exceeded')
        except (ValueError, KeyError, IndexError, TypeError, AttributeError):
            reply.update(status='failed', error_class='response', reason='invalid or oversized answer')
            reply.pop('answer', None)
        if reply['cost'] is None:
            reply = usage.at_maximum(config, reply, reply['key_name'], request['hold'])
    folder = _folder(config, request)
    with usage.accounting:
        atomic_json(folder/'answer.json', dict(receipt=request['receipt'], reply=reply))
        _settle(config, folder, dict(data, batch=record['id']), reply)
