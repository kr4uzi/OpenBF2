"""Restore the original line numbers of assertions without a worker.

An assertion compiles its line number into the code. The original states that number, so a function
which differs only by one constant shift of those numbers needs a line directive and nothing else.
"""
from bisect import bisect_right
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import re

from match import ELF
from . import bulk, bulk_convert, bulk_listing
from .util import digest


_NUMBER = re.compile(r'^movl \$(0x[0-9a-f]+), (.+)$')
_LINE = re.compile(r'^[ \t]*#[ \t]*line[ \t]+(\d+)')
_ASSERTS = re.compile(r'assert|__LINE__', re.I)
_LIMIT = 4000
# A directive with its continued lines.
_DIRECTIVE = r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*'
_CONDITION = re.compile(r'[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b')


def shift(original, current):
    """(shift, [current numbers]) if equal instructions differ only by one shift, else None."""
    if len(original) != len(current):
        return None
    numbers, shifts = [], set()
    for a, b in zip(original, current):
        if a == b:
            continue
        x, y = _NUMBER.match(a), _NUMBER.match(b)
        if not x or not y or x[2] != y[2]:
            return None
        shifts.add(int(x[1], 16)-int(y[1], 16))
        numbers.append(int(y[1], 16))
    if len(shifts) != 1 or not 0 < abs(min(shifts)) < _LIMIT:
        return None
    return shifts.pop(), numbers


def numbering(text):
    """The number the compiler gives to each line of the text."""
    result, number = [], 1
    for line in text.split('\n'):
        result.append(number)
        m = _LINE.match(line)
        number = int(m[1]) if m else number+1
    return result


def functions(text):
    """[(first line, last line, header)] of function bodies, as zero-based line indexes.

    Directives are not code. Each branch of a condition counts its own braces: at #elif and #else the count
    returns to what it was at the #if, and after #endif it is that of the branch which leaves the most blocks
    open, of several the last. So the bodies of every branch are listed, and a body which each branch opens and
    which closes after #endif is listed once.
    """
    masked = bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
    code = re.sub(_DIRECTIVE, lambda m: re.sub(r'[^\n]', ' ', m[0]), masked, flags=re.M)
    starts = [0]+[m.end() for m in re.finditer('\n', masked)]
    result, stack, begin, branches = [], [], 0, []
    for m in re.finditer(_DIRECTIVE+'|[{};]', masked, re.M):
        c, n = m[0], m.start()
        if c not in ('{', '}', ';'):
            condition = _CONDITION.match(c)
            if condition and condition[1] in ('if', 'ifdef', 'ifndef'):
                # The count at the #if and the counts at the ends of the branches before the present one.
                branches.append((list(stack), []))
            elif condition and branches and condition[1] in ('elif', 'else'):
                branches[-1][1].append(stack)
                stack = list(branches[-1][0])
            elif condition and branches and condition[1] == 'endif':
                stack = max(reversed(branches.pop()[1]+[stack]), key=len)
            continue
        if c == '{':
            header = code[begin:n]
            inside = any(kind == 'body' for kind, *_ in stack)
            body = not inside and re.search(r'\)\s*(?:const\b\s*)?(?::[^;{}]*)?$|\)[^;{}()=]*$', header) is not None
            first = begin+len(header)-len(header.lstrip())
            stack.append(('body' if body else 'other', first, header.strip()))
        elif c == '}' and stack:
            kind, first, header = stack.pop()
            if kind == 'body':
                result.append((bisect_right(starts, first)-1, bisect_right(starts, n)-1, header))
        if not any(kind == 'body' for kind, *_ in stack):
            begin = m.end()
    return result


def directives(text, wanted):
    """Changes which move whole functions. wanted: {function name: (shift, numbers)}."""
    rows, numbers = text.split('\n'), numbering(text)
    found = functions(text)
    shifts = {}
    for name, (amount, places) in wanted.items():
        method = bulk_listing.qualified(name)[-1]
        for n, (first, last, header) in enumerate(found):
            if (re.search(r'(?<![\w~])'+bulk_listing.spelling(method)+r'\s*\(', header)
                    and all(any(numbers[k] == p for k in range(first, last+1)) for p in places)):
                shifts[n] = amount
    changes, active = [], 0
    for n, (first, last, header) in enumerate(found):
        if n in shifts:
            amount = shifts[n]
        elif _ASSERTS.search('\n'.join(rows[first:last+1])):
            amount = 0
        else:
            continue
        # A directive already present before this function restarts the numbering.
        if amount == active:
            continue
        stop = first+1
        while stop <= last and text.count('\n'.join(rows[first:stop])+'\n') != 1:
            stop += 1
        old = '\n'.join(rows[first:stop])+'\n'
        if text.count(old) != 1:
            return []
        changes.append(dict(old=old, new=f'#line {numbers[first]+amount}\n'+old))
        active = amount
    return changes if shifts else []


def candidates(snapshot, original):
    """{source name: {function: (shift, numbers)}} for functions of equal length."""
    pending = []
    for key, rows in snapshot.scores.items():
        unit = snapshot.units[key]
        if unit['origin'] != 'reference':
            continue
        rows = [r for r in rows if r[0] and r[1] not in snapshot.exact and r[4] >= 75]
        name = unit['name'].removeprefix('src/')
        if rows and _ASSERTS.search(snapshot.corpus.text(name) or ''):
            pending.append((name, snapshot.builds[key]['folder']/'unit.o', rows))

    def examine(item):
        name, path, rows = item
        image = ELF.read(path)
        symbols = {s.name: s for s in image.symtab if s.kind == 2 and s.section}
        result = {}
        for function, address, size, _, _ in rows:
            symbol = symbols.get(function)
            if symbol is None or symbol.size != size:
                continue
            found = shift(original.listing(address, size), bulk_listing.candidate(image, path, symbol))
            if found:
                result[function] = found
        return name, result
    result = defaultdict(dict)
    with ThreadPoolExecutor(4) as pool:
        for name, found in pool.map(examine, pending):
            result[name].update(found)
    return {k: v for k, v in result.items() if v}


def align(snapshot, planner):
    """Install every directive set which passes the gate. Return the number of changed files."""
    from .bulk_work import boxed
    if (box := boxed(snapshot)) and box.over():
        # The time box of the pass is used up. The next pass goes on.
        return 0
    proposals = []
    for name, wanted in sorted(candidates(snapshot, planner.original).items()):
        text = snapshot.corpus.text(name)
        stamp = digest([text, sorted(wanted)])
        if not planner.allowed('lines:'+name, stamp):
            continue
        changes = directives(text, wanted)
        if changes:
            proposals.append((dict(id='lines:'+name, changes={name: changes}), stamp))
        else:
            planner.note('lines:'+name, stamp, 'no unique place')
    accepted, rejected = bulk.accept(snapshot, [p for p, _ in proposals])
    for item, stamp in proposals:
        if item['id'] in rejected:
            planner.note(item['id'], stamp, rejected[item['id']])
    return len(accepted)
