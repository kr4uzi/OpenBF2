"""What to start for the name of a local program.

On some systems the first program of a name on the search path is a launcher which looks the real
program up at every start. There the program which the launcher would start is started directly: the
same program with the same helper programs and configuration, without the search. Every other name,
including a program which the user put first on the search path, is started by its name.
"""
import os
import shutil
import subprocess

_LAUNCHER = '/usr/bin/xcrun'
# One answer per name and process, for the few programs the tools start.
_FOUND = {}


def path(name):
    """The program the launcher would start for `name`, or `name` itself.

    A launcher which is missing, cannot start, hangs, fails or answers anything but one executable file leaves
    the name. An error of another kind, such as one of a replaced subprocess, is raised and nothing is kept.
    """
    if name not in _FOUND:
        _FOUND[name] = _find(name)
    return _FOUND[name]


def _find(name):
    try:
        if shutil.which(name) != '/usr/bin/'+name or not os.path.isfile(_LAUNCHER):
            return name
        done = subprocess.run([_LAUNCHER, '--find', name], stdin=subprocess.DEVNULL, capture_output=True, timeout=10)
        lines = done.stdout.decode().splitlines()
        if done.returncode or len(lines) != 1:
            return name
        found = lines[0]
        if os.path.isabs(found) and os.path.isfile(found) and os.access(found, os.X_OK):
            return found
    except (OSError, ValueError, subprocess.SubprocessError):
        # The launcher cannot be started or hangs, or the name or the answer is no possible path or no text.
        # The name is started as before.
        pass
    return name
