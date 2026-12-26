"""The rules for source, checked on every reply which the bulk stage tries.

A reply answers for what it adds, never for what was there before. Before the compilation, the lines it adds
are read as the preprocessor reads them, with their line splices joined, and searched for constructs which the
rules of the tree exclude. After the compilation, the objects of each unit show definitions which the original does
not hold, definitions of the original which disappeared and functions cut down to a stub. A unit of a build job has
no object before, so the source of its files is compared as well.
"""
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict, namedtuple
from functools import lru_cache
import os
import re

from match import ELF
from . import bulk, bulk_context, bulk_convert, bulk_lines, bulk_listing, bulk_marks


# Larger than a body which returns at once, smaller than a function which does something.
STUB_BYTES = 16
# The start of every refusal.
REFUSAL = 'rule: '
_SHOWN = 3
# Assembler, attributes, built-ins and checks of the compiler, in each of their spellings.
_CONSTRUCT = re.compile(r'\b(?:_*asm_*|__attribute\w*|__declspec|_Pragma|__pragma|__builtin_\w+|__sync_\w+|'
                        r'__atomic_\w+|__GNU[CG]\w*|__clang\w*|_MSC_\w+|__INTEL_COMPILER|__OPTIMIZE\w*|'
                        r'__VERSION__)\b')
# Extensions of the language. The conversion writes __typeof__ for deduced types: that spelling is the tree's own.
_EXTENSION = re.compile(r'\b(?:typeof|__typeof|__extension__|__restrict\w*|__label__|__thread|__alignof\w*|'
                        r'__inline\w*|__forceinline|__volatile\w*|__int128|__try|__except|__finally)\b')
# Tokens which make other tokens or directives, and statement expressions.
_TOKENS = re.compile(r'##|%:|<%|%>|\(\s*\{')
_RESERVED = re.compile(r'\b__\w+')
# Reserved names which every compiler of the tree knows alike.
_STANDARD = frozenset(('__FILE__', '__LINE__', '__DATE__', '__TIME__', '__FUNCTION__', '__PRETTY_FUNCTION__',
                       '__func__', '__cplusplus', '__STDC__', '__typeof__'))
# Reserved names of platforms and builds which a condition may test. Names without a leading underscore are the
# project's own, and DEDICATED is the switch of the dedicated server.
_PLATFORM = frozenset('_WIN32 _WIN64 _WINDOWS __WIN32__ _LINUX __linux__ __linux _UNIX __unix__ __unix _MACOSX '
                      '__APPLE__ __MACH__ _XBOX _X360 _PS2 _PS3 _PSP _NITRO _REVOLUTION __CYGWIN__ __MINGW32__ '
                      '__FreeBSD__ __i386__ _M_IX86 __x86_64__ _M_X64 __LP64__ __aarch64__ _DEBUG'.split())
# The tree's own test of the Linux dedicated server, and the test of the language of a header.
_DEDICATED = re.compile(r'\bDEDICATED\s*&&\s*!\s*defined\s*\(\s*_MSC_VER\s*\)')
_LANGUAGE = re.compile(r'\bdefined\s*(?:\(\s*__cplusplus\s*\)|__cplusplus\b)')
_CONDITION = re.compile(r'\b(?:__\w+|_[A-Z]\w*)')
_DIRECTIVES = re.compile(r'^[ \t]*#[ \t]*(\w*)([^\n]*)', re.M)
_DEFINE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(?:\(([^)\n]*)\))?([^\n]*)', re.M)
# A pasting of two tokens of which the first is a name. After a comma it removes the comma, which pastes nothing.
_PASTED = re.compile(r'\b(\w+)\s*##\s*(\w*)')
_INCLUDE = re.compile(r'[ \t]*#[ \t]*include[ \t]*(?:"([^"\n]*)"|<([^>\n]*)>)')
_SPLICE = re.compile(r'\\[ \t]*\n')
# A mark of the stage with its whole comment, so that only the same mark pays for it.
_STAGE_MARK = re.compile(r'/\*\s*RECON:(?:[^*]|\*(?!/))*(?:\*/)?')
_WORD = re.compile(r'\b[A-Za-z_]\w*')
_DIRECTIVE = re.compile(r'[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b')
# The compilers also end a line at a carriage return and take form feed and vertical tab as white space, also
# around the # of a directive and after the backslash of a splice. The tree holds none of these characters.
_CONTROL = re.compile(r'[\x00-\x08\x0b-\x1f\x7f]')
_CONDITIONS = frozenset(('if', 'ifdef', 'ifndef', 'elif', 'else', 'endif', 'defined'))
# The stub of the context step and its mark. A mark outside a whole stub is no stub.
_STUB = bulk_context._STUB
_STUB_MARK = '/* RECON: stub'
_LINES = re.compile(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', re.M)
# An operator is read in any spacing of its sign: `operator [ ]` and `operator new [ ]` are a name of their own,
# and so is the type of a conversion in several words, `operator const char*`.
_NAME = re.compile(r'((?:[A-Za-z_]\w*\s*(?:<[^(){};]*>\s*)?::\s*)*'
                   r'(?:operator\s*(?:\(\s*\)|\[\s*\]|(?:new|delete)(?:\s*\[\s*\])?(?!\w)|[^\s(]+|[A-Za-z_][\w\s:<>,*&]*?)'
                   r'|~?\s*[A-Za-z_]\w*))\s*\(')
_CLASS = re.compile(r'\b(?:struct|class|union)\s+(\w+)[^;{}()<>]*(?:<[^;{}()]*>[^;{}()<>]*)*\{')
_KEYWORDS = frozenset(('if', 'for', 'while', 'switch', 'return', 'sizeof', 'catch', 'throw', '__attribute__'))
# A body which does nothing: empty statements and blocks, discarded parameters, and at most the return of a
# constant, a name, a member, a cast of one of these or a default value.
_EMPTY = re.compile(r'(?:\s|;|\{\s*\}|\(\s*void\s*\)\s*\w+\s*;)*'
                    r'(?:return\s*(?:\(\s*[\w:<>*&\s]+\)\s*)*'
                    r'(?:[-+]?\s*[\d.][\w.]*|[A-Za-z_][\w:]*(?:\s*(?:\.|->)\s*\w+)*(?:\s*\(\s*\))?|\*\s*this)?'
                    r'\s*;)?(?:\s|;|\{\s*\})*')
# A constructor which initialises its members does something without a statement.
_INITIALISES = re.compile(r'\)\s*:(?!:)')
_VARIANT = re.compile(r'([CD])[0-5](?=E|I)')
_ANONYMOUS = re.compile(r'(\d+)_GLOBAL__N_')


def verdict(found):
    """'' or the refusal of a reply, naming its first findings."""
    if not found:
        return ''
    more = f'; and {len(found)-_SHOWN} more' if len(found) > _SHOWN else ''
    return REFUSAL+'; '.join(detail for _, detail in found[:_SHOWN])+more


def changed(text, rows):
    """The text after the changes which apply, and for each of its lines the line it was, or None.

    Changes which do not apply are left out, as the trial refuses them.
    """
    origin = list(range(text.count('\n')+1)) if text is not None else []
    for change in rows:
        old, new = change['old'], change['new']
        if old is None or old == '' and text is None:
            text, origin = new, [None]*(new.count('\n')+1)
        elif text is not None and old and text.count(old) == 1:
            at = text.index(old)
            # A change of whole lines leaves the line after it alone.
            whole = old.endswith('\n') and new.endswith('\n')
            first, last = text.count('\n', 0, at), text.count('\n', 0, at+len(old)-whole)
            text = text[:at]+new+text[at+len(old):]
            origin[first:last+1] = [None]*(text.count('\n', 0, at+len(new)-whole)-first+1)
    return text, origin


def _masked(text):
    return bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)


class Source:
    """A text as the preprocessor reads it: line splices joined, and comments and literals blanked in its code."""

    def __init__(self, text):
        parts, self.splices, at, size = [], [], 0, 0
        for m in _SPLICE.finditer(text):
            parts.append(text[at:m.start()])
            size += m.start()-at
            self.splices.append(size)
            at = m.end()
        parts.append(text[at:])
        self.raw = ''.join(parts)
        self.code = _masked(self.raw)
        self.breaks = [m.start() for m in re.finditer('\n', self.raw)]

    def line(self, at):
        """The line of the text, from zero, which holds an offset of the joined text."""
        return bisect_left(self.breaks, at)+bisect_right(self.splices, at)

    def rows(self):
        """The code of each line of the text, as the joined text reads it."""
        cuts = sorted([(s, 0) for s in self.splices]+[(b, 1) for b in self.breaks])
        rows, at = [], 0
        for offset, width in cuts:
            rows.append(self.code[at:offset])
            at = offset+width
        rows.append(self.code[at:])
        return rows


# --- constructs --------------------------------------------------------------------------------

def _kind(token):
    if token.startswith(('__builtin_', '__sync_', '__atomic_')):
        return 'built-in'
    if 'asm' in token:
        return 'inline assembler'
    if token in ('_Pragma', '__pragma'):
        return 'pragma'
    if token.startswith(('__attribute', '__declspec')):
        return 'attribute'
    return 'compiler check'


def _argument(code, end):
    """The end of a construct together with the bracketed argument which follows it."""
    m = re.compile(r'\s*\(').match(code, end)
    if m and (closing := bulk_convert.close(code, m.end()-1, '(', ')')) > 0:
        return closing+1
    return end


def _blank(m):
    return re.sub(r'[^\n]', ' ', m[0])


def _included(line, name, exists):
    """'' or why the include of one directive reads a file outside the tree."""
    m = _INCLUDE.match(bulk_convert.MASK.sub(lambda c: c[0] if c[0][0] in '"\'' else ' ', line))
    if not m:
        return 'include of a computed name'
    target = m[1] if m[1] is not None else m[2]
    if not os.path.isabs(target) and not os.path.normpath(target).startswith('..'):
        return ''
    # A name which climbs is read from the folder of its file first, if it is a file of the tree there.
    here = os.path.normpath(os.path.join(os.path.dirname(name), target))
    if m[1] is not None and not os.path.isabs(target) and not here.startswith('..') and exists(here):
        return ''
    return f'include of `{target}` outside the tree'


Context = namedtuple('Context', 'names macros pattern exists switches', defaults=(frozenset(),))


def constructs(source, name, context):
    """[(first line, last line, what, text)] of the constructs of a text, in order.

    text is the construct as written, with its argument or its whole directive. A definition of a switch, a
    name which a condition of the closure tests, is one: it can turn code of the tree on.
    """
    code, raw, found = source.code, source.raw, []

    def add(start, end, what):
        found.append((source.line(start), source.line(max(start, end-1)), what, ' '.join(raw[start:end].split())))
    # Directives are read as a whole below. Only definitions of macros are code.
    plain = _DIRECTIVES.sub(lambda m: m[0] if m[1] == 'define' else _blank(m), code)
    for m in _CONSTRUCT.finditer(plain):
        add(m.start(), _argument(plain, m.end()), f'{_kind(m[0])} `{m[0]}`')
    for m in _EXTENSION.finditer(plain):
        add(m.start(), _argument(plain, m.end()), f'compiler extension `{m[0]}`')
    for m in _TOKENS.finditer(plain):
        add(m.start(), m.end(), 'token pasting `##`' if m[0] == '##' else
            'statement expression' if '{' in m[0] else f'digraph `{m[0]}`')
    for m in _RESERVED.finditer(plain):
        if not (m[0] in _STANDARD or m[0] in context.names or _CONSTRUCT.fullmatch(m[0]) or _EXTENSION.fullmatch(m[0])):
            add(m.start(), m.end(), f'reserved name `{m[0]}`')
    if context.pattern:
        for m in context.pattern.finditer(plain):
            file, what = context.macros[m[0]]
            add(m.start(), _argument(plain, m.end()), f'macro `{m[0]}` {what} in {file}')
    for m in _DIRECTIVES.finditer(code):
        kind, rest = m[1], m[2]
        if kind == 'pragma' and rest.split() != ['once']:
            add(m.start(), m.end(), '`#pragma`')
        elif kind in ('if', 'ifdef', 'ifndef', 'elif'):
            condition = f'defined({rest.strip()})' if kind in ('ifdef', 'ifndef') else rest
            for c in _CONDITION.finditer(_LANGUAGE.sub(' ', _DEDICATED.sub(' ', condition))):
                if c[0] not in _PLATFORM:
                    add(m.start(), m.end(), f'compiler check `{c[0]}`')
        elif kind in ('include_next', 'import', 'line'):
            add(m.start(), m.end(), f'directive `#{kind}`')
        elif kind.isdigit():
            add(m.start(), m.end(), 'line marker')
        elif kind == 'include' and (problem := _included(raw[m.start():m.end()], name, context.exists)):
            add(m.start(), m.end(), problem)
        elif kind in ('define', 'undef') and (word := _WORD.match(rest.strip())) and word[0] in context.switches:
            add(m.start(), m.end(), f'definition of `{word[0]}`, which a condition tests,')
    for m in _STAGE_MARK.finditer(raw):
        add(m.start(), m.end(), 'a mark of the stage')
    return sorted(found)


_DEFINITION = re.compile(r'[ \t]*#[ \t]*(?:define|undef)\b')


def added_constructs(name, before, after, origin, context):
    """Constructs on the lines which the reply adds to one file and not on those it replaces.

    A kept line whose code the reply uncovers counts as added, and so does one which loses a condition it was
    under: the reply turns it on. A definition of a macro also counts as added under any other conditions. A
    construct of the replaced lines may come back in their place only as it was written and under the same
    conditions, and a definition of a switch in them must come back so.
    """
    old, new = Source(before or ''), Source(after)
    old_rows, new_rows = old.rows(), new.rows()
    old_groups, new_groups = _groups(old_rows)[0], _groups(new_rows)[0]

    def changed_line(n, was):
        if new_rows[n] != old_rows[was]:
            return True
        if new_groups[n] == old_groups[was]:
            return False
        return not set(old_groups[was]) <= set(new_groups[n]) or bool(_DEFINITION.match(new_rows[n]))
    added = [was is None or changed_line(n, was) for n, was in enumerate(origin)]
    # Each run of added lines replaces the old lines between the kept lines around it.
    hunk, ranges, last = [None]*len(origin), [], -1
    for n, was in enumerate(origin):
        if added[n]:
            if not n or not added[n-1]:
                ranges.append([last+1, len(old_rows)])
            hunk[n] = len(ranges)-1
        else:
            if n and added[n-1]:
                ranges[-1][1] = was
            last = was
    paid, switches = [Counter() for _ in ranges], [[] for _ in ranges]
    for first, end, what, text in constructs(old, name, context):
        for k, (low, high) in enumerate(ranges):
            if first < high and end >= low:
                paid[k][text, old_groups[first]] += 1
                if what.startswith('definition of'):
                    switches[k].append(((text, old_groups[first]), first, what))
    found = []
    for first, end, what, text in constructs(new, name, context):
        lines = [n for n in range(first, end+1) if added[n]]
        if not lines:
            continue
        available, groups = paid[hunk[lines[0]]], new_groups[first]
        # A construct under more conditions than before is still the one it was, a definition only under the same.
        key = next((k for k in [(text, groups)]+sorted(available) if k[0] == text and available[k] and (
            k[1] == groups or not what.startswith('definition of') and set(k[1]) <= set(groups))), None)
        if key:
            available[key] -= 1
        else:
            found.append(('construct', f'{what} at {name}:{lines[0]+1}'))
    # A switch which the reply no longer defines there turns code on or off as well.
    for k, rows in enumerate(switches):
        for key, first, what in rows:
            if paid[k][key]:
                paid[k][key] -= 1
                found.append(('construct', f'removal of the {what} from {name}:{first+1}'))
    return found


_FACTS = {}
_DEFINED = re.compile(r'^[ \t]*#[ \t]*(?:define|undef)[ \t]+(\w+)', re.M)
_GUARD = re.compile(r'\s*!\s*defined\s*\(?\s*(\w+)\s*\)?\s*')


def _tested(code):
    """The names which the conditions of a text test. A guard, `#ifndef X` before `#define X`, tests none."""
    rows, names = code.split('\n'), set()
    for n, row in enumerate(rows):
        m = _DIRECTIVE.match(row)
        if not m or m[1] in ('else', 'endif'):
            continue
        rest = row[m.end():]
        words = [w for w in _WORD.findall(rest) if w not in _CONDITIONS]
        if m[1] in ('ifdef', 'ifndef'):
            words = words[:1]
        guarded = words[:1] if m[1] == 'ifndef' else [g[1]] if m[1] == 'if' and (g := _GUARD.fullmatch(rest)) else []
        if guarded:
            following = next((r for r in rows[n+1:] if r.strip()), '')
            if (d := _DEFINED.match(following)) and d[1] == guarded[0]:
                continue
        names.update(words)
    return frozenset(names)


def _facts(text):
    """({macro: definitions}, reserved names in code, {macro: parameters}, names which its conditions test,
    names which it defines or undefines) of one file, kept for its text.
    """
    key = len(text), hash(text)
    found = _FACTS.get(key)
    if found is None:
        if len(_FACTS) > 20000:
            _FACTS.clear()
        code = Source(text).code
        macros, parameters = defaultdict(str), {}
        for m in _DEFINE.finditer(code):
            macros[m[1]] += ' '+m[3]
            if m[2] is not None:
                parameters.setdefault(m[1], frozenset(_WORD.findall(m[2])) | ({'__VA_ARGS__'} if '...' in m[2] else set()))
        plain = _DIRECTIVES.sub(lambda m: m[0] if m[1] == 'define' else _blank(m), code)
        found = _FACTS[key] = (dict(macros), frozenset(_RESERVED.findall(plain)), parameters, _tested(code),
                               frozenset(_DEFINED.findall(code)))
    return found


def _read(corpus, path):
    if path.startswith('src/'):
        return corpus.text(path.removeprefix('src/'))
    file = corpus.path(path)
    return file.read_text(encoding='utf-8', errors='replace') if file.is_file() else None


def _construct(body):
    """Whether a macro body holds a construct. Pasting is judged by what it pastes, in context()."""
    return bool(_CONSTRUCT.search(body) or _EXTENSION.search(body))


def context(corpus, files, exists=lambda name: False):
    """What the rules take from the include closure of the units: the reserved names its code uses, its macros
    whose definition holds a construct, and its macros which paste their arguments into other tokens, each
    directly or through another such macro.
    """
    names, bodies, where, parameters, tested = set(), defaultdict(str), {}, {}, set()
    for path in sorted(files):
        text = _read(corpus, path)
        if text is not None:
            macros, used, own, conditions, _ = _facts(text)
            names |= used
            tested |= conditions
            for macro, body in macros.items():
                bodies[macro] += body
                # The file of the definition which holds the construct, else of the first one.
                if macro not in where or _construct(body) and not _construct(where[macro][1]):
                    where[macro] = path.removeprefix('src/'), body
            for macro, values in own.items():
                parameters[macro] = parameters.get(macro, frozenset()) | values
    words = {macro: set(_WORD.findall(body)) for macro, body in bodies.items()}
    bad = {macro for macro, body in bodies.items() if _construct(body)}
    while more := {macro for macro, used in words.items() if macro not in bad and used & bad}:
        bad |= more
    # Pasted arguments can spell any construct from harmless pieces. A macro which passes its arguments on to
    # such a macro counts as one.
    pastes = {macro for macro, values in parameters.items()
              if any({m[1], m[2]} & values for m in _PASTED.finditer(bodies[macro]))}
    while more := {macro for macro, values in parameters.items()
                   if macro not in pastes and words[macro] & pastes and words[macro] & values}:
        pastes |= more
    found = {macro: (where[macro][0], 'of a construct') for macro in bad}
    found.update({macro: (where[macro][0], 'which pastes its arguments') for macro in pastes - bad})
    pattern = re.compile(r'\b(?:'+'|'.join(sorted(map(re.escape, found)))+r')\b') if found else None
    return Context(frozenset(names), found, pattern, exists, _switches(tested, words))


def _switches(tested, words):
    """The names which conditions test, and the names of the definitions of those which are macros."""
    switches = set(tested)
    while more := {w for macro in switches & words.keys() for w in words[macro]} - switches - _CONDITIONS:
        switches |= more
    return frozenset(switches)


def _controls(name, after, origin):
    """A control character on a line which the reply adds. The compilers also end a line at a carriage return
    and take form feed and vertical tab as white space, which the rules would not see."""
    for m in _CONTROL.finditer(after):
        n = after.count('\n', 0, m.start())
        if origin[n] is None:
            return [('control', f'control character U+{ord(m[0]):04X} at {name}:{n+1}')]
    return []


def _stubs(text):
    """[(line, stub, (owner, name) of the function after it)] of the stubs of the context step in a text."""
    if not text or _STUB_MARK not in text:
        return []
    keys = [(first, key) for first, _, key, *_ in bodies(text) if key[0] or not key[1].startswith('stub_')]
    return [(line, m[0].strip(), next((key for first, key in keys if first >= line), None))
            for m in _STUB.finditer(text) for line in [text.count('\n', 0, m.start())]]


def _stub_findings(name, before, after, origin):
    """A reply leaves each stub of the context step as it is and before its function, and writes no other mark
    of a stub: the installed source would show the function after a mark as unfinished."""
    old, new = _stubs(before), _stubs(after)
    extra = after.count(_STUB_MARK)-len(new)-((before or '').count(_STUB_MARK)-len(old))
    if [s[1:] for s in old] == [s[1:] for s in new] and extra <= 0:
        return []
    rows = after.split('\n')
    differ = next((a for a, b in zip(new, old) if a[1:] != b[1:]), None)
    line = (differ[0] if differ else
            next((n for n, was in enumerate(origin) if was is None and _STUB_MARK in rows[n]), None) or
            next((n for n, was in enumerate(origin) if was is None), 0))
    return [('stub', f'a stub of the context step is written, moved or changed at {name}:{line+1}')]


def text_findings(corpus, changes, current):
    """What the changes add to the files of the corpus which the rules refuse. current: the context of the include
    closure of the units which read them."""
    found = []
    for name, rows in sorted(changes.items()):
        if bulk._editable(name):
            before = corpus.text(name)
            after, origin = changed(before, rows)
            if after is not None:
                found += _controls(name, after, origin)
                found += added_constructs(name, before, after, origin, current)
                found += _stub_findings(name, before, after, origin)
    return found


class _Text:
    """A changed file as the include closure reads it."""

    def __init__(self, text):
        self.text = text

    def is_file(self):
        return True

    def read_text(self, encoding=None, errors=None):
        return self.text


def _readers(snapshot, paths):
    """The units of the reference whose include closure holds one of the files."""
    corpus, found = snapshot.corpus, set()
    for key, unit in snapshot.units.items():
        if unit.get('origin', 'reference') == 'reference':
            try:
                if paths & corpus.closure(unit['name']):
                    found.add(key)
            except OSError:
                continue
    return found


def _switched(corpus, before, after):
    """Files which enter or leave the include closure and define a switch which the files that stay test."""
    entered, left = after-before, before-after
    if not entered and not left:
        return []
    switches, found = context(corpus, before & after).switches, []
    for path in sorted(entered | left):
        text = _read(corpus, path)
        for name in sorted(_facts(text)[4] & switches) if text is not None else ():
            shown = path.removeprefix('src/')
            found.append(('switch', f'include of {shown}, which defines `{name}`, which a condition tests'
                          if path in entered else
                          f'{shown}, which defines `{name}`, which a condition tests, is no longer included'))
    return found


def _check(snapshot, changes, units):
    """The findings of a part of the changes before the compilation, with the scope of all of them.

    Every file which the changes write must be read by a unit of the job. The context of the rules comes from the
    include closure, with the changes, of the job's units and of every other unit which reads a changed file, so
    that a header which the reply includes, or another unit which reads a changed header, lends its macros.
    """
    corpus = snapshot.corpus
    overlay = {}
    for name, rows in changes.items():
        if bulk._editable(name) and (after := changed(corpus.text(name), rows)[0]) is not None:
            overlay['src/'+name] = _Text(after)
    own = set().union(*(corpus.closure(snapshot.units[key]['name'], overlay) for key in units))
    others = _readers(snapshot, set(overlay))-set(units)
    after = set().union(own, *(corpus.closure(snapshot.units[key]['name'], overlay) for key in others))
    before = set().union(*(corpus.closure(snapshot.units[key]['name']) for key in set(units) | others))
    current = context(corpus, after, lambda name: name in changes or corpus.text(name) is not None)
    switched = _switched(corpus, before, after)

    def findings(part, whole):
        found = [('scope', f'{name} is read by no unit of the job; change only files which its units read')
                 for name in sorted(part) if 'src/'+name in overlay and 'src/'+name not in own]
        found += text_findings(corpus, part, current)
        # A block takes part in a change of the closure if it writes an include or a new file.
        if whole or any('include' in (c['old'] or '')+c['new'] or corpus.text(name) is None
                        for name, rows in part.items() for c in rows):
            found += switched
        return found
    return findings


def added(snapshot, changes, units):
    """'' or a refusal of what a reply adds to the files of the given units. It runs before the compilation."""
    if not changes:
        return ''
    return verdict(_check(snapshot, changes, units)(changes, True))


def refused(snapshot, changes, units):
    """The blocks of the changes which the rules refuse on their own, before the compilation."""
    findings = _check(snapshot, changes, units)
    return [change for name, rows in changes.items() for change in rows if findings({name: [change]}, False)]


# --- definitions in source ---------------------------------------------------------------------

def _key(header):
    """(owner, name) of the function a header defines. The owner is empty if the header names none."""
    for m in _NAME.finditer(header):
        sign = re.search(r'\boperator\b', m[1])
        name = re.sub(r'\s+', '', m[1][:sign.start()] if sign else m[1])
        while '<' in name and name != (name := re.sub(r'<[^<>]*>', '', name)):
            pass
        parts = name.split('::')
        if sign:
            parts[-1] = _last(m[1][sign.start():])
        if parts[-1] not in _KEYWORDS:
            return parts[-2] if len(parts) > 1 else '', parts[-1]
    return '', ''


_CONVERSION = re.compile(r'operator\s+(?!(?:new|delete)\b)([A-Za-z_].*)', re.S)


def _last(name):
    """A last name as the keys spell it, without blanks. A conversion operator has the qualifiers of its type after
    the type, as the demangler writes it: `operator const char*` is `operatorcharconst*`."""
    if m := _CONVERSION.fullmatch(name.strip()):
        lead, *rest = re.split(r'(?=[*&])', m[1], maxsplit=1)
        words = lead.split()
        name = 'operator'+''.join([w for w in words if w not in ('const', 'volatile')]
                                  + sorted(w for w in words if w in ('const', 'volatile'))+rest)
    return re.sub(r'\s+', '', name)


def _groups(rows):
    """For each line the conditional groups around it, and around the line after it.

    A group is (its opening directive, the directive of the present branch), from the outside in.
    """
    stack, at, following = [], [], []
    for row in rows:
        m = _DIRECTIVE.match(row)
        at.append(tuple(stack))
        text = ' '.join(row.split())
        if m and m[1] in ('if', 'ifdef', 'ifndef'):
            stack.append((text, text))
        elif m and m[1] in ('elif', 'else') and stack:
            stack[-1] = (stack[-1][0], text)
        elif m and m[1] == 'endif' and stack:
            stack.pop()
        following.append(tuple(stack))
    return at, following


def hidden(before, after, origin):
    """Lines which the reply puts under conditions they were not under before. Such a line may not be compiled.

    A kept line is compared with its old place, an added line with the lines it replaces and the line before
    them. A condition whose text the reply changes is a new one. The #else branch of a group which the reply
    opens counts as compiled, its other branches as not compiled.
    """
    old_rows = Source(before or '').rows()
    old, following = _groups(old_rows)
    new, _ = _groups(Source(after).rows())
    # The groups which the lines replaced by each run of added lines were under.
    known, last, result = [], -1, set()
    for n, was in enumerate(origin):
        if was is None:
            if not n or origin[n-1] is not None:
                upcoming = next((o for o in origin[n:] if o is not None), len(old_rows))
                known = set(following[last]) if last >= 0 else set()
                # A directive is no code: the closing line of a group does not lend its group.
                known.update(*(old[k] for k in range(last+1, upcoming) if not _DIRECTIVE.match(old_rows[k])))
            expected = known
        else:
            expected, last = set(old[was]), was
        opened = {group[0] for group in expected}
        for group in new[n]:
            if group not in expected and not (group[1].startswith(('#else', '# else')) and group[0] not in opened):
                result.add(n)
                break
    return result


def _classes(masked):
    """[(brace, closing brace, name)] of the class definitions of a masked text."""
    result = []
    for m in _CLASS.finditer(masked):
        end = bulk_convert.close(masked, m.end()-1, '{', '}')
        if end > 0:
            result.append((m.end()-1, end, m[1]))
    return result


def bodies(text, touched=frozenset(), hide=frozenset()):
    """[(first line, header, (owner, name), empty, touched, hidden)] of the function bodies of a text.

    Lines are counted from zero. The owner of a body inside a class is the innermost class. A body is
    touched if the reply changes one of its lines, and a line in hide does not count as code.
    """
    if text is None:
        return []
    masked = _LINES.sub(_blank, _masked(text))
    starts = [0]+[m.end() for m in re.finditer('\n', masked)]
    code = '\n'.join(' '*len(row) if n in hide else row for n, row in enumerate(masked.split('\n')))
    classes = _classes(masked)
    result = []
    for first, last, header in bulk_lines.functions(text):
        brace = masked.index('{', masked.index(header, starts[first])+len(header))
        end = bulk_convert.close(masked, brace, '{', '}')
        empty = not _INITIALISES.search(header) and bool(_EMPTY.fullmatch(code[brace+1:end]))
        owner, name = _key(header)
        if not owner:
            owner = max(((a, n) for a, b, n in classes if a < brace < b), default=(0, ''))[1]
        result.append((first, re.sub(r'\s+', ' ', header), (owner, name), empty,
                       any(n in touched for n in range(first, last+1)), first in hide))
    return result


def file_bodies(before, after, origin):
    """(bodies before, bodies after) of one changed file."""
    added = {n for n, was in enumerate(origin) if was is None}
    removed = set(range(before.count('\n')+1))-set(origin) if before is not None else set()
    return bodies(before, removed), bodies(after, added, hidden(before, after, origin))


def _views(corpus, changes):
    """{file: (bodies before, bodies after)} of the changed files."""
    result = {}
    for name, rows in sorted(changes.items()):
        if bulk._editable(name):
            before = corpus.text(name)
            after, origin = changed(before, rows)
            if after is not None:
                result[name] = file_bodies(before, after, origin)
    return result


def _same(key, parts):
    """Whether a source name can be the function of a symbol's (owner, name)."""
    return key[1] == parts[1] and key[0] in ('', parts[0])


def _closure(corpus, units, changes):
    """The files of the units which the reply leaves alone."""
    return sorted(set().union(*(corpus.closure(u) for u in units)) - {'src/'+n for n in changes})


def elsewhere(corpus, units, changes):
    """Whether a file of the units which the reply leaves alone defines a function, by (owner, name)."""
    files = _closure(corpus, units, changes)
    found = {}

    def defined(key):
        for path in files:
            text = corpus.text(path.removeprefix('src/')) if path.startswith('src/') else None
            if text and re.search(r'(?<![\w~])'+_spelled(key[1])+r'\s*\(', text):
                if path not in found:
                    found[path] = {k for _, _, k, *_ in bodies(text)}
                if key in found[path]:
                    return True
        return False
    return defined


def _spelled(name):
    """A pattern of a last name as `_key` or `bulk_listing.qualified` gives it, in any spacing of the source: an
    operator with or without blanks around and inside its sign, `operator new[]` as `operator new [ ]`, and a
    destructor with blanks after the tilde. A conversion operator is found as any conversion: the keys of the
    bodies decide which one it is."""
    sign = name[8:].strip() if name.startswith('operator') else ''
    if re.match(r'[A-Za-z_]', sign) and not re.fullmatch(r'(?:new|delete)\s*(?:\[\s*\])?', sign):
        return r'\boperator\s+[A-Za-z_][\w\s:<>,*&]*?'
    if sign:
        return r'\boperator'+''.join(r'\s*'+re.escape(c) for c in name[8:].replace(' ', ''))
    if name.startswith('~'):
        return r'~\s*'+re.escape(name[1:].strip())
    return re.escape(name)


def _sources(corpus, files, names):
    """(owner, name) of the bodies in those files which may define one of the names."""
    if not names:
        return set()
    pattern = re.compile(r'(?<![\w~])(?:'+'|'.join(sorted(map(_spelled, names)))+r')\s*\(')
    keys = set()
    for path in files:
        text = corpus.text(path.removeprefix('src/')) if path.startswith('src/') else None
        if text and pattern.search(text):
            keys |= {k for _, _, k, *_ in bodies(text)}
    return keys


def source_findings(original, views, scores, defined=lambda key: False):
    """Definitions which a build job removed, put under a new condition or emptied, from its source.

    defined tells whether a file outside the change defines a function, which another may then replace.
    """
    _, pairs, names, largest = original
    exact = None
    # Overloads differ in their headers. A second copy of one header may go, and so may overloads beyond
    # the number which the original holds.
    before, after, first = defaultdict(set), defaultdict(set), {}
    found = []
    for file, (old, new) in sorted(views.items()):
        for line, header, key, *_ in old:
            before[key].add(header)
            first.setdefault(key, f'{file}:{line+1}')
        for _, header, key, *_, hide in new:
            if not hide:
                after[key].add(header)
        # Bodies are compared by header among those the reply changes. Several classes can share one.
        full, emptied, places = Counter(), Counter(), {}
        for _, header, _, empty, touched, _ in old:
            if touched:
                full[header] += not empty
                emptied[header] -= empty
        for line, header, key, empty, touched, hide in new:
            # A function of the original which is that small has nothing to cut.
            if touched and empty and not hide and max(
                    (size for owner, size in largest.get(key[1], {}).items() if key[0] in ('', owner)),
                    default=0) > STUB_BYTES:
                if exact is None:
                    # A function which is exact after the change is that small in the original.
                    exact = {_parts(r[0]) for rows in scores.values() for r in rows if r[3] == 'exact'}
                    exact |= {('', name) for _, name in exact}
                if key in exact:
                    continue
                emptied[header] += 1
                places.setdefault(header, (line, key))
        for header, count in sorted(emptied.items()):
            if count > 0 and full[header]:
                line, key = places[header]
                found.append(('stub', f'the body of {"::".join(filter(None, key))} at {file}:{line+1} is '
                                      'emptied; keep its code'))
    for key in sorted(before):
        held = pairs.get(key, 0) if key[0] else int(key[1] in names)
        if key[1] and len(after[key]) < min(len(before[key]), held) and not defined(key):
            found.append(('removed', f'the definition of {"::".join(filter(None, key))} at {first[key]} is removed '
                                     'or put under a new condition'))
    return found


# --- definitions in objects --------------------------------------------------------------------

@lru_cache(maxsize=2)
def originals(image):
    """The functions which the original defines: {name: size}, {(owner, name): overloads}, {name} and
    {name: {owner: largest size}}.

    The names are those of the source. Variants of one constructor or destructor count as one overload.
    """
    sizes, overloads, largest = {}, {}, defaultdict(dict)
    for s in image.symtab:
        if s.kind == 2 and s.section and s.name:
            name = _normal(s.name)
            sizes[name] = max(s.size, sizes.get(name, 0))
            owner, plain = _parts(s.name)
            overloads.setdefault((owner, plain), set()).add(_VARIANT.sub(r'\1', name))
            largest[plain][owner] = max(s.size, largest[plain].get(owner, 0))
    pairs = {key: len(names) for key, names in overloads.items()}
    return sizes, pairs, frozenset(name for _, name in pairs), dict(largest)


def _normal(name):
    """The name without the part of an anonymous namespace which differs from build to build."""
    parts, at = [], 0
    for m in _ANONYMOUS.finditer(name):
        if m.start() >= at:
            parts += [name[at:m.start()], '_GLOBAL__N_']
            at = m.start()+len(m[1])+int(m[1])
    return ''.join(parts)+name[at:]


def symbols(path):
    """{name: (size, weak, symbol)} of the functions which an object defines, without generated ones."""
    result = {}
    for s in ELF.read(path).symtab:
        if s.kind == 2 and s.section and s.name and not bulk_marks._GENERATED.match(s.name):
            result[_normal(s.name)] = (s.size, s.binding == 2, s.name)
    return result


def _parts(symbol):
    """(owner, name) of a symbol, the name without spaces as `_key` reads source: `operator new` is `operatornew`."""
    parts = bulk_listing.qualified(symbol)
    return parts[-2] if len(parts) > 1 else '', _last(parts[-1])


def _shown(symbol):
    return '::'.join(bulk_listing.qualified(symbol))+f' ({symbol})'


def _where(views, symbol, side):
    """' at file:line' of a changed body which may define the symbol, before (0) or after (1) the change."""
    parts = _parts(symbol)
    for file, view in sorted(views.items()):
        for line, _, key, *_ in view[side]:
            if _same(key, parts):
                return f' at {file}:{line+1}'
    return ''


def object_findings(sizes, old, new, views):
    """Definitions of one unit before and after the change, from its objects."""
    found = []
    for name in sorted(new.keys()-old.keys()):
        if name not in sizes:
            symbol = new[name][2]
            found.append(('new', f'{_shown(symbol)}{_where(views, symbol, 1)} is no function of the original'))
    for name in sorted(old.keys()-new.keys()):
        # An inline or template copy is emitted where it is used. Its absence removes nothing.
        if name in sizes and not old[name][1]:
            symbol = old[name][2]
            found.append(('removed', f'{_shown(symbol)}{_where(views, symbol, 0)}, a function of the original, '
                                     'is no longer defined'))
    for name in sorted(old.keys() & new.keys()):
        size, symbol = new[name][0], new[name][2]
        if size <= STUB_BYTES < min(old[name][0], sizes.get(name, 0)):
            found.append(('stub', f'{_shown(symbol)}{_where(views, symbol, 1)} is cut down to {size} bytes '
                                  f'from {old[name][0]}, the original has {sizes[name]}; keep its code'))
    return found


def built_findings(sizes, new, views, known):
    """Definitions of a unit which compiles for the first time, from its object.

    known holds the (owner, name) of the bodies which the unit's source had before the change: what the reply
    does not bring in or touch is not its doing.
    """
    found = []
    for name in sorted(new):
        size, weak, symbol = new[name]
        parts = _parts(symbol)
        if name not in sizes:
            # An inline or template copy is weak, also one of a library.
            if not weak and not any(_same(key, parts) for key in known):
                found.append(('new', f'{_shown(symbol)}{_where(views, symbol, 1)} is no function of the original'))
        elif size <= STUB_BYTES < sizes[name] and any(
                _same(key, parts) and touched for view in views.values() for _, _, key, _, touched, _ in view[1]):
            found.append(('stub', f'{_shown(symbol)}{_where(views, symbol, 1)} is cut down to {size} bytes, '
                                  f'the original has {sizes[name]}; keep its code'))
    return found


def structure(planner, job, changes, builds, scores):
    """'' or a refusal of the definitions after the trial. It runs after the compilation."""
    if not changes:
        return ''
    snapshot = planner.snapshot
    corpus = snapshot.corpus
    views = _views(corpus, changes)
    original = originals(planner.image)
    found, first = [], {}
    for key, row in sorted(builds.items()):
        old = snapshot.builds.get(key, {})
        if row.get('status') != 'ok':
            continue
        if old.get('status') == 'ok':
            found += object_findings(original[0], symbols(old['folder']/'unit.o'), symbols(row['folder']/'unit.o'),
                                     views)
        else:
            first[key] = symbols(row['folder']/'unit.o')
    if first:
        known = {key for old, _ in views.values() for _, _, key, *_ in old}
        for key, new in first.items():
            names = {bulk_listing.qualified(new[n][2])[-1] for n in new if n not in original[0] and not new[n][1]}
            files = _closure(corpus, [snapshot.units[key]['name']], changes)
            found += built_findings(original[0], new, views, known | _sources(corpus, files, names))
    if job['kind'] == 'build':
        units = [snapshot.units[key]['name'] for key in builds]
        found += source_findings(original, views, scores, elsewhere(corpus, units, changes))
    return verdict(found)
