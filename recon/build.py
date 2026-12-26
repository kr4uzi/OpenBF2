"""Target build descriptions and interruptible content-addressed unit builds."""
import hashlib
import json
from pathlib import Path, PurePosixPath
import posixpath
import re
import tempfile

from match import ELF
from .config import ReconError
from . import toolchains as tc
from .journal import generated_json
from .util import atomic_bytes, atomic_json, digest, file_hash


def record_key(record):
    return f'{record.table}:{record.index}'


def language(name):
    return 'c' if name.endswith('.c') else 'c++'


def judge_hash():
    """Bind reusable evidence to the complete independent judge."""
    package = Path(__file__).resolve().parent.parent/'match'
    return digest({p.name: file_hash(p) for p in package.glob('*.py')})


def description_path(config, program):
    config.original(program)  # Validate the configured target name.
    return config.root/'targets'/program/'build.json'


def refresh(program, existing=None):
    """Keep hand entries, including entries whose records are absent in the input."""
    result = json.loads(json.dumps(existing)) if existing is not None else dict(
        version=1, option_sets={}, defaults={'c': '', 'c++': ''}, units={})
    validate_description(result)
    for record in program.symtab:
        if record.kind == 4:
            result['units'].setdefault(record_key(record), dict(name=record.name, source='', kind='source'))
    return result


def describe(config, name):
    path = description_path(config, name)
    previous = json.loads(path.read_text()) if path.exists() else None
    result = refresh(ELF.read(config.original(name)), previous)
    generated_json(config.root, str(path.relative_to(config.root)), result)
    return result


def tree_path(root, name):
    if (not isinstance(name, str) or not name or '\\' in name or
            PurePosixPath(name).is_absolute() or any(p in ('', '.', '..') for p in name.split('/'))):
        raise ReconError('build: expected a relative tree path')
    path = root/name
    if not path.resolve().is_relative_to(root.resolve()):
        raise ReconError('build: tree path escapes checkout')
    return path


def validate_description(value):
    if (not isinstance(value, dict) or value.get('version') != 1 or
            any(not isinstance(value.get(k), dict) for k in ('option_sets', 'defaults', 'units'))):
        raise ReconError('build: invalid description')
    for key, unit in value['units'].items():
        if (not isinstance(key, str) or not re.fullmatch(r'[0-9]+:[0-9]+', key) or not isinstance(unit, dict) or
                unit.get('kind') not in ('source', 'library') or not isinstance(unit.get('source'), str) or
                not isinstance(unit.get('name'), str) or
                any(k in unit and not isinstance(unit[k], str) for k in ('option_set', 'input', 'member', 'seed')) or
                'seed' in unit and not re.fullmatch(r'[0-9A-Za-z]{1,16}', unit['seed'])):
            raise ReconError('build: invalid unit record')
    if any(not isinstance(k, str) or not isinstance(v, str) for k, v in value['defaults'].items()):
        raise ReconError('build: invalid defaults')
    for name, spec in value['option_sets'].items():
        if (not isinstance(name, str) or not isinstance(spec, dict) or any(not isinstance(spec.get(k), str) or not spec[k]
                for k in ('kit', 'compiler')) or
                any(not isinstance(spec.get(k), list) or any(not isinstance(x, str) or '\0' in x
                    for x in spec[k]) for k in ('options', 'includes'))):
            raise ReconError('build: invalid option set')
    return value


def kit_identity(config, name):
    from . import remote
    config = getattr(config, 'kit_config', config)
    if remote.enabled(config):
        return remote.identity(config, name)
    _, _, _, recorded = tc.check_install(config, name)
    result = tc.engine(config, ['image', 'inspect', '--format', '{{.Id}}', tc.image_tag(config, name)],
                       capture_output=True, text=True)
    if result.returncode or not result.stdout.strip():
        raise ReconError('build: kit image is unavailable')
    return dict(kit=name, image=result.stdout.strip(), rootfs=recorded['rootfs'])


def compile_step(config, kit, command, work):
    """The sole compiler/extraction call; tests replace it without running a kit."""
    from . import remote
    host = getattr(config, 'kit_config', config)
    if remote.enabled(host):
        return remote.run(host, kit, command, work=work, sources=config.root)
    if hasattr(config, 'kit_config'):
        return tc.run(config.kit_config, kit, command, work=str(work), capture=True, merged=True,
                      checkout=False, readonly_sources=((config.root, '/checkout'),))
    return tc.run(config, kit, command, work=str(work), capture=True, merged=True)


def command(spec, source, seed=''):
    """Compiler arguments of one source below the checkout.

    With a seed the path given to the compiler is relative to src/, as in the original build. The compiler
    writes both into the names of anonymous namespaces.
    """
    includes = [arg for folder in spec['includes'] for arg in ('-I', '/checkout/'+folder)]
    if not seed:
        return [spec['compiler'], *spec['options'], *includes, '-MD', '-MF', 'unit.d', '-MT', 'unit.o',
                '-c', '/checkout/'+source, '-o', 'unit.o']
    if not source.startswith('src/'):
        raise ReconError('build: a seeded source must lie below src/')
    return ['sh', '-c', 'cd /checkout/src && exec "$@"', 'compile', spec['compiler'], *spec['options'],
            '-frandom-seed='+seed, *includes, '-MD', '-MF', '/work/unit.d', '-MT', 'unit.o',
            '-c', source.removeprefix('src/'), '-o', '/work/unit.o']


def dependencies(text, origin=''):
    """Read one GCC -MD make rule, including escaped spaces, #, $ and continuations.

    Relative names start at the origin, the folder in which the compiler ran.
    """
    text = text.replace('\\\r\n', '').replace('\\\n', '')
    _, separator, text = text.partition(':')
    if not separator:
        raise ReconError('build: missing dependency rule')
    result, token, n = [], '', 0
    while n < len(text):
        c = text[n]
        if c == '\\' and n+1 < len(text):
            n += 1; token += text[n]
        elif c == '$' and text[n:n+2] == '$$':
            token += '$'; n += 1
        elif c.isspace():
            if token: result.append(token); token = ''
        elif c == '#':
            raise ReconError('build: unexpected dependency comment')
        else:
            token += c
        n += 1
    if token: result.append(token)
    if not result:
        raise ReconError('build: empty dependencies')
    return sorted({name if name.startswith('/') else origin+name for name in result})


def dependency_hashes(root, names):
    hashes = {}
    checkout = root.resolve()
    for name in names:
        if not name.startswith('/'):
            raise ReconError('build: dependency outside checkout or kit: '+name)
        # POSIX normpath preserves exactly two leading slashes. The compiler's
        # mount namespace has one root, including for this spelling.
        folded = '/'+name.lstrip('/')
        normal = posixpath.normpath(folded)
        parts = folded.split('/')
        if any(posixpath.normpath('/'.join(parts[:n+1])) == '/proc'
               for n in range(1, len(parts))):
            raise ReconError('build: dependencies under /proc are refused: '+name)
        # Normalize the prefix to find the mount, retaining the rest for real
        # symlink traversal (including aliases reached through a dotted prefix).
        mount = next((n for n in range(1, len(parts))
                      if posixpath.normpath('/'.join(parts[:n+1])) == '/checkout'), None)
        if mount is not None:
            # Resolve before removing '..': a symlink can change its meaning.
            path = checkout.joinpath(*parts[mount+1:]).resolve()
            if not path.is_relative_to(checkout) or not path.is_file():
                raise ReconError('build: dependency outside checkout or kit: '+name)
            # Keep the compiler's spelling too: __FILE__ can distinguish two
            # search-path aliases of the same bytes (including symlink shadows).
            hashes[name] = dict(path='/checkout/'+path.relative_to(checkout).as_posix(),
                                sha256=file_hash(path))
        elif normal != '/work' and not normal.startswith('/work/'):
            # Read-only kit files are covered by the verified image/rootfs identity.
            hashes[normal] = 'kit'
        else:
            raise ReconError('build: dependency outside checkout or kit: '+name)
    return hashes


def build(config, name, *, units=(), description=None, manifest=None, identity_fn=None, cache=None):
    path = Path(description) if description else description_path(config, name)
    desc = validate_description(json.loads(path.read_text()))
    program = ELF.read(config.original(name))
    records = {record_key(s): s for s in program.symtab if s.kind == 4}
    if set(units)-set(records) or set(units)-set(desc['units']):
        raise ReconError('build: unknown selected unit')
    identities, rows = {}, []
    base = Path(cache) if cache is not None else config.root/'cache/build'/name
    work_cache = getattr(config, 'kit_config', config).root/'cache/work'
    work_cache.mkdir(parents=True, exist_ok=True)
    for key in sorted(records, key=lambda k: tuple(map(int, k.split(':')))):
        if units and key not in units:
            continue
        unit = desc['units'].get(key, dict(name=records[key].name, source='', kind='source'))
        option_name = unit.get('option_set', desc['defaults'].get(language(unit['name']), ''))
        spec = desc['option_sets'].get(option_name)
        row = dict(unit=key, kind=unit['kind'], object='', sha256='', status='no source',
                   option_set=option_name, identity={})
        rows.append(row)
        if unit['kind'] == 'source' and not unit['source']:
            continue
        try:
            if spec is None:
                raise ReconError('build: option set is absent')
            kit = spec['kit']
            if kit not in identities:
                identities[kit] = (identity_fn or kit_identity)(config, kit)
            row['identity'] = dict(identities[kit], options=spec)
            for folder in spec['includes']:
                tree_path(config.root, folder)
            if unit['kind'] == 'library':
                library = unit.get('input', '')
                if not library.startswith('/') or '..' in PurePosixPath(library).parts:
                    raise ReconError('build: library input requires an absolute kit path')
                extraction = ['ar', 'p', library, unit['member']] if unit.get('member') else ['cat', library]
                # The runner decodes diagnostic output. Keep object bytes in a
                # file inside the kit; positional arguments preserve path bytes.
                arguments = ['sh', '-c', 'exec "$@" > unit.o', 'extract', *extraction]
                source_hash = ''
            else:
                source = tree_path(config.root, unit['source'])
                source_hash = file_hash(source)
                source_key = '/checkout/'+unit['source']
                arguments = command(spec, unit['source'], unit.get('seed', ''))
                origin = '/checkout/src/' if unit.get('seed') else ''
            inputs = dict(identity=row['identity'], command=arguments, source=unit['source'])
            if cache is not None:
                inputs['snapshot'] = source_hash
            cache_key = digest(inputs)
            directory = base/key.replace(':', '-')/cache_key
            receipt = directory/'receipt.json'; obj = directory/'unit.o'
            with tempfile.TemporaryDirectory(prefix='build-', dir=work_cache) as temporary:
                work = Path(temporary)
                before = {}
                if unit['kind'] == 'source':
                    # Re-resolve includes even on cache hits. Recorded hashes alone
                    # cannot notice a newly created earlier search-path candidate.
                    scan = arguments.copy()
                    scan[-4] = '-E'
                    scan[-1] = scan[-1].removesuffix('.o')+'.i'
                    result = compile_step(config, kit, scan, work)
                    output = getattr(result, 'stdout', '') or ''
                    atomic_bytes(directory/'compiler.log', output.encode() if isinstance(output, str) else output)
                    row['log'] = str((directory/'compiler.log').resolve())
                    if result.returncode:
                        raise ReconError('dependency scan exit '+str(result.returncode))
                    before = dependency_hashes(config.root, dependencies((work/'unit.d').read_text(), origin))
                    row['dependencies'] = before
                    if before.get(source_key, {}).get('sha256') != source_hash:
                        raise ReconError('build: source missing from dependencies or changed during dependency scan')
                    (work/'unit.d').unlink()
                    (work/'unit.o').unlink(missing_ok=True)
                if receipt.exists():
                    try:
                        old = json.loads(receipt.read_text())
                        if (old['source'] == source_hash and old['dependencies'] == before and
                                obj.exists() and file_hash(obj) == old['sha256']):
                            row.update(object=str(obj.resolve()), sha256=old['sha256'],
                                       status='library' if unit['kind'] == 'library' else 'cached')
                            continue
                    except (OSError, ValueError, KeyError, TypeError):
                        pass
                result = compile_step(config, kit, arguments, work)
                output = getattr(result, 'stdout', '') or ''
                if isinstance(output, str): output = output.encode()
                atomic_bytes(directory/'compiler.log', output)
                row['log'] = str((directory/'compiler.log').resolve())
                if result.returncode:
                    raise ReconError('compiler exit '+str(result.returncode))
                if unit['kind'] == 'library':
                    dep_hashes = {}
                else:
                    dep_hashes = dependency_hashes(config.root, dependencies((work/'unit.d').read_text(), origin))
                    if source_key not in dep_hashes or file_hash(source) != source_hash:
                        raise ReconError('build: source missing from dependencies or changed during compile')
                    if dep_hashes != before:
                        raise ReconError('build: dependencies changed during compile')
                data = (work/'unit.o').read_bytes()
                if ELF(data).kind != 1:
                    raise ReconError('build: compiler output is not relocatable')
                sha = hashlib.sha256(data).hexdigest()
                # Invalidate the receipt before publishing either part of a new result.
                receipt.unlink(missing_ok=True)
                atomic_bytes(obj, data)
                atomic_json(receipt, dict(source=source_hash, dependencies=dep_hashes, sha256=sha))
                row.update(object=str(obj.resolve()), sha256=sha,
                           status='library' if unit['kind'] == 'library' else 'built')
        except (OSError, ValueError, ReconError) as error:
            row.update(status='failed', object='', sha256='', reason=str(error))
            if 'log' not in row:
                log = base/key.replace(':', '-')/'compiler.log'
                atomic_bytes(log, (str(error)+'\n').encode())
                row['log'] = str(log.resolve())
        finally:
            observe = getattr(getattr(config, 'kit_config', config), 'automatic_build', None)
            if observe and unit['kind'] == 'source' and row['status'] in ('built', 'cached', 'failed'):
                observe(key, row['status'])
    result = dict(version=1, program_sha256=hashlib.sha256(program.data).hexdigest(), units=rows)
    destination = Path(manifest) if manifest else base/'manifest.json'
    atomic_json(destination, result)
    return result
