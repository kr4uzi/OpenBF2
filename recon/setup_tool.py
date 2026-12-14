"""Build the pinned disc CLI and use its own media reader to select a manifest."""
from contextlib import suppress
import os
from pathlib import Path
import platform
import shutil
import signal
import subprocess

from .config import ReconError
from .output import status
from .util import file_hash


# Files in core/ at the same revision as the CLI. Complete without the
# expansion shares the regular game's content contract.
_MANIFESTS = {
    'content-150.tsv': '3f047868ed14a18c9ec5e25eae038401e16211ddd7cd40ddd317fc88169c14db',
    'content-deluxe-150.tsv': 'a8b3355019176abfcafbf2f6891fe6ff635f30bf5ce4d4f9d3052d288269f745',
    'content-deluxe-base-150.tsv': '3a517273797ad08dbc8c6154b44e1fc65f5d00f2deb2a6b8609c441719377a20',
    'content-complete-150.tsv': 'da5e7bcfc447bf4eba084b68351e3b54ae02be12af7b3b3b0cd7615808aa4fd5',
}

# The upstream CLI takes a manifest as an argument. Expose the same edition
# selection used by the graphical application without building that application.
_PROBE = r'''#include "edition.h"
#include <iostream>
int main(int argc, char **argv) {
    if (argc != 3) return 1;
    try {
        const auto disc = setup::detectDisc(argv[1]);
        const auto installed = setup::installedEdition(disc, argv[2][0] == '1');
        const int version = disc == setup::DiscEdition::Complete ? 3 :
                            disc == setup::DiscEdition::Deluxe ? 2 : 1;
        std::cout << version << ' ' << setup::assistant::manifestName(installed) << ".tsv";
        return 0;
    } catch (...) { return 1; }
}
'''


def _environment(work):
    # A build can use the local compilers, but has its own home, dependency
    # sources and offline Cargo configuration. Never pass coordinator keys.
    path = os.pathsep.join(p for p in os.get_exec_path() if os.path.isabs(p))
    env = dict(HOME=str(work), TMPDIR=str(work), PATH=path, CARGO_NET_OFFLINE='true',
               CARGO_HOME=str(work/'cargo-home'),
               RUSTUP_HOME=os.environ.get('RUSTUP_HOME', str(Path.home()/'.rustup')))
    for name in ('cmake', 'make', 'c++', 'cargo', 'rustc'):
        if not shutil.which(name, path=path):
            raise ReconError('Disc setup needs '+name+' to build bf2_setup')
    return env


def _run(args, work, env, timeout, phase, *, capture=False):
    try:
        proc = subprocess.Popen(args, cwd=work, env=env, start_new_session=True, stdin=subprocess.DEVNULL,
                                stdout=subprocess.PIPE if capture else subprocess.DEVNULL,
                                stderr=subprocess.DEVNULL if capture else None)
    except OSError:
        raise ReconError('Cannot start '+phase) from None
    try:
        output, _ = proc.communicate(timeout=timeout)
    except subprocess.TimeoutExpired:
        raise ReconError(f'{phase} timed out after {timeout}s') from None
    finally:
        if proc.returncode is None:
            with suppress(ProcessLookupError):
                os.killpg(proc.pid, signal.SIGKILL)
            proc.wait()
    if proc.returncode:
        raise ReconError(f'{phase} failed (exit {proc.returncode})')
    return output


def _build(source, work, env, timeout):
    # The source is a fresh private copy, discarded with the build directory.
    (source/'disc_edition.cpp').write_text(_PROBE)
    with (source/'CMakeLists.txt').open('a') as cmake:
        cmake.write('\nadd_executable(disc_edition disc_edition.cpp)\n'
                    'target_link_libraries(disc_edition PRIVATE bf2_setup_core bf2_setup_platform)\n')
    build = work/'build'
    args = ['cmake', '-S', source, '-B', build, '-G', 'Unix Makefiles', '-DCMAKE_BUILD_TYPE=Release',
            '-DSETUP_BUILD_APP=OFF', '-DBUILD_TESTING=OFF']
    if platform.system() == 'Darwin':
        args.append('-DCMAKE_OSX_ARCHITECTURES='+platform.machine())
    _run(args, work, env, timeout, 'bf2_setup configuration')
    _run(['cmake', '--build', build, '--parallel', '2', '--target', 'bf2_setup', 'disc_edition'],
         work, env, timeout, 'bf2_setup build')
    return build/'bf2_setup', build/'disc_edition'


def prepare(root, work, disc, special_forces, *, offline, timeout):
    from . import setup_source
    env = _environment(work)
    status('Preparing disc tools from openbf2-setup', setup_source.REVISION)
    source = setup_source.prepare(root, work, offline=offline)
    command, probe = _build(source, work, env, timeout)
    output = _run([probe, disc, '1' if special_forces else '0'], work,
                  dict(HOME=str(work), TMPDIR=str(work), PATH=os.defpath),
                  timeout, 'BF2 disc identification', capture=True)
    version, _, name = output.decode('ascii', errors='replace').partition(' ')
    if version not in ('1', '2', '3') or name not in _MANIFESTS:
        raise ReconError('Unknown disc edition or manifest')
    manifest = source/'core'/name
    if file_hash(manifest) != _MANIFESTS[name]:
        raise ReconError('Disc manifest SHA-256 mismatch for '+name)
    status('Selected disc manifest', name)
    return command, manifest, int(version)
