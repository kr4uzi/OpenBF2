"""Best-effort status output: terminal loss must not affect execution."""
import builtins
import os
import sys


def silence(stream):
    # Replace failed streams so interpreter shutdown cannot fail its final flush.
    for name in ('stdout', 'stderr'):
        if getattr(sys, name) is stream:
            setattr(sys, name, open(os.devnull, 'w'))


def status(*args, **kwargs):
    stream = kwargs.get('file') or sys.stdout
    try:
        builtins.print(*args, **kwargs)
    except (OSError, ValueError):
        silence(stream)


def flush():
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.flush()
        except (OSError, ValueError):
            silence(stream)
