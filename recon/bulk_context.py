"""Give functions the scratch registers which follow from their place in the original file.

The compiler hands out scratch registers in turn. The place of the next search is one number which it keeps
from function to function, so the code of a function also depends on what its predecessor left. Definitions
which can change places without an effect on any line number are put in the order of the original. Where the
original predecessor of a function is missing, unfinished or elsewhere in the file, or where a function which the
original does not have stands between them, a marked stub leaves the wanted place.

Each definition of a file is compiled once after every place. The results give the order and the fewest stubs
with the most exact functions, and the gate decides about them. A stub never claims a match.
"""
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
import re

from match import ELF
from match.layout import derive
from . import build, bulk, bulk_convert, bulk_install, bulk_lines, judge_hosts, remote
from .output import status as log
from .util import atomic_json, digest


# Places 0 to 5 are eax, edx, ecx, ebx, esi and edi. The order table of the compiler ends with five unused
# entries which all read as eax. A search from place 6 reaches the first of them, 7 to 10 are the others.
PLACES = 11
# The places of the registers in the order of their encoding. The stack registers are never free.
_ENCODED = {0: 0, 2: 1, 1: 2, 3: 3, 6: 4, 7: 5}
# Bounds the compile time of one pass: the files compiled once for each place, and the files then tried.
FILES = 16
END = 'end'
# The other compiler orders the functions of a file by their calls.
_SET = 'cpp'
# Differing lines with fewer equal lines between them are one replacement, so a moved function is one piece.
_APART = 3
_DIRECTIVE = re.compile(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', re.M)
_SPACE = re.compile(r'(?:^|[\s;}])(?:namespace(?:\s+\w+)?|extern)\s*$')
_BODY = re.compile(r'\)\s*(?:const\b\s*)?(?::[^;{}]*)?$|\)[^;{}()=]*$')
_TYPE = re.compile(r'\b(?:struct|class|union|enum)\b[^(){};=]*$')
_HEAD = re.compile(r'(?=[^()]*(?:[^\s()]\s+[^\s()]|::))[^()]*?(?:\boperator\s*\(\s*\)\s*)?\(')
_TAIL = re.compile(r'\s*(?:const\b\s*)?(?:throw\s*\(\s*\)\s*)?(?::.*)?', re.S)
# The stub at the end of a file has a line of its own.
_STUB = re.compile(r'static int stub_\w+\(int\*\) /\* RECON: stub(?: [0-9]+:[0-9]+)? \*/ '
                   r'\{ int a\[40\]; ((?:a\[\d+\] = 0; )*)[^\n]*? return x\+y\+z; \}(?: |\n\Z)?')
_PROBE = re.compile(r'(?:^|\d)(stub|left)_(\d+|end)(?:$|E?P)')
_NOTE = '''
Every function marked "RECON: stub" above is a stand-in and not source of the program. It stands where the
original function before the next one is missing, unfinished or elsewhere in the file, or where a function which
the original does not have stands between them. It only sets the scratch register which the compiler takes next.
Its mark names that original function where it belongs to this file. Leave each stub as it is, also where it
shares a line with code which you change. Never write, copy or move one. A stub is removed for you once the file
no longer needs it.
'''


# --- source ------------------------------------------------------------------------------------

def _masks(text):
    """The text without comments and strings, the same without directives, and with all of them solid."""
    def blank(m):
        return re.sub(r'\S', ' ', m[0])

    def solid(m):
        return 'x'*len(m[0])
    plain = bulk_convert.MASK.sub(blank, text)
    return plain, _DIRECTIVE.sub(blank, plain), _DIRECTIVE.sub(solid, bulk_convert.MASK.sub(solid, text))


def _bodies(masked):
    """[(end of the code before, first offset, offset of the brace, end offset)] of functions outside of classes."""
    result, stack, begin = [], [], 0
    for m in re.finditer(r'[{};]', masked):
        c, n = m[0], m.start()
        if c == '{':
            header, kind = masked[begin:n], 'other'
            # Calls of macros can stand before a type without a semicolon.
            if all(k == 'space' for k, *_ in stack) and not _TYPE.search(header):
                kind = 'space' if _SPACE.search(header) else 'body' if _BODY.search(header) else 'other'
            stack.append((kind, begin, begin+len(header)-len(header.lstrip()), n))
        elif c == '}' and stack:
            kind, *found = stack.pop()
            if kind == 'body':
                result.append((*found, m.end()))
        if not any(k == 'body' for k, *_ in stack):
            begin = m.end()
    return result


def _written(text, bodies):
    """The bodies without the placeholders of the claims step, which stand apart after the last definition."""
    return [b for b in bodies if not text.endswith('/* RECON: placeholder */ ', 0, b[2])]


def definitions(text):
    """[(offset for a stub, end offset)] of the functions outside of classes.

    The stub takes the last blank line before the function, or else its first line, so no line moves.
    """
    _, masked, solid = _masks(text)
    result = []
    for before, first, _, end in _written(text, _bodies(masked)):
        # A blank line within a comment or a directive is not free.
        blank = [b.end() for b in re.finditer(r'\n(?=[ \t]*\n)', solid[before:first])]
        result.append((before+blank[-1] if blank else first, end))
    return result


def _plain(header):
    """Is this the header of one function? A call of a macro before or in place of it can define an object."""
    m = _HEAD.match(header)
    depth, at = 1, m.end() if m else len(header)
    while depth and at < len(header):
        depth += (header[at] == '(')-(header[at] == ')')
        at += 1
    return not depth and _TAIL.fullmatch(header, at) is not None


def _cores(text):
    """[(offset, end offset, run)] of each definition with the comment lines above it.

    The definitions of one run can change places. Each of them is one function on lines of its own without
    a directive or an assertion, and only blank lines and comments stand between them. Others have no run.
    """
    plain, masked, solid = _masks(text)
    lines = [0]+[m.end() for m in re.finditer('\n', text)]
    result, run, last = [], 0, None
    for _, first, brace, end in _written(text, _bodies(masked)):
        top, bottom = bisect_right(lines, first)-1, bisect_right(lines, end-1)
        stop = lines[bottom] if bottom < len(lines) else len(text)
        free = (bottom < len(lines) and not masked[lines[top]:first].strip() and not masked[end:stop].strip()
                and _plain(masked[first:brace]))
        while top and not plain[lines[top-1]:lines[top]].strip() and solid[lines[top-1]:lines[top]].strip():
            top -= 1
        start = lines[top]
        # A comment or a directive which begins before these lines or ends after them holds them in place.
        free = (free and solid[start-1:start] in ('', '\n') and solid[stop-1] == '\n'
                and plain[start:stop] == masked[start:stop] and not bulk_lines._ASSERTS.search(text, start, stop))
        if not free or last is None or plain[last:start].strip():
            run += 1
        result.append((start, stop, run if free else None))
        last = stop
    return result


def arrange(text, addresses):
    """The text with the definitions of each run in the order of their original addresses.

    addresses: {definition number: address}. A definition without one keeps its position. Also returns
    {position: number of the definition which stands there now} for the positions which changed.
    """
    cores, runs = _cores(text), defaultdict(list)
    for n, (_, _, run) in enumerate(cores):
        if run is not None and addresses.get(n):
            runs[run].append(n)
    moved = {at: n for row in runs.values() for at, n in zip(row, sorted(row, key=addresses.get)) if at != n}
    parts, done = [], 0
    for at in sorted(moved):
        parts += [text[done:cores[at][0]], text[slice(*cores[moved[at]][:2])]]
        done = cores[at][1]
    return ''.join(parts)+text[done:], moved


def stub(name, place, key=None):
    """A function which leaves one place after any place before it.

    The compiler assigns scratch registers from the last statement to the first. All registers are in use at
    the comparison, and a search without a result starts the order again. Each store then takes one register.
    """
    call = f'stub_{name}(a)'
    return (f'static int stub_{name}(int*) /* RECON: stub{" "+key if key else ""} */ {{ int a[40]; '
            + ''.join(f'a[{n}] = 0; ' for n in range(place))
            + f'{call}; int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; '
            f'if (a[6]) {{ a[7] = b; a[8] = c; a[9] = d; {call}; }} return x+y+z; }}')


def _left(name):
    """A function whose last stores show the place before it in their registers."""
    call = f'left_{name}(a)'
    return (f' static int left_{name}(int*) {{ extern int left_words[6]; int a[8]; {call}; '
            f'int x = a[0], y = a[1], z = a[2]; {call}; a[3] = x; a[4] = y; a[5] = z; {call}; '
            + ''.join(f'left_words[{n}] = 0; ' for n in range(6))+'return 0; }')


def insert(text, stubs, after=None):
    """Add source before definitions and at the end of the file: {definition number or END: source}."""
    parts, at = [], 0
    for n, (first, last) in enumerate(definitions(text)):
        if n in stubs:
            parts += [text[at:first], stubs[n], '' if text[first] == '\n' else ' ']
            at = first
        if after:
            parts += [text[at:last], after(n)]
            at = last
    parts.append(text[at:])
    # An unfinished last line can be a comment or a directive.
    if END in stubs and text.endswith('\n'):
        parts.append(stubs[END]+'\n')
    return ''.join(parts)


def remove(text):
    """The source without stubs and {definition number or END: place} of the removed ones."""
    offsets, removed = {}, 0
    for m in _STUB.finditer(text):
        offsets[m.start()-removed] = m[1].count('=')
        removed += len(m[0])
    text = _STUB.sub('', text)
    found = {n: offsets[first] for n, (first, _) in enumerate(definitions(text)) if first in offsets}
    if len(text) in offsets:
        found[END] = offsets[len(text)]
    return text, found


def changes(text, target):
    """Replacements of whole lines which lead from one text to another, or None.

    The lines which one text has more than the other belong to its last line: the stub at the end of a file
    has a line of its own, and no other line moves.
    """
    rows, wanted = text.split('\n'), target.split('\n')
    common = min(len(rows), len(wanted))
    rows[common-1:], wanted[common-1:] = ['\n'.join(rows[common-1:])], ['\n'.join(wanted[common-1:])]
    differ = [n for n, row in enumerate(rows) if row != wanted[n]]
    result, at = [], 0
    while at < len(differ):
        first = last = differ[at]
        text = '\n'.join(rows)
        while True:
            while at+1 < len(differ) and differ[at+1] <= last+_APART:
                at += 1
                last = max(last, differ[at])
            end = '\n' if last+1 < len(rows) else ''
            old = '\n'.join(rows[first:last+1])+end
            # Equal lines in a row can overlap, which a count does not show.
            if old and text.count(old) == 1 and text.index(old) == sum(len(r)+1 for r in rows[:first]):
                break
            if last+1 < len(rows):
                last += 1
            elif first:
                first -= 1
            else:
                return None
        result.append(dict(old=old, new='\n'.join(wanted[first:last+1])+end))
        rows[first:last+1] = wanted[first:last+1]
        at += 1
    return result


def note(text):
    """What a worker is told about the stubs in the files which a request shows."""
    return _NOTE if '/* RECON: stub' in text else ''


# --- measurement -------------------------------------------------------------------------------

def _shown(image, symbol, relocations):
    """The place shown by the stores of one `left` function."""
    code, registers = image.bytes(symbol.section, symbol.value, symbol.size), {}
    for r in relocations:
        if r.symbol.name.endswith(('left_words', 'left_wordsE')):
            at = r.offset-symbol.value
            # A store from eax has its own instruction. The others name the register in the second byte.
            register = 0 if code[at-1] == 0xa3 else code[at-1] >> 3 & 7
            registers[int.from_bytes(code[at:at+4], 'little')//4] = _ENCODED[register]
    order = [registers[n] for n in reversed(range(6))]
    if order[0]:
        return order[0]
    return (12-next((n for n, place in enumerate(order) if place), 6)) % PLACES


def read(path, scored):
    """One compiled probe: [[definition, lowest original address, exact addresses, place left]], [others].

    Inline functions and templates follow the last definition. They are the others.
    """
    image, parts, names, seen = ELF.read(path), [], [], set()
    known = {r[0]: r[1] for r in scored if r[0]}
    exact = {r[0] for r in scored if r[3] == 'exact'}
    functions = sorted((s for s in image.symtab if s.kind == 2 and s.section
                        and image.section(s.section).name == '.text'), key=lambda s: (s.section, s.value))
    starts, relocations = [(s.section, s.value) for s in functions], defaultdict(list)
    for section in {s.section for s in functions}:
        for r in image.relocations.get(section, ()):
            relocations[starts[bisect_right(starts, (section, r.offset))-1]].append(r)
    for s in functions:
        m = _PROBE.search(s.name)
        if not m:
            names.append(s.name)
        elif m[1] == 'stub':
            # Functions of a file which is included between two definitions have no place of their own.
            seen.update(names)
            names = []
        else:
            parts.append([int(m[2]), min((known[n] for n in names if n in known), default=0),
                          sorted({known[n] for n in names if n in exact}),
                          _shown(image, s, relocations[s.section, s.value])])
            seen.update(names)
    return parts, sorted({known[n] for n in exact-seen})


def measure(snapshot, texts, box=None, partial=None):
    """{unit: [result of `read` for each place]}, empty if a probe does not compile.

    partial: {unit: results of the first places}, measured by an earlier pass which stopped. Before each place
    the box of the pass may stop the measurement. A unit which it stops has the results of the places measured
    so far, and one which it stops before its first place is left out.
    """
    corpus, partial = snapshot.corpus, partial or {}
    tables, failed = {key: list(partial.get(key, ())) for key in texts}, set()
    names = {key: snapshot.units[key]['name'].removeprefix('src/') for key in texts}
    with bulk.scoring(corpus.config):
        for place in range(PLACES):
            todo = {key: text for key, text in texts.items() if key not in failed and len(tables[key]) == place}
            if not todo:
                continue
            if box and box.over():
                break
            probes = {names[key]: [dict(old=None, new=insert(text, {
                n: stub(n, place) for n in [*range(len(definitions(text))), END]}, _left))]
                for key, text in todo.items()}
            _, builds, scores = bulk.trial(snapshot, probes, bulk.folder(corpus.config, 'context/probe'), set(todo))
            for key in todo:
                if key in scores:
                    tables[key].append(read(builds[key]['folder']/'unit.o', scores[key]))
                else:
                    failed.add(key)
    return {key: [] if key in failed else rows for key, rows in tables.items() if rows or key in failed}


# --- plan --------------------------------------------------------------------------------------

def _add(score, value, stubs=0):
    return tuple(a+b for a, b in zip(score, (value[0], value[1], -stubs, value[2])))


def follow(table, stubs, value):
    """The score and the exact addresses of a file with these stubs."""
    place, score, exact = 0, (0, 0, 0, 0), set()
    for options in zip(*(parts for parts, _ in table)):
        place = stubs.get(options[0][0], place)
        _, _, found, left = options[place]
        score, exact, place = _add(score, value(found), options[0][0] in stubs), exact.union(found), left
    found = table[stubs.get(END, place)][1]
    return _add(score, value(found), END in stubs), exact.union(found)


def plan(table, value, before):
    """The best {definition number or END: place}.

    The score puts exact functions which only this file has first, then new ones, then fewer stubs. A stub
    stands only where the definition before it does not give the exact original predecessor of the next one.
    before: {definition number or END: original address of its predecessor}.
    """
    numbers = [options[0][0] for options in zip(*(parts for parts, _ in table))]+[END]
    steps = [[(found, left) for _, _, found, left in options] for options in zip(*(parts for parts, _ in table))]
    # {(place, whether a stub can stand before the next definition): (score, stubs)}
    ways = {(0, True): ((0, 0, 0, 0), {})}
    for number, following, options in zip(numbers, numbers[1:]+[None], steps+[[(found, 0) for _, found in table]]):
        entry = {}
        for (place, _), way in ways.items():
            if place not in entry or way[0] > entry[place][0]:
                entry[place] = way
        free = [way for (_, allowed), way in ways.items() if allowed]
        if free and any(found for found, _ in options):
            score, stubs = max(free, key=lambda way: way[0])
            score = _add(score, (0, 0, 0), 1)
            for place in range(PLACES):
                # Of two equal choices, the stub stands directly before the function which needs it.
                if place not in entry or score >= entry[place][0]:
                    entry[place] = score, {**stubs, number: place}
        ways = {}
        for place, (score, stubs) in entry.items():
            found, left = options[place]
            key, score = (left, before.get(following) not in found), _add(score, value(found))
            if key not in ways or score > ways[key][0]:
                ways[key] = score, stubs
    return max(ways.values(), key=lambda way: way[0])[1]


def _moved(table, moved):
    """The results for the text which `arrange` returns with these positions."""
    place = {n: at for at, n in moved.items()}
    return [(sorted([place.get(n, n), *rest] for n, *rest in parts), others) for parts, others in table]


class _Order:
    """The function before each function of the original, and the file to which it belongs."""

    def __init__(self, image):
        self.rows = [r for r in derive(image)[0] if r['section'] == '.text']
        self.starts = [r['address'] for r in self.rows]
        self.last = {}
        for r in self.rows:
            if r['binding'] != 'weak':
                self.last[self._unit(r)] = r

    @staticmethod
    def _unit(row):
        # The layout names the file which emitted a weak function apart from the file of the others.
        if row['unit_index'] == '':
            return f"{row['symbol_table']}:{row['emitted_index']}"
        return f"{row['unit_table']}:{row['unit_index']}"

    def before(self, record, table):
        """{definition number or END: original function before it}. The functions at END follow the last one."""
        result = {END: self.last.get(record)}
        for n, address, *_ in table[0][0]:
            at = bisect_left(self.starts, address)
            result[n] = self.rows[at-1] if address and at else None
        return result

    def name(self, record, row, defined):
        """The symbol of a function of this file. defined: original addresses of the functions which it defines."""
        if row and (row['address'] in defined or self._unit(row) == record):
            return f"{row['symbol_table']}:{row['symbol_index']}"
        return None


# --- step --------------------------------------------------------------------------------------

def candidates(snapshot):
    """Units with open functions, by the bytes which can be expected from them, then other units with stubs."""
    result = {}
    for key, rows in snapshot.scores.items():
        unit = snapshot.units[key]
        if unit['origin'] != 'reference' or unit['set'] != _SET:
            continue
        value = sum(size*(percentage/100)**8 for _, address, size, _, percentage in rows
                    if address not in snapshot.exact and 60 <= percentage < 99.99)
        if value or _STUB.search(snapshot.corpus.text(unit['name'].removeprefix('src/'))):
            result[key] = value
    return sorted(result, key=lambda k: (-result[k], k))


def _object(row):
    """The object of a build without the random part of anonymous namespace names, which each compilation
    without a seed draws anew."""
    return digest(repr(bulk_install._content(ELF.read(row['folder']/'unit.o'))))


def _tables(snapshot, keys, texts, box=None, measured=True):
    """Known results of these units, after measuring a bounded number of others.

    A result belongs to the text of a file without stubs and to the way it is compiled and scored. It stays
    valid if a header changed and the object did not. The box of the pass may stop a measurement before a place:
    the results of the places measured so far are kept as `done` and the next measurement goes on from there.
    Without measured nothing is measured.
    """
    corpus, result, pending = snapshot.corpus, {}, {}
    area = bulk.folder(corpus.config, 'context')
    options = corpus.profile['sets'][_SET]
    method = [stub(END, 1), _left(END), options, remote.pins(corpus.config, options['kit']), build.judge_hash(),
              bulk.SCORING, bulk.rows_hash()]
    if judge_hosts.settings(corpus.config) is not None:
        # Rows of judge hosts belong to the code which carried them.
        method.append(judge_hosts.transport())
    for key in keys:
        path = area/(key.replace(':', '-')+'.json')
        saved = bulk.read(path, {})
        unit = snapshot.units[key]
        name = unit['name']
        # The path and the seed of the compilation reach the object only in names which `_object` leaves out.
        how = [method, unit['path'], unit.get('seed', '')]
        files = sorted((n, corpus.hash(n)) for n in corpus.closure(name) if n != name)
        stamp = dict(stamp=digest([how, texts[key], files]),
                     object=digest([how, texts[key], _object(snapshot.builds[key])]))
        same = [saved.get(k) == v for k, v in stamp.items()]
        if any(same) and 'done' not in saved:
            result[key] = saved['table']
            if not all(same):
                atomic_json(path, dict(saved, **stamp))
        elif len(pending) < FILES:
            pending[key] = path, stamp, saved['table'] if any(same) else []
    if pending and measured and not (box and box.over()):
        log('Bulk register places to measure in', len(pending), 'files', flush=True)
        started = {key: rows for key, (_, _, rows) in pending.items() if rows}
        extra = dict(**(dict(box=box) if box else {}), **(dict(partial=started) if started else {}))
        for key, table in measure(snapshot, {key: texts[key] for key in pending}, **extra).items():
            path, stamp, _ = pending[key]
            if table and len(table) < PLACES:
                # The box stopped the measurement of this file. The next pass goes on after these places.
                atomic_json(path, dict(stamp, table=table, done=len(table)))
                continue
            atomic_json(path, dict(stamp, table=table))
            result[key] = table
    # A probe which does not compile has no results.
    return {key: table for key, table in result.items() if table}


def _failed(planner, target, stamp):
    """Was this offer made in vain before? Only its own notes count, so a file which changed gets offers again,
    and a stub can go however many other offers failed."""
    return any(r.get('final') and r['stamp'] == stamp for r in planner.history.get(target, []))


def propose(snapshot, planner, box=None, measured=True):
    """[(proposal, stamp, unit, fewer stubs)] for a bounded number of files whose results promise more.

    A file is offered in the order of the original unless its present order scores better. If the gate refuses
    the order, the present order with its stubs is the next offer. Without measured only known results are
    offered, see _tables.
    """
    corpus = snapshot.corpus
    keys = candidates(snapshot)
    names = {key: snapshot.units[key]['name'].removeprefix('src/') for key in keys}
    texts = {key: remove(corpus.text(names[key])) for key in keys}
    tables = _tables(snapshot, keys, {key: text for key, (text, _) in texts.items()}, box, measured)
    if measured and box and box.over():
        # The measurement took the time of the box. Its results are offered by the next pass.
        return []
    sizes = {r[1]: r[2] for rows in snapshot.scores.values() for r in rows}
    owners = Counter(a for rows in snapshot.scores.values() for a in {r[1] for r in rows if r[3] == 'exact'})
    result, order = [], _Order(planner.image) if tables else None
    for key in keys:
        if len(result) == FILES:
            break
        if key not in tables:
            continue
        own = {r[1] for r in snapshot.scores[key] if r[3] == 'exact'}

        def value(found):
            kept = sum(sizes[a] for a in found if a in own and owners[a] == 1)
            new = sum(sizes[a] for a in found if not owners[a])
            return kept, new, sum(sizes[a] for a in found)-kept-new
        (text, present), table, name = texts[key], tables[key], names[key]
        record, defined = snapshot.units[key]['record'], {r[1] for r in snapshot.scores[key]}
        now = follow(table, present, value)[0][:3]
        ordered, moved = arrange(text, {part[0]: part[1] for part in table[0][0]})
        ways = []
        for source, results in ([(ordered, _moved(table, moved))] if moved else [])+[(text, table)]:
            before = order.before(record, results)
            stubs = plan(results, value, {n: row['address'] for n, row in before.items() if row})
            score, exact = follow(results, stubs, value)
            marks = {n: order.name(record, before[n], defined) for n in stubs}
            ways.append((score[:3], source, stubs, marks, exact))
        # Of two equal ways the order of the original comes first.
        for score, source, stubs, marks, exact in sorted(ways, key=lambda way: way[0], reverse=True):
            if score <= now:
                break
            target = insert(source, {n: stub(n, place, marks[n]) for n, place in stubs.items()})
            stamp = digest([target])
            if _failed(planner, 'context:'+name, stamp):
                continue
            found = changes(corpus.text(name), target)
            if not found:
                planner.note('context:'+name, stamp, 'no unique place', final=True)
                continue
            result.append((dict(id='context:'+name, changes={name: found}), stamp, key, len(stubs) < len(present)))
            # Later files must not rely on a function which this one gives up, or repeat one which it gains.
            owners.subtract(own-exact)
            owners.update(exact-own)
            break
    return result


def align(snapshot, planner):
    """Install every order and set of stubs which keeps its promise and passes the gate. Return the number of files.

    Within the time box of a pass which can send requests, the results which are known are offered first, and the
    measurement of other files takes the time which is left, see _tables. An accepted offer changes the corpus,
    so the measurement then waits for the next pass.
    """
    from . import bulk_work
    box = bulk_work.boxed(snapshot)
    if box and box.over():
        return 0
    if box and box.end is not None:
        known = propose(snapshot, planner, box, measured=False)
        done = _offer(snapshot, planner, known)
        if done or box.over():
            return done
        # The measurement stops at a place when the box ends. What it finished before is offered by the next pass.
        offered = {unit for _, _, unit, _ in known}
        return _offer(snapshot, planner, [p for p in propose(snapshot, planner, box) if p[2] not in offered])
    return _offer(snapshot, planner, propose(snapshot, planner))


def _offer(snapshot, planner, proposals):
    """Try the proposals together, then gate those which keep their promise. Return the number of files."""
    if not proposals:
        return 0
    merged = {name: rows for item, *_ in proposals for name, rows in item['changes'].items()}
    _, _, scores = bulk.trial(snapshot, merged, bulk.folder(snapshot.corpus.config, 'context/probe'))
    kept = []
    for item, stamp, key, fewer in proposals:
        gained = any(r[3] == 'exact' and r[1] not in snapshot.exact for r in scores.get(key, ()))
        if gained or fewer:
            kept.append(item)
        else:
            planner.note(item['id'], stamp, 'no function becomes exact', final=True)
    accepted, rejected = bulk.accept(snapshot, kept)
    for item, stamp, *_ in proposals:
        reason = rejected.get(item['id'])
        # The gate gives no verdict on a proposal which it could not try alone. It comes again.
        if reason and 'not tried' not in reason:
            planner.note(item['id'], stamp, reason, final=True)
    return len(accepted)
