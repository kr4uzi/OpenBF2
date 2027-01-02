"""An agent session as the route of one bulk job.

A session works in a folder outside the checkout: TASK.md with the job's text and the folder rules,
writable complete copies of the files the text shows under work/, read-only copies of the rest of the
unit's include closure under packet/, and ./try.sh. Each try is judged like a text reply. The best try
becomes replacement blocks, which the round evaluates like any other reply.
"""
from copy import copy
import difflib
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import sys
import time
import uuid

from match import ELF, Unusable
from . import build, bulk, bulk_listing, bulk_rules, bulk_work, chat, remote, usage, workers
from .config import ReconError
from .lifetime import CommandInterrupted, stopping
from .output import status as log
from .util import atomic_json

# The step of a job which a session serves, the last step of a state, and the route of its round.
ROUTE = bulk_work.STEPS[-1]
# Defaults of the tier keys "tries" and "try_seconds": tries of one session, and the bound of one
# compilation of a try. The connection to the build host adds a minute to the bound.
TRIES = 8
TRY_SECONDS = 300
# ./try.sh waits this long for a result. The client stops a command after 120 seconds.
WAIT_SECONDS = 100
POLL_SECONDS = .5
FILE_BYTES = 4 << 20
ANSWER_BYTES = 64 << 10
# Empty directories which the sandbox of a worker client puts at the top of a job folder while a command runs.
SANDBOX_DIRECTORIES = frozenset(('.agents', '.aws', '.codex', '.git'))
DIFFERENCE = 6000
NEEDS = 20
# Errors of a retry with which the service refuses the client or makes it wait.
REFUSED = frozenset({'rate_limit', 'billing_error', 'authentication_failed', 'oauth_org_not_allowed',
                     'account_on_hold'})
# Statuses of a final service error which mean the same.
REFUSED_STATUS = frozenset({401, 402, 403, 429, 529})
MODEL_USAGE = ('inputTokens', 'outputTokens', 'cacheReadInputTokens', 'cacheCreationInputTokens')
_SHOWN = re.compile(r'^FILE: ([\w./+-]+)\n```\n', re.M)
_NEED = re.compile(r'^NEED: *(\S[^\n]*)$', re.M)
# The judge's percentages of the functions of a match job.
_JUDGED = re.compile(r'.+ [\d.]+% to [\d.]+%')
RULES = '''# Bulk job

{system}

## Folder rules

- work/ holds complete copies of the files which the task shows, under the names it shows. Change these
  files. The stage takes only these files from work/; other files there are ignored. Excerpts in the task
  are parts of these files.
- packet/ holds the other files which the unit includes, as packet/src/... and packet/include/... They are
  read-only. When a change outside work/ is needed, write a line "NEED: <path or name>: <what and why>" in
  answer.md.
- ./try.sh asks the stage to judge the present content of work/. It prints, for each function, the
  percentage before and now and the remaining listing difference, or the compiler's messages. A try can
  take minutes: when ./try.sh says that the try is still being judged, run it again. This session has
  {tries} tries. The best try counts, so try often. Run it alone and without arguments.
- Read and write nothing outside this folder. Run no command other than ./try.sh. Write only below work/
  and to answer.md. A link, a new or changed file elsewhere in this folder, or a file of unreasonable size
  ends the session without a result.
- If the last line of a file has no line end, leave that line as it is: a change of it cannot be judged.
- When you are done, write a short note in answer.md.

## Task

{prompt}
'''
TRY = '''#!/bin/sh
# Ask the stage to judge the present content of work/ and print its result.
PATH=/usr/bin:/bin
cd "$(dirname "$0")" || exit 2
last=0
while [ -d "try/$((last+1))" ]; do last=$((last+1)); done
number=$last
if [ "$last" -eq 0 ] || [ -f "try/$last/result.txt" ]; then
    number=$((last+1))
    if [ "$number" -gt {tries} ]; then
        echo "All {tries} tries are used. Write your note in answer.md."
        exit 4
    fi
    # The directory takes the number: of two calls at the same time, only one creates it.
    mkdir "try/$number" 2>/dev/null
fi
waited=0
while [ ! -f "try/$number/result.txt" ]; do
    if [ "$waited" -ge {wait} ]; then
        echo "Try $number is still being judged. Run ./try.sh again to wait for its result."
        exit 3
    fi
    sleep 1
    waited=$((waited+1))
done
cat "try/$number/result.txt"
'''


def _empty(path):
    """Whether the directory has no entry; one which went away meanwhile counts as empty."""
    try:
        return not os.listdir(path)
    except FileNotFoundError:
        return True
    except OSError:
        return False


class Breach(Exception):
    """The session did something in its folder which the rules forbid."""


def base(config):
    """The folder of the job folders: outside the checkout, by default in the system's temporary folder."""
    path = _location(config)
    path.mkdir(mode=0o700, parents=True, exist_ok=True)
    return path


def _location(config):
    return workers.session_folder(config.root, getattr(config, 'local', {}))


def shown(corpus, text):
    """Names of the files whose text the job shows, which a reply may change."""
    names = []
    for m in _SHOWN.finditer(text):
        name = m[1]
        if (name not in names and not name.startswith('tmp/') and bulk._editable(name)
                and corpus.text(name) is not None):
            names.append(name)
    return names


def capacity(config, names=None):
    """{entry: sessions it takes now}: its parallel bound, within what its day has left.

    An entry which is paused, or which the caller of the pass has not approved, takes none.
    """
    approved = getattr(config, 'automatic_models', None)
    models, now, result = config.data['models'], time.time(), {}
    for name in dict.fromkeys(entries(config) if names is None else names):
        if approved is not None and name not in approved or _paused(config, name, now):
            continue
        free = min(models[name]['parallel'], models[name]['daily_requests']-usage.requests_today(config, name))
        if free > 0:
            result[name] = free
    return result


def claim(config, free, tier, entry=None):
    """Take one session of the entry which the planner chose for the job, else of the first entry of the tier which
    has one left in free. Return the entry or None."""
    names = list(config.data['tiers'][tier].get('sessions', ()))
    if entry in names:
        names.remove(entry)
        names.insert(0, entry)
    for name in names:
        if free.get(name, 0) > 0:
            free[name] -= 1
            return name
    return None


def entries(config):
    """Session entries of all tiers."""
    return [n for tier in config.data.get('tiers', {}).values() for n in tier.get('sessions', ())]


# --- replies -----------------------------------------------------------------------------------

def derive(old, new):
    """Rows which turn old into new. Each one searches text which occurs once and is not blank.

    Context grows into unchanged lines; changes whose context meets are joined. None if no such rows exist.
    """
    a, b = old.splitlines(keepends=True), new.splitlines(keepends=True)
    spans = [[i1, i2, j1, j2] for tag, i1, i2, j1, j2 in
             difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if tag != 'equal']
    rows = _grown(old, a, spans)
    if rows is not None:
        rows = [dict(old=''.join(a[i1:i2]), new=''.join(b[j1:j2])) for i1, i2, j1, j2 in rows]
        if bulk.apply(old, rows) == (new, []):
            return rows
    if spans:
        # Earlier rows can make the text of a later one ambiguous: one row for the whole changed range.
        joined = _grown(old, a, [[spans[0][0], spans[-1][1], spans[0][2], spans[-1][3]]])
        if joined is not None:
            (i1, i2, j1, j2), = joined
            rows = [dict(old=''.join(a[i1:i2]), new=''.join(b[j1:j2]))]
            if bulk.apply(old, rows) == (new, []):
                return rows
    return None


def _grown(old, a, spans):
    """Spans of lines in old and new, each grown by equal lines around it until its old text is unique.

    A last line without a line end cannot end a block, so no span grows into it.
    """
    spans = [list(s) for s in spans]
    end = len(a)-1 if a and not a[-1].endswith('\n') else len(a)
    k = 0
    while k < len(spans):
        i1, i2, j1, j2 = spans[k]
        text = ''.join(a[i1:i2])
        if text.strip() and old.find(text) == old.rfind(text):
            k += 1
            continue
        low = spans[k-1][1] if k else 0
        high = spans[k+1][0] if k+1 < len(spans) else end
        if i1 == low and i2 >= high:
            if k:
                # A text which contains a unique text is unique itself.
                spans[k-1][1:4:2] = [i2, j2]
                del spans[k]
            elif k+1 < len(spans):
                spans[k+1][0:3:2] = [i1, j1]
                del spans[k]
            else:
                return None
            continue
        if i1 > low:
            spans[k][0], spans[k][2] = i1-1, j1-1
        if i2 < high:
            spans[k][1], spans[k][3] = i2+1, j2+1
    return spans


def render(changes):
    """Replacement blocks in the form of a text reply."""
    return ''.join(f'FILE: {name}\n<<<<<<< SEARCH\n{row["old"]}=======\n{row["new"]}>>>>>>> REPLACE\n\n'
                   for name, rows in changes.items() for row in rows)


def report(planner, job, changes, area):
    """The judge's verdict on one try and what it measured.

    The verdict is that of judge(), and tried what the judge found for each function of a scored try. The
    measurement repeats the trial on the objects which the judge left, so nothing is compiled twice.
    """
    empty = dict(total=None, functions=[], units=[], tried={})
    snapshot = planner.snapshot
    keys = set(job['units']) if job['kind'] == 'build' else {job['unit']}
    if refusal := bulk_rules.added(snapshot, changes, keys):
        # The rule check needs no compilation.
        return dict(empty, good=False, detail=refusal)
    good, detail, *found = bulk_work.judge(planner, job, changes, area)
    empty['tried'] = found[0] if found else {}
    _, builds, scores = bulk.trial(snapshot, changes, area, keys, keep=True)
    # The messages name the files as the session has them, also a source which the compiler names by its record.
    units, names = [], bulk_work.spelled(snapshot.corpus)
    for key in sorted(builds):
        row = builds[key]
        found = [] if row['status'] == 'ok' else bulk_work.errors(row.get('errors'), names)
        units.append(dict(unit=snapshot.units[key]['name'].removeprefix('src/'), status=row['status'],
                          errors=[f'{p}:{n}: {d}' for p, n, d in found[:14]]))
    if job['kind'] == 'build':
        return dict(empty, good=good, detail=detail, total=sum(u['status'] == 'ok' for u in units), units=units)
    key = job['unit']
    if builds.get(key, {}).get('status') != 'ok':
        return dict(empty, good=good, detail=detail, units=units)
    old = {r[0]: r for r in snapshot.scores[key]}
    new = {r[0]: r for r in scores.get(key, ())}
    path = builds[key]['folder']/'unit.o'
    image = ELF.read(path)
    symbols = {s.name: s for s in image.symtab if s.kind == 2 and s.section}
    functions = []
    for _, name, address, size, percentage, _ in job['functions']:
        difference = (bulk_listing.difference(planner.original.listing(address, size),
                                              bulk_listing.candidate(image, path, symbols[name]), DIFFERENCE)
                      if name in symbols else '')
        functions.append(dict(name=name, size=size, before=old[name][4] if name in old else percentage,
                              after=new[name][4] if name in new else 0,
                              state=new[name][3] if name in new else 'missing', difference=difference))
    total = sum(size*(2 if state == 'exact' else percentage/100) for _, _, size, state, percentage in new.values())
    return dict(empty, good=good, detail=detail, total=total, functions=functions)


def _bounded(planner, seconds):
    """The planner with a corpus whose compilation of one unit ends after the given seconds."""
    corpus = copy(planner.corpus)
    corpus.config = copy(corpus.config)
    corpus.config.data = dict(corpus.config.data,
                              container=dict(corpus.config.data.get('container', {}), timeout=seconds))
    snapshot = copy(planner.snapshot)
    snapshot.corpus = corpus
    view = copy(planner)
    view.snapshot, view.corpus = snapshot, corpus
    return view


# --- the client's output -----------------------------------------------------------------------

def refusal(event):
    """Why the service refuses the client or makes it wait, from the structured fields of one event, or None."""
    if not isinstance(event, dict):
        return None
    kind = event.get('type')
    if kind == 'system' and event.get('subtype') == 'api_retry':
        error, status = event.get('error'), event.get('error_status')
        if error in REFUSED or event.get('usage_limit') or status == 429:
            return f'the service refuses: {str(error)[:80]} ({str(status)[:8]})'
    elif kind == 'rate_limit_event':
        info = event.get('rate_limit_info')
        if isinstance(info, dict) and info.get('status') not in ('allowed', 'allowed_warning'):
            return f'the service limits the client: {str(info.get("status"))[:80]}'
    elif kind == 'result' and event.get('is_error') is True and event.get('api_error_status') in REFUSED_STATUS:
        return f'the service refuses: status {event["api_error_status"]}'
    return None


def outcome(output):
    """The fields of the client's last result line."""
    for line in reversed(bytes(output).split(b'\n')):
        try:
            event = json.loads(line)
        except ValueError:
            continue
        if isinstance(event, dict) and event.get('type') == 'result':
            break
    else:
        return {}
    counts = event.get('usage') if isinstance(event.get('usage'), dict) else {}
    counts = [counts.get(k) for k in ('input_tokens', 'cache_creation_input_tokens', 'cache_read_input_tokens',
                                      'output_tokens')]
    models = event.get('modelUsage') if isinstance(event.get('modelUsage'), dict) else {}
    denials = event.get('permission_denials') if isinstance(event.get('permission_denials'), list) else []
    cost = event.get('total_cost_usd')
    return dict(turns=event['num_turns'] if type(event.get('num_turns')) is int else None,
                tokens=sum(counts) if all(type(c) is int and c >= 0 for c in counts) else None,
                usage={str(name)[:80]: {k: v for k, v in row.items() if k in MODEL_USAGE and type(v) is int}
                       for name, row in list(models.items())[:8] if isinstance(row, dict)},
                reported_cost=cost if type(cost) in (int, float) else None,
                denials=[dict(tool=str(d.get('tool_name'))[:80], input=json.dumps(d.get('tool_input'))[:300])
                         for d in denials[:20] if isinstance(d, dict)],
                refusal=refusal(event))


class Events:
    """Events of a growing log, read where the last call ended."""

    def __init__(self, path):
        self.path, self.offset, self.rest, self.skip = path, 0, b'', False

    def refusal(self):
        with open(self.path, 'rb') as stream:
            stream.seek(self.offset)
            while data := stream.read(workers.MAX_LIMIT_BYTES):
                self.offset += len(data)
                lines = (self.rest+data).split(b'\n')
                self.rest = lines.pop()
                if self.skip and lines:
                    # The rest of a line which was too long to keep.
                    lines.pop(0)
                    self.skip = False
                if len(self.rest) > workers.MAX_LIMIT_BYTES:
                    self.rest, self.skip = b'', True
                for line in lines:
                    try:
                        reason = refusal(json.loads(line))
                    except ValueError:
                        continue
                    if reason:
                        return reason
        return None


# --- a session ---------------------------------------------------------------------------------

class Session:
    """The folder of one session and what the stage knows of it."""

    def __init__(self, config, current, number, job, text, path, record):
        planner = current.planner
        tier = config.data['tiers'][job['tier']]
        self.config, self.job, self.path, self.record = config, job, path, record
        self.tries = tier.get('tries', TRIES)
        self.planner = _bounded(planner, tier.get('try_seconds', TRY_SECONDS))
        self.area = bulk.folder(current.config, f'trial/{number}')
        run = config.data.get('run', {})
        self.tmp = run.get('tmp_entries', 20000), run.get('tmp_depth', 64)
        corpus = planner.corpus
        self.copies = {name: corpus.text(name) for name in shown(corpus, text)}
        if not self.copies:
            raise ValueError('the job shows no file which a session may change')
        closure = set()
        for key in job['units'] if job['kind'] == 'build' else [job['unit']]:
            closure |= corpus.closure(planner.snapshot.units[key]['name'])
        self.files = {'TASK.md': RULES.format(system=bulk_work.SYSTEM.partition('\n\nReply with')[0],
                                              tries=self.tries, prompt=text).encode(),
                      'try.sh': TRY.format(tries=self.tries, wait=WAIT_SECONDS).encode()}
        for name in sorted(closure-{'src/'+n for n in self.copies}):
            self.files['packet/'+name] = (corpus.text(name.removeprefix('src/')).encode() if name.startswith('src/')
                                          else corpus.path(name).read_bytes())
        self.protected, self.directories, self.results = {}, set(), {}
        self.measured, self.best, self.changes = [], None, {}
        self.found, self.needs, self.began = {}, [], None

    def create(self):
        self.path.mkdir(mode=0o700)
        info = os.lstat(self.path)
        self.identity = info.st_dev, info.st_ino
        for relative, data in self.files.items():
            target = self.path/relative
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
            self.protected[relative] = len(data), hashlib.sha256(data).hexdigest()
        for name, text in self.copies.items():
            target = self.path/'work'/name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(text, encoding='utf-8')
        for name in ('work/tmp', 'packet', 'try'):
            (self.path/name).mkdir(exist_ok=True)
        self.directories = {'try', 'packet'} | {p.relative_to(self.path).as_posix()
                                                for p in (self.path/'packet').rglob('*') if p.is_dir()}
        for relative in self.protected:
            os.chmod(self.path/relative, 0o500 if relative == 'try.sh' else 0o444)
        for relative in sorted(self.directories-{'try'}, reverse=True):
            os.chmod(self.path/relative, 0o555)

    def inspect(self):
        """Refuse what the rules forbid. Return the number of the last try which was asked for."""
        try:
            return self._inspect()
        except (ReconError, OSError) as error:
            # A path which the system cannot read, for example one which is too long, is no file of the rules.
            raise Breach(str(error)[:300]) from error

    def _inspect(self):
        info = os.lstat(self.path)
        if not stat.S_ISDIR(info.st_mode) or (info.st_dev, info.st_ino) != self.identity:
            raise Breach('the job folder was replaced')
        total, tries = 0, set()
        for directory, dirs, files in workers.job_walk(self.path, *self.tmp):
            for name in dirs+files:
                path = Path(directory)/name
                relative = path.relative_to(self.path).as_posix()
                parts = relative.split('/')
                try:
                    info = path.lstat()
                except FileNotFoundError:
                    if name in dirs:
                        dirs.remove(name)
                    continue
                if stat.S_ISLNK(info.st_mode):
                    raise Breach('a link: '+relative)
                if stat.S_ISDIR(info.st_mode):
                    if parts[0] == 'work' or relative in self.directories:
                        continue
                    if len(parts) == 2 and parts[0] == 'try' and re.fullmatch('[1-9][0-9]{0,2}', parts[1]):
                        tries.add(int(parts[1]))
                        continue
                    if relative in SANDBOX_DIRECTORIES and _empty(path):
                        # Left empty at the top of the folder by a client's sandbox while a command runs.
                        dirs.remove(name)
                        continue
                    raise Breach('a directory outside work/: '+relative)
                if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
                    raise Breach('not a regular file without other links: '+relative)
                if relative in self.protected:
                    # Checked by its content below.
                    continue
                if info.st_size > (ANSWER_BYTES if relative == 'answer.md' else FILE_BYTES):
                    raise Breach('a file of unreasonable size: '+relative)
                if parts[0] == 'work' or relative == 'answer.md':
                    total += info.st_size
                elif not (len(parts) == 3 and parts[0] == 'try' and parts[2] == 'result.txt' and
                          parts[1].isdigit() and int(parts[1]) in self.results):
                    raise Breach('a file outside work/: '+relative)
        if total > workers.MAX_JOB_BYTES:
            raise Breach('the files below work/ are too large')
        for relative, (size, value) in self.protected.items():
            path = self.path/relative
            if not os.path.lexists(path) or hashlib.sha256(workers.job_read(self.path, path, size)).hexdigest() != value:
                raise Breach('a changed or removed file: '+relative)
        for number, data in self.results.items():
            if workers.job_read(self.path, self.path/'try'/str(number)/'result.txt', len(data)) != data:
                raise Breach(f'a changed result of try {number}')
        if sorted(tries) != list(range(1, len(tries)+1)) or len(tries) > min(self.tries, len(self.results)+1):
            raise Breach('tries out of order: '+', '.join(map(str, sorted(tries))))
        return len(tries)

    def step(self, final=False):
        """Judge the try which the client asks for. Inspect before and after it, and at the end."""
        if final or os.path.lexists(self.path/'try'/str(len(self.results)+1)):
            if self.inspect() > len(self.results):
                self.serve(len(self.results)+1)
                self.inspect()

    def take(self):
        """{name: text} of the changed copies below work/. A removed copy is unchanged."""
        result = {}
        for name, original in self.copies.items():
            path = self.path/'work'/name
            if not os.path.lexists(path):
                continue
            try:
                text = workers.job_read(self.path, path, FILE_BYTES).decode('utf-8')
            except ReconError as error:
                raise Breach(str(error)) from error
            except UnicodeError:
                raise UnicodeError(f'work/{name} is not UTF-8 text') from None
            # The line end after the last line is kept as the corpus has it.
            if text and not text.endswith('\n') and original.endswith('\n'):
                text += '\n'
            elif text.endswith('\n') and original and not original.endswith('\n'):
                text = text[:-1]
            if text != original:
                result[name] = text
        return result

    def serve(self, number):
        """Judge the present content of work/ as one try and publish its result."""
        started = time.monotonic()
        changes, problem = {}, None
        try:
            for name, text in self.take().items():
                rows = derive(self.copies[name], text)
                if rows is None or bulk_work.parse(render({name: rows})) != {name: rows}:
                    problem = f'the change of work/{name} cannot be written as replacement blocks' + (
                        '' if self.copies[name].endswith('\n') else
                        ': its last line has no line end, leave that line as it is')
                    break
                changes[name] = rows
        except UnicodeError as error:
            problem = str(error)
        empty = dict(good=False, total=None, functions=[], units=[], tried={})
        if problem or not changes:
            measured = dict(empty, detail=problem or 'nothing below work/ differs from the corpus')
        else:
            try:
                measured = report(self.planner, self.job, changes, self.area)
            except (ReconError, Unusable) as error:
                text = str(error)
                if 'build_host' in text and not re.search('timed out|before timeout', text):
                    raise
                measured = dict(empty, detail='a compilation took longer than the bound of a try'
                                if 'build_host' in text else text[:400])
        measured.update(number=number, seconds=round(time.monotonic()-started, 3))
        self.measured.append(measured)
        self.changes = changes
        if measured['good'] and (self.best is None or measured['total'] > self.best[0]['total']):
            self.best = measured, changes
        data = self.verdict(measured).encode()
        try:
            workers.publish_bytes(self.path, self.path/'try'/str(number)/'result.txt', data, 'result')
        except ReconError as error:
            raise Breach(str(error)) from error
        self.results[number] = data

    def verdict(self, measured):
        number = measured['number']
        lines = [f'Try {number} of {self.tries}: the judge '
                 + ('accepts it, it is better than the corpus.' if measured['good'] else 'does not accept it.')]
        if measured['detail']:
            lines.append('Judge: '+measured['detail'])
        if self.best:
            lines.append(f'Best try so far: {self.best[0]["number"]}.')
        for row in measured['functions']:
            lines += ['', f'Function {"::".join(bulk_listing.qualified(row["name"]))} ({row["name"]}), {row["size"]} '
                      f'bytes: {row["before"]:.1f}% before, {row["after"]:.1f}% now'
                      + (', exact.' if row['state'] == 'exact' else '.')]
            if row['difference']:
                lines += ['Lines with - exist only in the original, + only in the current object:', '```',
                          row['difference'], '```']
        for row in measured['units']:
            lines += ['', f'Compiling {row["unit"]}: '+('it compiles.' if row['status'] == 'ok' else 'it fails.')]
            lines += row['errors']
        if number >= self.tries:
            lines += ['', 'That was the last try. Write your note in answer.md.']
        return '\n'.join(lines)+'\n'

    def note(self):
        """Lines of answer.md which ask for a change outside work/."""
        path = self.path/'answer.md'
        if os.path.lexists(path):
            text = workers.job_read(self.path, path, ANSWER_BYTES).decode('utf-8', 'replace')
            self.needs = [m[1].strip()[:300] for m in _NEED.finditer(text)][:NEEDS]

    def run(self, name, argv, begin):
        """Run the client in the folder and serve its tries. Return the result, an interruption and a failure."""
        config = self.config
        settings = config.data['models'][name]
        result = dict(status='failed', exit_status=None, seconds=0, tokens=None)
        interrupted = failure = proc = guard = capture = None
        limited = False
        slot = chat.open_slot(config, name)
        held = slot is None
        started = time.monotonic()
        try:
            while not held and not chat.stopped(config):
                held = slot.acquire(timeout=.05)
            with usage.accounting:
                # Sessions which pass here before a limit is reported belong to one round of that limit.
                self.began = time.time()
                refused = (bulk_work.STOPPED if not held or chat.stopped(config) else
                           f'models.{name}: paused' if _paused(config, name, self.began) else None)
            if refused:
                # No client starts for a paused entry or a cancelled round. Nothing was sent.
                result.update(status='budget', sends=0, reason=refused)
                return result, None, None
            begin()
            started = time.monotonic()
            try:
                self.create()
                capture = workers.CommandLog(self.record)
                events = Events(self.record/'log.txt')
                proc = subprocess.Popen(argv, cwd=self.path, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                        stderr=subprocess.STDOUT, start_new_session=True,
                                        env=workers.environment(settings, self.path/'work/tmp'))
                capture.start(proc.stdout)
                guard = subprocess.Popen([sys.executable, '-I', '-S', '-c', chat.GUARD, str(proc.pid)],
                                         stdin=subprocess.PIPE, stdout=subprocess.DEVNULL,
                                         stderr=subprocess.DEVNULL, start_new_session=True)
                while True:
                    if capture.error is not None:
                        raise ReconError(f'worker log: {capture.error}')
                    if reason := events.refusal():
                        # Waiting for the service would hold the round. The entry is paused instead.
                        result.update(status='limited', reason=reason)
                        limited = True
                        break
                    ended = proc.poll() is not None
                    self.step()
                    if ended:
                        result['status'] = 'completed' if proc.returncode == 0 else 'failed'
                        break
                    if time.monotonic()-started >= settings['time_limit']:
                        result['status'] = 'timeout'
                        break
                    if chat.stopped(config):
                        result['status'] = 'interrupted'
                        break
                    time.sleep(POLL_SECONDS)
            except (KeyboardInterrupt, CommandInterrupted) as error:
                result['status'] = 'interrupted'
                interrupted = error
            except Breach as error:
                result.update(status='refused', reason=str(error))
            except (ReconError, Unusable, OSError) as error:
                result.update(status='failed', reason=str(error)[:400])
                failure = error
            finally:
                self._end(result, proc, guard, capture)
            limited = limited or result['status'] == 'limited'
            if result['status'] in ('completed', 'failed', 'timeout', 'limited') and failure is None:
                try:
                    # The client cannot change the folder any more: a try it asked for, and the last inspection.
                    self.step(final=True)
                    self.note()
                except Breach as error:
                    result.update(status='refused', reason=str(error))
                except (ReconError, Unusable, OSError) as error:
                    result.update(status='failed', reason=str(error)[:400])
                    failure = error
            if proc is not None:
                if limited:
                    workers.pause(config, name, started=self.began)
                else:
                    workers.clear_pause(config, name)
            result['seconds'] = round(time.monotonic()-started, 6)
            return result, interrupted, failure
        finally:
            if slot is not None and held:
                slot.release()

    def _end(self, result, proc, guard, capture):
        ended = False
        try:
            if proc:
                reason = workers.end_group(proc)
                ended = reason is None
                if reason:
                    result.update(status='refused', reason=reason)
                result['exit_status'] = proc.returncode
        finally:
            if guard:
                chat.release(guard, ended)
        if capture:
            capture.finish()
            result['log_truncated'] = capture.truncated
            if capture.thread is not None and not capture.eof and result['status'] != 'interrupted':
                result.update(status='refused', reason='the client output did not end')
            self.found = outcome(capture.kept)
            result['tokens'] = self.found.get('tokens')
            if self.found.get('refusal') and result['status'] in ('completed', 'failed'):
                result.update(status='limited', reason=self.found['refusal'])

    def summary(self):
        """What the record of the session keeps beside the fields of a request."""
        shown = self.best[0] if self.best else self.measured[-1] if self.measured else None
        return dict(tries=len(self.measured), best=self.best[0]['number'] if self.best else None,
                    needs=self.needs, **{k: self.found.get(k) for k in ('turns', 'usage', 'reported_cost', 'denials')},
                    measured=[dict(number=m['number'], good=m['good'], total=m['total'], detail=m['detail'][:300],
                                   seconds=m['seconds']) for m in self.measured],
                    percentages=[dict(name=f['name'], before=f['before'], after=f['after'])
                                 for f in (shown['functions'] if shown else [])])

    def answer(self):
        """The best try, or else the last one, as replacement blocks after the requests of answer.md."""
        number, changes = (self.best[0]['number'], self.best[1]) if self.best else (None, self.changes)
        return (''.join(f'NEED: {line}\n' for line in self.needs)
                + (f'Try {number} of an agent session.\n\n' if number else '')+render(changes))

    def remove(self):
        if os.path.lexists(self.path):
            try:
                workers.remove_tree(self.path.parent, self.path, restore_permissions=True, tmp_entries=self.tmp[0],
                                    tmp_depth=self.tmp[1])
            except (ReconError, OSError) as error:
                log('Bulk session folder left', self.path, str(error)[:200], flush=True)


def _paused(config, name, now):
    return workers.scheduling(config)['pauses'].get(name, {}).get('until', 0) > now


def _reject(current, job, detail, answer='', request=None, tried=None):
    """Round.reject for a session which the round does not evaluate: one attempt of its functions."""
    with current.lock:
        current.result['jobs'] += 1
        log('Bulk session', job['target'][:90], 'rejected', detail[:140], flush=True)
        current.reject(job, detail, answer, request, tried)


def session(config, current, number, job, text):
    """Serve one job by a session of the entry which the job claimed, or else of the first entry of its tier that
    takes one now.

    Return (answer, None, identity) with the best try as replacement blocks, (None, reason, identity) when
    no session took place or it ended without an attempt, and (None, None, identity) when the session was
    a rejected attempt of its functions.
    """
    refused, names = [], list(config.data['tiers'][job['tier']].get('sessions', ()))
    if job.get('entry') in names:
        names.remove(job['entry'])
        names.insert(0, job['entry'])
    for name in names:
        answer, reason, identity, final = _session(config, current, number, job, text, name)
        if final:
            return answer, reason, identity
        refused.append(reason)
    if not refused:
        return None, f'tiers.{job["tier"]}.sessions: no session entry', None
    return None, bulk_work.PAUSED if bulk_work.PAUSED in refused else refused[0], None


def _session(config, current, number, job, text, name):
    """One session through one entry: one request of the entry, recorded like a request of a command.

    The fourth value says whether the job is settled. Otherwise the next entry of the tier can take it.
    """
    settings = config.data['models'][name]
    identity = 'bulk-'+uuid.uuid4().hex
    path = build.tree_path(config.root, bulk_work.JOBS+'/'+identity)
    work = Session(config, current, number, job, text, base(config)/identity, path)
    argv = workers.resolved(config, name, work.path)
    with usage.reservation(config, path) as slot:
        with usage.accounting:
            reason = usage.budget_reason(config, name)
            if reason == bulk_work.STOPPED:
                return None, reason, None, True
            if reason or _paused(config, name, time.time()):
                return None, bulk_work.PAUSED, None, False
            data = dict(tier=job['tier'], trial=False, runs=[])
            reserve = usage.check_capacity(config, path, data, name, [])
            started = time.time()
            run = dict(model=name, model_value=settings['model'], kind='session', started=started,
                       day=usage.day(started), status='running', functions=[], exact_functions=0, seconds=0,
                       target=job['target'], folder=str(work.path))
            pending = dict(run=0, receipt=uuid.uuid4().hex)
            data.update(chat_pending=pending, runs=[run])
            # Open, the session counts toward the bound of its day. It is recorded once its client may start.
            slot.start(pending, run, reserve)
        result, interrupted, failure = work.run(name, argv, lambda: atomic_json(path/'request.json', data))
        with usage.accounting:
            if result['status'] == 'budget' and result.get('sends') == 0:
                paused = result['reason'] != bulk_work.STOPPED
                return None, bulk_work.PAUSED if paused else bulk_work.STOPPED, None, not paused
            run.update(work.summary())
            atomic_json(path/'answer.json', dict(receipt=pending['receipt'], reply=result))
            # Before the record is settled: the next pass removes what is left of a settled session.
            work.remove()
            bulk_work._settle(config, path, data, result)
    log('Bulk session', job['target'][:90], result['status'], f'{len(work.measured)} tries',
        f'{result["seconds"]:.0f} s', result.get('reason', '')[:140], flush=True)
    if interrupted:
        raise interrupted
    if failure is not None and 'build_host' in str(failure):
        if work.best:
            # The judge accepted a try before the build host was lost. The round evaluates or keeps it.
            return work.answer(), None, identity, True
        raise failure
    status = result['status']
    if status == 'refused':
        # Nothing of the session reaches the corpus.
        _reject(current, job, 'the session broke the rules of its folder: '+result['reason'], '', identity)
        return None, None, identity, True
    if work.best and (status != 'interrupted' or not stopping.is_set()):
        # Also after a limit of the service, when the entry stays paused, and after a cancelled round, which
        # evaluates or keeps it. A stopping coordinator uses nothing of it.
        return work.answer(), None, identity, True
    if status in ('limited', 'interrupted'):
        # No attempt: the service or the stage ended the session.
        return None, 'response '+status, identity, True
    if status in ('failed', 'timeout') and not work.measured:
        # Like a text request without an answer: the client asked for no try before it ended.
        return None, 'response '+status, identity, True
    # The rows of the last try, which the answer holds: judged where the judge scored its functions.
    _reject(current, job, _outcome(work.measured), work.answer(), identity,
            work.measured[-1].get('tried') if work.measured else None)
    return None, None, identity, True


def _outcome(measured):
    """The outcome of a session without a better try: that of its last try.

    The judge's percentages of the functions stand alone, as for a text reply, so the attempt counts as judged.
    """
    if not measured:
        return 'no try was better than the corpus: the session made no try'
    last = measured[-1]
    if last['functions'] and _JUDGED.fullmatch(last['detail']):
        return last['detail']
    return 'no try was better than the corpus: '+last['detail']


def sweep(config, settled):
    """Remove the folders of sessions whose record is settled: those of an interrupted process, and a removal
    which failed before. settled holds the identities of the settled records."""
    root = _location(config)
    if not root.is_dir():
        return
    run = config.data.get('run', {})
    for folder in sorted(root.glob('bulk-*')):
        if folder.name in settled:
            try:
                workers.remove_tree(root, folder, restore_permissions=True, tmp_entries=run.get('tmp_entries', 20000),
                                    tmp_depth=run.get('tmp_depth', 64))
            except (ReconError, OSError) as error:
                log('Bulk session folder left', folder, str(error)[:200], flush=True)


# --- operator mode -----------------------------------------------------------------------------

def operate(config, tier, count):
    """Serve the next count jobs of one tier by sessions in one round. Print every session."""
    settings = config.data.get('tiers', {}).get(tier)
    if not settings or not settings.get('sessions'):
        raise ReconError(f'tiers.{tier}.sessions: expected session entries')
    if type(count) is not int or count < 1:
        raise ReconError('sessions: expected a positive number of jobs')
    size = config.data.get('run', {}).get('compile_workers', 0)
    with remote.pool(config, size):
        config.compile_workers = remote.connections(config, size)
        snapshot, before = bulk.measure(config)
        planner = bulk_work.Planner(snapshot)
        own = copy(config)
        own.reserve_automatic_job = lambda identity, target: True
        current = bulk_work.Round(own, planner, before)
        jobs = []
        for job in planner.select(10**6):
            if len(jobs) == count:
                break
            if job['tier'] == tier and (job := planner.prune(job)):
                jobs.append(dict(job, step=ROUTE))
        if not jobs:
            return dict(current.result, sessions=[])
        bulk_work.recover(config)
        view = bulk_work._views(config)
        view.automatic_models = frozenset(settings['sessions'])
        view.parallel_jobs = max(1, sum(capacity(view, settings['sessions']).values()))
        started = time.time()
        result = bulk_work._ask_all(view, current, [], jobs, view.parallel_jobs)
    rows = sessions(config, current, started)
    for row in rows:
        log(f'Session {row["id"]} {row["target"]} {row["status"]}: {row["tries"]} tries, turns {row["turns"]}, '
            f'{row["seconds"]:.0f} s, tokens {row["tokens"]}, cost figure {row["reported_cost"]}', flush=True)
        for function in row['percentages']:
            log(f'  {"::".join(bulk_listing.qualified(function["name"])[-2:])} {function["before"]:.1f}% to '
                f'{function["after"]:.1f}%', flush=True)
        log('  '+row['outcome'][:300], flush=True)
    return dict(result, sessions=rows)


def sessions(config, current, started):
    """The sessions recorded since a time, with the outcome of their attempt."""
    rows = []
    for path in sorted((config.root/bulk_work.JOBS).glob('bulk-*/request.json')):
        if path.stat().st_mtime < started:
            continue
        run = json.loads(path.read_bytes())['runs'][0]
        if run.get('kind') != ROUTE or run['started'] < started:
            continue
        identity = path.parent.name
        noted = [r['outcome'] for rows_ in current.planner.history.values() for r in rows_
                 if r.get('request') == identity]
        proposed = any(p[4] == identity for p in current.proposals)
        rows.append(dict(id=identity, target=run.get('target'), status=run['status'], tries=run.get('tries', 0),
                         turns=run.get('turns'), seconds=run.get('seconds', 0), tokens=run.get('tokens'),
                         reported_cost=run.get('reported_cost'), percentages=run.get('percentages', []),
                         needs=run.get('needs', []), denials=run.get('denials') or [],
                         outcome=noted[-1] if noted else 'accepted' if proposed else run.get('reason', run['status'])))
    return sorted(rows, key=lambda r: r['id'])
