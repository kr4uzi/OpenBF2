"""Bounded chat requests, durable responses and engine-owned retries."""
from contextlib import contextmanager
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
import tempfile
import threading
import time
import uuid

from .config import ReconError
from .lifetime import CommandInterrupted, stopping
from . import auto_experiment, workers as w
from .usage import (accounting, day, reservation, tokens, record_usage, check_capacity,
                    budget_reason, request_bound, require_budget)
from .packets import fenced

RULES = ('Return C++98 or C89 function bodies. No inline assembler, pragmas, attributes, or compiler conditionals.\n'
         'Platform or dedicated-server conditionals are allowed only where originals differ in behaviour or calls.\n'
         'Header changes are requests, never edits. Only the engine comparison decides a match.\n'
         'Return only sections of this form, one per function:\n'
         '## LABEL\n```cpp\nfunction body including braces\n```\n'
         'Submit your best compilable body using existing declarations, even if the match is uncertain. '
         'The engine can compare a partial match and return differences. Keep the answer short.\n'
         'Only if a missing declaration prevents a body, use a header fence instead of cpp and give '
         'the specific declaration and reason. Never invent offsets or stub out the function.\n'
         'The opening fence follows the label line directly, with no blank line. End lines with LF.\n'
         'Use each requested id once. Do not claim a verdict.\n')
TRIAL_RULE = 'The packets are placeholders for a protocol trial; return small dummy bodies.\n'
AUTO_RULE = ('Use the comparison to try one concrete change. Repeating a measured body ends this tier. '
             'Keep the answer to one short body or a required declaration. A truncated answer ends the job.\n')
AUTO_OUTPUT_LIMIT = 49152
TRUNCATED = 'automatic worker reached the output limit without a complete answer'
REPEATED = 'automatic worker repeated a candidate with the same comparison in this tier'
DEFAULTS = dict(request_bytes=4*1024*1024, context_bytes=256*1024, packet_bytes=256*1024,
                feedback_bytes=64*1024, answer_bytes=4*1024*1024)
JSON_OVERHEAD = 1024 * 1024
MAX_MEMBER_TOKENS = 10**15
REPORTED_BYTES = 1024
# The bounds of open commands of each model in this process.
_slots = {}
_slots_lock = threading.Lock()
# A separate process ends the group of a command whose coordinator ended without ending it.
# It is told the end of the group by one byte; the closed pipe of a dead coordinator carries none.
GUARD = '''import os, signal, sys
if not os.read(0, 1):
    try:
        os.killpg(int(sys.argv[1]), signal.SIGKILL)
    except OSError:
        pass
'''


def bounded_text(value, limit, label):
    if not isinstance(value, str) or len(value.encode()) > limit:
        raise ReconError(f'chat {label}: text byte limit exceeded')
    return value


def shorten(value, limit):
    return value.encode()[:max(0, limit)].decode('utf-8', errors='ignore')


def labels(metadata):
    return {function: f'F{i+1}' for i, function in enumerate(metadata['functions'])}


def automatic(metadata):
    task = metadata.get('task')
    return isinstance(task, dict) and task.get('automatic_chat') == 1


def fixed_prefix(config, metadata):
    placeholders = all('packet/'+f+'/placeholder.md' in metadata['protected'] for f in metadata['functions'])
    context = metadata.get('shared_context', '')
    if metadata.get('handoff'):
        context += auto_experiment.HANDOFF+metadata['handoff']
    rules = RULES
    if automatic(metadata):
        rules += AUTO_RULE+auto_experiment.variant(metadata['task'].get('prompt_experiment'))
    if metadata.get('trial', False) and placeholders:
        rules += TRIAL_RULE
    return auto_experiment.PREFIX.format(
        rules=rules, context=bounded_text(context, config.data['chat']['context_bytes'], 'context'))


def best_attempt(results, function, guide=None):
    """Choose feedback for a retry without changing the saved comparison winner."""
    def rank(key):
        evidence = results[key].get('evidence') or {}
        measured = evidence.get('state') in ('exact', 'near', 'different')
        return measured, evidence.get('percentage', 0) if measured else 0, bool(evidence), int(key.split('/')[1])
    keys = [k for k in results if k.split('/')[0] == function]
    best = max(keys, key=rank, default=None)
    if best and guide:
        rows = [results[k].get('evidence') for k in keys]
        preferred = results[best].get('evidence')
        chosen = guide.choose(preferred, rows)
        if chosen is not preferred:
            return next(k for k in keys if results[k].get('evidence') is chosen)
    return best


def compose(config, folder, metadata, functions, *, capture=None, guide=None):
    settings = config.data['chat']
    # No job identity, paths, counters or open-function list enter this prefix.
    prefix = fixed_prefix(config, metadata)
    share = (settings['request_bytes']-len(prefix.encode())) // max(1, len(functions))
    names = labels(metadata)
    sections = []
    for function in functions:
        heading = auto_experiment.HEADING.format(label=names[function])
        budget = share-len((heading+'\n').encode())
        key = best_attempt(metadata['results'], function, guide)
        real_packet = 'packet/'+function+'/packet.md' in metadata['protected']
        packet = ''
        if real_packet or not key:
            name = 'packet.md' if real_packet else 'placeholder.md'
            packet = w.job_read(folder, folder/'packet'/function/name, settings['packet_bytes']).decode('utf-8')
        if capture is not None and real_packet:
            capture['packet'] = packet
        if key:
            candidate = w.job_read(folder, folder/'try'/key/'candidate.cpp', w.MAX_CANDIDATE_BYTES).decode('utf-8')
            result = metadata['results'][key]
            title = 'Best candidate' if result.get('evidence') else 'Last candidate'
            draft = auto_experiment.FEEDBACK.format(title=title, candidate=fenced(candidate, 'cpp'))
            if len((packet+draft).encode()) > budget:
                draft = auto_experiment.OMITTED.format(title=title)
            packet += draft
            packet += shorten(result['verdict'], min(settings['feedback_bytes'], budget-len(packet.encode())))
        section = heading+packet+'\n'
        bounded_text(section, share, 'request section')
        sections.append(section)
    return bounded_text(prefix+''.join(sections), settings['request_bytes'], 'request')


def parse(answer, functions, limit, diagnostics=None):
    bounded_text(answer, limit, 'answer')
    # Only LF frames the protocol; candidate CR and Unicode separators are data.
    lines = answer.split('\n')
    candidates, headers, unknown = {}, {}, 0
    headings = [(i, m[1]) for i, line in enumerate(lines) if (m := re.fullmatch(r'## (\S+)', line))]
    outside_end = headings[0][0] if headings else len(lines)
    outside = sum(bool(line.strip()) for line in lines[:outside_end])
    seen, bad = set(), set()
    for index, (start, function) in enumerate(headings):
        end = headings[index+1][0] if index+1 < len(headings) else len(lines)
        section = lines[start+1:end]
        fences = [i for i, line in enumerate(section) if line.startswith('```')]
        valid = (len(fences) == 2 and fences[0] == 0 and
                 section[0] in ('```', '```c', '```cpp', '```c++', '```header') and section[fences[1]] == '```')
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
            if section[0] == '```header':
                if content.strip() and len(content.encode()) <= 8192:
                    headers[function] = content
                else:
                    bad.add(function)
            elif len(content.encode()) > w.MAX_CANDIDATE_BYTES:
                bad.add(function)
            else:
                candidates[function] = content
    for function in bad:
        candidates.pop(function, None)
        headers.pop(function, None)
    if diagnostics is not None:
        diagnostics.update(outside_lines=outside, malformed=bool(bad), header_requests=headers,
                           lost_sections=[f for f in functions if f not in candidates and f not in headers])
    return candidates, unknown


@contextmanager
def requests_folder(config, operation):
    """The folder of all requests, locked: exclusively to create a request folder, shared to read the list."""
    fd = os.open(config.root/'state/requests', os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
    try:
        fcntl.flock(fd, operation)
        yield fd
    finally:
        os.close(fd)


def running(fd, name):
    """A running request holds the lock of its folder until the folder is removed."""
    try:
        folder = os.open(name, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW, dir_fd=fd)
    except FileNotFoundError:
        return True
    except OSError:
        return False
    try:
        fcntl.flock(folder, fcntl.LOCK_SH | fcntl.LOCK_NB)
        return False
    except BlockingIOError:
        return True
    finally:
        os.close(folder)


def request_leftovers(config, fd=None):
    """Request folders which no running request holds, of this process or of another one.

    A request which creates its folder passes the folder of all requests, locked exclusively.
    """
    if fd is None:
        base = config.root/'state/requests'
        if base.is_symlink():
            return ['requests (link forbidden)']
        if not base.exists():
            return []
        try:
            with requests_folder(config, fcntl.LOCK_SH) as fd:
                return request_leftovers(config, fd)
        except OSError as error:
            raise ReconError(f'worker path: unsafe directory: {error}') from error
    with os.scandir(fd) as scan:
        names = [entry.name for _, entry in zip(range(w.MAX_ENTRIES+1), scan)]
    return [name for name in names if not running(fd, name)]


def sweep_request(config, path):
    w.remove_tree(path.parent, path, restore_permissions=True, check_limits=True,
                  **{key: config.data['run'][key] for key in ('tmp_entries', 'tmp_depth')})


def stopped(config):
    """A cancelled round and a stopping coordinator end their commands. The signal reaches the main thread only."""
    cancelled = getattr(config, 'automatic_cancelled', None)
    return stopping.is_set() or cancelled is not None and cancelled.is_set()


def open_slot(config, model):
    """The model's own bound on commands that are open at the same time, if it has one."""
    bound = config.data['models'][model].get('parallel')
    if bound is None:
        return None
    with _slots_lock:
        return _slots.setdefault((config.root, model, bound), threading.BoundedSemaphore(bound))


def release(guard, ended):
    """Tell the guard that the group has ended. Told nothing, it ends the group. A guard that
    does not leave is ended itself: the number of an ended group can be used again."""
    try:
        if ended:
            guard.stdin.write(b'.')
        guard.stdin.close()
        guard.wait(timeout=w.GROUP_END_SECONDS)
    except (OSError, ValueError, subprocess.TimeoutExpired):
        guard.kill()
        guard.wait()


def json_answer(settings, data, limit, answer_bytes):
    """Read the members of a JSON answer. A reason means that the output holds no usable answer."""
    reply = dict(reason=None, reported=False, tokens=None, answer=None)
    if len(data) > limit:
        return dict(reply, reason='chat answer: stdout byte limit exceeded')
    try:
        value = json.loads(data.decode('utf-8'))
    except (ValueError, RecursionError):
        value = None
    if not isinstance(value, dict):
        return dict(reply, reason='chat answer: expected one JSON object')
    if 'error_key' in settings:
        reply['reported'] = value.get(settings['error_key'])
        if type(reply['reported']) is not bool:
            return dict(reply, reported=False, reason='chat answer: error member missing or not a boolean')
    counts = []
    for path in settings.get('tokens_keys', ()):
        item = value
        for part in path.split('.'):
            item = item.get(part) if isinstance(item, dict) else None
        counts.append(item if type(item) is int and 0 <= item <= MAX_MEMBER_TOKENS else None)
    if counts and None not in counts:
        reply['tokens'] = sum(counts)
    answer = value.get(settings['answer_key'])
    try:
        size = len(answer.encode()) if isinstance(answer, str) else None
    except UnicodeError:
        size = None
    if reply['reported']:
        # The text of a reported error is the only trace of its cause.
        text = ': '+shorten(answer, REPORTED_BYTES) if size else ''
        return dict(reply, reason='chat answer: the command reported an error'+text)
    if size is None:
        return dict(reply, reason='chat answer: answer member missing or not text')
    if size > answer_bytes:
        return dict(reply, reason='chat answer: byte limit exceeded')
    if 'tokens_keys' in settings and reply['tokens'] is None:
        return dict(reply, reason='chat answer: token member missing or not a count')
    return dict(reply, answer=answer)


def command(config, model, request, *, trial=False, receive=None, begin=None):
    """The process sees only the fresh work folder, never a job or compare path.

    begin is called once the command may start: its model has a free place and is not paused.
    """
    base = config.root/'state/requests'
    if base.is_symlink():
        raise ReconError('chat requests: links forbidden')
    base.mkdir(parents=True, exist_ok=True)
    work = None
    owner = None
    capture = None
    proc = None
    guard = None
    began = None
    started = time.monotonic()
    result = dict(status='failed', exit_status=None, seconds=0, tokens=None, limit_message='', log_truncated=False)
    settings = config.data['models'][model]
    answer_bytes = config.data['chat']['answer_bytes']
    # A JSON answer escapes its text and carries other members, as an HTTP response does.
    stdout_limit = dict(file=0, stdout=answer_bytes, json=answer_bytes*6+JSON_OVERHEAD)[settings['answer']]
    interrupted = None
    slot = open_slot(config, model)
    held = slot is None
    try:
        while not held and not stopped(config):
            held = slot.acquire(timeout=.05)
        with accounting:
            # Requests which pass here before a limit is reported belong to one round of that limit.
            began = time.time()
            refused = ('worker interrupted' if not held or stopped(config) else
                       f'models.{model}: paused' if w.scheduling(config)['pauses'].get(model, {}).get('until', 0) > began
                       else None)
        if refused:
            # No command starts for a paused model or a cancelled round. Nothing was sent.
            result.update(status='budget', sends=0, reason=refused)
            return result, None
        if begin is not None:
            begin()
        started = time.monotonic()
        with requests_folder(config, fcntl.LOCK_EX) as fd:
            # A request holds the lock of its folder from its creation here until the folder is removed.
            # A folder without that lock is left over from a process that ended, so no request runs in it.
            for name in request_leftovers(config, fd):
                try:
                    sweep_request(config, base/name)
                except (ReconError, OSError):
                    # worker check reports leftovers; a fresh name isolates later runs.
                    pass
            work = Path(tempfile.mkdtemp(prefix='request-', dir=base))
            owner = os.open(work, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
            fcntl.flock(owner, fcntl.LOCK_EX)
        argv = w.resolved(config, model, work, trial=trial)
        request_file = work/'request.txt'
        # stdin comes from a regular file, avoiding a blocked writer or inherited pipe.
        request_file.write_text(request, encoding='utf-8')
        capture = w.CommandLog(work)
        with request_file.open('rb') as stream:
            proc = subprocess.Popen(argv, cwd=work, stdin=stream if settings['stdin'] else subprocess.DEVNULL,
                                    stdout=subprocess.PIPE, stderr=subprocess.PIPE, start_new_session=True,
                                    env=w.environment(settings, work))
            capture.start(proc.stdout, proc.stderr, stdout_limit=stdout_limit)
            guard = subprocess.Popen([sys.executable, '-I', '-S', '-c', GUARD, str(proc.pid)], stdin=subprocess.PIPE,
                                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
            while proc.poll() is None:
                if capture.error:
                    raise ReconError(f'worker log: {capture.error}')
                if time.monotonic()-started >= settings['time_limit']:
                    result['status'] = 'timeout'
                    break
                if stopped(config):
                    result['status'] = 'interrupted'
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
            ended = False
            try:
                if proc:
                    reason = w.end_group(proc)
                    ended = reason is None
                    if reason:
                        result.update(status='failed', reason=reason)
                    result['exit_status'] = proc.returncode
                    if proc.returncode is not None and proc.returncode < 0:
                        result['signal'] = signal.Signals(-proc.returncode).name
            finally:
                if guard:
                    release(guard, ended)
            reply = None
            if capture:
                capture.finish()
                result.update(log_truncated=capture.truncated, tokens=tokens(settings, capture.token_tail))
                if capture.error:
                    raise ReconError(f'worker log: {capture.error}')
                if capture.thread is not None and not capture.eof:
                    result.update(status='escaped', reason='worker pipe did not reach EOF at drain deadline; create a new job')
                if settings['answer'] == 'json' and capture.thread is not None and result['status'] in ('completed', 'failed'):
                    reply = json_answer(settings, capture.stdout_data, stdout_limit, answer_bytes)
                    if 'tokens_keys' in settings:
                        result['tokens'] = reply['tokens']
                    if reply['reason'] and (result['status'] == 'completed' or reply['reported']):
                        # The exit status alone does not make an answer.
                        result.update(status='failed', reason=result.get('reason') or reply['reason'])
                match = (re.search(settings.get('limit_pattern', ''), capture.kept.decode(errors='replace'))
                         if settings.get('limit_pattern') and result['status'] in ('completed', 'failed') and
                         (result['exit_status'] is not None and result['exit_status'] > 0 or reply and reply['reported'])
                         else None)
                if match:
                    result.update(status='limited', limit_message=shorten(match[0], 8192))
                    w.pause(config, model, started=began)
                else:
                    w.clear_pause(config, model)
            result['seconds'] = round(time.monotonic()-started, 6)
            if result['status'] == 'completed':
                if settings['answer'] == 'file':
                    answer = w.job_read(work, work/'answer.txt', answer_bytes).decode('utf-8')
                elif settings['answer'] == 'json':
                    answer = reply['answer']
                else:
                    if len(capture.stdout_data) > answer_bytes:
                        raise ReconError('chat answer: stdout byte limit exceeded')
                    answer = capture.stdout_data.decode('utf-8')
                result['answer'] = answer
                if receive is not None:
                    receive(dict(result, cleanup=work.name))
        except (ReconError, UnicodeError, OSError) as error:
            result.update(status='failed', reason=str(error))
        finally:
            try:
                if work is not None:
                    sweep_request(config, work)
            except (ReconError, OSError) as error:
                result.update(status='failed', reason=f'chat request cleanup: {work.name if work else "requests"}: {error}')
            finally:
                # A folder that could not be removed is a leftover from here on.
                if owner is not None:
                    os.close(owner)
                if slot is not None and held:
                    slot.release()
            if result['status'] != 'completed':
                result.pop('answer', None)
    return result, interrupted


def run_chat(config, tier, model, folder, compare):
    folder = w.job_path(config, folder)
    with reservation(config, folder) as slot:
        metadata, _ = w.validate_run(config, tier, model, folder)
        try:
            return _run_chat(config, tier, model, folder, compare, metadata, slot)
        except (KeyboardInterrupt, CommandInterrupted):
            metadata['status'] = 'interrupted'
            w.save_job(folder, metadata)
            raise
        except Exception as error:
            # Keep a pending answer for replay. Failures after a paid request cannot
            # bypass inspection or usage replay and launch again on resume.
            metadata.update(status='failed', reason=str(error))
            w.save_job(folder, metadata)
            raise


def receipt_path(config, pending):
    name = pending['receipt']
    base = config.root/'state/answers'
    if base.is_symlink() or not re.fullmatch('[0-9a-f]{32}', name):
        raise ReconError('chat: invalid receipt location')
    return base/(name+'.json')


def pending_candidates(config, folder, metadata, pending, record):
    """An answer and its usage reach disk together before the parser runs."""
    if 'receipt' not in pending:
        # Older manifests already contain parsed candidates.
        return pending.get('candidates', {})
    path = receipt_path(config, pending)
    if record['status'] == 'running' and not path.exists():
        return {}
    limit = pending['answer_bytes']
    # JSON escaping takes up to six bytes per UTF-8 input byte.
    try:
        response = json.loads(w.bounded_read(path, 6*limit+1024*1024))
        answer = response.pop('answer')
        digest = hashlib.sha256(answer.encode()).hexdigest()
    except (AttributeError, KeyError, TypeError, ValueError) as error:
        raise ReconError('chat: invalid answer receipt') from error
    if record.get('answer_sha256', digest) != digest or response.get('status') != 'completed':
        raise ReconError('chat: changed answer receipt')
    cleanup = response.pop('cleanup', None)
    if record['status'] == 'running':
        record.update(response, answer_sha256=digest, receipt=pending['receipt'])
        metadata.pop('answer_head', None)
        w.save_job(folder, metadata)
    if cleanup and cleanup in request_leftovers(config):
        # A command may have exited just before the coordinator stopped.
        # Only its own private directory can be due for cleanup here.
        if not re.fullmatch(r'request-[a-z0-9_]+', cleanup):
            raise ReconError('chat: invalid request directory')
        sweep_request(config, config.root/'state/requests'/cleanup)
    names = labels(metadata)
    requested = {names[f]: f for f in pending['functions']}
    details = {}
    try:
        candidates, record['unknown_ids'] = parse(answer, requested, limit, details)
        details['header_requests'] = {requested[label]: value
                                      for label, value in details['header_requests'].items()}
        record.update(details)
    except ReconError as error:
        record.update(reason=str(error), malformed=True)
        candidates = {}
    if len(candidates)+len(record.get('header_requests', {})) < len(requested):
        metadata['answer_head'] = shorten(answer, 8192)
    return {requested[label]: value for label, value in candidates.items()}


def _run_chat(config, tier, model, folder, compare, metadata, slot):
    folder = w.job_path(config, folder)
    w.clean_job_temporaries(folder, metadata)
    w.recover_results(folder, metadata)
    w.flush_rows(config, folder, metadata)
    w.inspect_job(folder, metadata, metadata['attempts'])
    record_usage(config, folder, metadata)
    last = dict(status='completed', seconds=0)
    resuming_pending = bool(metadata.get('chat_pending'))
    bounded = automatic(metadata)
    with w.compare_area(config) as area:
        while True:
            pending = metadata.get('chat_pending')
            if pending:
                record = metadata['runs'][pending['run']]
                candidates = (pending_candidates(config, folder, metadata, pending, record)
                              if record['status'] in ('running', 'completed') else {})
                if record['status'] == 'running':
                    record.update(status='interrupted', tokens=None, seconds=0, delivery_uncertain=True,
                                  reason='No durable answer. Request delivery and cost are unknown.')
                if record['status'] == 'completed' or record.get('consume_attempt'):
                    for function in pending['functions']:
                        if function in record.get('header_requests', {}):
                            continue
                        # The request stores attempt numbers; replay cannot allocate another.
                        number = pending['numbers'][function]
                        content = candidates.get(function)
                        w.evaluate(config, folder, metadata, record['model'], function, number,
                                   (content or '').encode(), compare, record['seconds'], area, missing=content is None, create=True)
                record['exact_functions'] = sum(w.is_exact(metadata['results'][f'{f}/{pending["numbers"][f]}']['verdict'])
                                                for f in pending['functions'] if record['status'] == 'completed'
                                                and f not in record.get('header_requests', {}))
                metadata.pop('chat_pending')
                w.save_job(folder, metadata)
                record_usage(config, folder, metadata)
                w.inspect_job(folder, metadata, metadata['attempts'])
                last = record
                if record['status'] not in ('completed', 'interrupted') and not resuming_pending and not (
                        bounded and record['status'] == 'truncated'):
                    metadata['status'] = record['status']
                    w.save_job(folder, metadata)
                    return record
                resuming_pending = False
            # Check the durable record after settling any pending reply. A
            # restart between settlement and this decision must not resend.
            if bounded and metadata['runs']:
                if metadata['runs'][-1]['status'] == 'truncated':
                    metadata.update(status='truncated', reason=TRUNCATED)
                    w.save_job(folder, metadata)
                    return dict(metadata['runs'][-1], reason=TRUNCATED)
                if compare.repeated(metadata):
                    metadata.update(status='failed', reason=REPEATED)
                    w.save_job(folder, metadata)
                    return dict(last, status='failed', reason=REPEATED)
            requested = {f for r in metadata['runs'] for f in r.get('header_requests', {})}
            open_functions = [f for f in w.open_functions(metadata) if f not in requested]
            if not open_functions:
                exact = all(any(w.is_exact(v['verdict']) for k, v in metadata['results'].items() if k.split('/')[0] == f)
                            for f in metadata['functions'])
                metadata['status'] = 'completed' if exact else 'failed'
                if requested:
                    metadata['reason'] = 'header change requested'
                    last = dict(last, reason=metadata['reason'])
                w.save_job(folder, metadata)
                return dict(last, status=metadata['status'])
            if metadata.get('task') and len(metadata['runs']) >= metadata['attempts']:
                metadata.update(status='failed', reason='request budget exhausted')
                w.save_job(folder, metadata)
                return dict(last, status='failed', reason=metadata['reason'])
            # A pending comparison can finish even if the credential has expired.
            # Resolve again only when another request is actually necessary.
            if isinstance(metadata.get('task'), dict) and metadata['task']['context'] != compare.context:
                metadata.update(status='failed', reason='inputs changed since packet creation')
                w.save_job(folder, metadata)
                return dict(last, status='failed', reason=metadata['reason'])
            # Pending replies and their usage have been recovered above. Only
            # an automatic single-function comparison may stop a new request.
            if (metadata.get('task') and getattr(compare, 'prior_attempts', None) is not None
                    and compare.stagnation(metadata)):
                metadata.update(status='failed', reason=compare.stall_reason)
                w.save_job(folder, metadata)
                return dict(last, status='failed', reason=metadata['reason'])
            w.validate_run(config, tier, model, folder)
            if config.data['models'][model]['kind'] != 'chat':
                raise ReconError('chat: pending answer recovered, resume with the selected agent')
            if metadata.get('task'):
                require_budget(config, model)
            # Publish the pending identity and its capacity reservation together.
            # Network calls and comparisons run outside this section.
            with accounting:
                record_usage(config, folder, metadata)
                reserve = check_capacity(config, folder, metadata, model, open_functions)
                try:
                    capture = {}
                    request = compose(config, folder, metadata, open_functions, capture=capture,
                                      guide=getattr(compare, 'instruction_guide', None))
                except (ReconError, OSError, UnicodeError) as error:
                    metadata.update(status='failed', reason=str(error))
                    w.save_job(folder, metadata)
                    return dict(last, model=model, status='failed', reason=str(error))
                settings = config.data['models'][model]
                output_limit = None
                if bounded:
                    output_limit = min(AUTO_OUTPUT_LIMIT, settings['max_output_tokens'])
                    settings = dict(settings, max_output_tokens=output_limit)
                hold = None
                if (model in getattr(config, 'automatic_models', ())
                        and settings.get('key') in config.data.get('spending', {}).get('daily_limits', {})):
                    hold = request_bound(settings, request)
                reason = budget_reason(config, model, reserve=hold or 0)
                if reason:
                    metadata.update(status='budget', reason=reason)
                    w.save_job(folder, metadata)
                    return dict(last, model=model, status='budget', reason=reason)
                pending = dict(run=len(metadata['runs']), functions=open_functions,
                               receipt=uuid.uuid4().hex, answer_bytes=config.data['chat']['answer_bytes'],
                               numbers={f: 1+sum(k.split('/')[0] == f for k in metadata['results']) for f in open_functions})
                record = dict(model=model, model_value=config.local['models'][model]['model'], kind='chat', started=time.time(), status='running', seconds=0,
                              functions=open_functions, exact_functions=0)
                if config.data['models'][model].get('transport', 'http') == 'http':
                    record['key_name'] = config.data['models'][model]['key']
                    if bounded and (experiment := metadata['task'].get('prompt_experiment')):
                        record['prompt'] = auto_experiment.observation(
                            experiment, settings, RULES+AUTO_RULE, request, capture['packet'])
                elif 'daily_requests' in config.data['models'][model]:
                    # The request counts toward the bound of the day on which it starts.
                    record['day'] = day(record['started'])
                if bounded:
                    record['output_limit'] = output_limit
                metadata['chat_pending'] = pending
                metadata['runs'].append(record)
                metadata['status'] = 'running'
                metadata.pop('reason', None)
                receipt = receipt_path(config, pending)
                w.save_job(folder, metadata)
                slot.start(pending, record, reserve, hold)

            def receive(reply):
                w.atomic_json(receipt, reply)
            try:
                if config.data['models'][model].get('transport', 'http') == 'http':
                    from .http_chat import send
                    prefix = fixed_prefix(config, metadata)
                    result, interrupted = send(config, model, prefix, request[len(prefix):],
                                               trial=metadata.get('trial_model') == model,
                                               receive=receive, slot=slot, output_limit=output_limit)
                    result['consume_attempt'] = result['status'] == 'truncated' or (
                        not metadata.get('task') and result['status'] == 'failed' and result.get('error_class') == 'http')
                else:
                    result, interrupted = command(config, model, request, trial=metadata.get('trial_model') == model,
                                                  receive=receive)
            except Exception as error:
                if receipt.exists():
                    raise
                record.update(status='failed', reason=str(error), tokens=None)
                metadata['status'] = 'failed'
                metadata.pop('chat_pending')
                w.save_job(folder, metadata)
                record_usage(config, folder, metadata)
                raise
            if result['status'] == 'budget' and result.get('sends') == 0 or result.get('tier_unavailable'):
                # A concurrent stop arrived after journalling, before the
                # transport opened, or the service tier refused every send for
                # its capacity. No charge or attempt has been incurred. A step
                # of a task waits like a paused route; other jobs pass to the next entry.
                metadata['runs'].pop()
                metadata.pop('chat_pending')
                status = 'budget' if metadata.get('task') else result['status']
                metadata.update(status=status, reason=result['reason'])
                w.save_job(folder, metadata)
                if interrupted:
                    raise interrupted
                return dict(result, status=status)
            if result['status'] == 'completed':
                # The already journalled id recovers a crash immediately after
                # this rename, even before the job manifest changes again.
                if not receipt.exists():
                    w.atomic_json(receipt, result)
                if interrupted:
                    raise interrupted
                continue
            record.update(result)
            metadata.pop('answer_head', None)
            if interrupted:
                record['delivery_uncertain'] = True
            if not record.get('consume_attempt'):
                metadata['status'] = record['status']
                metadata.pop('chat_pending')
            w.save_job(folder, metadata)
            if not record.get('consume_attempt'):
                record_usage(config, folder, metadata)
            if interrupted:
                metadata['status'] = 'interrupted'
                w.save_job(folder, metadata)
                raise interrupted
            if not record.get('consume_attempt'):
                return record
