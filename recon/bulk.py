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
from hashlib import sha256
import io
import json
import multiprocessing
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import threading

from match import ELF, Unusable
from . import build, bulk_convert, bulk_names, bulk_rows, remote
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest, file_hash


PROGRAM = 'bf2-linux-ia32'
PROFILE = 'targets/'+PROGRAM+'/bulk.json'
RESULTS = 'results/bulk'
STATE = 'state/bulk'
FIELDS = ('name', 'address', 'size', 'unit', 'source', 'object_sha256', 'by_string')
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


def resolve(corpus, changes):
    """The blocks of a reply in the form which apply() takes. Only the trial of a reply resolves its blocks.

    A block applies where its search text occurs exactly once. A block of a reply consists of whole lines, so
    three more rules find the place which it means, and nothing else does:
    - A text which occurs several times applies where exactly one of its occurrences begins a line.
    - A text which does not occur applies without the line break at its end, if its last line is not blank and
      also ends the replacement, and the shorter text occurs exactly once, at the start of a line, in a line
      which goes on with more than blanks. The rest of that line stays.
    - A text which still does not occur applies where it occurs exactly once if blanks before the line breaks
      are ignored, in the text and in the file. A request shows such blanks, and a reply rarely repeats them.
    Such a block becomes the change of the text which occurs exactly once there, grown by whole lines, so that
    no stored edit depends on these rules. A block which applies by none of them stays as it is.
    """
    result = {}
    for name, rows in changes.items():
        if not _editable(name):
            # The trial refuses the file.
            result[name] = rows
            continue
        text, result[name] = corpus.text(name), []
        for change in rows:
            if text is not None and change['old'] and text.count(change['old']) != 1:
                found = _place(text, change['old'], change['new'])
                if found:
                    change = dict(change, **_exact(text, *found))
            result[name].append(change)
            text = apply(text, [change])[0]
    return result


def _starts(text, old):
    """Offsets of every occurrence of old, also of those which overlap, and of these the ones which begin a line."""
    starts = [m.start() for m in re.finditer('(?='+re.escape(old)+')', text)]
    return starts, [n for n in starts if n == 0 or text[n-1] == '\n']


def _place(text, old, new):
    """(start, end, replacement) of a block whose text does not occur exactly once, by the rules of resolve(), or
    None."""
    starts, lines = _starts(text, old)
    if starts:
        return (lines[0], lines[0]+len(old), new) if len(lines) == 1 else None
    last = old[:-1].rpartition('\n')[2]
    if old.endswith('\n') and new.endswith('\n') and last.strip() and new[:-1].rpartition('\n')[2] == last:
        starts, lines = _starts(text, old[:-1])
        # A rest of blanks only would make the rule one which ignores white space.
        if len(starts) == 1 and lines and text[starts[0]+len(old)-1:].partition('\n')[0].strip():
            return starts[0], starts[0]+len(old)-1, new[:-1]
    if '\n' in old and old.strip():
        # Blanks before a line break are invisible in a request. Indentation and blanks inside a line count.
        loose = '[ \\t]*\\n'.join(re.escape(line.rstrip(' \t')) for line in old.split('\n'))
        starts = [m.start() for m in re.finditer('(?='+loose+')', text)]
        if len(starts) == 1:
            return starts[0], re.compile(loose).match(text, starts[0]).end(), new
    return None


def _exact(text, start, end, new):
    """{old, new} which replaces text[start:end] by new, the old text grown by the lines before it, or at the start
    of the file by those after it, until it occurs exactly once."""
    first, last = start, end
    while text.count(text[first:last]) != 1:
        if first:
            first = text.rfind('\n', 0, first-1)+1
        else:
            last = text.find('\n', last)+1 or len(text)
    return dict(old=text[first:last], new=text[first:start]+new+text[end:last])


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

    def _stamp(self, image, sources, changes, support):
        """The stamp of the tree. It sets the record names which the tree and its units take and the kept
        placements of joined sources, and adds those sources to `sources`."""
        from . import bulk_join
        self.records = {build.record_key(s): s.name for s in image.symtab if s.kind == 4}
        self.suffixes = bulk_names.suffixes(image)
        self.printed = {u['source']: self._record(k, u['source']) for k, u in self.profile['units'].items()}
        # Sources placed into the object of their original record enter like listed ones.
        joined = bulk_join.prepare(self)
        sources |= bulk_join.sources(joined)
        return digest([MODULES, sorted(self.printed.items()),
                       bulk_convert.version(), self.config.data['reference']['commit'], sorted(sources), changes,
                       sorted(self.modules.items()),
                       [[k, file_hash(p)] for k, p in sorted(support.items())],
                       [file_hash(self.config.root/'src'/n) for n in _LANDED], _SELECTION,
                       sorted(_macros(self.profile)), *([joined] if joined else [])])

    def current(self):
        """True if the tree on disk is the one which refresh would write. Nothing is generated or written.

        Generated modules which are not current leave the tree stale. The saved ones then name the units.
        """
        from . import bulk_console
        image = ELF.read(self.config.original(PROGRAM))
        self.modules = bulk_console.modules(self.config, image,
                                            {k: u['source'] for k, u in self.profile['units'].items()}, cached=True)
        fresh = self.modules is not None
        if not fresh:
            saved = read(folder(self.config)/'console.json', {})
            self.modules = {k: tuple(v) for k, v in saved.get('modules', {}).items()}
        stamp = self._stamp(image, {u['source'] for u in self.profile['units'].values()}, edits(self.config),
                            _support(self.config))
        saved = read(folder(self.config)/'tree.json', {})
        if fresh and saved.get('stamp') == stamp and (self.root/'src').is_dir():
            self.stale = saved['stale']
            return True
        return False

    def refresh(self):
        sources = {u['source'] for u in self.profile['units'].values()}
        changes = edits(self.config)
        support = _support(self.config)
        from . import bulk_console, bulk_join, bulk_marks
        image = ELF.read(self.config.original(PROGRAM))
        self.modules = bulk_console.modules(self.config, image,
                                            {k: u['source'] for k, u in self.profile['units'].items()})
        stamp = self._stamp(image, sources, changes, support)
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
        text.update(bulk_join.mains(self, text))
        # Assertions print the path of the first line, relative to the source root. A translation unit takes
        # the file name of its record, the spelling of the original build, in the folder of the reference.
        wanted = {'src/'+k: bulk_join.framed(self, k, v).encode() for k, v in text.items()}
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
        """Editable text of one source, without the added first line and the lines of joined sources."""
        from . import bulk_join
        path = self.root/'src'/name
        return bulk_join.editable(self, name, path.read_text(encoding='utf-8')) if path.is_file() else None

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
                    # An absolute name is a file of the machine, never one of the tree.
                    if not other.startswith('..') and not os.path.isabs(other) and self._holds(other, overlay, listed):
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
        from . import bulk_join
        result.update(bulk_join.units(self))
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

def compile_unit(corpus, key, unit, overlay=None, area=None, cached=False):
    """Reuse an object only for identical inputs, options and kit. Failures are cached too.

    cached: compile nothing. A unit without a saved result of its current inputs is stale.
    """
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
    if cached:
        return dict(status='stale', folder=None)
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
# reused. The stamp of a score also holds the hash of the code which builds the rows.
SCORING = 4
_functions = bulk_rows.functions


def rows_hash():
    return file_hash(bulk_rows.__file__)


def _save(path, stamp, rows, host=None):
    """host: the code between a judge host and this score (judge_hosts.transport), for rows of a host."""
    atomic_json(Path(path).with_name('score.json'), dict(stamp=stamp, rows=rows, **({} if host is None else
                                                                                    dict(host=host))))


def _rows(item):
    """The rows of an item, without saving them."""
    path, record, _ = item
    return bulk_rows.rows(path, record)


def _score(item):
    path, record, stamp = item
    rows = bulk_rows.rows(path, record)
    _save(path, stamp, rows)
    return rows


_shared = None


@contextmanager
def scoring(config):
    """Keep one bounded judge pool, and the connections to judge hosts, for all trials of a pass."""
    global _shared
    with _judges(config, config.original(PROGRAM)) as pool:
        _shared = pool
        try:
            yield
        finally:
            _shared = None


def map_locally(function, items):
    """[function(item) for each item] in the local judge processes which scoring() shares, never on a judge host.

    For work of another kind than the rows of an object, such as the unit judge on the objects of a trial: a
    dispatcher takes every item of its map for an object to score, may send it to a host and saves its rows,
    so such work goes to the local pool of the dispatcher. The processes hold the original and its measurement
    where bulk_rows.load puts them. The caller holds scoring(config).
    """
    from .judge_hosts import Dispatcher
    if _shared is None:
        raise RuntimeError('map_locally needs the judge processes of scoring(config)')
    pool = _shared.pool if isinstance(_shared, Dispatcher) else _shared
    return list(pool.map(function, items))


def _count():
    return max(1, min(5, (os.cpu_count() or 2)-2))


@contextmanager
def _processes(original=None):
    """Bounded to leave the computer responsive."""
    options = dict(initializer=bulk_rows.load, initargs=(str(original),)) if original else {}
    with ProcessPoolExecutor(_count(), mp_context=multiprocessing.get_context('spawn'), **options) as pool:
        yield pool


@contextmanager
def _judges(config, original):
    """The local judge processes. With configured judge hosts, a dispatcher which also uses the hosts."""
    from . import judge_hosts
    with _processes(original) as pool:
        if judge_hosts.settings(config) is None:
            yield pool
            return
        try:
            with judge_hosts.Dispatcher(config, original, pool, _count(), _save, rows=_rows) as dispatcher:
                yield dispatcher
        finally:
            # A late copy which still runs is not waited for.
            judge_hosts.stop_pool(pool)


def score(corpus, units, builds, cached=False):
    """Function results for every successful object, reusing scores of identical objects.

    cached: judge nothing. Only saved scores of the current rule, program and judge are returned.
    """
    from .judge_hosts import transport
    program = corpus.config.original(PROGRAM)
    pins = [SCORING, file_hash(program), build.judge_hash(), rows_hash()]
    host = transport()
    result, pending = {}, {}
    for key, row in builds.items():
        if row['status'] != 'ok' or (row['folder']/'unit.o').stat().st_size > _MAX_OBJECT:
            continue
        stamp = digest([pins, row['object_sha256'], units[key]['record']])
        saved = read(row['folder']/'score.json', {})
        # Rows of a judge host count only with the code which carried them.
        if saved.get('stamp') == stamp and saved.get('host', host) == host:
            result[key] = saved['rows']
        else:
            pending[key] = (str(row['folder']/'unit.o'), int(units[key]['record'].split(':')[1]), stamp)
    if pending and not cached:
        order = sorted(pending, key=lambda k: -Path(pending[k][0]).stat().st_size)
        items = [pending[k] for k in order]
        if _shared is not None:
            result.update(zip(order, _shared.map(_score, items)))
        else:
            with _judges(corpus.config, program) as pool:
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


def by_string(config, units, builds, rows):
    """Fill by_string of the ledger rows which are exact only because the judge pairs numbered strings by their
    bytes (match.function.same_strings): the strings, separated by spaces. Other rows stay without it."""
    from match.function import Judge
    original, wanted = None, {}
    for row in rows:
        wanted.setdefault((row['source'].split(':')[0], row['unit'], row['object_sha256']), []).append(row)
    for key, build_row in builds.items():
        mine = wanted.get((units[key]['origin'], units[key]['record'], build_row.get('object_sha256')))
        data = (build_row['folder']/'unit.o').read_bytes() if mine else b''
        if b'__PRETTY_FUNCTION__.' not in data:
            continue
        original = original or ELF.read(config.original(PROGRAM))
        judge = Judge(original, ELF(data), int(units[key]['record'].split(':')[1]))
        for row in mine:
            strings = [s['string'] for s in judge.compare(row['name']).get('by_string', ())]
            if strings:
                row['by_string'] = ' '.join(strings)


def publish(corpus, units, builds, scores):
    rows = ledger(corpus, units, builds, scores)
    by_string(corpus.config, units, builds, rows)
    marked = [r['size'] for r in rows if r.get('by_string')]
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
                   functions_exact_by_string=len(marked), code_bytes_exact_by_string=sum(marked),
                   functions_emitted=len(seen), code_bytes_emitted=sum(w for _, w in seen.values()),
                   functions_near=len(near), code_bytes_near=sum(near),
                   functions_equal_unverified=len(waiting), code_bytes_equal_unverified=sum(waiting.values()),
                   by_source={o: dict(functions=sum(r['source'].startswith(o+':') for r in rows),
                                      bytes=sum(r['size'] for r in rows if r['source'].startswith(o+':')))
                              for o in ('landed', 'reference', 'console')},
                   units={o: {s: n for (origin, s), n in sorted(status.items()) if origin == o}
                          for o in ('landed', 'reference', 'console')},
                   stale_edits=corpus.stale)
    data = stream.getvalue().encode()
    if observe := getattr(corpus.config, 'bulk_outputs', None):
        observe({RESULTS+'/functions.csv': sha256(data).hexdigest(), RESULTS+'/summary.json': digest(summary)})
    atomic_bytes(corpus.config.root/RESULTS/'functions.csv', data)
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
    """Write changed files beside the corpus. Return the map, and the names which it refuses and the files whose
    edits do not apply, each with the reason of its first block which does not."""
    from . import bulk_join
    result, failed = {}, []
    for name, rows in changes.items():
        if not _editable(name):
            failed.append(name)
            continue
        text, stale = apply(corpus.text(name), rows)
        if stale or text is None:
            failed.append(name+': '+_reason(corpus.text(name), rows, stale))
            continue
        path = area/'overlay/src'/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(bulk_join.framed(corpus, name, text), encoding='utf-8')
        result['src/'+name] = path
    return result, failed


def _editable(name):
    """Names which the trial can overlay."""
    return remote.safe_name(name) and Path(name).suffix in SUFFIXES and name not in _LANDED


def _reason(text, rows, stale):
    """Why the first block in stale does not apply to the text which the blocks before it leave."""
    number = next(n for n, change in enumerate(rows) if change is stale[0]) if stale else len(rows)
    before = apply(text, rows[:number])[0]
    if before is None:
        return 'the sources of the tree have no file of this name'
    old = stale[0]['old']
    if not old:
        return 'an empty SEARCH text only creates a file, and this file exists'
    count = before.count(old)
    after = ' after the blocks before it' if text is None or count != text.count(old) else ''
    return f'this SEARCH text occurs {count} times{after}: {old.strip()[:300]}'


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


# A rise of the summed match by this many bytes or less is none, as in the judgement of a worker's reply.
RISE = .5


def refusal(snapshot, affected, builds, scores, base=None):
    """Why a trial fails the strict rule, or None. base: scores to compare with, by default the snapshot's.

    The trial must lose no exact function in any unit, break no file which compiled, and gain: the exact bytes
    rise, or they stay and the summed match of the functions which the affected units emitted before rises: the
    sum of each function's size times its equal share. A function which a unit no longer emits counts as nothing,
    and one which it emits only now adds nothing.
    """
    base = snapshot.scores if base is None else base
    missing = {}
    for key in affected:
        kept = {r[1] for r in scores.get(key, ()) if r[3] == 'exact'}
        missing |= {r[1]: r[0] for r in base.get(key, ()) if r[3] == 'exact' and r[1] not in kept}
    broken = [k for k, b in builds.items() if b['status'] != 'ok' and snapshot.builds[k]['status'] == 'ok']
    if missing or broken:
        first = f', the first {missing[min(missing)]},' if missing else ''
        return f'loses {len(missing)} exact functions{first} or breaks {len(broken)} files'
    before = exact(base)
    after = exact({k: v for k, v in base.items() if k not in affected} | scores)
    if sum(after.values()) > sum(before.values()):
        return None
    rise = 0
    for key in affected:
        now = {(r[0], r[1]): r[4] for r in scores.get(key, ())}
        rise += sum(r[2]*(now.get((r[0], r[1]), 0)-r[4])/100 for r in base.get(key, ()))
    return None if rise > RISE else 'loses nothing and gains nothing'


def accept(snapshot, proposals, *, strict=False):
    """Install the proposals which together lose no exact function and break no file.

    Side effects within a file which gains more than it loses are the only exception. A failing group is
    divided until the guilty proposals are alone, within a bounded number of attempts.

    With strict there is no exception, and each proposal is tried alone after those kept before it. It is kept
    only if refusal() finds a gain over the state of the proposals kept before it. Strict trials use again the
    objects of earlier trials in the gate's area with identical inputs.

    proposals: [{id, changes: {name: [change]}}]. Rejected ids come back with a reason.
    """
    area = folder(snapshot.corpus.config, 'gate')
    rejected, kept, result, current = {}, [], None, snapshot.scores
    groups, attempts = ([[p] for p in proposals] if strict else [list(proposals)]) if proposals else [], 0
    while groups and attempts < GATE_ATTEMPTS:
        merged, applied, conflicts = _merge(snapshot, kept+groups.pop(0))
        for item in conflicts:
            rejected[item['id']] = 'conflicts with another accepted edit'
        fresh = [i for i in applied if i not in kept]
        if not fresh:
            continue
        affected, builds, scores = trial(snapshot, merged, area, keep=strict or attempts > 0)
        attempts += 1
        missing, after = lost(snapshot, affected, scores)
        excused = set() if strict else side_effects(snapshot, affected, scores, missing)
        missing = {a: s for a, s in missing.items() if a not in excused}
        broken = [k for k, b in builds.items() if b['status'] != 'ok' and snapshot.builds[k]['status'] == 'ok']
        reason = refusal(snapshot, affected, builds, scores, current) if strict else None
        if not missing and not broken and not reason:
            kept, result = applied, (merged, sum(after.values())-sum(snapshot.exact.values()))
            if strict:
                current = {k: v for k, v in snapshot.scores.items() if k not in affected} | scores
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
            rejected[blamed[0]['id']] = reason or f'loses {len(missing)} exact functions or breaks {len(broken)} files'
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
