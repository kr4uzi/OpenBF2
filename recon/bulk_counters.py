"""Restore volatile reference counters without a worker.

The original of some addRef methods loads, increments and stores the counter separately. The compiler
does this for a volatile member and joins the steps for a plain one. Each class is judged on its own code.
"""
from collections import defaultdict
import re

from match import ELF
from . import bulk, bulk_lines, bulk_listing
from .util import digest


_LOAD = re.compile(r'^movl (0x[0-9a-f]+)\((%\w+)\), (%\w+)$')
_RELEASE = re.compile(r'(?<![\w.>])(?:const\s+)?int\s+(\w+)\s*=\s*--(\w+)\s*;')


def separate(rows):
    """True if a counter is loaded into a register, incremented there and stored back."""
    for a, b, c in zip(rows, rows[1:], rows[2:]):
        m = _LOAD.match(a)
        if m and b == 'incl '+m[3] and c == f'movl {m[3]}, {m[1]}({m[2]})':
            return True
    return False


def joined(rows):
    return any(re.match(r'^incl 0x[0-9a-f]+\(%\w+\)$', r) for r in rows)


def _unique(text, rows, first, last):
    """Smallest block of whole lines ending at last which occurs once."""
    while first >= 0:
        old = '\n'.join(rows[first:last+1])+'\n'
        if text.count(old) == 1:
            return old
        first -= 1
    return None


def changes(texts, owner):
    """{file: [change]} for one class. texts: {file: text} of the files which can define it."""
    member, result = None, defaultdict(list)
    bodies = []
    for name, text in texts.items():
        rows = text.split('\n')
        spans = [(f, l) for f, l, names in _classes(text) if owner in names]
        for first, last, header in bulk_lines.functions(text):
            method = re.search(r'(?:(\w+)\s*::\s*)?(addRef|release)\s*\(\s*(?:void)?\s*\)', header)
            if method and (method[1] == owner or not method[1] and any(f-1 <= first <= l-1 for f, l in spans)):
                body = '\n'.join(rows[first:last+1])
                bodies.append((name, first, last))
                if method[2] == 'addRef' and (m := re.search(r'\+\+\s*(\w+)|(\w+)\s*\+\+', body)):
                    member = m[1] or m[2]
    if not member:
        return {}
    declared = False
    for name, text in texts.items():
        rows = text.split('\n')
        for first, last, names in _classes(text):
            if owner not in names:
                continue
            for n in range(first-1, last):
                m = re.match(r'^(\s*(?:/\*.*?\*/\s*)?)((?:unsigned\s+)?(?:int|long)\s+'+member+r'\s*;.*)$', rows[n])
                if m:
                    old = _unique(text, rows, n, n)
                    if old is None:
                        return {}
                    result[name].append(dict(old=old, new=old[:-len(rows[n])-1]+m[1]+'volatile '+m[2]+'\n'))
                    declared = True
    if not declared:
        return {}
    for name, first, last in bodies:
        text = texts[name]
        rows = text.split('\n')
        for n in range(first, last+1):
            m = _RELEASE.search(rows[n])
            if m and m[2] == member:
                line = _RELEASE.sub(lambda q: f'int {q[1]} = {q[2]}; --{q[1]}; {q[2]} = {q[1]};', rows[n])
                old = _unique(text, rows, n, n)
                if old is None:
                    return {}
                result[name].append(dict(old=old, new=old[:-len(rows[n])-1]+line+'\n'))
    return dict(result)


def _classes(text):
    from .bulk_work import _records
    return _records(text)


def align(snapshot, planner):
    """Propose the counter of every class whose original code shows the separate form."""
    from .bulk_work import boxed
    if (box := boxed(snapshot)) and box.over():
        # The time box of the pass is used up. The next pass goes on.
        return 0
    corpus, proposals, seen = snapshot.corpus, [], set()
    for key, scored in snapshot.scores.items():
        unit = snapshot.units[key]
        wanted = [r for r in scored if r[0].endswith('6addRefEv') and r[3] != 'exact' and r[1] not in snapshot.exact]
        if unit['origin'] != 'reference' or not wanted:
            continue
        path = snapshot.builds[key]['folder']/'unit.o'
        image = ELF.read(path)
        symbols = {s.name: s for s in image.symtab if s.kind == 2 and s.section}
        for name, address, size, _, _ in wanted:
            parts = bulk_listing.qualified(name)
            if name in seen or len(parts) < 2 or name not in symbols:
                continue
            seen.add(name)
            if not (separate(planner.original.listing(address, size))
                    and joined(bulk_listing.candidate(image, path, symbols[name]))):
                continue
            texts = {}
            for path_ in sorted(corpus.closure(unit['name'])):
                text = corpus.text(path_.removeprefix('src/')) if path_.startswith('src/') else None
                if text and re.search(r'\b'+parts[-2]+r'\b', text):
                    texts[path_.removeprefix('src/')] = text
            stamp = digest([name, sorted(digest([k, v]) for k, v in texts.items())])
            if not planner.allowed('counter:'+name, stamp):
                continue
            found = changes(texts, parts[-2])
            if found:
                proposals.append((dict(id='counter:'+name, changes=found), stamp))
            else:
                planner.note('counter:'+name, stamp, 'no unique declaration', final=True)
    if not proposals:
        return 0
    accepted, rejected = bulk.accept(snapshot, [p for p, _ in proposals])
    for item, stamp in proposals:
        if item['id'] in rejected:
            planner.note(item['id'], stamp, rejected[item['id']])
    return len(accepted)
