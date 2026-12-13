"""Deterministic offline submissions. Only the coordinator runs the real judge."""
import json
from pathlib import Path
import subprocess
import sys

bodies = json.loads(sys.argv[2])
if sys.argv[1] == 'chat':
    request = sys.stdin.read()
    number = int('Compare differences:' in request)
    print('## F1\n```cpp\n'+bodies[number]+'\n```')
else:
    function, = json.loads(Path('job.json').read_bytes())['functions']
    for body in bodies:
        Path('work/body.cpp').write_text(body)
        result = subprocess.check_output(['./try.sh', function, 'work/body.cpp'], text=True)
        print(result)
        if result.splitlines()[0].endswith('% exact'):
            break
