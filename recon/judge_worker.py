"""The judge worker on a judge host: it judges objects with the code which the client sent.

Standard library only. The client starts LOADER over SSH (in tests as a local process). LOADER reads the
first frame, which holds this file, the match package, recon/bulk_rows.py and recon/unit_results.py, and runs
serve(). The code is kept in memory and imported from there; nothing of it is written to the host. The worker
answers with the hashes of the code it runs, of the original it loaded and with its Python version, then
judges one object per request until its input ends: the rows of a corpus object (bulk_rows), or the plain
result of a unit of a production measurement (unit_results), whose answer is compressed.

A frame is a length of 8 bytes, a kind byte, the SHA-256 of the payload and the payload. JSON frames carry
data, byte frames objects and the original, compressed with zlib or not. Nothing is unpickled or evaluated.
"""
import hashlib
import importlib.abc
import importlib.util
import json
import os
from pathlib import Path
import platform
import re
import stat
import sys
import tempfile
import threading
import time
import zlib

PROTOCOL = 2
JSON, RAW, ZLIB = b'J', b'B', b'Z'
_HEAD = 8+1+32
MAX_JSON = 64 << 20
MAX_BYTES = 256 << 20
# Originals of other clients stay beside the current one, up to these bounds. Unused ones go first.
KEEP_ORIGINALS = 4
KEEP_BYTES = 512 << 20
# Leftovers of an interrupted worker: partial uploads and work folders of ended processes.
STALE_SECONDS = 3600
# A worker which waits this long for a request or for bytes ends, also when its connection was lost without
# notice.
IDLE_SECONDS = 7200

# Runs on the host as python3 -I -S -B -c LOADER. It checks the first frame and starts serve() from it.
LOADER = '''import hashlib,json,sys
i=sys.stdin.buffer
h=i.read(41)
n=int.from_bytes(h[:8],'big')
if len(h)!=41 or h[8:9]!=b'J' or n>%d:sys.exit('judge worker: invalid first frame')
d=i.read(n)
if len(d)!=n or hashlib.sha256(d).digest()!=h[9:]:sys.exit('judge worker: damaged first frame')
b=json.loads(d)
m={'__name__':'judge_worker'}
exec(compile(b['files']['judge_worker.py'],'judge_worker.py','exec'),m)
sys.exit(m['serve'](b,i,sys.stdout.buffer))
''' % MAX_JSON


class Refused(Exception):
    """A frame or a request which the protocol does not allow."""


def digest(value):
    """recon.util.digest, which build.judge_hash uses."""
    return hashlib.sha256((json.dumps(value, sort_keys=True, indent=2, ensure_ascii=True)+'\n').encode()).hexdigest()


def text_hash(text):
    return hashlib.sha256(text.encode('utf-8')).hexdigest()


def code_hashes(files):
    """The hashes which the client compares: the match package as build.judge_hash, the rows and unit modules, this file."""
    judge = {name.removeprefix('match/'): text_hash(text) for name, text in files.items() if name.startswith('match/')}
    return dict(judge=digest(judge), rows=text_hash(files['bulk_rows.py']), units=text_hash(files['unit_results.py']),
                worker=text_hash(files['judge_worker.py']))


def write(stream, kind, payload):
    if kind == JSON:
        payload = json.dumps(payload, separators=(',', ':'), allow_nan=False).encode()
    stream.write(len(payload).to_bytes(8, 'big')+kind+hashlib.sha256(payload).digest())
    stream.write(payload)
    stream.flush()


def _exactly(stream, size):
    data = stream.read(size)
    if data is None or len(data) != size:
        raise EOFError('judge worker: truncated frame')
    return data


def read(stream, kinds, *, end=False):
    """(kind, value) of the next frame: parsed JSON, or the bytes of a byte frame as sent.

    end: the input may end before the frame, which returns (None, None).
    """
    head = stream.read(_HEAD)
    if not head and end:
        return None, None
    if not head or len(head) != _HEAD:
        raise EOFError('judge worker: truncated frame')
    size, kind = int.from_bytes(head[:8], 'big'), head[8:9]
    if kind not in kinds or size > (MAX_JSON if kind == JSON else MAX_BYTES):
        raise Refused('judge worker: unexpected frame')
    payload = _exactly(stream, size)
    if hashlib.sha256(payload).digest() != head[9:]:
        raise Refused('judge worker: damaged frame')
    if kind != JSON:
        return kind, payload
    return kind, parse(payload)


def parse(payload):
    """The value of JSON bytes. NaN and infinities are refused."""
    try:
        return json.loads(payload, parse_constant=_constant)
    except ValueError:
        raise Refused('judge worker: invalid JSON frame') from None


def _constant(name):
    raise ValueError(name)


def unpack(kind, payload, size):
    """The bytes of a byte frame, at most size bytes after decompression."""
    if kind == RAW:
        return payload
    inflate = zlib.decompressobj()
    try:
        data = inflate.decompress(payload, size+1)
    except zlib.error:
        raise Refused('judge worker: damaged compressed frame') from None
    if not inflate.eof or inflate.unconsumed_tail or inflate.unused_data:
        raise Refused('judge worker: damaged compressed frame')
    return data


def received(stream, sha256, size):
    """The bytes of the next byte frame, checked against the announced hash and size."""
    kind, payload = read(stream, (RAW, ZLIB))
    data = unpack(kind, payload, size)
    if len(data) != size or hashlib.sha256(data).hexdigest() != sha256:
        raise Refused('judge worker: received bytes differ from their hash')
    return data


class _Sources(importlib.abc.MetaPathFinder, importlib.abc.Loader):
    """Imports the match package and the rows module from the received texts, before any other place."""

    def __init__(self, files):
        self.files = files

    def _name(self, fullname):
        if fullname == 'match':
            return 'match/__init__.py'
        if fullname in ('bulk_rows', 'unit_results'):
            return fullname+'.py'
        if fullname.startswith('match.') and fullname.count('.') == 1:
            return 'match/'+fullname[6:]+'.py'
        return None

    def find_spec(self, fullname, path=None, target=None):
        name = self._name(fullname)
        if name is None or name not in self.files:
            return None
        return importlib.util.spec_from_loader(fullname, self, origin=name, is_package=fullname == 'match')

    def create_module(self, spec):
        return None

    def exec_module(self, module):
        exec(compile(self.files[module.__spec__.origin], module.__spec__.origin, 'exec'), module.__dict__)


def private(path):
    """Create a folder of the account with mode 700, or accept one which already is."""
    try:
        os.mkdir(path, 0o700)
    except FileExistsError:
        pass
    info = os.lstat(path)
    if not stat.S_ISDIR(info.st_mode) or info.st_uid != os.getuid() or stat.S_IMODE(info.st_mode) != 0o700:
        raise Refused('judge worker: '+str(path)+' is not a private folder of this account')
    return Path(path)


def _alive(pid):
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except OSError:
        return True
    return True


def clean(root, keep):
    """Remove leftovers of ended workers and the originals beyond the bounds, the longest unused first.

    Only names which workers create are touched: a work folder of tempfile.mkdtemp which holds at most an
    object. Another worker can remove the same entry at the same time.
    """
    now = time.time()
    for path in root.iterdir():
        found = re.fullmatch(r'work-(\d+)-[a-z0-9_]{8}', path.name)
        try:
            info = path.lstat()
            if (found and stat.S_ISDIR(info.st_mode) and now-info.st_mtime > STALE_SECONDS and not _alive(int(found[1]))
                    and {item.name for item in path.iterdir()} <= {'unit.o'}):
                (path/'unit.o').unlink(missing_ok=True)
                path.rmdir()
        except OSError:
            pass
    entries = []
    for path in (root/'originals').iterdir():
        try:
            info = path.lstat()
        except OSError:
            continue
        if stat.S_ISREG(info.st_mode):
            entries.append((info.st_mtime, info.st_size, path))
    kept, total = 0, 0
    for mtime, size, path in sorted(entries, reverse=True):
        if path.name.startswith('.part-'):
            if now-mtime > STALE_SECONDS:
                path.unlink(missing_ok=True)
        elif re.fullmatch('[0-9a-f]{64}', path.name) and path.name != keep:
            if kept >= KEEP_ORIGINALS-1 or total+size > KEEP_BYTES:
                path.unlink(missing_ok=True)
            else:
                kept, total = kept+1, total+size


def original(root, value, source, output):
    """The path of the original in the store, after its bytes were checked. A missing one is asked for."""
    folder = private(root/'originals')
    path = folder/value['sha256']
    try:
        with open(path, 'rb') as stream:
            present = stream.read(value['size']+1)
    except FileNotFoundError:
        present = None
    except OSError:
        # A folder or an unreadable file in its place goes aside under a name which clean() knows.
        present = None
        try:
            os.replace(path, folder/('.part-aside-%d-%d' % (os.getpid(), time.time_ns())))
        except FileNotFoundError:
            pass
    if present is not None and len(present) == value['size'] and hashlib.sha256(present).hexdigest() == value['sha256']:
        os.utime(path)
        return path
    write(output, JSON, dict(need='original'))
    data = received(source, value['sha256'], value['size'])
    descriptor, temporary = tempfile.mkstemp(dir=folder, prefix='.part-')
    try:
        with os.fdopen(descriptor, 'wb') as stream:
            stream.write(data)
        os.replace(temporary, path)
    except BaseException:
        Path(temporary).unlink(missing_ok=True)
        raise
    return path


def _orphaned(parent, waiting):
    """End the worker when the connection which started it is gone, also in the middle of a judgment."""
    while True:
        time.sleep(2)
        since = waiting[0]
        if os.getppid() != parent or since is not None and time.monotonic()-since > IDLE_SECONDS:
            os._exit(3)


def _digest(value):
    return isinstance(value, str) and re.fullmatch('[0-9a-f]{64}', value) is not None


def _bytes(value):
    """{sha256, size} of a byte frame which follows."""
    return (isinstance(value, dict) and set(value) == {'sha256', 'size'} and _digest(value['sha256'])
            and type(value['size']) is int and 0 <= value['size'] <= MAX_BYTES)


def _unit(value, sha256):
    """The request of unit_results for the object of the frame."""
    runtime = value.get('runtime') if isinstance(value, dict) else None
    return (isinstance(value, dict) and set(value) == {'task', 'program', 'sha256', 'record', 'kind', 'appended', 'runtime'}
            and value['task'] == 'unit' and _digest(value['program']) and value['sha256'] == sha256
            and type(value['record']) is int and value['kind'] in ('source', 'library')
            and type(value['appended']) is list and all(type(e) is list and len(e) == 2 and all(type(v) is int for v in e)
                                                        for e in value['appended'])
            and (runtime is None or isinstance(runtime, dict) and set(runtime) == {'record', 'sha256', 'size'}
                 and type(runtime['record']) is int and _bytes(dict(sha256=runtime['sha256'], size=runtime['size']))))


def _request(value):
    """A corpus object (record) or a unit with an optional runtime provider (unit, provider)."""
    fields = {'item', 'sha256', 'size'}
    if (not isinstance(value, dict) or set(value) not in (fields | {'record'}, fields | {'unit', 'provider'})
            or any(type(value[k]) is not int for k in ('item', 'size', 'record') if k in value)
            or not _bytes(dict(sha256=value['sha256'], size=value['size']))
            or 'unit' in value and not (_unit(value['unit'], value['sha256'])
                                        and (value['provider'] is None or _bytes(value['provider'])))):
        raise Refused('judge worker: invalid request')
    return value


def serve(bundle, source, output):
    """Load the original, say what runs, then judge objects until the input ends. The exit status."""
    # Since when the worker waits for bytes; None while it judges.
    waiting = [time.monotonic()]
    threading.Thread(target=_orphaned, args=(os.getppid(), waiting), daemon=True).start()
    os.umask(0o077)
    try:
        files, value = bundle['files'], bundle['original']
        if (bundle.get('protocol') != PROTOCOL or not isinstance(files, dict)
                or any(not isinstance(k, str) or not isinstance(v, str) for k, v in files.items())
                or {'judge_worker.py', 'bulk_rows.py', 'unit_results.py', 'match/__init__.py'}-files.keys()
                or not isinstance(value, dict) or set(value) != {'sha256', 'size'}
                or not re.fullmatch('[0-9a-f]{64}', str(value['sha256'])) or type(value['size']) is not int
                or not 0 < value['size'] <= MAX_BYTES or not isinstance(bundle.get('root'), str)
                or not os.path.isabs(bundle['root'])):
            raise Refused('judge worker: invalid start frame')
        hashes = code_hashes(files)
        sys.meta_path.insert(0, _Sources(files))
        root = private(bundle['root'])
        path = original(root, value, source, output)
        waiting[0] = None
        write(output, JSON, dict(have='original'))
        clean(root, value['sha256'])
        import bulk_rows
        import unit_results
        bulk_rows.load(path)
        unit_results.use(bulk_rows._original, bulk_rows._measurement)
        loaded = hashlib.sha256(bulk_rows._original.data).hexdigest()
        write(output, JSON, dict(hello=PROTOCOL, original=loaded, python=platform.python_version(),
                                 implementation=platform.python_implementation(), **hashes))
        work = Path(tempfile.mkdtemp(dir=root, prefix='work-%d-' % os.getpid()))
        try:
            while True:
                waiting[0] = time.monotonic()
                kind, request = read(source, (JSON,), end=True)
                if kind is None:
                    return 0
                request = _request(request)
                data = received(source, request['sha256'], request['size'])
                if 'unit' in request:
                    if request['provider'] is not None:
                        unit_results.provide(received(source, request['provider']['sha256'], request['provider']['size']))
                    waiting[0] = None
                    answer = dict(item=request['item'], sha256=request['sha256'],
                                  result=unit_results.judge(data, request['unit']))
                    write(output, ZLIB, zlib.compress(json.dumps(answer, separators=(',', ':'), allow_nan=False).encode(), 1))
                    continue
                waiting[0] = None
                target = work/'unit.o'
                target.write_bytes(data)
                rows = bulk_rows.rows(str(target), request['record'])
                target.unlink()
                write(output, JSON, dict(item=request['item'], sha256=request['sha256'], rows=rows))
        finally:
            for item in work.iterdir():
                item.unlink()
            work.rmdir()
    except Exception as error:
        # The client drops the host and judges the open item elsewhere.
        try:
            write(output, JSON, dict(error=(type(error).__name__+': '+str(error))[:500]))
        except (OSError, ValueError):
            pass
        return 1
