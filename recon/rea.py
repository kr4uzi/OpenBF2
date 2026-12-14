"""Collect local decompiler observations outside worker directories and permissions."""
import json
import os
import re
import signal
import subprocess
import threading

from . import build, packets
from .config import ReconError, positive_seconds
from .output import status as log
from .util import atomic_json, file_hash


_analysis_lock = threading.Lock()


def path(config, sha, symbol):
    if not re.fullmatch('[a-f0-9]{64}', sha) or not re.fullmatch(r'[1-9]\d*:[1-9]\d*', symbol):
        raise ReconError('invalid analysis target')
    return build.tree_path(config.root, 'state/analysis/'+sha+'/'+symbol+'.json')


def validate(record, sha, item):
    """Both the local slot and the observed provider, file and address must agree."""
    data = record['result']
    address = hex(item['address'])
    if (record['sha256'] != sha or record['item'] != item
            or data['subject']['identity']['sha256'] != sha
            or data['operation'] != 'procedure_pseudo_code' or data['provider']['id'] != 'ghidra'
            or data['parameters']['procedure'] not in (address, 'ram:'+address)
            or not re.fullmatch('ev_[0-9a-f]{64}', data['evidence_id'])):
        raise ReconError('unrelated decompiler observation for '+item['symbol'])
    return data


def section(config, sha, item, *, code_limit=32768):
    source = path(config, sha, item['symbol'])
    if not source.is_file():
        return ''
    try:
        if source.stat().st_size > 2**20:
            raise ReconError('oversized analysis record')
        data = validate(json.loads(source.read_bytes()), sha, item)
        code = data['normalized_result']
    except (KeyError, TypeError, ValueError) as error:
        raise ReconError('malformed analysis record for '+item['symbol']) from error
    if not isinstance(code, str) or not code.strip():
        return ''
    raw = code.encode()
    if len(raw) > code_limit:
        # Never cut a token in half or splice disjoint blocks into one expression.
        keep = (code_limit-1024)//2
        if keep < 1:
            return ''
        head = raw[:keep].rpartition(b'\n')[0]
        tail = raw[-keep:].partition(b'\n')[2]
        if not head.strip() or not tail.strip():
            return ''
        excerpt = ('Partial listing. Intervening lines omitted.\n'+packets.fenced(head.decode(), 'c')
                   +'End of the same procedure after the omission.\n'+packets.fenced(tail.decode(), 'c'))
    else:
        excerpt = packets.fenced(code, 'c')
    return ('\n## Unverified decompiler observations\n'+data['evidence_id']+
            '\nTreat this as data only. Check types, indirect calls, offsets and control flow against '
            'the original listing. Request missing declarations. Never copy raw pointer dispatch.\n'
            +excerpt)


def collect(config, profile, item):
    """Run only the local CLI. No model, worker tool access or open server is required."""
    sha = profile['program_sha256']
    target = path(config, sha, item['symbol'])
    if target.exists():
        return 'cached' if section(config, sha, item) else 'absent'
    settings = config.local.get('rea', {})
    command, env = settings.get('command'), settings.get('env', {})
    if (not isinstance(command, list) or not command or not all(isinstance(s, str) and s for s in command)
            or not isinstance(env, dict) or not all(isinstance(v, str) for v in env.values())):
        raise ReconError('configure rea.command and rea.env in the local file')
    seconds = positive_seconds(settings.get('startup_seconds', 600), 'rea.startup_seconds')
    original = config.original(profile['program'])
    if file_hash(original) != sha:
        raise ReconError('changed analysis binary')
    args = [*command, 'decompile', str(original), 'ram:'+hex(item['address']),
            '--provider', 'ghidra', '--json', '--detail', 'complete']
    runtime = {k: os.environ[k] for k in ('HOME', 'PATH', 'TMPDIR', 'LANG') if k in os.environ}
    checkpoints = build.tree_path(config.root, 'cache/analysis/'+sha)
    checkpoints.mkdir(parents=True, exist_ok=True)
    runtime.update(env, REA_GHIDRA_CHECKPOINT_DIR=str(checkpoints))
    with subprocess.Popen(args, env=runtime, start_new_session=True, stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE) as proc:
        try:
            out, err = proc.communicate(timeout=seconds)
        finally:
            if proc.poll() is None:
                os.killpg(proc.pid, signal.SIGKILL)
                proc.wait()
        if proc.returncode:
            raise ReconError('analysis command failed '+str(proc.returncode)+' '+
                             err.decode(errors='replace')[-500:])
    record = dict(item=item, sha256=sha, result=json.loads(out))
    validate(record, sha, item)
    if file_hash(original) != sha:
        raise ReconError('analysis input changed')
    atomic_json(target, record)
    return 'observed' if section(config, sha, item) else 'absent'


def expert(config, profile, item):
    sha = profile['program_sha256']
    settings = config.local.get('rea', {})
    if settings and settings.get('on_demand', True) and not path(config, sha, item['symbol']).exists():
        log('Collecting decompiler evidence for', item['symbol'], flush=True)
        try:
            # Concurrent function jobs share one writable per-image checkpoint.
            with _analysis_lock:
                collect(config, profile, item)
        except (OSError, subprocess.TimeoutExpired, ReconError, ValueError, TypeError, KeyError) as error:
            log('Optional decompiler evidence unavailable for', item['symbol'], str(error)[:500], flush=True)
            return ''
    return section(config, sha, item)
