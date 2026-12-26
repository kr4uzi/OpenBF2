"""The good part of a match reply which failed as a whole.

An edit which does not apply, a compile error or a function which matched and broke rejects a reply with
all its blocks, also those which were right. Each rule leaves out the blocks which the failure names. The
rest is tried again and passes the same judge as any reply.
"""
import re

from . import bulk


# Trials of one reply after its own. Each one compiles the unit again.
TRIALS = 3
_APPLY = 'edit does not apply: '
_COMPILE = re.compile(r'does not compile: ([\w./+-]+):\d+: ')
_BROKEN = 'breaks functions which matched: '


def blocks(changes):
    """The blocks of the changes in the order of the reply."""
    return [change for rows in changes.values() for change in rows]


def places(corpus, changes):
    """[(block, file, first line, last line)] of the blocks which can be placed in the corpus, zero-based.

    A search text is placed at each place where it occurs. A text which does not occur is placed by its first
    line which occurs once in the file.
    """
    result = []
    for name, rows in changes.items():
        text = corpus.text(name) or ''
        lines = [line.strip() for line in text.split('\n')]
        for change in rows:
            old = change['old'] or ''
            own = old.rstrip('\n').split('\n')
            starts = [m.start() for m in re.finditer(re.escape(old), text)] if old else []
            for start in starts:
                first = text.count('\n', 0, start)
                result.append((change, name, first, first+len(own)-1))
            if starts:
                continue
            for n, line in enumerate(own):
                if line.strip() and lines.count(line.strip()) == 1:
                    first = lines.index(line.strip())-n
                    result.append((change, name, first, first+len(own)-1))
                    break
    return result


def inside(where, bodies):
    """The blocks of where which lie in one of the bodies [(file, first line, last line)], each once."""
    result = []
    for change, name, first, last in where:
        if (any(name == file and first <= end and start <= last for file, start, end in bodies)
                and not any(change is c for c in result)):
            result.append(change)
    return result


def without(changes, left):
    """The changes without the blocks of left, files without blocks removed."""
    result = {name: [c for c in rows if not any(c is d for d in left)] for name, rows in changes.items()}
    return {name: rows for name, rows in result.items() if rows}


def fault(corpus, changes, detail, bodies):
    """The blocks which the failure in detail names. bodies(function) gives [(file, first line, last line)].

    An edit which does not apply names its blocks and the files which the trial refuses. A compile error
    names a file, so all blocks of that file go. A function which matched and broke loses the blocks
    nearest to its body in its own file: the compiler carries its choices from one function to the next.
    """
    if detail.startswith(_APPLY):
        refused = set(detail[len(_APPLY):].split('; '))
        return [c for name, rows in changes.items()
                for c in (rows if name in refused else bulk.apply(corpus.text(name), rows)[1])]
    found = _COMPILE.match(detail)
    if found:
        return list(changes.get(found[1], ()))
    if not detail.startswith(_BROKEN):
        return []
    where, result = places(corpus, changes), []
    for name in detail[len(_BROKEN):].split(', '):
        near = [(max(0, start-last, first-end), change) for file, start, end in bodies(name)
                for change, other, first, last in where if other == file]
        if near:
            closest = min(distance for distance, _ in near)
            result += [change for distance, change in near if distance == closest]
    return result
