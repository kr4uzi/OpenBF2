"""Offline toolchain check of the independent function judge with committed sources."""
import hashlib
import os
from pathlib import Path
import tempfile
from collections import Counter

from match import ELF, compare
from .config import ReconError
from .journal import generated
from . import toolchains as tc
from . import unitcheck, buildcheck
from .util import file_hash

COMPILERS = {'gcc336-i386': 'g++-3.3', 'gcc424-i386': 'g++-4.2'}
OPTIONS = ['-O2', '-fno-inline', '-fno-exceptions', '-fno-rtti', '-fno-pic', '-fno-common']
EXPECTED = {'base': None, 'constant': 'match_constant', 'callee': 'match_call', 'order': 'match_order',
            'neighbour': 'match_private'}


def assess(rows, expected):
    if not rows:
        return False
    different = {r['name'] for r in rows if r['state'] == 'different'}
    return (different == ({expected} if expected else set()) and
            all(r['state'] in ('exact', 'different') for r in rows))


def run(config, name):
    if name not in COMPILERS:
        raise ReconError('matchcheck: supported kits: gcc336-i386, gcc424-i386')
    _, kit, _, recorded = tc.check_install(config, name)
    source = config.root/'tests/fixtures/match'
    work_cache = config.root/'cache/work'; work_cache.mkdir(parents=True, exist_ok=True)
    commands, reports, checks, sources = [], {}, [], {}
    mini_labels = set()
    text = f'# Match check: {name}\n\n'
    text += f'Lock SHA-256: `{file_hash(tc.folder(config, name)/"lock")}`.\n\n'
    text += f'Image: `{tc.image_tag(config, name)}`. Rootfs SHA-256: `{recorded["rootfs"]}`.\n\n'
    judge_hash = hashlib.sha256()
    for path in sorted((config.root/'match').glob('*.py')):
        judge_hash.update(path.name.encode()+b'\0'+path.read_bytes())
    text += f'Judge SHA-256: `{judge_hash.hexdigest()}`.\n\n'
    with tempfile.TemporaryDirectory(prefix='matchcheck-', dir=work_cache) as temporary:
        work = Path(temporary)
        for variant in EXPECTED:
            data = (source/(variant+'.cpp')).read_bytes()
            sources[variant] = data
            text += f'{variant}.cpp SHA-256: `{hashlib.sha256(data).hexdigest()}`.\n\n'
        with tc.proof_runner(config, name, kit, work=work, checkout=False) as execute:
            for variant in EXPECTED:
                # All variants represent the same translation unit/file scope.
                (work/'fixture.cpp').write_bytes(sources[variant])
                argv = [COMPILERS[name], *OPTIONS, '-c', 'fixture.cpp', '-o', variant+'.o']
                commands.append(argv)
                result = execute(argv, capture=True, merged=True)
                checks.append((variant+' compile', result.returncode == 0))
            argv = [COMPILERS[name], '-nostdlib', '-Wl,-e,match_entry', 'base.o', '-o', 'program']
            commands.append(argv)
            if all(ok for _, ok in checks):
                result = execute(argv, capture=True, merged=True)
                checks.append(('link', result.returncode == 0))
            else:
                checks.append(('link', False))
            if all(ok for _, ok in checks):
                hashes = unitcheck.build(execute, work, config.root/'tests/fixtures/unit', COMPILERS[name], commands, checks)
                for file, digest in hashes.items():
                    text += f'unit/{file} SHA-256: `{digest}`.\n\n'
        # Read compiler outputs only after the container has ended.
        if all(ok for _, ok in checks):
            directory = os.open(work, os.O_RDONLY | os.O_DIRECTORY)
            try:
                program = ELF(tc.read_work_file(directory, 'program'))
                base_names = None
                for variant, expected in EXPECTED.items():
                    try:
                        rows, _ = compare(program, ELF(tc.read_work_file(directory, variant+'.o')), all_functions=True)
                        names = {r['name'] for r in rows}
                        if base_names is None:
                            base_names = names
                        reports[variant] = rows
                        checks.append((variant+' verdicts', names == base_names and assess(rows, expected)))
                    except ValueError as error:
                        checks.append((variant+' unusable input: '+str(error).replace('\n', ' '), False))
                try:
                    unit_checks, unit_report = unitcheck.inspect(lambda file: tc.read_work_file(directory, file))
                    checks.extend(unit_checks)
                    text += unit_report
                except (ValueError, OSError) as error:
                    checks.append(('unit unusable input: '+str(error).replace('\n', ' '), False))
                try:
                    mini_checks, mini_report = buildcheck.run(config, name, COMPILERS[name],
                                                             tc.read_work_file(directory, 'unit-program0'))
                    checks.extend(mini_checks)
                    mini_labels = {label for label, _ in mini_checks}
                    text += mini_report
                except (ValueError, OSError, ReconError) as error:
                    checks.append(('mini target unusable input: '+str(error).replace('\n', ' '), False))
            finally:
                os.close(directory)
    passed = all(ok for _, ok in checks)
    text += 'Commands (offline kit container; outputs are never executed):\n\n'
    text += ''.join('- `'+' '.join(c)+'`\n' for c in commands)
    text += '\nJudge command for each object: `match function --program program --object VARIANT.o --all`.\n\n'
    for label, ok in checks:
        if label in mini_labels:
            continue
        text += f'- {label}: {"PASS" if ok else "FAIL"}.\n'
    for variant, rows in reports.items():
        text += f'\n## {variant}\n\n'
        text += ', '.join(f'{state} {count}' for state, count in sorted(Counter(r['state'] for r in rows).items()))+'.\n'
        for r in rows:
            if r['state'] == 'exact':
                continue
            text += f'- `{r["name"]}`: {r["state"]}, {r["percentage"]:.2f}%'+('; '+r['reason'] if 'reason' in r else '')+'.\n'
    text += '\nMatch check: '+('PASS' if passed else 'FAIL')+'.\n'
    generated(config.root, f'toolchains/{name}/matchcheck.md', text.encode())
    print(f'{name}: matchcheck {"PASS" if passed else "FAIL"}')
    return 0 if passed else 1
