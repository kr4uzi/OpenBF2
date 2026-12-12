"""Executor protocol: execute(job) returns a JSON object with boolean ok and cost."""
import importlib
import json
import os
from pathlib import Path
import time
from .config import ReconError


def execute(name, job, *, test_mode=False, settings=None):
    if name == 'fake':
        if not test_mode or not settings or settings.get('enabled') is not True:
            raise ReconError('fake executor requires run --test-mode and testing.enabled=true')
        record = Path(job['root']) / settings.get('record', 'executions.jsonl')
        record.parent.mkdir(parents=True, exist_ok=True)
        fd = os.open(record, os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o600)
        try:
            os.write(fd, (json.dumps({'key': job['key'], 'attempt': job['attempts'], 'pid': os.getpid()}, sort_keys=True) + '\n').encode())
        finally:
            os.close(fd)
        time.sleep(settings.get('sleep', 0))
        ok = job['attempts'] >= settings.get('failures', 0)
        return {'ok': ok, 'reason': '' if ok else 'configured failure', 'cost': {'units': 1}}
    if not name or ':' not in name:
        raise ReconError(f'executor {name!r}: missing executor; expected module:function')
    module, function = name.split(':', 1)
    executor = getattr(importlib.import_module(module), function)
    return executor(job)
