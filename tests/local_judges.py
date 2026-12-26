"""The unit judge of a trial in the judge processes of a pass: one original, objects of its first file record and
a judge host, which here is the real worker as a local process behind tests/judge_relay.py."""
from contextlib import contextmanager
from pathlib import Path
import sys
import time
from types import SimpleNamespace
from unittest.mock import patch

from recon import bulk, bulk_rows, judge_hosts
from test_match_unit_data import data_pair

RELAY = Path(__file__).with_name('judge_relay.py')
# Exact, unverified and different functions, and a file which is no object.
KINDS = (dict(bss=True, named=True), dict(writable=True), dict(), dict(referenced=False))


class Objects:
    def __init__(self, root):
        self.root = Path(root).resolve()
        self.program = self.root/'program'
        self.program.write_bytes(data_pair(bss=True, named=True)[0].build())
        self.items = []
        for number, data in enumerate([data_pair(**kinds)[1].build() for kinds in KINDS]+[b'not an object']):
            folder = self.root/'objects'/str(number)
            folder.mkdir(parents=True)
            (folder/'unit.o').write_bytes(data)
            self.items.append((str(folder/'unit.o'), 1))
        self.key = self.root/'key'
        self.key.write_text('')

    def config(self, hosts=False):
        """The configuration of a pass, with one judge host of one worker if hosts."""
        data = {}
        if hosts:
            data['judge_hosts'] = dict(audit_percent=100, hosts=[dict(
                host='judge@host0.example', identity_file=str(self.key), root=str(self.root/'host0'), workers=1)])
        return SimpleNamespace(root=self.root, data=data, original=lambda name: self.program)

    def expected(self, function):
        """function on every item in this process, after the load which a judge process of the pass runs."""
        with patch.multiple(bulk_rows, _original=None, _names=None, _measurement=None):
            bulk_rows.load(self.program)
            return [function(item) for item in self.items]

    def scores(self):
        return sorted(self.root.rglob('score.json'))


@contextmanager
def scoring(config):
    """bulk.scoring(config), in which this process holds no original: only the judge processes have one. With judge
    hosts, every worker has greeted or its host is dropped before the work starts."""
    relay = [sys.executable, '-I', '-B', str(RELAY), 'pass', '0']
    with patch.object(judge_hosts, 'argv', lambda host, code: relay+[code]), patch.object(judge_hosts, 'log'), \
            patch.multiple(bulk_rows, _original=None, _names=None, _measurement=None), bulk.scoring(config):
        shared = bulk._shared
        if isinstance(shared, judge_hosts.Dispatcher):
            shared.start()
            end = time.monotonic()+60
            while time.monotonic() < end and not all(h.dropped or h.greeted == h.settings['workers']
                                                     for h in shared.hosts):
                time.sleep(0.05)
        yield shared
