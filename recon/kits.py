"""Declarative additions to package-only kits; all paths use container semantics."""
from contextlib import contextmanager
import os
import re
import tomllib

from .config import ReconError, positive_seconds
from .packages import root_path, validate_symlinks
from .util import file_hash


def relative(value):
    if (not isinstance(value, str) or not value or '\\' in value or
            any(ord(c) < 32 or 127 <= ord(c) <= 159 or c in '\u2028\u2029' for c in value) or
            any(p in ('', '.', '..') for p in value.split('/'))):
        raise ReconError(f'kit: unsafe relative path {value!r}')
    return value


def load(source, entries):
    path = source/'expect.toml'
    if not path.exists():
        return {}
    try:
        kit = tomllib.loads(path.read_text()).get('kit', {})
    except (OSError, ValueError) as error:
        raise ReconError(f'kit description: {error}') from error
    if not isinstance(kit, dict):
        raise ReconError('kit: expected [kit] table')
    if not kit:
        return {}
    if kit.get('kind') not in ('tools', 'compiler'):
        raise ReconError('kit: kind must be tools or compiler')
    if set(kit)-{'kind', 'entries', 'links', 'sources', 'select', 'install', 'derived', 'runner', 'timeout'}:
        raise ReconError('kit: unknown keys')
    if 'timeout' in kit:
        positive_seconds(kit['timeout'], 'kit.timeout')
    if 'runner' in kit and 'timeout' in kit:
        raise ReconError('kit.timeout: refused beside kit.runner; use kit.runner.timeout')
    if 'runner' in kit:
        validate_runner(kit['runner'])
    rules = kit.get('derived', [])
    if not isinstance(rules, list):
        raise ReconError('kit: derived must be an array of tables')
    destinations = set()
    for rule in rules:
        if (not isinstance(rule, dict) or set(rule) != {'kind', 'source', 'destination'} or
                rule['kind'] != 'wine-builtin'):
            raise ReconError('kit: invalid derived file rule')
        relative(rule['source'])
        relative(rule['destination'])
        key = rule['destination'].casefold()
        if key in destinations:
            raise ReconError('kit: duplicate derived destination')
        destinations.add(key)
    kinds = kit.get('entries', {})
    if not isinstance(kinds, dict) or set(kinds) != {e.package for e in entries}:
        raise ReconError('kit: entries must describe every lock entry exactly once')
    for spec in kinds.values():
        if not isinstance(spec, dict) or spec.get('kind') not in ('package', 'file', 'archive'):
            raise ReconError('kit: entry kind must be package, file or archive')
        if spec['kind'] == 'file':
            relative(spec.get('path'))
            if type(spec.get('mode')) is not int or spec['mode'] not in (0o644, 0o755):
                raise ReconError('kit: file mode must be 0644 or 0755')
    links = kit.get('links', {})
    if not isinstance(links, dict):
        raise ReconError('kit: links must be a table')
    for path, target in links.items():
        relative(path)
        if not isinstance(target, str) or not target or '\0' in target or '\\' in target:
            raise ReconError('kit: invalid link target')
    sources = kit.get('sources', {})
    if not isinstance(sources, dict):
        raise ReconError('kit: sources must be a table')
    for name, spec in sources.items():
        if not re.fullmatch('[a-z0-9][a-z0-9-]*', name) or not isinstance(spec, dict):
            raise ReconError('kit: invalid source')
        if 'media' in spec:
            if set(spec) != {'media'} or not isinstance(spec['media'], str):
                raise ReconError('kit: media source requires a settings key')
        else:
            if spec.get('reader') not in ('7z', 'msiextract'):
                raise ReconError('kit: archive reader must be 7z or msiextract')
            if 'entry' in spec:
                if (set(spec) != {'entry', 'reader'} or not isinstance(spec['entry'], str) or
                        spec['entry'] not in kinds or kinds[spec['entry']]['kind'] != 'archive'):
                    raise ReconError('kit: source must name an archive entry')
            elif (set(spec) != {'source', 'member', 'reader'} or not isinstance(spec['source'], str) or
                  spec['source'] not in sources):
                raise ReconError('kit: source requires a parent and member')
            else:
                relative(spec['member'])
    selections = kit.get('select', [])
    if not isinstance(selections, list):
        raise ReconError('kit: select must be an array of tables')
    for spec in selections:
        if (not isinstance(spec, dict) or set(spec) not in ({'source', 'path', 'destination'}, {'source', 'prefix', 'destination'})
                or not isinstance(spec['source'], str) or spec['source'] not in sources or
                not isinstance(spec.get('path', spec.get('prefix')), str) or not isinstance(spec['destination'], str)):
            raise ReconError('kit: selection requires source, path or prefix, destination')
        relative(spec.get('path', spec.get('prefix', '').removesuffix('/')))
        relative(spec['destination'].removesuffix('/'))
        if 'prefix' in spec and (not spec['prefix'].endswith('/') or not spec['destination'].endswith('/')):
            raise ReconError('kit: folder prefixes and destinations must end in /')
    if sources and (not selections or not isinstance(kit.get('install'), str)):
        raise ReconError('kit: media kits require selection and install prefix')
    if 'install' in kit:
        relative(kit['install'])
    return kit


def inputs(source):
    pins = {'lock': file_hash(source/'lock')}
    # Existing package-only kits retain their lock-only image identity.
    expected = source/'expect.toml'
    try:
        described = expected.exists() and bool(tomllib.loads(expected.read_text()).get('kit'))
    except (OSError, ValueError) as error:
        raise ReconError(f'kit description: {error}') from error
    if described:
        pins['expect.toml'] = file_hash(source/'expect.toml')
        if (source/'media.lock').exists():
            pins['media.lock'] = file_hash(source/'media.lock')
    return pins


@contextmanager
def creation_modes(enabled):
    """New kit directories have repeatable modes, independent of the caller's umask."""
    previous = os.umask(0o022) if enabled else None
    try:
        yield
    finally:
        if previous is not None:
            os.umask(previous)


def add_links(root, links):
    for name, target in links.items():
        path = root_path(root, relative(name), follow_final=False)
        if os.path.lexists(path):
            continue
        # Validate the logical target before creating even its parent.
        logical = target if target.startswith('/') else str(path.parent.relative_to(root)/target)
        root_path(root, logical)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.symlink_to(target)
    validate_symlinks(root)


def command(value):
    return (isinstance(value, list) and bool(value) and
            all(isinstance(s, str) and s and '\0' not in s for s in value))


def validate_runner(spec):
    if (not isinstance(spec, dict) or set(spec)-{'environment', 'prepare', 'shutdown', 'timeout'}):
        raise ReconError('kit: unknown runner keys or invalid runner table')
    timeout = spec.get('timeout', 60)
    if type(timeout) not in (int, float) or not 0 < timeout <= 86400:
        raise ReconError('kit: runner timeout must be positive and at most 86400 seconds')
    env = spec.get('environment', {})
    if (not isinstance(env, dict) or any(not re.fullmatch('[A-Za-z_][A-Za-z_0-9]*', k) or
            not isinstance(v, str) or '\0' in v for k, v in env.items())):
        raise ReconError('kit: invalid runner environment')
    prepare = spec.get('prepare', [])
    if not isinstance(prepare, list) or any(not command(c) for c in prepare):
        raise ReconError('kit: runner prepare must contain command arrays')
    if 'shutdown' in spec and not command(spec['shutdown']):
        raise ReconError('kit: runner shutdown must be a command array')


def add_derived(root, rules):
    for rule in rules:
        source = root_path(root, rule['source'], follow_final=False)
        if not source.is_file() or source.is_symlink():
            raise ReconError(f'kit: derived source missing or not regular: {rule["source"]}')
        data = source.read_bytes()
        if len(data) < 96:
            raise ReconError('kit: wine-builtin source shorter than 96 bytes')
        offset = int.from_bytes(data[60:64], 'little')
        if data[:2] != b'MZ' or not 96 <= offset < len(data):
            raise ReconError('kit: wine-builtin requires MZ and e_lfanew inside the file at or after byte 96')
        destination = root_path(root, rule['destination'], follow_final=False)
        if os.path.lexists(destination):
            raise ReconError(f'kit: derived destination exists: {rule["destination"]}')
        destination.parent.mkdir(parents=True, exist_ok=True)
        with destination.open('xb') as stream:
            stream.write(data[:64]+b'Wine builtin DLL'+bytes(16)+data[96:])
        destination.chmod(0o644)
