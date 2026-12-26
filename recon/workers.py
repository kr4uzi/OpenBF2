"""Command workers exchange bounded candidates with an engine-owned compare hook."""
from contextlib import contextmanager
import csv
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import select
import shutil
import signal
import stat
import string
import subprocess
import sys
import time
import tempfile
import threading
import uuid

from .config import ReconError, positive_seconds
from .lifetime import CommandInterrupted
from .util import atomic_json, digest
from .http_chat import HTTP_KEYS
from .usage import serialized

MAX_CANDIDATE_BYTES = 1024 * 1024
MAX_JOB_BYTES = 32 * 1024 * 1024
MAX_LOG_BYTES = 8 * 1024 * 1024
LOG_TRUNCATION_MARKER = b'\n[worker log truncated]\n'
PIPE_DRAIN_SECONDS = .25
GROUP_END_SECONDS = 1.0
MAX_LIMIT_BYTES = 1024 * 1024
MAX_FUNCTIONS = 1024
MAX_ATTEMPTS = 100
MAX_ENTRIES = 10000
# Cleanup has a separate safety envelope, including trees rejected by inspection.
MAX_TMP_CLEANUP_DEPTH = 512
MAX_PATTERN_BYTES = 1024
# Members of a JSON answer, and the two local bounds of a command text route.
JSON_KEYS = {'answer_key', 'error_key', 'tokens_keys'}
ROUTE_BOUNDS = dict(parallel=12, daily_requests=100000)
# The relative cost of a million input and output tokens of an entry without prices, for the measured yield of
# the bulk stage. Local only.
WEIGHT_KEYS = ('weight_input', 'weight_output')
MODEL_KEYS = {'kind', 'argv', 'time_limit', 'enabled', 'efforts', 'model', 'effort',
              'limit_pattern', 'tokens_pattern', 'transport', 'stdin', 'answer',
              'environment', *JSON_KEYS, *ROUTE_BOUNDS, *WEIGHT_KEYS} | HTTP_KEYS
MEMBER = r'[A-Za-z_][A-Za-z0-9_-]{0,63}'
MAX_MEMBERS = 16
MAX_VARIABLES = 64
TIER_KEYS = {'models', 'max_code_bytes', 'attempts', 'batch', 'sessions', 'tries', 'try_seconds'}


def plain(value, label):
    if not isinstance(value, str) or not re.fullmatch(r'[A-Za-z0-9_][A-Za-z0-9_.-]{0,127}', value):
        raise ReconError(f'{label}: expected a plain identifier')
    return value


def validate(models, tiers, local):
    if not isinstance(models, dict) or not isinstance(tiers, dict):
        raise ReconError('models and tiers: expected tables')
    local_models = local.get('models', {})
    if not isinstance(local_models, dict) or any(not isinstance(v, dict) for v in local_models.values()):
        raise ReconError('local models: expected tables')
    for name, model in models.items():
        key = 'models.'+plain(name, 'model name')
        if not isinstance(model, dict) or set(model) - MODEL_KEYS:
            raise ReconError(f'{key}: unknown keys or invalid model')
        kind = model.get('kind')
        if kind not in ('command', 'chat'):
            raise ReconError(f'{key}.kind: expected command or chat')
        if type(model.get('enabled')) is not bool:
            raise ReconError(f'{key}.enabled: expected bool')
        positive_seconds(model.get('time_limit'), key+'.time_limit')
        pattern = model.get('limit_pattern', '')
        if not isinstance(pattern, str) or len(pattern.encode()) > MAX_PATTERN_BYTES:
            raise ReconError(f'{key}.limit_pattern: expected bounded regular expression')
        try:
            re.compile(pattern)
        except re.error as error:
            raise ReconError(f'{key}.limit_pattern: {error}') from error
        tokens_pattern = model.get('tokens_pattern', '')
        if not isinstance(tokens_pattern, str) or len(tokens_pattern.encode()) > MAX_PATTERN_BYTES:
            raise ReconError(f'{key}.tokens_pattern: expected bounded regular expression')
        try:
            if 'tokens_pattern' in model and re.compile(tokens_pattern).groups != 1:
                raise ValueError('expected one capturing group')
        except (re.error, ValueError) as error:
            raise ReconError(f'{key}.tokens_pattern: {error}') from error
        transport = model.get('transport', 'http') if kind == 'chat' else 'command'
        if transport not in ('command', 'http'):
            raise ReconError(f'{key}.transport: expected command or http')
        if kind == 'command' and set(model) & ({'transport', 'stdin', 'answer'} | JSON_KEYS):
            raise ReconError(f'{key}: chat transport keys on command model')
        if transport == 'command':
            if set(model) & HTTP_KEYS:
                raise ReconError(f'{key}: chat keys on command model')
            if kind == 'chat' and (type(model.get('stdin')) is not bool or
                                   model.get('answer') not in ('file', 'stdout', 'json')):
                raise ReconError(f'{key}: chat command requires stdin boolean and answer file, stdout or json')
            if kind == 'chat':
                validate_answer(model, key)
            names = model.get('environment', [])
            if (not isinstance(names, list) or len(names) > MAX_VARIABLES or len(set(map(str, names))) != len(names) or
                    any(not isinstance(n, str) or not re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]{0,127}', n) or n == 'TMPDIR'
                        for n in names)):
                raise ReconError(f'{key}.environment: expected unique variable names; TMPDIR is always the run folder')
            argv = model.get('argv')
            if not isinstance(argv, list) or not argv or any(not isinstance(v, str) or '\0' in v for v in argv) or not argv[0]:
                raise ReconError(f'{key}.argv: expected non-empty string list')
            try:
                for arg in argv:
                    for _, field, spec, conversion in string.Formatter().parse(arg):
                        if field is not None and (field not in (('job', 'prompt', 'model', 'effort') if kind == 'command' else ('work', 'answer', 'request', 'model', 'effort')) or spec or conversion):
                            raise ValueError('unknown placeholder')
                    # Literal replacement tokens have no formatting syntax.
            except ValueError as error:
                raise ReconError(f'{key}.argv: unknown placeholder or malformed braces') from error
            efforts = model.get('efforts')
            if not isinstance(efforts, list) or not efforts or any(not isinstance(e, str) or not e for e in efforts) or len(set(efforts)) != len(efforts):
                raise ReconError(f'{key}.efforts: expected unique allowed effort strings')
        else:
            if set(model) & ({'argv', 'efforts', 'stdin', 'answer', 'environment'} | JSON_KEYS | set(ROUTE_BOUNDS)):
                raise ReconError(f'{key}: command keys on chat model')
            for field in ('protocol', 'endpoint', 'key'):
                if not isinstance(model.get(field), str) or not model[field]:
                    raise ReconError(f'{key}.{field}: required string')
            plain(model['key'], key+'.key')
            from .http_chat import validate as validate_http
            validate_http(model, local_models.get(name, {}), key)
        local_model = local.get('models', {}).get(name, {})
        if 'model' in model and (model['model'] != local_model.get('model') or not isinstance(model['model'], str) or not model['model'].strip()):
            raise ReconError(f'{key}.model: set a nonempty value in the local file only')
        if 'effort' in model and (model['effort'] != local_model.get('effort') or
                (transport == 'command' and model['effort'] not in model.get('efforts', []))):
            raise ReconError(f'{key}.effort: local value must be in efforts')
        for field, limit in ROUTE_BOUNDS.items():
            if field in model and (type(model[field]) is not int or not 1 <= model[field] <= limit or
                                   type(local_model.get(field)) is not int or model[field] != local_model[field]):
                raise ReconError(f'{key}.{field}: set an integer in 1..{limit} in the local file only')
        for field in WEIGHT_KEYS:
            if field in model and (type(model[field]) not in (int, float) or not 0 <= model[field] < float('inf')
                                   or field not in local_model or model[field] != local_model[field]):
                raise ReconError(f'{key}.{field}: set a number of at least 0 in the local file only')
    previous = 0
    unbounded = False
    for name, tier in tiers.items():
        key = 'tiers.'+plain(name, 'tier name')
        if not isinstance(tier, dict) or set(tier) - TIER_KEYS:
            raise ReconError(f'{key}: unknown keys or invalid tier')
        names = tier.get('models')
        if not isinstance(names, list) or not names or any(not isinstance(n, str) or n not in models or not models[n]['enabled'] for n in names) or len(set(names)) != len(names):
            raise ReconError(f'{key}.models: expected existing enabled models')
        names = tier.get('sessions')
        if 'sessions' in tier and (
                not isinstance(names, list) or not names or len(set(map(str, names))) != len(names) or
                any(not isinstance(n, str) or n not in models or not models[n]['enabled'] or
                    not bounded_session(models[n]) for n in names)):
            raise ReconError(f'{key}.sessions: expected existing enabled command models with an environment list, '
                             'parallel and daily_requests')
        if 'tries' in tier and (type(tier['tries']) is not int or not 1 <= tier['tries'] <= MAX_ATTEMPTS):
            raise ReconError(f'{key}.tries: expected integer in 1..{MAX_ATTEMPTS}')
        if 'try_seconds' in tier:
            positive_seconds(tier['try_seconds'], key+'.try_seconds')
        for field, limit in (('attempts', MAX_ATTEMPTS), ('batch', MAX_FUNCTIONS)):
            if type(tier.get(field)) is not int or not 1 <= tier[field] <= limit:
                raise ReconError(f'{key}.{field}: expected integer in 1..{limit}')
        if name == 'design':
            if 'max_code_bytes' in tier:
                raise ReconError(f'{key}: design has no size bound')
            continue
        bound = tier.get('max_code_bytes')
        if bound is None:
            if unbounded:
                raise ReconError(f'{key}: only one unbounded size tier')
            unbounded = True
        elif type(bound) is not int or not previous < bound <= 0xffffffff or unbounded:
            raise ReconError(f'{key}.max_code_bytes: bounds must ascend before the unbounded tier')
        else:
            previous = bound


def validate_answer(model, key):
    """A JSON answer names its members. The other answer forms have none."""
    if model['answer'] != 'json':
        if set(model) & JSON_KEYS:
            raise ReconError(f'{key}: answer_key, error_key and tokens_keys require answer json')
        return
    for field in ('answer_key', 'error_key'):
        if (field in model or field == 'answer_key') and (
                not isinstance(model.get(field), str) or not re.fullmatch(MEMBER, model[field])):
            raise ReconError(f'{key}.{field}: expected a member name')
    if model.get('error_key') == model['answer_key']:
        raise ReconError(f'{key}.error_key: expected a member other than the answer')
    if 'tokens_keys' in model:
        paths = model['tokens_keys']
        if (not isinstance(paths, list) or not 0 < len(paths) <= MAX_MEMBERS or len(set(map(str, paths))) != len(paths) or
                any(not isinstance(p, str) or not re.fullmatch(rf'{MEMBER}(?:\.{MEMBER}){{0,3}}', p) for p in paths)):
            raise ReconError(f'{key}.tokens_keys: expected unique member paths')
        if 'tokens_pattern' in model:
            raise ReconError(f'{key}: tokens_keys and tokens_pattern exclude each other')


def session_folder(root, local):
    """The folder of the folders of bulk sessions: `folder` of the local [sessions] table, outside the checkout, by
    default in the system's temporary folder."""
    section = local.get('sessions', {})
    if not isinstance(section, dict) or set(section)-{'folder'}:
        raise ReconError('sessions: expected the folder key only')
    value = section.get('folder')
    if value is None:
        path = Path(tempfile.gettempdir())/('recon-sessions-'+digest(str(root))[:12])
    elif not isinstance(value, str) or not os.path.isabs(value):
        raise ReconError('sessions.folder: expected an absolute path')
    else:
        path = Path(value)
    path, root = path.resolve(), Path(root).resolve()
    if path.is_relative_to(root) or root.is_relative_to(path):
        raise ReconError('sessions.folder: expected a folder outside the checkout')
    return path


def bounded_command(model):
    """A command text route that can take part in parallel work: its limit is recognised and both bounds are set."""
    return (model['kind'] == 'chat' and model.get('transport', 'http') == 'command' and
            bool(model.get('limit_pattern')) and all(field in model for field in ROUTE_BOUNDS))


def bounded_session(model):
    """A command which can serve bulk jobs as sessions: its environment is listed and both bounds are set."""
    return (model['kind'] == 'command' and isinstance(model.get('environment'), list) and
            all(field in model for field in ROUTE_BOUNDS))


def environment(settings, tmp):
    """The listed variables of this process, or all of them without a list. TMPDIR is the run's own folder."""
    names = settings.get('environment')
    values = os.environ if names is None else {name: os.environ[name] for name in names if name in os.environ}
    return dict(values, TMPDIR=str(tmp))


def tier_for(config, size):
    if type(size) is not int or size < 0:
        raise ReconError('function size: expected nonnegative integer')
    for name, tier in config.data.get('tiers', {}).items():
        if name != 'design' and size <= tier.get('max_code_bytes', 0xffffffff):
            return name
    raise ReconError('no size tier fits function')


def require_transport(config, name):
    """Enforce the local transport policy even on explicit trials and saved routes."""
    model = config.data['models'][name]
    if config.data.get('run', {}).get('http_only') and (
            model['kind'] != 'chat' or model.get('transport', 'http') != 'http'):
        raise ReconError(f'models.{name}: command workers forbidden by run.http_only')
    if hasattr(config, 'automatic_cancelled') and name not in config.automatic_models:
        raise ReconError(f'models.{name}: parallel workers require an approved HTTP route or a bounded command route')


def resolved(config, name, job, *, trial=False):
    models = config.data.get('models', {})
    if name not in models:
        raise ReconError(f'models.{name}: unknown model')
    require_transport(config, name)
    model = models[name]
    if not model['enabled'] and not trial:
        raise ReconError(f'models.{name}: disabled')
    if model['kind'] == 'chat' and model.get('transport', 'http') == 'http':
        if not config.local.get('models', {}).get(name, {}).get('model'):
            raise ReconError(f'models.{name}: missing local model value')
        from .http_chat import credentials
        credentials(config, model)
        return []
    values = config.local.get('models', {}).get(name, {})
    if not values.get('model'):
        raise ReconError(f'models.{name}: missing local model value')
    if values.get('effort') not in model['efforts']:
        raise ReconError(f'models.{name}: missing or invalid local effort')
    fields = dict(job=str(job), prompt='Read TASK.md and follow its job protocol.',
                  work=str(job), answer=str(job/'answer.txt'), request=str(job/'request.txt'),
                  model=values['model'], effort=values['effort'])
    # Whole legacy tokens or format fields; inserted values are never scanned again.
    return [values[arg.lower()] if arg in ('MODEL', 'EFFORT') else arg.format_map(fields)
            for arg in model['argv']]


def check(config, name=None):
    result = {}
    from .chat import request_leftovers
    try:
        leftovers = request_leftovers(config)
    except (ReconError, OSError) as error:
        leftovers = [str(error)]
    for current in [name] if name else config.data.get('models', {}):
        try:
            argv = resolved(config, current, config.root/'state/jobs/CHECK')
            executable = shutil.which(argv[0]) if argv else None
            result[current] = dict(argv=argv, exists=not argv or executable is not None, executable=executable)
        except ReconError as error:
            result[current] = dict(error=str(error), exists=False)
        if leftovers:
            reason = 'chat request leftover: '+', '.join(leftovers)
            if result[current].get('error'):
                reason = result[current]['error']+'; '+reason
            result[current].update(exists=False, error=reason)
    return result


def schedule_path(config):
    return config.root/'state/workers.json'


def scheduling(config):
    path = schedule_path(config)
    if not path.exists():
        return {'pauses': {}, 'cursors': {}}
    try:
        return json.loads(path.read_text())
    except (ValueError, OSError) as error:
        raise ReconError(f'worker scheduling state: {error}') from error


def takes(config, name, reserve=None):
    """Whether an entry takes a request now. Every stage reads the order of a tier's entries by this rule.

    An entry takes one while it is neither paused nor at its daily bound of requests. With reserve, the bound of the
    smallest request which the entry would send (usage.request_bound), its key must also fund that request:
    usage.budget_reason gives no reason with it as the reserve. A reserve of 0 asks what a request without a held
    bound asks. An entry without a guarded key funds every request below its daily bound.
    """
    from . import usage
    if scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
        return False
    if reserve is None:
        return not usage.bound_reason(config, name)
    # For an entry without a guarded key the spending check is the check of its daily bound.
    if usage.guarded(config, config.data['models'][name].get('key')) and usage.bound_reason(config, name):
        return False
    return not (usage.budget_reason(config, name, reserve=reserve) if reserve else usage.budget_reason(config, name))


def worker_status(config):
    data = scheduling(config)
    from .usage import summary, spending
    return dict(models=check(config), tiers=config.data.get('tiers', {}), routing=routing(config),
                pauses=data['pauses'], usage=summary(config), spending=spending(config))


def routing(config):
    from .usage import require_budget
    routes = {}
    for name, tier in config.data.get('tiers', {}).items():
        routes[name] = []
        for key in tier['models']:
            model = config.data['models'][key]
            row = dict(entry=key, kind=model['kind'], model=model.get('model'), effort=model.get('effort'),
                       transport=model.get('transport', 'http' if model['kind'] == 'chat' else 'command'),
                       attempts=tier['attempts'])
            try:
                require_budget(config, key)
                check_row = check(config, key)[key]
                if not check_row['exists']:
                    raise ReconError(check_row.get('error', 'command unavailable'))
            except ReconError as error:
                row['blocked'] = str(error)
            routes[name].append(row)
    return routes


@serialized
def choose(config, tier):
    settings = config.data.get('tiers', {}).get(tier)
    if settings is None:
        raise ReconError(f'tiers.{tier}: unknown tier')
    data = scheduling(config)
    names = settings['models']
    cursor = data['cursors'].get(tier, 0)
    for offset in range(len(names)):
        index = (cursor + offset) % len(names)
        name = names[index]
        if data['pauses'].get(name, {}).get('until', 0) <= time.time():
            data['cursors'][tier] = (index + 1) % len(names)
            atomic_json(schedule_path(config), data)
            return name
    raise ReconError(f'tiers.{tier}: all models paused')


@serialized
def pause(config, name, retry_after=None, *, started=None):
    """Lengthen the wait once per limit: requests started before the last pause was set met the same one,
    also when they report it after that pause ran out."""
    data = scheduling(config)
    previous = data['pauses'].get(name, {})
    now = time.time()
    if started is not None and previous and previous['until']-previous['seconds'] >= started:
        return
    count = previous.get('count', 0) + 1
    wait = min(86400, 60 * 2 ** min(count-1, 11))
    if retry_after is not None:
        wait = min(86400, max(wait, retry_after))
    wait = max(wait, previous.get('until', 0)-now)
    data['pauses'][name] = dict(count=count, until=now+wait, seconds=wait)
    atomic_json(schedule_path(config), data)


@serialized
def clear_pause(config, name):
    """Never clear an unexpired limit received by a concurrent request."""
    data = scheduling(config)
    pause = data['pauses'].get(name)
    if not pause or pause['until'] <= time.time():
        data['pauses'].pop(name, None)
        atomic_json(schedule_path(config), data)


def job_path(config, folder):
    path = Path(folder)
    if not path.is_absolute():
        path = config.root/path
    base = config.root/'state/jobs'
    if path.parent != base or not re.fullmatch(r'[A-Za-z0-9_-]{1,128}', path.name):
        raise ReconError('worker job: expected a direct folder under state/jobs')
    for part in (config.root/'state', base, path):
        if part.is_symlink():
            raise ReconError('worker job: links are forbidden')
    return path


def worker_interpreter(config):
    settings = config.data.get('worker', {})
    if not isinstance(settings, dict) or set(settings) - {'interpreter'}:
        raise ReconError('worker: expected interpreter setting only')
    value = settings.get('interpreter', 'python3')
    if not isinstance(value, str) or not value or any(c.isspace() or c == '\0' for c in value):
        raise ReconError('worker.interpreter: expected one executable name or path')
    return value


WORKER_RULES = '''# Reconstruction worker

Read nothing outside this folder. You receive a packet for one function and return one function body.
Header changes are requests, not edits: say which declaration you need and why.
Write a candidate, submit with ./try.sh, read the differing lines, and repeat within the attempt limit.
Return the best attempt and its reported percentage. Write C++98 or C89.
No inline assembler, pragmas, attributes, or compiler conditionals.
Platform or dedicated-server conditionals are allowed only where originals differ in behaviour or calls.
'''


TRY_SCRIPT = r'''import os, pathlib, sys, time, re, stat, uuid

def main():
    job = pathlib.Path(__file__).absolute().parent
    if len(sys.argv) != 3:
        raise ValueError('usage: try.sh FUNCTION SOURCE')
    function, source = sys.argv[1:]
    metadata = __import__('json').loads((job/'job.json').read_bytes())
    if function not in metadata['functions']:
        raise ValueError('unknown function')
    source = pathlib.Path(source).absolute()
    source.relative_to(job)
    if '..' in source.parts: raise ValueError('source escapes job')
    for part in (source, *source.parents):
        if part == job.parent: break
        if part.is_symlink(): raise ValueError('links forbidden')
    fd = os.open(source, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, 'rb') as stream:
        info = os.fstat(stream.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
            raise ValueError('regular candidate without links required')
        data = stream.read(1024*1024+1)
    if len(data) > 1024*1024: raise ValueError('candidate too large')
    base = job/'try'/function
    for path in (job/'try', base):
        if path.is_symlink(): raise ValueError('links forbidden')
    submitted = re.fullmatch(r'try/([^/]+)/([1-9][0-9]*)/candidate.cpp', source.relative_to(job).as_posix())
    if submitted:
        if submitted[1] != function: raise ValueError('candidate belongs to another function')
        folder = source.parent
    else:
        base.mkdir(parents=True, exist_ok=True)
        for number in range(1, metadata['attempts']+1):
            folder = base/str(number)
            if folder.is_symlink(): raise ValueError('links forbidden')
            folder.mkdir(exist_ok=True)
            if (folder/'candidate.cpp').exists(): continue
            temporary = folder/('.candidate-'+uuid.uuid4().hex)
            try:
                fd = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600)
                with os.fdopen(fd, 'wb') as stream:
                    stream.write(data)
                    stream.flush()
                    os.fsync(stream.fileno())
                try:
                    os.link(temporary, folder/'candidate.cpp', follow_symlinks=False)
                except FileExistsError:
                    continue
            finally:
                temporary.unlink(missing_ok=True)
            break
        else:
            raise ValueError('attempt limit exceeded')
    result = folder/'result.txt'
    deadline = time.monotonic()+86400
    while not result.exists():
        if time.monotonic() > deadline: raise ValueError('result wait expired')
        time.sleep(.05)
    fd = os.open(result, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, 'rb') as stream:
        info = os.fstat(stream.fileno())
        # The engine publishes by link followed by unlink. A fast reader can
        # briefly see the engine's second name before the unlink.
        for _ in range(10):
            if info.st_nlink != 2:
                break
            time.sleep(.01)
            info = os.fstat(stream.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
            raise ValueError('regular result without links required')
        data = stream.read(1024*1024+1)
    if len(data) > 1024*1024: raise ValueError('result too large')
    print(data.decode('utf-8'))

try:
    main()
except (Exception, KeyboardInterrupt) as error:
    sys.exit('try.sh: '+str(error).replace('\n', ' '))
'''


def create_job(config, tier, functions, *, identifier=None, trial=False, shared_context="", real_packets=False,
               task=None, packet_text=None, handoff=''):
    from .chat import bounded_text
    bounded_text(shared_context, config.data["chat"]["context_bytes"], "shared context")
    settings = config.data.get('tiers', {}).get(tier)
    if settings is None:
        raise ReconError(f'tiers.{tier}: unknown tier')
    if not functions or len(functions) > settings['batch'] or len(set(functions)) != len(functions):
        raise ReconError('worker job: functions must fit tier batch and be unique')
    for function in functions:
        plain(function, 'function')
    from . import packets
    if task:
        if len(functions) != 1 or not packet_text:
            raise ReconError('comparison requires one indexed packet')
        prepared = {functions[0]: dict(text=bounded_text(packet_text, config.data['chat']['packet_bytes'], 'packet'))}
    else:
        prepared = {function: packets.find(config, function) if not trial or real_packets else None
                    for function in functions}
    folder = job_path(config, config.root/'state/jobs'/(identifier or uuid.uuid4().hex))
    folder.mkdir(parents=True)
    (folder/'AGENTS.md').write_text(WORKER_RULES, encoding='utf-8')
    (folder/'try').mkdir()
    (folder/'work').mkdir()
    (folder/'work/tmp').mkdir()
    for function in functions:
        packet = folder/'packet'/function
        packet.mkdir(parents=True)
        content = prepared[function]
        (packet/('packet.md' if content else 'placeholder.md')).write_text(
            content['text'] if content else 'Function packet is not built yet.\n', encoding='utf-8')
    (folder/'TASK.md').write_text(
        'Read nothing outside this folder. Read AGENTS.md here for worker rules.\n'
        + ('The packet is a placeholder on purpose; submit a small dummy body for a trial job.\n'
           if not any(prepared.values()) else 'Read the function packet; its analysis and reference hints require comparison.\n') +
        'Return function bodies only, C++98 or C89. No assembler, pragmas, attributes or compiler conditionals.\n'
        'Header changes are requests, never edits. Only platform or dedicated-server behaviour may use conditionals.\n'
        'Keep drafts in work/; write the final report in answer.md. The engine alone compares.\n'
        'Submit with ./try.sh FUNCTION SOURCE; it chooses the next attempt, waits, and prints the result.\n'
        f'Example: ./try.sh {functions[0]} work/candidate.cpp\n'
        f'Tier: {tier}. Attempts per function: {settings["attempts"]}. Functions: {", ".join(functions)}.\n'
        'Read each result; repeat within the limit. Return the best attempt and its reported percentage in answer.md.\n'
        + ('Submit one braced body. For a header request start answer.md with HEADER REQUEST followed by the declaration and reason.\n'
           + shared_context+'\n'+handoff if task else ''), encoding='utf-8')
    script = folder/'try.sh'
    script.write_text('#!/usr/bin/env '+worker_interpreter(config)+'\n'+TRY_SCRIPT, encoding='utf-8')
    script.chmod(0o700)
    protected = {}
    for file in folder.rglob('*'):
        if file.is_file():
            protected[file.relative_to(folder).as_posix()] = hashlib.sha256(file.read_bytes()).hexdigest()
    save_job(folder, dict(tier=tier, functions=list(functions), attempts=settings['attempts'], protected=protected,
        status='pending', runs=[], results={}, trial=trial, shared_context=shared_context,
        **(dict(task=task, handoff=handoff) if task else {})))
    return folder


def bounded_read(path, limit):
    try:
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
        with os.fdopen(fd, 'rb') as stream:
            info = os.fstat(stream.fileno())
            if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
                raise ReconError(f'worker path: expected unlinked regular file: {path.name}')
            value = stream.read(limit+1)
            if len(value) > limit:
                raise ReconError(f'worker path: size limit exceeded: {path.name}')
            return value
    except OSError as error:
        raise ReconError(f'worker path {path.name}: {error}') from error


@contextmanager
def job_directory(folder, directory, *, restore_permissions=False):
    """Hold each directory without following worker-controlled links."""
    parts = directory.relative_to(folder).parts
    if '..' in parts:
        raise ReconError('worker path escapes job')
    fd = None
    def open_directory(path, parent=None):
        if restore_permissions:
            info = os.stat(path, dir_fd=parent, follow_symlinks=False)
            if stat.S_ISDIR(info.st_mode) and info.st_uid == os.geteuid():
                try:
                    os.chmod(path, stat.S_IMODE(info.st_mode) | 0o700, dir_fd=parent, follow_symlinks=False)
                except (NotImplementedError, ValueError) as error:
                    raise ReconError('worker path: cannot restore directory permissions') from error
        return os.open(path, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=parent)
    try:
        fd = open_directory(folder)
        for part in parts:
            child = open_directory(part, fd)
            os.close(fd)
            fd = child
        yield fd
    except OSError as error:
        raise ReconError(f'worker path: unsafe directory: {error}') from error
    finally:
        if fd is not None:
            os.close(fd)


def job_read(folder, path, limit):
    with job_directory(folder, path.parent) as directory:
        try:
            fd = os.open(path.name, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=directory)
            with os.fdopen(fd, 'rb') as stream:
                info = os.fstat(stream.fileno())
                if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
                    raise ReconError('worker path: expected regular file without hard links')
                data = stream.read(limit+1)
                if len(data) > limit:
                    raise ReconError('worker path: size limit exceeded')
                return data
        except OSError as error:
            raise ReconError(f'worker path: {path.name}: {error}') from error


def publish_result(folder, path, verdict):
    publish_bytes(folder, path, verdict.encode(), 'result')


def publish_bytes(folder, path, content, kind):
    with job_directory(folder, path.parent) as directory:
        temporary = '.'+kind+'-'+uuid.uuid4().hex
        try:
            fd = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600, dir_fd=directory)
            with os.fdopen(fd, 'wb') as stream:
                stream.write(content)
                stream.flush()
                os.fsync(stream.fileno())
            # Publish complete bytes atomically, refusing a worker-created result.
            os.link(temporary, path.name, src_dir_fd=directory, dst_dir_fd=directory, follow_symlinks=False)
            os.unlink(temporary, dir_fd=directory)
            os.fsync(directory)
        except OSError as error:
            raise ReconError(f'worker path: cannot publish {kind}: {error}') from error
        finally:
            try:
                os.unlink(temporary, dir_fd=directory)
            except FileNotFoundError:
                pass


def recover_results(folder, metadata):
    for key, result in metadata['results'].items():
        directory = folder/'try'/key
        content = job_read(folder, directory/'candidate.cpp', MAX_CANDIDATE_BYTES)
        if hashlib.sha256(content).hexdigest() != result['sha256']:
            raise ReconError('worker changed an evaluated candidate')
        path = directory/'result.txt'
        if not path.exists():
            publish_result(folder, path, result['verdict'])


def manifest_path(folder):
    path = folder.parent.parent/'manifests'/(folder.name+'.json')
    if path.parent.is_symlink():
        raise ReconError('worker manifest: links forbidden')
    return path


@serialized
def save_job(folder, metadata):
    atomic_json(manifest_path(folder), metadata)
    try:
        atomic_json(folder/'job.json', metadata)
    except OSError as error:
        if metadata['runs']:
            metadata['runs'][-1]['job_copy_note'] = ('worker job.json copy: '+str(error)).replace('\n', ' ')
            atomic_json(manifest_path(folder), metadata)


@serialized
def read_job(folder):
    path = manifest_path(folder)
    if not path.exists():
        raise ReconError('worker job: missing engine manifest; create a new job')
    try:
        data = json.loads(bounded_read(path, MAX_JOB_BYTES))
        if (not isinstance(data, dict) or set(data) - {'tier', 'functions', 'protected', 'status', 'runs', 'results', 'trial', 'attempts', 'shared_context', 'chat_pending', 'agent_pending', 'answer_head', 'reason', 'trial_model', 'task', 'handoff'} or
                not {'tier', 'functions', 'protected', 'status', 'runs', 'results'} <= set(data) or
                type(data.get('trial', False)) is not bool or
                type(data.get('attempts')) is not int or not 1 <= data['attempts'] <= MAX_ATTEMPTS or
                not isinstance(data['functions'], list) or not data['functions'] or
                len(data['functions']) > MAX_FUNCTIONS or len(set(data['functions'])) != len(data['functions']) or
                not isinstance(data['protected'], dict) or not isinstance(data['results'], dict) or
                not isinstance(data['runs'], list)):
            raise ValueError('invalid manifest fields')
        if not isinstance(data.get('shared_context', ''), str):
            raise ValueError('invalid shared context')
        if not isinstance(data.get('reason', ''), str):
            raise ValueError('invalid failure reason')
        head = data.get('answer_head', '')
        if not isinstance(head, str) or len(head.encode()) > 8192:
            raise ValueError('invalid answer head')
        if 'trial_model' in data:
            if not data.get('trial', False):
                raise ValueError('trial model on real job')
            plain(data['trial_model'], 'trial model')
        for function in data['functions']:
            plain(function, 'job function')
        plain(data['tier'], 'job tier')
        for relative, fingerprint in data['protected'].items():
            parts = Path(relative).parts
            if (not parts or Path(relative).is_absolute() or '..' in parts or
                    relative not in ('TASK.md', 'try.sh', 'AGENTS.md') and
                    not (len(parts) == 3 and parts[0] == 'packet' and parts[1] in data['functions'] and parts[2] in ('placeholder.md', 'packet.md')) or
                    not isinstance(fingerprint, str) or not re.fullmatch('[0-9a-f]{64}', fingerprint)):
                raise ValueError('invalid protected path or hash')
        expected = {'TASK.md', 'try.sh', 'AGENTS.md'}
        for function in data['functions']:
            choices = {'packet/'+function+'/'+name for name in ('placeholder.md', 'packet.md')}
            actual = choices.intersection(data['protected'])
            if len(actual) != 1:
                raise ValueError('incomplete or duplicate function packet')
            expected.update(actual)
        if set(data['protected']) != expected:
            raise ValueError('incomplete protected paths')
        for key, result in data['results'].items():
            function, number = key.split('/')
            if (function not in data['functions'] or number not in {str(n) for n in range(1, MAX_ATTEMPTS+1)} or
                    set(result) - {'sha256', 'verdict', 'row_pending', 'row', 'evidence'} or not {'sha256', 'verdict'} <= set(result) or not re.fullmatch('[0-9a-f]{64}', result['sha256']) or
                    not isinstance(result['verdict'], str)):
                raise ValueError('invalid result')
            if 'row_pending' in result:
                row = result.get('row')
                if (type(result['row_pending']) is not bool or not isinstance(row, dict) or
                        set(row) != {'model', 'seconds', 'time'} or
                        not isinstance(row['model'], str) or
                        any(type(row[k]) not in (int, float) or not 0 <= row[k] < 1e15 for k in ('seconds', 'time'))):
                    raise ValueError('invalid pending row')
        return data
    except (ValueError, TypeError, KeyError, AttributeError) as error:
        raise ReconError('worker job: invalid manifest') from error


_compare_paths = set()
_compare_lock = threading.Lock()


@contextmanager
def compare_area(config):
    base = config.root/'state/compare'
    if base.is_symlink():
        raise ReconError('worker compare: links forbidden')
    base.mkdir(parents=True, exist_ok=True)
    with _compare_lock:
        _clean_compare_temporaries(config)
        path = Path(tempfile.mkdtemp(prefix='recon-compare-', dir=base))
        _compare_paths.add(path)
    try:
        yield path
    finally:
        with _compare_lock:
            _compare_paths.discard(path)
            shutil.rmtree(path)


def compare_snapshot(config, compare, function, content, area=None):
    if area is None:
        with compare_area(config) as area:
            return compare_snapshot(config, compare, function, content, area)
    candidate = area/'candidate.cpp'
    candidate.write_bytes(content)
    verdict = compare(function, candidate)
    try:
        unchanged = bounded_read(candidate, MAX_CANDIDATE_BYTES) == content
    except ReconError:
        unchanged = False
    if not unchanged:
        raise ReconError('worker changed compare snapshot during comparison')
    return verdict


def clean_compare_temporaries(config):
    with _compare_lock:
        _clean_compare_temporaries(config)


def _clean_compare_temporaries(config):
    base = config.root/'state/compare'
    if base.is_symlink():
        raise ReconError('worker compare: links forbidden')
    if base.exists():
        for path in base.iterdir():
            if path in _compare_paths:
                continue
            if path.is_dir() and not path.is_symlink():
                shutil.rmtree(path)
            else:
                path.unlink()


class CommandLog:
    """Drain output independently of comparison, keeping a bounded job log."""

    def __init__(self, folder):
        fd = os.open(folder/'log.txt', os.O_WRONLY | os.O_CREAT | os.O_APPEND | os.O_NOFOLLOW | os.O_NONBLOCK, 0o600)
        info = os.fstat(fd)
        if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
            os.close(fd)
            raise ReconError('worker log: expected regular file without hard links')
        self.log = os.fdopen(fd, 'ab', buffering=0)
        self.size = self.log.seek(0, os.SEEK_END)
        self.kept = bytearray()
        self.token_tail = bytearray()
        self.truncated = False
        self.error = None
        self.eof = False
        self.stop = threading.Event()
        self.thread = None

    def start(self, pipe, stderr=None, *, stdout_limit=0):
        self.stdout_data = bytearray()
        self.stdout_limit = stdout_limit
        self.thread = threading.Thread(target=self.drain, args=(pipe, stderr), daemon=True)
        self.thread.start()

    def drain(self, pipe, stderr=None):
        pipes = [p for p in (pipe, stderr) if p is not None]
        try:
            primary = pipe.fileno()
            active = {p.fileno(): p for p in pipes}
            for fd in active:
                os.set_blocking(fd, False)
            deadline = None
            while active:
                if self.stop.is_set() and deadline is None:
                    deadline = time.monotonic() + PIPE_DRAIN_SECONDS
                if deadline is not None and time.monotonic() >= deadline:
                    break
                for fd in select.select(list(active), [], [], .02)[0]:
                    try:
                        data = os.read(fd, 65536)
                    except BlockingIOError:
                        continue
                    if not data:
                        active.pop(fd).close()
                        continue
                    if fd == primary and self.stdout_limit:
                        self.stdout_data.extend(data[:max(0, self.stdout_limit+1-len(self.stdout_data))])
                    kept = data[:max(0, MAX_LOG_BYTES-self.size)]
                    self.log.write(kept)
                    self.kept.extend(data)
                    if len(self.kept) > MAX_LIMIT_BYTES:
                        del self.kept[:-MAX_LIMIT_BYTES]
                    # Stdout belongs to the answer when it has a separate bound.
                    if fd != primary or not self.stdout_limit:
                        self.token_tail.extend(data)
                        if len(self.token_tail) > MAX_LIMIT_BYTES:
                            del self.token_tail[:-MAX_LIMIT_BYTES]
                    self.size += len(kept)
                    if len(data) > len(kept):
                        self.truncated = True
                        if self.size == MAX_LOG_BYTES:
                            self.log.write(LOG_TRUNCATION_MARKER)
                            self.size += len(LOG_TRUNCATION_MARKER)
            self.eof = not active
        except BaseException as error:
            self.error = error
        finally:
            for p in pipes:
                p.close()

    def finish(self):
        self.stop.set()
        if self.thread is not None:
            self.thread.join()
        self.log.close()


def job_walk(folder, tmp_entries, tmp_depth):
    """Iterative traversal: bound temporary names before descending further."""
    pending = [folder]
    temporary_count = 0
    while pending:
        directory = pending.pop()
        dirs, files = [], []
        try:
            with os.scandir(directory) as scan:
                for entry in scan:
                    parts = Path(entry.path).relative_to(folder).parts
                    if parts[:2] == ('work', 'tmp') and len(parts) > 2:
                        temporary_count += 1
                        if temporary_count > tmp_entries:
                            raise ReconError('worker temporary entry limit exceeded')
                        if len(parts)-2 > tmp_depth:
                            raise ReconError('worker temporary depth limit exceeded')
                    (dirs if entry.is_dir(follow_symlinks=False) else files).append(entry.name)
                    if len(dirs)+len(files) > MAX_ENTRIES+tmp_entries:
                        raise ReconError('worker path: entry limit exceeded')
        except FileNotFoundError:
            continue
        except OSError as error:
            raise ReconError(f'worker path: cannot inspect directory: {error}') from error
        yield directory, dirs, files
        pending.extend(Path(directory)/name for name in dirs)


def inspect_job(folder, metadata, attempts, *, tmp_entries=20000, tmp_depth=64):
    """Reject unexpected paths before reading any worker-owned bytes."""
    total = entries = 0
    candidates = []
    protected = metadata['protected']
    functions = set(metadata['functions'])
    for directory, dirs, files in job_walk(folder, tmp_entries, tmp_depth):
        for name in dirs + files:
            path = Path(directory)/name
            relative = path.relative_to(folder).as_posix()
            try:
                info = path.lstat()
            except FileNotFoundError:
                if name in dirs:
                    dirs.remove(name)
                continue
            except OSError as error:
                raise ReconError(f'worker path: cannot inspect entry: {error}') from error
            if relative.startswith('work/tmp/'):
                total += info.st_size if not stat.S_ISDIR(info.st_mode) else 0
                if total > MAX_JOB_BYTES:
                    raise ReconError('worker job: total size limit exceeded')
                continue
            entries += 1
            if entries > MAX_ENTRIES or stat.S_ISLNK(info.st_mode):
                raise ReconError('worker path: link or entry limit violation')
            parts = path.relative_to(folder).parts
            if stat.S_ISDIR(info.st_mode):
                allowed = parts[0] == 'work' or relative in ('job.json', 'packet', 'try') or relative.startswith('packet/') and any(k.startswith(relative+'/') for k in protected)
                allowed |= parts[0] == 'try' and len(parts) in (2, 3) and parts[1] in functions and (len(parts) == 2 or parts[2] in {str(n) for n in range(1, attempts+1)})
                if not allowed:
                    raise ReconError(f'worker path outside protocol: {relative}')
                continue
            submission = (len(parts) == 4 and parts[0] == 'try' and parts[1] in functions and
                          parts[2] in {str(n) for n in range(1, attempts+1)})
            temporary_candidate = submission and re.fullmatch(r'\.candidate-[0-9a-f]{32}', parts[3])
            pending = False
            if stat.S_ISREG(info.st_mode) and info.st_nlink == 2 and submission and (temporary_candidate or parts[3] == 'candidate.cpp'):
                # Only the exact temporary/final publication pair is allowed.
                try:
                    peers = [path.with_name('candidate.cpp')] if temporary_candidate else list(path.parent.glob('.candidate-*'))
                    for peer in peers:
                        if peer == path or not (peer.name == 'candidate.cpp' or re.fullmatch(r'\.candidate-[0-9a-f]{32}', peer.name)):
                            continue
                        other = peer.lstat()
                        if stat.S_ISREG(other.st_mode) and (other.st_dev, other.st_ino) == (info.st_dev, info.st_ino):
                            pending = True
                            break
                    if not pending:
                        info = path.lstat()  # The temporary may just have been removed.
                except FileNotFoundError:
                    continue
                except OSError as error:
                    raise ReconError(f'worker path: cannot inspect publication: {error}') from error
            if not stat.S_ISREG(info.st_mode) or (info.st_nlink != 1 and not pending):
                raise ReconError(f'worker path: regular file required: {relative}')
            total += info.st_size
            if total > MAX_JOB_BYTES:
                raise ReconError('worker job: total size limit exceeded')
            if relative in protected:
                value = job_read(folder, path, MAX_CANDIDATE_BYTES)
                if hashlib.sha256(value).hexdigest() != protected[relative]:
                    raise ReconError(f'worker changed protected packet: {relative}')
            elif relative in ('job.json', 'log.txt', 'answer.md'):
                if info.st_size > ({'log.txt': MAX_LOG_BYTES + len(LOG_TRUNCATION_MARKER), 'job.json': MAX_JOB_BYTES}.get(relative, MAX_CANDIDATE_BYTES)):
                    raise ReconError(f'worker path: size limit exceeded: {relative}')
            elif parts[0] == 'work':
                if info.st_size > MAX_CANDIDATE_BYTES:
                    raise ReconError('worker path: draft size limit exceeded')
            elif temporary_candidate:
                if info.st_size > MAX_CANDIDATE_BYTES:
                    raise ReconError('worker path: candidate size limit exceeded')
            elif len(parts) == 4 and parts[0] == 'try' and parts[1] in functions and parts[2] in {str(n) for n in range(1, attempts+1)} and parts[3] in ('candidate.cpp', 'result.txt'):
                if info.st_size > MAX_CANDIDATE_BYTES:
                    raise ReconError(f'worker path: candidate/result size limit: {relative}')
                if parts[3] == 'result.txt' and '/'.join(parts[1:3]) not in metadata['results']:
                    raise ReconError('worker supplied its own result')
                if parts[3] == 'candidate.cpp' and not pending:
                    candidates.append((parts[1], int(parts[2]), path))
            else:
                raise ReconError(f'worker path outside try/: {relative}')
    for key, result in metadata['results'].items():
        result_path = folder/'try'/key/'result.txt'
        if job_read(folder, result_path, MAX_CANDIDATE_BYTES) != result['verdict'].encode():
            raise ReconError('worker changed engine result')
    for relative in protected:
        if not (folder/relative).is_file():
            raise ReconError(f'worker removed protected packet: {relative}')
    return sorted(candidates)


def group_exists(pid):
    try:
        os.killpg(pid, 0)
        return True
    except ProcessLookupError:
        return False
    except PermissionError:
        return True


def end_group(proc):
    leader_exited = False
    for signum in (signal.SIGTERM, signal.SIGKILL):
        try:
            os.killpg(proc.pid, signum)
        except (PermissionError, ProcessLookupError):
            # Reap an exiting leader even when the host denies group signalling.
            pass
        try:
            proc.wait(timeout=.15)
            leader_exited = True
        except subprocess.TimeoutExpired:
            pass
    deadline = time.monotonic() + GROUP_END_SECONDS
    while group_exists(proc.pid):
        if time.monotonic() >= deadline:
            return 'worker group still has members after shutdown wait'
        time.sleep(.02)
    if not leader_exited:
        return 'worker group leader did not exit after shutdown'


def append_attempt(config, function, tier, model, attempts, verdict, seconds, *, trial=False, timestamp=None, identity=''):
    path = config.root/'state/attempts.csv'
    columns = ('time', 'function', 'tier', 'model', 'attempts', 'verdict', 'seconds', 'trial', 'job_attempt')
    row = list(map(str, (time.time() if timestamp is None else timestamp, function, tier, model,
                        attempts, verdict, round(seconds, 6), str(trial).lower(), identity)))
    with path.with_suffix('.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        rows = []
        if path.exists():
            with path.open(encoding='utf-8', newline='') as source:
                reader = csv.reader(source)
                header = next(reader, None)
                if header not in (list(columns), list(columns[:-1]), list(columns[:-2])):
                    raise ReconError('worker attempts: invalid CSV header')
                for r in reader:
                    if len(r) != len(header):
                        raise ReconError('worker attempts: invalid CSV row')
                    if header == list(columns[:-2]):
                        r += ['false', '']
                    elif header == list(columns[:-1]):
                        r += ['']
                    rows.append(r)
        # Job/attempt identities make replay after append-before-clear idempotent.
        if identity:
            found = [r for r in rows if r[-1] == identity]
            if found:
                if found != [row]:
                    raise ReconError('worker attempts: conflicting replay row')
                return
        temporary = None
        try:
            with tempfile.NamedTemporaryFile(mode='w', encoding='utf-8', newline='', dir=path.parent, delete=False) as stream:
                temporary = Path(stream.name)
                writer = csv.writer(stream, lineterminator='\n')
                writer.writerow(columns)
                writer.writerows(rows)
                writer.writerow(row)
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(temporary, path)
        finally:
            if temporary is not None:
                temporary.unlink(missing_ok=True)


def flush_rows(config, folder, metadata):
    for key, result in metadata['results'].items():
        if result.get('row_pending'):
            row = result['row']
            append_attempt(config, key.split('/')[0], metadata['tier'], row['model'], int(key.split('/')[1]),
                           result['verdict'], row['seconds'], trial=metadata.get('trial', False), timestamp=row['time'],
                           identity=folder.name+'/'+key)
            result['row_pending'] = False
            save_job(folder, metadata)


def is_exact(verdict):
    return re.match(r'^(?:100(?:\.0+)?%\s+)?exact(?:\s|$)', verdict) is not None


def evaluate(config, folder, metadata, model, function, number, content, compare, seconds, area, *, missing=False, create=False):
    key = f'{function}/{number}'
    if key in metadata['results']:
        return
    candidate = folder/'try'/key/'candidate.cpp'
    if create:
        with job_directory(folder, folder/'try') as directory:
            try:
                os.mkdir(function, dir_fd=directory)
            except FileExistsError:
                pass
        with job_directory(folder, folder/'try'/function) as directory:
            try:
                os.mkdir(str(number), dir_fd=directory)
            except FileExistsError:
                pass
        if not candidate.exists():
            publish_bytes(folder, candidate, content, 'candidate')
    if job_read(folder, candidate, MAX_CANDIDATE_BYTES) != content:
        raise ReconError('worker changed candidate before comparison')
    if metadata.get('task') and not create:
        pending = dict(key=key, sha256=hashlib.sha256(content).hexdigest())
        if metadata.get('agent_pending', pending) != pending:
            raise ReconError('changed pending agent submission')
        metadata['agent_pending'] = pending
        save_job(folder, metadata)
    verdict = ('no candidate in answer\n' if missing else
               compare_snapshot(config, compare, function, content, area) if compare else
               'unverified: protocol trial without a comparison\n')
    evidence = None
    if metadata.get('task') and not missing:
        evidence = verdict
        verdict = (f"{evidence['percentage']:.2f}% {evidence['state']}\n"
                   + evidence['diagnostics']+'\n')
        if guide := getattr(compare, 'instruction_guide', None):
            verdict += guide.feedback(evidence)
    if not isinstance(verdict, str) or len(verdict.encode()) > MAX_CANDIDATE_BYTES:
        raise ReconError('compare hook: expected bounded verdict text')
    if job_read(folder, candidate, MAX_CANDIDATE_BYTES) != content:
        raise ReconError('worker changed candidate during comparison')
    metadata['results'][key] = dict(sha256=hashlib.sha256(content).hexdigest(), verdict=verdict, row_pending=True,
                                   row=dict(model=model, seconds=seconds, time=time.time()))
    if evidence is not None:
        metadata['results'][key]['evidence'] = evidence
    metadata.pop('agent_pending', None)
    save_job(folder, metadata)
    flush_rows(config, folder, metadata)
    publish_result(folder, candidate.parent/'result.txt', verdict)


def open_functions(metadata):
    return [f for f in metadata['functions']
            if not any(k.split('/')[0] == f and is_exact(v['verdict']) for k, v in metadata['results'].items())
            and sum(k.split('/')[0] == f for k in metadata['results']) < metadata['attempts']]


def validate_run(config, tier, model, folder):
    metadata = read_job(folder)
    settings = config.data.get('tiers', {}).get(tier)
    trial_model = metadata.get('trial', False) and metadata.get('trial_model') == model
    if settings is None or (model not in settings['models'] and not trial_model):
        raise ReconError('worker run: model is not enabled in tier')
    if metadata['tier'] != tier:
        raise ReconError('worker run: job tier differs')
    if metadata['status'] == 'escaped':
        raise ReconError('worker run: escaped job cannot be continued; create a new job')
    if metadata['attempts'] != settings['attempts']:
        raise ReconError('worker run: job attempt limit differs')
    if len(metadata['functions']) > settings['batch']:
        raise ReconError('worker run: job exceeds batch')
    if metadata.get('chat_pending'):
        if hasattr(config, 'automatic_cancelled'):
            require_transport(config, model)
        return metadata, []
    if metadata.get('task') and isinstance(metadata['task'], dict):
        if metadata['task'].get('adapter') != digest(config.data['models'][model]):
            raise ReconError('worker run: model settings changed since dispatch')
    argv = resolved(config, model, folder, trial=trial_model)
    if argv and not shutil.which(argv[0]):
        raise ReconError(f'models.{model}: command does not exist: {argv[0]}')
    if scheduling(config)['pauses'].get(model, {}).get('until', 0) > time.time():
        raise ReconError(f'models.{model}: paused')
    return metadata, argv


def remove_tree(folder, base, *, tmp_entries=20000, tmp_depth=64, restore_permissions=False, check_limits=False):
    # Reopen each path without following links; descriptors stay bounded with depth.
    operations = 0
    entries = 0
    violation = None

    def charge(count):
        nonlocal operations
        operations += count
        if operations > (tmp_entries+1) * (4*(tmp_depth+1)+16):
            raise ReconError(f'worker temporary cleanup: {folder}: operation limit exceeded')

    with job_directory(folder, base.parent, restore_permissions=restore_permissions) as directory:
        try:
            info = os.stat(base.name, dir_fd=directory, follow_symlinks=False)
        except FileNotFoundError:
            info = None
        if info is not None:
            if stat.S_ISDIR(info.st_mode):
                pending = [(base, False)]
                while pending:
                    path, remove = pending.pop()
                    depth = len(path.relative_to(base).parts)
                    if depth > MAX_TMP_CLEANUP_DEPTH:
                        raise ReconError(f'worker temporary cleanup: {folder}: depth limit exceeded')
                    charge(depth+5)
                    if remove:
                        with job_directory(folder, path.parent, restore_permissions=restore_permissions) as parent:
                            try:
                                os.rmdir(path.name, dir_fd=parent)
                            except OSError as error:
                                import errno
                                if error.errno != errno.ENOTEMPTY:
                                    raise
                                pending.append((path, False))
                        continue
                    pending.append((path, True))
                    with job_directory(folder, path, restore_permissions=restore_permissions) as fd:
                        with os.scandir(fd) as scan:
                            for entry in scan:
                                charge(1)
                                if check_limits:
                                    entries += 1
                                    if entries > tmp_entries:
                                        violation = violation or 'entry limit exceeded'
                                    if depth+1 > tmp_depth:
                                        violation = violation or 'depth limit exceeded'
                                if entry.is_dir(follow_symlinks=False):
                                    pending.append((path/entry.name, False))
                                else:
                                    os.unlink(entry.name, dir_fd=fd)
            else:
                os.unlink(base.name, dir_fd=directory)
    if violation:
        raise ReconError(f'worker temporary cleanup: {base}: {violation}')


def empty_tmp(folder, *, tmp_entries=20000, tmp_depth=64):
    remove_tree(folder, folder/'work/tmp', tmp_entries=tmp_entries, tmp_depth=tmp_depth)
    with job_directory(folder, folder/'work') as directory:
        os.mkdir('tmp', dir_fd=directory)


def clean_job_temporaries(folder, metadata):
    with job_directory(folder, folder) as fd:
        for name in os.listdir(fd):
            if re.fullmatch(r'\.job\.json[a-z0-9_]{8}', name):
                os.unlink(name, dir_fd=fd)
    for function in metadata['functions']:
        for number in range(1, metadata['attempts']+1):
            directory = folder/'try'/function/str(number)
            if not directory.exists():
                continue
            with job_directory(folder, directory) as fd:
                for name in os.listdir(fd):
                    if re.fullmatch(r'\.(result|candidate)-[0-9a-f]{32}', name):
                        os.unlink(name, dir_fd=fd)


def _run(config, tier, model, folder, compare=None):
    if config.data['models'][model]['kind'] == 'chat' or read_job(folder).get('chat_pending'):
        from .chat import run_chat
        return run_chat(config, tier, model, folder, compare)
    with compare_area(config) as area:
        return _run_owned(config, tier, model, folder, compare, area)


def _run_owned(config, tier, model, folder, compare, area):
    """Run one job. The hook returns verdict text and never accepts worker claims."""
    folder = job_path(config, folder)
    metadata, argv = validate_run(config, tier, model, folder)
    attempts = metadata['attempts']
    tmp_limits = {key: config.data['run'][key] for key in ('tmp_entries', 'tmp_depth')}
    # The job copy is an output only, including after a coordinator crash.
    save_job(folder, metadata)
    try:
        empty_tmp(folder, **tmp_limits)
    except ReconError:
        metadata['status'] = 'failed'
        save_job(folder, metadata)
        raise
    flush_rows(config, folder, metadata)
    clean_job_temporaries(folder, metadata)
    recover_results(folder, metadata)
    inspect_job(folder, metadata, attempts, **tmp_limits)
    metadata['status'] = 'running'
    run_functions = open_functions(metadata)
    if metadata.get('task'):
        from .usage import check_capacity
        check_capacity(config, folder, metadata, model, run_functions)
    record = dict(model=model, model_value=config.local['models'][model]['model'], started=time.time(), status='running', exit_status=None, seconds=0,
                  limit_message='', log_truncated=False)
    metadata['runs'].append(record)
    save_job(folder, metadata)
    started = time.monotonic()
    proc = None
    group_ended = False
    capture = None
    state = 'failed'
    compared = set()
    observed = {}
    require_stable = False
    failure = None

    def stop_group():
        nonlocal group_ended, failure, state
        try:
            reason = end_group(proc)
            if reason:
                failure = failure or ReconError(reason)
                state = 'failed'
        finally:
            group_ended = True
            # Drain time starts only after the bounded group-membership wait.
            capture.stop.set()
            try:
                inspect_job(folder, metadata, attempts, **tmp_limits)
            except ReconError as error:
                failure = failure or error
                state = 'failed'
            finally:
                empty_tmp(folder, **tmp_limits)

    def compare_pass():
        for function, number, candidate in inspect_job(folder, metadata, attempts, **tmp_limits):
            key = f'{function}/{number}'
            info = candidate.stat()
            signature = (info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns)
            previous = metadata['results'].get(key)
            if not previous and require_stable and observed.get(key) != signature:
                continue
            if not previous and observed.get(key) != signature:
                observed[key] = signature
                continue
            content = job_read(folder, candidate, MAX_CANDIDATE_BYTES)
            fingerprint = hashlib.sha256(content).hexdigest()
            if previous:
                if fingerprint != previous['sha256']:
                    raise ReconError('worker changed an evaluated candidate')
                continue
            if (candidate.parent/'result.txt').exists():
                raise ReconError('worker supplied its own result')
            if number != 1 + sum(k.startswith(function+'/') for k in metadata['results']):
                raise ReconError('worker attempts must be sequential')
            try:
                evaluate(config, folder, metadata, model, function, number, content, compare,
                         time.monotonic()-started, area)
            finally:
                if key in metadata['results']:
                    compared.add(function)

    try:
        capture = CommandLog(folder)
        with job_directory(folder, folder/'work') as directory:
            try:
                os.mkdir('tmp', dir_fd=directory)
            except FileExistsError:
                pass
        with job_directory(folder, folder/'work/tmp'):
            pass
        proc = subprocess.Popen(argv, cwd=folder, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, start_new_session=True,
                                env=environment(config.data['models'][model], folder/'work/tmp'))
        capture.start(proc.stdout)
        try:
            while True:
                if capture.error is not None:
                    raise ReconError(f'worker log: {capture.error}')
                if proc.poll() is not None:
                    state = 'completed' if proc.returncode == 0 else 'failed'
                    break
                compare_pass()
                if time.monotonic()-started >= config.data['models'][model]['time_limit']:
                    state = 'timeout'
                    break
                time.sleep(.02)
        except (KeyboardInterrupt, CommandInterrupted):
            state = 'interrupted'
            raise
        finally:
            require_stable = state in ('timeout', 'interrupted') or group_exists(proc.pid)
            stop_group()
            # A killed writer cannot make an unfinished file stable by stopping.
            # Natural exits can still settle their final submission over two polls.
            # Repeat if comparison exposed another submission during a slow hook.
            if state in ('completed', 'failed', 'timeout', 'interrupted') and sys.exc_info()[0] in (None, KeyboardInterrupt, CommandInterrupted):
                recover_results(folder, metadata)
                while True:
                    before = len(metadata['results'])
                    compare_pass()
                    time.sleep(.02)
                    compare_pass()
                    if len(metadata['results']) == before:
                        break
                inspect_job(folder, metadata, attempts, **tmp_limits)
                # Include final names still paired with a publication temporary.
                pending = [f'{f}/{n}' for f in metadata['functions'] for n in range(1, attempts+1)
                           if (folder/'try'/f/str(n)/'candidate.cpp').exists() and
                           f'{f}/{n}' not in metadata['results']]
                if pending and state != 'interrupted':
                    state = 'failed'
                    record['reason'] = 'published candidate without verdict: '+', '.join(pending)
    except (KeyboardInterrupt, CommandInterrupted):
        state = 'interrupted'
        raise
    except BaseException as error:
        failure = error
        state = 'failed'
        raise
    finally:
        if proc is not None and not group_ended:
            stop_group()
        if capture is not None:
            try:
                capture.finish()
            except OSError as error:
                capture.error = capture.error or error
            record['log_truncated'] = capture.truncated
            if capture.error is not None and failure is None:
                failure = ReconError(f'worker log: {capture.error}')
                state = 'failed'
            if capture.error is None and capture.thread is not None and not capture.eof:
                state = 'escaped'
                record['reason'] = 'worker pipe did not reach EOF at drain deadline; create a new job'
                print(record['reason'], file=sys.stderr)
        record.update(status=state, exit_status=proc.returncode if proc else None,
                      seconds=round(time.monotonic()-started, 6))
        if record['exit_status'] is not None and record['exit_status'] < 0:
            record['signal'] = signal.Signals(-record['exit_status']).name
        if failure:
            record['error'] = str(failure).replace('\n', ' ')
            record.setdefault('reason', record['error'])
        if capture is not None:
            log_data = capture.kept.decode(errors='replace')
            pattern = config.data['models'][model].get('limit_pattern', '')
            match = (re.search(pattern, log_data) if pattern and failure is None and
                     state in ('completed', 'failed') and record['exit_status'] is not None and
                     record['exit_status'] > 0 else None)
            if match:
                record['limit_message'] = match.group(0).encode()[:8192].decode('utf-8', errors='ignore')
                if state != 'escaped':
                    record['status'] = 'limited'
                pause(config, model)
            else:
                clear_pause(config, model)
        from .usage import tokens, record_usage
        record.update(tokens=tokens(config.data['models'][model], capture.token_tail if capture else b''),
                      kind='agent', functions=run_functions,
                      exact_functions=sum(any(k.split('/')[0] == f and is_exact(v['verdict'])
                                              for k, v in metadata['results'].items()) for f in run_functions))
        metadata['status'] = record['status']
        save_job(folder, metadata)
        if not (metadata.get('task') and metadata.get('agent_pending')):
            record_usage(config, folder, metadata)
        for function in metadata['functions']:
            if function not in compared:
                append_attempt(config, function, tier, model, 0, record['status'], record['seconds'],
                               trial=metadata.get('trial', False))
    if capture is not None and capture.error is not None:
        raise ReconError(f'worker log: {capture.error}')
    return record


@serialized
def _worker_state(config):
    # SQLite creates its WAL on the first connection. Serialize that transition
    # and the independent holder IDs, then use a private connection per worker.
    from .state import State, Holder
    state = State(config.root)
    try:
        return state, Holder(config.root)
    except BaseException:
        state.close()
        raise


def measured_receipt(metadata):
    ok = any(r.get('evidence', {}).get('state') == 'exact' for r in metadata['results'].values())
    return dict(ok=ok, reason='comparison complete' if ok else 'no verified candidate')


def finish_recovered(config, folder, metadata):
    """Close a lease lost between the last saved comparison and queue acceptance."""
    state, owner = _worker_state(config)
    try:
        state.recover()
        if not metadata['trial']:
            state.rebuild()
        leased = state.lease(owner.id, 86400, kind='worker', key=folder.name)
        if leased:
            state.accept(leased, measured_receipt(metadata), 1, trial=metadata['trial'])
    finally:
        state.release(owner.id)
        owner.close()
        state.close()


def run(config, tier, model, folder, compare=None, *, trial=False):
    folder = job_path(config, folder)
    metadata, _ = validate_run(config, tier, model, folder)
    trial = trial or metadata.get('trial', False)
    if metadata.get('task'):
        from .loop import Comparison, solve
        if trial != metadata['trial']:
            raise ReconError('cannot change a measured job to a protocol trial')
        if compare is None:
            task = metadata['task']
            if model != task['model']:
                raise ReconError('worker run: resume with the assigned model')
            return solve(config, task['request'], pilot=trial, both=task['both'])
        if not isinstance(compare, Comparison):
            raise ReconError('measured job requires the independent comparison')
    elif not trial:
        if compare is None:
            raise ReconError('worker run: no real comparison configured, use worker solve with a task')
        # Injected callbacks exercise the protocol only, never production receipts.
        trial = True
    if trial and not metadata.get('trial', False):
        if metadata['runs']:
            raise ReconError('worker trial: cannot convert an already-run job; create a new job')
    from .usage import record_usage
    record_usage(config, folder, metadata)
    state, owner = _worker_state(config)
    leased = None
    try:
        state.recover()
        state.enqueue('worker', folder.name, tier=tier, payload={'folder': folder.name}, trial=trial)
        leased = state.lease(owner.id, 86400, kind='worker', key=folder.name)
        if leased is None:
            raise ReconError('worker job: already leased, completed or parked')
        if trial and not metadata.get('trial', False):
            metadata['trial'] = True
            save_job(folder, metadata)
        result = _run(config, tier, model, folder, compare)
        if result['status'] == 'budget' or result['status'] == 'limited' and not metadata.get('task'):
            state.unlease(leased)
        else:
            receipt = dict(ok=result['status'] == 'completed', reason=result['status'])
            if metadata.get('task'):
                receipt = measured_receipt(read_job(folder))
            state.accept(leased, receipt, 1 if metadata.get('task') else config.data['run']['max_attempts'],
                         trial=trial)
        return result
    finally:
        if leased:
            state.unlease(leased)
        owner.close()
        state.close()


def dispatch(config, tier, functions, compare=None, *, folder=None, trial=False):
    """Select in tier order, retrying a limited model's job on the next model."""
    folder = folder or create_job(config, tier, functions, trial=trial)
    for _ in config.data['tiers'][tier]['models']:
        model = choose(config, tier)
        record = run(config, tier, model, folder, compare, trial=trial)
        if record['status'] != 'limited':
            return folder, record
    return folder, record


def trial(config, tier, model=None, functions=None, *, real_packets=False):
    settings = config.data.get('tiers', {}).get(tier)
    if settings is None:
        raise ReconError(f'tiers.{tier}: unknown tier')
    functions = settings['batch'] if functions is None else functions
    if type(functions) is not int or not 1 <= functions <= settings['batch']:
        raise ReconError('worker trial: functions must fit tier batch')
    names = [f'trial_{i+1}' for i in range(functions)]
    if real_packets:
        from . import packets
        names = []
        for program in config.program_order():
            source = packets.Source(config, program)
            try:
                if source.db is None:
                    continue
                for row in source.db.execute('SELECT id,metadata FROM functions ORDER BY address,name,id'):
                    if tier_for(config, json.loads(row['metadata'])['size']) == tier:
                        names.append(row['id'])
                        if len(names) == functions:
                            break
            finally:
                source.close()
            if len(names) == functions:
                break
        if len(names) != functions:
            raise ReconError('worker trial: not enough real packets for tier; run disasm first')
    calls = {}
    def compare(function, candidate):
        calls[function] = calls.get(function, 0)+1
        return '50% near\ndiffering line: placeholder\n' if calls[function] == 1 else '100% exact\n'
    if model:
        # Validate selection before creating a disposable job.
        resolved(config, model, config.root/'state/requests/CHECK', trial=True)
    folder = create_job(config, tier, names, trial=True, real_packets=real_packets)
    if model:
        metadata = read_job(folder)
        metadata['trial_model'] = model
        save_job(folder, metadata)
    started = time.monotonic()
    if model:
        result = run(config, tier, model, folder, compare, trial=True)
    else:
        folder, result = dispatch(config, tier, names, compare, folder=folder, trial=True)
    metadata = read_job(folder)
    known = [r['tokens'] for r in metadata['runs'] if r.get('tokens') is not None]
    last_model = metadata['runs'][-1]['model'] if metadata['runs'] else result['model']
    return dict(status=result['status'], kind=config.data['models'][last_model]['kind'],
                runs=len(metadata['runs']), compare_calls=sum(calls.values()),
                seconds=time.monotonic()-started, tokens=sum(known) if known else None,
                reason=result.get('reason', ''))
