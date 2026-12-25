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
from . import (auto_advance, build, bulk, bulk_context, bulk_convert, bulk_counters, bulk_lines, bulk_listing, chat,
               http_batch, http_chat, remote, usage, workers)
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
# A message starts with file:line: or file:line:column:.
_ERROR = re.compile(r'^(?!In file|\s+from)(?:/checkout/(?:src/)?)?([\w./+-]+):(\d+):(?:\d+:)? (.*(?:\n   .*)*)', re.M)
FILE_LIMIT = 40000
ATTEMPTS = 3
# A pass waits for its slowest request. Replies of this size arrive well within this many seconds.
REPLY_SECONDS = 300
# Reasons of a request that no model took: the first ends by itself, the second ends the round.
PAUSED = 'model route paused'
STOPPED = 'worker interrupted'
# A cut connection loses its answer but can still be charged, so only a few wait at the same time.
OPEN_REQUESTS = 6
# A batch needs no open connection, so its round can be larger. All its answers are tried before the next one.
BATCH_JOBS = 96
# A round over open connections keeps the size of a pass without batches.
OPEN_JOBS = 24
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


def errors(text, names=None):
    """Compiler errors in order, without include traces, warnings and instantiation notes.

    names: {file name in the messages: corpus name}, see `spelled`.
    """
    names, result = names or {}, []
    for m in _ERROR.finditer(text or ''):
        detail = re.sub(r'\s+', ' ', m[3]).strip()
        if detail and not detail.startswith('warning') and 'instantiated from' not in detail and not re.match(
                r'In (?:function|member|constructor|static|instantiation|destructor|copy)', detail):
            result.append((names.get(m[1], m[1]), int(m[2]), detail[:240]))
    return result


def spelled(corpus):
    """{file name in compiler messages: corpus name} of the sources which the messages name otherwise.

    The first line of a listed source names the file of its record, so the compiler reports the source under
    that name.
    """
    return {printed: name for name, printed in corpus.printed.items()
            if printed != name and printed not in corpus.printed}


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
        """Original code bytes which each file record holds back: no unit emits them, and the layout of the
        original binds them to the record or names it among their candidates."""
        from . import bulk_build
        return bulk_build.held(self.image, self.snapshot)

    def allowed(self, target, stamp):
        rows = self.history.get(target, [])
        if any(r.get('final') and r['stamp'] == stamp for r in rows):
            return False
        return len(rows) < 4*ATTEMPTS and sum(r['stamp'] == stamp for r in rows) < ATTEMPTS

    def note(self, target, stamp, outcome, answer='', final=False, request=None):
        row = dict(stamp=stamp, outcome=outcome[:600], answer=answer[:4000], **(dict(final=True) if final else {}))
        if request:
            row['request'] = request
        self.history.setdefault(target, []).append(row)
        atomic_json(self.path, self.history)

    def _previous(self, target, stamp):
        rows = [r for r in self.history.get(target, []) if r['stamp'] == stamp]
        if not rows:
            return ''
        return ('\nAn earlier reply to this task was rejected: '+rows[-1]['outcome']+'\nThat reply was:\n'
                + rows[-1]['answer']+'\nTake a different approach.\n')

    def blockers(self):
        """One job per file which is the first obstacle of its units. A unit which holds back nothing has none."""
        from . import bulk_build
        groups, names = defaultdict(list), spelled(self.corpus)
        for key, row in self.snapshot.builds.items():
            unit = self.snapshot.units[key]
            weight = self.weights.get(unit['record'], 0)
            if row['status'] != 'failed' or unit['origin'] != 'reference' or not weight:
                continue
            found = errors(row['errors'], names)
            if not found:
                continue
            first = found[0][0]
            if self.corpus.text(first) is None:
                first = unit['name'].removeprefix('src/')
            groups[first].append((weight, key))
        jobs = []
        for name, members in groups.items():
            text = self.corpus.text(name)
            if text is None:
                continue
            members.sort(reverse=True)
            stamp = digest([text, 'build', bulk_build.RULE])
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
        text = self._build_prompt(job) if job['kind'] == 'build' else self._match_prompt(job)
        return text+bulk_context.note(text)

    def _build_prompt(self, job):
        from . import bulk_build
        name, names = job['name'], spelled(self.corpus)
        lines, report = [], []
        for key in job['units']:
            found = errors(self.snapshot.builds[key]['errors'], names)
            lines += [_place(self.corpus.text(name), line) for path, line, _ in found if path == name]
            report.append('Compiling '+self.snapshot.units[key]['name'].removeprefix('src/')+':\n'
                          + bulk_build.grouped(found, 14))
        others = []
        for key in job['units'][:2]:
            for path, line, _ in errors(self.snapshot.builds[key]['errors'], names)[:4]:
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
        """Headers with the whole definitions of the macros which the failing lines or the messages name, and of
        the macros these use, the first named first. An error can come from their expansion."""
        from . import bulk_build
        rows = self.corpus.text(name).split('\n')
        named = [rows[n-1] for n in lines if 0 < n <= len(rows)]
        named += [d for key in job['units'] for _, _, d in errors(self.snapshot.builds[key]['errors'])]
        pending = list(dict.fromkeys(m for text in named for m in bulk_build.MACRO.findall(text)))
        defined = defaultdict(list)
        for path in sorted(self.corpus.closure(self.snapshot.units[job['units'][0]]['name'])) if pending else ():
            other = path.removeprefix('src/')
            text = self.corpus.text(other) if path.startswith('src/') and other != name else None
            header = (text or '').split('\n')
            for macro, places in bulk_build.definitions(text or '').items():
                defined[macro] += [(other, header[first-1:last], first, last) for first, last in places]
        found, seen = defaultdict(list), set()
        while pending:
            macro = pending.pop(0)
            if macro in seen:
                continue
            seen.add(macro)
            for other, body, first, last in defined.get(macro, ()):
                found[other].append((first, last))
                pending += bulk_build.MACRO.findall('\n'.join(body))
        return list(found.items())[:2]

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
        held = usage.batch_holds(config)
        recorded = {r['id'] for r in usage.rows(config)}
        for path in base.glob('bulk-*/request.json'):
            if path.parent.name+'/0' in recorded:
                continue
            data = json.loads(path.read_bytes())
            saved = path.parent/'answer.json'
            if 'chat_pending' in data and path.parent.name in held:
                # The open batch still delivers this answer.
                continue
            if 'chat_pending' in data:
                pending, reply = data['chat_pending'], None
                if saved.is_file():
                    answer = json.loads(saved.read_bytes())
                    if answer['receipt'] == pending['receipt']:
                        reply = answer['reply']
                received = reply is not None
                if not received and 'key_name' not in data['runs'][0]:
                    # A command request has no key and no cost. It counts as started on its day.
                    received, reply = True, dict(status='interrupted', tokens=None)
                if not received:
                    # The process ended while the request ran. No other process can own it.
                    lost = dict(status='interrupted', key_name=data['runs'][0]['key_name'], tokens=None, cost=None)
                    reply = usage.at_maximum(config, lost, lost['key_name'], pending.get('hold'))
                if received or reply['cost'] is not None:
                    _settle(config, path.parent, data, reply)
            else:
                usage.record_usage(config, path.parent, data)


def ask(config, tier, text):
    """One accounted request to the first model of the tier that takes one now. Return (answer, None) or (None, reason)."""
    models = config.data['models']
    refused = []
    for name in config.data['tiers'][tier]['models']:
        route = _command if models[name].get('transport', 'http') == 'command' else _http
        answer, reason, final = route(config, tier, name, text)
        if final:
            return answer, reason
        refused.append(reason)
    # A pause and the bound of a day end by themselves, so the round waits for them.
    return None, PAUSED if PAUSED in refused else refused[0]


def _command(config, tier, name, text):
    """The request through the command of a text model: no key and no cost, counted on the day it starts.

    The third value says whether the request is settled. Otherwise the next model of the tier can take it.
    """
    settings = config.data['models'][name]
    workers.resolved(config, name, config.root)
    path = build.tree_path(config.root, JOBS+'/bulk-'+uuid.uuid4().hex)
    with usage.reservation(config, path) as slot:
        with usage.accounting:
            reason = usage.budget_reason(config, name)
            if reason == STOPPED:
                return None, reason, True
            if reason or workers.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
                return None, PAUSED, False
            data = dict(tier=tier, trial=False, runs=[])
            reserve = usage.check_capacity(config, path, data, name, [])
            started = time.time()
            run = dict(model=name, model_value=settings['model'], kind='chat', started=started, day=usage.day(started),
                       status='running', functions=[], exact_functions=0, seconds=0)
            pending = dict(run=0, receipt=uuid.uuid4().hex)
            data.update(chat_pending=pending, runs=[run])
            # Open, the request counts toward the bound of its day. It is recorded once its command starts.
            slot.start(pending, run, reserve)

        def begin():
            atomic_json(path/'request.json', data)

        def save(reply):
            atomic_json(path/'answer.json', dict(receipt=pending['receipt'], reply=reply))
        result, interrupted = chat.command(config, name, SYSTEM+'\n\n'+text, begin=begin, receive=save)
        with usage.accounting:
            if result['status'] == 'budget' and result.get('sends') == 0:
                # No command was started, so nothing was recorded: the model was paused meanwhile, or the work is ending.
                paused = result['reason'] != STOPPED
                return None, PAUSED if paused else STOPPED, not paused
            _settle(config, path, data, result)
        if interrupted:
            raise interrupted
    if result['status'] != 'completed':
        return None, 'response '+result['status'], True
    return result['answer'], None, True


def _http(config, tier, name, text):
    """The request through the HTTP endpoint of a text model, within the spending rules of its key."""
    settings = config.data['models'][name]
    workers.resolved(config, name, config.root)
    path = build.tree_path(config.root, JOBS+'/bulk-'+uuid.uuid4().hex)
    hold = usage.request_bound(settings, http_chat.payload(settings, SYSTEM, text))
    with usage.reservation(config, path) as slot:
        with usage.accounting:
            if reason := usage.budget_reason(config, name, reserve=hold):
                return None, reason, reason == STOPPED
            if workers.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
                return None, PAUSED, False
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
        return '', None, True
    if result.get('status') != 'completed':
        return None, 'response '+str(result.get('status')), True
    return result['answer'], None, True


# --- evaluation --------------------------------------------------------------------------------

def judge(planner, job, changes, area):
    """Return (accepted, explanation) for one reply, tried on the units it is about."""
    snapshot = planner.snapshot
    keys = set(job['units']) if job['kind'] == 'build' else {job['unit']}
    affected, builds, scores = bulk.trial(snapshot, changes, area, keys)
    if job['kind'] == 'build':
        from . import bulk_build
        # The sources which each unit reads with the reply, from the files which the trial wrote.
        files, _ = bulk.overlay(snapshot.corpus, changes, area)
        reads = {key: {n.removeprefix('src/') for n in snapshot.corpus.closure(snapshot.units[key]['name'], files)}
                 for key in affected}
        compiled = bool(affected) and all(builds[key]['status'] == 'ok' for key in affected)
        # A file which does not compile has no exact function to lose, so the gate cannot see deleted code.
        if reason := bulk_build.deletion(changes, snapshot.corpus.text, set().union(*reads.values()),
                                         planner.image if compiled else None):
            return False, reason
        better, notes = 0, []
        for key in affected:
            if builds[key]['status'] == 'ok':
                better += 1
                continue
            # The compiler reports in order: progress means that it got past the old first error.
            reason = bulk_build.progress(snapshot.builds[key]['errors'], builds[key].get('errors'), changes,
                                         snapshot.corpus.text, snapshot.units[key]['name'].removeprefix('src/'),
                                         reads[key], spelled(snapshot.corpus))
            if reason:
                notes.append(reason)
            else:
                better += 1
        return better > 0, f'{better} of {len(affected)} files progressed. '+' | '.join(notes[:6])
    key = job['unit']
    if key not in builds or builds[key]['status'] != 'ok':
        found = errors(builds.get(key, {}).get('errors', ''), spelled(snapshot.corpus))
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


def _targets(job):
    """[(target, stamp)] whose attempts a job consumes."""
    return ([(job['target'], job['stamp'])] if job['kind'] == 'build' else
            [('match:'+r[1], r[5]) for r in job['functions']])


def _current(planner, job):
    """The part of an earlier job which the corpus still contains, or None."""
    snapshot = planner.snapshot
    if job['kind'] == 'build':
        units = [k for k in job['units'] if snapshot.builds.get(k, {}).get('status') == 'failed']
        return dict(job, units=units) if units else None
    known = {r[0] for r in snapshot.scores.get(job['unit'], ())}
    functions = [r for r in job['functions'] if r[1] in known]
    return dict(job, functions=functions) if functions else None


class Round:
    """Answers of one pass. Each one is tried in isolation, then the survivors pass the gate together."""

    def __init__(self, config, planner, before):
        self.config, self.planner, self.before = config, planner, before
        self.lock, self.proposals = threading.Lock(), []
        self.result = dict(status='idle', jobs=0, accepted=0, remaining=0,
                           functions_exact=before['functions_exact'], code_bytes_exact=before['code_bytes_exact'],
                           gained_bytes=0)

    def reject(self, job, detail, answer='', request=None):
        for target, stamp in _targets(job):
            self.planner.note(target, stamp, detail, answer, request=request)

    def evaluate(self, number, job, answer, request=None):
        with self.lock:
            self.result['jobs'] += 1
        changes = parse(answer)
        try:
            good, detail = (judge(self.planner, job, changes, bulk.folder(self.config, f'trial/{number}'))
                            if changes else (False, 'no replacement in the reply' if answer else
                                          'the reply exceeded the output limit, send fewer and smaller blocks'))
        except (ReconError, Unusable) as error:
            if 'build_host' in str(error):
                raise
            good, detail = False, str(error)[:400]
        with self.lock:
            log('Bulk job', job['target'][:90], 'improved' if good else 'rejected', detail[:140], flush=True)
            if good:
                self.proposals.append((job['value'], dict(id=number, changes=changes), job, answer, request))
            else:
                self.reject(job, detail, answer, request)

    def accept(self):
        self.proposals.sort(key=lambda p: -p[0])
        accepted, rejected = bulk.accept(self.planner.snapshot, [p[1] for p in self.proposals])
        for _, item, job, answer, request in self.proposals:
            if item['id'] in rejected:
                self.reject(job, rejected[item['id']], answer, request)
        self.result.update(accepted=len(accepted),
                           status='progress' if accepted else 'measured' if self.result['jobs'] else 'idle')

    def measure(self):
        if self.result['accepted']:
            _, after = bulk.measure(self.config)
            self.result.update(functions_exact=after['functions_exact'], code_bytes_exact=after['code_bytes_exact'],
                               gained_bytes=after['code_bytes_exact']-self.before['code_bytes_exact'])


def _stopped(config):
    """The pause marker or the caller ends the pass."""
    cancelled = getattr(config, 'automatic_cancelled', None)
    return auto_advance._paused(config) or cancelled is not None and cancelled.is_set()


def _conclude(config, result, stop):
    """stop: reasons why requests got no answer."""
    if stop:
        result['reason'] = stop[0]
        if not result['jobs'] and re.search('spending|^the service refuses', stop[0]):
            # Work remains, but the accounting or the service admits no request. Only the operator can change that.
            result['status'] = 'unfunded'
        elif not result['jobs'] and re.match(
                r'model route paused|response (?:limited|failed|timeout)|batch still open', stop[0]):
            # A rate limit ends by itself. Spending limits and cutoffs do not.
            result['status'] = 'waiting'
            for _ in range(30):
                if _stopped(config):
                    break
                time.sleep(2)
    return result


def _pool(config):
    return ThreadPoolExecutor(max(1, min(OPEN_REQUESTS, config.parallel_jobs)))


def _route(config, job):
    return http_batch.route(config.data['models'][config.data['tiers'][job['tier']]['models'][0]])


def _held(config, job):
    """Every entry which a round would use for the tier of the job is paused or at its bound of the day.

    A batch uses the first entry of its tier only.
    """
    names = config.data['tiers'][job['tier']]['models']
    pauses = workers.scheduling(config)['pauses']
    return all(pauses.get(name, {}).get('until', 0) > time.time() or usage.bound_reason(config, name)
               for name in (names[:1] if _route(config, job) else names))


def advance(config):
    """One bounded pass: measure, ask, try every reply in isolation, then gate the survivors together."""
    if (config.root/usage.BATCH).is_file():
        # An earlier pass was interrupted. Its answers come before new requests and need no new reservation.
        return _receive(config)
    snapshot, before = bulk.measure(config)
    planner = Planner(snapshot)
    # Local corrections cost nothing, so they come before any request.
    for step in (bulk_lines, bulk_counters, bulk_context):
        if not auto_advance._paused(config) and step.align(snapshot, planner):
            snapshot, before = bulk.measure(config)
            planner = Planner(snapshot)
    current = Round(config, planner, before)
    result = current.result
    remaining = getattr(config, 'automatic_remaining', None)
    count = remaining() if remaining else 0
    if count < 1 or auto_advance._paused(config):
        return result
    available = planner.select(10**6)
    jobs, examined, route, held = [], 0, None, {}
    for job in available:
        if len(jobs) == count:
            break
        if job['tier'] not in held:
            held[job['tier']] = _held(config, job)
        if held[job['tier']] or jobs and _route(config, job) != route:
            # A held tier would send nothing, so its jobs leave their places to the other tiers. One round is one
            # batch or a set of open connections. Other routes have their own rounds.
            continue
        examined += 1
        job = planner.prune(job)
        if job:
            jobs.append(job)
            if len(jobs) == 1:
                route = _route(config, job)
                count = min(count, BATCH_JOBS if route else OPEN_JOBS)
    result['remaining'] = len(available)-examined
    if not jobs and not any(held.values()):
        return result
    recover(config)
    view = _views(config)
    if not getattr(view, 'automatic_models', None):
        return dict(result, reason='no accounted parallel route')
    if not jobs:
        # Only held tiers have work. A pause and the bound of a day end by themselves.
        return _conclude(config, result, [PAUSED])
    return (_send_batch if route else _ask_all)(view, current, jobs)


def _ask_all(view, current, jobs):
    """One open connection for each job. Every answer is evaluated as soon as it arrives."""
    config, planner, stop = current.config, current.planner, []

    def work(number, job):
        # A paused route sent nothing, so the jobs of other tiers go on. Every other reason ends the round.
        if stop and stop[0] != PAUSED or auto_advance._paused(config):
            view.automatic_cancelled.set()
            return
        try:
            with current.lock:
                text = planner.prompt(job)
            if not config.reserve_automatic_job(dict(bulk=digest(text)), job['target']):
                return
            answer, reason = ask(view, job['tier'], text)
        except (Unusable, UnicodeError, ValueError) as error:
            with current.lock:
                current.reject(job, 'packet: '+str(error)[:200])
            return
        if answer is None:
            with current.lock:
                if reason not in stop:
                    stop.append(reason)
                    stop.sort(key=lambda r: r == PAUSED)
            return
        current.evaluate(number, job, answer)

    with bulk.scoring(config), _pool(config) as pool:
        for future in [pool.submit(work, n, job) for n, job in enumerate(jobs)]:
            future.result()
        current.accept()
        current.measure()
    return _conclude(config, current.result, stop)


def _send_batch(view, current, jobs):
    """One batch for all jobs which the spending limit admits."""
    from . import bulk_batch
    config, items = current.config, []
    for job in jobs:
        if _stopped(config):
            return current.result
        try:
            text = current.planner.prompt(job)
        except (Unusable, UnicodeError, ValueError) as error:
            current.reject(job, 'packet: '+str(error)[:200])
            continue
        items.append(dict(model=config.data['tiers'][job['tier']]['models'][0], system=SYSTEM, text=text,
                          tier=job['tier'], job=job))
    if not items:
        return current.result
    opened, reason = bulk_batch.send(view, items, lambda item: config.reserve_automatic_job(
        dict(bulk=digest(item['text'])), item['job']['target']))
    if not opened:
        return _conclude(config, current.result, [reason] if reason else [])
    return dict(_receive(config), remaining=current.result['remaining'])


def _receive(config):
    """Wait for the open batch and evaluate its answers against the current corpus.

    The record of the batch is removed after the last answer was used. An interruption before that repeats
    only evaluations without a noted outcome.
    """
    from . import bulk_batch
    remote.release(config)
    if reason := bulk_batch.collect(config, lambda: _stopped(config)) or _stopped(config) and 'batch still open':
        return _conclude(config, dict(status='idle', jobs=0, accepted=0, remaining=0, gained_bytes=0), [reason])
    requests = bulk_batch.read(config)['requests']
    snapshot, before = bulk.measure(config)
    planner = Planner(snapshot)
    current = Round(config, planner, before)
    left, invalid, stop = [], [], []

    def work(number, request):
        if _stopped(config):
            left.append(number)
            return
        original, identity = request['job'], request['id']
        reply = bulk_batch.answer(config, request) or dict(status='lost')
        with current.lock:
            if any(row.get('request') == identity for target, _ in _targets(original)
                   for row in planner.history.get(target, [])):
                return
            job = _current(planner, original)
            if reply.get('service_error') == 'invalid_request_error':
                invalid.append(reply['reason'])
                current.result['jobs'] += 1
                current.reject(original, 'the service rejected this request as invalid: '+reply['reason'],
                               request=identity)
                return
            if reply['status'] not in ('completed', 'truncated'):
                if reply.get('cost'):
                    # Paid for and unusable. It consumes an attempt like any other rejected reply.
                    current.reject(original, reply['reason'], request=identity)
                stop.append(f'response failed: {reply["status"]}, {reply.get("reason", "no answer")}')
                return
            if not job:
                current.result['jobs'] += 1
                current.reject(original, 'the source changed before this reply arrived', reply['answer'], identity)
                return
        current.evaluate(number, job, reply['answer'], identity)

    with bulk.scoring(config), _pool(config) as pool:
        for future in [pool.submit(work, n, request) for n, request in enumerate(requests)]:
            future.result()
        if left:
            return dict(current.result, status='waiting', reason='batch still open')
        current.accept()
        bulk_batch.close(config)
        recover(config)
        current.measure()
    if len(invalid) == len(requests) > 1:
        # A fault common to several requests lies in the settings. A single one can have a bad packet.
        return dict(current.result, status='unfunded', reason='the service rejects every request: '+invalid[0])
    return _conclude(config, current.result, stop)
