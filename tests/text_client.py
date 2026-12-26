"""A stand-in for a text client: the request on standard input, one JSON object on standard output.

The last line of the request is a JSON object which says what this run does. Every run
leaves a start mark and, when it ends by itself, an end mark in the audit folder.
"""
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import time


def mark(audit, name, **values):
    path = audit/f'{name}-{os.getpid()}'
    temporary = audit/f'.{name}-{os.getpid()}'
    temporary.write_text(json.dumps(dict(values, pid=os.getpid(), time=time.time())))
    temporary.rename(path)


def main():
    audit = Path(sys.argv[1])
    spec = json.loads(sys.stdin.read().rsplit('\n', 1)[-1])
    mode = spec.get('mode', 'answer')
    child = None
    if mode == 'stubborn':
        signal.signal(signal.SIGTERM, signal.SIG_IGN)
    if spec.get('child'):
        # The child shares the group of this process and does not end on a polite request.
        # Its last argument only shows which test it belongs to.
        child = subprocess.Popen([sys.executable, '-c', 'import signal, time\n'
                                  'signal.signal(signal.SIGTERM, signal.SIG_IGN)\ntime.sleep(600)', str(audit)]).pid
    mark(audit, 'start', cwd=os.getcwd(), argv=sys.argv[2:], child=child)
    if spec.get('together'):
        # Answer only when this many runs are open at the same time.
        deadline = time.monotonic()+20
        while len(list(audit.glob('start-*'))) < spec['together']:
            if time.monotonic() > deadline:
                sys.exit('text client: the other runs did not start')
            time.sleep(.01)
    if mode in ('hang', 'stubborn'):
        time.sleep(600)
    time.sleep(spec.get('seconds', 0))
    if not Path('request.txt').is_file():
        mark(audit, 'lost')
        sys.exit('text client: the request folder is gone')
    usage = dict(input_tokens=3, cache_read_input_tokens=5, output_tokens=4)
    reply = dict(type='result', is_error=False, result=spec.get('text', 'ready'), usage=usage)
    status = 0
    if mode == 'limit':
        reply = dict(type='result', is_error=True, result='You have hit your usage limit.', api_error_status=429)
        status = 1
    elif mode == 'error':
        reply = dict(type='result', is_error=True, result='The selected model does not exist.', api_error_status=404)
        status = 1
    elif mode == 'tokens':
        usage['output_tokens'] = 'many'
    elif mode == 'environment':
        reply['result'] = json.dumps(dict(os.environ))
    if mode == 'garbage':
        sys.stdout.write('ready, but not as an object\n')
    elif mode == 'flood':
        sys.stdout.write('x'*spec['bytes'])
    else:
        sys.stdout.write(json.dumps(reply)+'\n')
    sys.stdout.flush()
    mark(audit, 'end')
    sys.exit(spec.get('exit', status))


if __name__ == '__main__':
    main()
