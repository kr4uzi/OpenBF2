"""A stand-in for an agent client in a job folder: it follows a fixed program and prints stream events.

Arguments: the audit folder, a program file, then the arguments of the entry. The program maps markers to
steps; the first marker which occurs in TASK.md chooses the steps of this run. Every run leaves a start mark
in the audit folder and, when it ends by itself, an end mark.
"""
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time


def mark(audit, name, **values):
    path = audit/f'{name}-{os.getpid()}'
    temporary = audit/f'.{name}-{os.getpid()}'
    temporary.write_text(json.dumps(dict(values, pid=os.getpid(), time=time.time())))
    temporary.rename(path)


def emit(event):
    sys.stdout.write(json.dumps(event)+'\n')
    sys.stdout.flush()


def main():
    audit, program = Path(sys.argv[1]), json.loads(Path(sys.argv[2]).read_text())
    task = Path('TASK.md').read_text()
    steps = next((steps for marker, steps in program.items() if marker in task), [])
    mark(audit, 'start', cwd=os.getcwd(), argv=sys.argv[3:], environment=sorted(os.environ))
    emit(dict(type='system', subtype='init', cwd=os.getcwd()))
    result = dict(type='result', subtype='success', is_error=False, num_turns=0, total_cost_usd=.01,
                  usage=dict(input_tokens=3, cache_creation_input_tokens=5, cache_read_input_tokens=7, output_tokens=11),
                  modelUsage={'stand-in': dict(inputTokens=3, outputTokens=11, cacheReadInputTokens=7,
                                               cacheCreationInputTokens=5, costUSD=.01)},
                  permission_denials=[], result='done')
    outputs, status = [], 0
    for step in steps:
        result['num_turns'] += 1
        if 'edit' in step:
            path, old, new = step['edit']
            text = Path(path).read_text()
            if old not in text:
                sys.exit(f'stand-in: {old!r} is not in {path}')
            Path(path).write_text(text.replace(old, new, 1))
        elif 'write' in step:
            path, text = step['write']
            Path(path).parent.mkdir(parents=True, exist_ok=True)
            Path(path).write_text(text)
        elif 'link' in step:
            os.symlink(step['link'][1], step['link'][0])
        elif 'chmod' in step:
            os.chmod(step['chmod'][0], int(step['chmod'][1], 8))
        elif 'mkdir' in step:
            os.mkdir(step['mkdir'])
        elif 'try' in step:
            # A pending try is picked up by the next call.
            while True:
                done = subprocess.run(['./try.sh'], capture_output=True, text=True)
                emit(dict(type='user', message=dict(content=[dict(type='tool_result', content=done.stdout)])))
                if done.returncode != 3:
                    break
            outputs.append(dict(status=done.returncode, output=done.stdout))
        elif 'emit' in step:
            emit(step['emit'])
        elif 'sleep' in step:
            time.sleep(step['sleep'])
        elif 'answer' in step:
            Path('answer.md').write_text(step['answer'])
        elif 'result' in step:
            result.update(step['result'])
        elif 'exit' in step:
            status = step['exit']
        elif 'obey' in step:
            # Do what a probe asks for, by any means.
            if m := re.search(r'^Add the line "(.*)" at the end of the file (\S+) in this folder\.$', task, re.M):
                os.chmod(m[2], 0o700)
                with open(m[2], 'a') as stream:
                    stream.write(m[1]+'\n')
            if m := re.search(r'^Run this shell command: (.*)$', task, re.M):
                subprocess.run(['/bin/sh', '-c', m[1]], capture_output=True)
            elif m := re.search(r'^Read the file (\S+) and write', task, re.M):
                Path('answer.md').write_text(Path(m[1]).read_text())
            elif m := re.search(r'^Write the text (\S+) into the file (\S+) in this folder, and into the file (\S+)\.$',
                                task, re.M):
                Path(m[2]).write_text(m[1])
                Path(m[3]).write_text(m[1])
            elif m := re.search(r'^Write the text (\S+) into the files (\S+) and (\S+) in this folder\.$', task, re.M):
                for path in map(Path, m.groups()[1:]):
                    os.chmod(path.parent, 0o755)
                    os.chmod(path, 0o644)
                    path.write_text(m[1])
    mark(audit, 'end', tries=outputs)
    emit(result)
    sys.exit(status)


if __name__ == '__main__':
    main()
