"""Session-local, sequential GCC runner for a verified build host.

The coordinator sends this module as source. Only the compiler kits and
the original host's toolchain support are required. None requests the
ordinary disposable runner for a command outside the narrow warm subset.
"""
from contextlib import ExitStack
import json
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile
import time
import uuid

from recon import toolchains
from recon.config import ReconError, positive_seconds
from recon.packages import root_path
from recon.state import Holder
from recon.util import digest, file_hash


DRIVERS = {'gcc336-i386': 'g++-3.3', 'gcc424-i386': 'gcc-4.2'}
FLAG = re.compile(
    r'-(?:O[0123s]|m(?:arch|cpu|tune)=[a-zA-Z0-9_-]+|mfpmath=(?:387|sse)|'
    r'm(?:no-)?(?:sse2?|mmx|align-double)|mpreferred-stack-boundary=[2345]|'
    r'fno-(?:pic|PIC)|f(?:no-)?(?:omit-frame-pointer|inline|inline-functions|default-inline|'
    r'float-store|fast-math|unsafe-math-optimizations|exceptions|rtti|merge-constants|'
    r'merge-all-constants|function-sections|data-sections|strict-aliasing|unroll-loops|'
    r'align-(?:functions|jumps|loops|labels))|D[A-Za-z_]\w*(?:=[\w.+/-]+)?)', re.ASCII)


def _check(ok, detail):
    if not ok:
        raise ReconError('warm GCC: '+detail)


def _checkout(arg):
    return arg.startswith('/checkout/') and all(
        re.fullmatch(r'[A-Za-z0-9_+-][A-Za-z0-9_.+-]*', part) for part in arg.split('/')[2:])


def supported(kit, command):
    """Only the exact build.py compile / dependency scan envelope."""
    if (kit not in DRIVERS or not isinstance(command, list) or not 10 <= len(command) <= 512
            or not all(isinstance(arg, str) for arg in command) or command[0] != DRIVERS[kit]
            or command[-9:-4] != ['-MD', '-MF', 'unit.d', '-MT', 'unit.o']
            or not _checkout(command[-3]) or Path(command[-3]).suffix not in ('.c', '.cc', '.cpp', '.cxx')
            or command[-2] != '-o' or (command[-4], command[-1]) not in (('-c', 'unit.o'), ('-E', 'unit.i'))):
        return False
    options = iter(command[1:-9])
    return all(_checkout(next(options, '')) if arg == '-I' else FLAG.fullmatch(arg) for arg in options)


def _stage(sources, checkout):
    for path in sources.rglob('*'):
        target = checkout/path.relative_to(sources)
        info = path.lstat()
        if stat.S_ISDIR(info.st_mode):
            target.mkdir(exist_ok=True)
        else:
            _check(stat.S_ISREG(info.st_mode) and info.st_nlink == 1, 'linked or special source')
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, target, follow_symlinks=False)


def _outputs(job, work, output):
    expected = {'unit.d': 16 << 20, output: 256 << 20}
    _check(set(path.name for path in job.iterdir()) == set(expected), 'missing or unexpected output')
    for name, limit in expected.items():
        info = (job/name).lstat()
        _check(stat.S_ISREG(info.st_mode) and info.st_nlink == 1 and 0 < info.st_size <= limit,
               'invalid compiler output')
    # The transport returns only the dependency list and compiled object.
    for name in expected:
        if name != 'unit.i':
            (job/name).rename(work/name)


class Runner:
    """One channel owns one container. Failures retire it before reuse."""
    def __init__(self, config):
        self.config = config
        self._stack = ExitStack()
        self.key = None
        self.stats = dict(starts=0, commands=0)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    def close(self):
        self.key = None
        self._stack.close()

    def _engine(self, args, timeout):
        try:
            return toolchains.engine(self.config, args, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT if args[0] == 'exec' else subprocess.PIPE,
                                     timeout=timeout)
        except subprocess.TimeoutExpired as error:
            raise ReconError(f'warm GCC: {args[0]} time limit {timeout}s exceeded') from error

    def _verify(self, kit, pins, identity):
        """The transport supplies the result of a full checked kit identity."""
        source = self.config.root/'toolchains'/kit
        cache = self.config.root/'cache/toolchains'/kit
        actual = {k: file_hash(source/k) for k in ('lock', 'expect.toml')}
        marker = json.loads((cache/'built.json').read_bytes())
        driver = root_path(cache/'rootfs', 'usr/bin/'+DRIVERS[kit])
        _check(actual == pins and identity['kit'] == kit and marker['lock'] == actual['lock']
               and marker['rootfs'] == identity['rootfs'] and file_hash(driver) == identity['compiler_sha256'],
               'changed compiler or kit inputs')
        image = identity['image'].removeprefix('sha256:')
        _check(re.fullmatch('[0-9a-f]{64}', image), 'invalid compiler image identity')
        observed = self._engine(['image', 'inspect', '--format', '{{.Id}}',
                                 toolchains.image_tag(self.config, kit)], min(60, self.limit))
        _check(not observed.returncode and observed.stdout.decode().strip().removeprefix('sha256:') == image,
               'changed compiler image')
        return image

    def _start(self, parent, image):
        self.close()
        toolchains.cleanup(self.config)
        owner = Holder(self.config.root)
        self._stack.callback(owner.close)
        token = digest(owner.id)
        self.name = toolchains.container_prefix(self.config)+token+'-'+uuid.uuid4().hex
        temp = self._stack.enter_context(tempfile.TemporaryDirectory(dir=parent, prefix='run-'+token+'-'))
        self.checkout, self.work = Path(temp)/'sources', Path(temp)/'work'
        for path in (self.checkout, self.work):
            _check(not any(ch in str(path) for ch in ',:\n'), 'invalid bind mount path')
            path.mkdir(mode=0o700)
            toolchains.validate_work(self.config, path)
        # Only busybox sleep remains when a healthy session closes. PID 1
        # may ignore TERM until the engine's default stop timeout expires.
        args = ['run', '--rm', '-d', '--stop-signal=SIGKILL', '--stop-timeout=0',
                '--name', self.name, '--pull=never', '--platform=linux/386',
                '--network=none', '--read-only', '--user', f'{os.getuid()}:{os.getgid()}']
        engine = self.config.data.get('container', {}).get('engine', 'podman')
        if Path(engine).name == 'podman':
            args.append('--userns=keep-id')
        # --rm and a finite PID 1 lifetime also cover uncatchable transport
        # failures. Rotate before a full command could outlive the container.
        lease = max(1200, self.limit*2+120)
        args += ['--mount', f'type=bind,src={self.checkout},dst=/checkout,readonly',
                 '--volume', str(self.work)+':/work:rw', '--workdir', '/work',
                 '--env', 'TMPDIR=/work/job', image, 'busybox', 'sleep', str(lease)]
        self.rotate = time.monotonic()+lease-self.limit-60
        self._stack.callback(toolchains.remove_container, self.config, self.name)
        result = self._engine(args, min(60, self.limit))
        _check(result.returncode == 0, f'container start exit {result.returncode}: {result.stderr[:512]!r}')
        self.stats['starts'] += 1

    def run(self, kit, command, *, work, sources, pins, identity):
        if sources is None or not supported(kit, command):
            return None
        parent = self.config.root/'cache/work'
        work, sources = Path(work), Path(sources)
        try:
            for path in (work, sources):
                _check(path.resolve() == path and path.is_relative_to(parent) and path.is_dir(),
                       'expected private request directories')
                toolchains.validate_work(self.config, path)
            _check(not work.is_relative_to(sources) and not sources.is_relative_to(work)
                   and not any(work.iterdir()), 'dirty or overlapping work directory')
            self.limit = positive_seconds(self.config.data.get('container', {}).get('timeout', 600),
                                          'toolchain timeout')
            image = self._verify(kit, pins, identity)
            key = digest([kit, pins, identity, self.limit])
            if self.key != key or time.monotonic() >= self.rotate:
                self._start(parent, image)
                self.key = key
            _check(not any(self.checkout.iterdir()) and not any(self.work.iterdir()), 'dirty session')
            _stage(sources, self.checkout)
            job = self.work/'job'
            job.mkdir(mode=0o700)
            self.stats['commands'] += 1
            result = self._engine(['exec', '--workdir', '/work/job', self.name, *command], self.limit)
            _check(0 <= result.returncode < 125, f'container exec exit {result.returncode}')
            _check(list(self.work.iterdir()) == [job] and not job.is_symlink(), 'unexpected workspace write')
            if not result.returncode:
                _outputs(job, work, command[-1])
            shutil.rmtree(job)
            for path in self.checkout.iterdir():
                if path.is_dir():
                    shutil.rmtree(path)
                else:
                    path.unlink()
            return subprocess.CompletedProcess(command, result.returncode,
                                               result.stdout.decode('utf-8', 'replace'), None)
        except BaseException:
            self.close()
            raise
