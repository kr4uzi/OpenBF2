"""Build jobs of the bulk corpus: what a failing file holds back and when a reply got past its first error.

A unit which does not compile emits nothing. Its weight is the original code which no unit emits and which
the layout of the original places in its file record. A reply progresses a unit which still fails when no
error is left at or before the old first error in the order in which the compiler reads the unit. It must
not get there by deleting or excluding code.
"""
from collections import Counter, defaultdict
import json
import re

from match.layout import derive
from . import bulk, bulk_convert, bulk_lines, bulk_listing


# Version of the progress rule. It is part of the stamp of a build target, so a target which an earlier
# rule closed is offered again, once for each version.
RULE = 2
MACRO = re.compile(r'\b[A-Z][A-Z0-9_]{3,}\b')
_DEFINE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(?:[^\n]*\\\n)*[^\n]*', re.M)
_CONDITION = re.compile(r'[ \t]*#[ \t]*(if|endif)')
_NAME = re.compile(r'((?:\w+\s*(?:<[^<>;{}]*>\s*)?::\s*)*(?:operator\s*(?:\(\s*\)|[^\s\w(]+)|~?\w+))\s*$')
# The compilers print the include lines which lead to a file before the first message in it.
_TRACE = re.compile(r'^In file included from [^\n]*(?:\n[ \t]+from [^\n]*)*', re.M)
_FROM = re.compile(r'from (?:/checkout/(?:src/)?)?([\w./+-]+):(\d+)')
_RENAME = re.compile(r'^[ \t]*#[ \t]*line[ \t]+\d+[ \t]+"', re.M)
_GUARD = re.compile(r'\s*#[ \t]*ifndef[ \t]+(\w+)[ \t]*\n[ \t]*#[ \t]*define[ \t]+(\w+)')
_CONSTANT = re.compile(r'return(?:\s*\(?\s*(?:[-+]?[\d.][\w.]*|true|false|NULL|nullptr)?\s*\)?)?')
# A line is known by the shortest run of lines up to it which occurs once in its text, at most this long.
_RUN = 8


def held(image, snapshot):
    """{file record: whole bytes of the original functions which no unit emits and which the record would emit}.

    The layout of the original binds a function to one record, or names the candidate records of a function
    between the code of several. A candidate which has a compiling unit and no failing one did not emit it, so
    the others share it equally. A record whose share stays below one byte holds back nothing.
    """
    emitted = {row[1] for rows in snapshot.scores.values() for row in rows}
    # A record can have several units, such as a generated module beside its reference source.
    failing = {snapshot.units[k]['record'] for k, row in snapshot.builds.items() if row['status'] == 'failed'}
    compiling = {snapshot.units[k]['record'] for k, row in snapshot.builds.items() if row['status'] == 'ok'}-failing
    sizes, owners = {}, defaultdict(set)
    for row in derive(image)[0]:
        address = row['address']
        if not row['size'] or address in emitted:
            continue
        sizes[address] = max(row['size'], sizes.get(address, 0))
        if row['unit_candidates']:
            owners[address] |= {f'{c["table"]}:{c["index"]}' for c in json.loads(row['unit_candidates'])}
        elif row['unit_index'] != '':
            owners[address].add(f'{row["unit_table"]}:{row["unit_index"]}')
        elif row['emitted_index'] != '':
            owners[address].add(f'{row["symbol_table"]}:{row["emitted_index"]}')
    shares = defaultdict(float)
    for address, records in owners.items():
        records -= compiling
        for record in records:
            shares[record] += sizes[address]/len(records)
    return defaultdict(int, {record: int(share) for record, share in shares.items() if share >= 1})


def located(output, main, names=None):
    """errors() of a compiler output with the way of the compiler to each: [(path, line, detail, way)].

    way: [(file, line)] from the main source over the lines which include the next file to the error, or None
    where the output does not show it, as for a message in another file which follows no include lines. A
    message of the main source ends the include lines printed before; one which names another place does not.
    names: {file name in the messages: corpus name}.
    """
    from .bulk_work import errors
    output, names = output or '', names or {}
    marks = list(_TRACE.finditer(output))
    result, chain, inside = [], None, None
    for n, (start, end) in enumerate(zip([0]+[m.end() for m in marks], [m.start() for m in marks]+[len(output)])):
        if n:
            chain = [(names.get(name, name), int(line)) for name, line in _FROM.findall(marks[n-1][0])][::-1]
            inside = None
        for path, line, detail in errors(output[start:end], names):
            if chain is not None and inside in (None, path):
                inside, way = path, chain+[(path, line)]
            elif path == main:
                chain = inside = None
                way = [(path, line)]
            else:
                way = None
            result.append((path, line, detail, way))
    return result


def _places(text):
    """{line number which the compiler reports: text line from one}. A number given twice names its last line."""
    return {number: n for n, number in enumerate(bulk_lines.numbering(text), 1)}


def follow(text, changes, line):
    """The line of the changed text which stands at a line of the text.

    Lines added or removed above it move it. A replacement which covers its end puts it on the last line
    of the new part, so an error anywhere in a rewritten place still counts at that place.
    """
    end = text.find('\n', sum(len(row)+1 for row in text.split('\n')[:line-1]))
    end = len(text) if end < 0 else end
    for change in changes:
        if not change['old']:
            text, end = change['new'], max(0, len(change['new'])-1)
            continue
        start = text.index(change['old'])
        stop = start+len(change['old'])
        if stop <= end:
            end += len(change['new'])-len(change['old'])
        elif start <= end:
            end = start+max(0, len(change['new'])-1)
        text = text[:start]+change['new']+text[stop:]
    return text.count('\n', 0, end)+1


def moved(text, new, line):
    """The last line of the new text which holds a line of the text unchanged, or 0.

    The line is known by the shortest run of lines up to it which occurs once in the text, so a reply which
    moves the code of the line elsewhere moves the line with it.
    """
    rows, after = [r.strip() for r in text.split('\n')], [r.strip() for r in new.split('\n')]
    if not 0 < line <= len(rows):
        return 0
    for size in range(1, min(_RUN, line)+1):
        run = rows[line-size:line]
        if sum(rows[n:n+size] == run for n in range(len(rows)-size+1)) == 1:
            return max((n+size for n in range(len(after)-size+1) if after[n:n+size] == run), default=0)
    return 0


def _early(way, old):
    """Whether a place stands at or before another one in the order in which the compiler reads the unit."""
    for (name, line), (other, place) in zip(way, old):
        if (name, line) != (other, place):
            return name != other or line < place
    return True


def progress(before, after, changes, text, main, reads, names=None):
    """'' if a unit which still fails got past its old first error, otherwise the reason.

    before, after: the compiler output of the unit without and with the reply. changes: {source name: [change]}
    of the reply. text: the corpus text of a source name, None for other files. main: the source of the unit.
    reads: the sources which the unit reads with the reply. names: {file name in the messages: corpus name}.
    An error counts if it stands at or before the old first error in the order in which the compiler reads the
    unit, by the lines which include its file and by its own line. Where the output does not show the include
    lines of an error, the error counts if it stands in the file of the old first error at or before its place.
    """
    found, now = located(before, main, names), located(after, main, names)
    if not found or not now:
        return 'the compiler output names no error place'
    path, number, _, chain = found[0]
    if text(path) is not None and path not in reads:
        return 'the reply stops the unit from reading '+path
    for name, rows in changes.items():
        if len(_RENAME.findall(bulk.apply(text(name), rows)[0] or '')) > len(_RENAME.findall(text(name) or '')):
            return 'the reply names a file in a line directive, so its error places cannot be compared'
    views = {}

    def view(name):
        if name not in views:
            old = text(name)
            new = bulk.apply(old, changes[name])[0] if name in changes else old
            views[name] = old, new, _places(old) if old is not None else {}, _places(new) if new is not None else {}
        return views[name]

    def shifted(name, number):
        """The line of the new text which holds the code of an old line number."""
        old, new, places, _ = view(name)
        if old is None:
            return number
        line = places.get(number, number)
        return line if name not in changes else max(follow(old, changes[name], line), moved(old, new, line))

    place = shifted(path, number)
    old = chain and [(name, shifted(name, line)) for name, line in chain]
    for other, line, detail, way in now:
        if way and old:
            early = _early([(name, view(name)[3].get(n, n)) for name, n in way], old)
        else:
            early = other == path and view(other)[3].get(line, line) <= place
        if early:
            return f'an error remains at or before the old first error: {other}:{line}: {detail}'
    return ''


def _blank(m):
    return re.sub(r'[^\n]', ' ', m[0])


def _comment(m):
    return _blank(m) if m[0][0] == '/' else m[0]


def _parameters(header):
    """Index of the bracket which opens the last bracketed part of a function header, or -1."""
    depth = 0
    for n in range(header.rfind(')'), -1, -1):
        depth += {')': 1, '(': -1}.get(header[n], 0)
        if not depth:
            return n
    return -1


def _bodies(text):
    """[(function name, conditions around it, body)] of the function definitions of a text, in order.

    body: (Counter of its code lines outside the conditions in it, set of its code lines under them, its
    comments, 0 without a statement outside the conditions, 1 if those only return a constant, else 2).
    Lines are compared without comments and with single spaces. A lambda is no definition.
    """
    masked = bulk_convert.MASK.sub(_blank, text)
    plain = bulk_convert.MASK.sub(_comment, text).split('\n')
    depths, depth = [], 0
    for row in masked.split('\n'):
        m = _CONDITION.match(row)
        depth -= bool(m and m[1] == 'endif' and depth)
        depths.append(depth)
        depth += bool(m and m[1] == 'if')
    notes, line, seen = defaultdict(list), 0, 0
    for m in bulk_convert.MASK.finditer(text):
        if m[0][0] == '/':
            line += text.count('\n', seen, m.start())
            seen = m.start()
            notes[line].append(' '.join(m[0].split()))
    code = re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', _blank, masked, flags=re.M)
    rows = code.split('\n')
    result = []
    # The directives stay, so that each branch of a condition counts its own braces.
    for first, last, header in bulk_lines.functions(masked):
        # A constructor's initialisers follow its parameters.
        header = re.sub(r'\)\s*(?:const\s*)?:(?!:)[^;{}]*$', ')', header)
        before = header[:max(0, _parameters(header))].rstrip()
        m = _NAME.search(before)
        if not m or before.endswith(']'):
            continue
        base, own, under = depths[first], Counter(), set()
        for n in range(first, last+1):
            row = ' '.join(plain[n].split())
            if rows[n].strip() and re.search(r'\w', row):
                if depths[n] > base:
                    under.add(row)
                else:
                    own[row] += 1
        body = '\n'.join(rows[n] for n in range(first, last+1) if depths[n] <= base)
        statements = [s.strip() for s in re.split(r'[;{}]', body[body.find('{')+1:body.rfind('}')]) if s.strip()]
        weight = 2 if any(not _CONSTANT.fullmatch(s) for s in statements) else int(bool(statements))
        comments = [c for n in range(first, last+1) for c in notes[n]]
        result.append((re.sub(r'\s+', '', m[1]), base, (own, under, comments, weight)))
    return result


def _kept(function, before, after):
    """The reason why the new body of a function lost code of the old one, or ''."""
    own, _, comments, weight = before
    now, under, notes, left = after
    added = [c for c in notes if c not in comments]
    for row in own-now:
        if row in under:
            return f'the reply puts code of {function} under a preprocessor condition'
        if any(row in c for c in added):
            return f'the reply puts code of {function} into a comment'
    return 'the reply empties '+function if left < weight else ''


def deletion(changes, text, reads, original=None):
    """The reason why a reply deletes or excludes code which the compiler would see, or ''.

    reads: the sources which the units read with the reply. original: the image of the original program if
    every unit compiles with the reply, else None.
    Every function definition of a changed file must stay in its file or move to another changed file which
    a unit reads. In its file it must not move under a new preprocessor condition, unless every unit compiles
    and the original has no function of its name. No line of its body may move under a new condition in the
    body or into a new comment, and a body with statements must keep one which does more than return a
    constant. No file may define the include guard of another file which a unit reads.
    """
    old, new, defined = defaultdict(list), defaultdict(list), []
    for name, rows in sorted(changes.items()):
        before = text(name)
        after = bulk.apply(before, rows)[0]
        for result, value in ((old, before), (new, after)):
            for function, depth, body in _bodies(value or ''):
                result[function].append((name, depth, body))
        counts = [Counter({k: len(v) for k, v in definitions(value or '').items()}) for value in (before, after)]
        defined += [(name, macro) for macro in counts[1]-counts[0]]
    names = None
    for function, rows in old.items():
        left, pairs, lost = list(new[function]), [], []
        for row in rows:
            same = next((r for r in left if r[0] == row[0]), None)
            if same:
                left.remove(same)
                pairs.append((row, same, True))
            else:
                lost.append(row)
        for row in lost:
            other = next((r for r in left if r[0] in reads), None)
            if other is None:
                return 'the reply removes the definition of '+function
            left.remove(other)
            pairs.append((row, other, False))
        for (_, depth, body), (_, now, after), same in pairs:
            if same and now > depth:
                if original is not None and names is None:
                    names = {bulk_listing.qualified(s.name)[-1] for s in original.symtab if s.kind == 2 and s.section}
                last = function.split('::')[-1]
                if names is None or last in names or last.startswith('operator'):
                    return f'the reply puts {function} under a preprocessor condition'
            if reason := _kept(function, body, after):
                return reason
    guards = None
    for name, macro in defined:
        if guards is None:
            guards = {}
            for other in sorted(reads):
                m = _GUARD.match(bulk_convert.MASK.sub(_blank, text(other) or ''))
                if m and m[1] == m[2]:
                    guards.setdefault(m[1], other)
        if guards.get(macro, name) != name:
            return f'the reply defines the include guard of {guards[macro]}'
    return ''


def definitions(text):
    """{macro: [(first line, last line)]} of the macro definitions of a text, lines from one."""
    result = defaultdict(list)
    for m in _DEFINE.finditer(bulk_convert.MASK.sub(_blank, text)):
        first = text.count('\n', 0, m.start())+1
        result[m[1]].append((first, first+m[0].count('\n')))
    return result


def grouped(found, limit):
    """Compiler errors, equal messages in one line with their count, in the order of their first place."""
    groups = defaultdict(list)
    for path, line, detail in found:
        groups[path, detail].append(line)
    rows = []
    for (path, detail), lines in list(groups.items())[:limit]:
        more = '' if len(lines) == 1 else (f' [{len(lines)} times, lines {", ".join(map(str, lines[:8]))}'
                                           + (', ...]' if len(lines) > 8 else ']'))
        rows.append(f'{path}:{lines[0]}: {detail}{more}')
    if len(groups) > limit:
        rest = list(groups.values())[limit:]
        rows.append(f'... {len(rest)} more messages, {sum(map(len, rest))} errors')
    return '\n'.join(rows)
