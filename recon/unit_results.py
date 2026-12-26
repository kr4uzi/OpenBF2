"""The result of one unit of a production measurement as plain data (match.plain).

Standard library and match only. The local judge processes of a measurement and the workers on judge hosts run
this file unchanged. A request names the SHA-256 of the original, the file record, the kind of the unit, the
appended symbols of the measurement and its runtime provider:

    dict(task='unit', program=..., sha256=..., record=..., kind='source' or 'library',
         appended=[[table, index], ...], runtime=None or dict(record=..., sha256=..., size=...))

A local request also names the path of the provider; a judge host receives the bytes of the provider once.
"""
import hashlib
from pathlib import Path

from match import ELF, plain

_program = _measurement = _digest = None
# Runtime providers by SHA-256. One object each, so that the proof of a provider is made once per process.
_providers = {}


def load(path):
    """Read the original once per process."""
    use(ELF.read(path))


def use(program, measurement=None):
    """Judge with an original which the process has already read, and its measurement if it has one."""
    global _program, _measurement, _digest
    from match.measurement import Measurement
    _program = program
    _measurement = measurement if measurement is not None else Measurement(program)
    _digest = hashlib.sha256(program.data).hexdigest()
    _providers.clear()


def provide(data):
    """Keep the bytes of a runtime provider. Its SHA-256."""
    digest = hashlib.sha256(data).hexdigest()
    if digest not in _providers:
        _providers[digest] = ELF(data)
    return digest


def provided(digest):
    return digest in _providers


def judge(data, request):
    """The plain result of one unit, or None: then the measurement judges that unit itself.

    Every failure of the judge, also one which the measurement raises, gives None, so that the measurement
    raises it in its own process. A request for another original or provider is an error.
    """
    if request['program'] != _digest or hashlib.sha256(data).hexdigest() != request['sha256']:
        raise ValueError('unit request for other bytes')
    runtime = request['runtime']
    if runtime is not None:
        if runtime['sha256'] not in _providers:
            raise ValueError('unit request names an unknown runtime provider')
        runtime = runtime['record'], _providers[runtime['sha256']]
    appended = {(table, index) for table, index in request['appended']}
    try:
        obj = ELF(data)
        if request['kind'] == 'library':
            return plain.other(_measurement, obj, request['record'], appended)
        return plain.source(_measurement, obj, request['record'], appended, runtime)
    except Exception:
        return None


def judge_item(item):
    """A local judge process: item is (path of the object, request, stamp)."""
    path, request, _ = item
    runtime = request['runtime']
    if runtime is not None and not provided(runtime['sha256']):
        if provide(Path(runtime['path']).read_bytes()) != runtime['sha256']:
            raise ValueError('the runtime provider changed during the measurement')
    return judge(Path(path).read_bytes(), request)
