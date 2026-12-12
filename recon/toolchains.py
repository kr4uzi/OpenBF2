"""Content-pinned scratch images, one container entry point, and measured proofs."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import tomllib

from .config import ReconError
from .identify import ELFFile, elf
from .journal import generated
from .packages import ar_members, read_lock, resolve, download, unpack_deb, verify
from .state import State
from .util import atomic_bytes, atomic_json, file_hash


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
    return subprocess.run([executable, *arguments], **kwargs)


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
            sh = newroot/'bin/sh'; sh.parent.mkdir(parents=True, exist_ok=True)
            if sh.exists() or sh.is_symlink(): sh.unlink()
            sh.symlink_to('busybox')
            # Busybox's shell may need /tmp; no package scripts or host files enter the image.
            (newroot/'tmp').mkdir(exist_ok=True); (newroot/'tmp').chmod(0o777)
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
    for name in selected:
        setup_one(config, name, resolve_pending=resolve_pending)


def run(config, name, command, *, work=None, capture=False):
    """All compiler/container executions, including proofs, go through this entry point."""
    read_lock(folder(config, name)/'lock')
    if not command:
        raise ReconError('toolchain run: command is required after --')
    work = Path(work or config.root).resolve()
    executable = config.data.get('container', {}).get('engine', 'podman')
    arguments = ['run', '--rm', '--pull=never', '--platform=linux/386', '--network=none', '--user', f'{os.getuid()}:{os.getgid()}']
    if Path(executable).name == 'podman':
        arguments.append('--userns=keep-id')
    arguments += ['--volume', str(work)+':/work', '--workdir', '/work', image_tag(config, name), *command]
    return engine(config, arguments, capture_output=capture, text=capture)


def masked_equal(left, right):
    length = len(left['code'])
    if not length or left['unsupported'] or right['unsupported']:
        return False
    if len(right['code']) != length and not (left.get('fragment') and len(right['code']) >= length):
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
    for function in functions: by_name.setdefault(function['name'], []).append(function)
    found, equal, different, ambiguous, inferred, fragments = [], [], [], [], [], []
    for name,candidates in sorted(by_name.items()):
        witnesses = originals.get(name, [])
        if not witnesses: continue
        found.append(name)
        if len(witnesses) != 1:
            ambiguous.append(name)
        elif any(masked_equal(candidate, witnesses[0]) for candidate in candidates):
            equal.append(name)
        else:
            different.append(name)
        if witnesses and (any(c['inferred'] for c in candidates) or any(w['inferred'] for w in witnesses)):
            inferred.append(name)
        if any(c.get('fragment') for c in candidates):
            fragments.append(name)
    return dict(found=found, equal=equal, different=different, ambiguous=ambiguous, inferred=inferred,
                fragments=fragments, absent=sorted(set(by_name)-set(found)))


def compiler_owned(root, expectations, config):
    pieces = {}
    for piece in expectations['pieces']:
        paths = sorted(p for p in root.rglob(piece) if p.is_file())
        # A package can expose the same file through multiple symlinks.
        unique = {p.resolve(): p for p in paths}
        if len(unique) != 1:
            raise ReconError(f'{piece}: expected one installed piece, found {len(unique)}')
        path = next(iter(unique.values()))
        if root.resolve() not in path.resolve().parents:
            raise ReconError(f'{piece}: escapes rootfs')
        pieces[piece] = piece_functions(path)
    reports = []
    passed = True
    for program in expectations['originals']:
        data = config.original(program).read_bytes()
        metadata = elf(data)
        image = ELFFile(data)
        if image.bits != 32 or image.header[1] != 3:
            raise ReconError(f'{program}: expected i386 ELF')
        functions = {}
        for function in image.functions(): functions.setdefault(function['name'], []).append(function)
        comparisons = {piece: compare_piece(values, functions) for piece,values in pieces.items()}
        found = sum(len(r['found']) for r in comparisons.values())
        bad = sum(len(r['different'])+len(r['ambiguous']) for r in comparisons.values())
        cpp = [r for piece,r in comparisons.items() if piece in ('libstdc++.a','libsupc++.a')]
        # Out-of-line runtime definitions, unlike inline std:: templates, establish static linkage.
        runtime = {'__cxa_throw', '__gxx_personality_v0', '_Znwj', '_ZdlPv', '__cxa_allocate_exception'}
        static = sorted(runtime.intersection(name for r in cpp for name in r['equal']))
        dynamic = [n for n in metadata['needed_libraries'] if n.startswith(('libstdc++', 'libsupc++'))]
        has_cpp = any(name.startswith('_Z') for name in functions)
        linkage = ('static runtime code present' if static else 'dynamic' if dynamic else
                   'indeterminate' if has_cpp else 'no C++ runtime detected')
        if static and dynamic: linkage += ' (also has a dynamic C++ dependency)'
        reports.append(dict(program=program, sha256=hashlib.sha256(data).hexdigest(), pieces=comparisons,
                            cpp_linkage=linkage, cpp_evidence=static, cpp_needed=dynamic))
        if not found or bad or linkage == 'indeterminate': passed = False
    return reports, passed


def prove(config, name):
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
    checks = []
    with tempfile.TemporaryDirectory(prefix='proof-', dir=cache) as temporary:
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
    text += 'Zero-size functions use the next symbol or section end; inferred extents are listed. '
    text += 'The _init/_fini contributions from relocatable .init/.fini sections compare only their installed prefix; fragments are listed. '
    text += 'Absent functions are not evidence of equality. Proofs 3 and 4 remain outstanding.\n\n'
    for report in reports:
        text += f'## {report["program"]}\n\nOriginal SHA-256: `{report["sha256"]}`.\n\n'
        text += f'C++ library linkage: {report["cpp_linkage"]}. '
        text += f'Defined matching runtime symbols: {", ".join(report["cpp_evidence"]) or "none"}. '
        text += f'Dynamic dependencies: {", ".join(report["cpp_needed"]) or "none"}.\n\n'
        text += '| Piece | Found | Equal | Different | Ambiguous | Absent |\n| --- | ---: | ---: | ---: | ---: | ---: |\n'
        for piece,r in report['pieces'].items():
            text += '| '+piece+' | '+' | '.join(str(len(r[k])) for k in ('found','equal','different','ambiguous','absent'))+' |\n'
        for piece,r in report['pieces'].items():
            for kind in ('different','ambiguous','inferred','fragments'):
                if r[kind]:
                    text += f'\n{piece}, {kind}:\n\n'+''.join('- `'+n+'`\n' for n in r[kind])
    generated(config.root, f'toolchains/{name}/proof.md', text.encode())
    print(f'{name}: identity {"PASS" if identity_ok else "FAIL"}; compiler-owned code {"PASS" if owned_ok else "FAIL"}')
    return 0 if identity_ok and owned_ok else 1
