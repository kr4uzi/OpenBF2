"""Compile the converted reference in bulk and retain every exact function on its own.

One corpus holds three kinds of source: the converted reference with accepted edits, the
landed files under src/ and generated console modules. Each object is scored function by
function with the match judge. A function counts as soon as one object reproduces it; a
complete file is a separate, later result. The ledger is rewritten from measurements only.
"""
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from contextlib import contextmanager
import csv
import io
import json
import multiprocessing
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import threading

from match import ELF, Unusable
from . import build, bulk_convert, bulk_names, remote
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest, file_hash


PROGRAM = 'bf2-linux-ia32'
PROFILE = 'targets/'+PROGRAM+'/bulk.json'
RESULTS = 'results/bulk'
STATE = 'state/bulk'
FIELDS = ('name', 'address', 'size', 'unit', 'source', 'object_sha256')
SUFFIXES = ('.h', '.hpp', '.inl', '.cpp', '.c')
_INCLUDE = re.compile(r'^\s*(?:/\*[^\n]*?\*/\s*)*#\s*include\s*["<]([^">]+)[">]', re.M)
_LANDED = ('Platform/X87Compat.h',)
# Generated modules have their own folder beside src/, because the reference can hold a source of the same name.
MODULES = 'console/'
_MAX_OBJECT = 8 << 20


# Pass results which leave further bulk work for the next pass.
ACTIVE = ('progress', 'measured', 'waiting')
# Bounds the compile time of one gate with many conflicting proposals.
GATE_ATTEMPTS = 24
# Files under src/ and include/ written by bulk_install, with their hashes.
INSTALLED = 'results/bulk/installed.json'


def available(config):
    return (config.root/PROFILE).is_file() and (config.root/'ref/Code/BF2').is_dir()


def profile(config):
    path = build.tree_path(config.root, PROFILE)
    value = json.loads(path.read_bytes())
    if value.get('version') != 1 or value.get('program') != PROGRAM or not value.get('sets') or not value.get('units'):
        raise ReconError('bulk: invalid profile')
    for name, row in value['sets'].items():
        if set(row) != {'kit', 'compiler', 'options', 'includes'}:
            raise ReconError('bulk: invalid option set '+name)
    if any(u['set'] not in value['sets'] or not remote.safe_name(u['source']) for u in value['units'].values()):
        raise ReconError('bulk: invalid unit')
    return value


def folder(config, name=''):
    path = build.tree_path(config.root, STATE+('/'+name if name else ''))
    if path.resolve() != path:
        raise ReconError('bulk: linked state folder')
    return path


def read(path, default=None):
    return json.loads(path.read_bytes()) if path.is_file() else default


# --- edits -------------------------------------------------------------------------------------

def edits(config):
    base = config.root/RESULTS/'edits'
    result = {}
    for path in sorted(base.rglob('*.json')):
        name = path.relative_to(base).as_posix().removesuffix('.json')
        row = json.loads(path.read_bytes())
        if row.get('version') != 1 or not remote.safe_name(name):
            raise ReconError('bulk: invalid edit record '+name)
        result[name] = row['edits']
    return result


def apply(text, changes):
    """Replacements must match exactly once. Return the new text and those that no longer do.

    Without old text the change supplies the whole file.
    """
    stale = []
    for change in changes:
        if change['old'] is None or change['old'] == '' and text is None:
            text = change['new']
        elif text is not None and change['old'] and text.count(change['old']) == 1:
            text = text.replace(change['old'], change['new'])
        else:
            stale.append(change)
    return text, stale


def save_edits(config, accepted):
    """accepted: {source name: [change, ...]}, already verified by the gate."""
    current = edits(config)
    for name, changes in accepted.items():
        atomic_json(config.root/RESULTS/'edits'/(name+'.json'),
                    dict(version=1, edits=current.get(name, [])+changes))


# --- corpus ------------------------------------------------------------------------------------

# The selection of _reference. Another value rebuilds the tree.
_SELECTION = 3
_BRANCH = re.compile(r'[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b(.*)')


def _included(text, macros):
    """The include names of a text which a build with the given macros reads.

    In a chain of alternatives in which a branch tests that one of the macros is defined, the build reads the
    first such branch only. Other conditions are not decided.
    """
    chains, stack, found = [], [], []
    for row in bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]) if m[0][0] == '/' else m[0],
                                     text).split('\n'):
        if m := _BRANCH.match(row):
            if m[1] in ('if', 'ifdef', 'ifndef'):
                stack.append(len(chains))
                chains.append([])
            if m[1] == 'endif':
                stack = stack[:-1]
            elif stack:
                test = re.fullmatch(r'\s*(?:defined\s*\(?\s*)?(\w+)\s*\)?\s*', m[2])
                chains[stack[-1]].append(bool(test and test[1] in macros and m[1] != 'ifndef' and
                                              (m[1] == 'ifdef' or m[2].lstrip().startswith('defined'))))
        elif m := _INCLUDE.match(row):
            found.append((m[1], [(c, len(chains[c])-1) for c in stack]))
    return [name for name, places in found
            if all(True not in chains[c] or chains[c].index(True) == branch for c, branch in places)]


def _macros(value):
    """The macros which the option sets of a profile define. They select the sources of the corpus."""
    return {o[2:].partition('=')[0] for row in value['sets'].values() for o in row['options'] if o.startswith('-D')}


def _reference(config, sources):
    """Read headers, the selected translation units and the sources which they include from the pinned reference."""
    root = config.root/'ref/Code/BF2'
    if not root.is_dir():
        raise ReconError('bulk: missing reference checkout')
    paths = {p.relative_to(root).as_posix(): p for p in root.rglob('*') if p.suffix in SUFFIXES and p.is_file()}
    macros = _macros(profile(config))
    files = {}

    def read(name):
        if name not in files:
            files[name] = paths[name].read_text(encoding='utf-8', errors='replace')
        return files[name]
    seen, pending = set(), [n for n in sorted(sources) if n in paths]
    while pending:
        name = pending.pop()
        if name in seen:
            continue
        seen.add(name)
        # A source can include another source. The include folders of the corpus decide which one.
        for target in _included(read(name), macros):
            for base in (os.path.dirname(name), '', 'External/GameSpy'):
                other = os.path.normpath(os.path.join(base, target))
                if other in paths:
                    pending.append(other)
                    break
    for name in paths:
        if Path(name).suffix not in ('.cpp', '.c'):
            read(name)
    return files


def _objects(program):
    """Unqualified names of the global read-only words of the original."""
    from .bulk_listing import qualified
    result = set()
    for s in program.symtab:
        if (s.kind == 1 and s.binding == 1 and s.size == 4 and s.section and s.name.startswith('_ZN')
                and program.section(s.section).name == '.rodata'):
            result.add(qualified(s.name)[-1])
    return frozenset(result)


def _support(config):
    """Compiler-independent support headers, never part of the reconstruction."""
    base = Path(__file__).with_name('bulk_include')
    files = {'include/'+p.relative_to(base).as_posix(): p for p in base.rglob('*') if p.is_file()}
    external = config.root/'ref/Code/BF2/External'
    for path in (external/'python-embedded/py-src-2.3.4/Include').glob('*.h'):
        files.setdefault('include/python/'+path.name, path)
    files['include/python/pyconfig-host.h'] = external/'python-embedded/linux/pyconfig.h'
    for path in [*(external/'zlib-1.2.3').glob('*.h'), *(external/'zlib-1.2.3/contrib/minizip').glob('*.h')]:
        files.setdefault('include/zlib/'+path.name, path)
    return {name: path for name, path in files.items() if path.is_file()}


class Corpus:
    """The materialized source tree. Overlays try changes without touching it."""

    def __init__(self, config):
        self.config = config
        self.profile = profile(config)
        self.root = folder(config, 'tree')
        self.stale = {}
        self.modules = {}
        self.records = {}
        self.suffixes = {}
        self.printed = {}
        self._closures = {}
        self._hashes = {}
        self._lock = threading.Lock()

    def refresh(self):
        sources = {u['source'] for u in self.profile['units'].values()}
        changes = edits(self.config)
        support = _support(self.config)
        from . import bulk_console, bulk_marks
        image = ELF.read(self.config.original(PROGRAM))
        self.modules = bulk_console.modules(self.config, image,
                                            {k: u['source'] for k, u in self.profile['units'].items()})
        self.records = {build.record_key(s): s.name for s in image.symtab if s.kind == 4}
        self.suffixes = bulk_names.suffixes(image)
        self.printed = {u['source']: self._record(k, u['source']) for k, u in self.profile['units'].items()}
        stamp = digest([MODULES, sorted(self.printed.items()),
                        bulk_convert.version(), self.config.data['reference']['commit'], sorted(sources), changes,
                        sorted(self.modules.items()),
                        [[k, file_hash(p)] for k, p in sorted(support.items())],
                        [file_hash(self.config.root/'src'/n) for n in _LANDED], _SELECTION,
                        sorted(_macros(self.profile))])
        record = folder(self.config)/'tree.json'
        saved = read(record, {})
        if saved.get('stamp') == stamp and (self.root/'src').is_dir():
            self.stale = saved['stale']
            return False
        files = _reference(self.config, sources)
        objects = _objects(image)
        with _processes() as pool:
            text = bulk_convert.tree(files, lambda f, items: pool.map(f, items, chunksize=48), objects)
        for name in _LANDED:
            text[name] = re.sub(r'\A#line 1 [^\n]*\n', '', bulk_marks.strip((self.config.root/'src'/name).read_text()))
        self.stale = {}
        for name, rows in changes.items():
            text[name], stale = apply(text.get(name), rows)
            if stale:
                self.stale[name] = len(stale)
            if text[name] is None:
                del text[name]
        # Assertions print the path of the first line, relative to the source root. A translation unit takes
        # the file name of its record, the spelling of the original build, in the folder of the reference.
        wanted = {'src/'+k: (f'#line 1 "{self.printed.get(k, k)}"\n'+v).encode() for k, v in text.items()}
        wanted.update({MODULES+k: (f'#line 1 "{k}"\n'+v).encode() for k, v in self.modules.values()})
        wanted.update({k: p.read_bytes() for k, p in support.items()})
        present = {p.relative_to(self.root).as_posix() for p in self.root.rglob('*') if p.is_file()}
        for name in present-wanted.keys():
            (self.root/name).unlink()
        for name, data in wanted.items():
            path = self.root/name
            if name not in present or path.read_bytes() != data:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
        atomic_json(record, dict(stamp=stamp, stale=self.stale))
        self._closures.clear()
        self._hashes.clear()
        return True

    def path(self, name, overlay=None):
        return overlay[name] if overlay and name in overlay else self.root/name

    def text(self, name):
        """Editable text of one source, without the added first line."""
        path = self.root/'src'/name
        return path.read_text(encoding='utf-8').partition('\n')[2] if path.is_file() else None

    def _includes(self, name, overlay):
        path = self.path(name, overlay)
        cached = None if overlay and name in overlay else self._closures.get(name)
        if cached is None:
            cached = []
            folders = [os.path.dirname(name), 'src', 'include', 'include/python', 'include/zlib',
                       'src/External/GameSpy']
            listed = {}
            for target in _INCLUDE.findall(path.read_text(encoding='utf-8', errors='replace')):
                for base in folders:
                    other = os.path.normpath(os.path.join(base, target))
                    if not other.startswith('..') and self._holds(other, overlay, listed):
                        cached.append(other)
                        break
            if not (overlay and name in overlay):
                self._closures[name] = cached
        return cached

    def _holds(self, name, overlay, listed):
        """Whether an included name is a file of the tree in exactly this spelling.

        The compiler host tells names apart by case. Where the file system of the tree does not, the
        system header <math.h> would pass for Math/Math.h beside the including file.
        """
        if overlay and name in overlay:
            return overlay[name].is_file()
        if not (self.root/name).is_file():
            return False
        folder = self.root
        for part in PurePosixPath(name).parts:
            if folder not in listed:
                listed[folder] = frozenset(os.listdir(folder))
            if part not in listed[folder]:
                return False
            folder = folder/part
        return True

    def closure(self, name, overlay=None):
        with self._lock:
            seen, pending = {name}, [name]
            while pending:
                for other in self._includes(pending.pop(), overlay):
                    if other not in seen:
                        seen.add(other)
                        pending.append(other)
        return seen

    def hash(self, name, overlay=None):
        if overlay and name in overlay:
            return file_hash(overlay[name])
        value = self._hashes.get(name)
        if value is None:
            value = self._hashes[name] = file_hash(self.root/name)
        return value

    def _record(self, record, name):
        """A source path with the file name of its original record."""
        return str(PurePosixPath(name).with_name(self.records.get(record, PurePosixPath(name).name)))

    def _unit(self, record, name, options, origin):
        """The compiler receives the source under the file name of its original record.

        The file record of an object is the name of its main source, and the original spells some names
        differently. The corpus keeps its own spelling in `name`, because edits use it. A seed repeats the
        original name of the anonymous namespace, which contains the path below src/.
        """
        path = self._record(record, name)
        unit = dict(record=record, name=(MODULES if origin == 'console' else 'src/')+name, path='src/'+path,
                    set=options, origin=origin)
        suffix = self.suffixes.get(bulk_names.label(path))
        return dict(unit, seed=bulk_names.seed(suffix)) if suffix else unit

    def units(self):
        """Every compilable unit, keyed by origin and original file record.

        A record with a generated module keeps its reference source as a unit of its own: the module holds
        the console bindings and the reference holds the other functions of the file.
        """
        result = {}
        for record, (name, _) in self.modules.items():
            result['console:'+record] = self._unit(record, name, 'cpp', 'console')
        for record, row in self.profile['units'].items():
            result['reference:'+record] = self._unit(record, row['source'], row['set'], 'reference')
        live = json.loads(build.description_path(self.config, PROGRAM).read_bytes())['units']
        for record, row in live.items():
            # Files of the corpus itself use its option sets after installation.
            if row['kind'] == 'source' and row.get('option_set') not in self.profile['sets']:
                result['landed:'+record] = dict(record=record, name=row['source'], path=row['source'], set='cpp',
                                                origin='landed')
        return result

    def inputs(self, unit, overlay=None):
        if unit['origin'] == 'landed':
            root = self.config.root
            seen, pending = {unit['name']: root/unit['name']}, [unit['name']]
            while pending:
                name = pending.pop()
                for target in _INCLUDE.findall(seen[name].read_text(encoding='utf-8')):
                    for base in (os.path.dirname(name), 'src', 'include'):
                        other = os.path.normpath(os.path.join(base, target))
                        if other not in seen and not other.startswith('..') and (root/other).is_file():
                            seen[other] = root/other
                            pending.append(other)
                            break
            return seen
        return {name: self.path(name, overlay) for name in self.closure(unit['name'], overlay)}


# --- compile -----------------------------------------------------------------------------------

def compile_unit(corpus, key, unit, overlay=None, area=None):
    """Reuse an object only for identical inputs, options and kit. Failures are cached too."""
    options = corpus.profile['sets'][unit['set']]
    if unit['origin'] == 'reference' and not corpus.path(unit['name'], overlay).is_file():
        return dict(status='absent', folder=None)
    files = corpus.inputs(unit, overlay)
    hashes = {n: file_hash(p) if unit['origin'] != 'reference' else corpus.hash(n, overlay)
              for n, p in files.items()}
    seed = unit.get('seed', '')
    stamp = digest([sorted(hashes.items()), options, unit['path'], remote.pins(corpus.config, options['kit']),
                    *([seed] if seed else [])])
    work = (area or folder(corpus.config, 'objects'))/key.replace(':', '-')
    record = work/'build.json'
    saved = read(record, {})
    if saved.get('stamp') == stamp and (saved['status'] != 'ok' or (work/'unit.o').is_file()):
        return dict(saved, folder=work)
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    response = remote.exchange(corpus.config, options['kit'],
                               dict(action='run', command=build.command(options, unit['path'], seed), sources=True),
                               {'sources/'+(unit['path'] if n == unit['name'] else n): p for n, p in files.items()},
                               work)
    row = dict(stamp=stamp, status='ok' if response['returncode'] == 0 else 'failed')
    if row['status'] == 'failed':
        row['errors'] = (response['stdout']+response['stderr'])[:24000]
    else:
        row['object_sha256'] = file_hash(work/'unit.o')
    atomic_json(record, row)
    return dict(row, folder=work)


def compile_all(corpus, units, overlay=None, area=None):
    width = max(1, getattr(corpus.config, 'compile_workers', 0) or 4)

    def one(item):
        try:
            return compile_unit(corpus, *item, overlay=overlay, area=area)
        except Unusable as error:
            return dict(status='failed', errors=str(error), folder=None)
    with ThreadPoolExecutor(width) as pool:
        return dict(zip(units, pool.map(one, units.items())))


# --- score -------------------------------------------------------------------------------------

# The number stands for the rule of _score: saved scores of another rule, and results derived from them, are not
# reused.
SCORING = 4
_original = _names = _measurement = None


def _functions(image):
    """The sized functions which the program defines. An imported function has no code in it."""
    return [s for s in image.symtab if s.kind == 2 and s.section and s.size]


def _load(path):
    global _original, _names, _measurement
    from match.measurement import Measurement
    _original = ELF.read(path)
    _measurement = Measurement(_original)
    _names = defaultdict(list)
    for s in _functions(_original):
        _names[s.name].append(s)


def _proved(candidate, record):
    """{(name, original address)} of the functions which the unit judge finds exact in one object.

    The function judge compares one function. It leaves a function unverified when every byte agrees and a
    reference leads to something whose identity it cannot establish alone: an uninitialised object, writable
    data without a name, a symbol which its name does not tell apart. The unit judge first pairs the functions
    and the data of the whole object with the original and then compares each function by the same rules.
    Its function rows are the ones which the measurement of installed source counts.
    """
    from match.unit import run_unit
    try:
        _, report, _ = run_unit(_original, candidate, record, _measurement=_measurement)
    except Unusable:
        return set()
    rows = [r.get('function') or {} for r in report['checks']+report['header_copies']]
    return {(r['name'], r['original']['address']) for r in rows if r.get('state') == 'exact' and 'original' in r}


def _score(item):
    path, record, stamp = item
    from match.function import Judge
    target = Path(path).with_name('score.json')
    try:
        candidate = ELF.read(path)
        judge = Judge(_original, candidate, record)
    except (Unusable, ValueError) as error:
        rows = [['', 0, 0, 'unusable: '+str(error)[:120], 0]]
    else:
        rows = []
        for name in sorted({s.name for s in candidate.symtab if s.kind == 2 and s.section and s.name}):
            if name not in _names:
                continue
            row = judge.compare(name)
            original = row.get('original')
            if original:
                rows.append([name, original['address'], row['original_size'], row['state'], row.get('percentage') or 0])
            elif len(_names[name]) == 1:
                rows.append([name, _names[name][0].value, _names[name][0].size, row['state'], 0])
        # A function in which the function judge found no difference is exact if the unit judge proves it
        # against the same original function.
        waiting = [r for r in rows if r[3] == 'unverified']
        proved = _proved(candidate, record) if waiting else ()
        for row in waiting:
            if (row[0], row[1]) in proved:
                row[3:] = 'exact', 100.0
    atomic_json(target, dict(stamp=stamp, rows=rows))
    return rows


_shared = None


@contextmanager
def scoring(config):
    """Keep one bounded judge pool for all trials of a pass."""
    global _shared
    with _processes(config.original(PROGRAM)) as pool:
        _shared = pool
        try:
            yield
        finally:
            _shared = None


@contextmanager
def _processes(original=None):
    """Bounded to leave the computer responsive."""
    count = max(1, min(5, (os.cpu_count() or 2)-2))
    options = dict(initializer=_load, initargs=(str(original),)) if original else {}
    with ProcessPoolExecutor(count, mp_context=multiprocessing.get_context('spawn'), **options) as pool:
        yield pool


def score(corpus, units, builds):
    """Function results for every successful object, reusing scores of identical objects."""
    program = corpus.config.original(PROGRAM)
    pins = [SCORING, file_hash(program), build.judge_hash()]
    result, pending = {}, {}
    for key, row in builds.items():
        if row['status'] != 'ok' or (row['folder']/'unit.o').stat().st_size > _MAX_OBJECT:
            continue
        stamp = digest([pins, row['object_sha256'], units[key]['record']])
        saved = read(row['folder']/'score.json', {})
        if saved.get('stamp') == stamp:
            result[key] = saved['rows']
        else:
            pending[key] = (str(row['folder']/'unit.o'), int(units[key]['record'].split(':')[1]), stamp)
    if pending:
        order = sorted(pending, key=lambda k: -Path(pending[k][0]).stat().st_size)
        items = [pending[k] for k in order]
        if _shared is not None:
            result.update(zip(order, _shared.map(_score, items)))
        else:
            with _processes(program) as pool:
                result.update(zip(order, pool.map(_score, items)))
    return result


def exact(scores):
    """{address: size}. Aliases of one address count once."""
    result = {}
    for rows in scores.values():
        for _, address, size, state, _ in rows:
            if state == 'exact':
                result[address] = max(size, result.get(address, 0))
    return result


# --- ledger ------------------------------------------------------------------------------------

def totals(config):
    """Addresses and bytes of the functions which can be exact. Aliases of one address count once."""
    sizes = {}
    for s in _functions(ELF.read(config.original(PROGRAM))):
        sizes[s.value] = max(s.size, sizes.get(s.value, 0))
    return len(sizes), sum(sizes.values())


def ledger(corpus, units, builds, scores):
    """One row per original address, preferring landed source, then the reference, then generated code."""
    rank = dict(landed=0, reference=1, console=2)
    best = {}
    for key, rows in scores.items():
        unit = units[key]
        for name, address, size, state, _ in rows:
            if state != 'exact':
                continue
            row = (rank[unit['origin']], unit['record'], name, address, size, key)
            if address not in best or row < best[address]:
                best[address] = row
    result = []
    for _, record, name, address, size, key in best.values():
        result.append(dict(name=name, address=f'0x{address:08x}', size=size, unit=record,
                           source=units[key]['origin']+':'+units[key]['name'],
                           object_sha256=builds[key]['object_sha256']))
    return sorted(result, key=lambda r: r['address'])


def publish(corpus, units, builds, scores):
    rows = ledger(corpus, units, builds, scores)
    stream = io.StringIO(newline='')
    writer = csv.DictWriter(stream, FIELDS, lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
    total, size = totals(corpus.config)
    status = Counter((units[k]['origin'], b['status']) for k, b in builds.items())
    seen = {}
    for values in scores.values():
        for _, address, width, state, percentage in values:
            seen[address] = max(seen.get(address, (0, width)), (100 if state == 'exact' else min(percentage, 99.9), width))
    near = [w for p, w in seen.values() if 80 <= p < 100]
    proved = {int(r['address'], 16) for r in rows}
    waiting = {a: w for values in scores.values() for _, a, w, state, percentage in values
               if state == 'unverified' and percentage >= 99.99 and a not in proved}
    summary = dict(version=1, program=PROGRAM, program_sha256=file_hash(corpus.config.original(PROGRAM)),
                   judge_sha256=build.judge_hash(), profile_sha256=digest(corpus.profile),
                   functions_exact=len(rows), functions_total=total,
                   code_bytes_exact=sum(r['size'] for r in rows), code_bytes_total=size,
                   functions_emitted=len(seen), code_bytes_emitted=sum(w for _, w in seen.values()),
                   functions_near=len(near), code_bytes_near=sum(near),
                   functions_equal_unverified=len(waiting), code_bytes_equal_unverified=sum(waiting.values()),
                   by_source={o: dict(functions=sum(r['source'].startswith(o+':') for r in rows),
                                      bytes=sum(r['size'] for r in rows if r['source'].startswith(o+':')))
                              for o in ('landed', 'reference', 'console')},
                   units={o: {s: n for (origin, s), n in sorted(status.items()) if origin == o}
                          for o in ('landed', 'reference', 'console')},
                   stale_edits=corpus.stale)
    atomic_bytes(corpus.config.root/RESULTS/'functions.csv', stream.getvalue().encode())
    atomic_json(corpus.config.root/RESULTS/'summary.json', summary)
    return summary


# --- pass --------------------------------------------------------------------------------------

class Snapshot:
    """One complete measurement of the current corpus."""

    def __init__(self, corpus):
        self.corpus = corpus
        self.units = corpus.units()
        self.builds = compile_all(corpus, self.units)
        self.scores = score(corpus, self.units, self.builds)
        self.exact = exact(self.scores)

    def affected(self, names):
        """Units whose inputs contain any changed or newly created source."""
        names = {'src/'+n for n in names}
        base = {os.path.basename(n) for n in names if not (self.corpus.root/n).exists()}
        result = {}
        for key, unit in self.units.items():
            if unit['origin'] != 'reference' or not (self.corpus.root/unit['name']).is_file():
                continue
            files = self.corpus.closure(unit['name'])
            if names & files or base and any(b in self.builds[key].get('errors', '') for b in base):
                result[key] = unit
        return result


def overlay(corpus, changes, area):
    """Write changed files beside the corpus. Return the map and names whose edits do not apply."""
    result, failed = {}, []
    for name, rows in changes.items():
        if not remote.safe_name(name) or Path(name).suffix not in SUFFIXES or name in _LANDED:
            failed.append(name)
            continue
        text, stale = apply(corpus.text(name), rows)
        if stale or text is None:
            old = stale[0]['old'].strip() if stale else ''
            count = (corpus.text(name) or '').count(stale[0]['old']) if stale else 0
            failed.append(f'{name}: this SEARCH text occurs {count} times: {old[:300]}')
            continue
        path = area/'overlay/src'/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(f'#line 1 "{corpus.printed.get(name, name)}"\n'+text, encoding='utf-8')
        result['src/'+name] = path
    return result, failed


def trial(snapshot, changes, area, units=None, *, keep=False):
    """Compile and score changes in isolation. Return scores and builds of the affected units.

    With keep, objects of an earlier trial with identical inputs are used again.
    """
    stale = area/'overlay' if keep else area
    if stale.exists():
        shutil.rmtree(stale)
    area.mkdir(parents=True, exist_ok=True)
    corpus = snapshot.corpus
    files, failed = overlay(corpus, changes, area)
    if failed:
        raise ReconError('edit does not apply: '+'; '.join(sorted(failed)))
    affected = snapshot.affected(changes)
    if units is not None:
        affected = {k: v for k, v in affected.items() if k in units}
    builds = compile_all(corpus, affected, files, area/'objects')
    return affected, builds, score(corpus, affected, builds)


def lost(snapshot, affected, scores):
    """Exact functions which no unit would reproduce after replacing the affected ones."""
    after = exact({k: v for k, v in snapshot.scores.items() if k not in affected} | scores)
    return {a: s for a, s in snapshot.exact.items() if a not in after}, after


def side_effects(snapshot, affected, scores, missing):
    """Lost functions of files which gain more than they lose.

    The compiler carries its choice of scratch registers from one function to the next, so a correct
    change can disturb a later function. Such a function stays nearly equal.
    """
    close = {}
    for rows in scores.values():
        for _, address, _, _, percentage in rows:
            close[address] = max(percentage, close.get(address, 0))
    result = set()
    for key in affected:
        gone = {r[1]: r[2] for r in snapshot.scores.get(key, ()) if r[3] == 'exact' and r[1] in missing}
        gain = sum(r[2] for r in scores.get(key, ()) if r[3] == 'exact' and r[1] not in snapshot.exact)
        if gone and gain > sum(gone.values()) and all(close.get(a, 0) >= 80 for a in gone):
            result |= gone.keys()
    return result


def _merge(snapshot, items):
    """Stack the edits of several proposals. Return them, the proposals which apply, and the others."""
    merged, texts = defaultdict(list), {}
    applied, conflicts = [], []
    for item in items:
        staged = {}
        for name, rows in item['changes'].items():
            text, stale = apply(texts[name] if name in texts else snapshot.corpus.text(name), rows)
            if stale:
                conflicts.append(item)
                break
            staged[name] = text
        else:
            texts.update(staged)
            applied.append(item)
            for name, rows in item['changes'].items():
                merged[name] += rows
    return merged, applied, conflicts


def accept(snapshot, proposals):
    """Install the proposals which together lose no exact function and break no file.

    Side effects within a file which gains more than it loses are the only exception. A failing group is
    divided until the guilty proposals are alone, within a bounded number of attempts.

    proposals: [{id, changes: {name: [change]}}]. Rejected ids come back with a reason.
    """
    area = folder(snapshot.corpus.config, 'gate')
    rejected, kept, result = {}, [], None
    groups, attempts = [list(proposals)] if proposals else [], 0
    while groups and attempts < GATE_ATTEMPTS:
        merged, applied, conflicts = _merge(snapshot, kept+groups.pop(0))
        for item in conflicts:
            rejected[item['id']] = 'conflicts with another accepted edit'
        fresh = [i for i in applied if i not in kept]
        if not fresh:
            continue
        affected, builds, scores = trial(snapshot, merged, area, keep=attempts > 0)
        attempts += 1
        missing, after = lost(snapshot, affected, scores)
        excused = side_effects(snapshot, affected, scores, missing)
        missing = {a: s for a, s in missing.items() if a not in excused}
        broken = [k for k, b in builds.items() if b['status'] != 'ok' and snapshot.builds[k]['status'] == 'ok']
        if not missing and not broken:
            kept, result = applied, (merged, sum(after.values())-sum(snapshot.exact.values()))
            continue
        guilty = set(broken)
        for key in affected:
            if any(r[3] == 'exact' and r[1] in missing for r in snapshot.scores.get(key, ())):
                guilty.add(key)
        inputs = set()
        for key in guilty:
            inputs |= {n.removeprefix('src/') for n in snapshot.corpus.closure(snapshot.units[key]['name'])}
        blamed = [i for i in fresh if inputs & i['changes'].keys()] or fresh
        clean = [i for i in fresh if i not in blamed]
        if clean:
            groups = [clean, blamed]+groups
        elif len(blamed) > 1:
            half = (len(blamed)+1)//2
            groups = [blamed[:half], blamed[half:]]+groups
        else:
            rejected[blamed[0]['id']] = f'loses {len(missing)} exact functions or breaks {len(broken)} files'
    for item in (i for group in groups for i in group):
        rejected[item['id']] = 'conflicts with other edits, not tried alone'
    if not kept:
        return [], rejected
    save_edits(snapshot.corpus.config, result[0])
    log('Bulk edits accepted', len(kept), 'exact bytes gained', result[1], flush=True)
    return [i['id'] for i in kept], rejected


def measure(config):
    """Refresh the corpus, compile and score what changed, and rewrite the ledger."""
    corpus = Corpus(config)
    corpus.refresh()
    snapshot = Snapshot(corpus)
    summary = publish(corpus, snapshot.units, snapshot.builds, snapshot.scores)
    log('Bulk corpus', summary['functions_exact'], 'functions', summary['code_bytes_exact'], 'bytes exact', flush=True)
    return snapshot, summary
