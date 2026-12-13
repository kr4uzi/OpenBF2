"""One bounded request per batch, engine-owned retries and private command transport."""
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import tempfile
import time

from .config import ReconError
from .lifetime import CommandInterrupted
from . import workers as w
from .usage import tokens, record_usage

RULES = ('Return C++98 or C89 function bodies. No inline assembler, pragmas, attributes, or compiler conditionals.\n'
         'Platform or dedicated-server conditionals are allowed only where originals differ in behaviour or calls.\n'
         'Header changes are requests, never edits. Only the engine comparison decides a match.\n'
         'The packets are placeholders for a protocol trial; return small dummy bodies.\n'
         'Return only sections of this form, one per function:\n'
         '## FUNCTION_ID\n```cpp\nfunction body\n```\n'
         'Use each requested id once. Do not claim a verdict.\n')
DEFAULTS = dict(request_bytes=4*1024*1024, context_bytes=256*1024, packet_bytes=256*1024,
                feedback_bytes=64*1024, answer_bytes=4*1024*1024)


def bounded_text(value, limit, label):
    if not isinstance(value, str) or len(value.encode()) > limit:
        raise ReconError(f'chat {label}: text byte limit exceeded')
    return value


def compose(config, folder, metadata, functions):
    settings = config.data['chat']
    # No job identity, paths, counters or open-function list enter this prefix.
    prefix = RULES+'\nShared context:\n'+bounded_text(metadata.get('shared_context', ''), settings['context_bytes'], 'context')+'\n'
    sections = []
    for function in functions:
        previous = [k for k in metadata['results'] if k.split('/')[0] == function]
        if previous:
            key = max(previous, key=lambda k: int(k.split('/')[1]))
            candidate = w.job_read(folder, folder/'try'/key/'candidate.cpp', w.MAX_CANDIDATE_BYTES).decode('utf-8')
            feedback = metadata['results'][key]['verdict'].encode()[:settings['feedback_bytes']].decode('utf-8', errors='ignore')
            packet = 'Last candidate:\n```cpp\n'+candidate+'\n```\nCompare differences:\n'+feedback
        else:
            packet = w.job_read(folder, folder/'packet'/function/'placeholder.md', settings['packet_bytes']).decode('utf-8')
        sections.append('## '+function+'\n'+packet+'\n')
    return bounded_text(prefix+''.join(sections), settings['request_bytes'], 'request')


def parse(answer, functions, limit):
    bounded_text(answer, limit, 'answer')
    # A complete sequence of headings and exactly one fence per section. No prose,
    # nested fences, duplicate ids or trailing text is interpreted as a candidate.
    lines = answer.splitlines()
    candidates, unknown = {}, 0
    cursor = 0
    seen = set()
    while cursor < len(lines):
        if not lines[cursor].strip():
            cursor += 1
            continue
        heading = re.fullmatch(r'## ([A-Za-z0-9_][A-Za-z0-9_.-]{0,127})', lines[cursor])
        if not heading or cursor+1 >= len(lines) or lines[cursor+1] not in ('```', '```c', '```cpp', '```c++'):
            raise ReconError('chat answer: malformed heading or fence')
        function = heading[1]
        if function in functions and function in seen:
            raise ReconError('chat answer: duplicate id')
        seen.add(function)
        cursor += 2
        start = cursor
        while cursor < len(lines) and not lines[cursor].startswith('```'):
            cursor += 1
        if cursor == len(lines) or lines[cursor] != '```':
            raise ReconError('chat answer: unclosed or nested fence')
        content = '\n'.join(lines[start:cursor])+'\n'
        if function in functions:
            bounded_text(content, w.MAX_CANDIDATE_BYTES, 'candidate')
            candidates[function] = content
        else:
            unknown += 1
        cursor += 1
    return candidates, unknown


def command(config, model, request):
    """The process sees only the fresh work folder, never a job or compare path."""
    base = config.root/'state/requests'
    if base.is_symlink():
        raise ReconError('chat requests: links forbidden')
    base.mkdir(parents=True, exist_ok=True)
    # One run per root: leftovers can only be from an interrupted coordinator.
    for old in base.iterdir():
        if old.is_symlink() or not old.is_dir():
            old.unlink()
        else:
            shutil.rmtree(old)
    work = Path(tempfile.mkdtemp(prefix='request-', dir=base))
    capture = None
    proc = None
    started = time.monotonic()
    result = dict(status='failed', exit_status=None, seconds=0, tokens=None, limit_message='', log_truncated=False)
    settings = config.data['models'][model]
    interrupted = None
    try:
        argv = w.resolved(config, model, work)
        request_file = work/'request.txt'
        # stdin comes from a regular file, avoiding a blocked writer or inherited pipe.
        request_file.write_text(request, encoding='utf-8')
        capture = w.CommandLog(work)
        with request_file.open('rb') as stream:
            proc = subprocess.Popen(argv, cwd=work, stdin=stream if settings['stdin'] else subprocess.DEVNULL,
                                    stdout=subprocess.PIPE, stderr=subprocess.PIPE, start_new_session=True,
                                    env=dict(os.environ, TMPDIR=str(work)))
            capture.start(proc.stdout, proc.stderr, stdout_limit=config.data['chat']['answer_bytes'] if settings['answer'] == 'stdout' else 0)
            while proc.poll() is None:
                if capture.error:
                    raise ReconError(f'worker log: {capture.error}')
                if time.monotonic()-started >= settings['time_limit']:
                    result['status'] = 'timeout'
                    break
                time.sleep(.02)
            else:
                result['status'] = 'completed' if proc.returncode == 0 else 'failed'
    except (KeyboardInterrupt, CommandInterrupted) as error:
        result['status'] = 'interrupted'
        interrupted = error
    finally:
        try:
            if proc:
                reason = w.end_group(proc)
                if reason:
                    result.update(status='failed', reason=reason)
                result['exit_status'] = proc.returncode
                if proc.returncode is not None and proc.returncode < 0:
                    result['signal'] = signal.Signals(-proc.returncode).name
            if capture:
                capture.finish()
                result.update(log_truncated=capture.truncated, tokens=tokens(settings, capture.kept))
                if capture.error:
                    raise ReconError(f'worker log: {capture.error}')
                if capture.thread is not None and not capture.eof:
                    result.update(status='escaped', reason='worker pipe did not reach EOF at drain deadline; create a new job')
                match = (re.search(settings.get('limit_pattern', ''), capture.kept.decode(errors='replace'))
                         if settings.get('limit_pattern') and result['status'] in ('completed', 'failed') and
                         result['exit_status'] is not None and result['exit_status'] > 0 else None)
                if match:
                    result.update(status='limited', limit_message=match[0])
                    w.pause(config, model)
                else:
                    data = w.scheduling(config)
                    data['pauses'].pop(model, None)
                    w.atomic_json(w.schedule_path(config), data)
            result['seconds'] = round(time.monotonic()-started, 6)
            if result['status'] == 'completed':
                if settings['answer'] == 'file':
                    answer = w.job_read(work, work/'answer.txt', config.data['chat']['answer_bytes']).decode('utf-8')
                else:
                    if len(capture.stdout_data) > config.data['chat']['answer_bytes']:
                        raise ReconError('chat answer: stdout byte limit exceeded')
                    answer = capture.stdout_data.decode('utf-8')
                result['answer'] = answer
        except (ReconError, UnicodeError) as error:
            result.update(status='failed', reason=str(error))
        finally:
            shutil.rmtree(work)
    return result, interrupted


def run_chat(config, tier, model, folder, compare):
    folder = w.job_path(config, folder)
    metadata, _ = w.validate_run(config, tier, model, folder)
    w.clean_job_temporaries(folder, metadata)
    w.recover_results(folder, metadata)
    w.flush_rows(config, folder, metadata)
    w.inspect_job(folder, metadata, metadata['attempts'])
    last = dict(status='completed', seconds=0)
    resuming_pending = bool(metadata.get('chat_pending'))
    with w.compare_area(config) as area:
        while True:
            pending = metadata.get('chat_pending')
            if pending:
                record = metadata['runs'][pending['run']]
                if record['status'] == 'running':
                    record.update(status='interrupted', tokens=None, seconds=0)
                try:
                    for function in pending['functions']:
                        # The request stores attempt numbers; replay cannot allocate another.
                        number = pending['numbers'][function]
                        content = pending['candidates'].get(function)
                        w.evaluate(config, folder, metadata, record['model'], function, number,
                                   (content or '').encode(), compare, record['seconds'], area, missing=content is None, create=True)
                except (KeyboardInterrupt, CommandInterrupted):
                    metadata['status'] = 'interrupted'
                    w.save_job(folder, metadata)
                    raise
                except Exception:
                    metadata['status'] = 'failed'
                    w.save_job(folder, metadata)
                    raise
                record['exact_functions'] = sum(w.is_exact(metadata['results'][f'{f}/{pending["numbers"][f]}']['verdict']) for f in pending['functions'])
                metadata.pop('chat_pending')
                w.save_job(folder, metadata)
                record_usage(config, folder, metadata)
                w.inspect_job(folder, metadata, metadata['attempts'])
                last = record
                if record['status'] not in ('completed', 'interrupted') and not resuming_pending:
                    metadata['status'] = record['status']
                    w.save_job(folder, metadata)
                    return record
                resuming_pending = False
            open_functions = [f for f in metadata['functions']
                              if not any(w.is_exact(v['verdict']) for k, v in metadata['results'].items() if k.split('/')[0] == f)
                              and sum(k.split('/')[0] == f for k in metadata['results']) < metadata['attempts']]
            if not open_functions:
                exact = all(any(w.is_exact(v['verdict']) for k, v in metadata['results'].items() if k.split('/')[0] == f)
                            for f in metadata['functions'])
                metadata['status'] = 'completed' if exact else 'failed'
                w.save_job(folder, metadata)
                return dict(last, status=metadata['status'])
            request = compose(config, folder, metadata, open_functions)
            pending = dict(run=len(metadata['runs']), functions=open_functions, candidates={},
                           numbers={f: 1+sum(k.split('/')[0] == f for k in metadata['results']) for f in open_functions})
            record = dict(model=model, model_value=config.local['models'][model]['model'], kind='chat', started=time.time(), status='running', seconds=0,
                          functions=open_functions, exact_functions=0)
            metadata['chat_pending'] = pending
            metadata['runs'].append(record)
            metadata['status'] = 'running'
            w.save_job(folder, metadata)
            try:
                result, interrupted = command(config, model, request)
            except Exception as error:
                record.update(status='failed', reason=str(error), tokens=None)
                metadata['status'] = 'failed'
                w.save_job(folder, metadata)
                raise
            answer = result.pop('answer', '')
            record.update(result)
            if record['status'] == 'completed':
                try:
                    pending['candidates'], record['unknown_ids'] = parse(answer, open_functions, config.data['chat']['answer_bytes'])
                except ReconError as error:
                    record.update(reason=str(error), malformed=True)
            w.save_job(folder, metadata)
            if interrupted:
                metadata['status'] = 'interrupted'
                w.save_job(folder, metadata)
                raise interrupted
