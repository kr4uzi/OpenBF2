"""Append-only request/run accounting. The 64 MiB cap requires state archival."""
import json
import os
import re
import math
import time
from datetime import datetime, timezone
from .config import ReconError

MAX_USAGE_BYTES = 64 * 1024 * 1024
HTTP_USAGE = ('key_name', 'input_tokens', 'output_tokens', 'cached_tokens', 'cache_write_tokens', 'cost')


def day(timestamp=None):
    return datetime.fromtimestamp(time.time() if timestamp is None else timestamp, timezone.utc).date().isoformat()


def guarded(config, key):
    """Both local limits and provider-managed keys stop on uncertain costs."""
    policy = config.data.get('spending', {})
    return key in policy.get('daily_limits', {}) or key in policy.get('provider_managed', ())


def spending(config):
    result = {}
    recorded = {row['id']: row for row in rows(config)}
    # Paid answers can be waiting for comparison/publication. A different job must
    # count them too, without prematurely fixing their final exact-function count.
    from . import workers as w
    paths = []
    if any('key' in entry for entry in config.data.get('models', {}).values()) or any(
            'key_name' in row for row in recorded.values()):
        paths = list((config.root/'state/manifests').glob('*.json'))
        paths += list((config.root/'state/model-checks').glob('*/check.json'))
    if len(paths) > w.MAX_ENTRIES:
        raise ReconError('worker spending: manifest cap reached; archive state before continuing')
    for path in paths:
        if path.name == 'check.json':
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
                recorded[identity_row] = dict(key_name=run['key_name'], day=day(run['started']),
                                              cost=run.get('cost'), delivery_uncertain=run.get('delivery_uncertain'))
    for row in recorded.values():
        if 'key_name' not in row or row.get('day') != day():
            continue
        value = result.setdefault(row['key_name'], dict(cost=None, unknown_cost_requests=0))
        if row.get('cost') is None or row.get('delivery_uncertain'):
            value['unknown_cost_requests'] += 1
        if row.get('cost') is not None:
            value['cost'] = math.fsum((value['cost'] or 0, row['cost']))
    policy = config.data.get('spending', {})
    for key, limit in policy.get('daily_limits', {}).items():
        result.setdefault(key, dict(cost=0, unknown_cost_requests=0))['limit'] = limit
    for key in policy.get('provider_managed', ()):
        result.setdefault(key, dict(cost=0, unknown_cost_requests=0))['provider_managed'] = True
    return dict(day=day(), keys=result)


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


def budget_reason(config, name):
    settings = config.data['models'][name]
    key = settings.get('key')
    if not guarded(config, key):
        return None
    spent = spending(config)['keys'][key]
    if spent['unknown_cost_requests']:
        return 'daily spending unknown for key '+key+'; stopped cleanly; next day continues'
    if 'limit' in spent and spent['cost'] >= spent['limit']:
        return 'daily spending limit reached for key '+key+'; stopped cleanly; next day continues'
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


def check_capacity(config, folder, metadata, model, functions):
    """Reserve room for the next bounded usage row before spending a request."""
    rows(config)  # Refuse malformed or already oversized state before launch.
    row = dict(id=f'{folder.name}/{len(metadata["runs"])}', model=model,
               model_value=config.local['models'][model]['model'], tier=metadata['tier'],
               kind='chat', functions=functions, exact_functions=len(functions),
               tokens=10**64-1, seconds=1e308, trial=metadata.get('trial', False))
    reserve = len((json.dumps(row, sort_keys=True, separators=(',', ':'))+'\n').encode())+2048
    path = config.root/'state/usage.jsonl'
    if (path.stat().st_size if path.exists() else 0)+reserve > MAX_USAGE_BYTES:
        raise ReconError('worker usage: state cap reached; archive state before continuing')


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
        if run.get('delivery_uncertain'):
            row['delivery_uncertain'] = True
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
