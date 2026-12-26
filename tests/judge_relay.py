"""A judge host for tests: the real worker as a local process, behind a relay which fails like a connection.

usage: judge_relay.py MODE COUNT CODE
MODE pass forwards every frame. After COUNT answers of the worker: die ends worker and relay, silent
forwards nothing more, damage changes one byte of the next answer, rows changes the rows of every later
answer and gives the changed frame a correct hash, result does the same with the compressed result of a unit.
stall reads nothing more from the client once the worker gave COUNT answers and stays, as a host whose worker
stopped while its connection lives.
"""
import hashlib
import json
import subprocess
import sys
import threading
import time
import zlib

mode, count, code = sys.argv[1], int(sys.argv[2]), sys.argv[3]
worker = subprocess.Popen([sys.executable, '-I', '-B', '-c', code], stdin=subprocess.PIPE, stdout=subprocess.PIPE)


stalled = threading.Event()


def forward():
    while True:
        if stalled.is_set():
            time.sleep(3600)
        data = sys.stdin.buffer.read1(1 << 16)
        if not data:
            break
        try:
            worker.stdin.write(data)
            worker.stdin.flush()
        except OSError:
            break
    try:
        worker.stdin.close()
    except OSError:
        pass


threading.Thread(target=forward, daemon=True).start()
out, answers = sys.stdout.buffer, 0
while True:
    head = worker.stdout.read(41)
    if len(head) != 41:
        break
    payload = worker.stdout.read(int.from_bytes(head[:8], 'big'))
    if answers >= count:
        if mode == 'die':
            worker.kill()
            sys.exit(1)
        if mode == 'silent':
            continue
        if mode == 'damage':
            payload = payload[:-1]+bytes([payload[-1] ^ 1])
        if mode == 'rows':
            value = json.loads(payload)
            if 'item' in value and value['rows']:
                value['rows'][0][4] = 12.5
                payload = json.dumps(value).encode()
                head = len(payload).to_bytes(8, 'big')+head[8:9]+hashlib.sha256(payload).digest()
        if mode == 'result' and head[8:9] == b'Z':
            value = json.loads(zlib.decompress(payload))
            if value.get('result'):
                value['result']['report']['state'] = 'changed on the way'
                payload = zlib.compress(json.dumps(value).encode())
                head = len(payload).to_bytes(8, 'big')+head[8:9]+hashlib.sha256(payload).digest()
    if mode == 'stall' and answers+1 >= count:
        stalled.set()
    out.write(head+payload)
    out.flush()
    answers += 1
sys.exit(worker.wait())
