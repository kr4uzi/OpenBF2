"""Follow Linux recovery events and optionally request a graceful pause."""
from collections import Counter
import json
from pathlib import Path
import re
import time

from .util import digest


def _stamp(path):
    try:
        s = path.stat()
        return s.st_ino, s.st_size, s.st_mtime_ns
    except OSError:
        return None


def _read(path, checked=False):
    """Retry a disappearing or incomplete snapshot on the next poll."""
    try:
        if path.resolve() != path or path.stat().st_size > 16 * 1024 * 1024:
            return
        data = json.loads(path.read_bytes())
        if isinstance(data, dict) and (not checked or data.pop('checksum', None) == digest(data)):
            return data
    except (OSError, ValueError, RecursionError):
        return


def _name_index(root, expected):
    """Read names once from the same original as the ledger. No extraction or compilation."""
    from hashlib import sha256
    from match import ELF, Unusable
    from .auto_weak_inline import method
    from .config import Config, ReconError
    try:
        path = Config(root).original('bf2-linux-ia32')
        data = path.read_bytes()
        if sha256(data).hexdigest() != expected:
            return {}, {}
        names, spans = {}, {}
        for symbol in ELF(data).symtab:
            if symbol.kind == 2:
                sid = f'{symbol.table}:{symbol.index}'
                spans[sid] = (symbol.value, symbol.size)
                name = method(symbol.name)
                if name:
                    names[sid] = name
        return names, spans
    except (OSError, ValueError, KeyError, Unusable, ReconError):
        return {}, {}


def _reason(trial):
    # Compiler reports can include source text, absolute paths and arbitrary diagnostics.
    reason = str(trial.get('reason') or '')
    identifier = re.search(r"error:\s*[`']([a-zA-Z_]\w{0,99})'\s+undeclared", reason)
    if identifier:
        return 'undeclared '+identifier[1]
    if 'compiler exit' in reason or 'error:' in reason:
        return 'compilation failed'
    for text in ('lost verified evidence', 'lost provisional byte agreement',
                 'reference family lacks matching content and binding', 'no newly exact function'):
        if text in reason:
            return text
    return ''


class Recovery:
    """Track changes to completed trials, live workers and scheduling evidence independently."""

    def __init__(self, root):
        self.root = Path(root).resolve()
        self.pool = self.root/'state/auto-pool/units'
        self.ledger = self.root/'state/auto-evidence/ledger.json'
        self.ledger_stamp = self.program = self.run = self.passes = self.builds = None
        self.units, self.methods, self.names, self.tasks = {}, {}, {}, []
        self.stamps, self.trials, self.active = {}, {}, {}
        self.pid = None
        self.workspaces, self.unseeded = set(), set()
        self.spans, self.private, self.context = {}, None, None
        self.dashboard = self.production = self.first = None
        self.latest = []
        self.totals = Counter()

    def unit(self, key):
        return f'{self.units[key]} [{key}]' if key in self.units else str(key)

    def function(self, sid, key=None):
        owner, prototype, size = self.methods.get(sid, (None, '', None))
        name = prototype or self.names.get(sid)
        parts = [str(sid)]
        if name:
            parts.append(name)
        if size:
            parts.append(f'{size:,} B')
        if key or owner:
            parts.append(self.units.get(key or owner, key or owner))
        return '  '.join(parts)

    def annotate(self, line):
        """Keep original messages searchable. File and function IDs share the same syntax."""
        found = re.match(r'(?:Recompiling saved body|Saved body|Expression|Sampled|Checking type \S+) (\d+:\d+)\b', line)
        if found:
            detail = self.function(found[1])
            return line + detail[len(found[1]):]
        found = re.match(r'(?:Emission|Positions|Console batch|Checking console properties) (\d+:\d+)\b', line)
        if found and found[1] in self.units:
            return line+'  '+self.units[found[1]]
        return line

    def _index(self):
        stamp = _stamp(self.ledger)
        if not stamp or stamp == self.ledger_stamp:
            return False
        data = _read(self.ledger, checked=True)
        if not data or data.get('program') != 'bf2-linux-ia32':
            return False
        program = data.get('program_sha256')
        if program and program != self.program:
            self.program = program
            self.private = None
            self.names, self.spans = _name_index(self.root, program)
        units = data.get('units', {})
        self.units = {k: row['source'] for k, row in units.items() if row.get('source')}
        self.methods = {f['symbol']: (k, '', f.get('size')) for k, row in units.items()
                        for f in row.get('functions', [])}
        self.tasks = [t for t in data.get('weak_tasks', []) if t.get('symbol') and t.get('snapshot')
                      and t['snapshot'] == units.get(t.get('consumer'), {}).get('checkpoint')]
        if self.spans:
            from .calibration import unique_bytes
            exact = {f['symbol']: self.spans[f['symbol']] for row in units.values() for f in row.get('functions', [])
                     if f.get('covered') is False and f.get('state') == 'exact'
                     and self.spans.get(f['symbol'], (0, 0))[1] == f.get('size') and f['size'] > 0}
            self.private = f'{unique_bytes(exact.values()):,} B / {len(exact):,} functions'
        self.context = data.get('summary', {}).get('context_dependent')
        self.ledger_stamp = stamp
        return True

    def _plan(self, path):
        plan = _read(path)
        if not plan or plan.get('profile', {}).get('program_sha256', self.program) != self.program:
            return
        self.units.update(plan.get('units', {}))
        for slot in plan.get('pilot', []) + plan.get('remainder', []):
            self.methods[slot['symbol']] = (slot['unit'], slot.get('prototype'), slot.get('size'))

    def _trial(self, trial, key):
        label = trial.get('type', '')
        kind = trial.get('kind', 'repair')
        # A binding repair measures a control body. Its symbol is not the member being moved.
        if label.startswith('provider '):
            sid = label.split(' ', 1)[1]
            detail = 'weak member  '+self.function(sid, key)
        elif kind == 'predecessor':
            detail = self.function(trial['predecessor'], key)+'  before  '+', '.join(
                self.function(s, key) for s in trial['targets'])
        elif trial.get('members'):
            detail = 'members  '+', '.join(self.function(s) for s in trial['members'])+'  '+self.unit(key)
        elif kind == 'reference-family':
            detail = f'{label}  {self.unit(key)}'
        else:
            detail = kind+'  '+self.function(trial.get('symbol', '?'), key)
        status = trial.get('status', 'unknown')
        if status == 'rejected' and (why := _reason(trial)):
            detail += '  |  '+why
        if kind == 'saved-body' and isinstance(trial.get('percentage'), (int, float)):
            detail += f"  |  {trial['percentage']:.2f}%"
        return ('REPAIR' if status == 'accepted' else 'TRIAL', f'{status} locally  |  {detail}')

    def _queue(self, folder, refresh, pid, initial):
        path = folder/'run.json'
        stamp = _stamp(path)
        if not stamp:
            return []
        if refresh or folder not in self.trials or stamp != self.stamps.get(folder):
            self._plan(folder/'plan.json')
        if stamp == self.stamps.get(folder) and self.pid == pid:
            return []
        row = _read(path)
        if not row:
            if initial:
                self.unseeded.add(folder)
            return []
        initial = initial or folder in self.unseeded
        self.unseeded.discard(folder)
        self.stamps[folder] = stamp
        events = []
        active = row.get('active') or {}
        if pid and str(active.get('pid')) == str(pid) and active.get('symbol'):
            if self.active.get(folder) != active:
                events.append(('WORKER', self.function(active['symbol'])))
            self.active[folder] = active
        else:
            self.active.pop(folder, None)
        trials = row.get('type_trials', {})
        old = self.trials.get(folder, set())
        self.trials[folder] = set(trials)
        if not initial:
            for stamp, trial in trials.items():
                if stamp in old or trial.get('status') not in ('accepted', 'rejected'):
                    continue
                key = next(iter(trial.get('owners') or []), folder.name.split('-')[0])
                self.totals[trial['status']] += 1
                events.append(self._trial(trial, key))
        return events

    def _staging(self):
        """Short-lived compiler workspaces identify a file, sometimes for another local run."""
        paths = {p for p in (self.root/'cache/work').glob('calibration-*/build.json')
                 if (s := _stamp(p)) and 0 <= time.time()-s[2]/1e9 < 30}
        for path in sorted(paths - self.workspaces)[:16]:
            desc = _read(path) or {}
            sources = [u['source'] for u in desc.get('units', {}).values()
                       if u.get('kind') == 'source' and u.get('source')]
            if len(sources) == 1:
                yield 'STAGING', 'local build  |  '+sources[0]
        self.workspaces = paths

    def _pass(self, state):
        last = state.get('last') or {}
        number = state.get('passes')
        if not last or number is None:
            return []
        result = []
        for trial in last.get('local_search', []):
            if trial.get('kind') == 'reference-family':
                tag, detail = self._trial(trial, trial.get('unit'))
                result.append((tag, f'pass {number}  |  '+detail))
        replay = last.get('recompiles') or {}
        if replay:
            result.append(('REPLAY', f"pass {number}  |  saved bodies {replay.get('accepted', 0)} accepted"
                           f" / {replay.get('attempted', 0)} tried  |  {replay.get('deferred', 0)} deferred"))
        for key, count in (last.get('owner_trials') or {}).items():
            verdict = 'blocked'
            if key in last.get('accepted', []):
                verdict = 'partial' if key in last.get('partial_units', []) else 'accepted'
            result.append(('FILE', f'pass {number}  |  {verdict}  |  {self.unit(key)}  |  {count} trials'))
        return result

    def poll(self, state, pid=None):
        if not state:
            return []
        run = state.get('attribution', {}).get('run')
        if self.run != run:
            self.__init__(self.root)
            self.run = run
        initial = self.passes is None
        refresh = self._index()
        events = []
        if state.get('status') != 'running':
            pid = None
        if state.get('status') == 'running':
            events.extend(self._staging())
        folders = [self.root/'state/auto-next', *sorted(self.pool.glob('*'))]
        for folder in folders:
            events.extend(self._queue(folder, refresh, pid, initial))
        self.pid = pid
        self.active = {p: a for p, a in self.active.items() if p in folders and pid and str(a['pid']) == str(pid)}
        activity = state.get('activity', {})
        builds = tuple(activity.get(k, 0) for k in ('built', 'cached', 'failed'))
        last = activity.get('last_build') or {}
        if self.builds and builds != self.builds and last.get('unit'):
            count = sum(builds) - sum(self.builds)
            if count > 0:
                events.append(('BUILD', f"{count} completed  |  last {last.get('status', '')}  {self.unit(last['unit'])}"))
        self.builds = builds
        if self.passes != state.get('passes', 0):
            self.passes = state.get('passes', 0)
            self.latest = self._pass(state)
            events.extend(self.latest)
        changed = self._dashboard()
        if not initial and (refresh or changed):
            events.extend((tag, line) for tag, line in self.summary() if tag in ('QUEUE', 'MATCH'))
        return events

    def _dashboard(self):
        stamp = _stamp(self.root/'docs/progress/data.json')
        if not stamp or stamp == self.dashboard:
            return False
        from .auto_efficiency import _production
        from .config import Config, ReconError
        try:
            row = _production(Config(self.root))
        except (OSError, ValueError, ReconError):
            return False
        if not row:
            return False
        self.dashboard = stamp
        self.production = row['exact_bytes'], row['exact_functions']
        self.first = self.first or self.production
        return True

    def summary(self):
        counts = Counter(t.get('action', 'unknown') for t in self.tasks)
        text = '  '.join(f'{name} {n}' for name, n in sorted(counts.items()))
        lines = [('QUEUE', f'{len(self.tasks)} weak-symbol tasks in last ledger  |  {text}'
                  if self.ledger_stamp else 'Waiting for a checked scheduling ledger')]
        if self.production:
            size, count = self.production
            delta, gain = size-self.first[0], count-self.first[1]
            text = f'production {size:,} B ({delta:+,}) / {count:,} functions ({gain:+,})'
            if self.private:
                text += '  |  private ledger '+self.private
            lines.append(('MATCH', text))
        if self.context:
            lines.append(('QUEUE', f"context-dependent exact  {self.context['bytes']:,} B / "
                          f"{self.context['functions']} functions  |  register probes only, no production credit"))
        if self.totals:
            lines.append(('LOCAL', f"since opening  |  {self.totals['accepted']} accepted"
                          f"  {self.totals['rejected']} rejected  |  private trials"))
        lines.extend(('WORKER', self.function(a['symbol'])) for a in self.active.values())
        return lines

    def waiting(self, limit=10):
        ranked = sorted(self.tasks, key=lambda t: -t.get('share', 0))
        return [('QUEUED', f"{t['action']}  |  {self.function(t['symbol'], t['consumer'])}")
                for t in ranked[:limit]]


def pause_status(root, state):
    """Distinguish a request from a confirmed supervisor checkpoint."""
    markers = [f'state/{folder}/pause' for folder in ('auto', 'auto-next', 'auto-pool')
               if (root/'state'/folder/'pause').exists()]
    if state.get('status') == 'paused':
        message = 'Supervisor paused.'
    elif not markers:
        return
    elif state.get('status') == 'running':
        message = 'Pause requested. Waiting for the supervisor to checkpoint.'
    else:
        message = 'Pause marker present.'
    return '  '.join([message, *markers])


def request_pause(root):
    """Record operator intent independently of temporary maintenance checkpoints."""
    root = Path(root).resolve()
    state = _read(root/'state/auto-supervisor.json', checked=True) or {}
    if state.get('version') != 1:
        raise ValueError('No valid supervisor checkpoint. No pause requested.')
    if state.get('status') == 'paused':
        return pause_status(root, state)
    if state.get('status') != 'running':
        raise ValueError('No valid running supervisor checkpoint. No pause requested.')
    # The supervisor and all Linux queues check the extended pause marker.
    # An automatic review can release its own state/auto/pause independently.
    path = root/'state/auto-next/pause'
    if path.parent.resolve() != path.parent or not path.parent.is_dir():
        raise ValueError('Missing or linked state/auto-next directory. No pause requested.')
    try:
        path.touch(exist_ok=False)
    except FileExistsError:
        if path.is_symlink() or not path.is_file():
            raise ValueError('Unsafe state/auto-next/pause marker.') from None
    return pause_status(root, state) or 'Pause marker disappeared. Check the supervisor.'


def main():
    """Follow a local checkout without access to the supervisor's terminal."""
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--once', action='store_true', help='print one snapshot and exit')
    parser.add_argument('--pause', action='store_true', help='request a graceful pause and exit')
    parser.add_argument('--pending', action='store_true', help='include up to ten queued weak symbols')
    args = parser.parse_args()
    if args.pause:
        try:
            print(request_pause(Path.cwd()))
        except (OSError, ValueError) as error:
            parser.error(str(error))
        return
    view = Recovery(Path.cwd())
    previous, heartbeat = None, 0
    while True:
        state = _read(view.root/'state/auto-supervisor.json', checked=True) or {}
        events = view.poll(state)
        phase = state.get('activity', {}).get('phase', 'waiting for supervisor checkpoint')
        pause = pause_status(view.root, state)
        current = state.get('status'), state.get('passes'), phase, pause
        if previous != current or time.monotonic() >= heartbeat:
            header = phase
            if state:
                number = state.get('passes', 0) + int('before' in state)
                header = f"{state.get('status')}  |  pass {number}  |  {phase}"
            if pause:
                events.insert(0, ('PAUSE', pause))
            events.insert(0, ('LIVE', header))
            events.extend(line for line in view.summary() if line not in events)
            if args.pending:
                events += view.waiting()
            previous, heartbeat = current, time.monotonic()+15
        for tag, text in events:
            safe = ''.join(c if c.isprintable() else ' ' for c in text)[:800]
            print(time.strftime('%H:%M:%S'), f'{tag:<7}', safe, flush=True)
        if args.once:
            return
        time.sleep(1)


if __name__ == '__main__':
    try:
        main()
    except (KeyboardInterrupt, BrokenPipeError):
        pass
