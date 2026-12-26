"""Make the claims of units valid without a worker: signature repairs and marked placeholders.

The unit judge gives a global function of an object to its file record where the layout of the original does: in
the certain extent of the record, or in a claim on a gap between the certain extents of records. A claim counts
only as one run: from the first entry of the gap where the record stands before the gap ('after'), up to its last
entry where the record stands after it ('before'), or contiguous within it ('inside'). An entry of the run which
the object does not define is a hole, and a single hole makes the judge report every function of the unit in that
gap as misplaced, the exact ones too.

The linker placed the code of each object as one block, so a global function between two functions of a record
belongs to the record. A hole is settled only by a global definition of its exact name: a definition of the same
function under a signature the original lacks is repaired, any other hole gets a marked placeholder with an empty
body. Holes which a reference source defines, which the unit has inline, and names which the step cannot write are
left to other work and counted.
"""
from collections import Counter, defaultdict
from contextlib import ExitStack
from copy import copy
import json
import re
import shutil
import time

from match import ELF, Unusable
from match.ownership import Ownership
from . import build, bulk, bulk_context, bulk_convert, bulk_lines, bulk_rows
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest, file_hash


RECORD = 'results/bulk/placeholders.json'
MARK = '/* RECON: placeholder */'
DECLARATION = '/* RECON: placeholder declaration */'
_NOTE = '''
Every function marked "RECON: placeholder" above is a function of the program whose body is not written yet. Its
empty body only gives the file the name of the function, so that the functions around it count as placed. Do not
copy a placeholder or rely on what it does. If your task is such a function, replace its whole definition, the
mark included, with the real one. A declaration marked "RECON: placeholder declaration" belongs to it. Its mark
stays, but its return type was not known where the reference lacked the function, so correct it if it is wrong.
'''
# The rules of the step. Another value plans and judges every claim again.
RULE = 3
# The form of the results of the unit judge which state/bulk/place/judged.json keeps. Another value judges every
# object again.
JUDGED = 1
# A claim with more holes than functions of its own in its run is filled only if at least half of its holes have a
# sibling among the functions of the unit. In the census of the 115 failing function claims of reference units the
# claims beyond the ratio had a sibling for 2 of 30 holes on the 'after' side, 2 of 26 'inside' and 181 of 204
# 'before'. No claim whose holes the step can fill has more than one hole for two functions. See docs/bulk.md.
HOLES_PER_OWN = 1
SIBLINGS = 0.5
# A declaration in a header recompiles every unit which includes it. Of the 25 claims which were candidates in the
# census, 13 compiled at most 4 units, 11 compiled 9 to 44 and one 142. A proposal over more than PROBE_UNITS units
# is first tried on its own unit and compiles the others only when the unit judge shows the gain there. The gate
# took 41 seconds for a proposal over 18 units with two compilations at a time, so one over UNITS units takes
# about five minutes.
PROBE_UNITS = 8
UNITS = 120
# Units which the trials of one pass may compile, about twelve minutes. The first proposal of a pass is tried
# whatever its size.
PASS_UNITS = 300
# The unit judge took 44 seconds on the object with 1486 functions, the largest of the units with a failing claim
# but one, and more than 300 seconds on that one with 6774. A unit with more functions is not judged.
FUNCTIONS = 2000
# Units of the other origins have no editable source in the tree.
_ORIGIN = 'reference'
_GENERATED = re.compile(r'_GLOBAL__|__tcf_|_Z\d+__static_initialization_and_destruction|_ZT[hvc]|_ZGV')
_SPECIAL = re.compile(r'(C[123]|D[012])E')
_HEAD = re.compile(r'\b(?:class|struct|union)\s+(?:\w+\s+)*?(\w+)\s*(?::(?!:)[^;{}]*)?$')
_SPACE = re.compile(r'\bnamespace\s*(\w*)\s*$')
_WORDS = re.compile(r'\b(?:public|protected|private)\s*:|\b(?:virtual|static|inline|explicit|extern)\b')
_MODIFIERS = {'const', 'volatile', 'struct', 'class', 'enum', 'union', 'typename'}
_KEYWORDS = _MODIFIERS | {'unsigned', 'signed', 'short', 'long', 'int', 'char', 'float', 'double', 'bool', 'void',
                          'wchar_t'}


# --- names -------------------------------------------------------------------------------------

def parts(name):
    """(components, const, special code) of a plain Itanium function name, or None.

    The special code is C1, C2, D0, D1 or D2 for a constructor or destructor, else ''. The components of a
    constructor or destructor end with its class. Names with templates, operators, substitutions in the scope or an
    anonymous namespace give None.
    """
    if not name.startswith('_Z'):
        return None
    nested = name.startswith('_ZN')
    n = 3 if nested else 2
    const = nested and name[n:n+1] == 'K'
    n += const
    found = []
    while name[n:n+1].isdigit() and (nested or not found):
        size = re.match(r'\d+', name[n:])[0]
        found.append(name[n+len(size):n+len(size)+int(size)])
        n += len(size)+int(size)
    special = ''
    if nested:
        m = _SPECIAL.match(name, n)
        if m:
            special = m[1]
        elif name[n:n+1] != 'E':
            return None
    if not found or any(p.startswith('_GLOBAL__N') or not re.fullmatch(r'[A-Za-z_]\w*', p) for p in found):
        return None
    return tuple(found), const, special


def stem(name):
    """The qualified name without parameters and const. Constructors and destructors keep their code."""
    if not name.startswith('_Z'):
        return name
    found = parts(name)
    if not found:
        return None
    components, _, special = found
    if special:
        return '::'.join(components)+':'+special
    return '::'.join(components)


def reason(name):
    """Why the step writes no definition of this name, or ''."""
    if _GENERATED.match(name):
        return 'made by the compiler'
    if name.startswith('_Z') and parts(name) is None:
        return 'template, operator or anonymous namespace'
    return ''


def parameters(text):
    """The parameters of a parameter list at its top level, [] for none or void."""
    return [text[start:stop] for start, stop in spans(text)]


def spans(text):
    """(start, end) in the text of a parameter list of each of its parameters, without the space around it."""
    result, depth, start = [], 0, 0

    def span(first, last):
        part = text[first:last]
        return first+len(part)-len(part.lstrip()), first+len(part.rstrip())
    for n, c in enumerate(text):
        depth += (c in '(<[')-(c in ')>]')
        if c == ',' and not depth:
            result.append(span(start, n))
            start = n+1
    last = text[start:].strip()
    if result or last and last != 'void':
        result.append(span(start, len(text)))
    return result


class Name:
    """One function name of the original with what its demangled prototype tells."""

    def __init__(self, name, prototype):
        self.name, self.prototype = name, prototype
        self.why = reason(name)
        self.c = not name.startswith('_Z')
        self.scope, self.method, self.const, self.special, self.parameters = (), name, False, '', None
        if self.why or self.c:
            return
        components, self.const, self.special = parts(name)
        if self.special:
            self.scope, self.method = components, ('~' if self.special[0] == 'D' else '')+components[-1]
        else:
            self.scope, self.method = components[:-1], components[-1]
        head, tail = '::'.join([*self.scope, self.method])+'(', ') const' if self.const else ')'
        if not prototype.startswith(head) or not prototype.endswith(tail) or '(anonymous namespace)' in prototype:
            self.why = 'template, operator or anonymous namespace'
            return
        self.parameters = parameters(prototype[len(head):-len(tail)])

    @property
    def stem(self):
        return stem(self.name)

    @property
    def key(self):
        """The function which one definition gives: both constructors or all destructors of one signature."""
        return '::'.join([*self.scope, self.method]), self.const, tuple(self.parameters or ()), self.special[:1]


# --- census ------------------------------------------------------------------------------------

def gid(gap):
    """The key of a gap of the ownership."""
    return json.dumps(gap, sort_keys=True)


def holes(side, positions, size):
    """The entries of the run of a claim which the unit does not define."""
    span = run(side, positions, size)
    if not span:
        return []
    have = set(positions)
    return [n for n in range(span[0], span[1]+1) if n not in have]


def run(side, positions, size):
    """(first, last) entry of the run of a claim, or None for a claim without entries."""
    if not positions:
        return None
    return (0 if side == 'after' else min(positions)), (size-1 if side == 'before' else max(positions))


def known_classes(names):
    """The scopes which are classes for certain: they have a virtual table, type information, a constructor, a
    destructor or a const function. Another scope can be a namespace."""
    result = set()
    for name in names:
        table = name.startswith(('_ZTV', '_ZTI', '_ZTS'))
        found = parts('_Z'+name[4:]) if table else parts(name)
        if found and (table or found[2]):
            result.add(found[0])
        elif found and found[1]:
            result.add(found[0][:-1])
    return result


class Original:
    """The original program as the unit judge reads it: names, gaps and the claims which an object makes."""

    def __init__(self, config, image):
        from match.measurement import Measurement
        from match.unit import defined
        self.config, self.image = config, image
        self.measurement = Measurement(image)
        self.layout = self.measurement.layout(())
        self.ownerships = {}
        self.defined = defaultdict(list)
        for kind in (1, 2):
            for p in defined(image, kind):
                if p.binding in (1, 2):
                    self.defined[p.name, kind].append(p)
        self.functions = {s.name: s for s in image.symtab if s.kind == 2 and s.section and s.size and s.name}
        self.records = {build.record_key(s): s for s in image.symtab if s.kind == 4}
        self.stems = {stem(n) for n in self.functions}-{None}
        self.classes = known_classes(s.name for s in image.symtab if s.name)
        self._prototypes = None

    def prototype(self, name):
        """The demangled name which the indexed disassembly keeps for a function of the original."""
        if self._prototypes is None:
            from . import disasm
            self._prototypes = {}
            db = disasm.open_index(self.config, bulk.PROGRAM)
            if db is not None:
                for row, metadata in db.execute('SELECT name, metadata FROM functions'):
                    self._prototypes.setdefault(row, json.loads(metadata).get('prototype') or row)
                db.close()
        return self._prototypes.get(name, name)

    def name(self, name):
        return Name(name, self.prototype(name))

    def ownership(self, obj):
        """The ownership which the unit judge uses for this object, with its own exemptions of linker sections."""
        sections = frozenset(self.measurement.linker_sections((obj,)))
        if sections not in self.ownerships:
            self.ownerships[sections] = self.measurement.ownership(self.layout, sections)
        return self.ownerships[sections]

    def claims(self, obj, record):
        """The claims of an object as match.unit.Unit computes them, and the ownership."""
        definitions = set()
        for s in obj.symtab:
            if s.binding == 1 and s.kind in (1, 2) and s.section:
                matches = self.defined.get((s.name, s.kind), ())
                if len(matches) == 1:
                    definitions.add((matches[0].table, matches[0].index))
        own = self.ownership(obj)
        return own.claim(self.records[record].scope, definitions), own


class Objects:
    """The names which the measured objects define and use."""

    def __init__(self, snapshot):
        self.globals, self.weak, self.functions, self.images = {}, {}, {}, {}
        self.called, self.held = defaultdict(set), defaultdict(set)
        for key, row in sorted(snapshot.builds.items()):
            if row.get('status') != 'ok' or not row.get('folder') or not (row['folder']/'unit.o').is_file():
                continue
            image = self.images[key] = ELF.read(row['folder']/'unit.o')
            symbols = [s for s in image.symtab if s.name]
            self.globals[key] = {s.name: s.kind for s in symbols if s.binding == 1 and s.kind in (1, 2) and s.section}
            self.weak[key] = {s.name for s in symbols if s.binding == 2 and s.kind == 2 and s.section}
            self.functions[key] = {s.name for s in symbols if s.kind == 2 and s.section}
            for s in symbols:
                if not s.section and s.binding in (1, 2):
                    self.called[s.name].add(key)
                elif s.kind == 2 and s.section and s.binding in (1, 2):
                    self.held[s.name].add(key)


def _head(header):
    """The header of a definition without the initializers of a constructor: up to the first colon after the
    parameter list which is not part of a '::'."""
    depth, closed = 0, False
    for n, c in enumerate(header):
        depth += (c == '(')-(c == ')')
        if c == ')' and not depth:
            closed = True
        elif c == ':' and closed and not depth and ':' not in (header[n-1], header[n+1:n+2]):
            return header[:n]
    return header


def defined_sources(config):
    """{(class, function): {reference source: definitions}} of the .cpp and .c files of the reference.

    The class is the name written before the function name, '' for a definition without one. A function of a
    namespace can stand under either.
    """
    root = config.root/'ref/Code/BF2'
    path = bulk.folder(config, 'place')/'reference.json'
    stamp = digest([RULE, config.data['reference']['commit']])
    saved = bulk.read(path, {})
    if saved.get('stamp') == stamp:
        return {tuple(k.split(' ', 1)): v for k, v in saved['index'].items()}
    index = defaultdict(Counter)
    for file in sorted(root.rglob('*')):
        if file.suffix not in ('.cpp', '.c') or not file.is_file():
            continue
        name = file.relative_to(root).as_posix()
        for _, _, header in bulk_lines.functions(file.read_text(encoding='utf-8', errors='replace')):
            m = re.search(r'(?:(\w+)\s*::\s*)?(~?\s*\w+)\s*\([^()]*(?:\([^()]*\)[^()]*)*\)[^()]*$', _head(header))
            if m:
                index[m[1] or '', re.sub(r'\s+', '', m[2])][name] += 1
    atomic_json(path, dict(stamp=stamp, index={f'{a} {b}': dict(v) for (a, b), v in sorted(index.items())}))
    return {k: dict(v) for k, v in index.items()}


class Census:
    """The claims of the measured objects, and what each hole of a failing claim on functions needs."""

    def __init__(self, snapshot, original, objects=None):
        self.snapshot, self.original = snapshot, original
        self.objects = objects or Objects(snapshot)
        self.claims, self.gaps = {}, {}
        # {gap: {unit: positions}} of every unit's claims.
        self.runs = defaultdict(dict)
        for key, image in self.objects.images.items():
            record = snapshot.units[key]['record']
            found, own = original.claims(image, record)
            for gap in own.gaps:
                self.gaps.setdefault(gid(gap['id']), gap)
            self.claims[key] = found
            for claim in found:
                positions = self.positions(claim)
                if positions:
                    self.runs[gid(claim['gap'])][key] = positions
        self.free, self.lacked = defaultdict(list), defaultdict(lambda: defaultdict(list))
        # {unit: scopes} of the global functions whose qualified name the original lacks under any signature. A
        # constructor or a destructor holds no function of another name.
        self.strays = defaultdict(set)
        for name in original.functions:
            if name not in self.objects.held:
                self.free[stem(name)].append(name)
        for key, names in self.objects.globals.items():
            for name, kind in sorted(names.items()):
                if kind == 2 and name not in original.functions and stem(name):
                    self.lacked[stem(name)][key].append(name)
                    if stem(name) not in original.stems and not (name.startswith('_Z') and parts(name)[2]):
                        self.strays[key].add(_scope(name))
        self.index = None

    def positions(self, claim):
        index = {(e['table'], e['index']): n for n, e in enumerate(self.gaps[gid(claim['gap'])]['entries'])}
        return sorted(index[e['table'], e['index']] for e in claim['claimed'])

    def failing(self):
        """[(unit, claim)] of the invalid claims, by unit."""
        return [(key, claim) for key, found in sorted(self.claims.items()) for claim in found if not claim['valid']]

    def kind(self, key, name):
        """What fills a hole: ('signature', the unit's name), ('placeholder', class) or ('work', class)."""
        objects, record = self.objects, self.snapshot.units[key]['record']
        why = reason(name)
        if why:
            return 'work', 'not a plain name: '+why
        if name in objects.weak.get(key, ()):
            return 'work', 'inline here'
        if any(name in objects.globals.get(k, ()) for k in objects.held.get(name, ()) if k != key):
            return 'work', 'defined by another unit'
        hole = self.original.name(name)
        if hole.why:
            return 'work', 'not a plain name: '+hole.why
        lacking = self.lacked.get(hole.stem, {}).get(key)
        if lacking:
            if self.free.get(hole.stem) != [name]:
                return 'work', 'signature with several free names'
            if len(lacking) > 1:
                return 'work', 'signature with several definitions'
            return 'signature', lacking[0]
        if self.lacked.get(hole.stem):
            return 'work', 'signature in another unit'
        where = self.defines(key, hole)
        if where:
            return 'work', where
        # The unit may hold the code of the hole under another name, which a rename gives back.
        if hole.scope in self.strays.get(key, ()):
            return 'work', 'its class or namespace holds functions under names the original lacks'
        if name in objects.called:
            return 'placeholder', 'declared and called, defined nowhere'
        return 'placeholder', 'absent'

    def defines(self, key, hole):
        """Which reference source defines the function, or ''."""
        if self.index is None:
            self.index = defined_sources(self.snapshot.corpus.config)
        owner = hole.scope[-1] if hole.scope else ''
        found = dict(self.index.get((owner, hole.method), {}))
        # A function of a namespace is defined with the name of the namespace or without one, inside its block.
        if owner and hole.scope not in self.original.classes:
            for source, count in self.index.get(('', hole.method), {}).items():
                found[source] = found.get(source, 0)+count
        if not found:
            return ''
        corpus = self.snapshot.corpus
        closure = {n.removeprefix('src/') for n in corpus.closure(self.snapshot.units[key]['name'])}
        # One definition gives one or more names, so more definitions than names were not all compiled.
        held = sum(1 for n in self.objects.functions.get(key, ()) if (p := parts(n)) and
                   (p[0][-2] if len(p[0]) > 1 else '', ('~' if p[2][:1] == 'D' else '')+p[0][-1]) == (owner, hole.method))
        if sum(v for s, v in found.items() if s in closure) > held:
            return 'its own source defines it under a condition'
        others = [s for s in found if s not in closure]
        if not others:
            return ''
        listed = {u['source']: k for k, u in corpus.profile['units'].items()}
        # A source which the join step placed is compiled in the unit of its record.
        listed.update((s['source'], record) for record, row in getattr(corpus, 'joined', {}).items()
                      for s in row['sources'])
        if any(s in listed and self.snapshot.builds.get('reference:'+listed[s], {}).get('status') != 'ok'
               for s in others):
            return 'a source of a unit which does not compile defines it'
        if any(s in listed for s in others):
            return 'a source of another unit defines it'
        return 'a reference source which no unit lists defines it'


# --- source ------------------------------------------------------------------------------------

def masked(text):
    """The text with comments, literals and directive lines blanked. Offsets and line breaks stay."""
    text = bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
    return re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.M)


def scopes(blank):
    """[(open, close, kind, components, namespaces)] of the brace blocks of a masked text.

    kind is 'namespace', 'extern', 'class' or 'other'. components: the enclosing namespaces and classes, then the
    block's own name, or None in a function body, a template or an anonymous namespace. namespaces: how many of
    the components are namespaces.
    """
    result, stack, begin = [], [], 0
    for m in re.finditer(r'[{};]', blank):
        if m[0] == '{':
            header = blank[begin:m.start()]
            outer, spaces = (stack[-1][2], stack[-1][3]) if stack else ((), 0)
            head, space = _HEAD.search(header), _SPACE.search(header)
            kind = ('namespace' if space else 'extern' if re.search(r'\bextern\s*$', header) else
                    'class' if head else 'other')
            if outer is None or kind == 'other':
                scope = None
            elif kind == 'namespace':
                scope = outer+(space[1],) if space[1] and len(outer) == spaces else None
                spaces += scope is not None
            elif kind == 'extern':
                scope = outer
            else:
                scope = None if re.search(r'\btemplate\s*<', header) else outer+(head[1],)
            stack.append((m.start(), kind, scope, spaces))
        elif m[0] == '}' and stack:
            start, kind, scope, spaces = stack.pop()
            result.append((start, m.start(), kind, scope, spaces))
        begin = m.end()
    return result


class Source:
    """One text of the tree, read once: the text, its masked form and its blocks."""

    def __init__(self, text):
        self.text, self.blank = text, masked(text)
        self.blocks = scopes(self.blank)

    def own(self, block):
        """The masked text of a block without the contents of the blocks within it. Offsets stay."""
        chars = list(self.blank[:block[1]])
        for other in self.blocks:
            if block[0] < other[0] and other[1] < block[1]:
                chars[other[0]+1:other[1]] = ' '*(other[1]-other[0]-1)
        return ''.join(chars)

    def bases(self, block):
        """The names of the base classes in the header of a class block."""
        start = max(self.blank.rfind(c, 0, block[0]) for c in ';{}')+1
        m = re.search(r'(?<!:):(?!:)([^{]*)$', self.blank[start:block[0]])
        return re.findall(r'(\w+)\s*(?:<[^<>]*>)?\s*(?:,|$)', m[1].strip()) if m else []

    def members(self, block, method, own=None):
        """[(kind, return type, open, close, const span, words)] of the declarations ('declared') and inline
        definitions ('inline') of a function at the level of the block, without friends.

        open and close are the offsets of the parentheses of the parameter list, words the text before the name.
        own: the masked text of the level, by default that of the block.
        """
        own, result = own or self.own(block), []
        word = (r'~\s*'+re.escape(method[1:]) if method.startswith('~') else
                r'(?<![\w~:.>])'+re.escape(method))+r'\s*\('
        for m in re.finditer(word, own[block[0]+1:block[1]]):
            at = block[0]+1+m.start()
            start = max(own.rfind(c, block[0]+1, at) for c in ';{}')+1
            label = list(re.finditer(r'\b(?:public|protected|private)\s*:(?!:)', own[start:at]))
            before = own[start+label[-1].end() if label else start:at]
            if before.count('(') != before.count(')') or re.search(r'\bfriend\b', before):
                continue
            paren = block[0]+1+m.end()-1
            close = bulk_convert.close(own, paren, '(', ')')
            if close < 0:
                continue
            tail = re.compile(r'\s*(const\b)?\s*(?:throw\s*\([^()]*\)\s*)?(=\s*0\s*)?([;{:])').match(own, close+1)
            if not tail:
                continue
            kind = 'declared' if tail[3] == ';' else 'inline'
            returned = ' '.join(_WORDS.sub(' ', before).split())
            result.append((kind, returned, paren, close, _const(own, close, tail), before))
        return result


def classes_named(texts, files, name):
    """[(file, block)] of the class definitions of this name in any scope."""
    return [(f, b) for f in files if (source := texts.source(f)) for b in source.blocks
            if b[2] == 'class' and b[3] and b[3][-1] == name]


class Texts:
    """The texts which proposals read, with the changes kept in this pass applied."""

    def __init__(self, corpus):
        self.corpus, self.kept, self._sources = corpus, defaultdict(list), {}

    def text(self, name):
        text = self.corpus.text(name)
        if text is not None and self.kept.get(name):
            text, stale = bulk.apply(text, self.kept[name])
            if stale:
                raise ReconError('bulk: a kept placement does not apply to '+name)
        return text

    def source(self, name):
        if name not in self._sources:
            text = self.text(name)
            self._sources[name] = Source(text) if text is not None else None
        return self._sources[name]

    def keep(self, changes):
        for name, rows in changes.items():
            self.kept[name] += rows
            self._sources.pop(name, None)

    def closure(self, unit):
        return [n.removeprefix('src/') for n in sorted(self.corpus.closure(unit['name'])) if n.startswith('src/')]


def classes(texts, files, scope):
    """[(file, block)] of the definitions of the class with these components in the files."""
    return [(name, block) for name in files if (source := texts.source(name))
            for block in source.blocks if block[2] == 'class' and block[3] == scope]


def spaces(texts, files, scope):
    """[(file, block)] of the namespace blocks with these components, or of the whole file for no components."""
    result = []
    for name in files:
        source = texts.source(name)
        if not source:
            continue
        if not scope:
            result.append((name, (-1, len(source.blank), 'namespace', (), 0)))
        result += [(name, block) for block in source.blocks if block[2] == 'namespace' and block[3] == scope]
    return result


def _const(blank, close, tail):
    """The span of a written const after the parameter list: from the closing parenthesis, or from the start of
    its line where const begins a line, so that no line break goes with it. Empty after the parenthesis without
    const."""
    if not tail[1]:
        return close+1, close+1
    return max(close+1, blank.rfind('\n', close+1, tail.start(1))+1), tail.end(1)


def definitions(texts, files, owner, method):
    """[(file, open, close, const span)] of the definitions outside of classes written as owner::method(."""
    word = re.escape(owner)+r'\s*::\s*'+(r'~\s*'+re.escape(method[1:]) if method.startswith('~') else
                                       re.escape(method))+r'\s*\('
    result = []
    for name in files:
        source = texts.source(name)
        if not source:
            continue
        for m in re.finditer(r'(?<![\w:~])'+word, source.blank):
            inner = [b for b in source.blocks if b[0] < m.start() < b[1]]
            if inner and max(inner)[2] not in ('namespace', 'extern'):
                continue
            paren = m.end()-1
            close = bulk_convert.close(source.blank, paren, '(', ')')
            tail = re.compile(r'\s*(const\b)?\s*(?:throw\s*\([^()]*\)\s*)?([{:])').match(source.blank, close+1)
            if close > 0 and tail:
                result.append((name, paren, close, _const(source.blank, close, tail)))
    return result


def plain(parameter):
    """(type, name and default) of a parameter of the plain form: a type, a name, a default. None otherwise."""
    depth, cut = 0, len(parameter)
    for n, c in enumerate(parameter):
        depth += (c in '(<[')-(c in ')>]')
        if c == '=' and not depth:
            cut = n
            break
    declared, default = parameter[:cut].rstrip(), parameter[cut:]
    if not declared or re.search(r'[()\[\]]', declared) or not re.fullmatch(r'[\w:\s<>,*&]+', declared):
        return None
    m = re.search(r'(?<![\w:])([A-Za-z_]\w*)$', declared)
    head = declared[:m.start()] if m else declared
    if m and m[1] not in _KEYWORDS and any(w not in _MODIFIERS for w in re.findall(r'[A-Za-z_]\w*', head)):
        return head.rstrip(), ' '+m[1]+(' '+default.lstrip() if default else '')
    return declared, (' '+default.lstrip() if default else '')


def _same(a, b):
    def form(text):
        text = re.sub(r'\s+', ' ', text).strip()
        text = re.sub(r'^const (.+?)(\s*[*&]*)$', r'\1 const\2', text)
        return re.sub(r' ?([*&<>,:]) ?', r'\1', text)
    return form(a) == form(b)


def end(text):
    """The offset at which placeholders stand: after the last line, before the stub of the context step which
    has a line of its own at the end of the file. Also the text to put before the first one."""
    m = re.search(r'(?:^static int stub_end\(int\*\) /\* RECON: stub[^\n]*\n)\Z', text, re.M)
    if m:
        return m.start(), ''
    return len(text), '' if not text or text.endswith('\n') else '\n'


# --- fills -------------------------------------------------------------------------------------

class Fill:
    """What fills the holes of one function: its names, its kind and the edits of the texts, or a reason."""

    def __init__(self, names, kind):
        self.names, self.kind, self.form, self.edits, self.why, self.line = names, kind, '', [], '', ''
        self.declarations = []

    def refuse(self, why):
        self.why = why
        return self


def signature(texts, files, group, lacking, callers):
    """The repair of the unit's definition of the same function under a signature the original lacks.

    group: the Names of one function, both constructors of a signature. lacking: a name of the unit for it.
    callers: the files which each other unit that calls the unit's names reads, or None for a unit without
    editable source among them. Const is added or removed in the declaration and the definition, and parameter
    types are replaced position by position.
    """
    hole = group[0]
    fill = Fill([h.name for h in group], 'signature')
    if callers is None:
        return fill.refuse('a unit without editable source calls it')
    if hole.c or not hole.scope or hole.special[:1] == 'D':
        return fill.refuse('not a member function')
    found = classes(texts, files, hole.scope)
    if len(found) != 1:
        return fill.refuse('its class is defined %d times' % len(found))
    file, block = found[0]
    source = texts.source(file)
    declared = source.members(block, hole.method)
    if len(declared) != 1 or declared[0][0] != 'declared':
        return fill.refuse('the class declares %d functions of the name' % len(declared))
    words = declared[0][5]
    if re.search(r'\bvirtual\b', words):
        return fill.refuse('a virtual function')
    if re.search(r'\bstatic\b', words) and parts(lacking)[1] != hole.const:
        return fill.refuse('a static member function')
    # An override in the class or in a base changes with the signature.
    if _inherited(texts, files, source, block, hole.method):
        return fill.refuse('a base class declares the name')
    # Calls of the unit's names are compiled again only in the units which read the declaration.
    if any(file not in seen for seen in callers):
        return fill.refuse('a unit which calls it does not read its declaration')
    places = definitions(texts, files, hole.scope[-1], hole.method)
    if len(places) != 1:
        return fill.refuse('%d definitions of the name' % len(places))
    const = parts(lacking)[1]
    forms = []
    for name, paren, close, span in [(file, *declared[0][2:5]), places[0]]:
        source = texts.source(name)
        written = spans(source.text[paren+1:close])
        if len(written) != len(hole.parameters):
            return fill.refuse('parameter counts differ')
        new = []
        for (start, stop), wanted in zip(written, hole.parameters):
            found = plain(source.text[paren+1+start:paren+1+stop])
            if found is None or re.search(r'[()\[\]]', wanted):
                return fill.refuse('a parameter without a plain form')
            if not _same(found[0], wanted):
                # The type comes first. Only it is written anew: the name, the default and the lines stay.
                new.append((name, paren+1+start, paren+1+start+len(found[0]), wanted))
        if new:
            fill.edits += new
            forms.append('parameters')
        if const != hole.const:
            fill.edits.append((name, *span, '') if const else (name, close+1, close+1, ' const'))
            forms.append('const')
    if not fill.edits:
        return fill.refuse('the written signature already agrees')
    fill.form = ' and '.join(sorted(set(forms)))
    return fill


def _inherited(texts, files, source, block, method, seen=None):
    """Whether a direct or indirect base class of the class block declares or defines a function of this name."""
    seen = set() if seen is None else seen
    for name in set(source.bases(block))-seen:
        seen.add(name)
        for file, base in classes_named(texts, files, name):
            other = texts.source(file)
            if other.members(base, method) or _inherited(texts, files, other, base, method, seen):
                return True
    return False


def placeholder(texts, files, main, group, unit):
    """A marked definition with an empty body for the holes of one function, and the declaration it needs.

    group: the Names of one function, two constructors or several destructors.
    """
    hole = group[0]
    fill = Fill([h.name for h in group], 'placeholder')
    if hole.c:
        return _free(texts, files, main, hole, fill, unit)
    found = classes(texts, files, hole.scope)
    if not found:
        found = spaces(texts, files, hole.scope)
        if hole.special or not found:
            return fill.refuse('its class or namespace is not found')
        return _free(texts, files, main, hole, fill, unit)
    if len(found) > 1:
        return fill.refuse('its class is defined %d times' % len(found))
    file, block = found[0]
    source = texts.source(file)
    members = source.members(block, hole.method)
    if any(kind == 'inline' for kind, *_ in members):
        return fill.refuse('its class defines it inline')
    names, relative = block[3][:block[4]], '::'.join([*block[3][block[4]:], hole.method])
    returned = {r for kind, r, *_ in members}
    if hole.special:
        returned = {''}
    if members:
        if len(returned) != 1:
            return fill.refuse('declared with several return types')
        fill.form = 'declared'
        value = returned.pop()
        first = re.match(r'[A-Za-z_]\w*', value)
        own = source.own(block)
        if first and re.search(r'\b(?:struct|class|enum|union)\s+'+first[0]+r'\b|\btypedef\b[^;]*\b'+first[0]+r'\s*;',
                               own[block[0]+1:block[1]]):
            value = '::'.join(block[3][block[4]:])+'::'+value
    else:
        # A new member hides the functions of that name in the bases, also for callers which the gate does not see.
        if not hole.special and _inherited(texts, files, source, block, hole.method):
            return fill.refuse('a base class declares the name')
        fill.form = 'declaration added'
        value = '' if hole.special else 'void'
        declaration = (f'{DECLARATION} public: {value+" " if value else ""}{hole.method}('
                       f'{", ".join(hole.parameters)}){" const" if hole.const else ""}; ')
        fill.edits.append((file, block[1], block[1], declaration))
        fill.declarations.append(dict(file=file, text=declaration))
    if hole.special:
        fill.form = ('constructor' if hole.special[0] == 'C' else 'destructor')+', '+fill.form
    head = f'{value+" " if value else ""}{relative}({", ".join(hole.parameters)}){" const" if hole.const else ""}'
    return _line(texts, main, names, head, fill)


def _free(texts, files, main, hole, fill, unit):
    """A free function: declared where the reference declares it, else by its own definition in its namespace."""
    found = []
    for file, block in spaces(texts, files, hole.scope):
        source, own = texts.source(file), None
        if block[0] < 0:
            # The level of the file: every block but a linkage block is another level.
            chars = list(source.blank)
            for other in source.blocks:
                if other[2] != 'extern':
                    chars[other[0]+1:other[1]] = ' '*(other[1]-other[0]-1)
            own = ''.join(chars)
        found += [(file, member) for member in source.members(block, hole.method, own)]
    if any(m[0] == 'inline' for _, m in found):
        return fill.refuse('defined inline')
    if hole.c and unit['set'] != 'c' and not found:
        return fill.refuse('a C function without a declaration in a C++ unit')
    values = {m[1] for _, m in found}
    if len(values) > 1:
        return fill.refuse('declared with several return types')
    value = values.pop() if values else 'void'
    fill.form = 'free function, '+('declared' if found else 'declared by its definition')
    if hole.c:
        if found:
            file, member = found[0]
            written = texts.source(file).text[member[2]+1:member[3]]
            listed = []
            for n, parameter in enumerate(parameters(written)):
                form = plain(parameter)
                if form is None:
                    return fill.refuse('a parameter without a plain form')
                # A definition in C names every parameter.
                listed.append(form[0]+(form[1].split('=')[0].rstrip() or f' p{n}'))
            arguments = ', '.join(listed) or 'void'
        else:
            arguments = 'void'
        return _line(texts, main, (), f'{value} {hole.method}({arguments})', fill)
    return _line(texts, main, hole.scope, f'{value} {hole.method}({", ".join(hole.parameters)})', fill)


def _line(texts, main, names, head, fill):
    """The placeholder line at the end of the main text."""
    line = ''.join(f'namespace {n} {{ ' for n in names)+head+' '+MARK+' { }'+' }'*len(names)
    fill.line = line
    text = texts.text(main)
    # An empty text has no line to follow. A generated main source is one: the tree writes it anew from its record.
    if not text:
        return fill.refuse('the main source has no text of its own')
    at, before = end(text)
    fill.edits.append((main, at, at, before+line+'\n'))
    return fill


def compose(texts, fills):
    """{file: [change]} which apply the edits of the fills, or None where the edits overlap or a line moves.

    A fill keeps the lines of the source it fills as they are. Only placeholders add lines, at the end of the
    text, and no edit removes or adds a line break elsewhere.
    """
    edits = defaultdict(list)
    for n, fill in enumerate(fills):
        for file, start, stop, new in fill.edits:
            edits[file].append((start, stop, n, new))
    result = {}
    for file, rows in sorted(edits.items()):
        text = texts.text(file)
        rows.sort()
        parts_, at, last = [], 0, end(text)[0]
        for start, stop, _, new in rows:
            if start < at or '\n' in text[start:stop] or '\n' in new and not start == stop == last:
                return None
            parts_ += [text[at:start], new]
            at = stop
        target = ''.join(parts_)+text[at:]
        changes = bulk_context.changes(text, target)
        if changes is None or bulk.apply(text, changes) != (target, []):
            return None
        result[file] = changes
    return result


# --- plan --------------------------------------------------------------------------------------

def plan(snapshot, original, texts=None, census=None):
    """[row] of every failing claim, with its holes, their fills, the guards and the verdict.

    The verdict is 'candidate' (complete fill, guards passed, an exact function behind the claim), 'waits' (no
    exact function behind it yet), 'refused: ...' by a guard, or 'work: ...' for holes which the step does not fill.
    """
    census = census or Census(snapshot, original)
    texts = texts or Texts(snapshot.corpus)
    rows = []
    for key, claim in census.failing():
        unit = snapshot.units[key]
        gap = census.gaps[gid(claim['gap'])]
        entries = gap['entries']
        positions = census.positions(claim)
        found = holes(claim['side'], positions, len(entries))
        span = run(claim['side'], positions, len(entries))
        scored = {r[1]: r for r in snapshot.scores.get(key, ())}
        own = [entries[n] for n in positions if span[0] <= n <= span[1]]
        exact = {e['address']: original.functions[e['name']].size for e in own
                 if e['name'] in original.functions and scored.get(e['address'], [0, 0, 0, ''])[3] == 'exact'}
        row = dict(unit=key, origin=unit['origin'], record=unit['record'], gap=gid(claim['gap']),
                   first=entries[0]['name'], kind=claim['gap']['kind'], side=claim['side'], size=len(entries),
                   run=list(span), own=len(own), exact=len(exact), exact_bytes=sum(exact.values()),
                   holes=[dict(name=entries[n]['name'], position=n, size=getattr(original.functions.get(
                       entries[n]['name']), 'size', 0)) for n in found],
                   fills=[], work=[], files=[], affected=[], guards={}, verdict='')
        rows.append(row)
        if claim['gap']['kind'] != 2:
            row['verdict'] = 'work: a claim on objects'
            continue
        if unit['origin'] != _ORIGIN:
            row['verdict'] = 'work: a unit without editable source'
            continue
        changes = fill(texts, census, key, row)
        # The guards. A hole which another unit defines: the run reaches into the code of another file.
        others = [h['name'] for h in row['holes'] if h.get('class') == 'defined by another unit']
        row['guards']['elsewhere'] = 'another unit defines '+others[0] if others else 'passed'
        row['guards']['bound'] = bound(row, census, key)
        refused = [f'{name}: {value}' for name, value in row['guards'].items() if value != 'passed']
        if refused:
            row['verdict'] = refused[0]
        elif row['work']:
            row['verdict'] = 'work: '+row['work'][0]['need']
        elif changes is None:
            row['verdict'] = 'work: the edits of its fills overlap or move a line'
    overlap(rows, census)
    for row in rows:
        if not row['verdict']:
            value = row['guards'].get('overlap', 'passed')
            row['verdict'] = ('overlap: '+value if value != 'passed' else 'waits' if not row['exact'] else 'candidate')
    return rows


def fill(texts, census, key, row):
    """Classify the holes of a planned claim, build its fills from the present texts and return their changes.

    Sets the fills, the work and the files of the row, and the units which its changes recompile. The changes are
    None where the edits of two fills overlap.
    """
    snapshot, original = census.snapshot, census.original
    unit = snapshot.units[key]
    files, main = texts.closure(unit), unit['name'].removeprefix('src/')
    groups, repairs, fills, row['fills'], row['work'] = defaultdict(list), defaultdict(list), [], [], []
    for hole in row['holes']:
        means, value = census.kind(key, hole['name'])
        hole['class'], hole['means'] = ('signature' if means == 'signature' else value), means
        if means == 'signature':
            name = original.name(hole['name'])
            repairs[name.key].append((name, value))
        elif means == 'placeholder':
            name = original.name(hole['name'])
            groups[name.key].append(name)
        else:
            row['work'].append(dict(name=hole['name'], need=value, size=hole['size']))
    for group in repairs.values():
        called = set().union(*(census.objects.called.get(n, set()) for _, n in group))-{key}
        fills.append(signature(texts, files, [h for h, _ in group], group[0][1], callers(texts, snapshot, called)))
    fills += [placeholder(texts, files, main, group, unit) for group in groups.values()]
    for one in fills:
        if one.why:
            row['work'] += [dict(name=n, need=one.kind+': '+one.why,
                                 size=getattr(original.functions.get(n), 'size', 0)) for n in one.names]
        else:
            row['fills'].append(dict(kind=one.kind, form=one.form, names=one.names, line=one.line,
                                     declarations=one.declarations))
    good = [f for f in fills if not f.why]
    changes = compose(texts, good) if good else {}
    row['files'] = sorted(changes or ())
    row['affected'] = sorted(snapshot.affected(changes or {}))
    row['changes'] = changes
    return changes


def callers(texts, snapshot, keys):
    """The files which each of these units reads, or None if one of them has no editable source."""
    if any(snapshot.units[k]['origin'] != _ORIGIN for k in keys):
        return None
    return [set(texts.closure(snapshot.units[k])) for k in sorted(keys)]


def bound(row, census, key):
    """A claim with more holes than functions of its own in its run, few of them of the unit's classes, rests on a
    function which the reference has in the wrong file. Marks the holes which have a sibling among the unit's
    functions."""
    unit = census.snapshot.units[key]
    name = re.sub(r'\W', '', unit['path'].rsplit('/', 1)[-1].rsplit('.', 1)[0]).lower()
    mine = {_scope(n) for n in census.objects.functions.get(key, ())}-{None}
    for hole in row['holes']:
        hole['sibling'] = sibling(hole['name'], mine, name)
    count, near = len(row['holes']), sum(h['sibling'] for h in row['holes'])
    if count > HOLES_PER_OWN*row['own'] and near < SIBLINGS*count:
        return f'{count} holes for {row["own"]} functions of its own, {near} with a sibling'
    return 'passed'


def sibling(name, scopes, stem):
    """Whether a function of the same class, or of the same namespace and a name with the file stem, is among
    these scopes of the unit's functions."""
    scope = _scope(name)
    if scope is None:
        return False
    if scope and scope in scopes:
        return True
    words = (scope[-1] if scope else name).lower()
    return bool(stem) and stem in words.replace('_', '') and any(s[:-1] == scope[:-1] for s in scopes if s)


def _scope(name):
    """The class or namespace of a function, () for the global namespace, None for another name."""
    found = parts(name)
    if not found:
        return () if not name.startswith('_Z') else None
    components, _, special = found
    return components if special else components[:-1]


def overlap(rows, census):
    """With all planned fills, no entry of a gap may be claimed by two units and no two runs may overlap."""
    wanted = defaultdict(lambda: defaultdict(set))
    for gap, units in census.runs.items():
        for key, positions in units.items():
            wanted[gap][key] |= set(positions)
    for row in rows:
        if row['verdict'] or not row['fills']:
            continue
        entries = {e['name']: n for n, e in enumerate(census.gaps[row['gap']]['entries'])}
        for fill in row['fills']:
            wanted[row['gap']][row['unit']] |= {entries[n] for n in fill['names'] if n in entries}
    for row in rows:
        if row['verdict'] or not row['fills']:
            continue
        gap, mine = census.gaps[row['gap']], wanted[row['gap']][row['unit']]
        span, clash = run(row['side'], sorted(mine), len(gap['entries'])), ''
        for key, positions in sorted(wanted[row['gap']].items()):
            if key == row['unit'] or not positions:
                continue
            record = [int(n) for n in census.snapshot.units[key]['record'].split(':')]
            other = run(Ownership.side(gap, record), sorted(positions), len(gap['entries']))
            if positions & mine:
                clash = 'an entry is claimed by '+key
            elif other[0] <= span[1] and span[0] <= other[1]:
                clash = 'its run overlaps the run of '+key
            if clash:
                break
        row['guards']['overlap'] = clash or 'passed'


# --- unit judge --------------------------------------------------------------------------------

def _judged(item):
    """The unit judge on one object: the functions it counts exact, its row of each function and its claims.

    Runs in a local judge process of the pass, which holds the original and its measurement (bulk_rows.load).
    """
    path, record = item
    from match.unit import run_unit
    started = time.time()
    try:
        _, report, _ = run_unit(bulk_rows._original, ELF.read(path), record, _measurement=bulk_rows._measurement)
    except Unusable as error:
        return dict(reason=str(error)[:200], exact=[], rows={}, claims=[], seconds=round(time.time()-started, 1))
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
    claims = [dict(gap=gid(c['gap']), side=c['side'], valid=c['valid'], claimed=len(c['claimed']),
                   left=len(c['left'])) for c in report['claims']]
    return dict(reason='', exact=sorted(exact.items()), rows=rows, claims=claims,
                seconds=round(time.time()-started, 1))


class Judge:
    """Results of the unit judge by object and record. An unchanged object is never judged twice.

    current: the hashes of the measured objects. The record keeps their results and those judged in this pass.
    """

    def __init__(self, config, current=()):
        self.path = bulk.folder(config, 'place')/'judged.json'
        self.rules = digest([JUDGED, build.judge_hash(), file_hash(config.original(bulk.PROGRAM))])
        saved = bulk.read(self.path, {})
        self.known = saved.get('objects', {}) if saved.get('rules') == self.rules else {}
        self.current, self.used = set(current), set()

    def __call__(self, items):
        """[result] for [(object path, record index)], at most two at a time in the local judge processes."""
        keys = [f'{index} {file_hash(path)}' for path, index in items]
        self.used.update(keys)
        todo = list({k: (str(p), i) for k, (p, i) in zip(keys, items) if k not in self.known}.items())
        for n in range(0, len(todo), 2):
            chunk = todo[n:n+2]
            self.known.update(zip([k for k, _ in chunk], bulk.map_locally(_judged, [i for _, i in chunk])))
            self.known = {k: v for k, v in self.known.items() if k in self.used or k.split(' ')[1] in self.current}
            atomic_json(self.path, dict(rules=self.rules, objects=self.known))
        return [self.known[k] for k in keys]


def claim(result, gap):
    """The claim of a judged object on a gap, or None."""
    return next((c for c in result['claims'] if c['gap'] == gap), None)


# --- gate --------------------------------------------------------------------------------------

def after(snapshot, affected, builds, scores):
    """The snapshot with the objects and scores of a kept trial in place of those of its units."""
    result = copy(snapshot)
    result.builds = snapshot.builds | builds
    result.scores = {k: v for k, v in snapshot.scores.items() if k not in affected} | scores
    result.exact = bulk.exact(result.scores)
    return result


def _tally(values):
    return [len(values), sum(values.values())]


def corpus_view(snapshot, affected, builds, scores):
    """Exact functions of the affected units before and after, the losses judged per unit, and broken units."""
    before, now, lost = {}, {}, {}
    for key in affected:
        old = {r[1]: r[2] for r in snapshot.scores.get(key, ()) if r[3] == 'exact'}
        new = {r[1]: r[2] for r in scores.get(key, ()) if r[3] == 'exact'}
        before.update(old)
        now.update(new)
        lost.update({a: s for a, s in old.items() if a not in new})
    broken = sorted(k for k, b in builds.items() if b['status'] != 'ok' and snapshot.builds.get(k, {}).get('status') == 'ok')
    return dict(before=_tally(before), after=_tally(now), lost=_tally(lost), broken=broken), lost


def unit_view(then, now, gap):
    """The unit judge's claim on the gap before and after, what it counts exact, and what it loses."""
    old, new = dict(then['exact']), dict(now['exact'])
    lost = {a: s for a, s in old.items() if a not in new}
    return dict(before=dict(valid=(claim(then, gap) or {}).get('valid'), exact=_tally(old)),
                after=dict(valid=(claim(now, gap) or {}).get('valid'), exact=_tally(new)),
                lost=_tally(lost), reason=now['reason'] or then['reason']), lost


def defined(path):
    """The global functions which an object defines."""
    return {s.name for s in ELF.read(path).symtab if s.binding == 1 and s.kind == 2 and s.section and s.name}


def _errors(builds, keys):
    from .bulk_work import errors
    for key in keys:
        found = errors(builds.get(key, {}).get('errors', ''))
        if found:
            return '%s:%d: %s' % found[0]
    return (builds.get(next(iter(keys), ''), {}).get('errors') or 'no message').strip().split('\n')[0][:200]


def kind_of(message):
    """The kind of a compiler error which a proposal caused."""
    for pattern, kind in (
            (r'not declared|undeclared|does not name a type|is not a type|has not been declared'
             r'|expected type-specifier|syntax error before|parse error before', 'a type which is not declared there'),
            (r'incomplete type', 'a type which is incomplete there'),
            (r'no matching function for call|uninitialized reference|uninitialized member|without a default',
             'a class without a usable constructor'),
            (r'invalid conversion|cannot convert|discards qualifiers', 'a call which the new signature does not take'),
            (r'prototype for .* does not match|no .* member function declared|is not a member|candidates? (?:is|are)',
             'a definition which no declaration of its class takes'),
            (r'cannot be overloaded|previously declared|redeclared|redefinition|conflicting|ambiguates',
             'a second declaration or definition'),
            (r'is private|is protected|within this context', 'an access which the class does not allow'),
            (r'cannot have .const. method qualifier|declared with type qualifiers', 'const on a static member')):
        if re.search(pattern, message):
            return kind
    return 'another error'


def gate(current, row, changes, stacked, area, judge, original, units):
    """Try one proposal over an overlay with the changes kept before it. Return (trial or None, row of the table).

    units: the units to compile, the own unit first.
    """
    started = time.time()
    key = row['unit']
    index = int(current.units[key]['record'].split(':')[1])
    table = dict(unit=key, gap=row['first'], side=row['side'], fills=dict(Counter(
        f['kind']+(': '+f['form'] if f['form'] else '') for f in row['fills'])), units=len(units))

    def decide(reason, **values):
        return None, dict(table, **values, decision='refused', reason=reason, seconds=round(time.time()-started, 1))
    files = {f: stacked.get(f, [])+changes.get(f, []) for f in set(stacked) | set(changes)}
    affected, builds, scores = bulk.trial(current, files, area, units, keep=True)
    view, lost = corpus_view(current, affected, builds, scores)
    if builds.get(key, {}).get('status') != 'ok':
        message = _errors(builds, [key])
        return decide('does not compile: '+kind_of(message), corpus=view, error=message[:300])
    then, now = judge([(current.builds[key]['folder']/'unit.o', index), (builds[key]['folder']/'unit.o', index)])
    seen, lost_unit = unit_view(then, now, row['gap'])
    values = dict(corpus=view, unit_judge=seen)
    if view['broken']:
        message = _errors(builds, view['broken'])
        return decide(f'breaks {len(view["broken"])} units: '+kind_of(message), error=message[:300], **values)
    if lost or bulk.lost(current, affected, scores)[0]:
        return decide(f'loses {len(lost)} exact functions in the corpus', **values)
    if lost_unit:
        return decide(f'loses {len(lost_unit)} functions which the unit judge counts exact', **values)
    after_, before = defined(builds[key]['folder']/'unit.o'), defined(current.builds[key]['folder']/'unit.o')
    absent = sorted({n for f in row['fills'] for n in f['names']}-after_)
    if absent:
        return decide('the object does not define '+absent[0], **values)
    # Each compilation without a seed draws the names of anonymous namespaces anew.
    extra = sorted(n for n in after_-before-set(original.functions) if '_GLOBAL__N' not in n)
    if extra:
        return decide('the object defines a name the original lacks: '+extra[0], **values)
    if row.get('claim', True):
        if seen['after']['valid'] is not True:
            return decide('the claim is still invalid', **values)
        if seen['after']['exact'][0] <= seen['before']['exact'][0]:
            return decide('the unit judge counts no more functions exact', **values)
    elif seen['after']['exact'][1] <= seen['before']['exact'][1] and view['after'][1] <= view['before'][1]:
        return decide('no more exact bytes in either view', **values)
    return (affected, builds, scores), dict(table, **values, decision='kept', reason='',
                                            seconds=round(time.time()-started, 1))


# --- record and marks --------------------------------------------------------------------------

def read(config):
    """[{unit, file, names, line}] of the written placeholders. line: the hash of the written line without its
    mark."""
    value = bulk.read(config.root/RECORD, {})
    if value and value.get('version') != 1:
        raise ReconError('bulk: invalid placeholder record')
    return value.get('placeholders', [])


def save(config, rows):
    atomic_json(config.root/RECORD, dict(version=1, placeholders=sorted(rows, key=lambda r: (r['file'], r['line']))))


def unmarked(line):
    return line.replace(' '+MARK, '', 1)


def marked(line):
    """The written line with its mark in front of the body."""
    at = line.index(' { }', line.rindex(')'))
    return line[:at]+' '+MARK+line[at:]


def qualified(name):
    """The qualified name with which a definition of an original function is written, or None."""
    if not name.startswith('_Z'):
        return name
    found = parts(name)
    if not found:
        return None
    components, _, special = found
    return '::'.join([*components, ('~' if special[0] == 'D' else '')+components[-1]] if special else components)


def _defined(line):
    """The qualified name which a line of the form of a placeholder defines with the body which the step writes, or
    None. The mark does not count."""
    plain_ = unmarked(line)
    prefix = re.match(r'(?:namespace \w+ \{ )*', plain_)[0]
    names = re.findall(r'namespace (\w+) \{ ', prefix)
    tail = ' { }'+' }'*len(names)
    if not plain_.endswith(tail):
        return None
    head = plain_[len(prefix):-len(tail)]
    depth, at = 0, head.rfind(')')
    while at >= 0:
        depth += (head[at] == ')')-(head[at] == '(')
        if not depth:
            break
        at -= 1
    m = re.search(r'([A-Za-z_~][\w:~]*)\s*$', head[:at]) if at > 0 else None
    return '::'.join([*names, m[1]]) if m else None


def repair(snapshot):
    """Keep the marks true. A definition carries the placeholder mark exactly when its body is the one which the
    step wrote and the judge has not proven its function exact. Return the changes, saved as edits.

    A placeholder is its written line, or where that line is gone, the one line of its file which defines its
    function with the written body. The marks are comments, so a repair changes no object.
    """
    corpus = snapshot.corpus
    config = corpus.config
    written = defaultdict(dict)
    for row in read(config):
        written[row['file']][row['line']] = row
    base = corpus.root/'src'
    found = {p.relative_to(base).as_posix() for p in base.rglob('*') if p.suffix in bulk.SUFFIXES
             and MARK in p.read_text(encoding='utf-8', errors='replace')}
    result = {}
    for name in sorted(found | set(written)):
        text = corpus.text(name)
        if text is None:
            continue
        lines = text.split('\n')
        rows = [written[name].get(digest(unmarked(line))) for line in lines]
        # A written line whose head was changed: its function stays a placeholder while the body is the step's.
        gone = defaultdict(list)
        for row in written[name].values():
            if row not in rows:
                gone[qualified(row['names'][0])].append(row)
        heads = Counter(_defined(line) for line, row in zip(lines, rows) if row is None)
        for n, line in enumerate(lines):
            row = rows[n]
            if row is None and len(gone.get(_defined(line), ())) == 1 and heads[_defined(line)] == 1:
                row = gone[_defined(line)][0]
            exact = row is not None and all(
                any(r[0] == f and r[3] == 'exact' for r in snapshot.scores.get(row['unit'], ())) for f in row['names'])
            if MARK in line and (row is None or exact):
                lines[n] = unmarked(line)
            elif MARK not in line and row is not None and not exact:
                lines[n] = marked(line)
        target = '\n'.join(lines)
        if target != text:
            result[name] = bulk_context.changes(text, target)
    if result:
        bulk.save_edits(config, result)
        log('Bulk placeholder marks repaired in', len(result), 'files', flush=True)
    return result


def note(text):
    """What a worker is told about the placeholders in the files which a request shows."""
    return _NOTE if '/* RECON: placeholder' in text else ''


# --- step --------------------------------------------------------------------------------------

def _target(row):
    return f"place:{row['unit']}:{row['first']}"


def _stamp(texts, current, row, changes):
    """The texts which the units of a proposal read, its holes and its changes."""
    names = set(changes).union(*(texts.closure(current.units[k]) for k in row['affected']))
    return digest([RULE, [(n, digest(texts.text(n) or '')) for n in sorted(names)],
                   [h['name'] for h in row['holes']], sorted(changes.items())])


def signatures(census, rows):
    """Planned rows of the repairs of signatures outside the failing claims: a unit defines a function under a
    signature the original lacks while exactly one original function of that name is free."""
    taken = {h['name'] for r in rows for h in r['holes']}
    result = []
    for wanted, units in sorted(census.lacked.items()):
        free = census.free.get(wanted, [])
        if len(free) != 1 or free[0] in taken:
            continue
        for key, lacking in sorted(units.items()):
            if census.snapshot.units[key]['origin'] != _ORIGIN or len(lacking) != 1:
                continue
            result.append(dict(unit=key, record=census.snapshot.units[key]['record'], gap='', first='signature:'+free[0],
                               side='', holes=[dict(name=free[0], position=None, size=0)], claim=False,
                               lacking=lacking[0], exact=1, own=0, fills=[], work=[], guards={}, verdict=''))
    return result


def _signature_fill(texts, census, row):
    unit = census.snapshot.units[row['unit']]
    one = signature(texts, texts.closure(unit), [census.original.name(row['holes'][0]['name'])], row['lacking'],
                    callers(texts, census.snapshot, census.objects.called.get(row['lacking'], set())-{row['unit']}))
    row['fills'], row['work'] = [], []
    if one.why:
        row['work'].append(dict(name=one.names[0], need='signature: '+one.why, size=0))
        row['changes'] = None
    else:
        row['fills'].append(dict(kind=one.kind, form=one.form, names=one.names, line='', declarations=[]))
        row['changes'] = compose(texts, [one])
    row['files'] = sorted(row['changes'] or ())
    row['affected'] = sorted(census.snapshot.affected(row['changes'] or {}))
    return row['changes']


def align(snapshot, planner, *, limit=None, table=None):
    """Repair the marks, then pass the proposals through the gate one at a time, small closures first. Return the
    number of kept proposals and repaired files.

    Every proposal is judged against the state after the proposals kept before it in the pass. limit: the most
    proposals to try. table: a list which receives the rows of the gate.
    """
    config = snapshot.corpus.config
    repaired = repair(snapshot)
    original = Original(config, planner.image)
    census, texts = Census(snapshot, original), Texts(snapshot.corpus)
    # The proposals build on the repaired texts, which the edits hold already.
    texts.keep(repaired)
    rows = plan(snapshot, original, texts, census)
    proposals = sorted((r for r in rows if r['verdict'] == 'candidate'),
                       key=lambda r: (len(r['affected']), -r['exact_bytes'], r['unit']))
    proposals += signatures(census, rows)
    base = bulk.folder(config, 'place/trial')
    if base.exists():
        shutil.rmtree(base)
    kept, spent, current, table, skipped = 0, 0, snapshot, [] if table is None else table, Counter()
    written = read(config)
    judge = Judge(config, {b['object_sha256'] for b in snapshot.builds.values() if b.get('object_sha256')})
    with ExitStack() as stack:
        for row in proposals:
            if limit is not None and len(table) >= limit:
                break
            if row.get('claim', True) is False:
                changes = _signature_fill(texts, census, row)
            elif set(row['files']) & set(texts.kept):
                changes = fill(texts, census, row['unit'], row)
            else:
                changes = row['changes']
            if not changes or row['work']:
                skipped['no complete fill'] += 1
                continue
            keys = [row['unit']]+sorted(set(row['affected'])-{row['unit']})
            if len(keys) > UNITS:
                skipped['over the bound of units'] += 1
                continue
            stamp = _stamp(texts, current, row, changes)
            if not planner.allowed(_target(row), stamp):
                skipped['tried before'] += 1
                continue
            if len(census.objects.functions.get(row['unit'], ())) > FUNCTIONS:
                skipped['too large for the unit judge'] += 1
                continue
            probe = keys[:1] if len(keys) > PROBE_UNITS else keys
            if spent and spent+len(probe) > PASS_UNITS:
                skipped['over the bound of the pass'] += 1
                continue
            # The scoring pool starts with the first trial, so a pass without one starts no process.
            if bulk._shared is None:
                stack.enter_context(bulk.scoring(config))
            area = base/str(kept)
            try:
                result, entry = gate(current, row, changes, texts.kept, area, judge, original, probe)
                spent += len(probe)
                if result and probe != keys:
                    if spent+len(keys) > PASS_UNITS:
                        skipped['over the bound of the pass'] += 1
                        continue
                    result, entry = gate(current, row, changes, texts.kept, area, judge, original, keys)
                    spent += len(keys)-1
            except ReconError as error:
                if 'build_host' not in str(error):
                    raise
                # The host may answer in the next pass. An error of the host is no attempt, so it is not noted.
                log('Bulk placement stopped:', error, flush=True)
                break
            table.append(entry)
            log('Bulk placement', row['unit'], row['first'][:60], entry['decision'], entry['reason'][:100], flush=True)
            if result is None:
                # Every input of the trial is in the stamp, so the same texts give the same refusal.
                planner.note(_target(row), stamp, entry['reason'], final=True)
                continue
            # The record first: a row whose edit is missing names no line, an edit without its row loses its mark.
            main = current.units[row['unit']]['name'].removeprefix('src/')
            written += [dict(unit=row['unit'], file=main, names=one['names'], line=digest(unmarked(one['line'])))
                        for one in row['fills'] if one['kind'] == 'placeholder']
            save(config, written)
            bulk.save_edits(config, changes)
            texts.keep(changes)
            current = after(current, *result)
            kept += 1
    if skipped:
        log('Bulk placements not tried', dict(skipped), flush=True)
    return kept+len(repaired)
