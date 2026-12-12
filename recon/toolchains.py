"""Content-pinned scratch images, one container entry point, and measured proofs."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import tomllib
import uuid

from .output import status as print
from .config import ReconError
from .identify import ELFFile, elf
from .journal import generated
from .lifetime import CommandInterrupted
from .packages import ar_members, read_lock, resolve, download, unpack_deb, verify, root_path, safe_name, validate_symlinks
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
    return f'recon-{name}:'+file_hash(folder(config, name)/'lock')[:12]


def engine(config, arguments, **kwargs):
    executable = config.data.get('container', {}).get('engine', 'podman')
    try:
        return subprocess.run([executable, *arguments], **kwargs)
    except OSError as error:
        raise ReconError(f'container engine {executable!r} unavailable: {error}') from error


def container_prefix(config):
    return 'recon-'+digest(str(config.root.resolve()))[:12]+'-'


def cleanup_note(config, error):
    if not getattr(config, '_cleanup_noted', False):
        config._cleanup_noted = True
        print(f'container cleanup note: {error}', file=sys.stderr)


def remove_container(config, name):
    try:
        result = engine(config, ['rm', '--force', name], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if result.returncode:
            raise ReconError(f'cannot remove {name} (exit {result.returncode})')
    except CommandInterrupted:
        # The first handled signal may arrive in cleanup itself. The command
        # handler defers subsequent signals while this retry finishes.
        remove_container(config, name)
        raise
    except (ReconError, OSError) as error:
        cleanup_note(config, error)


def cleanup(config):
    """Best-effort collection of this checkout's resources with dead owners."""
    prefix = container_prefix(config)
    if names(config):
        try:
            result = engine(config, ['ps', '--all', '--filter', 'name='+prefix, '--format', '{{.Names}}'],
                            capture_output=True, text=True)
            if result.returncode:
                raise ReconError(f'cannot list owned containers (exit {result.returncode})')
            for name in result.stdout.splitlines():
                if not re.fullmatch(re.escape(prefix)+r'[0-9a-f]{64}-[a-z0-9-]+', name):
                    continue
                token = name[len(prefix):len(prefix)+64]
                if not owner_alive(config.root, token):
                    remove_container(config, name)
        except (ReconError, OSError) as error:
            cleanup_note(config, error)
    paths = list((config.root/'cache/toolchains').glob('*/proof-*'))
    paths += list((config.root/'cache/work').glob('proof-*'))
    paths += list((config.root/'cache/work').glob('run-*'))
    for path in paths:
        match = re.fullmatch(r'(?:proof|run)-([0-9a-f]{64})-[a-z0-9_-]+', path.name)
        if match and path.is_dir() and not path.is_symlink() and not owner_alive(config.root, match[1]):
            try:
                shutil.rmtree(path)
            except OSError as error:
                cleanup_note(config, error)


def image_exists(config, name):
    return engine(config, ['image', 'inspect', image_tag(config, name)], stdout=subprocess.DEVNULL,
                  stderr=subprocess.DEVNULL).returncode == 0


def root_hash(root):
    h = hashlib.sha256()
    for p in sorted(root.rglob('*')):
        relative = p.relative_to(root).as_posix()
        if p.is_symlink():
            value = ['link', relative, os.readlink(p)]
        elif p.is_file():
            value = ['file', relative, p.stat().st_mode & 0o777, file_hash(p)]
        elif p.is_dir():
            value = ['dir', relative, p.stat().st_mode & 0o777]
        else:
            raise ReconError(f'toolchain: unexpected rootfs entry {relative}')
        h.update((json.dumps(value)+'\n').encode())
    return h.hexdigest()


def cache_root(config, name):
    folder(config, name)
    return config.root/'cache/toolchains'/name


def setup_one(config, name, *, resolve_pending=False):
    source = folder(config, name)
    if resolve_pending:
        resolve(source/'lock')
        print('review and commit the lock, then run setup')
        return
    entries = read_lock(source/'lock')
    pin = file_hash(source/'lock')
    cache = cache_root(config, name); cache.mkdir(parents=True, exist_ok=True)
    state = State(config.root)
    stage = 'setup-toolchain:'+name
    try:
        state.stage_start(stage, pin)
        packages = [download(e, config.root/'cache/downloads') for e in entries]
        root = cache/'rootfs'; marker = cache/'built.json'
        recorded = json.loads(marker.read_text()) if marker.exists() else {}
        unchanged = (root.is_dir() and recorded.get('lock') == pin and recorded.get('rootfs') == root_hash(root))
        if unchanged and image_exists(config, name):
            state.stage_end(stage, detail='inputs unchanged')
            print(f'{name}: skipped (inputs unchanged)')
            return
        with tempfile.TemporaryDirectory(prefix='build-', dir=cache) as temporary:
            context = Path(temporary)
            newroot = context/'rootfs'; newroot.mkdir()
            for package in packages:
                unpack_deb(package.read_bytes(), newroot)
            sh = root_path(newroot, 'bin/sh', follow_final=False); sh.parent.mkdir(parents=True, exist_ok=True)
            if sh.is_dir() and not sh.is_symlink():
                raise ReconError('toolchain: shell link replaces directory')
            if sh.exists() or sh.is_symlink(): sh.unlink()
            sh.symlink_to('busybox')
            # Busybox's shell may need /tmp; no package scripts or host files enter the image.
            temporary_root = root_path(newroot, 'tmp')
            temporary_root.mkdir(exist_ok=True); temporary_root.chmod(0o777)
            validate_symlinks(newroot)
            atomic_bytes(context/'Containerfile', b'FROM scratch\nCOPY rootfs/ /\nWORKDIR /work\n')
            command = ['build', '--platform=linux/386', '--network=none', '-t', image_tag(config, name),
                       '-f', str(context/'Containerfile'), str(context)]
            result = engine(config, command)
            if result.returncode:
                raise ReconError(f'{name}: container build exited {result.returncode}')
            sha = root_hash(newroot)
            if root.exists(): shutil.rmtree(root)
            newroot.rename(root)
            atomic_json(marker, {'lock': pin, 'rootfs': sha})
        state.stage_end(stage, detail=image_tag(config, name))
        print(f'{name}: built {image_tag(config, name)}')
    except BaseException as error:
        state.stage_end(stage, 'failed', str(error))
        raise
    finally:
        state.close()


def setup(config, name=None, *, resolve_pending=False):
    selected = [name] if name else names(config)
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


def run(config, name, command, *, work=None, capture=False):
    """Offline compiler: read-only checkout and one explicit writable work area."""
    read_lock(folder(config, name)/'lock')
    if not command:
        raise ReconError('toolchain run: command is required after --')
    cleanup(config)
    temporary = None
    if work is not None:
        work = config.path(work).resolve()
        root = config.root.resolve()
        if work == root or root.is_relative_to(work):
            raise ReconError('toolchain run: work folder must not contain the checkout')
        if any(work.is_relative_to(p) or p.is_relative_to(work) for p in git_directories(root)):
            raise ReconError('toolchain run: work folder must not expose Git metadata')
        if work.is_relative_to(root):
            relative = work.relative_to(root)
            if relative.parts[:2] != ('cache', 'work') or len(relative.parts) < 3:
                raise ReconError('toolchain run: work inside checkout must be a folder under cache/work/')
        work.mkdir(parents=True, exist_ok=True)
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
        arguments += ['--volume', str(config.root.resolve())+':/checkout:ro',
                      '--volume', str(work)+':/work:rw', '--workdir', '/work', image_tag(config, name), *command]
        return engine(config, arguments, capture_output=capture, text=capture)
    finally:
        try:
            remove_container(config, container)
        finally:
            owner.close()
            if temporary is not None:
                temporary.cleanup()


PADDING = (b'\x90', b'\x8d\x76\x00', b'\x8d\x74\x26\x00', b'\x8d\xb6\x00\x00\x00\x00',
           b'\x8d\xb4\x26\x00\x00\x00\x00', b'\x8d\xbc\x27\x00\x00\x00\x00', b'\x66\x90', b'\x89\xf6', b'\x8d\xbf\x00\x00\x00\x00')


def padding_only(code):
    cursor = 0
    while cursor < len(code):
        if not any(code[cursor:]):
            return True
        for instruction in PADDING:
            if code.startswith(instruction, cursor):
                cursor += len(instruction)
                break
        else:
            return False
    return True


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
                absent=sorted(set(by_name)-set(found)))


def selected_pieces(spec, shared):
    selected = []
    optional = spec.get('optional', {})
    if not isinstance(optional, dict) or any(not isinstance(v,str) or not v.strip() for v in optional.values()):
        raise ReconError('proof: optional pieces require a reason')
    if set(optional)-set(spec['pieces']):
        raise ReconError('proof: optional piece is not claimed')
    for piece in spec['pieces']:
        path = safe_name(piece)
        if len(path.parts) < 2:
            raise ReconError('proof: pieces require paths in the rootfs')
        if shared and path.name == 'crt1.o':
            continue
        replacement = {'crtbegin.o':'crtbeginS.o', 'crtend.o':'crtendS.o'} if shared else {
            'crtbeginS.o':'crtbegin.o', 'crtendS.o':'crtend.o'}
        chosen = path.with_name(replacement.get(path.name, path.name)).as_posix()
        selected.append((chosen, optional.get(piece)))
    if len({p for p,_ in selected}) != len(selected):
        raise ReconError('proof: duplicate selected piece')
    return selected


def compiler_owned(root, expectations, config):
    pieces = {}
    reports = []
    passed = True
    for spec in expectations['original']:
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
        for piece, reason in selected_pieces(spec, image.is_shared_library()):
            # Header-emitted inline/template code is not static runtime evidence.
            if dynamic and Path(piece).name in ('libstdc++.a', 'libsupc++.a'):
                continue
            if piece not in pieces:
                path = root_path(root.resolve(), piece)
                if not path.is_file():
                    raise ReconError(f'{piece}: installed piece missing')
                pieces[piece] = piece_functions(path)
            result = compare_piece(pieces[piece], functions)
            result['optional'] = reason
            evidence = result['equal'] or (reason and not result['found'])
            result['passed'] = bool(evidence and not result['different'] and not result['ambiguous'])
            comparisons[piece] = result
        found = sum(len(r['found']) for r in comparisons.values())
        cpp = [r for piece,r in comparisons.items() if Path(piece).name in ('libstdc++.a','libsupc++.a')]
        runtime = {'__cxa_throw', '__gxx_personality_v0', '_Znwj', '_ZdlPv', '__cxa_allocate_exception'}
        static = sorted(runtime.intersection(name for r in cpp for name in r['equal']))
        has_cpp = any(name.startswith('_Z') for name in functions)
        linkage = ('static runtime code present' if static else 'dynamic' if dynamic else
                   'indeterminate' if has_cpp else 'no C++ runtime detected')
        if static and dynamic: linkage += ' (also has a dynamic C++ dependency)'
        reports.append(dict(program=program, sha256=hashlib.sha256(data).hexdigest(), pieces=comparisons,
                            cpp_linkage=linkage, cpp_evidence=static, cpp_needed=dynamic))
        if not found or not all(r['passed'] for r in comparisons.values()) or linkage == 'indeterminate':
            passed = False
    return reports, passed and bool(reports)


def prove(config, name):
    cleanup(config)
    source = folder(config, name)
    entries = read_lock(source/'lock')
    with (source/'expect.toml').open('rb') as stream: expected = tomllib.load(stream)
    cache = cache_root(config, name); root = cache/'rootfs'
    marker = cache/'built.json'
    if not marker.exists(): raise ReconError(f'{name}: run setup --only toolchains first')
    recorded = json.loads(marker.read_text())
    if recorded['lock'] != file_hash(source/'lock') or recorded['rootfs'] != root_hash(root):
        raise ReconError(f'{name}: rootfs or lock changed; run setup again')
    for entry in entries: verify(config.root/'cache/downloads'/(entry.sha256+'.deb'), entry)
    owner = Holder(config.root)
    try:
        return prove_owned(config, name, source, entries, expected, cache, root, recorded, owner)
    finally:
        owner.close()


def prove_owned(config, name, source, entries, expected, cache, root, recorded, owner):
    checks = []
    work_cache = config.root/'cache/work'; work_cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='proof-'+digest(owner.id)+'-', dir=work_cache) as temporary:
        work = Path(temporary)
        for label,command,want in [('compiler', [expected['compiler'], '--version'], expected['compiler_version']),
                                    ('assembler', ['as', '--version'], expected['assembler_version'])]:
            result = run(config, name, command, work=work, capture=True)
            actual = result.stdout.splitlines()[0] if result.stdout else ''
            checks.append((label, result.returncode == 0 and actual == want, actual, want))
        source_name = 'probe.cpp' if expected['language'] == 'c++' else 'probe.c'
        code = '#include <stddef.h>\nint recon_probe(int x) { return x + 1; }\n'
        if expected['language'] == 'c++':
            code = '#include <vector>\nint recon_probe(int x) { std::vector<int> v(x, 1); return v.size(); }\n'
        (work/source_name).write_text(code)
        result = run(config, name, [expected['compiler'], '-c', source_name, '-o', 'probe.o'], work=work, capture=True)
        actual = sorted(elf((work/'probe.o').read_bytes())['comments']) if result.returncode == 0 and (work/'probe.o').is_file() else []
        checks.append(('.comment', result.returncode == 0 and actual == [expected['comment']], repr(actual), expected['comment']))
    reports, owned_ok = compiler_owned(root, expected, config)
    identity_ok = all(ok for _,ok,_,_ in checks)
    text = f'# Toolchain proof: {name}\n\nLock SHA-256: `{file_hash(source/"lock")}`.\n\n'
    text += f'Image: `{image_tag(config,name)}`. Rootfs SHA-256: `{recorded["rootfs"]}`.\n\n'
    text += f'Identity: {"PASS" if identity_ok else "FAIL"}. Every lock entry verified ({len(entries)} packages).\n\n'
    for label,ok,actual,want in checks:
        text += f'- {label}: {"PASS" if ok else "FAIL"}; observed `{actual}`, expected `{want}`.\n'
    text += f'\nCompiler-owned code: {"PASS" if owned_ok else "FAIL"}.\n\n'
    text += 'Relocated i386 fields are masked on both sides. Unknown relocation types fail comparison. '
    text += 'A local name is evidence only when unique among original function symbols; local, not equal is listed without failing other equal evidence. Any equal member counts: the piece contains the code, without identifying which member the linker took. Zero-size original extents compare over the installed contribution; any remainder must be recognized padding (equal (padded)). '
    text += 'Recognized padding includes 89 f6, 8d bf 00 00 00 00 and 8d b6 00 00 00 00. Zero bytes are accepted only as an entirely zero remainder, never between padding instructions. '
    text += 'The _init/_fini contributions from relocatable .init/.fini sections compare only their installed prefix; fragments are listed. '
    text += 'Absent functions are not evidence of equality. Proofs 3 and 4 remain outstanding.\n\n'
    for report in reports:
        text += f'## {report["program"]}\n\nOriginal SHA-256: `{report["sha256"]}`.\n\n'
        text += f'C++ library linkage: {report["cpp_linkage"]}. '
        text += f'Defined matching runtime symbols: {", ".join(report["cpp_evidence"]) or "none"}. '
        text += f'Dynamic dependencies: {", ".join(report["cpp_needed"]) or "none"}.\n\n'
        text += '| Piece | Found | Equal | Different | Local, not equal | Ambiguous | Absent |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: |\n'
        for piece,r in report['pieces'].items():
            text += '| '+piece+' | '+' | '.join(str(len(r[k])) for k in ('found','equal','different','local_different','ambiguous','absent'))+' |\n'
        for piece,r in report['pieces'].items():
            text += f'\n{piece}: {"PASS" if r["passed"] else "FAIL"}.'
            if r['optional']:
                text += ' Optional if absent: '+r['optional']
            text += '\n'
            for kind in ('different','local_different','ambiguous','inferred','fragments','padded'):
                if r[kind]:
                    label = {'padded': 'equal (padded)', 'local_different': 'local, not equal'}.get(kind, kind)
                    text += f'\n{piece}, {label}:\n\n'+''.join('- `'+n+'`\n' for n in r[kind])
    generated(config.root, f'toolchains/{name}/proof.md', text.encode())
    print(f'{name}: identity {"PASS" if identity_ok else "FAIL"}; compiler-owned code {"PASS" if owned_ok else "FAIL"}')
    return 0 if identity_ok and owned_ok else 1
