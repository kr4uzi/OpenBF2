"""A pipe owned by the coordinator bounds its children's process-group lifetime."""
from contextlib import contextmanager
import os
import signal
import threading


def watch(fd):
    def monitor():
        try:
            while os.read(fd, 1):
                pass
        finally:
            os.killpg(os.getpgrp(), signal.SIGKILL)
    threading.Thread(target=monitor, daemon=True).start()


class CommandInterrupted(BaseException):
    """A handled stand-alone command signal; cleanup must unwind normally."""

    def __init__(self, *, repeated=False):
        self.repeated = repeated


# The signal is raised in the main thread only. Other threads end their commands when this is set.
stopping = threading.Event()


@contextmanager
def command_signals():
    interrupted = False

    def stop(signum, frame):
        nonlocal interrupted
        repeated = interrupted
        interrupted = True
        stopping.set()
        raise CommandInterrupted(repeated=repeated)

    previous = {sig: signal.signal(sig, stop) for sig in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP)}
    try:
        yield
    finally:
        for sig, handler in previous.items():
            signal.signal(sig, handler)
        stopping.clear()
