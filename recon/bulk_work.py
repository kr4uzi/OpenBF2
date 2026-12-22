"""Send only remaining differences to workers: shared compile blockers first, then near matches.

A reply is a set of replacements in converted source. Each reply is compiled and scored in
isolation, and an accepted one must pass the gate against every affected unit. Requests use the
project's spending reservation, receipts and cutoffs.
"""
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from copy import copy
import json
import re
import threading
import time
import uuid

from match import ELF, Unusable
from . import auto_advance, build, bulk, bulk_convert, bulk_counters, bulk_lines, bulk_listing, http_chat, usage, workers
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest


JOBS = 'state/auto-classes/jobs'
SYSTEM = '''You repair C++ source so that an old compiler reproduces an existing 32-bit Linux program byte for byte.

The compilers are g++ 3.3.6 (C++98, options -O2 -march=i686 -msse -mfpmath=387 -fno-exceptions
-fno-strict-aliasing -fno-omit-frame-pointer -DDEDICATED=1) and gcc 4.2.4 for C files. The source is a
mechanical conversion of a modern reconstruction. It can contain conversion mistakes and can differ from
what the original authors wrote.

Rules:
- Use only C++98 without auto, lambdas, range-for, nullptr, brace initialisation of classes or static_assert.
- Write plain, natural source an engine programmer would have written in 2005. Prefer simple expressions,
  early returns, inline accessors and ordinary float arithmetic.
- No inline assembler, pragmas, attributes, volatile tricks or compiler checks.
- Never change a class name, a function signature or a virtual function's position without evidence in the listing.
- Do not remove a function to make a file compile.

Reply with replacements only. For each one write:

FILE: <path exactly as shown>
<<<<<<< SEARCH
<exact existing lines, enough of them to occur once in the file>
=======
<new lines>
>>>>>>> REPLACE

SEARCH text must match the shown file character for character. Use several small blocks instead of one large block.
Outside the blocks write at most three sentences.'''
_BLOCK = re.compile(r'^<<<<<<< SEARCH[ \t]*\n(.*?)^=======[ \t]*\n(.*?)^>>>>>>> REPLACE', re.M | re.S)
_FILE = re.compile(r'^\W*FILE:\s*`?([\w./+-]+?)`?\s*$', re.M)
_ERROR = re.compile(r'^(?!In file|\s+from)(?:/checkout/(?:src/)?)?([\w./+-]+):(\d+): (.*(?:\n   .*)*)', re.M)
FILE_LIMIT = 40000
ATTEMPTS = 3
# A pass waits for its slowest request. Replies of this size arrive well within this many seconds.
REPLY_SECONDS = 300
# A cut connection loses its answer but can still be charged, so only a few wait at the same time.
OPEN_REQUESTS = 6
# Instances of library templates follow from the types they are used with. No project line defines them.
_LIBRARY = re.compile(r'_ZNK?S[tabsiod]|_ZNK?9__gnu_cxx|_ZSt')


def parse(answer):
    """Return {source name: [change]}. A malformed or empty reply changes nothing."""
    files = [(m.start(), m[1].removeprefix('src/')) for m in _FILE.finditer(answer)]
    result = defaultdict(list)
    for m in _BLOCK.finditer(answer):
        names = [name for start, name in files if start < m.start()]
        old, new = m[1], m[2]
        if names and old != new and (old.strip() or not old):
            result[names[-1]].append(dict(old=old, new=new))
    return dict(result)


def errors(text):
    """Compiler errors in order, without include traces, warnings and instantiation notes."""
    result = []
    for m in _ERROR.finditer(text or ''):
        detail = re.sub(r'\s+', ' ', m[3]).strip()
        if detail and not detail.startswith('warning') and 'instantiated from' not in detail and not re.match(
                r'In (?:function|member|constructor|static|instantiation|destructor|copy)', detail):
            result.append((m[1], int(m[2]), detail[:240]))
    return result


def _window(text, lines, limit=FILE_LIMIT, around=70):
    """Whole text if small, or labelled excerpts of the given lines or ranges, most important first."""
    if len(text) <= limit:
        return text, True
    rows = text.split('\n')
    chosen, size = set(), 0
    for item in lines:
        first, last = item if isinstance(item, tuple) else (item-around, item+around)
        wanted = [n for n in range(max(1, first), min(len(rows), last)+1) if n not in chosen]
        extra = sum(len(rows[n-1])+1 for n in wanted)
        if size+extra <= limit:
            chosen.update(wanted)
            size += extra
    parts, order = [], sorted(chosen)
    while order:
        end = 1
        while end < len(order) and order[end] == order[end-1]+1:
            end += 1
        parts.append(f'[lines {order[0]}-{order[end-1]}]\n'+'\n'.join(rows[n-1] for n in order[:end]))
        order = order[end:]
    return '\n[...]\n'.join(parts), False


def _records(text):
    """[(first line, last line, names)] of class and struct definitions, including typedef names."""
    result = []
    alias = defaultdict(set)
    for m in re.finditer(r'\btypedef\s+struct\s+(\w+)\s*\**\s*(\w+)\s*;', text):
        alias[m[1]].add(m[2])
    for m in re.finditer(r'\b(?:struct|class)\b\s*(\w*)[^;{}()]*\{', text):
        end = bulk_convert.close(text, m.end()-1, '{', '}')
        if end < 0:
            continue
        names = {m[1]} | alias[m[1]] | set(re.findall(r'\w+', text[end+1:text.find(';', end)][:80]))
        result.append((text.count('\n', 0, m.start())+1, text.count('\n', 0, end)+1, names-{''}))
    return result


def _place(text, line):
    """Text line, from one, of a line number reported by the compiler."""
    numbers = bulk_lines.numbering(text)
    return len(numbers)-numbers[::-1].index(line) if line in numbers else line


def _show(corpus, name, lines, limit=FILE_LIMIT):
    text, whole = _window(corpus.text(name), lines, limit)
    return f'FILE: {name}'+('' if whole else ' (excerpts, labels are not part of the file)')+'\n```\n'+text+'\n```\n'


def _verified(corpus, name, limit=16000):
    """Declarations already proved in the landed tree are the best available hint."""
    path = corpus.config.root/'src'/name
    if not path.is_file() or 'src/'+name in bulk.read(corpus.config.root/bulk.INSTALLED, {}).get('files', {}):
        return ''
    text = path.read_text(encoding='utf-8')
    return '' if len(text) > limit else f'\nVerified C++98 source for part of {name}:\n```\n{text}\n```\n'


class Planner:
    def __init__(self, snapshot):
        self.snapshot = snapshot
        self.corpus = snapshot.corpus
        self.path = bulk.folder(self.corpus.config)/'attempts.json'
        self.history = bulk.read(self.path, {})
        config = self.corpus.config
        self.image = ELF.read(config.original(bulk.PROGRAM))
        self.original = bulk_listing.Original(self.image, config.original(bulk.PROGRAM))
        self.weights = self._weights()

    def _weights(self):
        """Original code bytes attributed to each file record by the symbol table and the owner map."""
        result = defaultdict(int)
        saved = bulk.read(self.corpus.config.root/'state/auto-evidence/linux-symbols.json', {})
        for row in saved.get('symbols', {}).values():
            if row.get('owner'):
                result[row['owner']] += row['size']
        return result

    def allowed(self, target, stamp):
        rows = self.history.get(target, [])
        if any(r.get('final') and r['stamp'] == stamp for r in rows):
            return False
        return len(rows) < 4*ATTEMPTS and sum(r['stamp'] == stamp for r in rows) < ATTEMPTS

    def note(self, target, stamp, outcome, answer='', final=False):
        row = dict(stamp=stamp, outcome=outcome[:600], answer=answer[:4000], **(dict(final=True) if final else {}))
        self.history.setdefault(target, []).append(row)
        atomic_json(self.path, self.history)

    def _previous(self, target, stamp):
        rows = [r for r in self.history.get(target, []) if r['stamp'] == stamp]
        if not rows:
            return ''
        return ('\nAn earlier reply to this task was rejected: '+rows[-1]['outcome']+'\nThat reply was:\n'
                + rows[-1]['answer']+'\nTake a different approach.\n')

    def blockers(self):
        """One job per file which is the first obstacle of its units."""
        groups = defaultdict(list)
        for key, row in self.snapshot.builds.items():
            unit = self.snapshot.units[key]
            if row['status'] != 'failed' or unit['origin'] != 'reference':
                continue
            found = errors(row['errors'])
            if not found:
                continue
            first = found[0][0]
            if self.corpus.text(first) is None:
                first = unit['name'].removeprefix('src/')
            groups[first].append((self.weights[unit['record']] or 1000, key))
        jobs = []
        for name, members in groups.items():
            text = self.corpus.text(name)
            if text is None:
                continue
            members.sort(reverse=True)
            stamp = digest([text, 'build'])
            target = 'build:'+name
            if self.allowed(target, stamp):
                jobs.append(dict(kind='build', target=target, name=name, stamp=stamp, tier='large',
                                 units=[k for _, k in members[:6]], value=sum(w for w, _ in members)*.25))
        return jobs

    def near(self):
        """Group close functions of one unit. Expected value falls quickly with distance."""
        jobs = []
        for key, rows in self.snapshot.scores.items():
            unit = self.snapshot.units[key]
            if unit['origin'] != 'reference':
                continue
            open_rows = []
            for name, address, size, state, percentage in rows:
                if address in self.snapshot.exact or percentage < 40 or not name or size > 3000 or _LIBRARY.match(name):
                    continue
                if state == 'unverified' and percentage >= 99.99:
                    # The instructions agree. Only the unit check can prove its uninitialised data.
                    continue
                stamp = digest([name, percentage])
                if self.allowed('match:'+name, stamp):
                    value = size*(min(percentage, 99)/100)**3/(1+len(self.history.get('match:'+name, [])))
                    open_rows.append((value, name, address, size, percentage, stamp))
            open_rows.sort(reverse=True)
            selected, size = [], 0
            for row in open_rows:
                if len(selected) == 6 or selected and size+row[3] > 1800:
                    break
                selected.append(row)
                size += row[3]
            if selected:
                jobs.append(dict(kind='match', target='match:'+key, unit=key, tier='medium', functions=selected,
                                 value=sum(r[0] for r in selected)*.5))
        return jobs

    def select(self, count):
        """Mix both kinds by expected bytes. A function is offered by one unit only."""
        chosen, claimed, files = [], set(), set()
        for job in sorted(self.blockers()+self.near(), key=lambda j: (-j['value'], j['target'])):
            if job['kind'] == 'match':
                names = {r[1] for r in job['functions']}
                if names & claimed:
                    continue
                claimed |= names
                name = self.snapshot.units[job['unit']]['name']
            else:
                name = 'src/'+job['name']
            if name in files:
                continue
            files.add(name)
            chosen.append(job)
            if len(chosen) == count:
                break
        return chosen

    def prune(self, job):
        """Drop functions whose instructions agree or differ only in registers. No edit of theirs is known to help."""
        if job['kind'] == 'build':
            return job
        path = self.snapshot.builds[job['unit']]['folder']/'unit.o'
        image = ELF.read(path)
        symbols = {s.name: s for s in image.symtab if s.kind == 2 and s.section}
        kept = []
        for row in job['functions']:
            _, name, address, size, _, stamp = row
            rows = self.original.listing(address, size), bulk_listing.candidate(image, path, symbols[name])
            if bulk_listing.same_but_registers(*rows):
                self.note('match:'+name, stamp, 'the instructions agree' if bulk_listing.agree(*rows)
                          else 'only registers differ', final=True)
            else:
                kept.append(row)
        return dict(job, functions=kept) if kept else None

    # --- packets ---------------------------------------------------------------------------

    def _locate(self, name, unit):
        """{file: [places]} which probably define a function and the types it uses, most likely first."""
        parts = bulk_listing.qualified(name)
        method, owner = parts[-1], parts[-2] if len(parts) > 1 else None
        main = unit['name'].removeprefix('src/')
        found, types = defaultdict(list), [owner] if owner else []
        member = re.compile((r'\b'+re.escape(owner)+r'\s*(?:<[^>]*>)?\s*::\s*' if owner else r'(?<![\w>.:~])')
                            + re.escape(method)+r'\s*\(')
        text = self.corpus.text(main)
        rows = text.split('\n')
        for first, last, header in bulk_lines.functions(text):
            if member.search(header):
                found[main].append((first-3, last+3))
                types += dict.fromkeys(re.findall(r'\b[A-Za-z_]\w{3,}\b', '\n'.join(rows[first:last+1])))
        types = set(types[:400])
        for path in sorted(self.corpus.closure(unit['name'])):
            other = path.removeprefix('src/')
            text = self.corpus.text(other) if path.startswith('src/') else None
            if not text:
                continue
            for first, last, names in _records(text):
                if names & types:
                    # The class of the method matters most, then the types in the function.
                    places = found[other]
                    places.insert(0 if owner in names else len(places), (first, last))
        return found

    def prompt(self, job):
        return self._build_prompt(job) if job['kind'] == 'build' else self._match_prompt(job)

    def _build_prompt(self, job):
        name = job['name']
        lines, report = [], []
        for key in job['units']:
            found = errors(self.snapshot.builds[key]['errors'])
            lines += [_place(self.corpus.text(name), line) for path, line, _ in found if path == name]
            report.append('Compiling '+self.snapshot.units[key]['name'].removeprefix('src/')+':\n'
                          + '\n'.join(f'{p}:{n}: {d}' for p, n, d in found[:14]))
        others = []
        for key in job['units'][:2]:
            for path, line, _ in errors(self.snapshot.builds[key]['errors'])[:4]:
                if path != name and self.corpus.text(path) is not None and path not in others:
                    others.append(path)
        return ('These files do not compile. The first error is in '+name+'. Correct that file so that it '
                'compiles without changing what the code does. Later errors in other files may be consequences; '
                'correct them only if the cause is shown.\n\n'+'\n\n'.join(report)+'\n\n'
                + _show(self.corpus, name, lines or [1])+_verified(self.corpus, name)
                + ''.join(_show(self.corpus, p, [1], 8000) for p in others[:1])
                + ''.join(_show(self.corpus, p, places, 14000) for p, places in self._macros(job, name, lines))
                + self._previous(job['target'], job['stamp']))

    def _macros(self, job, name, lines):
        """Headers defining the macros on the failing lines. An error can come from their expansion."""
        rows = self.corpus.text(name).split('\n')
        used = {m for n in lines if 0 < n <= len(rows) for m in re.findall(r'\b[A-Z][A-Z0-9_]{3,}\b', rows[n-1])}
        found = {}
        for path in sorted(self.corpus.closure(self.snapshot.units[job['units'][0]]['name'])) if used else ():
            other = path.removeprefix('src/')
            text = self.corpus.text(other) if path.startswith('src/') and other != name else None
            places = [text.count('\n', 0, m.start())+1 for m in re.finditer(
                r'^[ \t]*#[ \t]*define[ \t]+(\w+)', text, re.M) if m[1] in used] if text else []
            if places:
                found[other] = places
        return sorted(found.items(), key=lambda item: -len(item[1]))[:2]

    def _match_prompt(self, job):
        unit = self.snapshot.units[job['unit']]
        path = self.snapshot.builds[job['unit']]['folder']/'unit.o'
        image = ELF.read(path)
        symbols = {s.name: s for s in image.symtab if s.kind == 2 and s.section}
        parts, places = [], defaultdict(list)
        for _, name, address, size, percentage, stamp in job['functions']:
            for file, rows in self._locate(name, unit).items():
                places[file] += rows
            current = bulk_listing.candidate(image, path, symbols[name])
            parts.append(f'Function {"::".join(bulk_listing.qualified(name))} ({name}), {size} bytes, '
                         f'{percentage:.1f}% equal. Lines with - exist only in the original, + only in the '
                         'current object:\n```\n'
                         + bulk_listing.difference(self.original.listing(address, size), current, 9000)+'\n```\n'
                         + self._previous('match:'+name, stamp))
        main = unit['name'].removeprefix('src/')
        order = sorted(places, key=lambda p: (p != main, -len(places[p])))[:4]
        text = ''.join(_show(self.corpus, p, places[p], FILE_LIMIT if p == main else 14000) for p in order)
        text += ''.join(_verified(self.corpus, p, 7000) for p in order if p != main)
        return ('Change the source so that each function below compiles to exactly the original instructions. '
                'Constants, field offsets, branch order, temporary objects and call order in the original are '
                'evidence. Functions which already match must stay unchanged.\n\n'
                + '\n'.join(parts)+'\n'+text+_verified(self.corpus, main))


# --- requests ----------------------------------------------------------------------------------

def _settle(config, path, data, reply):
    record, = data['runs']
    record.update({k: reply[k] for k in (*usage.HTTP_USAGE, 'status', 'tokens', 'seconds',
                                         'delivery_uncertain', 'cost_basis', 'http_status', 'error_class',
                                         'reason') if k in reply})
    data.pop('chat_pending', None)
    atomic_json(path/'request.json', data)
    usage.record_usage(config, path, data)


def recover(config):
    """Account for answers received before an interruption. The key's policy decides about unknown deliveries."""
    base = config.root/JOBS
    with usage.accounting:
        recorded = {r['id'] for r in usage.rows(config)}
        for path in base.glob('bulk-*/request.json'):
            if path.parent.name+'/0' in recorded:
                continue
            data = json.loads(path.read_bytes())
            saved = path.parent/'answer.json'
            if 'chat_pending' in data:
                pending, reply = data['chat_pending'], None
                if saved.is_file():
                    answer = json.loads(saved.read_bytes())
                    if answer['receipt'] == pending['receipt']:
                        reply = answer['reply']
                received = reply is not None
                if not received:
                    # The process ended while the request ran. No other process can own it.
                    lost = dict(status='interrupted', key_name=data['runs'][0]['key_name'], tokens=None, cost=None)
                    reply = usage.at_maximum(config, lost, lost['key_name'], pending.get('hold'))
                if received or reply['cost'] is not None:
                    _settle(config, path.parent, data, reply)
            else:
                usage.record_usage(config, path.parent, data)


def ask(config, tier, text):
    """One accounted request. Return (answer, None) or (None, reason)."""
    name = config.data['tiers'][tier]['models'][0]
    settings = config.data['models'][name]
    workers.resolved(config, name, config.root)
    path = build.tree_path(config.root, JOBS+'/bulk-'+uuid.uuid4().hex)
    hold = usage.request_bound(settings, http_chat.payload(settings, SYSTEM, text))
    with usage.reservation(config, path) as slot:
        with usage.accounting:
            if reason := usage.budget_reason(config, name, reserve=hold):
                return None, reason
            if workers.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
                return None, 'model route paused'
            data = dict(tier=tier, trial=False, runs=[])
            reserve = usage.check_capacity(config, path, data, name, [])
            run = dict(model=name, model_value=settings['model'], kind='chat', started=time.time(),
                       status='running', key_name=settings['key'], functions=[], exact_functions=0, seconds=0)
            pending = dict(run=0, receipt=uuid.uuid4().hex, hold=hold)
            data.update(chat_pending=pending, runs=[run])
            atomic_json(path/'request.json', data)
            slot.start(pending, run, reserve, hold)

        def save(reply):
            atomic_json(path/'answer.json', dict(receipt=pending['receipt'], reply=reply))
        result, interrupted = http_chat.send(config, name, SYSTEM, text, slot=slot, receive=save)
        with usage.accounting:
            _settle(config, path, data, result)
        if interrupted:
            raise interrupted
    if result.get('status') == 'truncated':
        # Paid for and unusable. It consumes an attempt like any other rejected reply.
        return '', None
    if result.get('status') != 'completed':
        return None, 'response '+str(result.get('status'))
    return result['answer'], None


# --- evaluation --------------------------------------------------------------------------------

def judge(planner, job, changes, area):
    """Return (accepted, explanation) for one reply, tried on the units it is about."""
    snapshot = planner.snapshot
    keys = set(job['units']) if job['kind'] == 'build' else {job['unit']}
    affected, builds, scores = bulk.trial(snapshot, changes, area, keys)
    if job['kind'] == 'build':
        better, notes = 0, []
        for key in affected:
            before = errors(snapshot.builds[key]['errors'])
            if builds[key]['status'] == 'ok':
                better += 1
                continue
            after = errors(builds[key].get('errors'))
            # The parser reports in order: progress means that the first obstacle is gone.
            messages = {(p, d) for p, _, d in after}
            if before and after and (before[0][0], before[0][2]) not in messages and len(after) <= max(4, len(before)):
                better += 1
            else:
                notes += [f'{p}:{n}: {d}' for p, n, d in after[:4]]
        return better > 0, f'{better} of {len(affected)} files progressed. '+' | '.join(notes[:6])
    key = job['unit']
    if key not in builds or builds[key]['status'] != 'ok':
        found = errors(builds.get(key, {}).get('errors', ''))
        return False, 'does not compile: '+' | '.join(f'{p}:{n}: {d}' for p, n, d in found[:5])
    old = {r[0]: r for r in snapshot.scores[key]}
    new = {r[0]: r for r in scores[key]}
    gone = [n for n, r in old.items() if r[3] == 'exact' and new.get(n, [0, 0, 0, '', 0])[3] != 'exact']
    if gone:
        return False, 'breaks functions which matched: '+', '.join(gone[:5])
    wanted = [r[1] for r in job['functions']]
    detail = ', '.join(f'{"::".join(bulk_listing.qualified(n)[-2:])} {old[n][4]:.1f}% to '
                       f'{new[n][4] if n in new else 0:.1f}%' for n in wanted)

    def total(rows):
        return sum(size*(2 if state == 'exact' else percentage/100) for _, _, size, state, percentage in rows.values())
    return total(new) > total(old)+.5, detail


def _views(config):
    """Requests share the supervisor's network ceiling and stop with its pause marker."""
    view = copy(config)
    view.data = dict(config.data, models={
        name: dict(m, time_limit=min(REPLY_SECONDS, m['time_limit'])) if 'time_limit' in m else m
        for name, m in config.data['models'].items()})
    view.automatic_cancelled = threading.Event()
    if not hasattr(view, 'automatic_http_slots'):
        view.automatic_http_slots = threading.BoundedSemaphore(max(1, getattr(config, 'parallel_jobs', 1)))
    return view


def advance(config):
    """One bounded pass: measure, ask, try every reply in isolation, then gate the survivors together."""
    snapshot, before = bulk.measure(config)
    planner = Planner(snapshot)
    # Local corrections cost nothing, so they come before any request.
    for step in (bulk_lines, bulk_counters):
        if not auto_advance._paused(config) and step.align(snapshot, planner):
            snapshot, before = bulk.measure(config)
            planner = Planner(snapshot)
    result = dict(status='idle', jobs=0, accepted=0, remaining=0,
                  functions_exact=before['functions_exact'], code_bytes_exact=before['code_bytes_exact'],
                  gained_bytes=0)
    remaining = getattr(config, 'automatic_remaining', None)
    count = remaining() if remaining else 0
    if count < 1 or auto_advance._paused(config):
        return result
    available = planner.select(10**6)
    jobs, examined = [], 0
    for job in available:
        if len(jobs) == count:
            break
        examined += 1
        job = planner.prune(job)
        if job:
            jobs.append(job)
    result['remaining'] = len(available)-examined
    if not jobs:
        return result
    recover(config)
    view = _views(config)
    if not getattr(view, 'automatic_models', None):
        return dict(result, reason='no accounted parallel route')
    lock, stop = threading.Lock(), []
    proposals = []

    def work(number, job):
        if stop or auto_advance._paused(config):
            view.automatic_cancelled.set()
            return
        try:
            with lock:
                text = planner.prompt(job)
            if not config.reserve_automatic_job(dict(bulk=digest(text)), job['target']):
                return
            answer, reason = ask(view, job['tier'], text)
        except (Unusable, UnicodeError, ValueError) as error:
            answer, reason = None, 'packet: '+str(error)[:200]
            planner_only = True
        else:
            planner_only = False
        targets = ([(job['target'], job['stamp'])] if job['kind'] == 'build' else
                   [('match:'+r[1], r[5]) for r in job['functions']])
        if answer is None:
            with lock:
                if planner_only:
                    for target, stamp in targets:
                        planner.note(target, stamp, reason)
                elif reason not in stop:
                    stop.append(reason)
            return
        with lock:
            result['jobs'] += 1
        changes = parse(answer)
        try:
            good, detail = (judge(planner, job, changes, bulk.folder(config, f'trial/{number}'))
                            if changes else (False, 'no replacement in the reply' if answer else
                                          'the reply exceeded the output limit, send fewer and smaller blocks'))
        except (ReconError, Unusable) as error:
            if 'build_host' in str(error):
                raise
            good, detail = False, str(error)[:400]
        with lock:
            log('Bulk job', job['target'][:90], 'improved' if good else 'rejected', detail[:140], flush=True)
            if good:
                proposals.append((job['value'], dict(id=number, changes=changes), targets, detail, answer))
            else:
                for target, stamp in targets:
                    planner.note(target, stamp, detail, answer)

    with bulk.scoring(config), ThreadPoolExecutor(max(1, min(OPEN_REQUESTS, config.parallel_jobs))) as pool:
        for future in [pool.submit(work, n, job) for n, job in enumerate(jobs)]:
            future.result()
        proposals.sort(key=lambda p: -p[0])
        accepted, rejected = bulk.accept(snapshot, [p[1] for p in proposals])
        for _, item, targets, detail, answer in proposals:
            if item['id'] in rejected:
                for target, stamp in targets:
                    planner.note(target, stamp, rejected[item['id']], answer)
        result['accepted'] = len(accepted)
        if accepted:
            _, after = bulk.measure(config)
            result.update(functions_exact=after['functions_exact'], code_bytes_exact=after['code_bytes_exact'],
                          gained_bytes=after['code_bytes_exact']-before['code_bytes_exact'])
    result['status'] = 'progress' if accepted else 'measured' if result['jobs'] else 'idle'
    if stop:
        result['reason'] = stop[0]
        if not result['jobs'] and 'spending' in stop[0]:
            # Work remains, but the accounting admits no request. Only the operator can change that.
            result['status'] = 'unfunded'
        elif not result['jobs'] and re.match(r'model route paused|response (?:limited|failed|timeout)', stop[0]):
            # A rate limit ends by itself. Spending limits and cutoffs do not.
            result['status'] = 'waiting'
            for _ in range(30):
                if auto_advance._paused(config):
                    break
                time.sleep(2)
    return result
