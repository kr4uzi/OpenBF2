"""Append-only request/run accounting. The 64 MiB cap requires state archival."""
import json
import os
import re
from .config import ReconError

MAX_USAGE_BYTES = 64 * 1024 * 1024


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
    reserve = len((json.dumps(row, sort_keys=True, separators=(',', ':'))+'\n').encode())+64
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
        return dict(runs=0, functions=0, exact_functions=0, tokens=None, unknown_token_runs=0)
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
    for value in result.values():
        for key, denominator in (('tokens_per_function', 'functions'), ('tokens_per_exact_function', 'exact_functions')):
            value[key] = value['tokens']/value[denominator] if value['tokens'] is not None and value[denominator] else None
    return result
