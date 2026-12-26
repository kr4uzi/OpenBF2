"""A coordinator in its own process: it sends the given requests at the same time and prints their results.

The tests end it by a signal while its requests are open. With "hold" it stops between the
stored answer and the usage row, which is where a restart has to continue.
"""
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import sys
import time

from recon import auto_supervise, bulk_work
from recon.config import Config
from recon.lifetime import CommandInterrupted, command_signals


def main():
    root, action, requests = Path(sys.argv[1]), sys.argv[2], json.loads(sys.argv[3])
    config = Config(root)
    auto_supervise._configure(config)
    view = bulk_work._views(config)
    if action == 'hold':
        bulk_work._settle = lambda *arguments: time.sleep(600)
    results = []

    def ask(spec):
        results.append(bulk_work.ask(view, 'large', json.dumps(spec))[:2])

    with command_signals():
        try:
            with ThreadPoolExecutor(len(requests)) as pool:
                for future in [pool.submit(ask, spec) for spec in requests]:
                    future.result()
        except CommandInterrupted:
            results.append('interrupted')
    print(json.dumps(results))


if __name__ == '__main__':
    main()
