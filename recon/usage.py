"""Append-only request/run accounting. The 64 MiB cap requires state archival."""
import json
import os
import re
import math
import time
import threading
from contextlib import contextmanager
from functools import wraps
from datetime import datetime, timezone
from .config import ReconError

MAX_USAGE_BYTES = 64 * 1024 * 1024
# Requests of an open batch, written before it is sent. They outlive the process which waits for them.
BATCH = 'state/bulk/batch.json'
HTTP_USAGE = ('key_name', 'input_tokens', 'output_tokens', 'cached_tokens', 'cache_write_tokens', 'cost')
# The service tier which a request of an entry with one asked for, and the tier which served it, null if unknown.
# Rows of other entries, and older rows, have neither.
TIER_USAGE = ('service_tier', 'service_tier_served')


# The command already owns the checkout run lock. Threads share this much
# shorter critical section for receipts, reservations and ledger appends only.
accounting = threading.RLock()
_active = {}


def serialized(function):
    @wraps(function)
    def run(*args, **kwargs):
        with accounting:
            return function(*args, **kwargs)
    return run


class Request:
    """Process-local proof of a request in flight. Never reconstructed from disk."""
    def __init__(self, parallel):
        self.parallel = parallel
        self.reserved = 0
        self.reserved_cost = None
        self.identity = None
        self.outcome = None
        self.route = None

    def start(self, pending, record, reserve, reserved_cost=None):
        self.reserved = reserve
        self.reserved_cost = reserved_cost
        self.identity = (pending['run'], pending['receipt'], record['started'], record.get('key_name'))
        self.outcome = None
        # A request of a command text route counts toward the bound of its day while it is open.
        self.route = record['model'], record.get('day')

    @serialized
    def settled(self, result):
        # The receipt and comparison may still be pending. An unknown result
        # must block new sends as soon as the transport returns it.
        self.outcome = dict(cost=result.get('cost'), delivery_uncertain=result.get('delivery_uncertain'))


@contextmanager
def reservation(config, folder):
    key = config.root, folder.name
    slot = Request(parallel=hasattr(config, 'automatic_cancelled') or hasattr(config, 'automatic_http_slots'))
    with accounting:
        if key in _active:
            raise ReconError('worker job already active')
        _active[key] = slot
    try:
        yield slot
    finally:
        with accounting:
            _active.pop(key)


def day(timestamp=None):
    return datetime.fromtimestamp(time.time() if timestamp is None else timestamp, timezone.utc).date().isoformat()


def in_period(config, key, recorded_day, today):
    """Keep actual UTC receipt dates even when a key has one non-renewing limit."""
    first = config.data.get('spending', {}).get('cumulative_since', {}).get(key)
    if first is None:
        return recorded_day == today
    if not isinstance(recorded_day, str) or not re.fullmatch(r'[0-9]{4}-[0-9]{2}-[0-9]{2}', recorded_day):
        raise ReconError('worker spending: missing or invalid receipt date')
    return recorded_day >= first


def guarded(config, key):
    """Both local limits and provider-managed keys stop on uncertain costs."""
    policy = config.data.get('spending', {})
    return key in policy.get('daily_limits', {}) or key in policy.get('provider_managed', ())


def at_maximum(config, result, key, hold):
    """Count a request of unknown cost with its whole reservation, if the operator chose that for its key."""
    if hold is None or key not in config.data.get('spending', {}).get('lost_at_maximum', ()):
        return result
    result = {k: v for k, v in result.items() if k != 'delivery_uncertain'}
    return dict(result, cost=hold, cost_basis='maximum, delivery unknown')


def request_bound(settings, request):
    """Conservative scheduling estimate in the same units as the daily ledger."""
    # Reserve the full output allowance, including reasoning. Price each
    # escaped request byte as an input token and allow for message framing.
    inputs = len(json.dumps(request)) + 1024
    price = max(settings['price_input'], settings['price_cached'])
    estimate = (inputs*price + settings['max_output_tokens']*settings['price_output'])/1_000_000
    if not math.isfinite(estimate) or estimate <= 0:
        raise ReconError('worker spending: invalid request estimate')
    return estimate


def batch_holds(config):
    """{job: (receipt, reserved cost)} of the open batch. Its answers stay available, so no cost is unknown."""
    path = config.root/BATCH
    if not path.is_file():
        return {}
    try:
        return {r['id']: (r['receipt'], r['hold']) for r in json.loads(path.read_bytes())['requests']}
    except (ValueError, KeyError, TypeError, OSError):
        raise ReconError('worker spending: invalid batch record') from None


def spending(config):
    return _spending(config)[0]


def entries(config, recorded=None):
    """The records which the spending view reads. Their number is capped.

    A recorded request of a command text route has no key, so nothing of it is accounted and it is no such record.
    recorded: the usage rows by id, if the caller has read them.
    """
    if recorded is None:
        recorded = {row['id']: row for row in rows(config)}
    return (list((config.root/'state/manifests').glob('*.json'))
            + list((config.root/'state/model-checks').glob('*/check.json'))
            + [path for path in (config.root/'state/auto-classes/jobs').glob('*/request.json')
               if (row := recorded.get(path.parent.name+'/0')) is None or 'key_name' in row])


@serialized
def _spending(config, sending=None):
    live_hold = False
    result = {}
    policy = config.data.get('spending', {})
    today = day()
    recorded = {row['id']: row for row in rows(config)}
    # Paid answers can be waiting for comparison/publication. A different job must
    # count them too, without prematurely fixing their final exact-function count.
    from . import workers as w
    paths = []
    if any('key' in entry for entry in config.data.get('models', {}).values()) or any(
            'key_name' in row for row in recorded.values()):
        paths = entries(config, recorded)
    if len(paths) > w.MAX_ENTRIES:
        raise ReconError('worker spending: manifest cap reached; archive state before continuing')
    held = batch_holds(config)
    for path in paths:
        if path.name in ('check.json', 'request.json'):
            try:
                metadata = json.loads(w.bounded_read(path, w.MAX_JOB_BYTES))
            except (ValueError, OSError):
                raise ReconError('worker spending: invalid check record') from None
            identity = path.parent.name
        else:
            identity = path.stem
            metadata = w.read_job(config.root/'state/jobs'/identity)
        for number, run in enumerate(metadata['runs']):
            identity_row = f'{identity}/{number}'
            if 'key_name' in run and identity_row not in recorded:
                slot = _active.get((config.root, identity))
                pending = metadata.get('chat_pending', {})
                key = run['key_name']
                capped = key in policy.get('daily_limits', {})
                managed = key in policy.get('provider_managed', ())
                receipt, hold = held.get(identity, (None, None))
                if receipt and receipt == pending.get('receipt'):
                    if in_period(config, key, day(run['started']), today):
                        value = result.setdefault(key, dict(cost=0, unknown_cost_requests=0))
                        value['reserved_cost'] = math.fsum((value.get('reserved_cost', 0), hold))
                    continue
                if (slot and (slot.parallel or slot is sending)
                        and (capped and slot.reserved_cost is not None or managed)
                        and run['status'] == 'running' and not run.get('delivery_uncertain')
                        and pending.get('run') == number and slot.identity == (
                            number, pending.get('receipt'), run['started'], key)):
                    if slot.outcome is None:
                        if capped and in_period(config, key, day(run['started']), today):
                            value = result.setdefault(key, dict(cost=0, unknown_cost_requests=0))
                            value['reserved_cost'] = math.fsum((value.get('reserved_cost', 0), slot.reserved_cost))
                            if slot is sending:
                                live_hold = True
                        continue
                    run = run | slot.outcome
                recorded[identity_row] = dict(key_name=run['key_name'], day=day(run['started']),
                                              cost=run.get('cost'), delivery_uncertain=run.get('delivery_uncertain'))
    for row in recorded.values():
        if 'key_name' not in row or not in_period(config, row['key_name'], row.get('day'), today):
            continue
        value = result.setdefault(row['key_name'], dict(cost=None, unknown_cost_requests=0))
        if row.get('cost') is None or row.get('delivery_uncertain'):
            value['unknown_cost_requests'] += 1
        if row.get('cost') is not None:
            value['cost'] = math.fsum((value['cost'] or 0, row['cost']))
    for key, limit in policy.get('daily_limits', {}).items():
        result.setdefault(key, dict(cost=0, unknown_cost_requests=0))['limit'] = limit
        if first := policy.get('cumulative_since', {}).get(key):
            result[key]['since'] = first
    for key in policy.get('provider_managed', ()):
        result.setdefault(key, dict(cost=0, unknown_cost_requests=0))['provider_managed'] = True
    return dict(day=today, keys=result), live_hold


def require_budget(config, name):
    """Refuse incomplete settings before a pilot or reconstruction request."""
    settings = config.data['models'][name]
    local = config.local.get('models', {}).get(name, {})
    if not local.get('model') or local['model'].startswith('replace-with-'):
        raise ReconError(f'models.{name}: set the local model id')
    if settings['kind'] != 'chat' or settings.get('transport', 'http') != 'http':
        return
    if settings['endpoint'].startswith('https://replace-with-'):
        raise ReconError(f'models.{name}: set the local service endpoint')
    if not settings.get('max_output_tokens'):
        raise ReconError(f'models.{name}: set max_output_tokens')
    key = settings['key']
    limit = config.data.get('spending', {}).get('daily_limits', {}).get(key)
    if not guarded(config, key) or (limit is not None and limit <= 0):
        raise ReconError(f'spending.daily_limits.{key}: set a positive daily spending limit '
                         'or list the key in spending.provider_managed')
    if not any(local.get(field) for field in ('price_input', 'price_output', 'price_cached')):
        raise ReconError(f'models.{name}: replace the zero price placeholders with account prices')


def cutoff_reason(config, key, *, ahead=0):
    """ahead: how long the service can still run a request after it was sent. It must end before the cutoff."""
    cutoff = config.data.get('spending', {}).get('stop_at', {}).get(key)
    if cutoff and time.time()+ahead >= datetime.fromisoformat(cutoff).timestamp():
        if ahead:
            return f'spending cutoff for key {key} comes before a batch could end'
        return 'spending cutoff reached for key '+key


@serialized
def requests_today(config, name):
    """Requests of a command text route started on the current day: recorded rows and open requests."""
    today = day()
    started = {row['id'] for row in rows(config)
               if row['model'] == name and row.get('day') == today and 'key_name' not in row}
    started |= {f'{job}/{slot.identity[0]}' for (root, job), slot in _active.items()
                if root == config.root and slot.identity is not None and slot.route == (name, today)}
    return len(started)


def bound_reason(config, name):
    """A command text route takes no request on a day on which its bound of started requests is reached."""
    bound = config.data['models'][name].get('daily_requests')
    if bound is not None and requests_today(config, name) >= bound:
        return f'daily request bound reached for model {name}; next day continues'


def budget_reason(config, name, *, reserve=0, slot=None):
    cancelled = getattr(config, 'automatic_cancelled', None)
    if cancelled is not None and cancelled.is_set():
        return 'worker interrupted'
    settings = config.data['models'][name]
    key = settings.get('key')
    if not guarded(config, key):
        return bound_reason(config, name)
    if reason := cutoff_reason(config, key):
        return reason
    snapshot, live_hold = _spending(config, slot)
    spent = snapshot['keys'][key]
    period = 'cumulative' if 'since' in spent else 'daily'
    suffix = '' if 'since' in spent else '; stopped cleanly; next day continues'
    if slot is not None and 'limit' in spent and (not live_hold or slot.identity[-1] != key):
        return period+' spending reservation expired or changed for key '+key
    if spent['unknown_cost_requests']:
        return period+' spending unknown for key '+key+suffix
    if 'limit' in spent and spent['cost'] >= spent['limit']:
        return period+' spending limit reached for key '+key+suffix
    if 'limit' in spent and math.fsum((spent['cost'], spent.get('reserved_cost', 0), reserve)) > spent['limit']:
        return period+' spending limit cannot cover reserved requests for key '+key
    return None


def tokens(model, tail):
    pattern = model.get('tokens_pattern', '')
    match = None
    if pattern:
        for match in re.finditer(pattern, bytes(tail).decode(errors='replace')):
            pass
    if match is None:
        return None
    value = match.group(1)
    if value is None or not re.fullmatch(r'(?:[0-9]+|[0-9]{1,3}(?:[, _][0-9]{3})+)', value) or len(value) > 64:
        return None
    return int(re.sub(r'[, _]', '', value))


@serialized
def rows(config):
    path = config.root/'state/usage.jsonl'
    if not path.exists():
        return []
    if path.stat().st_size > MAX_USAGE_BYTES:
        raise ReconError('worker usage: state cap exceeded; archive state before continuing')
    try:
        return [json.loads(line) for line in path.read_text().splitlines()]
    except (ValueError, OSError) as error:
        raise ReconError(f'worker usage: {error}') from error


@serialized
def check_capacity(config, folder, metadata, model, functions, *, extra=0):
    """Reserve room for the next bounded usage row before spending a request, beside extra bytes of its batch."""
    rows(config)  # Refuse malformed or already oversized state before launch.
    row = dict(id=f'{folder.name}/{len(metadata["runs"])}', model=model,
               model_value=config.local['models'][model]['model'], tier=metadata['tier'],
               kind='chat', functions=functions, exact_functions=len(functions),
               tokens=10**64-1, seconds=1e308, trial=metadata.get('trial', False))
    reserve = len((json.dumps(row, sort_keys=True, separators=(',', ':'))+'\n').encode())+2048
    path = config.root/'state/usage.jsonl'
    others = sum(slot.reserved for (root, job), slot in _active.items()
                 if root == config.root and job != folder.name)
    if (path.stat().st_size if path.exists() else 0)+others+extra+reserve > MAX_USAGE_BYTES:
        raise ReconError('worker usage: state cap reached; archive state before continuing')
    return reserve


@serialized
def record_usage(config, folder, metadata):
    existing = {r['id']: r for r in rows(config)}
    path = config.root/'state/usage.jsonl'
    for number, run in enumerate(metadata['runs']):
        if (run['status'] == 'running' or 'tokens' not in run or
                metadata.get('chat_pending', {}).get('run') == number):
            continue
        row = dict(id=f'{folder.name}/{number}', model=run['model'],
                   model_value=run.get('model_value'),
                   tier=metadata['tier'], kind=run['kind'], functions=run['functions'],
                   exact_functions=run['exact_functions'], tokens=run['tokens'],
                   seconds=run['seconds'], trial=metadata.get('trial', False))
        if 'key_name' in run:
            row.update({key: run.get(key) for key in HTTP_USAGE})
            row['day'] = day(run['started'])
            if 'service_tier' in run:
                row.update({key: run.get(key) for key in TIER_USAGE})
        elif 'day' in run:
            # A counted request of a command text route: its day and outcome, no key and no cost.
            row.update(day=run['day'], status=run['status'])
        for field in ('delivery_uncertain', 'cost_basis'):
            if run.get(field):
                row[field] = run[field]
        if metadata.get('task') and metadata.get('trial'):
            row['pilot'] = True
        if row['id'] in existing:
            if existing[row['id']] != row:
                raise ReconError('worker usage: conflicting replay')
            continue
        encoded = (json.dumps(row, sort_keys=True, separators=(',', ':'))+'\n').encode()
        if (path.stat().st_size if path.exists() else 0)+len(encoded) > MAX_USAGE_BYTES:
            raise ReconError('worker usage: state cap reached; archive state before continuing')
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open('ab') as stream:
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())
        existing[row['id']] = row
        slot = _active.get((config.root, folder.name))
        if slot and slot.identity and slot.identity[0] == number:
            slot.reserved = 0


def summary(config):
    def empty():
        return dict(runs=0, functions=0, exact_functions=0, tokens=None, unknown_token_runs=0,
                    input_tokens=None, output_tokens=None, cached_tokens=None, cache_write_tokens=None,
                    cost=None, unknown_cost_runs=0)
    result = {name: empty() for name in config.data.get('models', {})}
    for row in rows(config):
        value = result.setdefault(row['model'], empty())
        value['runs'] += 1
        value['functions'] += len(row['functions'])
        value['exact_functions'] += row['exact_functions']
        if row['tokens'] is None:
            value['unknown_token_runs'] += 1
        else:
            value['tokens'] = (value['tokens'] or 0)+row['tokens']
        for key in ('input_tokens', 'output_tokens', 'cached_tokens', 'cache_write_tokens', 'cost'):
            if row.get(key) is not None:
                value[key] = (value[key] or 0)+row[key]
        if row.get('cost') is None or row.get('delivery_uncertain'):
            value['unknown_cost_runs'] += 1
    for value in result.values():
        for key, denominator in (('tokens_per_function', 'functions'), ('tokens_per_exact_function', 'exact_functions')):
            value[key] = value['tokens']/value[denominator] if value['tokens'] is not None and value[denominator] else None
    return result
