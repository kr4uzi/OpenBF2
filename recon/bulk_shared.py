"""Settle causes which many functions share without a worker: names the original does not hold.

The judge counts a relocation as equal only if the original holds the name of its target. A function which refers
to a global or weak name the original lacks can never be exact, whatever its instructions are. The census counts
these names in the cached objects of the last measurement. A written destructor stores the virtual table of its
class, and the derived destructors which the compiler expands in place keep that store. A class whose table and
destructors the original lacks had no written destructor there, so its written empty destructor is removed.
Where the original's code, equal to the function up to a reference to an absent name, refers to one held name at
every such place, in two functions or at most of the places, the absent name is renamed. Each edit passes the
strict gate alone.
"""
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
from copy import copy
import re

from match import ELF, Unusable
from . import bulk, bulk_convert, bulk_listing, bulk_plan
from .output import status as log
from .util import digest


# A trial compiles every unit which includes the changed file. A candidate which more units include is first tried
# on the units whose functions use its names, and the gate then compiles only the others. Below this bound the
# whole trial is as quick as the first part.
PROBE_UNITS = 8
# Units which the trials of one pass may compile. A unit took 0.8 seconds of two compile workers and 2 seconds of
# the judge, so a pass stays under twenty minutes. The first candidate of a pass is tried whatever its size.
PASS_UNITS = 400

_HEAD = re.compile(r'\b(?:class|struct|union)\s+(?:\w+\s+)*?(\w+)\s*(?::(?!:)[^;{}]*)?$')
_NAMESPACE = re.compile(r'\bnamespace\s*(\w*)\s*$')
_PREFIX = re.compile(r'(?:\b(?:virtual|inline)\s+)*$')
_GUARD = re.compile(r'\s*#\s*(?:ifndef\s+(\w+)|if\s*!\s*defined\s*\(?\s*(\w+)\s*\)?)\s*')


def census(snapshot, names):
    """{name: (functions {address: size}, unit keys)} of the names which the judge cannot find.

    A function counts under every name which one of its scored copies uses. Exact functions are left out.
    """
    result = defaultdict(lambda: ({}, set()))
    for key, rows in sorted(snapshot.scores.items()):
        used = names.functions(ELF.read(snapshot.builds[key]['folder']/'unit.o'))
        for name, address, size, _, _ in rows:
            if address in snapshot.exact:
                continue
            for other in used.get(name, ()):
                functions, units = result[other]
                functions[address] = size
                units.add(key)
    return dict(result)


def blocked(found, names):
    """{address: size} of the functions which use a name that the original does not hold at all."""
    result = {}
    for name, (functions, _) in found.items():
        if names.kind(name) == 'absent':
            result.update(functions)
    return result


# --- classes -----------------------------------------------------------------------------------

def symbols(parts):
    """The virtual table and the three destructors of the class with these name components."""
    inner = ''.join(f'{len(p)}{p}' for p in parts)
    return ('_ZTV'+(f'N{inner}E' if len(parts) > 1 else inner), *(f'_ZN{inner}D{n}Ev' for n in '012'))


def owner(symbol):
    """Name components of the class whose virtual table or destructor the symbol names, or None.

    Templates and classes in anonymous namespaces are left out.
    """
    starts = [n for prefix, n in (('_ZTVN', 5), ('_ZTV', 4), ('_ZN', 3)) if symbol.startswith(prefix)]
    parts, n = [], starts[0] if starts else len(symbol)
    while n < len(symbol) and symbol[n].isdigit():
        end = n
        while end < len(symbol) and symbol[end].isdigit():
            end += 1
        size = int(symbol[n:end])
        parts.append(symbol[end:end+size])
        n = end+size
    if not parts or any(p.startswith('_GLOBAL__N') for p in parts) or symbol not in symbols(parts):
        return None
    return tuple(parts)


def masked(text):
    """The text with comments, literals and directive lines blanked. Offsets and line breaks stay."""
    text = bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
    return re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.M)


def blocks(text):
    """[(open, close, kind, name components)] of the brace blocks in a masked text.

    kind is 'namespace', 'extern' (a linkage block), 'class' or 'other'. The components are the enclosing
    namespaces and classes, then the name of the block. A block in a function body, a template or an anonymous
    namespace has no components (None), because no candidate can name it.
    """
    result, stack, begin = [], [], 0
    for m in re.finditer(r'[{};]', text):
        if m[0] == '{':
            header = text[begin:m.start()]
            outer = stack[-1][2] if stack else ()
            head = _HEAD.search(header)
            space = _NAMESPACE.search(header)
            if space:
                kind = 'namespace'
            elif re.search(r'\bextern\s*$', header):
                kind = 'extern'
            else:
                kind = 'class' if head else 'other'
            if outer is None:
                scope = None
            elif space:
                scope = outer+(space[1],) if space[1] else None
            elif kind == 'extern':
                scope = outer
            elif head:
                scope = None if re.search(r'\btemplate\s*<', header) else outer+(head[1],)
            else:
                scope = None
            stack.append((m.start(), kind, scope))
        elif m[0] == '}' and stack:
            start, kind, scope = stack.pop()
            result.append((start, m.start(), kind, scope))
        begin = m.end()
    return result


def classes(text):
    """[(open, close, name components)] of the class definitions in a masked text, as blocks() names them."""
    return [(start, close, scope) for start, close, kind, scope in blocks(text) if kind == 'class']


def written(text, spans, parts):
    """[(start, end, form)] of the written destructors of one class in a masked text.

    form is 'plain' or 'virtual' for a definition in the class body whose body holds nothing, else 'other'. A
    definition outside the class body counts as 'other' whatever its namespace.
    """
    name = re.escape(parts[-1])
    result = []
    for m in re.finditer(r'(?<![\w>.:~])~\s*'+name+r'\s*\(', text):
        inside = [s for s in spans if s[0] < m.start() < s[1]]
        if not inside or max(inside)[2] != parts:
            continue
        prefix = _PREFIX.search(text[max(0, m.start()-200):m.start()])[0]
        body = re.compile(r'\s*(?:void\s*)?\)\s*\{').match(text, m.end())
        close = bulk_convert.close(text, body.end()-1, '{', '}') if body else -1
        if close > 0 and not text[body.end():close].strip():
            result.append((m.start()-len(prefix), close+1, 'virtual' if 'virtual' in prefix else 'plain'))
        else:
            result.append((m.start(), m.end(), 'other'))
    for m in re.finditer(r'\b'+name+r'\s*::\s*~\s*'+name+r'\s*\(', text):
        result.append((m.start(), m.end(), 'other'))
    return result


def removal(text, start, end):
    """A change which removes text[start:end] and keeps every line break, with whole lines which occur once."""
    first = text.rfind('\n', 0, start)+1
    last = text.find('\n', end)
    last = len(text) if last < 0 else last
    while text.count(text[first:last]) != 1:
        if first == 0:
            return None
        first = text.rfind('\n', 0, first-1)+1
    return dict(old=text[first:last], new=text[first:start]+'\n'*text.count('\n', start, end)+text[end:last])


def candidates(snapshot, names, found):
    """Written empty destructors for which the census gives evidence: not virtual ones first, then by blocked bytes.

    Evidence is a function which refers to the virtual table or a destructor of the class while the original holds
    none of these names, and exactly one written destructor of the class in the files its reference units include.
    """
    corpus, owners, parsed, result = snapshot.corpus, defaultdict(lambda: ({}, set())), {}, []
    for name, (functions, units) in found.items():
        parts = owner(name) if names.kind(name) == 'absent' else None
        if parts and not any(s in names.held or s in names.local for s in symbols(parts)):
            owners[parts][0].update(functions)
            owners[parts][1].update(units)
    for parts, (functions, units) in sorted(owners.items()):
        files = set()
        for key in units:
            if snapshot.units[key]['origin'] == 'reference':
                files |= {n.removeprefix('src/') for n in corpus.closure(snapshot.units[key]['name'])
                          if n.startswith('src/')}
        entries = []
        for file in sorted(files):
            if file not in parsed:
                text = corpus.text(file) or ''
                blank = masked(text)
                parsed[file] = text, blank, classes(blank)
            text, blank, spans = parsed[file]
            entries += [(file, *row) for row in written(blank, spans, parts)]
        if len(entries) != 1 or entries[0][3] == 'other':
            continue
        file, start, end, form = entries[0]
        change = removal(parsed[file][0], start, end)
        if change:
            ident = 'destructor:'+'::'.join(parts)
            result.append(dict(id=ident, file=file, changes={file: [change]}, virtual=form == 'virtual',
                               functions=functions, units=units, stamp=digest([parsed[file][0], ident, change])))
    result.sort(key=lambda c: (c['virtual'], -sum(c['functions'].values()), c['id']))
    return result


# --- renames -----------------------------------------------------------------------------------

def split(symbol):
    """(prefix, name components, suffix) of a C name or of an Itanium name of plain components, else None.

    The suffix holds the parameter types of a function and is empty for a variable. Special names, templates,
    constructors, destructors, operators, the standard library and anonymous namespaces give None.
    """
    if not symbol.startswith('_Z'):
        return ('', (symbol,), '') if re.fullmatch(r'[A-Za-z_]\w*', symbol) else None
    nested = re.match(r'_ZN[KV]*', symbol)
    n, parts = nested.end() if nested else 2, []
    while symbol[n:n+1].isdigit() and (nested or not parts):
        size = re.match(r'\d+', symbol[n:])[0]
        parts.append(symbol[n+len(size):n+len(size)+int(size)])
        n += len(size)+int(size)
    if nested:
        if symbol[n:n+1] != 'E':
            return None
        n += 1
    if not parts or any(p.startswith('_GLOBAL__N') or not re.fullmatch(r'[A-Za-z_]\w*', p) for p in parts):
        return None
    return symbol[:nested.end() if nested else 2], tuple(parts), symbol[n:]


def form(name, other):
    """How the corpus can turn the name into the other: 'scope', 'member' or None.

    'scope': both have the same scope and type and only the identifier differs. 'member': a variable at namespace
    scope becomes a static data member of a class in the same namespace.
    """
    a, b = split(name), split(other)
    if not a or not b:
        return None
    if a[0] == b[0] and a[2] == b[2] and a[1][:-1] == b[1][:-1] and a[1][-1] != b[1][-1]:
        return 'scope'
    if a[0] in ('', '_ZN') and b[0] == '_ZN' and a[2] == b[2] == '' and b[1][:-2] == a[1][:-1]:
        return 'member'
    return None


def places(snapshot, image, found, wanted):
    """{name: Counter} of the places where functions refer to the wanted names, by the original's answer there and
    the original's address of the function.

    A place is a relocation. It lies beside the original if every plain byte of its function, from the start to the
    end of the instruction which holds the place, is the original's byte at the same offset. The original's answer
    is the set of global and weak names at the address which the judge computes for the field, empty if there is
    none. A place which does not lie beside the original counts under None.
    """
    held = defaultdict(set)
    for s in image.symtab:
        if s.name and s.section and s.binding in (1, 2) and s.kind in (1, 2):
            held[s.value].add(s.name)
    for address, name in image.plt.items():
        held[address].add(name)
    result = defaultdict(Counter)
    for key in sorted(set().union(*(found[n][1] for n in wanted))):
        path = snapshot.builds[key]['folder']/'unit.o'
        obj = ELF.read(path)
        scored = {r[0]: r for r in snapshot.scores[key] if r[1] not in snapshot.exact}
        functions = defaultdict(list)
        for s in obj.symtab:
            if s.kind == 2 and s.section and s.name in scored:
                functions[s.section].append((s.value, s.size, s.name))
        for index, listed in sorted(functions.items()):
            listed.sort()
            starts = [f[0] for f in listed]
            fields = [r for r in obj.relocations.get(index, ()) if r.kind in (1, 2)]
            offsets = sorted(r.offset for r in fields)
            hits = defaultdict(list)
            for r in fields:
                n = bisect_right(starts, r.offset)-1
                if r.symbol.name in wanted and n >= 0 and r.offset < listed[n][0]+listed[n][1]:
                    hits[listed[n]].append(r)
            for (value, size, function), refs in sorted(hits.items()):
                address, width = scored[function][1], scored[function][2]
                try:
                    old = image.bytes(*image.at(address, width), width)
                except Unusable:
                    for r in refs:
                        result[r.symbol.name][None, address] += 1
                    continue
                new = obj.bytes(index, value, size)
                begins = [a for a, _ in bulk_listing._dump(path, value, value+size, obj.section(index).name)]
                inside = offsets[bisect_left(offsets, value):bisect_left(offsets, value+size)]
                mask = {o-value+k for o in inside for k in range(4)}
                common = min(len(old), size)
                differs = next((i for i in range(common) if i not in mask and old[i] != new[i]), common)
                for r in refs:
                    n = bisect_right(begins, r.offset)
                    last = (begins[n] if n < len(begins) else value+size)-value
                    if not n or last > differs:
                        result[r.symbol.name][None, address] += 1
                        continue
                    o = r.offset-value
                    addend = int.from_bytes(new[o:o+4], 'little', signed=True)
                    target = int.from_bytes(old[o:o+4], 'little')+(address+o if r.kind == 2 else 0)
                    result[r.symbol.name][frozenset(held.get((target-addend) & 0xffffffff, ())), address] += 1
    return dict(result)


def dictated(evidence):
    """{name: the original's name} which the places beside the original dictate.

    Every place beside the original names one and the same name, and these places lie in two functions or are more
    than half of all places of the name.
    """
    result = {}
    for name, rows in evidence.items():
        beside = {(a, f): n for (a, f), n in rows.items() if a is not None}
        seen = {a for a, _ in beside}
        if len(seen) == 1 and len(next(iter(seen))) == 1 and (
                len({f for _, f in beside}) > 1 or 2*sum(beside.values()) > sum(rows.values())):
            result[name] = min(next(iter(seen)))
    return result


def sources(corpus):
    """{name: text} of every source of the corpus tree."""
    base = corpus.root/'src'
    names = sorted(p.relative_to(base).as_posix() for p in base.rglob('*') if p.suffix in bulk.SUFFIXES)
    return {name: corpus.text(name) for name in names}


def rewrite(text, replacements):
    """[change] which put each new text in the place of text[start:end], or None.

    Each change holds whole lines which occur once. Changes whose lines meet are joined.
    """
    spans = []
    for start, end, new in sorted(replacements):
        first = text.rfind('\n', 0, start)+1
        last = text.find('\n', end)
        last = len(text) if last < 0 else last
        while text.count(text[first:last]) != 1:
            if first == 0:
                return None
            first = text.rfind('\n', 0, first-1)+1
        if spans and first <= spans[-1][1]:
            spans[-1] = (spans[-1][0], max(last, spans[-1][1]), spans[-1][2]+[(start, end, new)])
        else:
            spans.append((first, last, [(start, end, new)]))
    changes = []
    for first, last, rows in spans:
        new, at = '', first
        for start, end, part in rows:
            new, at = new+text[at:start]+part, end
        changes.append(dict(old=text[first:last], new=new+text[at:last]))
    result, stale = bulk.apply(text, changes)
    return None if stale or result != _replaced(text, replacements) else changes


def _replaced(text, replacements):
    result, at = '', 0
    for start, end, new in sorted(replacements):
        result, at = result+text[at:start]+new, end
    return result+text[at:]


def _word(name):
    return re.compile(r'(?<![\w$])'+re.escape(name)+r'(?![\w$])')


def _uses(texts, word):
    """{file: (masked text, offsets in code, offsets in directive lines)} of the files which write the word.

    Comments and literals do not count.
    """
    result, pattern = {}, _word(word)
    for file, text in sorted(texts.items()):
        if text and word in text:
            plain = bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
            blank = masked(text)
            code = [m.start() for m in pattern.finditer(blank)]
            directives = [m.start() for m in pattern.finditer(plain) if not blank[m.start()].strip()]
            if code or directives:
                result[file] = blank, code, directives
    return result


def conditions(text):
    """[(start, end, directive)] of the conditional groups of a text from #if to #endif, but for its include guard."""
    plain = bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
    lines = list(re.finditer(r'^[ \t]*#[ \t]*(\w+)[^\n]*', plain, flags=re.M))
    result, stack = [], []
    for n, m in enumerate(lines):
        if m[1] in ('if', 'ifdef', 'ifndef'):
            stack.append(n)
        elif m[1] == 'endif' and stack:
            k = stack.pop()
            guard = _GUARD.fullmatch(lines[k][0])
            if (guard and k+1 < n and re.fullmatch(r'\s*#\s*define\s+'+(guard[1] or guard[2])+r'\b.*', lines[k+1][0])
                    and not plain[m.end():].strip()):
                continue
            result.append((lines[k].start(), m.end(), ' '.join(lines[k][0].split())))
    return result


def _doubt(texts, uses, word):
    """Why the uses of a word give no candidate: a directive writes it, or a conditional group holds it.

    The trials compile one branch of each conditional group, so a change in another branch would not be judged.
    """
    files = [f for f, (_, _, directives) in uses.items() if directives]
    if files:
        return f'{word} is written in a directive of {files[0]}'
    for file, (_, code, _) in uses.items():
        for start, end, directive in conditions(texts[file]):
            if any(start < at < end for at in code):
                return f'{word} is written under {directive} in {file}'
    return None


def same_scope(texts, old, new):
    """Changes which replace the identifier old with new in every file which writes it, or a reason."""
    uses, clash = _uses(texts, old), _uses(texts, new)
    if clash:
        return None, f'{new} is already written in {min(clash)}'
    reason = _doubt(texts, uses, old) if uses else 'no file writes '+old
    if reason:
        return None, reason
    changes = {}
    for file, (_, code, _) in uses.items():
        changes[file] = rewrite(texts[file], [(p, p+len(old), new) for p in code])
        if changes[file] is None:
            return None, 'no unique place in '+file
    return changes, None


def _statement(blank, at):
    """The statement around an offset of a masked text: its start, its end after the semicolon and its text."""
    begin = max(blank.rfind(c, 0, at) for c in ';{}')+1
    end = blank.find(';', at)+1
    text = blank[begin:end] if end else ''
    start = begin+len(text)-len(text.lstrip())
    return start, end, re.sub(r'^(?:public|protected|private)\s*:\s*', '', ' '.join(text.split()))


def _tight(text):
    return re.sub(r' ?([*&<>,]) ?', r'\1', text)


def member(texts, closure, space, old, owner_, new):
    """Changes which make the variable space::old the static data member space::owner_::new, or a reason.

    A declaration of the variable at namespace scope goes, its definition defines the member, and every use names
    the member. The class must declare the member already, because the edit adds no declaration. Every file which
    uses the member must see the class.
    """
    head, found = re.compile(r'\b(?:class|struct)\s+'+re.escape(owner_)+r'\b'), []
    for file, text in sorted(texts.items()):
        if text and head.search(text):
            found += [(file, s, e) for s, e, kind, scope in blocks(masked(text))
                      if kind == 'class' and scope == space+(owner_,)]
    if len(found) != 1:
        return None, f'the corpus defines class {owner_} {len(found)} times'
    home, open_, close = found[0]
    uses = _uses(texts, old)
    reason = _doubt(texts, uses, old) if uses else 'no file writes '+old
    if reason:
        return None, reason
    declaration = re.compile(r'(extern )?([\w:<>, *&]*?[\w*&>]) ?'+re.escape(old)+r'( ?=[^;]*)?;')
    types, defined, replacements = set(), False, defaultdict(list)
    for file, (blank, code, _) in uses.items():
        spans = blocks(blank)
        for at in code:
            inner = max((s for s in spans if s[0] < at < s[1]), default=None)
            start, end, text = _statement(blank, at)
            statement = declaration.fullmatch(text)
            if inner and inner[2] == 'class':
                return None, f'{old} is written in the body of a class in {file}'
            if statement and (not inner or inner[2] in ('namespace', 'extern')):
                if (inner[3] if inner else ()) != space:
                    return None, f'{file} declares {old} in another namespace'
                types.add(_tight(statement[2]))
                if statement[1]:
                    if statement[3]:
                        return None, f'an external declaration of {old} in {file} has a value'
                    replacements[file].append((start, end, '\n'*blank.count('\n', start, end)))
                    continue
                defined = True
            elif re.search(r'(?:\.|->)\s*$', blank[:at]):
                return None, f'{old} is a member in {file}'
            if file == home and at < open_:
                return None, f'{old} is used before class {owner_} in {file}'
            if file != home and home not in closure(file):
                return None, f'{file} does not include {home}'
            replacements[file].append((at, at+len(old), f'{owner_}::{new}'))
    if len(types) != 1:
        return None, f'{old} is declared with {len(types)} types'
    kind, blank = types.pop(), masked(texts[home])
    spans = blocks(blank)
    inside = [m.start() for m in _word(new).finditer(blank, open_, close)
              if max(s for s in spans if s[0] < m.start() < s[1])[0] == open_]
    if not inside:
        return None, f'class {owner_} does not declare {new}'
    if {_tight(_statement(blank, p)[2]) for p in inside} != {_tight(f'static {kind} {new};')}:
        return None, f'class {owner_} already writes {new}'
    if defined and any(re.search(re.escape(owner_)+r'\s*::\s*'+re.escape(new)+r'\b', masked(t))
                       for t in texts.values() if t and new in t):
        return None, f'{owner_}::{new} is already written in the corpus'
    changes = {}
    for file, rows in sorted(replacements.items()):
        changes[file] = rewrite(texts[file], rows)
        if changes[file] is None:
            return None, 'no unique place in '+file
    return changes, None


def renaming(texts, closure, name, other):
    """(changes, None) which make the corpus refer to the other name where it refers to the name, or (None, reason)."""
    kind = form(name, other)
    a, b = split(name), split(other)
    if kind == 'scope':
        return same_scope(texts, a[1][-1], b[1][-1])
    if kind == 'member':
        return member(texts, closure, a[1][:-1], a[1][-1], b[1][-2], b[1][-1])
    return None, 'no mechanical form'


def renames(snapshot, names, image, found):
    """Renames which the original's code dictates, by the bytes of the functions which use the names, largest first."""
    wanted = {n for n in found if names.kind(n) == 'absent' and split(n)}
    orders = dictated(places(snapshot, image, found, wanted))
    pairs = {n: m for n, m in orders.items() if form(n, m)}
    log('Bulk renames dictated by the original', len(orders), 'with a mechanical form', len(pairs), flush=True)
    if not pairs:
        return []
    texts, corpus, result = sources(snapshot.corpus), snapshot.corpus, []

    def closure(file):
        return {n.removeprefix('src/') for n in corpus.closure('src/'+file) if n.startswith('src/')}
    for name, other in sorted(pairs.items()):
        changes, reason = renaming(texts, closure, name, other)
        if changes:
            ident = f'rename:{name}:{other}'
            result.append(dict(id=ident, changes=changes, functions=found[name][0], units=found[name][1],
                               stamp=digest([sorted((f, texts[f]) for f in changes), ident, changes])))
        else:
            log('Bulk shared rename', name, 'to', other, 'has no candidate:', reason, flush=True)
    result.sort(key=lambda c: (-sum(c['functions'].values()), c['id']))
    return result


def foreign(snapshot):
    """{file: unit key} of the files which units of another origin read. No trial compiles those units."""
    result = {}
    for key, unit in sorted(snapshot.units.items()):
        if unit['origin'] == 'console':
            files = snapshot.corpus.closure(unit['name'])
        elif unit['origin'] == 'landed':
            files = snapshot.corpus.inputs(unit)
        else:
            continue
        for name in files:
            result.setdefault(name.removeprefix('src/'), key)
    return result


def after(snapshot, affected, builds, scores):
    """The snapshot with the objects and scores of a trial in place of those of its units."""
    result = copy(snapshot)
    result.builds = snapshot.builds | builds
    result.scores = {k: v for k, v in snapshot.scores.items() if k not in affected} | scores
    result.exact = bulk.exact(result.scores)
    return result


def align(snapshot, planner):
    """Put each candidate alone through the strict gate. Return the number of accepted edits.

    A candidate is tried once for each text of its file. Units which an edit of this pass changed wait for the
    next measurement, and so do candidates beyond the bound of the pass. Later candidates are judged against the
    scores of the edits accepted before them.
    """
    names = bulk_plan.Names(planner.image)
    found = census(snapshot, names)
    stuck = blocked(found, names)
    log('Bulk names the original lacks', sum(names.kind(n) == 'absent' for n in found), 'functions', len(stuck),
        'bytes', sum(stuck.values()), flush=True)
    others, area = foreign(snapshot), bulk.folder(snapshot.corpus.config, 'gate')
    spent, accepted, touched, current = 0, 0, set(), snapshot
    for item in candidates(snapshot, names, found)+renames(snapshot, names, planner.image, found):
        if not planner.allowed(item['id'], item['stamp']):
            continue
        read = sorted(f for f in item['changes'] if f in others)
        if read:
            log('Bulk shared', item['id'], 'not tried:', read[0], 'is read by', others[read[0]], flush=True)
            continue
        affected = current.affected(item['changes'])
        if touched & affected.keys() or spent and spent+len(affected) > PASS_UNITS:
            continue
        probe = affected.keys() & item['units'] if len(affected) > PROBE_UNITS else set()
        if probe:
            tried, builds, scores = bulk.trial(current, item['changes'], area, probe, keep=True)
            spent += len(tried)
            reason = bulk.refusal(current, tried, builds, scores)
            if reason:
                reason += f' in the {len(tried)} units which use its names'
                planner.note(item['id'], item['stamp'], reason, final=True)
                log('Bulk shared', item['id'], 'rejected:', reason, flush=True)
                continue
        done, rejected = bulk.accept(current, [dict(id=item['id'], changes=item['changes'])], strict=True)
        spent += len(affected)-len(probe)
        if not done:
            planner.note(item['id'], item['stamp'], rejected[item['id']], final=True)
            log('Bulk shared', item['id'], 'rejected:', rejected[item['id']], flush=True)
            continue
        accepted += 1
        touched |= affected.keys()
        # The gate's objects of this edit are in its area, so the trial compiles and judges nothing again.
        before, current = current, after(current, *bulk.trial(current, item['changes'], area, keep=True))
        emitted = {r[1] for rows in current.scores.values() for r in rows}
        gone = sorted({r[0] for k in affected for r in before.scores.get(k, ()) if r[1] not in emitted})
        log('Bulk shared', item['id'], 'accepted'+(f'; no unit emits {len(gone)} functions of the original any more, '
                                                   f'the first {gone[0]}' if gone else ''), flush=True)
    return accepted
