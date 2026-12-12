"""Content-pinned scratch images, one container entry point, and measured proofs."""
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile
import tomllib
import uuid

from . import kits, media
from .output import status as print
from .config import ReconError, positive_seconds
from .identify import ELFFile, elf
from .journal import generated
from .lifetime import CommandInterrupted
from .packages import (ar_members, read_lock, resolve, download, unpack_deb, verify, root_path,
                       validate_symlinks, apply_directory_modes)
from .state import State, Holder, owner_alive
from .util import atomic_bytes, atomic_json, file_hash, digest


def folder(config, name):
    if not re.fullmatch('[a-z0-9][a-z0-9-]*', name):
        raise ReconError(f'toolchain: unsafe name {name}')
    path = config.root/'toolchains'/name
    if not (path/'lock').is_file():
        raise ReconError(f'toolchain: unknown name {name}')
    return path


def names(config):
    return sorted(p.parent.name for p in (config.root/'toolchains').glob('*/lock'))


def image_tag(config, name):
    source = folder(config, name)
    pins = kits.inputs(source)
    pin = digest(pins) if 'expect.toml' in pins else pins['lock']
    return f'recon-{name}:'+pin[:12]


def engine(config, arguments, **kwargs):
    executable = config.data.get('container', {}).get('engine', 'podman')
    try:
        return subprocess.run([executable, *arguments], **kwargs)
    except OSError as error:
        raise ReconError(f'container engine {executable!r} unavailable: {error}') from error


def container_prefix(config):
    return 'recon-'+digest(str(config.root.resolve()))[:12]+'-'


def cleanup_note(config, error, *, required=False):
    if required or not getattr(config, '_cleanup_noted', False):
        config._cleanup_noted = True
        print(f'container cleanup note: {error}', file=sys.stderr)


def remove_container(config, name, *, required=True):
    try:
        result = engine(config, ['rm', '--force', name], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
        if result.returncode:
            raise ReconError(f'cannot remove {name} (exit {result.returncode})')
    except CommandInterrupted as error:
        # One retry permits a first signal during removal to unwind safely.
        # A second signal must interrupt even a hanging removal command.
        if not error.repeated:
            try:
                result = engine(config, ['rm', '--force', name], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
                if result.returncode:
                    raise ReconError(f'exit {result.returncode}')
            except CommandInterrupted:
                cleanup_note(config, f'cannot remove {name}: removal interrupted', required=required)
                raise
            except Exception as retry_error:
                cleanup_note(config, f'cannot remove {name}: {retry_error}', required=required)
        else:
            cleanup_note(config, f'cannot remove {name}: removal interrupted', required=required)
        raise
    except Exception as error:
        cleanup_note(config, f'cannot remove {name}: {error}', required=required)
        return False
    return True


def cleanup(config):
    """Best-effort collection of this checkout's resources with dead owners."""
    try:
        cleanup_resources(config)
    except Exception as error:
        cleanup_note(config, error)


def cleanup_resources(config):
    prefix = container_prefix(config)
    if names(config):
        try:
            result = engine(config, ['ps', '--all', '--filter', 'name='+prefix, '--format', '{{.Names}}'],
                            capture_output=True, text=True, timeout=60)
            if result.returncode:
                raise ReconError(f'cannot list owned containers (exit {result.returncode})')
            for name in result.stdout.splitlines():
                if not re.fullmatch(re.escape(prefix)+r'[0-9a-f]{64}-[a-z0-9-]+', name):
                    continue
                token = name[len(prefix):len(prefix)+64]
                if not owner_alive(config.root, token):
                    remove_container(config, name, required=False)
        except Exception as error:
            cleanup_note(config, error)
    paths = list((config.root/'cache/toolchains').glob('*/proof-*'))
    paths += list((config.root/'cache/work').glob('proof-*'))
    paths += list((config.root/'cache/work').glob('run-*'))
    paths += list((config.root/'cache/work').glob('extract-*'))
    for path in paths:
        match = re.fullmatch(r'(?:proof|run|extract)-([0-9a-f]{64})-[a-z0-9_-]+', path.name)
        try:
            if match and path.is_dir() and not path.is_symlink() and not owner_alive(config.root, match[1]):
                shutil.rmtree(path)
        except Exception as error:
            cleanup_note(config, error)


def image_exists(config, name):
    return engine(config, ['image', 'inspect', image_tag(config, name)], stdout=subprocess.DEVNULL,
                  stderr=subprocess.DEVNULL).returncode == 0


def root_hash(root):
    h = hashlib.sha256()
    try:
        paths, pending = [], [root]
        while pending:
            with os.scandir(pending.pop()) as entries:
                for entry in entries:
                    p = Path(entry.path)
                    mode = p.lstat().st_mode
                    paths.append((p, mode))
                    if stat.S_ISDIR(mode):
                        pending.append(p)
        for p, mode in sorted(paths):
            relative = p.relative_to(root).as_posix()
            if stat.S_ISLNK(mode):
                value = ['link', relative, os.readlink(p)]
            elif stat.S_ISREG(mode):
                value = ['file', relative, mode & 0o7777, file_hash(p)]
            elif stat.S_ISDIR(mode):
                value = ['dir', relative, mode & 0o7777]
            else:
                raise ReconError(f'toolchain: unexpected rootfs entry {relative}')
            h.update((json.dumps(value)+'\n').encode())
    except OSError as error:
        raise ReconError(f'toolchain: cannot hash rootfs: {error}') from error
    return h.hexdigest()


def cache_root(config, name):
    folder(config, name)
    return config.root/'cache/toolchains'/name


def remove_previous_rootfs(cache, name):
    for previous in sorted(cache.glob('previous-rootfs-*')):
        try:
            shutil.rmtree(previous)
        except OSError as error:
            raise ReconError(f'{name}: installed rootfs retained; cannot remove previous rootfs {previous}: {error}') from error


@contextmanager
def media_sources(config, kit, downloads, *, require_matches=False):
    if not kit.get('sources'):
        yield {}, {}
        return
    owner = Holder(config.root)
    temporary = None
    try:
        work_cache = config.root/'cache/work'; work_cache.mkdir(parents=True, exist_ok=True)
        temporary = tempfile.TemporaryDirectory(prefix='extract-'+digest(owner.id)+'-', dir=work_cache)
        sources = media.extract_sources(config, kit, downloads, Path(temporary.name))
        yield sources, media.select(kit, sources, require_matches=require_matches)
    finally:
        try:
            if temporary is not None:
                temporary.cleanup()
        except Exception as error:
            cleanup_note(config, error, required=True)
        finally:
            try:
                owner.close()
            except Exception as error:
                cleanup_note(config, error, required=True)


def check_install(config, name):
    source = folder(config, name)
    entries = read_lock(source/'lock')
    kit = kits.load(source, entries)
    cache = cache_root(config, name); root = cache/'rootfs'
    marker = cache/'built.json'
    if not marker.exists():
        raise ReconError(f'{name}: run setup --only toolchains first')
    recorded = json.loads(marker.read_text())
    pins = kits.inputs(source)
    if (recorded.get('lock') != pins['lock'] or recorded.get('rootfs') != root_hash(root) or
            (kit and recorded.get('inputs') != pins)):
        raise ReconError(f'{name}: rootfs or lock changed (including kit/media description); run setup again')
    for entry in entries:
        verify(config.root/'cache/downloads'/(entry.sha256+'.deb'), entry)
    if kit.get('sources'):
        media.verify_installed(root, kit, media.read_lock(source/'media.lock'))
    return entries, kit, root, recorded


def setup_one(config, name, *, resolve_pending=False):
    source = folder(config, name)
    entries = read_lock(source/'lock', pending=resolve_pending)
    kit = kits.load(source, entries)
    if resolve_pending and not kit.get('sources'):
        resolve(source/'lock')
        print('review and commit the lock, then run setup')
        return
    if kit.get('sources') and not resolve_pending:
        locked = media.read_lock(source/'media.lock')
    pins = kits.inputs(source)
    pin = pins['lock']
    cache = cache_root(config, name); cache.mkdir(parents=True, exist_ok=True)
    state = State(config.root)
    stage = 'setup-toolchain:'+name
    try:
        state.stage_start(stage, digest(pins) if kit else pin)
        packages = [download(e, config.root/'cache/downloads') for e in entries]
        downloads = dict(zip((e.package for e in entries), packages)) if kit else dict(enumerate(packages))
        with media_sources(config, kit, downloads, require_matches=resolve_pending) as (sources, selected):
            if resolve_pending:
                media.write_lock(source/'media.lock', selected)
                print('review and commit the media.lock, then run setup')
                state.stage_end(stage, detail='media.lock resolved; review and commit before setup')
                return
            if kit.get('sources'):
                media.compare(locked, selected)
            root = cache/'rootfs'; marker = cache/'built.json'
            recorded = json.loads(marker.read_text()) if marker.exists() else {}
            unchanged = (root.is_dir() and recorded.get('lock') == pin and
                         (not kit or recorded.get('inputs') == pins) and recorded.get('rootfs') == root_hash(root))
            if unchanged and image_exists(config, name):
                remove_previous_rootfs(cache, name)
                state.stage_end(stage, detail='inputs unchanged')
                print(f'{name}: skipped (inputs unchanged)')
                return
            with kits.creation_modes(bool(kit)), tempfile.TemporaryDirectory(prefix='build-', dir=cache) as temporary:
                context = Path(temporary)
                newroot = context/'rootfs'; newroot.mkdir()
                directory_modes = {}
                for entry, package in zip(entries, packages):
                    spec = kit['entries'][entry.package] if kit else {'kind': 'package'}
                    if spec['kind'] == 'package':
                        unpack_deb(package.read_bytes(), newroot, directory_modes=directory_modes)
                    elif spec['kind'] == 'file':
                        target = root_path(newroot, spec['path'], follow_final=False)
                        if os.path.lexists(target):
                            raise ReconError(f'kit: file destination exists: {spec["path"]}')
                        target.parent.mkdir(parents=True, exist_ok=True)
                        shutil.copyfile(package, target); target.chmod(spec['mode'])
                if kit:
                    kits.add_links(newroot, kit.get('links', {}))
                    kits.add_derived(newroot, kit.get('derived', []))
                else:
                    # Preserve the installed trees and hashes of package-only kits.
                    sh = root_path(newroot, 'bin/sh', follow_final=False); sh.parent.mkdir(parents=True, exist_ok=True)
                    if sh.is_dir() and not sh.is_symlink():
                        raise ReconError('toolchain: shell link replaces directory')
                    if sh.exists() or sh.is_symlink(): sh.unlink()
                    sh.symlink_to('busybox')
                if kit.get('sources'):
                    media.install(newroot, kit, sources, selected)
                temporary_root = root_path(newroot, 'tmp')
                temporary_root.mkdir(exist_ok=True)
                temporary_mode = 0o1777 if kit else 0o777
                temporary_root.chmod(temporary_mode)
                directory_modes[temporary_root] = temporary_mode
                validate_symlinks(newroot)
                apply_directory_modes(newroot, directory_modes)
                atomic_bytes(context/'Containerfile', b'FROM scratch\nCOPY rootfs/ /\nWORKDIR /work\n')
                command = ['build', '--platform=linux/386', '--network=none', '-t', image_tag(config, name),
                           '-f', str(context/'Containerfile'), str(context)]
                result = engine(config, command)
                if result.returncode:
                    raise ReconError(f'{name}: container build exited {result.returncode}')
                sha = root_hash(newroot)
                previous = cache/('previous-rootfs-'+uuid.uuid4().hex)
                try:
                    if root.exists():
                        root.rename(previous)
                    try:
                        newroot.rename(root)
                    except OSError:
                        if previous.exists():
                            previous.rename(root)
                        raise
                except OSError as error:
                    detail = f'; previous rootfs preserved at {previous}' if previous.exists() else ''
                    raise ReconError(f'{name}: cannot install rootfs: {error}{detail}') from error
                atomic_json(marker, dict(lock=pin, rootfs=sha, **({'inputs': pins} if kit else {})))
                remove_previous_rootfs(cache, name)
        state.stage_end(stage, detail=image_tag(config, name))
        print(f'{name}: built {image_tag(config, name)}')
    except BaseException as error:
        state.stage_end(stage, 'failed', str(error))
        raise
    finally:
        state.close()


def setup(config, name=None, *, resolve_pending=False):
    def order(name):
        source = folder(config, name)
        kit = kits.load(source, read_lock(source/'lock', pending=resolve_pending))
        return bool(kit.get('sources')), name
    selected = [name] if name else sorted(names(config), key=order)
    if not selected: raise ReconError('toolchains: no locks found')
    if not resolve_pending:
        for selected_name in selected:
            read_lock(folder(config, selected_name)/'lock')
        cleanup(config)
    for name in selected:
        setup_one(config, name, resolve_pending=resolve_pending)


def git_directories(root):
    metadata = root/'.git'
    if metadata.is_file():
        value = metadata.read_text().strip()
        if value.startswith('gitdir: '):
            metadata = (root/value[8:]).resolve()
    yield metadata.resolve()
    common = metadata/'commondir'
    if common.is_file():
        yield (metadata/common.read_text().strip()).resolve()


def file_identity(path):
    try:
        value = path.stat()
    except FileNotFoundError:
        return None
    except OSError as error:
        raise ReconError(f'toolchain: cannot inspect work path {path}: {error}') from error
    return value.st_dev, value.st_ino


def ancestor_identities(path):
    return {identity for p in (path, *path.parents) if (identity := file_identity(p)) is not None}


def validate_work(config, work):
    """Mount boundaries are filesystem objects, including alternate mount/case spellings."""
    root = config.root.resolve()
    identity = file_identity(work)
    ancestors = ancestor_identities(work)
    if identity is not None and identity in ancestor_identities(root):
        raise ReconError('toolchain run: work folder must not contain the checkout')
    for protected in (root/'.git', *git_directories(root)):
        if ((identity is not None and identity in ancestor_identities(protected)) or
                (file_identity(protected) is not None and file_identity(protected) in ancestors)):
            raise ReconError('toolchain run: work folder must not expose Git metadata')
    for protected in (root/'cache/toolchains', root/'cache/downloads'):
        if ((identity is not None and identity in ancestor_identities(protected)) or
                (file_identity(protected) is not None and file_identity(protected) in ancestors)):
            raise ReconError('toolchain run: work inside checkout must be a folder under cache/work/')
    allowed = file_identity(root/'cache/work')
    if allowed in ancestor_identities(root):
        # A work-boundary link back to the checkout (or one of its parents)
        # must not grant writable access to the entire source tree.
        allowed = None
    if file_identity(root) in ancestors or (allowed is not None and allowed in ancestors):
        if allowed is None or allowed not in ancestors or identity == allowed:
            raise ReconError('toolchain run: work inside checkout must be a folder under cache/work/')


def run(config, name, command, *, work=None, capture=False, readonly_sources=(), readonly=False, merged=False,
        checkout=True, timeout=None):
    """Offline compiler: read-only checkout and one explicit writable work area."""
    entries = read_lock(folder(config, name)/'lock')
    kit = kits.load(folder(config, name), entries)
    limit = positive_seconds(timeout if timeout is not None else kit.get('timeout',
                             config.data.get('container', {}).get('timeout', 600)), 'toolchain timeout')
    if 'runner' in kit:
        with proof_runner(config, name, kit, work=work, checkout=checkout, readonly_sources=readonly_sources) as execute:
            return execute(command, capture=capture, merged=merged)
    if not command:
        raise ReconError('toolchain run: command is required after --')
    cleanup(config)
    temporary = None
    if work is not None:
        work = config.path(work).resolve()
        # Make the allowed boundary exist so a new child can be identified by
        # walking its existing ancestors, without relying on path spelling.
        (config.root/'cache/work').mkdir(parents=True, exist_ok=True)
        validate_work(config, work)
        work.mkdir(parents=True, exist_ok=True)
        validate_work(config, work)
    owner = Holder(config.root)
    container = container_prefix(config)+digest(owner.id)+'-'+uuid.uuid4().hex
    try:
        if work is None:
            cache = config.root/'cache/work'; cache.mkdir(parents=True, exist_ok=True)
            temporary = tempfile.TemporaryDirectory(prefix='run-'+digest(owner.id)+'-', dir=cache)
            work = Path(temporary.name)
        work = Path(work).resolve()
        executable = config.data.get('container', {}).get('engine', 'podman')
        arguments = ['run', '--rm', '--name', container, '--pull=never', '--platform=linux/386',
                     '--network=none', '--user', f'{os.getuid()}:{os.getgid()}']
        if Path(executable).name == 'podman':
            arguments.append('--userns=keep-id')
        if readonly:
            arguments += ['--read-only', '--env', 'TMPDIR=/work']
        for source, destination in readonly_sources:
            arguments += ['--mount', f'type=bind,src={source},dst={destination},readonly']
        if checkout:
            arguments += ['--volume', str(config.root.resolve())+':/checkout:ro']
        arguments += ['--volume', str(work)+':/work:rw', '--workdir', '/work', image_tag(config, name), *command]
        if merged or capture:
            # Preserve CR bytes until the identity reader removes them; text
            # mode would translate a lone CR to a new line before that check.
            result = engine(config, arguments, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT if merged else subprocess.PIPE,
                            stdin=subprocess.DEVNULL, timeout=limit)
            for stream in ('stdout', 'stderr'):
                value = getattr(result, stream)
                if isinstance(value, bytes):
                    setattr(result, stream, value.decode('utf-8', 'replace'))
            return result
        return engine(config, arguments, capture_output=capture, text=capture, stdin=subprocess.DEVNULL, timeout=limit)
    except subprocess.TimeoutExpired as error:
        raise ReconError(f'toolchain command time limit {limit}s exceeded: {command!r}') from error
    finally:
        try:
            remove_container(config, container)
        finally:
            try:
                if temporary is not None:
                    try:
                        temporary.cleanup()
                    except Exception as error:
                        cleanup_note(config, error, required=True)
            finally:
                try:
                    owner.close()
                except Exception as error:
                    cleanup_note(config, error, required=True)


PADDING = (b'\x90', b'\x8d\x76\x00', b'\x8d\x74\x26\x00', b'\x8d\xb6\x00\x00\x00\x00',
           b'\x8d\xb4\x26\x00\x00\x00\x00', b'\x8d\xbc\x27\x00\x00\x00\x00', b'\x66\x90', b'\x89\xf6', b'\x8d\xbf\x00\x00\x00\x00')


def padding_instruction(code, cursor, machine=3):
    if machine == 3 and code[cursor:cursor+1] == b'\xeb' and cursor+2 <= len(code):
        length = code[cursor+1]
        if length < 128 and code[cursor+2:cursor+2+length] == b'\x90'*length:
            return 2+length
    start = cursor
    while code[cursor:cursor+1] == b'\x66':
        cursor += 1
    if machine == 62 and cursor-start <= 4 and code[cursor:cursor+1] == b'\x90':
        return cursor-start+1
    if code[cursor:cursor+2] == b'\x0f\x1f' and cursor+3 <= len(code):
        modrm = code[cursor+2]; mod, reg, rm = modrm >> 6, (modrm >> 3) & 7, modrm & 7
        if mod != 3 and reg == 0:
            end = cursor+3
            if rm == 4:
                if end == len(code): return 0
                base = code[end] & 7; end += 1
            else:
                base = rm
            end += 1 if mod == 1 else 4 if mod == 2 or (mod == 0 and base == 5) else 0
            if end <= len(code) and end-start <= 15:
                return end-start
    for instruction in PADDING if machine == 3 else ():
        if code.startswith(instruction, start):
            return len(instruction)
    return 0


def padding_only(code):
    cursor = 0
    while cursor < len(code):
        if not any(code[cursor:]):
            return True
        length = padding_instruction(code, cursor)
        if not length:
            return False
        cursor += length
    return True


def trivial_function(function, masks=None):
    code = function['code']
    masks = function['masks'] if masks is None else masks
    # Only complete padding suffixes are excluded. Patterns in operands or
    # between basic blocks still contribute ordinary bytes to the count.
    suffix = bytearray(len(code)+1)
    suffix[-1] = 1
    zero_start = len(code.rstrip(b'\0'))
    stop = len(code)
    for cursor in range(len(code)-1, -1, -1):
        length = padding_instruction(code, cursor)
        if cursor >= zero_start or (length and suffix[cursor+length]):
            suffix[cursor] = 1
            stop = cursor
    return sum(i not in masks for i in range(stop)) < 16


def trivial_in_original(function, originals):
    definitions = originals.get(function['name'], [])
    witnesses = [w for w in definitions if w['binding'] != 0] or definitions
    if not witnesses:
        return trivial_function(function)
    return all(trivial_function(function, function['masks'] | w['masks']) for w in witnesses)


def masked_equal(left, right):
    length = len(left['code'])
    if not length or left['unsupported'] or right['unsupported']:
        return False
    if len(right['code']) != length:
        if len(right['code']) < length:
            return False
        if not left.get('fragment') and not (right['inferred'] and padding_only(right['code'][length:])):
            return False
    masked = left['masks'] | right['masks']
    return all(a == b for i,(a,b) in enumerate(zip(left['code'],right['code'])) if i not in masked)


def piece_functions(path):
    data = path.read_bytes()
    members = ar_members(data) if data.startswith(b'!<arch>\n') else [(path.name, data)]
    functions = []
    for member,blob in members:
        if not blob.startswith(b'\x7fELF'):
            raise ReconError(f'{path.name}({member}): expected ELF member')
        image = ELFFile(blob)
        if image.bits != 32 or image.header[1] != 3:
            raise ReconError(f'{path.name}({member}): expected i386 ELF')
        for function in image.functions():
            functions.append(dict(function, member=member))
    return functions


def compare_piece(functions, originals):
    by_name = {}
    for function in functions:
        by_name.setdefault(function['name'], []).append(function)
    found, equal, different, ambiguous = [], [], [], []
    inferred, fragments, padded, local_different = [], [], [], []
    trivial, evidence = [], []
    for name, all_candidates in sorted(by_name.items()):
        definitions = originals.get(name, [])
        witnesses = [w for w in definitions if w['binding'] != 0]
        local = not witnesses
        if local:
            if len(definitions) != 1:
                continue
            witnesses = definitions
            candidates = all_candidates
        else:
            candidates = [c for c in all_candidates if c['binding'] != 0]
            if not candidates:
                continue
        found.append(name)
        if len(witnesses) != 1:
            ambiguous.append(name)
        else:
            matches = [c for c in candidates if masked_equal(c, witnesses[0])]
            if matches:
                equal.append(name)
                substantial = [c for c in matches if not trivial_in_original(c, originals)]
                if not substantial:
                    trivial.append(name)
                if any(not c.get('fragment') for c in substantial):
                    evidence.append(name)
                if any(not c.get('fragment') and len(c['code']) < len(witnesses[0]['code']) for c in matches):
                    padded.append(name)
            else:
                (local_different if local else different).append(name)
        if any(c['inferred'] for c in candidates) or any(w['inferred'] for w in witnesses):
            inferred.append(name)
        if any(c.get('fragment') for c in candidates):
            fragments.append(name)
    return dict(found=found, equal=equal, different=different, ambiguous=ambiguous, inferred=inferred,
                fragments=fragments, padded=padded, local_different=local_different,
                trivial=trivial, evidence=evidence,
                nontrivial_missing=sorted({f['name'] for f in functions
                    if not trivial_in_original(f, originals)
                    and not equal_in_original(f, originals)}),
                absent=sorted(set(by_name)-set(found)))


def equal_in_original(function, originals):
    definitions = originals.get(function['name'], [])
    witnesses = [w for w in definitions if w['binding'] != 0]
    if witnesses and function['binding'] == 0:
        return False
    witnesses = witnesses or definitions
    return len(witnesses) == 1 and masked_equal(function, witnesses[0])


def validate_claims(spec):
    claimed = spec.get('pieces', [])
    if not isinstance(claimed, list) or any(not isinstance(p, str) for p in claimed) or len(set(claimed)) != len(claimed):
        raise ReconError('proof: pieces require unique paths')
    optional = spec.get('optional', {})
    absent = spec.get('absent', {})
    for label, claims in (('optional', optional), ('absent', absent)):
        if not isinstance(claims, dict) or any(not isinstance(v,str) or not v.strip() for v in claims.values()):
            raise ReconError(f'proof: {label} pieces require a reason')
    spellings = {}
    for paths in (claimed, optional, absent):
        for piece in paths:
            if (not isinstance(piece, str) or '\0' in piece or
                    any(p in ('', '.', '..') for p in piece.split('/'))):
                raise ReconError(f'proof: piece path must be canonical and relative: {piece!r}')
            if len(piece.split('/')) < 2:
                raise ReconError('proof: pieces require paths in the rootfs')
    present_keys = {p.casefold() for p in claimed}
    optional_keys = {p.casefold() for p in optional}
    absent_keys = {p.casefold() for p in absent}
    if optional_keys & absent_keys:
        raise ReconError('proof: piece cannot be optional and absent')
    if present_keys & absent_keys:
        raise ReconError('proof: piece cannot be present and absent')
    if len(present_keys) != len(claimed):
        raise ReconError('proof: pieces require unique paths ignoring case')
    for piece in [*claimed, *optional, *absent]:
        key = piece.casefold()
        if key in spellings and spellings[key] != piece:
            raise ReconError(f'proof: piece paths differ only in case: {spellings[key]!r}, {piece!r}')
        spellings[key] = piece
    if set(optional)-set(claimed):
        raise ReconError('proof: optional piece is not claimed')
    return spellings


def selected_pieces(spec, shared, *, validated=False):
    if not validated:
        validate_claims(spec)
    selected = []
    claimed = spec.get('pieces', [])
    optional = spec.get('optional', {})
    absent = spec.get('absent', {})
    for piece in dict.fromkeys([*claimed, *absent]):
        path = Path(piece)
        if shared and path.name == 'crt1.o':
            continue
        replacement = {} if piece in absent else {'crtbegin.o':'crtbeginS.o', 'crtend.o':'crtendS.o'} if shared else {
            'crtbeginS.o':'crtbegin.o', 'crtendS.o':'crtend.o'}
        chosen = path.with_name(replacement.get(path.name, path.name)).as_posix()
        selected.append((chosen, optional.get(piece)))
    if len({p.casefold() for p,_ in selected}) != len(selected):
        raise ReconError('proof: duplicate selected piece')
    return selected


def imported_helpers(image):
    helpers = {'__'+prefix+operation+'di3' for prefix in ('', 'u')
               for operation in ('div', 'mod', 'divmod', 'mul')}
    helpers.update(('__udivmoddi4', '__ashldi3', '__ashrdi3', '__lshrdi3', '__ucmpdi2', '__cmpdi2',
                    '__floatdidf', '__floatdisf', '__floatundidf', '__floatundisf',
                    '__fixdfdi', '__fixsfdi', '__fixunsdfdi', '__fixunssfdi',
                    '__negdi2', '__floatdixf', '__floatundixf', '__fixxfdi', '__fixunsxfdi',
                    '__absvdi2', '__addvdi3', '__subvdi3', '__mulvdi3', '__negvdi2',
                    '__ffsdi2', '__clzdi2', '__ctzdi2', '__popcountdi2', '__paritydi2'))
    return sorted({s['name'] for s in image.symbols(dynamic=True)
                   if s['section'] == 0 and s['binding'] in (1,2) and s['name'] in helpers})


def compiler_library(piece):
    return piece.casefold().startswith(('usr/lib/gcc-lib/', 'usr/lib/gcc/'))


def owned_declaration(expectations):
    from .kitproof import validate_keys
    for key in ('compiler_exits', 'assembler_exits'):
        if key in expectations:
            validate_keys({'exits': expectations[key]}, key, {'exits'})
    declaration = expectations.get('compiler_owned')
    if declaration is not None and (not isinstance(declaration, dict) or
            declaration.get('result') != 'not applicable' or
            not isinstance(declaration.get('reason'), str) or not declaration['reason'].strip()):
        raise ReconError('proof: compiler_owned requires result="not applicable" and a reason')
    originals = expectations.get('original')
    if not isinstance(originals, list) or not originals or any(not isinstance(spec, dict) for spec in originals):
        raise ReconError('proof: expected nonempty [[original]] tables with a name')
    spellings = {}
    for spec in originals:
        for key, piece in validate_claims(spec).items():
            if key in spellings and spellings[key] != piece:
                raise ReconError(f'proof: piece paths differ only in case: {spellings[key]!r}, {piece!r}')
            spellings[key] = piece
        selected_pieces(spec, False, validated=True)
        if declaration and any(compiler_library(p) for p in spec.get('pieces', [])):
            raise ReconError('proof: compiler library presence contradicts not applicable declaration')
    if any(not isinstance(spec.get('name'), str) or not spec['name'].strip() for spec in originals):
        raise ReconError('proof: expected nonempty [[original]] tables with a name')
    return declaration


def claim_path(root, piece):
    root = root.resolve()
    path = root_path(root, piece)
    logical = root/piece
    if path != logical:
        raise ReconError(f'proof: claim traverses a symbolic link: {piece}; real path {path.relative_to(root)}')
    return path


def compiler_owned(root, expectations, config, *, validated=False):
    declaration = expectations.get('compiler_owned') if validated else owned_declaration(expectations)
    pieces = {}
    reports = []
    passed = True
    for spec in expectations['original']:
        for piece in dict.fromkeys([*spec.get('pieces', []), *spec.get('optional', {}), *spec.get('absent', {})]):
            claim_path(root, piece)
        program = spec['name']
        data = config.original(program).read_bytes()
        metadata = elf(data)
        image = ELFFile(data)
        if image.bits != 32 or image.header[1] != 3 or image.header[0] not in (2,3):
            raise ReconError(f'{program}: expected linked i386 ELF')
        functions = {}
        for function in image.functions():
            functions.setdefault(function['name'], []).append(function)
        dynamic = [n for n in metadata['needed_libraries'] if n.startswith(('libstdc++', 'libsupc++'))]
        comparisons = {}
        for piece, reason in selected_pieces(spec, image.is_shared_library(), validated=True):
            claim_path(root, piece)
            # Header-emitted inline/template code is not static runtime evidence.
            if dynamic and Path(piece).name in ('libstdc++.a', 'libsupc++.a'):
                continue
            if piece not in pieces:
                path = claim_path(root, piece)
                if not path.is_file():
                    raise ReconError(f'{piece}: installed piece missing')
                pieces[piece] = piece_functions(path)
            candidates = pieces[piece]
            result = compare_piece(candidates, functions)
            result['optional'] = reason
            result['absence_reason'] = spec.get('absent', {}).get(piece)
            # Equal trivial functions and bounded prefixes are always listed,
            # but neither can establish library ownership.
            substantial_equal = set(result['equal']) - set(result['trivial'])
            result['archive'] = (root_path(root.resolve(), piece).read_bytes().startswith(b'!<arch>\n'))
            if result['archive']:
                result['nontrivial_missing'] = []
            if result['absence_reason']:
                # Absence is a name-based claim; duplicate local definitions
                # cannot establish absence even though presence ignores them.
                result['ambiguous'] = sorted(set(result['ambiguous']) | {
                    f['name'] for f in candidates if len(functions.get(f['name'], [])) > 1})
                result['passed'] = not (substantial_equal or result['ambiguous'])
            else:
                bad = result['different'] or result['ambiguous']
                if reason:
                    bad = bad or result['local_different']
                if not result['archive']:
                    bad = bad or result['nontrivial_missing']
                result['passed'] = bool((result['evidence'] or reason) and not bad)
            comparisons[piece] = result
        evidence = any(r['evidence'] for piece,r in comparisons.items()
                       if compiler_library(piece) and not r['absence_reason'])
        cpp = [r for piece,r in comparisons.items() if Path(piece).name in ('libstdc++.a','libsupc++.a')]
        runtime = {'__cxa_throw', '__gxx_personality_v0', '_Znwj', '_ZdlPv', '__cxa_allocate_exception'}
        static = sorted(runtime.intersection(name for r in cpp for name in r['evidence']))
        has_cpp = any(name.startswith('_Z') for name in functions)
        linkage = ('static runtime code present' if static else 'dynamic' if dynamic else
                   'indeterminate' if has_cpp else 'no C++ runtime detected')
        if static and dynamic: linkage += ' (also has a dynamic C++ dependency)'
        reports.append(dict(program=program, sha256=hashlib.sha256(data).hexdigest(), pieces=comparisons,
                            cpp_linkage=linkage, cpp_evidence=static, cpp_needed=dynamic,
                            imported_helpers=imported_helpers(image)))
        if (not evidence and not declaration) or not all(r['passed'] for r in comparisons.values()) or linkage == 'indeterminate':
            passed = False
    return reports, passed and bool(reports)


def prove(config, name):
    cleanup(config)
    source = folder(config, name)
    entries = read_lock(source/'lock')
    kit = kits.load(source, entries)
    with (source/'expect.toml').open('rb') as stream: expected = tomllib.load(stream)
    if not kit or kit['kind'] != 'tools' and not kit.get('sources'):
        owned_declaration(expected)
    else:
        from .kitproof import validate
        validate(expected, kit['kind'] == 'tools')
    entries, kit, root, recorded = check_install(config, name)
    cache = cache_root(config, name)
    owner = Holder(config.root)
    try:
        if kit.get('kind') == 'tools' or kit.get('sources'):
            from .kitproof import prove as prove_kit
            return prove_kit(config, name, entries, kit, expected, recorded, owner)
        return prove_owned(config, name, source, entries, expected, cache, root, recorded, owner)
    finally:
        try:
            owner.close()
        except Exception as error:
            cleanup_note(config, error, required=True)


def prove_owned(config, name, source, entries, expected, cache, root, recorded, owner):
    checks = []
    declaration = expected.get('compiler_owned')
    work_cache = config.root/'cache/work'; work_cache.mkdir(parents=True, exist_ok=True)
    temporary = tempfile.TemporaryDirectory(prefix='proof-'+digest(owner.id)+'-', dir=work_cache)
    try:
        work = Path(temporary.name)
        # Hold the directory itself, so replacing a parent path cannot redirect
        # subsequent host I/O. Create all sources before exposing it to a container.
        directory = os.open(work, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW)
        try:
            source_name = 'probe.cpp' if expected['language'] == 'c++' else 'probe.c'
            code = '#include <stddef.h>\nint recon_probe(int x) { return x + 1; }\n'
            if expected['language'] == 'c++':
                code = '#include <vector>\nint recon_probe(int x) { std::vector<int> v(x, 1); return v.size(); }\n'
            write_work_file(directory, source_name, code.encode())
            for label,command,want in [('compiler', [expected['compiler'], '--version'], expected['compiler_version']),
                                        ('assembler', ['as', '--version'], expected['assembler_version'])]:
                result = run(config, name, command, work=work, capture=True)
                actual = result.stdout.splitlines()[0] if result.stdout else ''
                checks.append((label, result.returncode in expected.get(label+'_exits', [0]) and actual == want, actual, want))
            result = run(config, name, [expected['compiler'], '-c', source_name, '-o', 'probe.o'], work=work, capture=True)
            actual = sorted(elf(read_work_file(directory, 'probe.o'))['comments']) if result.returncode == 0 else []
            checks.append(('.comment', result.returncode == 0 and actual == [expected['comment']], repr(actual), expected['comment']))
        finally:
            os.close(directory)
        reports, owned_ok = compiler_owned(root, expected, config, validated=True)
        identity_ok = all(ok for _,ok,_,_ in checks)
        text = f'# Toolchain proof: {name}\n\nLock SHA-256: `{file_hash(source/"lock")}`.\n\n'
        text += f'Image: `{image_tag(config,name)}`. Rootfs SHA-256: `{recorded["rootfs"]}`.\n\n'
        text += f'Identity: {"PASS" if identity_ok else "FAIL"}. Every lock entry verified ({len(entries)} packages).\n\n'
        for label,ok,actual,want in checks:
            text += f'- {label}: {"PASS" if ok else "FAIL"}; observed `{actual}`, expected `{want}`.\n'
        owned_status = 'NOT APPLICABLE' if declaration else 'PASS' if owned_ok else 'FAIL'
        text += f'\nCompiler-owned code: {owned_status}.\n\n'
        if declaration:
            text += declaration['reason']+'\n\n'
            text += f'System pieces and absence claims: {"PASS" if owned_ok else "FAIL"}.\n\n'
        text += 'Relocated i386 fields are masked on both sides. Unknown relocation types fail comparison. '
        text += 'Trivial functions (fewer than 16 bytes after exclusions) are listed as equal, trivial and never count as evidence. Only trailing padding runs ending at the function end, a trailing all-zero remainder and bytes masked on either side are excluded; padding inside a function counts as ordinary bytes. Objects require every non-trivial function equal; archives require non-trivial equality and no global difference or ambiguity. Optional archives also reject local, not equal functions. Local names require a unique original definition. '
        text += 'Zero-size original extents compare over the installed contribution; any remainder must be recognized padding (equal (padded)), including jump-over NOP fill and 0f 1f forms. Zero bytes are accepted only as an entirely zero remainder, never between padding instructions. '
        text += 'The _init/_fini contributions from relocatable .init/.fini sections compare only their installed prefix; fragments are listed. '
        text += 'Each original requires presence evidence under usr/lib/gcc-lib/ or usr/lib/gcc/ unless compiler ownership is declared not applicable. '
        text += 'Fragments alone are not evidence. Claimed absence is judged by symbol name and requires no non-trivial equal function or ambiguous name. Absent functions are not evidence of equality. Proofs 3 and 4 remain outstanding.\n\n'
        for report in reports:
            text += f'## {report["program"]}\n\nOriginal SHA-256: `{report["sha256"]}`.\n\n'
            text += f'C++ library linkage: {report["cpp_linkage"]}. '
            text += f'Defined matching runtime symbols: {", ".join(report["cpp_evidence"]) or "none"}. '
            text += f'Dynamic dependencies: {", ".join(report["cpp_needed"]) or "none"}.\n\n'
            text += '| Piece | Found | Equal | Different | Local, not equal | Ambiguous | Absent | Equal, trivial | Evidence |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |\n'
            for piece,r in report['pieces'].items():
                text += '| '+piece+' | '+' | '.join(str(len(r[k])) for k in ('found','equal','different','local_different','ambiguous','absent','trivial','evidence'))+' |\n'
            for piece,r in report['pieces'].items():
                text += f'\n{piece}: {"PASS" if r["passed"] else "FAIL"}.'
                if r['optional'] and not r['evidence'] and r['passed']:
                    text += ' Optional without non-trivial evidence: '+r['optional']
                if r['absence_reason']:
                    text += ' Claimed absent: '+r['absence_reason']
                    if Path(piece).name == 'libgcc.a':
                        text += ' Undefined 64-bit helpers in .dynsym: '+(', '.join(report['imported_helpers']) or 'none')+'.'
                text += '\n'
                for kind in ('different','local_different','ambiguous','nontrivial_missing','inferred','fragments','padded','trivial','evidence'):
                    if r[kind] and not (kind == 'nontrivial_missing' and r['absence_reason']):
                        label = {'padded': 'equal (padded)', 'local_different': 'local, not equal', 'trivial': 'equal, trivial', 'nontrivial_missing': 'non-trivial, not found'}.get(kind, kind)
                        text += f'\n{piece}, {label}:\n\n'+''.join('- `'+n+'`\n' for n in r[kind])
        generated(config.root, f'toolchains/{name}/proof.md', text.encode())
        print(f'{name}: identity {"PASS" if identity_ok else "FAIL"}; compiler-owned code {owned_status}')
        if declaration:
            print(f'{name}: system pieces and absence claims {"PASS" if owned_ok else "FAIL"}; {declaration["reason"]}')
        return 0 if identity_ok and owned_ok else 1

    finally:
        try:
            temporary.cleanup()
        except Exception as error:
            cleanup_note(config, error, required=True)


def write_work_file(directory, name, data):
    """Create a fresh regular file relative to a held container-work directory."""
    try:
        fd = os.open(name, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600, dir_fd=directory)
        with os.fdopen(fd, 'wb') as stream:
            stream.write(data)
    except OSError as error:
        raise ReconError(f'proof: cannot create fresh work file {name}: {error}') from error


def read_work_file(directory, name):
    """Do not follow links, accept special files, or block on a substituted FIFO."""
    try:
        before = os.lstat(name, dir_fd=directory)
        if not stat.S_ISREG(before.st_mode):
            raise ReconError(f'proof: {name} must be a regular file')
        fd = os.open(name, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=directory)
        with os.fdopen(fd, 'rb') as stream:
            opened = os.fstat(stream.fileno())
            if not stat.S_ISREG(opened.st_mode) or (before.st_dev, before.st_ino) != (opened.st_dev, opened.st_ino):
                raise ReconError(f'proof: {name} must remain the same regular file')
            if opened.st_size > 64*1024*1024:
                raise ReconError(f'proof: {name} exceeds 64 MiB limit')
            data = stream.read(64*1024*1024+1)
            if len(data) > 64*1024*1024:
                raise ReconError(f'proof: {name} exceeds 64 MiB limit')
            return data
    except OSError as error:
        raise ReconError(f'proof: cannot read regular file {name}: {error}') from error


@contextmanager
def proof_runner(config, name, kit, *, work=None, checkout=False, readonly_sources=()):
    """A runner's preparation and tools share one disposable, offline container."""
    spec = kit.get('runner')
    if spec is None:
        yield lambda command, **kw: run(config, name, command, work=work, **kw)
        return
    kits.validate_runner(spec)
    cleanup(config)
    owner = Holder(config.root)
    container = container_prefix(config)+digest(owner.id)+'-'+uuid.uuid4().hex
    temporary = None
    started = False
    failure = None
    limit = spec.get('timeout', 60)

    def bounded(arguments, command, phase, **kw):
        try:
            return engine(config, arguments, stdin=subprocess.DEVNULL, timeout=limit, **kw)
        except subprocess.TimeoutExpired as error:
            raise ReconError(f'{phase}: time limit {limit}s exceeded: {command!r}') from error

    def execute(command, *, capture=False, merged=False):
        nonlocal started, failure
        if not kits.command(command):
            raise ReconError('toolchain run: command is required')
        if failure:
            raise ReconError(failure)
        if not started:
            try:
                result = bounded(arguments, ['busybox', 'sleep', '2147483647'], 'runner start',
                                 stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            except ReconError as error:
                failure = str(error)
                raise
            if result.returncode:
                failure = f'runner start: exit {result.returncode}: {result.stderr!r}'
                raise ReconError(failure)
            started = True
            try:
                for prepare in spec.get('prepare', []):
                    result = invoke(prepare, capture=True)
                    if result.returncode:
                        raise ReconError(f'{prepare!r}: exit {result.returncode}: {result.stderr or result.stdout}')
            except ReconError as error:
                failure = 'runner prepare: '+str(error)
                raise ReconError(failure) from error
        return invoke(command, capture=capture, merged=merged)

    def invoke(command, *, capture=False, merged=False):
        nonlocal failure
        kw = {'stdout': subprocess.PIPE, 'stderr': subprocess.STDOUT if merged else subprocess.PIPE} if capture or merged else {}
        try:
            result = bounded(['exec', '--workdir', '/work', container, *command], command, 'runner command', **kw)
        except ReconError as error:
            failure = str(error)
            raise
        for stream in ('stdout', 'stderr'):
            value = getattr(result, stream, None)
            if isinstance(value, bytes):
                setattr(result, stream, value.decode('utf-8', 'replace'))
        return result

    unwinding = False
    try:
        if work is None:
            cache = config.root/'cache/work'; cache.mkdir(parents=True, exist_ok=True)
            temporary = tempfile.TemporaryDirectory(prefix='run-'+digest(owner.id)+'-', dir=cache)
            work = Path(temporary.name)
        work = config.path(work).resolve()
        (config.root/'cache/work').mkdir(parents=True, exist_ok=True)
        validate_work(config, work)
        work.mkdir(parents=True, exist_ok=True)
        validate_work(config, work)
        arguments = ['run', '-d', '--name', container, '--pull=never', '--platform=linux/386',
                     '--network=none', '--read-only', '--tmpfs', '/tmp:rw,exec,mode=1777',
                     '--user', f'{os.getuid()}:{os.getgid()}']
        executable = config.data.get('container', {}).get('engine', 'podman')
        if Path(executable).name == 'podman':
            arguments.append('--userns=keep-id')
        for key, value in sorted(spec.get('environment', {}).items()):
            arguments += ['--env', key+'='+value]
        for source, destination in readonly_sources:
            arguments += ['--mount', f'type=bind,src={source},dst={destination},readonly']
        if checkout:
            arguments += ['--volume', str(config.root.resolve())+':/checkout:ro']
        arguments += ['--volume', str(work)+':/work:rw', '--workdir', '/work',
                      image_tag(config, name), 'busybox', 'sleep', '2147483647']
        yield execute
    except BaseException:
        unwinding = True
        raise
    finally:
        try:
            if started and spec.get('shutdown'):
                # Preserve an escaping failure; a caught failure must be reported with shutdown.
                caught_failure = failure
                try:
                    result = invoke(spec['shutdown'], capture=True)
                    if result.returncode:
                        raise ReconError(f'runner shutdown: {spec["shutdown"]!r}: exit {result.returncode}')
                except ReconError as error:
                    cleanup_note(config, error, required=True)
                    if not unwinding:
                        unwinding = True
                        if caught_failure:
                            raise ReconError(f'{caught_failure}; {error}') from error
                        raise
        finally:
            try:
                if not remove_container(config, container):
                    error = ReconError('runner container removal failed; outputs cannot be read')
                    cleanup_note(config, error, required=True)
                    if not unwinding:
                        if failure:
                            raise ReconError(f'{failure}; {error}') from error
                        raise error
            finally:
                try:
                    if temporary is not None:
                        temporary.cleanup()
                finally:
                    owner.close()
