"""Include <iostream> where the original file holds its stream object, without a worker.

A file which includes <iostream> defines a local object std::__ioinit. The compiler constructs it in the static
initialisation of the file, destroys it in a function __tcf_N and calls the initialisation from a function
_GLOBAL__I_ which is named after the first global of the file. The original holds one local _ZSt8__ioinit for
each such file. Where the object of a unit holds none, the include is tried at fixed places of the source of the
unit, in a fixed order, and the first place which makes functions exact and passes the gate stays.

The place decides where the stream object stands among the static objects of the file, and so the order of their
initialisation and the numbers of their __tcf_N functions. The include takes a free line, so no line moves.
"""
from collections import Counter
import re

from match import ELF
from . import bulk, bulk_convert, bulk_install, bulk_lines
from .output import status as log
from .util import digest


OBJECT = '_ZSt8__ioinit'
LINE = '#include <iostream>'
# The places in the order in which they are tried. A header which only units of files with the stream object
# include comes last: one edit there reaches all of them.
PLACES = ('first', 'own', 'other', 'last', 'shared')
# Bounds the compile time of one pass: the units tried, each at one place per trial, and the units which read a
# shared header.
UNITS = 32
# A header is a shared place if this many open units include it and no unit of a file without the object does.
SHARED = 3
_DIRECTIVE = re.compile(r'[ \t]*#[ \t]*(\w+)(.*)')
_TARGET = re.compile(r'[ \t]*#[ \t]*include[ \t]*([<"])([^>"]+)[>"]')
_STREAM = re.compile(r'^[ \t]*#[ \t]*include[ \t]*<iostream>', re.M)
_SOURCE = ('.cpp', '.cc', '.cxx')


# --- source ------------------------------------------------------------------------------------

def _rows(text):
    """[(masked row, whether the row is free, row)] of a text. A free row is blank and lies within no comment,
    literal or continued line, so an include can take it without moving another line."""
    rows, masked = text.split('\n'), bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text).split('\n')
    inside = set()
    for m in bulk_convert.MASK.finditer(text):
        if '\n' in m[0]:
            first = text.count('\n', 0, m.start())
            inside.update(range(first+1, first+m[0].count('\n')+1))
    result = []
    for n, row in enumerate(rows):
        free = not row.strip() and n not in inside and not (n and rows[n-1].endswith('\\'))
        result.append((masked[n], free, row))
    return result


def _structure(rows):
    """[(row, include target)], the depth of the body of the file and [(first row, last row)] of each group of
    conditions.

    A header whose first directive opens a group which its last directive closes has an include guard. Its
    body lies inside that group, at depth 1.
    """
    includes, opened, groups = [], [], []
    for n, (row, _, plain) in enumerate(rows):
        m = _DIRECTIVE.match(row)
        if not m:
            continue
        if m[1] in ('if', 'ifdef', 'ifndef'):
            opened.append(n)
        elif m[1] == 'endif' and opened:
            groups.append((opened.pop(), n))
        elif m[1] == 'include':
            # The masked row has no quoted name.
            target = _TARGET.match(plain)
            if target:
                includes.append((n, target[2]))
    directives = [n for n, (row, *_) in enumerate(rows) if _DIRECTIVE.match(row)]
    guard = bool(directives and (directives[0], directives[-1]) in groups
                 and re.match(r'[ \t]*#[ \t]*(?:ifndef|if[ \t]+!)', rows[directives[0]][0]))
    return includes, int(guard), groups


def _depths(rows):
    """The depth of braces at the start of each row and at the end of the text. Directives are no code."""
    result, depth, continued = [], 0, False
    for row, _, plain in rows:
        result.append(depth)
        directive = continued or bool(_DIRECTIVE.match(row))
        if not directive:
            depth += row.count('{')-row.count('}')
        continued = directive and plain.endswith('\\')
    return result+[depth]


def _outside(groups, row, base, after):
    """The row before which an include stands next to `row` at the depth of the body of the file.

    An include inside a group of conditions moves before the group or after its end.
    """
    around = sorted((g for g in groups if g[0] < row < g[1]), key=lambda g: g[0])
    # The outermost groups below the body depth belong to the file, such as its include guard.
    around = around[base:]
    if not around:
        return row+1 if after else row
    first, last = around[0]
    return last+1 if after else first


def _own(name, record, target):
    """Is the included header the header of the file: of the same name as the source or as its record?"""
    stem = target.replace('\\', '/').rsplit('/', 1)[-1].rsplit('.', 1)
    return len(stem) == 2 and stem[1].lower() in ('h', 'hpp', 'hh') and stem[0].lower() in (
        name.rsplit('/', 1)[-1].rsplit('.', 1)[0].lower(), record.rsplit('/', 1)[-1].rsplit('.', 1)[0].lower())


def places(text, name, record=''):
    """[(place, row before which the include stands, whether it follows an include)] in the order of PLACES.

    first: before the first include; own: after the include of the header of the same name; other: before the
    first other include; last: after the last include. Places which lead to the same row are given once. A
    header without includes has its place at the start of its body. An include within braces, such as one of
    an inline file inside a namespace, gives no place: the standard header cannot stand there.
    """
    rows = _rows(text)
    includes, base, groups = _structure(rows)
    depths = _depths(rows)
    includes = [(n, target) for n, target in includes if not depths[n]]
    found = []
    if includes:
        own = [n for n, target in includes if _own(name, record, target)]
        other = [n for n, target in includes if not _own(name, record, target)]
        wanted = [('first', includes[0][0], False), ('own', own[0] if own else None, True),
                  ('other', other[0] if other else None, False), ('last', includes[-1][0], True)]
        for place, row, after in wanted:
            if row is not None:
                found.append((place, _outside(groups, row, base, after), after))
    elif base:
        guard = next(n for n, (row, *_) in enumerate(rows) if _DIRECTIVE.match(row))
        # The guard opens with #ifndef and its #define follows.
        define = next((n for n in range(guard+1, len(rows)) if _DIRECTIVE.match(rows[n][0])), guard)
        found.append(('first', define+1, True))
    else:
        found.append(('first', 0, False))
    result, seen = [], set()
    for place, row, after in found:
        if _span(rows, row) not in seen:
            seen.add(_span(rows, row))
            result.append((place, row, after))
    return result


def _span(rows, row):
    """The rows between the code before a place and the code after it, which all stand for the same place."""
    low = row
    while low and not rows[low-1][0].strip():
        low -= 1
    high = row
    while high < len(rows) and not rows[high][0].strip():
        high += 1
    return low, high


def insert(text, row, after=False):
    """The text with the include before `row`. It takes a free line between the code before and after the
    place, the one next to the include which it follows or precedes. Without a free line it takes a line of
    its own, and a line directive gives the next line its number again.

    The empty row after the final line break is free, but it is no line: the include comes before it, so the
    text keeps its final line break, after which the register places write the stub at the end of the file."""
    rows, lines = _rows(text), text.split('\n')
    low, high = _span(rows, row)
    free = [n for n in range(low, high) if rows[n][1]]
    if free:
        n = free[0] if after else free[-1]
        end = n == len(lines)-1 and text.endswith('\n')
        return '\n'.join(lines[:n]+[LINE]+lines[n if end else n+1:])
    numbers = bulk_lines.numbering(text)
    added = [LINE]+([f'#line {numbers[row]}'] if row < len(lines) else [])
    return '\n'.join(lines[:row]+added+lines[row:])


def changes(text, target):
    """One replacement of whole lines which leads from the text to the target, or None."""
    rows, wanted = text.split('\n'), target.split('\n')
    first = 0
    while first < min(len(rows), len(wanted)) and rows[first] == wanted[first]:
        first += 1
    last, end = len(rows), len(wanted)
    while last > first and end > first and rows[last-1] == wanted[end-1]:
        last, end = last-1, end-1
    # The replaced lines grow until they occur once, so the edit applies at this place only.
    while True:
        old = '\n'.join(rows[first:last])+('\n' if last < len(rows) else '')
        if old and text.count(old) == 1 and text.startswith(old, sum(len(r)+1 for r in rows[:first])):
            return dict(old=old, new='\n'.join(wanted[first:end])+('\n' if last < len(rows) else ''))
        if last < len(rows):
            last, end = last+1, end+1
        elif first:
            first -= 1
        else:
            return None


# --- step --------------------------------------------------------------------------------------

def holders(image):
    """The file records of the original which hold a local stream object."""
    return {f'{s.scope[0]}:{s.scope[1]}' for s in image.symtab if s.name == OBJECT and s.binding == 0 and s.scope}


def _generated(image):
    """{file record: [(address, size)]} of the functions which the compiler adds for static objects and which the
    corpus can count. The static initialisation itself registers the destructor of the stream object with
    __dso_handle, which the original holds only as a local symbol, so the function judge never finds it equal."""
    result = {}
    for s in image.symtab:
        if (s.kind == 2 and s.section and s.size and s.scope and s.binding == 0
                and re.match(r'__tcf_\d+$|_GLOBAL__I_', s.name)):
            result.setdefault(f'{s.scope[0]}:{s.scope[1]}', []).append((s.value, s.size))
    return result


def candidates(snapshot, image):
    """[(unit, source name, expected bytes)] of compiling units whose original file holds the stream object
    while their object holds none, with the bytes of the open generated functions of the file.

    The units with the most of these bytes per byte of their object come first, since the time of a trial
    grows with the objects which it judges. A unit of a record which an installation takes from another unit,
    its generated module, comes last: its gain counts in the corpus only.
    """
    held, generated, taken, result = holders(image), _generated(image), bulk_install.selected(snapshot), []
    for key, unit in snapshot.units.items():
        build = snapshot.builds.get(key, {})
        name = unit['name'].removeprefix('src/')
        # A failed build has no object.
        if (unit['origin'] != 'reference' or unit['record'] not in held or build.get('status') != 'ok'
                or not name.endswith(_SOURCE)):
            continue
        text = snapshot.corpus.text(name)
        # A generated main source of joined sources has no text of its own: the tree writes it anew from its record.
        if not text or _STREAM.search(text):
            continue
        path = build['folder']/'unit.o'
        if any(s.name == OBJECT for s in ELF.read(path).symtab):
            continue
        value = sum(size for address, size in generated.get(unit['record'], ()) if address not in snapshot.exact)
        result.append((taken.get(unit['record'], key) != key, -value/max(path.stat().st_size, 1), key, name, value))
    return [row[2:] for row in sorted(result)]


def shared(snapshot, image, keys):
    """The header which most of these units include, at least SHARED, or None.

    No unit of a file without the stream object and no generated module may read it, whether it compiles or
    not: a unit which fails now would get the object once it compiles. At most UNITS units read it in all,
    those which its trial compiles. The trial must be able to write it.
    """
    held, count, refused = holders(image), Counter(), set()
    for key, unit in snapshot.units.items():
        # A landed unit compiles the files of the checkout, not those of the tree.
        if unit['origin'] == 'landed':
            continue
        try:
            files = {n for n in snapshot.corpus.closure(unit['name']) if n.startswith('src/') and n != unit['name']}
        except OSError:
            # A failing unit can lack its source, and then it reads no file.
            continue
        if unit['origin'] != 'reference' or unit['record'] not in held:
            refused |= files
        elif key in keys and snapshot.builds.get(key, {}).get('status') == 'ok':
            count.update(files)
    found = sorted(((n, name.removeprefix('src/')) for name, n in count.items() if n >= SHARED and name not in refused
                    and bulk._editable(name.removeprefix('src/'))), key=lambda row: (-row[0], row[1]))
    return next((name for _, name in found if len(snapshot.affected([name])) <= UNITS), None)


def _gain(snapshot, keys, scores):
    """New exact bytes of these units in a trial."""
    return sum(r[2] for key in keys for r in scores.get(key, ()) if r[3] == 'exact' and r[1] not in snapshot.exact)


def _offer(planner, target, text, name, place, row, after):
    """A proposal for one place, or None if it was made in vain before. Only the notes of the same text count."""
    new = insert(text, row, after)
    stamp = digest([target, new])
    if not planner.allowed(target, stamp):
        return None
    found = changes(text, new)
    if found is None:
        planner.note(target, stamp, place+': no unique place', final=True)
        return None
    return dict(id=target, place=place, stamp=stamp, changes={name: [found]})


def offers(snapshot, planner, units):
    """For each of these units, the first place which was not tried in vain. units: [(unit, source name)]."""
    result = []
    for key, name in units:
        text = snapshot.corpus.text(name)
        for place, row, after in places(text, name, snapshot.units[key].get('path', '')):
            item = _offer(planner, 'iostream:'+name, text, name, place, row, after)
            if item:
                result.append(dict(item, units=[key]))
                break
    return result


def _shared(snapshot, planner, keys):
    """The offer of a shared header for units without another place, or None. Once the header was tried in
    vain, no other header comes: the units which it reaches gained nothing at their own places either."""
    header = shared(snapshot, planner.image, keys)
    if not header:
        return None
    text = snapshot.corpus.text(header)
    for place, row, after in places(text, header)[:1]:
        item = _offer(planner, 'iostream:'+header, text, header, 'shared', row, after)
        if item:
            return dict(item, units=sorted(snapshot.affected([header])))
    return None


def _judge(snapshot, planner, items):
    """Try these offers in one compilation. Return those which make functions exact and lose none.

    The gate excuses the loss of a nearly equal function in a file which gains more. Here every loss refuses
    the place: the original compiles that function as it is, so the place is not the original one, and the
    next place can keep it.
    """
    merged = {name: rows for item in items for name, rows in item['changes'].items()}
    affected, builds, scores = bulk.trial(snapshot, merged, bulk.folder(snapshot.corpus.config, 'iostream'))
    missing, _ = bulk.lost(snapshot, affected, scores)
    kept = []
    for item in items:
        keys = [k for k in item['units'] if k in affected]
        own = {r[1] for k in keys for r in snapshot.scores.get(k, ()) if r[3] == 'exact'}
        lost = [a for a in own if a in missing]
        broken = [k for k in keys if builds[k]['status'] != 'ok' and snapshot.builds[k]['status'] == 'ok']
        gained = _gain(snapshot, keys, scores)
        if broken or lost:
            planner.note(item['id'], item['stamp'], f'{item["place"]}: loses {len(lost)} exact functions or breaks '
                                                    f'{len(broken)} files', final=True)
        elif gained <= 0:
            planner.note(item['id'], item['stamp'], f'{item["place"]}: no function becomes exact', final=True)
        else:
            kept.append(dict(item, gained=gained))
    return kept


def align(snapshot, planner):
    """Install the include where it makes functions exact and passes the gate. Return the number of files.

    A pass takes at most UNITS units in the order of candidates(). Each is tried at its places in their order,
    one place per compilation, until one makes functions exact and loses none. The gate then decides about all
    of them together. A shared header is offered once no unit has another place left.
    """
    open_ = [row for row in candidates(snapshot, planner.image) if row[2]]
    chosen, kept = [], []
    for key, name, _ in open_:
        if len(chosen) == UNITS:
            break
        if offers(snapshot, planner, [(key, name)]):
            chosen.append((key, name))
    header = None if chosen else _shared(snapshot, planner, {key for key, _, _ in open_})
    if not chosen and not header:
        return 0
    if header:
        log('Bulk stream objects to try in a shared header for', len(header['units']), 'units', flush=True)
    else:
        log('Bulk stream objects to try in', len(chosen), 'files', flush=True)
    with bulk.scoring(snapshot.corpus.config):
        if header:
            kept = _judge(snapshot, planner, [header])
        for _ in PLACES if chosen else ():
            items = offers(snapshot, planner, chosen)
            if not items:
                break
            found = _judge(snapshot, planner, items)
            kept += found
            done = {k for item in found for k in item['units']}
            chosen = [(k, n) for k, n in chosen if k not in done]
        if not kept:
            return 0
        accepted, rejected = bulk.accept(snapshot, [dict(id=i['id'], changes=i['changes']) for i in kept])
    for item in kept:
        reason = rejected.get(item['id'])
        # The gate gives no verdict on a proposal which it could not try alone. It comes again.
        if reason and 'not tried' not in reason:
            planner.note(item['id'], item['stamp'], f'{item["place"]}: {reason}', final=True)
    return len(accepted)
