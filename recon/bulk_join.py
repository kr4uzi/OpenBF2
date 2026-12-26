"""Place reference sources which no unit lists into the objects where the original holds their functions.

Some reference sources hold the code of an original file record without being listed by any unit. A
candidate is one such source and the record whose functions it defines. The record follows from the
original alone: the addresses of the functions which the source's own object defines, the layout's
attribution of those addresses and the names which the static initialisation functions of the records carry.
A kept placement is recorded in results/bulk/joined.json, from which the tree is rebuilt:

- A: the record has a reference unit. Its main text includes the source by one marked line, before or
  after the text, on the side where the original holds all of the source's functions.
- B: the record has no unit and the source carries the record's file name. The source becomes the unit.
- C: the record has no unit and several sources, or one of another name. A generated main source of the
  record's name holds only their marked include lines, in address order.

A placement stays only if both the corpus and the unit judge's view of the record's object gain exact
bytes, neither loses an exact function, and the unit judge accepts every function of the source in the record.
"""
from collections import Counter, defaultdict
from contextlib import nullcontext
import copy
from functools import cached_property
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import time

from match import ELF, Unusable
from . import bulk, bulk_convert, bulk_rows, remote
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest


RECORD = 'results/bulk/joined.json'
MARK = '/* RECON: second source of this file record */'
KINDS = ('A', 'B', 'C')
# The unit of a generated main source of kind C: the corpus compiles and measures it, and an installation leaves it
# out while this is False.
INSTALL_GENERATED = False
PLACES = ('before', 'after')
# A layout row with one of these bases names the file record of its symbol.
ESTABLISHED = ('record', 'anchored', 'bounded')
# One candidate takes one compilation of the unit of its record, its scoring and two runs of the unit judge:
# 2 to 72 seconds with two compile workers, 7 to 20 on average. Twelve keep the step within a quarter of an hour.
BOUND = 12
# A source compiles alone in 0.34 seconds on average with two compile workers. 400 sources take about two
# minutes and a quarter, so that a first census on a new checkout spreads over five passes.
CENSUS = 400
# Local names with a number are made by the compiler. Their numbers differ between objects.
_NUMBERED = re.compile(r'\.\d+$')
_INIT = '_GLOBAL__I_'
# Functions which the compiler makes for a file as a whole.
_MADE = re.compile(r'_GLOBAL__|__tcf_|_Z41__static_initialization_and_destruction_0')


# --- record ------------------------------------------------------------------------------------

def read(config):
    """{file record: {kind, sources: [{source, place, address}], main for kind C}} of the kept placements.

    The address is the lowest one of the source's functions in the record, 0 where the original holds none of
    them by name.
    """
    value = bulk.read(config.root/RECORD, {})
    if not value:
        return {}
    if value.get('version') != 1:
        raise ReconError('bulk: invalid joined record')
    for record, row in value['records'].items():
        places = dict(A=PLACES, B=('main',), C=('after',)).get(row.get('kind'), ())
        if (not row.get('sources') or any(not remote.safe_name(s['source']) or s['place'] not in places
                                          for s in row['sources'])
                or (row['kind'] == 'C') != remote.safe_name(row.get('main')) or row['kind'] == 'B' and len(row['sources']) != 1):
            raise ReconError('bulk: invalid joined record '+record)
    return value['records']


def save(config, records):
    """Sorted by record, sources in address order."""
    atomic_json(config.root/RECORD, dict(version=1, records={
        k: dict(v, sources=_ordered(v)) for k, v in sorted(records.items())}))


def _ordered(row):
    return sorted(row['sources'], key=lambda s: (s['address'], s['source']))


def sources(records):
    return {s['source'] for row in records.values() for s in row['sources']}


def main(row):
    """The main source of a record without a reference unit: the source itself or the generated one."""
    return row['main'] if row['kind'] == 'C' else row['sources'][0]['source']


def frames(corpus):
    """{main source: (lines before, lines after)} generated around its text.

    A line before the main text stands in front of its first line, so that no line of the main text moves.
    """
    result = {}
    for record, row in getattr(corpus, 'joined', {}).items():
        if row['kind'] == 'B':
            continue
        names = _ordered(row)
        before = [s['source'] for s in names if s['place'] == 'before']
        after = [s['source'] for s in names if s['place'] == 'after']
        result[corpus.profile['units'][record]['source'] if row['kind'] == 'A' else main(row)] = (
            ''.join(f'{MARK} #include "{n}"\n' for n in before),
            ''.join(f'\n{MARK} #include "{n}"' for n in after)+('\n' if after else ''))
    return result


def framed(corpus, name, text):
    """The tree file of one source: its generated lines around its text."""
    before, after = frames(corpus).get(name, ('', ''))
    return before+f'#line 1 "{corpus.printed.get(name, name)}"\n'+text+after


def editable(corpus, name, data):
    """The text of one tree file without its generated lines."""
    before, after = frames(corpus).get(name, ('', ''))
    return data.removeprefix(before).partition('\n')[2].removesuffix(after)


def prepare(corpus):
    """Read the kept placements into a corpus before its tree is written. Return those which it takes."""
    return settle(corpus, read(corpus.config))


def settle(corpus, records):
    """Give a corpus the placements which fit it and return them. A joined source prints the path of its
    record, because the original holds its functions in that file.

    A record which since its placement has a console module, a unit of another kind or a listed source is left
    out of the tree with its reason in `corpus.left`. The next pass of the step removes it from the record.
    """
    listed = {u['source'] for u in corpus.profile['units'].values()}
    corpus.joined, corpus.left = {}, {}
    for record, row in records.items():
        names = [s['source'] for s in row['sources']]
        if record not in corpus.records:
            why = 'no file record of this key'
        elif record in corpus.modules:
            why = 'a console module'
        elif (row['kind'] == 'A') != (record in corpus.profile['units']):
            why = 'a unit of another kind'
        elif listed & {*names, main(row)}:
            why = 'a listed source'
        elif row['kind'] == 'C' and PurePosixPath(main(row)).name != corpus.records[record]:
            why = 'a generated main source of another name'
        else:
            if row['kind'] == 'A':
                printed = corpus.printed[corpus.profile['units'][record]['source']]
            else:
                printed = corpus.printed[main(row)] = corpus._record(record, main(row))
            corpus.printed.update(dict.fromkeys(names, printed))
            corpus.joined[record] = row
            continue
        corpus.left[record] = why
        log('Bulk join left out', record, why, flush=True)
    return corpus.joined


def mains(corpus, texts):
    """{name: ''} of the generated main sources, which have no text of their own.

    A name which equals or differs only in case from another file of the tree is refused. The build host
    tells such names apart, the file system of the tree may not.
    """
    result = {main(row): '' for row in getattr(corpus, 'joined', {}).values() if row['kind'] == 'C'}
    if clash := conflicts(result, texts):
        raise ReconError('bulk: generated source collides with '+clash[0])
    return result


def conflicts(names, others):
    """Names which equal another name, or differ from it only in case."""
    folded = defaultdict(set)
    for name in others:
        folded[name.casefold()].add(name)
    return sorted(n for n in names if folded[n.casefold()])


def withheld(corpus):
    """Keys of the units which an installation leaves out: those of generated main sources, unless
    INSTALL_GENERATED lets them in."""
    if INSTALL_GENERATED:
        return set()
    return {'reference:'+record for record, row in getattr(corpus, 'joined', {}).items() if row['kind'] == 'C'}


def units(corpus):
    """The units of the records which joined sources give a unit: kinds B and C."""
    result = {}
    for record, row in getattr(corpus, 'joined', {}).items():
        if row['kind'] != 'A':
            result['reference:'+record] = corpus._unit(record, main(row), _set(main(row)), 'reference')
    return result


def _set(name):
    return 'c' if name.endswith('.c') else 'cpp'


# --- census ------------------------------------------------------------------------------------

def _paths(config):
    """{name: path} of the sources and headers of the reference."""
    root = config.root/'ref/Code/BF2'
    return {p.relative_to(root).as_posix(): p for p in root.rglob('*') if p.suffix in bulk.SUFFIXES and p.is_file()}


def unlisted(config, profile, records):
    """{source: text} of the reference sources which no unit lists and no file of the tree includes.

    The tree holds every header and the listed and joined sources. An include line names a file beside the
    including one or below the root of the reference, as the include folders of the corpus do.
    """
    paths = _paths(config)
    taken = {u['source'] for u in profile['units'].values()} | sources(records)
    included = set()
    for name in paths:
        if Path(name).suffix in ('.cpp', '.c') and name not in taken:
            continue
        for target in bulk._INCLUDE.findall(paths[name].read_text(encoding='utf-8', errors='replace')):
            for base in (os.path.dirname(name), '', 'External/GameSpy'):
                other = os.path.normpath(os.path.join(base, target))
                if other in paths:
                    included.add(other)
                    break
    return {n: paths[n].read_text(encoding='utf-8', errors='replace') for n in sorted(paths)
            if Path(n).suffix in ('.cpp', '.c') and n not in taken and n not in included}


def convert(config, texts):
    """{source: converted text, or None where the rules fail}, with the enumerations of every header."""
    root = config.root/'ref/Code/BF2'
    headers = {p.relative_to(root).as_posix(): p.read_text(encoding='utf-8', errors='replace')
               for p in root.rglob('*.h') if p.is_file()}
    enums = frozenset(bulk_convert.definitions(headers))
    changes = bulk.edits(config)
    result = {}
    for name, text in texts.items():
        try:
            converted = bulk_convert._one((name, text, enums, ()))[1]
        except (RecursionError, ValueError, IndexError):
            result[name] = None
            continue
        result[name] = bulk.apply(converted, changes.get(name, []))[0]
    return result


def compile_alone(corpus, converted, area):
    """Compile every converted source on its own under its own name. Return {source: build row}."""
    overlay = {}
    for name, text in converted.items():
        if text is None:
            continue
        path, data = area/'tree'/name, f'#line 1 "{name}"\n'+text
        if not path.is_file() or path.read_text(encoding='utf-8') != data:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(data, encoding='utf-8')
        overlay['src/'+name] = path
    units = {n: corpus._unit('', n, _set(n), 'reference') for n in converted if 'src/'+n in overlay}
    return bulk.compile_all(corpus, units, overlay, area/'objects')


def error_kind(text):
    """The first compiler error without its names."""
    from .bulk_work import errors
    found = errors(text)
    if not found:
        return ((text or '').strip().split('\n') or [''])[0][:80] or 'no message'
    detail = found[0][2]
    if 'No such file' in detail:
        return 'missing file'
    return re.sub(r"`[^']*'", "`...'", detail)[:80]


class Original:
    """The original's functions, their layout rows, the file scopes of its local names and the names which the
    static initialisation function of each record carries."""

    def __init__(self, image):
        from match.layout import derive
        rows, units, _ = derive(image)
        self.image = image
        self.rows = {(r['symbol_table'], r['symbol_index']): r for r in rows}
        self.names = {f"{u['table']}:{u['index']}": u['file'] for u in units}
        self._index(image.symtab)

    def _index(self, symbols):
        self.functions, self.objects, self.at = defaultdict(list), defaultdict(list), defaultdict(list)
        self.public, self.carried = defaultdict(list), defaultdict(list)
        for s in symbols:
            if s.kind == 2 and s.section and s.size:
                self.functions[s.name].append(s)
                self.at[s.value].append(s)
                if s.binding == 0 and s.name.startswith(_INIT) and s.scope is not None:
                    self.carried[s.name[len(_INIT):]].append(s.scope)
            elif s.kind == 1 and s.section and s.binding == 0 and s.scope is not None:
                self.objects[s.name].append(s)
            if s.kind in (1, 2) and s.binding in (1, 2) and s.section and s.section != 0xfff1:
                self.public[s.name, s.kind].append(s)

    @cached_property
    def ownership(self):
        """The unit judge's evidence of ownership, without the sections which one object makes for the linker."""
        from match.ownership import Ownership
        return Ownership(self.image)

    def owner(self, symbol):
        """(record or None, basis, candidate records) of one original function."""
        row = self.rows[(symbol.table, symbol.index)]
        if row['unit_basis'] in ESTABLISHED and row['unit_index'] != '':
            return f"{row['unit_table']}:{row['unit_index']}", row['unit_basis'], []
        return None, row['unit_basis'], [f"{c['table']}:{c['index']}" for c in json.loads(row['unit_candidates'] or '[]')]

    def held(self, name, binding):
        """The one original function of this name: a global or weak one for a global or weak name, a local
        one of a single file scope for a local name. None if there is none or several."""
        found = [p for p in self.functions.get(name, ()) if (p.binding == 0) == (binding == 0)]
        if binding == 0 and len({p.scope for p in found}) == 1 and found[0].scope is not None:
            return found[0]
        return found[0] if binding and len(found) == 1 else None

    def unique(self, name, kind):
        """The one global or weak function or object of the original which the unit judge pairs with a global
        definition of this name and kind, or None."""
        found = self.public.get((name, kind), ())
        return found[0] if len(found) == 1 else None

    def evidence(self, symbols):
        """Rows of evidence for the record of an object. symbols: [(name, binding, kind, size)].

        A weak function is emitted by every file which uses it and says nothing about the file. A global
        function names the record of its layout row. A local function or object names the file scope of the
        original which holds a symbol of its name, where only one does. A global name names the record whose
        static initialisation function carries it: the compiler names that function after the first global
        definition of the file.
        """
        result = []
        for name, binding, kind, _ in symbols:
            if binding == 1 and len(set(self.carried.get(name, ()))) == 1:
                scope = self.carried[name][0]
                result.append(dict(name=_INIT+name, binding='initialisation', address=None, size=0,
                                   record=f'{scope[0]}:{scope[1]}', basis='record', candidates=[]))
            if binding == 2 or binding == 0 and _NUMBERED.search(name):
                continue
            if kind == 2:
                p = self.held(name, binding)
                if p is None or p.binding == 2:
                    continue
                record, basis, candidates = (self.owner(p) if binding else
                                             (f'{p.scope[0]}:{p.scope[1]}', 'record', []))
                result.append(dict(name=name, binding='global' if binding else 'local', address=p.value,
                                   size=p.size, record=record, basis=basis, candidates=candidates))
            elif binding == 0:
                scopes = {p.scope for p in self.objects.get(name, ())}
                if len(scopes) == 1:
                    scope = scopes.pop()
                    result.append(dict(name=name, binding='object', address=None, size=0,
                                       record=f'{scope[0]}:{scope[1]}', basis='record', candidates=[]))
        return result


def classify(rows):
    """(class, record, {record: bytes}) of one source from its rows of evidence.

    The source is certain for a record if every row which names a record names that one and every row of a
    function between records lists it among its candidates. A source whose rows name no record but whose
    candidates leave one adjoins it; the addresses do not tell it from a source split around that record.
    """
    owners = Counter()
    for row in rows:
        if row['record']:
            owners[row['record']] += row['size']
    open_ = [set(row['candidates']) for row in rows if not row['record'] and row['candidates']]
    if len(owners) == 1:
        record = next(iter(owners))
        return ('certain', record, dict(owners)) if all(record in c for c in open_) else ('spread', None, dict(owners))
    if owners:
        return 'spread', None, dict(owners)
    left = set.intersection(*open_) if open_ else set()
    if len(left) == 1:
        return 'adjoining', next(iter(left)), {}
    return 'unknown', None, {}


def foreign(row, record):
    """The first row of evidence which places a source outside a record, or None."""
    for e in row['evidence']:
        if e['record'] and e['record'] != record or not e['record'] and e['candidates'] and record not in e['candidates']:
            return e
    return None


def _built(key, built):
    """The saved part of a census row: the key, the build status and the symbols of the object."""
    row = dict(key=key, status='not converted', error='', symbols=[])
    if built:
        row['status'] = built['status']
        if built['status'] != 'ok':
            row['error'] = error_kind(built.get('errors', ''))
        else:
            row['symbols'] = [[s.name, s.binding, s.kind, s.size] for s in ELF.read(built['folder']/'unit.o').symtab
                              if s.kind in (1, 2) and s.section and s.name and s.binding in (0, 1, 2)]
    return row


def _derived(original, row):
    """The functions, names, evidence and class of a census row from its symbols and the original."""
    symbols = row['symbols']
    functions = []
    for name, binding, kind, size in symbols:
        if kind == 2:
            p = original.held(name, binding)
            functions.append([name, binding, p.value if p else None, p.size if p else size])
    evidence = original.evidence(symbols)
    found, record, owners = classify(evidence) if row['status'] == 'ok' else ('does not compile', None, {})
    result = dict(functions=functions, names=sorted({s[0] for s in symbols}), evidence=evidence,
                  globals=sorted({(s[0], s[2]) for s in symbols if s[1] == 1}), record=record, owners=owners,
                  **{'class': found})
    if record:
        result['record_name'] = original.names[record]
    return result


def census(snapshot, original, area=None):
    """({source: row} of the unlisted sources compiled so far, the number of those which wait).

    A source compiles alone once for each key: its reference text, its edits, the rules of the conversion and
    the settings and kit of its compiler. The headers of the tree are not part of the key, so that an edit of
    a header costs no compilation here; a source which fails alone because of a header keeps that state until
    its key changes. At most CENSUS sources compile in one call. A saved row holds the build status and the
    symbols of the object; its evidence and class follow from them and the original at each call.
    """
    corpus = snapshot.corpus
    config = corpus.config
    area = area or bulk.folder(config, 'join')
    texts = unlisted(config, corpus.profile, getattr(corpus, 'joined', {}))
    changes = bulk.edits(config)
    settings = {k: [v, remote.pins(config, v['kit'])] for k, v in sorted(corpus.profile['sets'].items())}
    common = [bulk_convert.version(), config.data['reference']['commit']]
    keys = {n: digest([common, t, changes.get(n, []), settings[_set(n)]]) for n, t in texts.items()}
    saved = bulk.read(area/'census.json', {}).get('rows', {})
    rows = {n: saved[n] for n in texts if saved.get(n, {}).get('key') == keys[n]}
    stale = [n for n in texts if n not in rows][:CENSUS]
    if stale:
        builds = compile_alone(corpus, convert(config, {n: texts[n] for n in stale}), area)
        rows.update((n, _built(keys[n], builds.get(n))) for n in stale)
        atomic_json(area/'census.json', dict(rows=rows))
    return ({n: dict(row, **_derived(original, row), set=_set(n)) for n, row in sorted(rows.items())},
            len(texts)-len(rows))


# --- candidates --------------------------------------------------------------------------------

def kind(snapshot, rows, source):
    """A, B or C for a source of a mapped record, or why the record takes no source."""
    corpus, record = snapshot.corpus, rows[source]['record']
    joined = getattr(corpus, 'joined', {})
    if record in corpus.modules:
        return 'console module'
    if record in corpus.profile['units']:
        return 'A'
    if record in joined:
        return 'C' if joined[record]['kind'] == 'C' else 'record of kind B'
    if any(u['record'] == record for u in snapshot.units.values()):
        return 'landed unit'
    shared = [s for s, row in rows.items() if row['record'] == record and row['class'] == 'certain']
    if shared == [source] and PurePosixPath(source).name.casefold() == rows[source]['record_name'].casefold():
        return 'B'
    return 'C'


def addresses(rows, source, besides=()):
    """{original address: size} of the functions of a source in its record, without the names besides."""
    row = rows[source]
    return {e['address']: e['size'] for e in row['evidence'] if e['address'] is not None and e['name'] not in besides
            and (e['record'] == row['record'] or row['record'] in e['candidates'])}


def defines(snapshot, record):
    """Names which the present unit of a record defines, or None if it has no object."""
    built = snapshot.builds.get('reference:'+record, {})
    if built.get('status') != 'ok':
        return None
    return {s.name for s in ELF.read(built['folder']/'unit.o').symtab if s.section and s.name}


def located(snapshot, original, record):
    """{original address: size} of the functions which the present unit of a record defines in it.

    Functions which the compiler makes for the file as a whole stand at its end and tell no place.
    """
    result = {}
    for _, address, size, _, _ in snapshot.scores.get('reference:'+record, ()):
        symbols = [p for p in original.at.get(address, ()) if p.binding != 2 and not _MADE.match(p.name)]
        if symbols:
            owner, _, candidates = original.owner(symbols[0])
            if owner == record or owner is None and record in candidates:
                result[address] = size
    return result


def first(original, record, own, main):
    """'source' or 'main', whichever defines the name which the static initialisation function of the record
    carries: the first global name of the original file. None where that does not tell."""
    scope = tuple(int(n) for n in record.split(':'))
    found = [name for name, scopes in original.carried.items() if scope in scopes]
    if len(found) != 1 or (found[0] in own) == (found[0] in main):
        return None
    return 'source' if found[0] in own else 'main'


def split(own, main):
    """Bytes of a source's functions before, between and after those of the main source."""
    low, high = min(main), max(main)
    before = sum(s for a, s in own.items() if a < low)
    after = sum(s for a, s in own.items() if a > high)
    return before, sum(own.values())-before-after, after


def side(own, main, sign=None):
    """'before' or 'after' the main source's functions, where all of a source's functions lie on that side.

    None where they lie between or on both sides: no line before or after the main text agrees with the
    original. The static initialisation sign must agree, and without functions of the main source it alone
    tells the place.
    """
    wanted = dict(source='before', main='after').get(sign)
    if not main:
        return wanted
    before, between, after = split(own, main)
    where = 'before' if before and not between and not after else 'after' if after and not between and not before else None
    return where if where and wanted in (None, where) else None


def decide(snapshot, original, rows, source):
    """(kind, place) of a source, or (None, the reason why it gets no place)."""
    row = rows[source]
    if row['class'] != 'certain':
        return None, row['class']
    found = kind(snapshot, rows, source)
    record = row['record']
    if found not in KINDS:
        return None, found
    if found == 'B' or found == 'C' and 'reference:'+record not in snapshot.builds:
        return found, 'main' if found == 'B' else 'after'
    names = defines(snapshot, record)
    if names is None:
        return None, 'the unit of the record has no object'
    own = addresses(rows, source, names)
    if not own:
        return None, 'the main source defines all its functions'
    where = side(own, located(snapshot, original, record), first(original, record, set(row['names']), names))
    if where is None:
        return None, 'no place before or after the functions of the record'
    return found, where if found == 'A' else 'after'


def candidates(snapshot, original, rows):
    """[(source, record, place, kind)] of the certain sources with a place, the most open bytes first."""
    result = []
    for source, row in rows.items():
        found, where = decide(snapshot, original, rows, source)
        if found is None:
            continue
        open_ = sum(s for a, s in addresses(rows, source).items() if a not in snapshot.exact)
        result.append(((-open_, source), (source, row['record'], where, found)))
    return [c for _, c in sorted(result)]


def holes(original, record, names, own):
    """The functions of a source which the unit judge would find misplaced in an object of the record, and
    the original functions which that object leaves undefined in their gaps: ({address: size}, [name]).

    names: (name, kind) of every global definition of the object; own: the names of the source. A global
    function between the local symbols of two files belongs to the object only if the object's functions of
    that gap form one run, which on a side of the record reaches its local symbols (match/ownership.py).
    """
    from match.ownership import identity
    scope = tuple(int(n) for n in record.split(':'))
    definitions = {identity(p) for p in (original.unique(*n) for n in names) if p is not None}
    misplaced, missing = {}, []
    for claim in original.ownership.claim(scope, definitions):
        mine = [e for e in claim['claimed'] if e['name'] in own]
        if claim['valid'] or not mine or claim['gap']['kind'] != 2:
            continue
        misplaced.update((e['address'], max((p.size for p in original.at.get(e['address'], ())), default=0))
                         for e in mine)
        low = min(e['address'] for e in claim['claimed'])
        high = max(e['address'] for e in claim['claimed'])
        missing += [e['name'] for e in claim['left'] if low < e['address'] < high
                    or claim['side'] == 'after' and e['address'] < high
                    or claim['side'] == 'before' and e['address'] > low]
    return misplaced, missing


# --- gate --------------------------------------------------------------------------------------

def _judged(item):
    """The unit judge on one object: {address: size} which it counts exact and its row of each function name.

    Runs in a local judge process of the pass, which holds the original and its measurement (bulk_rows.load).
    """
    path, record = item
    from match.unit import run_unit
    try:
        _, report, _ = run_unit(bulk_rows._original, ELF.read(path), record, _measurement=bulk_rows._measurement)
    except Unusable as error:
        return dict(reason=str(error)[:200], exact={}, rows={})
    exact, rows = {}, {}
    for header, group in ((False, report['checks']), (True, report['header_copies'])):
        for r in group:
            if r['check'] not in ('functions', 'headers', 'startup'):
                continue
            function = r.get('function') or {}
            address = function.get('original', {}).get('address')
            if r['state'] == 'exact' and address is not None and not header:
                exact[address] = function.get('original_size') or 0
            rows.setdefault(r['name'], [r['state'], r.get('reason', ''), header])
    return dict(reason='', exact=exact, rows=rows)


def judged(items):
    """_judged for several (object, record index) pairs in the local judge processes of the pass."""
    return bulk.map_locally(_judged, items)


def verdict(row):
    """The verdict of the unit judge on one function, with its reason where it is not exact."""
    state, reason, header = row
    if header:
        return 'header copy kept elsewhere'
    if state == 'exact':
        return 'exact'
    if reason.startswith('misplaced function'):
        return 'misplaced'
    return f'{state}: {reason}'[:80]


def _tally(values):
    return [len(values), sum(values.values())]


def converted(area, source):
    """The converted text of a source as the census compiled it, or None."""
    path = area/'tree'/source
    return path.read_text(encoding='utf-8').partition('\n')[2] if path.is_file() else None


def stamp(corpus, candidate, text):
    """The memory of a candidate: the text of the source, the text of the main source, the candidate and the
    sources joined to its record before."""
    record = candidate[1]
    name = corpus.profile['units'][record]['source'] if record in corpus.profile['units'] else ''
    return digest([text, corpus.text(name) if name else '', list(candidate), getattr(corpus, 'joined', {}).get(record)])


def _globals(path):
    """(name, kind) of the global definitions of an object."""
    return {(s.name, s.kind) for s in ELF.read(path).symtab if s.binding == 1 and s.kind in (1, 2) and s.section and s.name}


def gate(snapshot, original, rows, candidate, records, text, area):
    """Try one candidate on an overlay of the corpus. Return (the records with it, or None) and its table row.

    records: the kept placements, which the candidate extends. Nothing outside the area is written.
    """
    started = time.time()
    source, record, where, kind_ = candidate
    corpus = snapshot.corpus
    key = 'reference:'+record
    table = dict(source=source, record=record, place=where, kind=kind_)

    def refuse(reason, **values):
        return None, dict(table, **values, decision='refused', reason=reason, seconds=round(time.time()-started, 1))
    row = rows.get(source)
    if row is None or text is None:
        return refuse('no converted source')
    found = decide(snapshot, original, rows, source)
    if (row['record'], *found) != (record, kind_, where):
        if found[0] is None:
            other = foreign(row, record)
            detail = f": {other['name']} in {other['record'] or ' or '.join(other['candidates'][:3])}" if other else ''
            return refuse(f'the census gives the source no place: {found[1]}{detail}')
        return refuse(f"the census gives {row['record']} {found[0]} {found[1]}")
    # A placeholder stands in for a function which no reference source was found to define. A source which
    # defines it would give the program a second definition of that name.
    from . import bulk_place
    standing = {n for p in bulk_place.read(corpus.config) for n in p['names']}
    if taken := sorted(standing & {n for n, k in row['globals'] if k == 2}):
        return refuse('the source defines the function of a placeholder: '+taken[0])
    old = snapshot.builds.get(key, {})
    names = {tuple(g) for g in row['globals']} | (_globals(old['folder']/'unit.o') if old.get('status') == 'ok' else set())
    expected, missing = holes(original, record, names, {g[0] for g in row['globals']})
    if expected:
        return refuse(f'the unit judge would find {len(expected)} functions misplaced: their gap holds {len(missing)} '
                      f'functions which the object does not define{", first "+missing[0] if missing else ""}',
                      expected_misplaced=_tally(expected))
    trial = copy.deepcopy(records)
    if record not in trial:
        trial[record] = dict(kind=kind_, sources=[])
        if kind_ == 'C':
            trial[record]['main'] = str(PurePosixPath(source).with_name(corpus.records.get(record, '')))
    entry = trial[record]
    entry['sources'].append(dict(source=source, place=where, address=min(addresses(rows, source), default=0)))
    view = copy.copy(corpus)
    view.printed = dict(corpus.printed)
    # The overlay reads the present text of a file, which the generated lines of the present tree surround.
    view.text = corpus.text
    try:
        if entry['kind'] != kind_:
            raise ReconError('the record has a unit of kind '+entry['kind'])
        if record not in settle(view, trial):
            raise ReconError('the record takes no source: '+view.left[record])
        changes, new = {source: [dict(old=None, new=text)]}, {}
        if kind_ == 'A':
            changes[corpus.profile['units'][record]['source']] = []
        elif key in snapshot.units:
            changes[main(entry)] = []
        else:
            new = {key: units(view)[key]}
            if kind_ == 'C':
                changes[main(entry)] = [dict(old=None, new='')]
        tree = {p.relative_to(corpus.root/'src').as_posix() for p in (corpus.root/'src').rglob('*') if p.is_file()}
        fresh = [n for n in changes if n not in tree]
        fresh += [u['path'].removeprefix('src/') for u in new.values() if u['path'] != u['name']]
        # A later tree can hold every file of the reference.
        if clash := conflicts(fresh, tree | _paths(corpus.config).keys() - {source}):
            raise ReconError(f'the name {clash[0]} equals a file of the reference or differs from one only in case')
        if (area/'overlay').exists():
            shutil.rmtree(area/'overlay')
        files, failed = bulk.overlay(view, changes, area)
        if failed:
            raise ReconError('; '.join(failed))
    except ReconError as error:
        return refuse(str(error)[:300])
    affected = dict(snapshot.affected(changes), **new)
    builds = bulk.compile_all(view, affected, files, area/'objects')
    scores = bulk.score(view, affected, builds)
    if builds.get(key, {}).get('status') != 'ok':
        return refuse('the unit of the record does not compile: '+error_kind(builds.get(key, {}).get('errors', '')))
    _, after = bulk.lost(snapshot, affected, scores)
    # No unit may lose a function which it reproduced, also where another unit keeps it exact.
    dropped = {}
    for unit in affected:
        now_ = {r[1] for r in scores.get(unit, ()) if r[3] == 'exact'}
        dropped.update((r[1], r[2]) for r in snapshot.scores.get(unit, ()) if r[3] == 'exact' and r[1] not in now_)
    broken = [k for k, b in builds.items() if b['status'] != 'ok' and snapshot.builds.get(k, {}).get('status') == 'ok']
    index = int(record.split(':')[1])
    items = [(str(builds[key]['folder']/'unit.o'), index)]
    if old.get('status') == 'ok':
        items.append((str(old['folder']/'unit.o'), index))
    now, *rest = judged(items)
    then = rest[0] if rest else dict(reason='', exact={}, rows={})
    verdicts = defaultdict(dict)
    for name, _, address, size in row['functions']:
        reported = now['rows'].get(name)
        verdicts[verdict(reported) if reported else 'not reported'][address if address is not None else name] = size
    misplaced = {a: s for a, s in verdicts.get('misplaced', {}).items() if a in after and a not in snapshot.exact}
    gone = {a: s for a, s in then['exact'].items() if a not in now['exact']}
    values = dict(corpus=dict(before=_tally({r[1]: r[2] for r in snapshot.scores.get(key, ()) if r[3] == 'exact'}),
                              after=_tally({r[1]: r[2] for r in scores.get(key, ()) if r[3] == 'exact'}),
                              lost=_tally(dropped)),
                  unit=dict(before=_tally(then['exact']), after=_tally(now['exact']), lost=_tally(gone)),
                  verdicts={k: _tally(v) for k, v in sorted(verdicts.items())}, misplaced_exact=_tally(misplaced),
                  gain=sum(after.values())-sum(snapshot.exact.values())-sum(misplaced.values()),
                  unit_gain=sum(now['exact'].values())-sum(then['exact'].values()),
                  judge=now['reason'] or then['reason'])
    if dropped or broken:
        names_ = sorted({r[0] for u in affected for r in snapshot.scores.get(u, ()) if r[1] in dropped})
        return refuse(f'loses {len(dropped)} exact functions of its units or breaks {len(broken)} files'
                      + (f', first {names_[0]}' if names_ else ''), **values)
    if gone:
        return refuse(f'loses {len(gone)} functions which the unit judge counts exact', **values)
    if 'misplaced' in verdicts:
        return refuse(f"the unit judge finds {len(verdicts['misplaced'])} functions of the source misplaced", **values)
    if values['gain'] <= 0:
        return refuse('no gain in the corpus', **values)
    if values['unit_gain'] <= 0:
        return refuse("no gain in the unit judge's view", **values)
    return trial, dict(table, **values, decision='kept', reason='', seconds=round(time.time()-started, 1))


def replay(snapshot, planner, chosen, rows, original, area=None):
    """Pass each candidate (source, record, place, kind) through the gate. Return the rows of the table.

    A record takes one candidate per pass: the measurement of the pass judged each candidate without the
    others. A refusal is final for its stamp. A kept candidate changes results/bulk/joined.json only.
    """
    config = snapshot.corpus.config
    area = area or bulk.folder(config, 'join')
    records, present = read(config), getattr(snapshot.corpus, 'joined', {})
    # A record kept after the measurement of the snapshot waits for the next measurement.
    changed, table = {r for r in records.keys() | present.keys() if records.get(r) != present.get(r)}, []
    with bulk.scoring(config) if bulk._shared is None else nullcontext():
        for candidate in map(tuple, chosen):
            source, record = candidate[:2]
            text = converted(area, source)
            memory = stamp(snapshot.corpus, candidate, text)
            if record in changed or source in sources(records) or not planner.allowed('join:'+source, memory):
                continue
            kept, result = gate(snapshot, original, rows, candidate, records, text, area/'trial')
            table.append(result)
            log('Bulk join', source, record, result['kind'], result['decision'], result['reason'][:100], flush=True)
            if kept is None:
                planner.note('join:'+source, memory, result['reason'], final=True)
                continue
            records = kept
            changed.add(record)
            save(config, records)
    if table:
        atomic_json(area/'trials.json', bulk.read(area/'trials.json', [])+table)
    return table


def align(snapshot, planner):
    """Try the candidates which the memory allows, at most BOUND of distinct records. Return the number kept.

    The census comes first. While sources wait for their compilation alone, the pass tries no candidate: the
    kind of a record depends on all of its sources.
    """
    config = snapshot.corpus.config
    area = bulk.folder(config, 'join')
    records = read(config)
    if left := sorted(records.keys() & getattr(snapshot.corpus, 'left', {}).keys()):
        save(config, {k: v for k, v in records.items() if k not in left})
        log('Bulk join removed', *left, flush=True)
    original = Original(planner.image)
    rows, waiting = census(snapshot, original, area)
    if waiting:
        log('Bulk join census', len(rows), 'sources compiled alone,', waiting, 'wait', flush=True)
        return 0
    joined = sources(read(config))
    chosen, taken = [], set()
    for candidate in candidates(snapshot, original, rows):
        if len(chosen) == BOUND:
            break
        if candidate[0] not in joined and candidate[1] not in taken and planner.allowed(
                'join:'+candidate[0], stamp(snapshot.corpus, candidate, converted(area, candidate[0]))):
            chosen.append(candidate)
            taken.add(candidate[1])
    return sum(r['decision'] == 'kept' for r in replay(snapshot, planner, chosen, rows, original, area)) if chosen else 0
