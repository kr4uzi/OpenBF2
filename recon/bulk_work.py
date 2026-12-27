"""Send only remaining differences to workers: shared compile blockers first, then near matches.

A reply is a set of replacements in converted source. Each reply is compiled and scored in
isolation, and an accepted one must pass the gate against every affected unit. Requests use the
project's spending reservation, receipts and cutoffs.
"""
from bisect import bisect_right
from collections import Counter
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from copy import copy
import json
import re
import threading
import time
import uuid

from match import ELF, Unusable
from . import (auto_advance, build, bulk, bulk_context, bulk_convert, bulk_counters, bulk_iostream, bulk_join,
               bulk_lines, bulk_listing, bulk_place, bulk_rules, bulk_shared, chat, http_batch, http_chat, lifetime,
               remote, usage, workers)
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest


JOBS = 'state/auto-classes/jobs'
# The answers of a round which lost the build host: evaluated by the next pass before it sends anything.
KEPT = 'state/bulk/kept.json'
SYSTEM = '''You repair C++ source so that an old compiler reproduces an existing 32-bit Linux program byte for byte.

The compilers are g++ 3.3.6 (C++98, options -O2 -march=i686 -msse -mfpmath=387 -fno-exceptions
-fno-strict-aliasing -fno-omit-frame-pointer -DDEDICATED=1) and gcc 4.2.4 for C files. The source is a
mechanical conversion of a modern reconstruction. It can contain conversion mistakes and can differ from
what the original authors wrote.

Rules:
- Use only C++98 without auto, lambdas, range-for, nullptr, brace initialisation of classes or static_assert.
- Write plain, natural source an engine programmer would have written in 2005. Prefer simple expressions,
  early returns, inline accessors and ordinary float arithmetic.
- No inline assembler, pragmas, attributes, volatile tricks or compiler checks.
- Never change a class name, a function signature or a virtual function's position without evidence in the listing.
- Do not remove a function to make a file compile.

Reply with replacements only. For each one write:

FILE: <path exactly as shown>
<<<<<<< SEARCH
<exact existing lines, enough of them to occur once in the file>
=======
<new lines>
>>>>>>> REPLACE

SEARCH text must match the shown file character for character. Use several small blocks instead of one large block.
A long file is shown in excerpts. A line [lines A-B] starts each excerpt, or a line
[lines A-B, cut, the range ends at line C] one which stops before the end of its range, and a line [...] stands
between two. These labels are not part of the file, so a SEARCH text never contains one and lies within one excerpt.
Outside the blocks write at most three sentences.'''
_BLOCK = re.compile(r'^<<<<<<< SEARCH[ \t]*\n(.*?)^=======[ \t]*\n(.*?)^>>>>>>> REPLACE', re.M | re.S)
# The line which names the file of the blocks after it: the path alone, or after a list number, followed by a note
# in parentheses, an excerpt label or a colon, or wrapped in backticks, asterisks or angle brackets.
_FILE = re.compile(r'^\W*(?:\d+\.\s*)?FILE:[* \t]*[`*<]*([\w./+-]+?)[`*>]*:?[ \t]*'
                   r'(?:(?:\([^()\n]*\)|\[lines [^\]\n]*\])[ \t]*:?)?[`* \t]*$')
# A line outside the blocks which a reply may mean as a file line, in any spelling.
_MARK = re.compile(r'^[^\w\n]*(?:\d+\.[ \t]*)?FILE\b[ \t]*:[^\n]*', re.M | re.I)
# The line before a file which the request shows in excerpts. It names neither a file nor a line of one.
EXCERPTS = ('The next file is shown in excerpts. Its labels [lines A-B], [lines A-B, cut, ...] and [...] are not '
            'part of the file.')
# A message starts with file:line: or file:line:column:.
_ERROR = re.compile(r'^(?!In file|\s+from)(?:/checkout/(?:src/)?)?([\w./+-]+):(\d+):(?:\d+:)? (.*(?:\n   .*)*)', re.M)
FILE_LIMIT = 40000
ATTEMPTS = 3
# So often a step is repeated after replies which held nothing to compile, see Planner.step.
EMPTY_ATTEMPTS = 6
# A pass waits for its slowest request. Replies of this size arrive well within this many seconds. A reduced-price
# service tier answers when it has capacity, so a request of an entry which asks one keeps the time limit of its entry.
REPLY_SECONDS = 300
# Reasons of a request that no model took: the first ends by itself, the second ends the round.
PAUSED = 'model route paused'
STOPPED = 'worker interrupted'
# A cut connection loses its answer but can still be charged, so only a few wait at the same time.
OPEN_REQUESTS = 12
# A batch needs no open connection, so its round can be larger. All its answers are tried before the next one.
BATCH_JOBS = 768
# A round over open connections is smaller, since each of its requests waits for its answer on a connection.
OPEN_JOBS = 192
# The verdicts of the gate on a proposal which it did not judge on its merits: another edit came first, or the
# gate could not try it alone.
CONFLICTS = ('conflicts with another accepted edit', 'conflicts with other edits, not tried alone')
# Why a proposal does not go to the gate with the others of its round: one of more value changes a file of its job's
# units, or it changes one of theirs. The gate refuses only the loss of functions which were exact before the round,
# so together it would not protect what the one of more value made exact.
WAITS = 'another proposal of this round changes the files of its units'
# An answer with such a verdict is tried again in this many later passes, then the verdict is its refusal.
CARRIES = 4
# While a pass can send a request, its local steps take at most this many seconds together.
LOCAL_SECONDS = 120
# The local steps of a pass in their order, see local_steps().
LOCAL_STEPS = (bulk_lines, bulk_counters, bulk_join, bulk_shared, bulk_iostream, bulk_context, bulk_place)
# The local step which started last in a bounded pass: {"last": its module name}, see local_steps().
TURN = 'state/bulk/local-turn.json'
# Instances of library templates follow from the types they are used with. No project line defines them.
_LIBRARY = re.compile(r'_ZNK?S[tabsiod]|_ZNK?9__gnu_cxx|_ZSt')


def parse(answer):
    """Return {source name: [change]}. A malformed or empty reply changes nothing.

    A block belongs to the file of the last file line before it. A block after a line which looks like a file
    line but names no path which the parser reads belongs to no file, see unnamed.
    """
    result = defaultdict(list)
    for m, (name, _) in _blocks(answer):
        old, new = m[1], m[2]
        if name and old != new and (old.strip() or not old):
            result[name].append(dict(old=old, new=new))
    return dict(result)


def unnamed(answer):
    """The first file line of a reply which names no path that the parser reads, if a block follows it."""
    return next((line for _, (name, line) in _blocks(answer) if line and not name), None)


def _blocks(answer):
    """[(block match, (source name or None, file line or None))]: each block of a reply with the last line before
    it, outside the blocks, which looks like a file line."""
    blocks = list(_BLOCK.finditer(answer))
    lines = [(m.start(), m[0].strip()) for m in _MARK.finditer(answer)
             if not any(b.start() <= m.start() < b.end() for b in blocks)]
    result = []
    for block in blocks:
        line = ([text for start, text in lines if start < block.start()] or [None])[-1]
        named = _FILE.match(line) if line else None
        result.append((block, (named[1].removeprefix('src/') if named else None, line)))
    return result


def errors(text, names=None):
    """Compiler errors in order, without include traces, warnings and instantiation notes.

    names: {file name in the messages: corpus name}, see `spelled`.
    """
    names, result = names or {}, []
    for m in _ERROR.finditer(text or ''):
        detail = re.sub(r'\s+', ' ', m[3]).strip()
        if detail and not detail.startswith('warning') and 'instantiated from' not in detail and not re.match(
                r'In (?:function|member|constructor|static|instantiation|destructor|copy)', detail):
            result.append((names.get(m[1], m[1]), int(m[2]), detail[:240]))
    return result


def spelled(corpus):
    """{file name in compiler messages: corpus name} of the sources which the messages name otherwise.

    The first line of a listed source names the file of its record, so the compiler reports the source under
    that name.
    """
    return {printed: name for name, printed in corpus.printed.items()
            if printed != name and printed not in corpus.printed}


def _window(text, lines, limit=FILE_LIMIT, around=70):
    """Whole text if small, or labelled excerpts of the given lines or ranges, most important first.

    A range longer than the limit, such as a large class, and the whole file keep their first lines which fit.
    """
    if len(text) <= limit:
        return text, True
    rows = text.split('\n')
    chosen, size, cut = set(), 0, {}
    for item in lines:
        first, last = item if isinstance(item, tuple) else (item-around, item+around)
        wanted = [n for n in range(max(1, first), min(len(rows), last)+1) if n not in chosen]
        extra = sum(len(rows[n-1])+1 for n in wanted)
        if size+extra <= limit:
            chosen.update(wanted)
            size += extra
        elif extra > limit or item == _WHOLE:
            kept = []
            for n in wanted:
                if size+len(rows[n-1])+1 > limit:
                    break
                kept.append(n)
                size += len(rows[n-1])+1
            chosen.update(kept)
            if kept:
                cut[kept[-1]] = wanted[-1]
    parts, order = [], sorted(chosen)
    while order:
        end = 1
        while end < len(order) and order[end] == order[end-1]+1:
            end += 1
        note = f', cut, the range ends at line {cut[order[end-1]]}' if order[end-1] in cut else ''
        parts.append(f'[lines {order[0]}-{order[end-1]}{note}]\n'+'\n'.join(rows[n-1] for n in order[:end]))
        order = order[end:]
    return '\n[...]\n'.join(parts), False


def _closing(masked, start):
    """Index of the brace which closes the body whose opening brace, or the colon of whose initialisers, stands at
    start, or -1. The braces of conditions count as bulk_lines.functions counts them: each branch counts its own,
    and after #endif the count is that of the branch which leaves the most blocks open."""
    if masked[start] == ':':
        # The initialisers of a constructor: their parentheses hold no body.
        depth = 0
        for n in range(start+1, len(masked)):
            depth += masked[n] == '('
            depth -= masked[n] == ')'
            if masked[n] == '{' and not depth:
                start = n
                break
            if masked[n] in ';}':
                return -1
        else:
            return -1
    depth, branches = 0, []
    for m in _BRACES.finditer(masked, start):
        if m[0] == '{':
            depth += 1
        elif m[0] == '}':
            depth -= 1
            if not depth:
                return m.start()
        elif condition := bulk_lines._CONDITION.match(m[0]):
            if condition[1] in ('if', 'ifdef', 'ifndef'):
                branches.append((depth, []))
            elif branches and condition[1] in ('elif', 'else'):
                branches[-1][1].append(depth)
                depth = branches[-1][0]
            elif branches and condition[1] == 'endif':
                depth = max(branches.pop()[1]+[depth])
    return -1


def _records(text):
    """[(first line, last line, names)] of class and struct definitions, including typedef names.

    The parameter `class T` of a template is no definition.
    """
    result = []
    alias = defaultdict(set)
    for m in re.finditer(r'\btypedef\s+struct\s+(\w+)\s*\**\s*(\w+)\s*;', text):
        alias[m[1]].add(m[2])
    for m in re.finditer(r'\b(?:struct|class)\b\s*+(?!\w+\s*[>,=])(\w*)[^;{}()]*\{', text):
        end = bulk_convert.close(text, m.end()-1, '{', '}')
        if end < 0:
            continue
        names = {m[1]} | alias[m[1]] | set(re.findall(r'\w+', text[end+1:text.find(';', end)][:80]))
        result.append((text.count('\n', 0, m.start())+1, text.count('\n', 0, end)+1, names-{''}))
    return result


def _place(text, line):
    """Text line, from one, of a line number reported by the compiler."""
    numbers = bulk_lines.numbering(text)
    return len(numbers)-numbers[::-1].index(line) if line in numbers else line


def _show(corpus, name, lines, limit=FILE_LIMIT):
    """The file or its excerpts. A file of which no line fits is left out.

    The line FILE: holds the path alone, as a reply names it. Excerpts are announced by a line before it.
    """
    text, whole = _window(corpus.text(name), lines, limit)
    if not whole and not text:
        return ''
    return ('' if whole else EXCERPTS+'\n')+f'FILE: {name}\n```\n'+text+'\n```\n'


def _verified(corpus, name, limit=16000):
    """Declarations already proved in the landed tree are the best available hint."""
    path = corpus.config.root/'src'/name
    if not path.is_file() or 'src/'+name in bulk.read(corpus.config.root/bulk.INSTALLED, {}).get('files', {}):
        return ''
    text = path.read_text(encoding='utf-8')
    return '' if len(text) > limit else f'\nVerified C++98 source for part of {name}:\n```\n{text}\n```\n'


# The steps of one state: a first request, one which shows the try of a judged reply, and an agent session,
# whose step is the route of its round (bulk_agent.ROUTE).
STEPS = ('text', 'informed', 'session')
# No percentage and no size is cut: the measured value orders the offer, see Planner.valued.
FLOOR = 0
# A job whose value, expected exact bytes per million weighted tokens, is below run.bulk_least_value is not offered.
LEAST_VALUE = 0
# While measured jobs compete for the places of a round, this percentage of them goes to jobs which explore cells
# without measured tries, unless run.bulk_explore_percent says otherwise. The places which the measured jobs leave
# free go to exploring jobs too, each cell up to the tries which it lacks, see order(), explorers() and Exploring.
EXPLORE_PERCENT = 20
# A build target goes out at most this many times at one unchanged state. In the stored history no third reply at
# one state of a build target made progress.
BUILD_ATTEMPTS = 2
# A row keeps this much of the listing difference of its try.
TRY_LIMIT = 4000
# Older rows carry no judged field. The judge wrote this form only for a reply which it scored.
_JUDGED = re.compile(r'[^,\n]+ \d+\.\d% to \d+\.\d%')
# Verdicts of a reply which held nothing that could be tried. A row without a step comes from a request which
# often did not show the source, so its reply was a guess, and showing it again repeats the guess.
_GUESS = re.compile(r'no replacement in the reply|edit does not apply')
# A generated console class is named after the line of its macro, the last line of the invocation.
_CONSOLE = re.compile(r'ConsoleClass(\d+)')
# The call of a macro, such as the one which generates a console class.
_CALL = re.compile(r'\b[A-Z][A-Z0-9_]{3,}\s*\(')
# What follows the parameters of a definition: a body or the initialisers of a constructor, and in C also the
# declarations of the parameters of an old-style definition.
_DEFINES = re.compile(r'\s*(?:const\b\s*)?(?:throw\s*\([^()]*\)\s*)?(?:\{|:(?!:))')
_OLD_STYLE = re.compile(r'(?:\s*\w[\w*,\[\] \t]*;)+\s*\{')
# A macro with parameters, its parameters and its text.
_MACRO = re.compile(r'^[ \t]*#[ \t]*define[ \t]+\w+\(([^()]*)\)((?:[^\n]*\\\n)*[^\n]*)', re.M)
# A thunk adjusts the object and goes on in the function whose name follows its offsets.
_THUNK = re.compile(r'_ZT[hv](?:n?\d+_)+')
# Static initialisation and exit functions have no name in the source.
_STATIC = re.compile(r'__tcf_\d|_GLOBAL__[ID]_|_Z\d+__static_initialization_and_destruction_')
# A directive or a brace, as bulk_lines.functions reads them.
_BRACES = re.compile(bulk_lines._DIRECTIVE+'|[{}]', re.M)
# The whole file. It comes after the other ranges of its file and is cut to the room they leave.
_WHOLE = (1, 10**9)
# The verdict of a row whose function got better in an accepted reply.
ACCEPTED = 'The reply was accepted.'


# The verdict of a reply which ended at the output limit of its entry, and the verdicts of replies which held
# nothing to compile. Such a reply tells nothing about its functions.
CUT = 'the reply exceeded the output limit, send fewer and smaller blocks'
_EMPTY = re.compile(re.escape(CUT)+'|no replacement in the reply')


def judged(row):
    """True if the row knows the result of its own function."""
    return row['judged'] if 'judged' in row else _JUDGED.match(row['outcome']) is not None


def spent(row):
    """True unless the row is of an accepted reply which improved its function. Only spent rows bound a target."""
    return not row['outcome'].endswith(ACCEPTED)


def _guess(row):
    """True if a row was written before steps existed and its reply held nothing that could be tried. Its verdict
    came from an earlier reader of replies, and many of those requests did not show the source."""
    return 'step' not in row and _GUESS.match(row['outcome']) is not None


def _nothing(answer):
    """Why a reply holds no replacement which can be tried."""
    if not answer:
        return CUT
    if line := unnamed(answer):
        return 'FILE line not understood: '+line[:200]
    return 'no replacement in the reply'


def _key(name, address, local):
    """The target of a function. A local function whose name stands for several has the target of its address."""
    return f'match:{name}@{address:x}' if local else 'match:'+name


def _target(job, row):
    """The target of a function row of a match job."""
    return _key(row[1], row[2], row[1] in job.get('local', ()))


def _empty(name):
    """True if an Itanium name has no parameters, False if it has some, None if the name does not say."""
    if not name.startswith('_Z') or name.endswith('v') and not name.endswith('Ev'):
        return None
    return name.endswith('Ev')


def _fits(name, header, pattern):
    """False if a header found by pattern has no parameters and the name has some, or the other way round."""
    wanted, found = _empty(name), pattern.search(header)
    end = bulk_convert.close(header, found.end()-1, '(', ')')
    return wanted is None or end < 0 or wanted == (header[found.end():end].strip() in ('', 'void'))


def _masked(text):
    """The text with its comments and strings blanked. Lines and offsets stay."""
    return bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)


def _makes(text):
    """True if a macro of the text defines functions whose names it pastes or takes from its parameters."""
    for m in _MACRO.finditer(_masked(text)):
        named = '|'.join([r'(?:\w*\s*##\s*)+\w*']+[r'\b'+p+r'\b' for p in re.findall(r'\w+', m[1])])
        if re.search('(?:'+named+r')\s*\([^()]*\)\s*(?:const\b\s*)?\{', m[2].replace('\\\n', ' ')):
            return True
    return False


def _namespaces(text):
    """[(first line, last line, {name})] of namespace blocks. An anonymous one has the name ''."""
    masked = _masked(text)
    result = []
    for m in re.finditer(r'\bnamespace\b\s*(\w*)\s*\{', masked):
        end = bulk_convert.close(masked, m.end()-1, '{', '}')
        if end >= 0:
            result.append((masked.count('\n', 0, m.start())+1, masked.count('\n', 0, end)+1, {m[1]}))
    return result


# Declarations which a match request shows with the functions which use them: an enumeration with its
# enumerators, a prototype, a type name, and a variable of a class or a file.
_ENUM = re.compile(r'\benum\b\s*(\w*)\s*\{')
_PROTOTYPE = re.compile(r'(~?\b[A-Za-z_]\w*)\s*\([^;{}]*\)\s*(?:const\b\s*)?(?:throw\s*\([^()]*\)\s*)?(?:=\s*0\s*)?;')
_TYPEDEF = re.compile(r'\btypedef\b[^;{}]*?\b(\w+)\s*(?:\)\s*\([^;{}]*\)\s*)?(?:\[[^;{}\]]*\]\s*)*;')
_VARIABLE = re.compile(r'\b(?:static|extern)\b[^;{}()=]*?\b(\w+)\s*(?:\[[^;{}\]]*\]\s*)*(?:=[^;{}]*)?;')
# Words of the language which a prototype or a message may show where a name stands.
_WORDS = frozenset('if while for switch return sizeof catch new delete operator defined case else do throw const '
                   'volatile unsigned signed int char short long float double bool void struct class union enum '
                   'virtual static inline typename template public protected private extern'.split())
# Words which begin a statement, which no declaration has before its name.
_STATEMENT = re.compile(r'\b(?:return|throw|delete|new|case|goto|else|do)\b')
# A quoted part of a compiler message, in the quotes of older and newer compilers.
_QUOTED = re.compile(r"[`\u2018']([^`'\u2018\u2019\n]+)['\u2019]")
# A request names at most this many declarations of the first error of a reply which did not compile.
SUBJECTS = 8
# Another file than the unit's file up to this size is shown whole where the room of the other files allows.
WHOLE_LIMIT = 14000


def _declarations(text, parsed=None):
    """({name: [(first, last, record, kind)]}, {class: [base]}) of a source, lines from one. The declarations are
    the records and their type names (kind 'record'), enumerations by their names and enumerators, prototypes and
    definitions of functions, type names, static and external variables and macros. record holds the sorted names
    of the class or struct which holds a declaration, or is None outside of one. Comments, strings and the code in function
    bodies declare nothing. parsed: the result of Planner._parsed for the text, if known."""
    from . import bulk_build
    masked = _masked(text)
    starts = [0]+[m.end() for m in re.finditer('\n', masked)]
    bodies, records, _, macros = parsed or (bulk_lines.functions(text), _records(text), None,
                                            bulk_build.definitions(text))
    found, bases = defaultdict(list), {}

    def line(offset):
        return bisect_right(starts, offset)-1

    def inside(first, last):
        """The names of the innermost record which holds the lines, or None. An anonymous one has none."""
        around = [(a, -b, names) for a, b, names in records if a <= first and last <= b and (a, b) != (first, last)]
        return tuple(sorted(sorted(around, key=lambda r: r[:2])[-1][2])) if around else None

    def body(n):
        return any(a < n <= b for a, b, _ in bodies)

    for first, last, names in records:
        for name in sorted(names):
            found[name].append((first, last, inside(first, last), 'record'))
    for m in re.finditer(r'\b(?:struct|class)\b\s*+(\w+)\s*(?:<[^;{}()]*>\s*)?:(?!:)([^;{}()]*)\{', masked):
        listed = m[2]
        while re.search(r'<[^<>]*>', listed):
            listed = re.sub(r'<[^<>]*>', '', listed)
        bases[m[1]] = [words[-1] for part in listed.split(',')
                       if (words := [w for w in re.findall(r'\w+', part) if w not in _WORDS])]
    for m in _ENUM.finditer(masked):
        end = bulk_convert.close(masked, m.end()-1, '{', '}')
        if end < 0 or body(line(m.start())):
            continue
        first, last = line(m.start())+1, line(end)+1
        names = [m[1]]+re.findall(r'(?:^|[{,])\s*([A-Za-z_]\w*)', masked[m.end()-1:end].replace('{', ',', 1))
        for name in dict.fromkeys(n for n in names if n):
            found[name].append((first, last, inside(first, last), 'enum'))
    # Directives are no statements.
    code = re.sub(bulk_lines._DIRECTIVE, lambda m: re.sub(r'[^\n]', ' ', m[0]), masked, flags=re.M)
    for pattern, kind in ((_PROTOTYPE, 'prototype'), (_TYPEDEF, 'typedef'), (_VARIABLE, 'variable')):
        for m in pattern.finditer(code):
            if m[1] in _WORDS or body(line(m.start())):
                continue
            # The statement starts after the end of the one before it, or at the line of the name.
            start = max(code.rfind(c, 0, m.start()) for c in ';{}')+1
            start += re.match(r'\s*(?:(?:public|protected|private)\s*:(?!:))?\s*', code[start:m.start()]).end()
            first, last = line(start)+1, line(m.end())+1
            # A prototype has a type before its name, a constructor or destructor in its class none, and a call, a
            # statement or an assignment is none.
            prefix = code[start:m.start()]
            if kind == 'prototype' and not (re.fullmatch(r'[\w\s:*&<>,]*', prefix)
                                            and not _STATEMENT.search(prefix)
                                            and (prefix.strip() or m[1].lstrip('~') in (inside(first, last) or ()))):
                continue
            if last-first > 6:
                first = line(m.start(1))+1
            found[m[1]].append((first, last, inside(first, last), kind))
    for first, last, header in bodies:
        named = next((n for n in re.findall(r'(~?\b[A-Za-z_]\w*)\s*\(', header) if n not in _WORDS), None)
        if named:
            found[named].append((first+1, last+1, inside(first+1, last+1), 'function'))
    for name, ranges in macros.items():
        found[name] += [(first, last, None, 'macro') for first, last in ranges]
    return {name: list(dict.fromkeys(places)) for name, places in found.items()}, bases


def _within(record, classes):
    """True if a declaration of a record, see _declarations, is one which these classes hold: any for None, one
    outside classes for {None}."""
    if classes is None:
        return True
    return record is None if None in classes else record is not None and not classes.isdisjoint(record)


def _subjects(message):
    """The names which a compiler message is about, most specific first: of a function the name and its class,
    of a type its name."""
    result = []
    for quoted in _QUOTED.findall(message):
        quoted = re.sub(r'^\s*(?:struct|class|enum|union)\s+', '', quoted.strip())
        function = '(' in quoted
        for word in quoted.split('(', 1)[0].split()[-1:] if function else re.findall(r'[\w:~]+', quoted):
            # A function is named with its class, a type alone.
            parts = [p for p in word.split('::') if p][::-1][:2 if function else 1]
            result += [p for p in parts if re.fullmatch(r'~?[A-Za-z_]\w*', p) and p not in _WORDS]
    return list(dict.fromkeys(result))


class Unshown(Exception):
    """A request would ask about a function whose source it does not show. Planner.shown leaves such functions
    out of their jobs, so a request of this kind is not sent, and it leaves no row."""


class Planner:
    def __init__(self, snapshot):
        self.snapshot = snapshot
        self.corpus = snapshot.corpus
        self.path = bulk.folder(self.corpus.config)/'attempts.json'
        self.history = bulk.read(self.path, {})
        config = self.corpus.config
        self.image = ELF.read(config.original(bulk.PROGRAM))
        self.original = bulk_listing.Original(self.image, config.original(bulk.PROGRAM))
        self.weights = self._weights()
        from . import bulk_plan
        self.names = bulk_plan.Names(self.image)
        # Functions of one file each whose name the original gives to functions of several files.
        places = defaultdict(set)
        for s in self.image.symtab:
            if s.kind == 2 and s.section and s.name:
                places[s.name].add(s.value)
        self.locals = {(s.name, s.value) for s in self.image.symtab
                       if s.kind == 2 and s.binding == 0 and s.section and len(places[s.name]) > 1}
        run = config.data.get('run', {})
        self.floor, self.least = FLOOR, run.get('bulk_least_value', LEAST_VALUE)
        self.explore = run.get('bulk_explore_percent', EXPLORE_PERCENT)
        # The measured yield, loaded at the first value, and the counter of the plan for the choice of entries.
        self.model, self.planned = None, Counter()
        # The functions which the rule of the judge caps, by unit.
        from . import bulk_capped
        self.capped = bulk_capped.Capped(snapshot, config.original(bulk.PROGRAM), bulk.folder(config), self.image)
        # {(target, step): (functions, bytes)} of the jobs which the least value left out, as last valued.
        self.below = {}
        self._absent, self._sources, self._showable = {}, {}, {}
        # {target: bytes} of the functions which the planner left out last, because a request could not show
        # their source: alone, or beside the functions of more value in their job.
        self.unshown = {}

    def _weights(self):
        """Original code bytes which each file record holds back: no unit emits them, and the layout of the
        original binds them to the record or names it among their candidates."""
        from . import bulk_build
        return bulk_build.held(self.image, self.snapshot)

    def allowed(self, target, stamp):
        """Whether a build target may go out at this state: BUILD_ATTEMPTS times at one state and 4*ATTEMPTS
        rows in all."""
        rows = self.history.get(target, [])
        if any(r.get('final') and r['stamp'] == stamp for r in rows):
            return False
        limit = BUILD_ATTEMPTS if target.startswith('build:') else ATTEMPTS
        return len(rows) < 4*ATTEMPTS and sum(r['stamp'] == stamp for r in rows) < limit

    def sessions(self, tier):
        """True if the tier names a session route, which takes the last step."""
        return bool(self.corpus.config.data.get('tiers', {}).get(tier, {}).get('sessions'))

    def tier(self, size):
        """The tier of a function of this size, by the size bounds of the configured tiers, or None."""
        try:
            return workers.tier_for(self.corpus.config, size)
        except ReconError:
            # The tiers need not take every size.
            return None

    def step(self, target, stamp, sessions=False):
        """The step which the rows of a state call for, or None while the state is closed.

        A step is repeated while none of its replies was judged, at most ATTEMPTS times. A reply which failed
        as a whole tells nothing about its function. One which held nothing to compile, cut at the output limit
        or without a replacement, tells least: it does not count toward ATTEMPTS, and EMPTY_ATTEMPTS of them
        close the step as well. A later step shows a judged try with its listing, so a
        state whose judged rows have no listing closes: a repeat with only the reply and its verdict is
        rarely exact. A session makes its own tries, so one which ended closes its step. A target has at most
        4*ATTEMPTS rows of replies which did not improve its function.

        A row without a step was written before steps existed, by a request which often did not show the
        source of its function. It neither settles nor uses up a step, but it counts toward the rows of its
        target, and a final row closes its state.
        """
        rows = self.history.get(target, [])
        state = [r for r in rows if r['stamp'] == stamp]
        if sum(map(spent, rows)) >= 4*ATTEMPTS or any(r.get('final') for r in state):
            return None
        state = [r for r in state if 'step' in r]
        for name in STEPS:
            tried = [r for r in state if r['step'] == name]
            if any(judged(r) for r in tried) or name == STEPS[-1] and tried:
                continue
            empty = sum(_EMPTY.match(r['outcome']) is not None for r in tried)
            if (len(tried)-empty >= ATTEMPTS or empty >= EMPTY_ATTEMPTS or name == 'session' and not sessions
                    or name != 'text' and not any(judged(r) and r.get('difference') for r in state)):
                return None
            return name
        return None

    def note(self, target, stamp, outcome, answer='', final=False, request=None, step=None, judged=None,
             after=None, difference=None, source=None):
        """Add a row. source: how the request showed the source of the function, see Planner.shown."""
        row = dict(stamp=stamp, outcome=outcome[:600], answer=answer[:4000], **(dict(final=True) if final else {}))
        if request:
            row['request'] = request
        for key, value in (('step', step), ('judged', judged), ('after', after), ('difference', difference),
                           ('source', source)):
            if value is not None:
                row[key] = value
        self.history.setdefault(target, []).append(row)
        # A plan keeps its rows in memory.
        if self.path:
            atomic_json(self.path, self.history)

    def _previous(self, target, stamp):
        """The last reply to a build target in this state, unless it was a guess, see _guess."""
        rows = [r for r in self.history.get(target, []) if r['stamp'] == stamp and not _guess(r)]
        if not rows:
            return ''
        return ('\nAn earlier reply to this task was rejected: '+rows[-1]['outcome']+'\nThat reply was:\n'
                + rows[-1]['answer']+'\nTake a different approach.\n')

    def _earlier(self, target, stamp, step, replies):
        """What the rows of a state show for its step. replies numbers the earlier replies of one request.

        A first request repeats after a reply which failed as a whole and shows it. Later steps show the
        judged tries with the listings they produced, and a newer reply which failed as a whole. A reply
        without a step which held nothing that could be tried is never shown: it was a guess. Nor is a reply
        which was cut at the output limit: it has no text, and its verdict speaks of the request.
        """
        rows = [r for r in self.history.get(target, []) if r['stamp'] == stamp and not r.get('final')
                and not _guess(r) and r['outcome'] != CUT]
        tried = [r for r in rows if judged(r)]
        shown = rows[-1:] if step == 'text' else tried[-1:] if step == 'informed' else tried
        if rows and not judged(rows[-1]) and rows[-1] not in shown:
            shown.append(rows[-1])
        text = ''
        for row in shown:
            number = ''
            if row['answer']:
                if row['answer'] not in replies:
                    replies.append(row['answer'])
                number = f' {replies.index(row["answer"])+1}'
            if not judged(row):
                text += f'\nEarlier reply{number} to this task was rejected: {row["outcome"]}\n'
            elif row.get('difference'):
                text += (f'\nEarlier reply{number} was tried: {row["outcome"]}\nWith it this function compiled to '
                         'the instructions below. Lines with - exist only in the original, + only in that try:\n'
                         '```\n'+row['difference']+'\n```\n')
            else:
                text += f'\nEarlier reply{number} was tried: {row["outcome"]}\n'
        return text

    def blockers(self):
        """One job per file which is the first obstacle of its units. A unit which holds back nothing has none."""
        from . import bulk_build
        groups, names = defaultdict(list), spelled(self.corpus)
        # {target: (units, bytes they hold back)} of the build targets whose state used up its tries, see allowed().
        bounded = self.__dict__.setdefault('bounded', {})
        bounded.clear()
        for key, row in self.snapshot.builds.items():
            unit = self.snapshot.units[key]
            weight = self.weights.get(unit['record'], 0)
            if row['status'] != 'failed' or unit['origin'] != 'reference' or not weight:
                continue
            found = errors(row['errors'], names)
            if not found:
                continue
            first = found[0][0]
            if self.corpus.text(first) is None:
                first = unit['name'].removeprefix('src/')
            groups[first].append((weight, key))
        jobs = []
        for name, members in groups.items():
            text = self.corpus.text(name)
            if text is None:
                continue
            members.sort(reverse=True)
            stamp = digest([text, 'build', bulk_build.RULE])
            target = 'build:'+name
            if self.allowed(target, stamp):
                # The value of a build job is measured, see valued(). It gains at most what its units hold back.
                jobs.append(dict(kind='build', target=target, name=name, stamp=stamp, tier='large',
                                 units=[k for _, k in members[:6]], held=sum(w for w, _ in members), value=0.))
                if not self.holds(jobs[-1]):
                    # No request can show the whole functions of its errors. It stays open, like a function which
                    # no request shows.
                    self.unshown[jobs.pop()['target']] = sum(w for w, _ in members)
            else:
                bounded[target] = (len(members), sum(w for w, _ in members))
        return self.valued(jobs)

    def candidates(self, floor=FLOOR):
        """(unit, name, address, size, percentage) of the functions which a match job could improve, at every size
        and percentage. A function which the rule of the judge caps is left out, see members()."""
        for key, rows in self.snapshot.scores.items():
            if self.snapshot.units[key]['origin'] != 'reference':
                continue
            capped = self.members(key)
            for name, address, size, state, percentage in rows:
                if address in self.snapshot.exact or percentage < floor or not name or _LIBRARY.match(name):
                    continue
                if name in capped:
                    continue
                if state == 'unverified' and percentage >= 99.99:
                    # The instructions agree. Only the unit check can prove its uninitialised data.
                    continue
                yield key, name, address, size, percentage

    def members(self, key):
        """{function: address} of a unit's functions which the rule of the judge caps: they cannot become exact,
        see bulk_capped. A planner without its snapshot's objects has none."""
        capped = getattr(self, 'capped', None)
        if capped is None:
            return {}
        if not capped.units:
            # The first unit asks for all of them, so that missing ones are judged together. A planner which
            # writes no rows, that of the plan, judges nothing and reads the cache only.
            capped.judging = getattr(self, 'path', None) is not None
            capped.load(sorted(k for k in self.snapshot.scores if self.snapshot.units[k]['origin'] == 'reference'))
        return capped.of(key)

    def absent(self, key):
        """{function: names} of a unit's object which the judge cannot find in the original."""
        if key not in self._absent:
            self._absent[key] = self.names.functions(ELF.read(self.snapshot.builds[key]['folder']/'unit.o'))
        return self._absent[key]

    def spared(self, key, row):
        """True if a function which stops being exact in a unit is lost nowhere: it is a weak symbol of the unit's
        object, another unit keeps its address exact, and the installed tree does not count it under the unit's
        record. The unit judge counts a weak function of the original under the record which emitted it there.

        row: (name, address, size, state, percentage) of the function before.
        """
        name, address = row[0], row[1]
        if not any(k != key and any(r[1] == address and r[3] == 'exact' for r in rows)
                   for k, rows in self.snapshot.scores.items()):
            return False
        if not hasattr(self, '_weak'):
            from match.layout import derive
            self._weak = {r['address']: f"{r['symbol_table']}:{r['emitted_index']}" for r in derive(self.image)[0]
                          if r['binding'] == 'weak'}
        if address not in self._weak or self._weak[address] == self.snapshot.units[key].get('record'):
            return False
        path = self.snapshot.builds[key]['folder']/'unit.o'
        return any(s.name == name and s.kind == 2 and s.section and s.binding == 2 for s in ELF.read(path).symtab)

    def blocked(self, key, name):
        """True if the function uses a name which the original does not hold at all."""
        return any(self.names.kind(n) == 'absent' for n in self.absent(key).get(name, ()))

    def offer(self, floor=FLOOR):
        """{unit: [(tier, step, function row)]} which match jobs may send now. The value of a row is its expected
        exact bytes with the first entry of its tier, bulk_yield.Model.expected: its size times the measured chance
        of a try of its class."""
        from . import bulk_yield
        result = defaultdict(list)
        model = self.yield_model()
        for key, name, address, size, percentage in self.candidates(floor):
            tier = self.tier(size)
            if tier is None or self.blocked(key, name):
                # No tier takes it, or the judge finds one of its references equal to nothing, whatever it says.
                continue
            stamp, target = digest([name, percentage]), _key(name, address, (name, address) in self.locals)
            step = self.step(target, stamp, self.sessions(tier))
            if step and not self.showable(key, name):
                # No request can show its source. It stays open and leaves its place to the other functions.
                self.unshown[target] = size
            elif step:
                state = bulk_yield.state(self.history.get(target, []), stamp)
                value = model.expected(size, percentage, state, step, self.entries(tier, step)[0])
                result[key].append((tier, step, (value, name, address, size, percentage, stamp)))
        return result

    def near(self):
        """Group close functions of one unit, one tier and one step. Expected value falls quickly with distance.

        Every function of a group is offered. The group is cut into jobs of the batch of its tier in the order of
        value, so the first job holds the functions of the most value.
        """
        jobs, tiers = [], self.corpus.config.data['tiers']
        for key, rows in self.offer(self.floor).items():
            groups = defaultdict(list)
            for tier, step, row in rows:
                groups[tier, step].append(row)
            for (tier, step), group in sorted(groups.items()):
                group, batch = sorted(group, reverse=True), tiers[tier]['batch']
                for selected in (group[n:n+batch] for n in range(0, len(group), batch)):
                    jobs.append(dict(kind='match', target='match:'+key, unit=key, tier=tier, step=step,
                                     functions=selected, value=sum(r[0] for r in selected),
                                     local=[r[1] for r in selected if (r[1], r[2]) in self.locals]))
        return self.valued(jobs)

    # --- value and entries -------------------------------------------------------------------

    def yield_model(self):
        """The measured yield of the stored history (bulk_yield.load), without the tries of the functions which the
        rule of the judge caps. Loaded once. A planner made without its settings has an empty one."""
        from . import bulk_yield
        if self.__dict__.get('model') is not None:
            return self.model
        root = getattr(getattr(self.corpus, 'config', None), 'root', None)
        if 'model' not in self.__dict__ or root is None:
            self.model = bulk_yield.Model()
            return self.model
        excluded = set()
        for key in sorted(self.snapshot.scores):
            if self.snapshot.units[key]['origin'] == 'reference':
                excluded.update(self.members(key).values())
        # The planner of the plan writes nothing, neither its rows nor the cache of the yield.
        self.model = bulk_yield.load(root, self, excluded=excluded, write=getattr(self, 'path', None) is not None)
        return self.model

    def entries(self, tier, step='text'):
        """The entries among which the entry of a job of a tier and step is chosen, see choosable(): its text
        entries, or for the session step its session entries. Kept for the life of the planner."""
        cache = self.__dict__.setdefault('_entries', {})
        session = step == STEPS[-1]
        if (tier, session) not in cache:
            config = getattr(self.corpus, 'config', None)
            settings = getattr(config, 'data', {}).get('tiers', {}).get(tier, {})
            names = list(settings.get('sessions', ())) if session else []
            if 'models' not in getattr(config, 'data', {}) or getattr(config, 'root', None) is None:
                # Settings without entries, such as those of a test: the listed names in their order.
                cache[tier, session] = names or list(settings.get('models', ())) or [None]
            else:
                cache[tier, session] = choosable(config, names or text_entries(config, tier), session)
        return cache[tier, session]

    def route_weights(self):
        """{entry: (input, output)} weights of the measured yield, see weights()."""
        if '_weights_of' not in self.__dict__:
            config = getattr(self.corpus, 'config', None)
            self._weights_of = weights(config) if config is not None and hasattr(config, 'data') else {}
        return self._weights_of

    def valued(self, jobs):
        """Give each job its entry and its value, and leave out the jobs whose value is below the least value.

        The value is the expected exact bytes per million weighted tokens of the measured yield for the entry of the
        job (bulk_yield.Model.value), at the cost of a request of the summed size of its functions. A build job gains
        what the measured build tries gained, at most what its units hold back. The entry is chosen among entries()
        by Model.choose, the jobs in the order of their expected bytes, with the counter of the plan and a key of the
        job's target, step and states, which changes with each try. A job explores when more than half of its
        expected bytes lie in functions whose own cell, size band and percentage band, has fewer judged tries than
        bulk_yield.EXPLORE (Model.explored); its cell is the one of these which holds most of them, see order().
        """
        from . import bulk_yield
        model, weights_of = self.yield_model(), self.route_weights()
        planned = self.__dict__.setdefault('planned', Counter())
        below = self.__dict__.setdefault('below', {})
        for job in sorted(jobs, key=lambda j: (-j['value'], j['target'], j.get('step', ''))):
            build = job['kind'] == 'build'
            step = bulk_yield.BUILD if build else job.get('step', 'text')
            names = self.entries(job['tier'], job.get('step', 'text'))
            if build:
                functions = []
                key = [job['target'], job['stamp'], len(self.history.get(job['target'], []))]
            else:
                functions = bulk_yield.job_functions(job, self.history)
                key = [job['target'], step, [[r[5], len(self.history.get(_target(job, r), []))]
                                             for r in job['functions']]]
            entry = model.choose(key, functions, job['tier'], step, names, weights_of, planned)
            cost = model.expected_cost(job['tier'], step, entry, weights_of,
                                       None if build else sum(r[3] for r in job['functions']) or None)
            cells = Counter()
            if build:
                expected, unmeasured = model.build_bytes(entry, job['held']), 0.
            else:
                parts = [(model.expected(size, percentage, state, step, entry),
                          model.explored(size, percentage) < bulk_yield.EXPLORE, bulk_yield.band(size, percentage))
                         for size, percentage, state in functions]
                expected = sum(e for e, _, _ in parts)
                for e, x, cell in parts:
                    if x:
                        cells[cell] += e if expected else 1
                unmeasured = sum(cells.values()) if expected else float(bool(cells))
            explore = 2*unmeasured > expected
            job.update(entry=entry, expected=expected, cost=cost,
                       value=expected/(max(cost, bulk_yield.LEAST_COST)/1e6), explore=explore,
                       cell=min(cells, key=lambda c: (-cells[c], c)) if explore else None)
        kept = []
        for job in jobs:
            # The jobs of one group differ in their first function.
            place = job['target'], job.get('step', 'text'), _target(job, job['functions'][0]) if job.get(
                'functions') else ''
            if bulk_yield.offered(job['value'], getattr(self, 'least', LEAST_VALUE)):
                kept.append(job)
                below.pop(place, None)
            elif job['kind'] == 'build':
                below[place] = (0, job['held'])
            else:
                below[place] = (len(job['functions']), sum(r[3] for r in job['functions']))
        return kept

    def select(self, count, held=None):
        """Mix both kinds in the order of order(), by value with a share for the jobs which explore. A function is
        offered by one job only. A file may have several match jobs, whose replies the gate stacks, but a build job
        has its file alone. A job which loses functions to another one keeps their share of its value.

        held: tells the jobs whose tier sends nothing now. They stay in the list, but they leave their files and
        functions to the jobs of the other tiers. A function whose answer waits to be tried again is not offered.
        """
        chosen, taken = [], {False: (set(), set(), set()), True: (set(), set(), set())}
        waiting = carried(self.corpus.config)
        # The jobs which the least value leaves out are those of this selection.
        self.__dict__.setdefault('below', {}).clear()
        for job in order(self, self.blockers()+self.near()):
            claimed, built, matched = taken[bool(held and held(job))]
            names = set()
            if job['kind'] == 'match':
                name = self.snapshot.units[job['unit']]['name']
                # A function which another unit's job holds, or whose answer waits, leaves this job. A job which is
                # left out claims nothing.
                rows = [r for r in job['functions'] if _target(job, r) not in claimed | waiting]
                if not rows or name in built:
                    continue
                if len(rows) < len(job['functions']):
                    whole, kept = sum(r[0] for r in job['functions']), {r[1] for r in rows}
                    share = sum(r[0] for r in rows)/whole if whole else 1
                    job = dict(job, functions=rows, local=[n for n in job.get('local', ()) if n in kept],
                               value=job['value']*share, **({'expected': job['expected']*share} if 'expected' in job
                                                            else {}))
                names = {_target(job, r) for r in rows}
                matched.add(name)
            else:
                name = 'src/'+job['name']
                if name in built or name in matched or job['target'] in waiting:
                    continue
                built.add(name)
            claimed |= names
            chosen.append(job)
            if len(chosen) == count:
                break
        return chosen

    def prune(self, job):
        """Drop functions whose instructions agree or differ only in registers. No edit of theirs is known to help.

        Then keep the functions whose source the request shows, see shown. Every match job passes here before
        its request is built.
        """
        if job['kind'] == 'build':
            return job
        path = self.snapshot.builds[job['unit']]['folder']/'unit.o'
        image = ELF.read(path)
        symbols = {s.name: s for s in image.symtab if s.kind == 2 and s.section}
        kept = []
        for row in job['functions']:
            _, name, address, size, _, stamp = row
            rows = self.original.listing(address, size), bulk_listing.candidate(image, path, symbols[name])
            if bulk_listing.same_but_registers(*rows):
                self.note(_target(job, row), stamp, 'the instructions agree' if bulk_listing.agree(*rows)
                          else 'only registers differ', final=True)
            else:
                kept.append(row)
        return self.shown(dict(job, functions=kept)) if kept else None

    def shown(self, job):
        """The match job with the functions whose source its request shows, or None if it shows none.

        The source is tested on the text of the files as the request shows them. A function whose source the
        unit does not show at all is left out. Where the sources of all functions do not fit, the function of
        the lowest value is left out until they do. A function which is left out leaves no row. source tells
        for each function how its request shows it, and its rows keep that.
        """
        functions, kinds = list(job['functions']), {}
        while functions:
            kinds = self._files(dict(job, functions=functions), context=False)[1]
            missing = [r for r in functions if r[1] not in kinds]
            if not missing:
                break
            alone = [r for r in missing if not self.showable(job['unit'], r[1])]
            functions.remove(alone[0] if alone else min(functions, key=lambda r: r[0]))
        for row in job['functions']:
            if row in functions:
                self.unshown.pop(_target(job, row), None)
            else:
                self.unshown[_target(job, row)] = row[3]
        return dict(job, functions=functions, source={r[1]: kinds[r[1]] for r in functions}) if functions else None

    def showable(self, key, name):
        """Whether the request of a function of a unit alone shows its source. Kept for the life of the planner."""
        if (key, name) not in self._showable:
            self._showable[key, name] = name in self._files(dict(unit=key, functions=[(0, name)]), context=False)[1]
        return self._showable[key, name]

    # --- packets ---------------------------------------------------------------------------

    def _locate(self, name, unit):
        """{file: [places]} which show a function and the types it uses, most likely first.

        In each file the places of the function come first, then the class of the method, then the types in
        the function.
        """
        found = self._source(name, unit)
        places = defaultdict(list)
        if found:
            for file, rows in found[1].items():
                places[file] += rows
            for file, rows in self._types(name, unit, found).items():
                places[file] += rows
        return places

    def _source(self, name, unit):
        """(kind, {file: [places]}, needs) of the source of a function, or None if no request of the unit shows it.

        needs: [[(file, text)]]. A request shows the source if for each list the shown text of one of its files
        holds its text as whole lines. Of the kinds, the first which finds a source holds:
        - 'body': the bodies which the locator finds, all of them where a fallback finds several.
        - 'macro': a method of a class which a console macro generates, see _console.
        - 'class': a constructor or destructor without a body: the definition of its class.
        - 'file': the whole unit file where it fits FILE_LIMIT and holds the source: a static initialisation or
          exit function, a definition which the locator does not read, or a macro which makes functions.
        - 'lines': the lines of a larger unit file which define the function, see _lines.
        A thunk shows the source of the function which it calls.
        """
        if thunk := _THUNK.match(name):
            return self._source('_Z'+name[thunk.end():], unit)
        main = unit['name'].removeprefix('src/')
        text = self.corpus.text(main) or ''
        bodies = self._bodies(name, unit, several=True)
        if bodies and bodies[0][1:] == _WHOLE:
            return ('file', {main: [_WHOLE]}, [[(main, text)]]) if len(text) <= FILE_LIMIT else None
        if bodies:
            places = defaultdict(list)
            for file, first, last in bodies:
                places[file].append((first-3, last+3))
            return 'body', places, [[(file, self._text(file, first+1, last+1))] for file, first, last in bodies]
        parts = bulk_listing.qualified(name)
        owner = parts[-2] if len(parts) > 1 else ''
        if _CONSOLE.fullmatch(owner):
            return self._console(name, unit, text)
        if owner and parts[-1] in (owner, '~'+owner) and (records := self._classes(owner, unit)):
            places = defaultdict(list)
            for file, first, last in records:
                places[file].append((first, last))
            return 'class', places, [[(file, self._text(file, first, last)) for file, first, last in records]]
        lines = self._lines(name, main)
        if len(text) <= FILE_LIMIT and (lines or _makes(text)):
            return 'file', {main: [_WHOLE]}, [[(main, text)]]
        if not lines:
            return None
        # Each definition from the line of its name to its closing brace, with a few lines around it.
        return ('lines', {main: [(first-2, last+4) for first, last in lines]},
                [[(main, self._text(main, first+1, last+1))] for first, last in lines])

    def _text(self, name, first, last):
        """Lines first to last of a source, counted from one."""
        return '\n'.join(self.corpus.text(name).split('\n')[first-1:last])

    def _lines(self, name, main):
        """[(first, last)] zero-based lines of the definitions of a function in the unit's file, from the line of
        its last name to the line of the brace which closes its body. A definition is the last name followed by
        its parameters and a body, initialisers or in C the declarations of its parameters, qualified by its owner
        or inside its class or namespace. Comments and strings name nothing. A definition whose body does not
        close, as bulk_lines.functions counts the braces of conditions, has no lines."""
        parts = bulk_listing.qualified(name)
        if parts == [name] and name.startswith('_Z'):
            # A special name, such as a local name, has no name of the source.
            return []
        owner = parts[-2] if len(parts) > 1 else None
        text = _masked(self.corpus.text(main) or '')
        starts = [0]+[m.end() for m in re.finditer('\n', text)]
        found = []
        for m in re.finditer(r'(?<![\w~])'+bulk_listing.spelling(parts[-1])+r'\s*\(', text):
            end = bulk_convert.close(text, m.end()-1, '(', ')')
            line = bisect_right(starts, m.start())-1
            before = text[max(0, m.start()-200):m.start()]
            if owner:
                scoped = (re.search(r'\b'+re.escape(owner)+r'\s*(?:<[^;{}()]*>)?\s*::\s*$', before)
                          or self._inside(main, line, owner))
            else:
                scoped = not re.search(r'::\s*$', before) and self._inside(main, line, owner)
            defines = end >= 0 and (_DEFINES.match(text, end+1) or main.endswith('.c') and _OLD_STYLE.match(text, end+1))
            if defines and scoped and (close := _closing(text, defines.end()-1)) >= 0:
                found.append((line, bisect_right(starts, close)-1))
        return list(dict.fromkeys(found))

    def _classes(self, owner, unit):
        """[(file, first, last)] of the definitions of a class in the include closure of a unit, lines from one."""
        return [(path.removeprefix('src/'), first, last) for path in sorted(self.corpus.closure(unit['name']))
                if path.startswith('src/') for first, last, names in self._parsed(path.removeprefix('src/'))[1]
                if owner in names]

    def _console(self, name, unit, text):
        """('macro', {file: [places]}, needs) of a method of a class which a console macro generates, or None.

        The class stands in the unit's file as a class of its name, as the macro call which names it, or as the
        macro call which ends on line N of ConsoleClassN. These lines are shown with the definitions of the
        macros which they use and of the macros which those use. The source is the class or the call, and each
        of these definitions which names the method, or which defines a class for a constructor or destructor. A
        class of the file which names the method itself needs no definition.
        """
        from . import bulk_build
        parts = bulk_listing.qualified(name)
        owner, method = parts[-2], parts[-1]
        main = unit['name'].removeprefix('src/')
        found = [(first, last) for first, last, names in self._parsed(main)[1] if owner in names]
        record = bool(found)
        if not found:
            masked = _masked(text)
            named = {n+1 for n, row in enumerate(masked.split('\n')) if re.search(r'\b'+owner+r'\b', row)}
            line = _place(text, int(_CONSOLE.fullmatch(owner)[1]))
            for m in _CALL.finditer(masked):
                end = bulk_convert.close(masked, m.end()-1, '(', ')')
                first, last = masked.count('\n', 0, m.start())+1, masked.count('\n', 0, end)+1
                if end >= 0 and (named & set(range(first, last+1)) if named else last == line):
                    found = [(first, last)]
                    break
        if not found:
            return None
        first, last = found[0]
        own = self._text(main, first, last)
        places, needs = defaultdict(list, {main: [(first, last)]}), [[(main, own)]]
        defined = defaultdict(list)
        for path in sorted(self.corpus.closure(unit['name'])):
            if path.startswith('src/'):
                for macro, ranges in self._parsed(path.removeprefix('src/'))[3].items():
                    defined[macro] += [(path.removeprefix('src/'), *r) for r in ranges]
        special = method in (owner, '~'+owner)
        defines = re.compile(r'\bclass\b' if special else r'(?<![\w~])'+bulk_listing.spelling(method)+r'\s*\(')
        pending, seen = bulk_build.MACRO.findall(own), set()
        while pending:
            macro = pending.pop(0)
            if macro in seen:
                continue
            seen.add(macro)
            for file, first, last in defined.get(macro, ()):
                body = self._text(file, first, last)
                places[file].append((first, last))
                pending += bulk_build.MACRO.findall(body)
                if defines.search(body):
                    needs.append([(file, body)])
        # Without a definition which names it, only a class of the file which names it or which is the owner of a
        # constructor or destructor shows its source.
        if len(needs) == 1 and not (record and (special or defines.search(own))):
            return None
        return 'macro', places, needs

    def _types(self, name, unit, found):
        """{file: [records]} of the class of a function and of the types which its bodies use, the class first."""
        parts = bulk_listing.qualified(name)
        owner = parts[-2] if len(parts) > 1 else None
        types = [owner] if owner else []
        if found[0] == 'body':
            for (_, body), in found[2]:
                types += dict.fromkeys(re.findall(r'\b[A-Za-z_]\w{3,}\b', body))
        types, result = set(types[:400]), defaultdict(list)
        for path in sorted(self.corpus.closure(unit['name'])):
            other = path.removeprefix('src/')
            if not path.startswith('src/'):
                continue
            for first, last, names in self._parsed(other)[1]:
                if names & types:
                    places = result[other]
                    places.insert(0 if owner in names else len(places), (first, last))
        return result

    def _parsed(self, name):
        """(function bodies, records, namespaces, macro definitions) of a source, kept for the life of the planner."""
        from . import bulk_build
        if name not in self._sources:
            text = self.corpus.text(name) or ''
            self._sources[name] = (bulk_lines.functions(text), _records(text), _namespaces(text),
                                   bulk_build.definitions(text))
        return self._sources[name]

    def _bodies(self, name, unit, several=False):
        """[(file, first, last)] of the body of a function, zero-based lines, or the whole unit file as _WHOLE.

        The unit's file is searched by the qualified name. Without a result, the last name alone in its own
        class or namespace, first in the unit's file, then in the headers it includes. A static initialisation
        or exit function stands for the whole file. A fallback which finds several bodies gives none, so that
        it never stands for another function of the same name, or with several all of them, which a request
        shows together.
        """
        parts = bulk_listing.qualified(name)
        method, owner = parts[-1], parts[-2] if len(parts) > 1 else None
        main = unit['name'].removeprefix('src/')
        spelled = bulk_listing.spelling(method)
        member = re.compile((r'\b'+re.escape(owner)+r'\s*(?:<[^>]*>)?\s*::\s*' if owner else r'(?<![\w>.:~])')
                            + spelled+r'\s*\(')
        found = [(main, first, last) for first, last, header in self._parsed(main)[0] if member.search(header)]
        if found:
            return found
        if _STATIC.match(name):
            return [(main, *_WHOLE)]
        bare = re.compile(r'(?<![\w>.:~])'+spelled+r'\s*\(')
        headers = [p.removeprefix('src/') for p in sorted(self.corpus.closure(unit['name']))
                   if p.startswith('src/') and p != unit['name']]
        # Without an owner the qualified name is the last name, which the unit's file does not define.
        searches = [(headers, bare)] if owner is None else [([main], bare), (headers, member), (headers, bare)]
        for files, pattern in searches:
            # An implicit copy constructor has no body, and the default constructor must not stand for it.
            found = [(file, first, last) for file in files for first, last, header in self._parsed(file)[0]
                     if pattern.search(header) and (pattern is member or self._inside(file, first, owner))
                     and _fits(name, header, pattern)]
            if found:
                return found if len(found) == 1 or several else []
        return []

    def _inside(self, name, line, owner):
        """True if a zero-based line lies directly in the class or namespace owner, or at file scope without one."""
        _, records, namespaces, _ = self._parsed(name)
        # The innermost scope starts last. Of scopes opened on one line the later one is inside.
        around = [(first, -last, names) for first, last, names in namespaces+records if first <= line+1 <= last]
        names = sorted(around, key=lambda item: item[:2])[-1][2] if around else None
        if owner is None:
            return names is None
        # A function in an anonymous namespace carries the namespace's generated name.
        return names is not None and ('' if owner.startswith('_GLOBAL__N') else owner) in names

    def prompt(self, job):
        text = self._build_prompt(job) if job['kind'] == 'build' else self._match_prompt(job)
        return text+bulk_context.note(text)+bulk_place.note(text)

    def _build_prompt(self, job):
        from . import bulk_build
        name, names = job['name'], spelled(self.corpus)
        lines, report = [], []
        for key in job['units']:
            found = errors(self.snapshot.builds[key]['errors'], names)
            lines += [_place(self.corpus.text(name), line) for path, line, _ in found if path == name]
            report.append('Compiling '+self.snapshot.units[key]['name'].removeprefix('src/')+':\n'
                          + bulk_build.grouped(found, 14))
        others = []
        for key in job['units'][:2]:
            for path, line, _ in errors(self.snapshot.builds[key]['errors'], names)[:4]:
                if path != name and self.corpus.text(path) is not None and path not in others:
                    others.append(path)
        # The declarations of the names of the first error, in the headers of the first unit.
        first, macros = errors(self.snapshot.builds[job['units'][0]]['errors'], names)[:1], self._macros(job, name, lines)
        declared, shown = defaultdict(list), dict(macros)
        for file, place in self._named(self.snapshot.units[job['units'][0]], _subjects(first[0][2]) if first else []):
            if file != name and file not in others[:1]:
                # A header which shows macros shows these declarations with them.
                (shown[file] if file in shown else declared[file]).append(place)
        return ('These files do not compile. The first error is in '+name+'. Correct that file so that it '
                'compiles without changing what the code does. Later errors in other files may be consequences; '
                'correct them only if the cause is shown.\n\n'+'\n\n'.join(report)+'\n\n'
                + _show(self.corpus, name, self._holding(name, lines) or [1])+_verified(self.corpus, name)
                + ''.join(_show(self.corpus, p, [1], 8000) for p in others[:1])
                + ''.join(_show(self.corpus, p, places, 8000) for p, places in list(declared.items())[:2])
                + ''.join(_show(self.corpus, p, places, 14000) for p, places in macros)
                + self._previous(job['target'], job['stamp']))

    def _holding(self, name, lines):
        """The places of a source to show for these lines, from one: the whole functions which hold a line, then
        the lines around each line. A build request asks about these functions, so where they do not fit the room
        of a file together it is not built: Unshown."""
        text, functions, taken = self.corpus.text(name) or '', [], set()
        rows = text.split('\n')
        for line in lines:
            found = [(first, last) for first, last, _ in self._parsed(name)[0] if first < line <= last+1]
            if found and (place := tuple(n+1 for n in max(found))) not in functions:
                functions.append(place)
                taken.update(range(place[0]-1, place[1]))
        if len(text) > FILE_LIMIT and sum(len(rows[n])+1 for n in taken) > FILE_LIMIT:
            raise Unshown('the request would not show the whole functions of the errors in '+name)
        return functions+list(lines)

    def _failing(self, job):
        """The lines of the file of a build job, from one, at which the compiler reports an error of its units."""
        text, names = self.corpus.text(job['name']), spelled(self.corpus)
        return [_place(text, line) for key in job['units']
                for path, line, _ in errors(self.snapshot.builds[key]['errors'], names) if path == job['name']]

    def holds(self, job):
        """Whether the request of a build job would show the whole function of each of its error lines, see
        _holding. Kept for the life of the planner."""
        cache = self.__dict__.setdefault('_holds', {})
        if (job['target'], job['stamp']) not in cache:
            try:
                self._holding(job['name'], self._failing(job))
                cache[job['target'], job['stamp']] = True
            except Unshown:
                cache[job['target'], job['stamp']] = False
        return cache[job['target'], job['stamp']]

    def _macros(self, job, name, lines):
        """Headers with the whole definitions of the macros which the failing lines or the messages name, and of
        the macros these use, the first named first. An error can come from their expansion."""
        from . import bulk_build
        rows = self.corpus.text(name).split('\n')
        named = [rows[n-1] for n in lines if 0 < n <= len(rows)]
        named += [d for key in job['units'] for _, _, d in errors(self.snapshot.builds[key]['errors'])]
        pending = list(dict.fromkeys(m for text in named for m in bulk_build.MACRO.findall(text)))
        defined = defaultdict(list)
        for path in sorted(self.corpus.closure(self.snapshot.units[job['units'][0]]['name'])) if pending else ():
            other = path.removeprefix('src/')
            text = self.corpus.text(other) if path.startswith('src/') and other != name else None
            header = (text or '').split('\n')
            for macro, places in bulk_build.definitions(text or '').items():
                defined[macro] += [(other, header[first-1:last], first, last) for first, last in places]
        found, seen = defaultdict(list), set()
        while pending:
            macro = pending.pop(0)
            if macro in seen:
                continue
            seen.add(macro)
            for other, body, first, last in defined.get(macro, ()):
                found[other].append((first, last))
                pending += bulk_build.MACRO.findall('\n'.join(body))
        return list(found.items())[:2]

    def _files(self, job, context=True):
        """(text, {function: kind}) of the files of a match request and of the functions whose source it shows.

        The kinds do not depend on the declarations, which come after the places of the functions in each room,
        so without context the declarations are left out.

        The places of the functions come first, then the declarations which they need, see _context, and a whole
        file last. The unit's file has a room of FILE_LIMIT and the other files share one. A place which does not
        fit what is left of its room is left out, but a class of the first two ranks keeps its first lines which
        fit. Another file up to WHOLE_LIMIT whose places leave room for all of it is shown whole. The files which
        hold places of the functions come first, the unit's file first of them.
        """
        unit = self.snapshot.units[job['unit']]
        main = unit['name'].removeprefix('src/')
        places, wanted, sources, subjects = [], {}, {}, self._failed(job) if context else []
        for row in job['functions']:
            found = sources[row[1]] = self._source(row[1], unit)
            if found:
                wanted[row[1]] = found[0], found[2]
                places += [(0, file, place) for file, rows in found[1].items() for place in rows]
        for row in job['functions'] if context else ():
            if row[1] in wanted:
                places += self._context(row[1], unit, sources[row[1]], subjects)
        places.sort(key=lambda p: p[0])
        chosen, used, room, rows, taken = defaultdict(list), defaultdict(int), FILE_LIMIT, {}, defaultdict(set)
        for rank, file, place in places:
            if file == main:
                chosen[main].append(place)
                continue
            if file not in rows:
                text = self.corpus.text(file)
                if text is None:
                    continue
                rows[file] = text.split('\n')
            lines = rows[file]
            first, last = place if isinstance(place, tuple) else (place-70, place+70)
            wanted_lines = [n for n in range(max(1, first), min(len(lines), last)+1) if n not in taken[file]]
            sizes = [len(lines[n-1])+1 for n in wanted_lines]
            if sum(sizes) > room and rank in (1, 2) and wanted_lines:
                # A class keeps its first lines which fit.
                fit = next((k for k in range(len(sizes)) if sum(sizes[:k+1]) > room), len(sizes))
                if fit < 10:
                    continue
                wanted_lines, sizes, place = wanted_lines[:fit], sizes[:fit], (wanted_lines[0], wanted_lines[fit-1])
            elif sum(sizes) > room:
                continue
            chosen[file].append(place)
            taken[file].update(wanted_lines)
            used[file] += sum(sizes)
            room -= sum(sizes)
        own = {file for rank, file, _ in places if rank == 0}
        first = {}
        for n, (rank, file, _) in enumerate(places):
            first.setdefault(file, (rank, n))
        order = sorted(chosen, key=lambda p: (p not in own, p != main, first[p]))
        limits = {main: FILE_LIMIT}
        for p in order:
            if p != main:
                whole = len(self.corpus.text(p))
                limits[p] = whole if whole <= WHOLE_LIMIT and whole-used[p] <= room else used[p]
                room -= limits[p]-used[p]
        shown = {}
        for p in order:
            if p == main:
                chosen[p].sort(key=lambda r: r == _WHOLE)
            shown[p] = _show(self.corpus, p, chosen[p], limits[p])
        # Each text is a run of whole lines. In a shown file every line of code stands between two line ends.
        kinds = {name: kind for name, (kind, needs) in wanted.items()
                 if all(any('\n'+t+'\n' in shown.get(file, '') for file, t in options) for options in needs)}
        text = ''.join(shown.values())+''.join(_verified(self.corpus, p, 7000) for p in order[:4] if p != main)
        return text, kinds

    def _declared(self, name):
        """_declarations of a source, kept for the life of the planner."""
        cache = self.__dict__.setdefault('_declared_sources', {})
        if name not in cache:
            cache[name] = _declarations(self.corpus.text(name) or '', self._parsed(name))
        return cache[name]

    def _closure_declarations(self, unit):
        """({name: [(file, first, last, record, kind)]}, {class: [base]}) of the unit's file and the headers which it
        includes, the unit's file first. Kept for the life of the planner."""
        cache = self.__dict__.setdefault('_closure_sources', {})
        if unit['name'] not in cache:
            files = [unit['name'].removeprefix('src/')]+[p.removeprefix('src/') for p in sorted(self.corpus.closure(
                unit['name'])) if p.startswith('src/') and p != unit['name']]
            index, bases = defaultdict(list), {}
            for file in files:
                found, listed = self._declared(file)
                for name, places in found.items():
                    index[name] += [(file, *place) for place in places]
                for owner, names in listed.items():
                    bases.setdefault(owner, names)
            cache[unit['name']] = dict(index), bases
        return cache[unit['name']]

    def _failed(self, job):
        """The names of the first error of the last reply of each function's state, if that reply did not compile."""
        result = []
        for row in job['functions']:
            if len(row) < 6:
                continue
            rows = [r for r in self.history.get(_target(job, row), []) if r['stamp'] == row[5] and not r.get('final')]
            message = re.search(r'does not compile: (.*?)(?: \| |$)', rows[-1]['outcome']) if rows else None
            if message:
                result += _subjects(message[1])
        return list(dict.fromkeys(result))

    def _named(self, unit, subjects):
        """[(file, (first, last))] of the declarations of the names of a compiler message in the unit's file and the
        headers it includes, at most SUBJECTS: the classes among them with their bases, nearest first, then the
        other names, those in these classes first."""
        index, bases = self._closure_declarations(unit)

        def entries(name, kinds=None, records=None):
            return [(file, (a, b)) for file, a, b, record, kind in index.get(name, ())
                    if (kinds is None or kind in kinds) and _within(record, records)]
        classes, pending = [], [n for n in subjects if entries(n, ('record',))]
        while pending:
            owner = pending.pop(0)
            if owner not in classes:
                classes.append(owner)
                pending += bases.get(owner, [])
        named = [place for n in classes for place in entries(n, ('record',))]
        for subject in subjects:
            if subject not in classes:
                named += entries(subject, records=set(classes)) or entries(subject)
        return list(dict.fromkeys(named))[:SUBJECTS]

    def _context(self, name, unit, found, subjects=()):
        """[(rank, file, (first, last))] of the declarations which a request shows with a function, lines from one,
        from the unit's file and the headers it includes:
        1. those of the names of the first error of a reply which did not compile, a class with its bases, and of a
           member those in these classes first, at most SUBJECTS;
        2. the class of a method and its bases, nearest first;
        3. the classes of the types which its source names, and the members of these classes which it names;
        4. the functions, enumerations, type names, variables and macros outside classes which its source names,
           at most two places of each name.
        """
        index, bases = self._closure_declarations(unit)

        def entries(name, kinds=None, records=None):
            return [(file, a, b) for file, a, b, record, kind in index.get(name, ())
                    if (kinds is None or kind in kinds) and _within(record, records)]

        def chain(classes):
            """The classes and their bases, nearest first."""
            result, pending = [], list(classes)
            while pending:
                owner = pending.pop(0)
                if owner and owner not in result:
                    result.append(owner)
                    pending += bases.get(owner, [])
            return result
        parts = bulk_listing.qualified(name)
        owner = parts[-2] if len(parts) > 1 else None
        used = []
        if found[0] in ('body', 'lines'):
            for options in found[2]:
                for _, text in options:
                    used += re.findall(r'\b[A-Za-z_]\w*\b', _masked(text))
        used = [n for n in dict.fromkeys(used) if n not in _WORDS][:400]
        result = [(1, file, place) for file, place in self._named(unit, subjects)]
        own = chain([owner])
        result += [(2, file, (a, b)) for n in own for file, a, b in entries(n, ('record',))]
        types = [n for n in used if n not in own and entries(n, ('record',))]
        result += [(3, file, (a, b)) for n in types for file, a, b in entries(n, ('record',))]
        members = set(own+chain(types))
        result += [(3, file, (a, b)) for n in used for file, a, b in entries(n, ('prototype', 'function', 'variable', 'enum'),
                                                                               members)]
        for n in used:
            result += [(4, file, (a, b)) for file, a, b in entries(n, ('prototype', 'function', 'enum', 'typedef',
                                                                       'variable', 'macro'), {None})[:2]]
        return list(dict.fromkeys(result))

    def _match_prompt(self, job):
        unit = self.snapshot.units[job['unit']]
        path = self.snapshot.builds[job['unit']]['folder']/'unit.o'
        image = ELF.read(path)
        symbols = {s.name: s for s in image.symtab if s.kind == 2 and s.section}
        parts, replies = [], []
        step = job.get('step', 'text')
        files, kinds = self._files(job)
        if unshown := [r[1] for r in job['functions'] if r[1] not in kinds]:
            raise Unshown('the request would not show the source of '+', '.join(unshown[:3]))
        for row in job['functions']:
            _, name, address, size, percentage, stamp = row
            current = bulk_listing.candidate(image, path, symbols[name])
            parts.append(f'Function {"::".join(bulk_listing.qualified(name))} ({name}), {size} bytes, '
                         f'{percentage:.1f}% equal. Lines with - exist only in the original, + only in the '
                         'current object:\n```\n'
                         + bulk_listing.difference(self.original.listing(address, size), current, 9000)+'\n```\n'
                         + self._earlier(_target(job, row), stamp, step, replies))
        earlier = ''.join(f'\nEarlier reply {n}:\n{answer}\n' for n, answer in enumerate(replies, 1))
        if earlier and step == 'text':
            earlier += 'Take a different approach.\n'
        return ('Change the source so that each function below compiles to exactly the original instructions. '
                'Constants, field offsets, branch order, temporary objects and call order in the original are '
                'evidence. Functions which already match must stay unchanged.\n\n'
                + '\n'.join(parts)+earlier+'\n'+files+_verified(self.corpus, unit['name'].removeprefix('src/')))


# --- requests ----------------------------------------------------------------------------------

def _settle(config, path, data, reply):
    record, = data['runs']
    record.update({k: reply[k] for k in (*usage.HTTP_USAGE, *usage.TIER_USAGE, 'status', 'tokens', 'seconds',
                                         'delivery_uncertain', 'cost_basis', 'http_status', 'error_class',
                                         'reason') if k in reply})
    data.pop('chat_pending', None)
    atomic_json(path/'request.json', data)
    usage.record_usage(config, path, data)


def recover(config):
    """Account for answers received before an interruption. The key's policy decides about unknown deliveries."""
    base = config.root/JOBS
    with usage.accounting:
        held = usage.batch_holds(config)
        recorded = {r['id'] for r in usage.rows(config)}
        settled = {name.removesuffix('/0') for name in recorded}
        for path in base.glob('bulk-*/request.json'):
            if path.parent.name+'/0' in recorded:
                continue
            data = json.loads(path.read_bytes())
            saved = path.parent/'answer.json'
            if 'chat_pending' in data and path.parent.name in held:
                # The open batch still delivers this answer.
                continue
            if 'chat_pending' in data:
                pending, reply = data['chat_pending'], None
                if saved.is_file():
                    answer = json.loads(saved.read_bytes())
                    if answer['receipt'] == pending['receipt']:
                        reply = answer['reply']
                received = reply is not None
                if not received and 'key_name' not in data['runs'][0]:
                    # A command request has no key and no cost. It counts as started on its day.
                    received, reply = True, dict(status='interrupted', tokens=None)
                if not received:
                    # The process ended while the request ran. No other process can own it.
                    lost = dict(status='interrupted', key_name=data['runs'][0]['key_name'], tokens=None, cost=None)
                    reply = usage.at_maximum(config, lost, lost['key_name'], pending.get('hold'))
                if received or reply['cost'] is not None:
                    _settle(config, path.parent, data, reply)
                    settled.add(path.parent.name)
            else:
                usage.record_usage(config, path.parent, data)
                settled.add(path.parent.name)
        # The folders of sessions lie outside the checkout. Those of settled records are left over.
        from . import bulk_agent
        bulk_agent.sweep(config, settled)


def ask(config, tier, text, entry=None):
    """One accounted request to the entry which the planner chose for the job, or else to the first text model of
    the tier that takes one now.

    Return (answer, None, identity) or (None, reason, identity). The identity names the record of the request,
    or is None when no request was made.
    """
    models = config.data['models']
    refused, names = [], list(config.data['tiers'][tier]['models'])
    if entry in names:
        names.remove(entry)
        names.insert(0, entry)
    for name in names:
        if models[name]['kind'] != 'chat':
            # A command entry is a session, which serves jobs of its own step.
            continue
        route = _command if models[name].get('transport', 'http') == 'command' else _http
        answer, reason, final, identity = route(config, tier, name, text)
        if final:
            return answer, reason, identity
        refused.append(reason)
    if not refused:
        return None, f'tiers.{tier}.models: no text model', None
    # A pause and the bound of a day end by themselves, so the round waits for them.
    return None, PAUSED if PAUSED in refused else refused[0], None


def _command(config, tier, name, text):
    """The request through the command of a text model: no key and no cost, counted on the day it starts.

    The third value says whether the request is settled. Otherwise the next model of the tier can take it.
    The fourth names its record, if it has one.
    """
    settings = config.data['models'][name]
    workers.resolved(config, name, config.root)
    path = build.tree_path(config.root, JOBS+'/bulk-'+uuid.uuid4().hex)
    with usage.reservation(config, path) as slot:
        with usage.accounting:
            reason = usage.budget_reason(config, name)
            if reason == STOPPED:
                return None, reason, True, None
            if reason or workers.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
                return None, PAUSED, False, None
            data = dict(tier=tier, trial=False, runs=[])
            reserve = usage.check_capacity(config, path, data, name, [])
            started = time.time()
            run = dict(model=name, model_value=settings['model'], kind='chat', started=started, day=usage.day(started),
                       status='running', functions=[], exact_functions=0, seconds=0)
            pending = dict(run=0, receipt=uuid.uuid4().hex)
            data.update(chat_pending=pending, runs=[run])
            # Open, the request counts toward the bound of its day. It is recorded once its command starts.
            slot.start(pending, run, reserve)

        def begin():
            atomic_json(path/'request.json', data)

        def save(reply):
            atomic_json(path/'answer.json', dict(receipt=pending['receipt'], reply=reply))
        result, interrupted = chat.command(config, name, SYSTEM+'\n\n'+text, begin=begin, receive=save)
        with usage.accounting:
            if result['status'] == 'budget' and result.get('sends') == 0:
                # No command was started, so nothing was recorded: the model was paused meanwhile, or the work is ending.
                paused = result['reason'] != STOPPED
                return None, PAUSED if paused else STOPPED, not paused, None
            _settle(config, path, data, result)
        if interrupted:
            raise interrupted
    if result['status'] != 'completed':
        return None, 'response '+result['status'], True, path.name
    return result['answer'], None, True, path.name


def _http(config, tier, name, text):
    """The request through the HTTP endpoint of a text model, within the spending rules of its key."""
    settings = config.data['models'][name]
    workers.resolved(config, name, config.root)
    path = build.tree_path(config.root, JOBS+'/bulk-'+uuid.uuid4().hex)
    hold = usage.request_bound(settings, http_chat.payload(settings, SYSTEM, text))
    with usage.reservation(config, path) as slot:
        with usage.accounting:
            # A request of a reduced-price tier can run for the whole time limit of its entry, so a held stage
            # starts none.
            if reason := usage.budget_reason(config, name, reserve=hold) or (
                    'service_tier' in settings and http_chat.held(config) and STOPPED):
                return None, reason, reason == STOPPED, None
            if workers.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
                return None, PAUSED, False, None
            data = dict(tier=tier, trial=False, runs=[])
            reserve = usage.check_capacity(config, path, data, name, [])
            run = dict(model=name, model_value=settings['model'], kind='chat', started=time.time(),
                       status='running', key_name=settings['key'], functions=[], exact_functions=0, seconds=0)
            pending = dict(run=0, receipt=uuid.uuid4().hex, hold=hold)
            data.update(chat_pending=pending, runs=[run])
            atomic_json(path/'request.json', data)
            slot.start(pending, run, reserve, hold)

        def save(reply):
            atomic_json(path/'answer.json', dict(receipt=pending['receipt'], reply=reply))
        result, interrupted = http_chat.send(config, name, SYSTEM, text, slot=slot, receive=save)
        with usage.accounting:
            if result.get('tier_unavailable'):
                # The service tier refused every send for its capacity: nothing was charged or answered.
                (path/'request.json').unlink()
                path.rmdir()
            else:
                _settle(config, path, data, result)
        if interrupted:
            raise interrupted
    if result.get('tier_unavailable'):
        return None, 'response '+result['status'], True, None
    if result.get('status') == 'truncated':
        # Paid for and unusable. Its functions count it as a reply which held nothing to compile, see Planner.step.
        return '', None, True, path.name
    if result.get('status') != 'completed':
        return None, 'response '+str(result.get('status')), True, path.name
    return result['answer'], None, True, path.name


# --- evaluation --------------------------------------------------------------------------------

def judge(planner, job, changes, area):
    """Return (accepted, explanation) for one reply, tried on the units it is about. A scored match reply adds {function: after, difference}."""
    snapshot = planner.snapshot
    keys = set(job['units']) if job['kind'] == 'build' else {job['unit']}
    if refusal := bulk_rules.added(snapshot, changes, keys):
        return False, refusal
    affected, builds, scores = bulk.trial(snapshot, changes, area, keys)
    if refusal := bulk_rules.structure(planner, job, changes, builds, scores):
        return False, refusal
    if job['kind'] == 'build':
        from . import bulk_build
        # The sources which each unit reads with the reply, from the files which the trial wrote.
        files, _ = bulk.overlay(snapshot.corpus, changes, area)
        reads = {key: {n.removeprefix('src/') for n in snapshot.corpus.closure(snapshot.units[key]['name'], files)}
                 for key in affected}
        compiled = bool(affected) and all(builds[key]['status'] == 'ok' for key in affected)
        # A file which does not compile has no exact function to lose, so the gate cannot see deleted code.
        if reason := bulk_build.deletion(changes, snapshot.corpus.text, set().union(*reads.values()),
                                         planner.image if compiled else None):
            return False, reason
        better, notes = 0, []
        for key in affected:
            if builds[key]['status'] == 'ok':
                better += 1
                continue
            # The compiler reports in order: progress means that it got past the old first error.
            reason = bulk_build.progress(snapshot.builds[key]['errors'], builds[key].get('errors'), changes,
                                         snapshot.corpus.text, snapshot.units[key]['name'].removeprefix('src/'),
                                         reads[key], spelled(snapshot.corpus))
            if reason:
                notes.append(reason)
            else:
                better += 1
        return better > 0, f'{better} of {len(affected)} files progressed. '+' | '.join(notes[:6])
    key = job['unit']
    if key not in builds or builds[key]['status'] != 'ok':
        found = errors(builds.get(key, {}).get('errors', ''), spelled(snapshot.corpus))
        return False, 'does not compile: '+' | '.join(f'{p}:{n}: {d}' for p, n, d in found[:5])
    old = {r[0]: r for r in snapshot.scores[key]}
    new = {r[0]: r for r in scores[key]}
    # What the try did to each function, also when the job as a whole is rejected.
    tried = _tried(planner, job, builds[key]['folder']/'unit.o', new)
    gone = [n for n, r in old.items() if r[3] == 'exact' and new.get(n, [0, 0, 0, '', 0])[3] != 'exact']
    # A weak copy which another unit keeps exact and which the installed tree counts under another record is lost
    # nowhere, and its percentage here counts for nothing.
    spared = {n for n in gone if planner.spared(key, old[n])}
    gone = [n for n in gone if n not in spared]
    if gone:
        return False, 'breaks functions which matched: '+', '.join(gone[:5]), tried
    wanted = [r[1] for r in job['functions']]
    detail = ', '.join(f'{"::".join(bulk_listing.qualified(n)[-2:])} {old[n][4]:.1f}% to '
                       f'{new[n][4] if n in new else 0:.1f}%' for n in wanted)

    def total(rows):
        return sum(size*(2 if state == 'exact' else percentage/100)
                   for name, _, size, state, percentage in rows.values() if name not in spared)
    # A function which becomes exact where no unit had it is a gain whatever the others lose in percentage.
    fresh = [n for n, r in new.items() if r[3] == 'exact' and old.get(n, [0, 0, 0, '', 0])[3] != 'exact'
             and r[1] not in snapshot.exact]
    return total(new) > total(old)+.5 or bool(fresh), detail, tried


def _tried(planner, job, path, rows):
    """{function: after, difference} of a try, kept in its rows because the next round replaces the object.

    A function which the try does not define or score has no result of its own, so its row is not judged.
    """
    image = ELF.read(path)
    symbols = {s.name: s for s in image.symtab if s.kind == 2 and s.section}
    result = {}
    for _, name, address, size, _, _ in job['functions']:
        listing = bulk_listing.candidate(image, path, symbols[name]) if name in symbols and name in rows else None
        if listing is not None:
            result[name] = dict(after=rows[name][4], difference=bulk_listing.difference(
                planner.original.listing(address, size), listing, TRY_LIMIT))
    return result


def _views(config):
    """Requests share the supervisor's network ceiling and stop with its pause marker. A request over an open
    connection ends after REPLY_SECONDS, one of an entry which asks a reduced-price service tier at the time limit of
    its entry. The pause marker and a stopping coordinator hold such a request before each of its sends and end its
    wait between them, see http_chat.held."""
    view = copy(config)
    # A session has a round of its own and keeps the time of its entry.
    view.data = dict(config.data, models={
        name: dict(m, time_limit=min(REPLY_SECONDS, m['time_limit']))
        if 'time_limit' in m and m.get('kind') != 'command' and 'service_tier' not in m
        else m for name, m in config.data['models'].items()})
    view.automatic_cancelled = threading.Event()
    view.automatic_held = lambda: lifetime.stopping.is_set() or auto_advance._paused(config)
    if not hasattr(view, 'automatic_http_slots'):
        view.automatic_http_slots = threading.BoundedSemaphore(max(1, getattr(config, 'parallel_jobs', 1)))
    return view


def order(planner, jobs):
    """The jobs in the order in which a pass takes them: by value, except that the jobs which explore take every
    place of run.bulk_explore_percent, every fifth by default, and follow the others once they run out. While the
    others compete for the places of a round, it takes no more of them than its share, see explorers(); the places
    which the others leave free it gives to them in this order, each cell up to the tries which it lacks, see
    Exploring. The exploring jobs are spread over their cells: the best of
    each cell first, by value, then the second best of each, so that a pass measures several cells and does not try
    the largest functions of one again and again. A job without the mark, as one of a planner which did not value
    it, does not explore. Equal values keep their order."""
    percent = getattr(planner, 'explore', EXPLORE_PERCENT)

    def ranked(explore):
        return sorted((j for j in jobs if bool(j.get('explore')) == explore), key=lambda j: (-j['value'], j['target']))
    measured, exploring = ranked(False), ranked(True)
    rank, seen = {}, Counter()
    for job in exploring:
        rank[id(job)] = seen[job.get('cell')]
        seen[job.get('cell')] += 1
    exploring.sort(key=lambda j: (rank[id(j)], -j['value'], j['target']))
    result, m, e = [], 0, 0
    while m < len(measured) and e < len(exploring):
        n = len(result)
        if (n+1)*percent//100 > n*percent//100:
            result.append(exploring[e])
            e += 1
        else:
            result.append(measured[m])
            m += 1
    return result+measured[m:]+exploring[e:]


def explorers(planner, places):
    """How many exploring jobs a round of this many places takes while measured jobs compete for its places:
    run.bulk_explore_percent of them, at least one while the share is not 0. The places which the measured jobs
    leave free go to the exploring jobs beyond the share, within the bounds of their cells, see Exploring. With a
    share of 0 no job explores."""
    percent = getattr(planner, 'explore', EXPLORE_PERCENT)
    return max(1, places*percent//100) if percent else 0


class Exploring:
    """The open tries of a pass by cell, and the exploring jobs which their cells still take.

    A cell, size band and percentage band (bulk_yield.band), is measured from bulk_yield.EXPLORE judged tries with
    a known percentage before the try (bulk_yield.Model.explored), and until then it lacks the rest. A try is one
    function of a request, in its own cell. The tries of the jobs which the pass took, of either kind, and those of
    the answers which wait to be judged again (KEPT) are open: their records are not in the model yet, and each
    counts as if it will be judged. An exploring job is taken only where each of its cells which is not measured
    takes its tries within what the cell lacks with the open ones, so that no cell is asked for more than its
    measurement needs before its replies are in. A cell without an open try takes one job whatever it holds, else
    a job of more functions than its cell lacks would never be asked.

    waiting: jobs whose tries are open already. A planner without the measured yield has an empty one.
    """

    def __init__(self, planner, waiting=()):
        from . import bulk_yield
        model = getattr(planner, 'yield_model', None)
        self.model = model() if model else bulk_yield.Model()
        self.open, self.lacks = Counter(), {}
        for job in waiting:
            self.add(job)

    def tries(self, job):
        """{cell: tries} of the functions of a match job whose own cell is not measured."""
        from . import bulk_yield
        result = Counter()
        for row in job.get('functions', ()) if job.get('kind') == 'match' else ():
            seen = self.model.explored(row[3], row[4])
            if seen < bulk_yield.EXPLORE:
                cell = bulk_yield.band(row[3], row[4])
                self.lacks[cell] = bulk_yield.EXPLORE-seen
                result[cell] += 1
        return result

    def admits(self, job):
        """True if the cells of the job take its tries now."""
        return all(not self.open[cell] or self.open[cell]+count <= self.lacks[cell]
                   for cell, count in self.tries(job).items())

    def add(self, job):
        """The tries of a job which the pass took are open."""
        self.open.update(self.tries(job))


def _run(config, identity):
    """The settled run of a request: the entry which answered, its tokens and cost. {} without a record."""
    path = config.root/JOBS/identity/'request.json'
    try:
        return (json.loads(path.read_bytes()).get('runs') or [{}])[0]
    except (OSError, ValueError):
        return {}


def _append(config, records):
    """Append lines of records of tries to state/bulk/tries.jsonl."""
    if records:
        bulk.folder(config).mkdir(parents=True, exist_ok=True)
        with open(bulk.folder(config)/'tries.jsonl', 'a', encoding='utf-8') as stream:
            stream.write(''.join(json.dumps(r, sort_keys=True, separators=(',', ':'))+'\n' for r in records))


def _exact_bytes(snapshot, key):
    """Exact bytes of a unit in a measurement."""
    return sum(size for _, _, size, state, _ in snapshot.scores.get(key, ()) if state == 'exact')


def _targets(job):
    """[(target, stamp)] whose attempts a job consumes."""
    return ([(job['target'], job['stamp'])] if job['kind'] == 'build' else
            [(_target(job, r), r[5]) for r in job['functions']])


def _current(planner, job):
    """The part of an earlier job which the corpus still contains, or None."""
    snapshot = planner.snapshot
    if job['kind'] == 'build':
        units = [k for k in job['units'] if snapshot.builds.get(k, {}).get('status') == 'failed']
        return dict(job, units=units) if units else None
    known = {r[0] for r in snapshot.scores.get(job['unit'], ())}
    functions = [r for r in job['functions'] if r[1] in known]
    return dict(job, functions=functions) if functions else None


class Box:
    """The time which the local steps of a pass may take together. local_steps() asks over() before each step, and
    a step asks it at each of its own safe points and stops there, and it goes on in the next pass where it stopped.
    Without seconds the box never ends.

    clock: monotonic seconds.
    """

    def __init__(self, seconds=None, clock=time.monotonic):
        self.clock, self.end = clock, None if seconds is None else clock()+seconds

    def over(self):
        return self.end is not None and self.clock() >= self.end


def boxed(snapshot):
    """The time box of the local steps of the pass which measured the snapshot, if it has one."""
    box = getattr(getattr(getattr(snapshot, 'corpus', None), 'config', None), 'local_box', None)
    return box if isinstance(box, Box) else None


class Round:
    """Answers of one pass. Each one is tried in isolation, then the survivors pass the gate together."""

    def __init__(self, config, planner, before):
        self.config, self.planner, self.before = config, planner, before
        self.lock, self.proposals = threading.Lock(), []
        # The answers which the gate refused only for another edit, for the next pass, and the times which each
        # answer of this round was carried before, by its number. keep, if set, stores the carried answers as soon
        # as the gate has decided, before any row is written.
        self.carried, self.carries, self.keep = [], {}, None
        # The numbers of the proposals which the gate accepted.
        self.passed = set()
        self.result = dict(status='idle', jobs=0, accepted=0, remaining=0,
                           functions_exact=before['functions_exact'], code_bytes_exact=before['code_bytes_exact'],
                           gained_bytes=0)
        # What record() completes of the records which the round wrote, see _recorded().
        self.records = []

    def reject(self, job, detail, answer='', request=None, tried=None, earlier=None):
        self._note(job, detail, answer, request, tried or {}, earlier=earlier)

    def unanswered(self, job, reason, request):
        """The records of a request which brought no answer. It leaves no row."""
        if request is not None:
            self._recorded(job, reason or 'no answer', request, {})

    def _recorded(self, job, detail, request, tried, accepted=False, earlier=None):
        """Append the record of each function of a request to state/bulk/tries.jsonl as soon as its verdict is
        known, before the rows of the request are written: the entry which answered, tier, step, size, percentage,
        stamp and try state at the time of the request, whether the reply was judged for the function and if not
        why, its percentage after the trial, whether it was accepted, and the tokens and cost of the request. A
        round which ends early thus loses no record; record() adds what the gate and the measure made of each."""
        from . import bulk_yield
        if request is None or not getattr(self.planner, 'path', None):
            # A planner which keeps its rows in memory keeps no records either.
            return
        run = _run(self.config, request)
        base = dict(request=request, usage=request+'/0', entry=run.get('model', job.get('entry')), tier=job.get('tier'),
                    step=job.get('step', 'text'), kind=job['kind'], measured=False,
                    **{k: run.get(k) for k in ('input_tokens', 'output_tokens', 'tokens', 'cost')})
        lines = []
        if job['kind'] != 'match':
            for target, stamp in _targets(job):
                lines.append(dict(base, target=target, stamp=stamp, units=list(job.get('units', ())),
                                  judged='progressed' in detail, reason=detail[:300], accepted=accepted))
        else:
            earlier = earlier or {}
            for row in job['functions']:
                _, name, address, size, percentage, stamp = row
                target = _target(job, row)
                reason, own = earlier.get(name, (detail, tried.get(name)))
                lines.append(dict(
                    base, target=target, name=name, address=address, size=size, percentage=percentage, stamp=stamp,
                    state=bulk_yield.state(self.planner.history.get(target, []), stamp), judged=own is not None,
                    reason=None if own is not None else reason[:300], after=own['after'] if own else None,
                    accepted=bool(accepted and name not in earlier)))
        self.records += [{k: r.get(k) for k in ('request', 'target', 'kind', 'address', 'units', 'accepted')}
                         for r in lines]
        _append(self.config, lines)

    def record(self, snapshot=None):
        """Append to each record of the round a line with what the gate and the measure of the round made of it:
        whether its function is exact after them, and for a build target the exact bytes which its units gained.
        snapshot: the measure of the round, None while the corpus is unchanged. A record without this line is one
        of a round which ended before its measure."""
        before = self.planner.snapshot
        after = snapshot or before
        lines = []
        for record in self.records:
            line = dict(request=record['request'], target=record['target'], measured=snapshot is not None,
                        gated=True)
            if record['kind'] == 'match':
                line['exact'] = record['address'] in after.exact
            else:
                # A rejected reply changed nothing. An accepted one gained what its units gained in the round.
                line['gain'] = sum(_exact_bytes(after, key)-_exact_bytes(before, key)
                                   for key in record['units']) if record['accepted'] else 0
            lines.append(line)
        self.records = []
        _append(self.config, lines)

    def _note(self, job, detail, answer, request, tried, accepted=False, earlier=None):
        """One row per target. The row of a judged function says what happened to that function.

        earlier: {function: (explanation, own result)} of the functions whose row comes from an earlier trial.
        """
        self._recorded(job, detail, request, tried, accepted, earlier)
        if job['kind'] != 'match':
            # A build request shows the file of its first error. Its step tells its rows from the older ones.
            for target, stamp in _targets(job):
                self.planner.note(target, stamp, detail, answer, request=request, step=job.get('step', 'text'))
            return
        earlier = earlier or {}
        for row in job['functions']:
            _, name, _, _, percentage, stamp = row
            reason, own = earlier.get(name, (detail, tried.get(name)))
            # A job of an earlier planner does not say how its request showed the source.
            source = job.get('source', {}).get(name)
            if own is None:
                if name in earlier or not accepted:
                    self.planner.note(_target(job, row), stamp, reason, answer, request=request,
                                      step=job.get('step', 'text'), judged=False, source=source)
                continue
            if name in earlier or not accepted:
                # The judge weighs every function of the file.
                verdict = 'The functions of the file together did not get better.' if _JUDGED.match(reason) else reason
            else:
                verdict = (ACCEPTED if own['after'] > percentage else
                           'The reply was accepted, but this function did not get better.')
            outcome = f'{"::".join(bulk_listing.qualified(name)[-2:])} {percentage:.1f}% to {own["after"]:.1f}%. '
            self.planner.note(_target(job, row), stamp, outcome+verdict, answer, request=request,
                              step=job.get('step', 'text'), judged=True, after=own['after'], difference=own['difference'],
                              source=source)

    def _try(self, job, changes, answer, area):
        """(accepted, explanation, {function: own result}) of one trial of the changes."""
        try:
            good, detail, *tried = judge(self.planner, job, changes, area) if changes else (False, _nothing(answer))
        except (ReconError, Unusable) as error:
            if 'build_host' in str(error):
                raise
            good, detail, tried = False, str(error)[:400], []
        return good, detail, tried[0] if tried else {}

    def _bodies(self, job):
        """[(file, first line, last line)] of the body of a function in the unit of a match job, by name."""
        def bodies(name):
            unit = self.planner.snapshot.units[job['unit']]
            return [b for b in self.planner._bodies(name, unit) if b[1:] != _WHOLE]
        return bodies

    def _origins(self, job, trials):
        """{function: (explanation, own result)} of the functions whose row comes from an earlier trial.

        The row of a function comes from the last trial which held all its blocks and scored it, otherwise from
        the reply as sent: a trial which failed after blocks were left out says nothing about the reply. A
        function without a placed block may own each block which could not be placed.
        """
        from . import bulk_parts
        with self.lock:
            where, bodies = bulk_parts.places(self.planner.corpus, trials[0][0]), self._bodies(job)
            own = {r[1]: bulk_parts.inside(where, bodies(r[1])) for r in job['functions']}
        unplaced = [c for c in bulk_parts.blocks(trials[0][0]) if not any(c is d for d, *_ in where)]
        result = {}
        for name, blocks in own.items():
            held = [n for n, (changes, *_) in enumerate(trials)
                    if all(any(b is c for c in bulk_parts.blocks(changes)) for b in blocks or unplaced)]
            scored = [n for n in held if trials[n][3].get(name) is not None]
            n = scored[-1] if scored else 0
            if n < len(trials)-1:
                result[name] = (trials[n][2], trials[n][3].get(name))
        return result

    def evaluate(self, number, job, answer, request=None):
        """Judge a reply. A match reply which failed as a whole is tried again without the part at fault."""
        from . import bulk_parts
        with self.lock:
            self.result['jobs'] += 1
        # A block after a file line which the parser does not read could belong to any file, so such a reply is
        # refused as a whole. The others are placed by the rules for the blocks of a reply, see bulk.resolve.
        changes = {} if unnamed(answer) else bulk.resolve(self.planner.corpus, parse(answer))
        area = bulk.folder(self.config, f'trial/{number}')
        trials = [(changes, *self._try(job, changes, answer, area))]
        while job['kind'] == 'match' and changes and not trials[-1][1] and len(trials) <= bulk_parts.TRIALS:
            with self.lock:
                if trials[-1][2].startswith(bulk_rules.REFUSAL):
                    # The rules name what they refuse. Each trial passes them again, so the rest can be tried.
                    fault = bulk_rules.refused(self.planner.snapshot, trials[-1][0], {job['unit']})
                else:
                    fault = bulk_parts.fault(self.planner.corpus, trials[-1][0], trials[-1][2], self._bodies(job))
            fewer = bulk_parts.without(trials[-1][0], fault)
            if not fault or not fewer:
                break
            trials.append((fewer, *self._try(job, fewer, answer, area)))
        changes, good, detail, tried = trials[-1]
        earlier = self._origins(job, trials) if len(trials) > 1 else {}
        part = len(bulk_parts.blocks(changes)), len(bulk_parts.blocks(trials[0][0]))
        note = f'{part[0]} of {part[1]} blocks after {len(trials)-1} more trials: ' if len(trials) > 1 else ''
        with self.lock:
            log('Bulk job', job['target'][:90], 'improved' if good else 'rejected', (note+detail)[:140], flush=True)
            if good:
                self.proposals.append((job['value'], dict(id=number, changes=changes), job, answer, request, tried,
                                       earlier))
            else:
                self.reject(job, detail, answer, request, tried, earlier)

    def accept(self):
        """Gate the proposals: those carried most often first, then those of most value.

        Each proposal judge() accepted alone. The gate refuses only the loss of functions which were exact before
        the round, so two proposals which reach one unit could together undo what one of them made exact. A
        proposal therefore goes to the gate only if no proposal which goes before it changes a file which its job's
        units read and it changes none which theirs read; the others wait for the next pass, which judges them on
        the corpus which the accepted edits leave (WAITS).

        A proposal which waits, or which the gate refused only because another edit came first or because it
        could not try it alone, was not judged on its merits. It writes no row and waits in carried for the next
        pass, at most CARRIES times; then its refusal is noted like any other. One whose blocks overlap an
        accepted edit waits too: the next pass judges the answer again, not its blocks, on the corpus which the
        accepted edits leave (_resume, evaluate). A block whose search text an accepted edit replaced does not apply
        there; the trial refuses it before it compiles, and the trial without the blocks which do not apply
        judges the rest, which may still be better. Its refusal is noted when that judging fails, so a hopeless
        answer costs one more evaluation and no compile for the blocks which do not apply; one which is better
        again and loses at the gate again is carried within the same bound.
        """
        snapshot, corpus, inputs = self.planner.snapshot, self.planner.corpus, {}

        def reads(job):
            """The files which the units of a job read."""
            units = job['units'] if job['kind'] == 'build' else [job['unit']]
            for key in units:
                if key not in inputs:
                    inputs[key] = {n.removeprefix('src/') for n in corpus.closure(snapshot.units[key]['name'])}
            return set().union(*(inputs[key] for key in units))
        self.proposals.sort(key=lambda p: (-self.carries.get(p[1]['id'], 0), -p[0], p[1]['id']))
        gated, waiting, changed, read = [], set(), set(), set()
        for proposal in self.proposals:
            files, own = set(proposal[1]['changes']), reads(proposal[2])
            if files & read or own & changed:
                waiting.add(proposal[1]['id'])
                continue
            gated.append(proposal)
            changed |= files
            read |= own
        accepted, rejected = bulk.accept(snapshot, [p[1] for p in gated])
        rejected = {**rejected, **{n: WAITS for n in waiting}}
        installed = [p[1] for p in gated if p[1]['id'] in accepted]
        self.passed = {item['id'] for item in installed}
        notes = []
        for proposal in self.proposals:
            _, item, job, answer, request, tried, earlier = proposal
            reason, times = rejected.get(item['id']), self.carries.get(item['id'], 0)
            if reason in CONFLICTS+(WAITS,) and times < CARRIES:
                self.carried.append(dict(job=job, answer=answer, request=request, carried=times+1))
                continue
            notes.append((reason, proposal))
        if self.keep:
            self.keep(self.carried)
        for reason, (_, item, job, answer, request, tried, earlier) in notes:
            if reason:
                self.reject(job, reason, answer, request, tried, earlier)
            elif job['kind'] == 'match':
                self._note(job, '', answer, request, tried, accepted=True, earlier=earlier)
        if self.carried:
            log('Bulk answers carried to the next pass', len(self.carried), flush=True)
        self.result.update(accepted=len(accepted), carried=len(self.carried),
                           status='progress' if accepted else 'measured' if self.result['jobs'] else 'idle')

    def measure(self):
        """Measure the corpus again after accepted edits, and complete the records of the round. The measurement
        stays in the result for the caller: (snapshot, summary) after accepted edits, else None."""
        # An accepted build reply leaves no row, so its record comes from its proposal: those of the round which the
        # gate accepted. One which waits for a later pass leaves its record when it is decided there.
        recorded = {(r['request'], r['target']) for r in self.records}
        for _, item, job, _, request, _, _ in self.proposals:
            if (job['kind'] != 'match' and request is not None and item['id'] in self.passed
                    and (request, job['target']) not in recorded):
                self._recorded(job, 'accepted: progressed', request, {}, accepted=True)
        snapshot = None
        if self.result['accepted']:
            snapshot, after = bulk.measure(self.config)
            self.result.update(functions_exact=after['functions_exact'], code_bytes_exact=after['code_bytes_exact'],
                               gained_bytes=after['code_bytes_exact']-self.before['code_bytes_exact'])
            capped = getattr(self.planner, 'capped', None)
            if capped is not None and getattr(self.planner, 'path', None) and bulk._shared is not None:
                # The capped class of the objects which the round changed is judged now, in the judge pool of the
                # pass, so that the planner of the next pass reads it from the cache.
                from . import bulk_capped
                bulk_capped.Capped(snapshot, capped.original_path, capped.folder).load(
                    sorted(k for k in snapshot.scores if snapshot.units[k]['origin'] == 'reference'))
        self.record(snapshot)
        return (snapshot, after) if snapshot is not None else None


def _stopped(config):
    """The pause marker or the caller ends the pass."""
    cancelled = getattr(config, 'automatic_cancelled', None)
    return auto_advance._paused(config) or cancelled is not None and cancelled.is_set()


def _conclude(config, result, stop):
    """stop: reasons why requests got no answer."""
    if stop:
        result['reason'] = stop[0]
        if not result['jobs'] and re.search('spending|^the service refuses', stop[0]):
            # Work remains, but the accounting or the service admits no request. Only the operator can change that.
            result['status'] = 'unfunded'
        elif not result['jobs'] and re.match(
                r'model route paused|response (?:limited|failed|timeout)|batch still open', stop[0]):
            # A rate limit ends by itself. Spending limits and cutoffs do not.
            result['status'] = 'waiting'
            for _ in range(30):
                if _stopped(config):
                    break
                time.sleep(2)
    return result


def _pool(config, width=None):
    return ThreadPoolExecutor(width or max(1, min(OPEN_REQUESTS, config.parallel_jobs)))


def _route(config, job):
    """The route of the request of a job: the batch route of its entry, None for open connections, or the round of
    the sessions."""
    from . import bulk_agent
    if job.get('step') == bulk_agent.ROUTE:
        return bulk_agent.ROUTE
    return http_batch.route(config.data['models'][_entry(config, job)])


def _entry(config, job):
    """The text entry of a job: the one which the planner chose, else the first of its tier which takes a request
    now, see choosable()."""
    names = config.data['tiers'][job['tier']]['models']
    return job['entry'] if job.get('entry') in names else choosable(config, text_entries(config, job['tier']))[0]


def _held(config, job):
    """No candidate entry of the tier of the job takes a request now: each is paused or at its daily bound of
    requests. A tier whose first entry reached its bound goes on with the next one, also where the first one sends
    batches. A session job uses the session entries of its tier, of which the pass must have approved one.
    """
    from . import bulk_agent
    if job.get('step') == bulk_agent.ROUTE:
        return not bulk_agent.capacity(config, config.data['tiers'][job['tier']].get('sessions', ()))
    return not any(available(config, name) for name in text_entries(config, job['tier']))


def text_entries(config, tier):
    """The text entries of a tier in their order. An entry of another kind serves sessions, see ask()."""
    models = config.data['models']
    names = config.data['tiers'][tier]['models']
    return [n for n in names if models[n]['kind'] == 'chat'] or list(names)


def available(config, name, session=False):
    """True if an entry takes a request now: it is neither paused nor at its daily bound of requests, see
    workers.takes. A session entry needs a free place, see bulk_agent.capacity."""
    if session:
        from . import bulk_agent
        return bool(bulk_agent.capacity(config, [name]))
    return workers.takes(config, name)


def capacity(settings):
    """What an entry draws on: the key on which its costs are counted, else its kind."""
    return ('key', settings['key']) if settings.get('key') else ('kind', settings['kind'])


def _bound(config, name, text=''):
    """The reservation of a request of this stage with this text through an entry: the bound of the request at the
    batch price where the entry sends batches, at the normal price where it sends over an open connection, also with
    a reduced-price tier, as _http holds it. 0 for an entry whose key has no daily limit, which reserves nothing.
    With the empty text it is the bound of the smallest request which the entry sends."""
    settings = config.data['models'][name]
    if (settings.get('key') not in config.data.get('spending', {}).get('daily_limits', {})
            or not settings.get('max_output_tokens')):
        return 0
    priced = http_batch.discounted(settings) if http_batch.route(settings) else settings
    try:
        return usage.request_bound(priced, http_chat.payload(settings, SYSTEM, text))
    except ReconError:
        # Prices without a positive estimate. The request refuses itself, as it does without this choice.
        return 0


def _funds(config, name, text=''):
    """Whether an entry takes a request of this stage with this text now and its key can fund it (workers.takes,
    _bound). The key of an entry which sends batches must also take a batch which ends before its cutoff."""
    from . import bulk_batch
    settings = config.data['models'][name]
    if settings.get('batch') and usage.cutoff_reason(config, settings.get('key'), ahead=bulk_batch.WAIT_SECONDS):
        return False
    return workers.takes(config, name, _bound(config, name, text))


def choosable(config, names, session=False):
    """The entries among which a job's entry is chosen: of the given ones in their order, those which take a request
    now, the ones whose key can fund the smallest request which they send first (see _funds), and of these the ones
    which draw on the capacity of the first. The others stay the fallback for when that capacity is used up. If none
    takes a request now, the first one: its jobs are held, see _held."""
    models = config.data['models']
    free = [n for n in names if available(config, n, session)]
    funded = free if session or len(free) < 2 else [n for n in free if _funds(config, n)]
    free = funded or free
    if not free:
        return list(names[:1])
    return [n for n in free if capacity(models[n]) == capacity(models[free[0]])]


def weights(config):
    """{entry: (input, output)}: what a million input and output tokens of an entry cost the measured yield. An
    entry with prices weighs by them, at the batch price where it sends batches and at the price of its service
    tier where it asks one; another one by its weight_input and weight_output, by default those of
    bulk_yield.WEIGHTS."""
    from . import bulk_yield
    result = {}
    for name, settings in config.data.get('models', {}).items():
        if settings.get('price_input') or settings.get('price_output'):
            factor = (settings.get('batch_price', 1) if settings.get('batch') else
                      settings.get('service_tier_price', 1) if settings.get('service_tier') else 1)
            result[name] = (settings.get('price_input', 0)*factor, settings.get('price_output', 0)*factor)
        else:
            result[name] = (settings.get('weight_input', bulk_yield.WEIGHTS[0]),
                            settings.get('weight_output', bulk_yield.WEIGHTS[1]))
    return result


def advance(config, clock=time.monotonic):
    """One bounded pass: measure, ask, try every reply in isolation, then gate the survivors together.

    clock: monotonic seconds, by which the local steps keep their time box.
    """
    if (config.root/usage.BATCH).is_file():
        # An earlier pass was interrupted. Its answers come before new requests and need no new reservation.
        return _receive(config)
    snapshot, before = bulk.measure(config)
    planner = Planner(snapshot)
    resumed = None
    if (config.root/KEPT).is_file():
        # The answers of a round which lost the build host, and those which the gate refused only for another
        # edit. They come before new requests and local steps, and the pass goes on with the corpus they leave.
        resumed = _resume(config, planner, before)
        if resumed.get('measured'):
            snapshot, before = resumed.pop('measured')
            planner = Planner(snapshot)
    return _joined(resumed, _pass(config, snapshot, before, planner, clock))


def _joined(resumed, result):
    """The result of a pass which tried kept answers first."""
    if not resumed:
        return result
    status = result['status']
    if resumed['status'] == 'progress' and status in ('idle', 'measured'):
        status = 'progress'
    elif resumed['status'] == 'measured' and status == 'idle':
        status = 'measured'
    return dict(result, status=status, **{key: resumed.get(key, 0)+result.get(key, 0)
                                          for key in ('jobs', 'accepted', 'gained_bytes', 'carried')})


def _sendable(config, planner):
    """True if the pass can send a request: requests are left to it, no pause holds it, and a job of the stock
    has a tier which sends now, by any of its entries (see _held). The choice of the entries of the pass's own
    selection is not changed by this one."""
    remaining = getattr(config, 'automatic_remaining', None)
    if not remaining or remaining() < 1 or auto_advance._paused(config):
        return False
    held, planned = {}, Counter(planner.__dict__.get('planned', ()))
    jobs = planner.select(10**6)
    planner.__dict__['planned'] = planned
    for job in jobs:
        if (job['tier'], job.get('step')) not in held:
            held[job['tier'], job.get('step')] = _held(config, job)
        if not held[job['tier'], job.get('step')]:
            return True
    return False


def _step_name(step):
    return step.__name__.rpartition('.')[2]


def _turn(config):
    """The number in LOCAL_STEPS of the step with which a bounded pass starts: the one after the step which started
    last in the bounded pass before, the first after the last. A missing or broken file, or one which names no
    step, means the first."""
    try:
        last = json.loads((config.root/TURN).read_bytes())['last']
        return ([_step_name(s) for s in LOCAL_STEPS].index(last)+1) % len(LOCAL_STEPS)
    except (OSError, ValueError, TypeError, KeyError):
        return 0


def local_steps(config, snapshot, before, planner, box):
    """Run the local steps of a pass under the box and return (snapshot, before, planner) after them.

    The box is asked before each step: no step starts after it has ended, and a bounded box, one with an end,
    starts at least one. A step which runs is not cut short beyond its own safe points. A bounded pass takes the
    steps in turn: it starts with the one after the step which started last in the bounded pass before, and goes
    round the order, so that within as many bounded passes as there are steps every step has started. TURN names
    the step which started last, written before it starts. An unbounded pass runs the steps in their order from
    the first and then removes TURN. A pause holds every step which has not started and leaves TURN as it is.

    No step needs an earlier one of the same pass to be correct, only for its yield: each reads the corpus and the
    measurement as they stand, and a step which changed something is measured before the next one starts.
    """
    config.local_box = box
    bounded = box.end is not None
    first, started = _turn(config) if bounded else 0, 0
    for number in range(len(LOCAL_STEPS)):
        if started and box.over():
            break
        if auto_advance._paused(config):
            continue
        step = LOCAL_STEPS[(first+number) % len(LOCAL_STEPS)]
        if bounded:
            atomic_json(config.root/TURN, dict(last=_step_name(step)))
        started += 1
        if step.align(snapshot, planner):
            snapshot, before = bulk.measure(config)
            planner = Planner(snapshot)
    if not bounded and started == len(LOCAL_STEPS):
        (config.root/TURN).unlink(missing_ok=True)
    return snapshot, before, planner


def _pass(config, snapshot, before, planner, clock=time.monotonic):
    """The local steps of a pass, within their time box while it can send a request, then its requests."""
    box = Box(LOCAL_SECONDS if _sendable(config, planner) else None, clock)
    # Local corrections cost nothing, so they come before any request.
    snapshot, before, planner = local_steps(config, snapshot, before, planner, box)
    current = Round(config, planner, before)
    result = current.result
    remaining = getattr(config, 'automatic_remaining', None)
    count = remaining() if remaining else 0
    if count < 1 or auto_advance._paused(config):
        return result
    from . import bulk_agent
    held, claims = {}, {}
    # The session entries which take a job now. A session job which none of its tier takes waits in its state.
    free = bulk_agent.capacity(config)

    def stalled(job):
        """True if the job sends nothing now. It then leaves its files and functions to the other jobs."""
        session = job.get('step') == bulk_agent.ROUTE
        if (job['tier'], session) not in held:
            held[job['tier'], session] = _held(config, job)
        if held[job['tier'], session] or not session:
            return held[job['tier'], session]
        # A session job holds an entry of its tier from its selection on.
        if id(job) not in claims:
            claims[id(job)] = bulk_agent.claim(config, free, job['tier'], job.get('entry'))
        return claims[id(job)] is None
    available = planner.select(10**6, stalled)
    _reclaim(config, planner, available, free, claims, stalled)
    jobs, sessions, examined, route, size = [], [], 0, None, None
    exploring, cells, later = Counter(), Exploring(planner, [item['job'] for item in _kept(config)]), []

    def turns():
        """(free place, job): the jobs in their order, then the exploring ones beyond the share of their round,
        for the places which the measured jobs leave free."""
        yield from ((False, job) for job in available)
        yield from ((True, job) for job in later)
    for free_place, job in turns():
        if len(jobs)+len(sessions) == count:
            break
        session = job.get('step') == bulk_agent.ROUTE
        if (stalled(job) or session and len(sessions) == OPEN_JOBS
                or not session and jobs and (_route(config, job) != route or len(jobs) == size)):
            # A held tier would send nothing, so its jobs leave their places to the other tiers. One round of text
            # requests is one batch or a set of open connections. Other routes have their own rounds. Sessions
            # have a round of their own beside it, so that neither kind waits for the other.
            continue
        places = OPEN_JOBS if session else size or (BATCH_JOBS if _route(config, job) else OPEN_JOBS)
        if job.get('explore'):
            share = explorers(planner, min(places, count))
            if not free_place and exploring[session] >= share:
                # While measured jobs compete, the exploring jobs of a round take at most their share of its
                # places, see explorers(). Beyond it they wait for the places which the measured ones leave free.
                if share:
                    later.append(job)
                continue
            if not cells.admits(job):
                # Its cells hold the tries which they lack with those which are open, see Exploring.
                continue
        examined += 1
        entry = claims.get(id(job))
        job = planner.prune(job)
        if job:
            exploring[session] += bool(job.get('explore'))
            cells.add(job)
            # A session job is served by the entry which it claimed.
            (sessions if session else jobs).append(dict(job, entry=entry) if session else job)
            if len(jobs) == 1 and not session:
                route = _route(config, job)
                size = BATCH_JOBS if route else OPEN_JOBS
    result['remaining'] = len(available)-examined
    waiting = any(held.values()) or None in claims.values()
    if not jobs and not sessions and not waiting:
        return result
    recover(config)
    view = _views(config)
    if not getattr(view, 'automatic_models', None):
        return dict(result, reason='no accounted parallel route')
    if not jobs and not sessions:
        # Only held tiers have work. A pause and the bound of a day end by themselves.
        return _conclude(config, result, [PAUSED])
    return (_send_batch if route else _ask_all)(view, current, jobs, sessions)


def _reclaim(config, planner, available, free, claims, stalled):
    """Give the claim of a session job which the selection left out to a session job which waited for one.

    The selection asks for a claim before it compares functions and files, so a session job which an earlier
    job displaced held one. A waiting session job takes it where no job which sends now holds its functions, and
    no build job which sends now its file.
    """
    from . import bulk_agent
    chosen = {id(job) for job in available}
    for key in [k for k in claims if k not in chosen]:
        if (entry := claims.pop(key)) is not None:
            free[entry] += 1
    waiting = [job for job in available if claims.get(id(job), False) is None]
    if not waiting or not any(free.values()):
        return

    def places(job):
        if job['kind'] != 'match':
            return set(), 'src/'+job['name']
        return {_target(job, r) for r in job['functions']}, planner.snapshot.units[job['unit']]['name']
    names, files = set(), set()
    for job in available:
        if not stalled(job):
            taken, file = places(job)
            names |= taken
            if job['kind'] != 'match':
                # A build job has its file alone. Match jobs of one file may share it.
                files.add(file)
    for job in waiting:
        taken, file = places(job)
        if not taken & names and file not in files and (
                entry := bulk_agent.claim(config, free, job['tier'], job.get('entry'))):
            claims[id(job)] = entry
            names |= taken


def _ask_all(view, current, jobs, sessions=(), width=None):
    """One open connection for each job and one session for each session job. Every answer is evaluated as soon
    as it arrives. width bounds the sessions at the same time."""
    return _conclude(current.config, current.result, _ask(view, current, jobs, sessions, width))


def _ask(view, current, jobs, sessions=(), width=None):
    """Ask, try every answer and gate the survivors of one round. Return the reasons why requests got no answer.

    Sessions have threads of their own and their own cancel event: a text request without an answer does not
    end a session, and a session without an answer does not end the text requests. The pause marker starts no
    new request; running ones end by themselves. A lost build host ends both kinds at once, and the answers which
    the round holds then are kept for the next pass.
    """
    from . import bulk_agent
    config, planner = current.config, current.planner
    own = copy(view)
    own.automatic_cancelled = threading.Event()
    stops, lost, kept = {False: [], True: []}, [], []

    def end():
        view.automatic_cancelled.set()
        own.automatic_cancelled.set()

    def work(number, job, session):
        stop, route = stops[session], own if session else view
        # A paused route sent nothing, so the jobs of other tiers go on. Every other reason ends the round.
        if lost or stop and stop[0] != PAUSED or auto_advance._paused(config):
            route.automatic_cancelled.set()
            return
        answer = identity = None
        try:
            try:
                with current.lock:
                    text = planner.prompt(job)
                if not config.reserve_automatic_job(dict(bulk=digest(text)), job['target']):
                    return
                if session:
                    answer, reason, identity = bulk_agent.session(own, current, number, job, text)
                else:
                    chosen = dict(entry=job['entry']) if job.get('entry') else {}
                    answer, reason, identity = ask(view, job['tier'], text, **chosen)
            except Unshown as error:
                log('Bulk job', job['target'][:90], 'not sent:', str(error)[:140], flush=True)
                return
            except (Unusable, UnicodeError, ValueError) as error:
                with current.lock:
                    current.reject(job, 'packet: '+str(error)[:200])
                return
            if answer is None:
                # A session without a reason was a rejected attempt.
                with current.lock:
                    if reason is not None and reason not in stop:
                        stop.append(reason)
                        stop.sort(key=lambda r: r == PAUSED)
                    if reason is not None:
                        current.unanswered(job, reason, identity)
                return
            with current.lock:
                if lost:
                    # The build host is gone: the answer waits for the next pass.
                    kept.append(dict(job=job, answer=answer, request=identity))
                    return
            current.evaluate(number, job, answer, identity)
        except ReconError as error:
            if 'build_host' not in str(error):
                raise
            with current.lock:
                lost.append(error)
                if answer is not None:
                    kept.append(dict(job=job, answer=answer, request=identity))
            end()

    with bulk.scoring(config), _pool(view, None if jobs else 1) as pool, \
            ThreadPoolExecutor(width or max(1, len(sessions))) as rooms:
        futures = [rooms.submit(work, n, job, True) for n, job in enumerate(sessions)]
        futures += [pool.submit(work, n, job, False) for n, job in enumerate(jobs, len(sessions))]
        for future in futures:
            future.result()
        if not lost:
            try:
                current.keep = lambda items: _keep(config, items)
                current.accept()
            except ReconError as error:
                if 'build_host' not in str(error):
                    raise
                lost.append(error)
        if lost:
            # Nothing of the round reached the gate. Its answers wait for the build host.
            _keep(config, kept+[dict(job=p[2], answer=p[3], request=p[4]) for p in current.proposals])
            raise lost[0]
        current.measure()
    return sorted(stops[False]+stops[True], key=lambda r: r == PAUSED)


def _keep(config, items, replace=False):
    """Add answers to those which the next pass evaluates first, or with replace let them be the only ones. An
    answer which is kept already, the same request for the same targets, is kept once: a batch whose round
    stopped before its record was closed is evaluated again."""
    path = config.root/KEPT
    present = json.loads(path.read_bytes()) if path.is_file() and not replace else []

    def same(item):
        return item.get('request'), _targets(item['job'])
    known = [same(item) for item in present]
    items = [item for item in items if item.get('request') is None or same(item) not in known]
    if items:
        atomic_json(path, present+items)
    elif replace and path.is_file():
        path.unlink()


def _kept(config):
    """The answers which wait to be evaluated by the next pass: [{job, answer, request, carried}]."""
    root = getattr(config, 'root', None)
    path = root/KEPT if root is not None else None
    return json.loads(path.read_bytes()) if path is not None and path.is_file() else []


def carried(config):
    """The targets of the functions whose answers wait to be evaluated by the next pass."""
    return {target for item in _kept(config) for target, _ in _targets(item['job'])}


def _noted(planner, job, identity):
    """Whether the rows of a job hold the outcome of a request already."""
    return identity is not None and any(row.get('request') == identity for target, _ in _targets(job)
                                        for row in planner.history.get(target, []))


def _again(current, number, original, answer, identity):
    """Evaluate an answer of an earlier round against the current corpus, unless its rows hold it already."""
    with current.lock:
        if _noted(current.planner, original, identity):
            return
        job = _current(current.planner, original)
        if not job:
            current.result['jobs'] += 1
            current.reject(original, 'the source changed before this reply arrived', answer, identity)
            return
    current.evaluate(number, job, answer, identity)


def _resume(config, planner, before):
    """Evaluate and gate the answers which a round kept when it lost the build host or which the gate refused only
    for another edit. They need no request. While the build host stays lost, they stay kept. The answers which
    the gate refuses again only for another edit replace them, see Round.accept. The result holds the measurement
    after accepted edits as 'measured'."""
    kept = json.loads((config.root/KEPT).read_bytes())
    current = Round(config, planner, before)
    current.carries = {n: item.get('carried', 0) for n, item in enumerate(kept)}
    current.keep = lambda items: _keep(config, items, replace=True)
    with bulk.scoring(config), _pool(config) as pool:
        for future in [pool.submit(_again, current, n, item['job'], item['answer'], item['request'])
                       for n, item in enumerate(kept)]:
            future.result()
        current.accept()
        measured = current.measure()
    log('Bulk kept answers', len(kept), 'evaluated', flush=True)
    return dict(current.result, **(dict(measured=measured) if measured else {}))


def _onward(config, items, keys):
    """The jobs of a batch which the spending of its key refused: each with the first entry of its tier, in its order,
    which draws on none of keys, takes a request now and can fund the request of the job (_funds).
    Of these the jobs which share the route of the first one, as many as a round of that route holds. A job without
    such an entry waits for a later pass."""
    models, moved = config.data['models'], []
    for item in items:
        names = [n for n in text_entries(config, item['tier']) if models[n].get('key') not in keys]
        entry = next((n for n in names if _funds(config, n, item['text'])), None)
        if entry is not None:
            moved.append(dict(item['job'], entry=entry))
    if not moved:
        return []
    route = _route(config, moved[0])
    return [job for job in moved if _route(config, job) == route][:BATCH_JOBS if route else OPEN_JOBS]


def _send_batch(view, current, jobs, sessions=(), refused=None):
    """One batch for all jobs which the spending limit admits. The sessions of the pass run while the batch waits
    at the service, in a round of their own.

    If the spending of its key refuses the batch before anything is sent, its jobs go on in this pass with the
    next entries of their tiers which can fund them, see _onward. refused: the reason of the first such refusal of
    the pass and the keys which refused a batch of it. If no entry can take the jobs, that reason ends the pass.
    """
    from . import bulk_batch
    config, items = current.config, []
    for job in jobs:
        if _stopped(config):
            return current.result
        try:
            text = current.planner.prompt(job)
        except Unshown as error:
            log('Bulk job', job['target'][:90], 'not sent:', str(error)[:140], flush=True)
            continue
        except (Unusable, UnicodeError, ValueError) as error:
            current.reject(job, 'packet: '+str(error)[:200])
            continue
        items.append(dict(model=_entry(config, job), system=SYSTEM, text=text,
                          tier=job['tier'], job=job))
    opened, reason = bulk_batch.send(view, items, lambda item: config.reserve_automatic_job(
        dict(bulk=digest(item['text'])), item['job']['target'])) if items else (False, None)
    if not opened and reason and re.match(r'(?:daily |cumulative )?spending ', reason):
        # The key cannot fund the first request of the batch, or a batch would end after its cutoff. Nothing was
        # reserved or claimed.
        first, keys = refused or (reason, ())
        keys = (*keys, view.data['models'][items[0]['model']]['key'])
        if moved := _onward(view, items, keys):
            if _route(view, moved[0]):
                return _send_batch(view, current, moved, sessions, (first, keys))
            return _ask_all(view, current, moved, sessions)
        reason = first
    stop = ([reason] if reason and not opened else [])+(_ask(view, current, [], sessions) if sessions else [])
    if not opened:
        return _conclude(config, current.result, stop)
    done = current.result
    result = dict(_receive(config), remaining=done['remaining'])
    if done['jobs']:
        # The sessions were tried and gated before the answers of the batch.
        result.update(jobs=result['jobs']+done['jobs'], accepted=result['accepted']+done['accepted'],
                      gained_bytes=result['gained_bytes']+done['gained_bytes'],
                      status='progress' if done['accepted'] else result['status'])
    if stop and 'reason' not in result:
        # Why a session got no answer, such as a limit of its entry.
        result['reason'] = stop[0]
    return result


def _receive(config):
    """Wait for the open batch and evaluate its answers against the current corpus.

    The record of the batch is removed after the last answer was used. An interruption before that repeats
    only evaluations without a noted outcome.
    """
    from . import bulk_batch
    remote.release(config)
    if reason := bulk_batch.collect(config, lambda: _stopped(config)) or _stopped(config) and 'batch still open':
        return _conclude(config, dict(status='idle', jobs=0, accepted=0, remaining=0, gained_bytes=0), [reason])
    requests = bulk_batch.read(config)['requests']
    snapshot, before = bulk.measure(config)
    planner = Planner(snapshot)
    current = Round(config, planner, before)
    left, invalid, stop = [], [], []

    def work(number, request):
        if _stopped(config):
            left.append(number)
            return
        original, identity = request['job'], request['id']
        reply = bulk_batch.answer(config, request) or dict(status='lost')
        with current.lock:
            if _noted(planner, original, identity):
                return
            if reply.get('service_error') == 'invalid_request_error':
                invalid.append(reply['reason'])
                current.result['jobs'] += 1
                current.reject(original, 'the service rejected this request as invalid: '+reply['reason'],
                               request=identity)
                return
            if reply['status'] not in ('completed', 'truncated'):
                if reply.get('cost'):
                    # Paid for and unusable. Its functions count it as a reply which held nothing to compile, see Planner.step.
                    current.reject(original, reply['reason'], request=identity)
                else:
                    current.unanswered(original, reply.get('reason') or reply['status'], identity)
                stop.append(f'response failed: {reply["status"]}, {reply.get("reason", "no answer")}')
                return
        _again(current, number, original, reply['answer'], identity)

    with bulk.scoring(config), _pool(config) as pool:
        for future in [pool.submit(work, n, request) for n, request in enumerate(requests)]:
            future.result()
        if left:
            return dict(current.result, status='waiting', reason='batch still open')
        current.keep = lambda items: _keep(config, items)
        current.accept()
        bulk_batch.close(config)
        recover(config)
        current.measure()
    if len(invalid) == len(requests) > 1:
        # A fault common to several requests lies in the settings. A single one can have a bad packet.
        return dict(current.result, status='unfunded', reason='the service rejects every request: '+invalid[0])
    return _conclude(config, current.result, stop)
