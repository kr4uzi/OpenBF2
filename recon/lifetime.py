"""A pipe owned by the coordinator bounds its children's process-group lifetime."""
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
