"""One bounded request per batch, engine-owned retries and private command transport."""
import os
from pathlib import Path
import re
import signal
import subprocess
import tempfile
import time

from .config import ReconError
from .lifetime import CommandInterrupted
from . import workers as w
from .usage import tokens, record_usage, check_capacity, budget_reason

RULES = ('Return C++98 or C89 function bodies. No inline assembler, pragmas, attributes, or compiler conditionals.\n'
         'Platform or dedicated-server conditionals are allowed only where originals differ in behaviour or calls.\n'
         'Header changes are requests, never edits. Only the engine comparison decides a match.\n'
         'Return only sections of this form, one per function:\n'
         '## LABEL\n```cpp\nfunction body\n```\n'
         'The opening fence follows the label line directly, with no blank line. End lines with LF.\n'
         'Use each requested id once. Do not claim a verdict.\n')
TRIAL_RULE = 'The packets are placeholders for a protocol trial; return small dummy bodies.\n'
DEFAULTS = dict(request_bytes=4*1024*1024, context_bytes=256*1024, packet_bytes=256*1024,
                feedback_bytes=64*1024, answer_bytes=4*1024*1024)


def bounded_text(value, limit, label):
    if not isinstance(value, str) or len(value.encode()) > limit:
        raise ReconError(f'chat {label}: text byte limit exceeded')
    return value


def shorten(value, limit):
    return value.encode()[:max(0, limit)].decode('utf-8', errors='ignore')


def labels(metadata):
    return {function: f'F{i+1}' for i, function in enumerate(metadata['functions'])}


def fixed_prefix(config, metadata):
    placeholders = all('packet/'+f+'/placeholder.md' in metadata['protected'] for f in metadata['functions'])
    return RULES+(TRIAL_RULE if metadata.get('trial', False) and placeholders else '')+'\nShared context:\n'+bounded_text(metadata.get('shared_context', ''), config.data['chat']['context_bytes'], 'context')+'\n'


def compose(config, folder, metadata, functions):
    settings = config.data['chat']
    # No job identity, paths, counters or open-function list enter this prefix.
    prefix = fixed_prefix(config, metadata)
    share = (settings['request_bytes']-len(prefix.encode())) // max(1, len(functions))
    names = labels(metadata)
    sections = []
    for function in functions:
        heading = '## '+names[function]+'\n'
        budget = share-len((heading+'\n').encode())
        previous = [k for k in metadata['results'] if k.split('/')[0] == function]
        if previous:
            key = max(previous, key=lambda k: int(k.split('/')[1]))
            candidate = w.job_read(folder, folder/'try'/key/'candidate.cpp', w.MAX_CANDIDATE_BYTES).decode('utf-8')
            packet = 'Last candidate:\n```cpp\n'+candidate+'\n```\nCompare differences:\n'
            if len(packet.encode()) > budget:
                packet = 'Last candidate omitted: request byte limit.\nCompare differences:\n'
            feedback = shorten(metadata['results'][key]['verdict'], min(settings['feedback_bytes'], budget-len(packet.encode())))
            packet += feedback
        else:
            name = 'packet.md' if 'packet/'+function+'/packet.md' in metadata['protected'] else 'placeholder.md'
            packet = w.job_read(folder, folder/'packet'/function/name, settings['packet_bytes']).decode('utf-8')
        section = heading+packet+'\n'
        bounded_text(section, share, 'request section')
        sections.append(section)
    return bounded_text(prefix+''.join(sections), settings['request_bytes'], 'request')


def parse(answer, functions, limit, diagnostics=None):
    bounded_text(answer, limit, 'answer')
    # Only LF frames the protocol; candidate CR and Unicode separators are data.
    lines = answer.split('\n')
    candidates, unknown = {}, 0
    headings = [(i, m[1]) for i, line in enumerate(lines) if (m := re.fullmatch(r'## (\S+)', line))]
    outside_end = headings[0][0] if headings else len(lines)
    outside = sum(bool(line.strip()) for line in lines[:outside_end])
    seen, bad = set(), set()
    for index, (start, function) in enumerate(headings):
        end = headings[index+1][0] if index+1 < len(headings) else len(lines)
        section = lines[start+1:end]
        fences = [i for i, line in enumerate(section) if line.startswith('```')]
        valid = (len(fences) == 2 and fences[0] == 0 and
                 section[0] in ('```', '```c', '```cpp', '```c++') and section[fences[1]] == '```')
        if valid:
            outside += sum(bool(line.strip()) for line in section[fences[1]+1:])
        if function not in functions:
            unknown += 1
            continue
        if function in seen or not valid:
            bad.add(function)
        seen.add(function)
        if valid:
            content = '\n'.join(section[1:fences[1]])+'\n'
            if len(content.encode()) > w.MAX_CANDIDATE_BYTES:
                bad.add(function)
            else:
                candidates[function] = content
    for function in bad:
        candidates.pop(function, None)
    if diagnostics is not None:
        diagnostics.update(outside_lines=outside, malformed=bool(bad),
                           lost_sections=[f for f in functions if f not in candidates])
    return candidates, unknown


def request_leftovers(config):
    base = config.root/'state/requests'
    if base.is_symlink():
        return ['requests (link forbidden)']
    if not base.exists():
        return []
    with w.job_directory(base, base) as fd:
        with os.scandir(fd) as scan:
            return [entry.name for _, entry in zip(range(w.MAX_ENTRIES+1), scan)]


def sweep_request(config, path):
    w.remove_tree(path.parent, path, restore_permissions=True, check_limits=True,
                  **{key: config.data['run'][key] for key in ('tmp_entries', 'tmp_depth')})


def command(config, model, request, *, trial=False):
    """The process sees only the fresh work folder, never a job or compare path."""
    base = config.root/'state/requests'
    if base.is_symlink():
        raise ReconError('chat requests: links forbidden')
    base.mkdir(parents=True, exist_ok=True)
    work = None
    capture = None
    proc = None
    started = time.monotonic()
    result = dict(status='failed', exit_status=None, seconds=0, tokens=None, limit_message='', log_truncated=False)
    settings = config.data['models'][model]
    interrupted = None
    try:
        # One run per root: leftovers can only be from an interrupted coordinator.
        for name in request_leftovers(config):
            try:
                sweep_request(config, base/name)
            except (ReconError, OSError):
                # worker check reports leftovers; a fresh name isolates later runs.
                pass
        work = Path(tempfile.mkdtemp(prefix='request-', dir=base))
        argv = w.resolved(config, model, work, trial=trial)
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
    except (ReconError, OSError) as error:
        result.update(status='failed', reason=str(error))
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
                result.update(log_truncated=capture.truncated, tokens=tokens(settings, capture.token_tail))
                if capture.error:
                    raise ReconError(f'worker log: {capture.error}')
                if capture.thread is not None and not capture.eof:
                    result.update(status='escaped', reason='worker pipe did not reach EOF at drain deadline; create a new job')
                match = (re.search(settings.get('limit_pattern', ''), capture.kept.decode(errors='replace'))
                         if settings.get('limit_pattern') and result['status'] in ('completed', 'failed') and
                         result['exit_status'] is not None and result['exit_status'] > 0 else None)
                if match:
                    result.update(status='limited', limit_message=shorten(match[0], 8192))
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
        except (ReconError, UnicodeError, OSError) as error:
            result.update(status='failed', reason=str(error))
        finally:
            try:
                if work is not None:
                    sweep_request(config, work)
            except (ReconError, OSError) as error:
                result.update(status='failed', reason=f'chat request cleanup: {work.name if work else "requests"}: {error}')
            if result['status'] != 'completed':
                result.pop('answer', None)
    return result, interrupted


def run_chat(config, tier, model, folder, compare):
    folder = w.job_path(config, folder)
    metadata, _ = w.validate_run(config, tier, model, folder)
    try:
        return _run_chat(config, tier, model, folder, compare, metadata)
    except (KeyboardInterrupt, CommandInterrupted):
        metadata['status'] = 'interrupted'
        w.save_job(folder, metadata)
        raise
    except Exception as error:
        # Keep a pending answer for replay; failures after a paid request cannot
        # bypass inspection or usage replay and launch again on resume.
        metadata.update(status='failed', reason=str(error))
        w.save_job(folder, metadata)
        raise


def _run_chat(config, tier, model, folder, compare, metadata):
    folder = w.job_path(config, folder)
    w.clean_job_temporaries(folder, metadata)
    w.recover_results(folder, metadata)
    w.flush_rows(config, folder, metadata)
    w.inspect_job(folder, metadata, metadata['attempts'])
    record_usage(config, folder, metadata)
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
                    for function in pending['functions'] if record['status'] == 'completed' or record.get('consume_attempt') else []:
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
                record['exact_functions'] = sum(w.is_exact(metadata['results'][f'{f}/{pending["numbers"][f]}']['verdict'])
                                                for f in pending['functions'] if record['status'] == 'completed')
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
            open_functions = w.open_functions(metadata)
            if not open_functions:
                exact = all(any(w.is_exact(v['verdict']) for k, v in metadata['results'].items() if k.split('/')[0] == f)
                            for f in metadata['functions'])
                metadata['status'] = 'completed' if exact else 'failed'
                w.save_job(folder, metadata)
                return dict(last, status=metadata['status'])
            if w.scheduling(config)['pauses'].get(model, {}).get('until', 0) > time.time():
                raise ReconError(f'models.{model}: paused')
            record_usage(config, folder, metadata)
            reason = budget_reason(config, model)
            if reason:
                metadata.update(status='budget', reason=reason)
                w.save_job(folder, metadata)
                return dict(last, model=model, status='budget', reason=reason)
            check_capacity(config, folder, metadata, model, open_functions)
            try:
                request = compose(config, folder, metadata, open_functions)
            except (ReconError, OSError, UnicodeError) as error:
                metadata.update(status='failed', reason=str(error))
                w.save_job(folder, metadata)
                return dict(last, model=model, status='failed', reason=str(error))
            pending = dict(run=len(metadata['runs']), functions=open_functions, candidates={},
                           numbers={f: 1+sum(k.split('/')[0] == f for k in metadata['results']) for f in open_functions})
            record = dict(model=model, model_value=config.local['models'][model]['model'], kind='chat', started=time.time(), status='running', seconds=0,
                          functions=open_functions, exact_functions=0)
            if config.data['models'][model].get('transport', 'http') == 'http':
                record['key_name'] = config.data['models'][model]['key']
            metadata['chat_pending'] = pending
            metadata['runs'].append(record)
            metadata['status'] = 'running'
            metadata.pop('reason', None)
            w.save_job(folder, metadata)
            try:
                if config.data['models'][model].get('transport', 'http') == 'http':
                    from .http_chat import send
                    prefix = fixed_prefix(config, metadata)
                    result, interrupted = send(config, model, prefix, request[len(prefix):], trial=metadata.get('trial_model') == model)
                    result['consume_attempt'] = result['status'] in ('failed', 'truncated')
                else:
                    result, interrupted = command(config, model, request, trial=metadata.get('trial_model') == model)
            except Exception as error:
                record.update(status='failed', reason=str(error), tokens=None)
                metadata['status'] = 'failed'
                metadata.pop('chat_pending')
                w.save_job(folder, metadata)
                record_usage(config, folder, metadata)
                raise
            answer = result.pop('answer', '')
            record.update(result)
            metadata.pop('answer_head', None)
            if record['status'] == 'completed':
                details = {}
                try:
                    names = labels(metadata)
                    requested = {names[f]: f for f in open_functions}
                    candidates, record['unknown_ids'] = parse(answer, requested, config.data['chat']['answer_bytes'], details)
                    pending['candidates'] = {requested[label]: value for label, value in candidates.items()}
                    record.update(details)
                except ReconError as error:
                    record.update(reason=str(error), malformed=True)
                if len(pending['candidates']) < len(open_functions):
                    metadata['answer_head'] = shorten(answer, 8192)
            elif not record.get('consume_attempt'):
                metadata['status'] = record['status']
                metadata.pop('chat_pending')
            w.save_job(folder, metadata)
            if record['status'] != 'completed' and not record.get('consume_attempt'):
                record_usage(config, folder, metadata)
            if interrupted:
                metadata['status'] = 'interrupted'
                w.save_job(folder, metadata)
                raise interrupted
            if record['status'] != 'completed' and not record.get('consume_attempt'):
                return record
