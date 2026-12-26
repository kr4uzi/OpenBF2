"""Two changes to a whole source file that follow from the symbol table of the original alone.

The compiler hands out spare registers in turn, and the turn carries over from one function of a file to the
next. A right body can therefore differ in its place because of the functions that its file emits in front of
it. Two of the reasons can be repaired without knowing any missing code:

- A definition that the compiled file holds as an ordinary function, while the original has a weak copy of it or
  none, was inline there. It gets the word `inline`. The compiler then writes it behind the ordinary functions,
  if it writes it at all.
- Ordinary functions are compiled in the order of their definitions. The definitions take the order that their
  functions have in the original.

No body, declaration or literal is touched. Only plain definitions take part: those of functions whose whole head is
understood. They change places with each other and never pass anything else but the border of a namespace. A member can
be passed freely, since its class has declared it. A free function and the beginning of a namespace are passed only by
definitions that do not hold its name. A file is left alone as a whole when something in it could hide a definition.

What a file does not show stays open. A macro of a header can hide a name, a template can use a free function that the
definition does not name, and a typedef can give a class of the same last name another one. A definition that moves in front of an inline function
no longer sees its body. The separate integrity check preserves diagnostic lines before compilation.
"""
from collections import Counter
import re
from typing import NamedTuple

from . import cpp_lex as lex


LOCAL, GLOBAL, WEAK = 0, 1, 2                    # bindings of symbols in an ELF file
FUNCTION = 2                                     # kind of a symbol
WORD = 'inline '
STATES = 11                                      # positions of the rotation that can give different code
CONSTRUCTOR, DESTRUCTOR = '<constructor>', '<destructor>'
UNNAMED = '_GLOBAL__N_'                          # how the compiler begins the name of an unnamed namespace

# Why a compiled function or the order of the definitions is left alone.
NAME = 'a name that is not read'
COUNT = 'no clear definition, or more or fewer than compiled functions'
SLOT = 'a marked body of another function'
STATIC = 'local to a file in the original'
STORAGE = 'a definition with a storage word'
NAMESAKE = 'an ordinary function of the original has the same name and other parameters'
FIXED = 'a function that the language does not let be inline'
BARRIER = 'something other than plain definitions between them'
LINE = 'other text on the line of a definition'
MEANING = 'a name that could change its meaning'
PLACES = 'functions in several sections of the original'

_OPERATORS = {
    'nw': 'new', 'na': 'new[]', 'dl': 'delete', 'da': 'delete[]', 'ps': '+', 'ng': '-', 'ad': '&', 'de': '*',
    'co': '~', 'pl': '+', 'mi': '-', 'ml': '*', 'dv': '/', 'rm': '%', 'an': '&', 'or': '|', 'eo': '^', 'aS': '=',
    'pL': '+=', 'mI': '-=', 'mL': '*=', 'dV': '/=', 'rM': '%=', 'aN': '&=', 'oR': '|=', 'eO': '^=', 'ls': '<<',
    'rs': '>>', 'lS': '<<=', 'rS': '>>=', 'eq': '==', 'ne': '!=', 'lt': '<', 'gt': '>', 'le': '<=', 'ge': '>=',
    'nt': '!', 'aa': '&&', 'oo': '||', 'pp': '++', 'mm': '--', 'cm': ',', 'pm': '->*', 'pt': '->', 'cl': '()',
    'ix': '[]'}
_LENGTH = re.compile(r'[1-9][0-9]*')
_MARK = re.compile(r'/\* (recon|end):slot_([1-9][0-9]*)_([1-9][0-9]*) \*/')
_TYPES = ('bool', 'char', 'const', 'double', 'float', 'int', 'long', 'short', 'signed', 'unsigned', 'void', 'volatile',
          'wchar_t')
_ELSEWHERE = frozenset(('inline', 'static'))     # not compiled as an ordinary function
_FIXED = frozenset((name,) for name in ('main', 'operatornew', 'operatornew[]', 'operatordelete', 'operatordelete[]'))
_DIGRAPHS = frozenset(('<%', '%>', '<:', ':>', '%:'))
_TRIGRAPH = re.compile(r"\?\?[=/'()!<>-]")
_JOINED = '##'                                   # stands for names that a macro puts together


def _grammar():
    """The head of a plain definition, with a space behind each token.

    It has storage words, a type, a name without template arguments, parameters without default values and perhaps
    `const`, or it is the head of a constructor or destructor.
    """
    word = r'(?!(?:%s)\b)[A-Za-z_]\w* ' % '|'.join(sorted(lex.KEYWORDS))
    kind = r'(?:%s|(?:%s) |[0-9]\w* |:: |[*&<>,] )' % (word, '|'.join(_TYPES))
    inside = r'(?:%s|\.\.\. |[\[\]] )' % kind
    signs = (' '.join(re.findall(r'\w+|[()\[\]]|[^\w()\[\]]+', sign)) for sign in _OPERATORS.values())
    return re.compile(
        r'(?P<storage>(?:(?:inline|static|extern) )*)'
        r'(?:%s+(?<!:: )(?P<name>(?:%s:: )*(?:%s|operator (?:%s) ))|(?P<own>(?:%s:: )+(?:~ )?%s))'
        r'\( (?:%s|\( %s*\) )*\) (?(own)(?:: .*)?|(?:const )?)' % (
            kind, word, word, '|'.join(map(re.escape, signs)), word, word, inside, inside), re.ASCII | re.S)


_HEAD = _grammar()


class Unclear(ValueError):
    """Source text that this module does not read. The message never quotes it."""


class Item(NamedTuple):
    """One thing at namespace scope."""
    kind: str                            # 'function' for a plain definition, 'border' for the beginning or end of a
                                         # namespace, 'alias', or 'barrier' for anything else
    start: int                           # offset of a comment right above it, else of its first token
    head: int                            # offset of its first token
    end: int                             # behind its last token, its closing marker and comments on that line
    scope: tuple = ()                    # names of the namespaces around it, '' for an unnamed one
    names: tuple = ()                    # a function's name as defined, in parts; the name of a namespace that begins;
                                         # an alias and what it stands for; every word in front of a brace, where
                                         # that could be another definition
    words: frozenset = frozenset()       # the names that a function holds, also those of the macros it uses
    slot: str = ''                       # symbol of a function whose body is marked
    storage: frozenset = frozenset()     # storage words of a function


class Macros(NamedTuple):
    """What the file itself defines for the preprocessor."""
    names: frozenset = frozenset()
    words: frozenset = frozenset()       # every name that one of them can stand for
    braces: bool = False                 # whether one of them holds a brace


class Compiled(NamedTuple):
    """One function of the compiled file."""
    name: str
    binding: int
    section: int
    value: int


class Change(NamedTuple):
    text: str
    words: int                           # definitions that got the word
    moved: int                           # definitions that stand somewhere else
    unclear: dict                        # reason -> number of compiled functions left alone
    kept: str                            # why the order was left as it is, or ''


# -- names ----------------------------------------------------------------------------------------------
def identifiers(name):
    """(parts, name without its variant) of a mangled name, or None where it holds more than plain names.

    The compiler writes several copies of a constructor or destructor. Their names differ in one digit, so they
    share the second value.
    """
    if not name.startswith('_Z'):
        return ((name,), name) if re.fullmatch(r'[A-Za-z_]\w*', name, re.ASCII) else None
    nested = re.match(r'_ZN[rVK]*', name)
    at, parts = nested.end() if nested else 2, []
    while True:
        length = _LENGTH.match(name, at)
        if length:
            at = length.end()+int(length[0])
            part = name[length.end():at]
            if len(part) != int(length[0]) or part.startswith(UNNAMED):
                return None
        elif nested and parts and re.match(r'(?:C[123]|D[012])E', name[at:]):
            part = CONSTRUCTOR if name[at] == 'C' else DESTRUCTOR
            return (*parts, part), name[:at+1]+'*'+name[at+2:]
        elif name[at:at+2] in _OPERATORS:
            part = 'operator'+_OPERATORS[name[at:at+2]]
            at += 2
        elif nested and parts and name[at:at+1] == 'E':
            return tuple(parts), name
        else:
            return None
        if not nested:
            return None if name[at:at+1] == 'I' else ((part,), name)
        parts.append(part)


class Program:
    """The functions of the original program, by name and by symbol."""

    def __init__(self, image):
        self._names, self._marks, self._parts = {}, {}, None
        for symbol in image.symtab:
            if symbol.kind == FUNCTION and symbol.section and symbol.name:
                self._names.setdefault(symbol.name, []).append(symbol)
                self._marks['%d:%d' % (symbol.table, symbol.index)] = symbol

    def bound(self, names, binding):
        return [s for name in names for s in self._names.get(name, ()) if s.binding == binding]

    def ordinary(self, names):
        return self.bound(names, GLOBAL)

    def namesakes(self, names, compiled):
        """Ordinary functions that share the parts of a name without being among the compiled ones."""
        if self._parts is None:
            self._parts = {}
            for name in self._names:
                known = identifiers(name) if self.ordinary([name]) else None
                if known:
                    self._parts.setdefault(known[0], set()).add(name)
        return self._parts.get(identifiers(names[0])[0], set())-compiled

    def marked(self, slot):
        """The ordinary function that a marker names, in a list of one, else an empty list."""
        symbol = self._marks.get(slot)
        return [symbol] if symbol is not None and symbol.binding == GLOBAL else []


# -- reading a file -------------------------------------------------------------------------------------
def _plain(head, macros):
    """(the parts of a function's name, its storage words), or None unless the whole head is understood."""
    texts = [token.text for token in head]
    found = None if macros.names.intersection(texts) else _HEAD.fullmatch(' '.join(texts)+' ')
    if not found:
        return None
    parts = [part.replace(' ', '') for part in (found['name'] or found['own']).split(' :: ')]
    special = len(parts) > 1 and parts[-1] in (parts[-2], '~'+parts[-2])
    if special != bool(found['own']):            # a constructor or destructor has no type, anything else has one
        return None
    if special:
        parts[-1] = DESTRUCTOR if parts[-1][0] == '~' else CONSTRUCTOR
    else:
        kind = [text for text in found.string[found.end('storage'):found.start('name')].split()
                if text not in ('const', 'volatile')]
        for before, text in zip(kind, kind[1:]):
            if text[0] not in ':*&<>,' and before not in ('::', '<', ',') and not {before, text} <= set(_TYPES):
                return None                      # one of the two can only be a macro
    return tuple(parts), frozenset(found['storage'].split())


def _words(tokens):
    return frozenset(token.text for token in tokens if token.kind == 'id')-lex.KEYWORDS


def _macros(lines):
    """The macros of a file from what stands behind `define` in each such line."""
    try:
        for line in lines:
            lex.pairs(line)
    except lex.LexError:
        raise Unclear('a macro with unbalanced brackets') from None
    tokens = [token for line in lines for token in line[1:]]
    joined = {token.text for token in tokens} & {_JOINED}
    return Macros(frozenset(line[0].text for line in lines), _words(tokens) | joined,
                  any(token.text == '{' for token in tokens))


def _above(tokens, index):
    """Offset where the comments begin that stand right above a token, on lines of their own."""
    start, lines = tokens[index].start, 0
    while index:
        index -= 1
        token = tokens[index]
        if token.kind == 'newline':
            lines += 1
            if lines > 1:
                break
        elif token.kind == 'comment' and lines and not _MARK.fullmatch(token.text):
            before = index-1
            while before >= 0 and tokens[before].kind == 'space':
                before -= 1
            if before >= 0 and tokens[before].kind != 'newline':
                break
            start, lines = token.start, 0
        elif token.kind != 'space':
            break
    return start


def _tail(tokens, index, slot):
    """Offset behind a definition whose last token has this index: its closing marker, comments on the line."""
    end, closed = tokens[index].end, not slot
    for token in tokens[index+1:]:
        if token.kind == 'comment':
            mark = _MARK.fullmatch(token.text)
            if mark and (closed or mark[1] != 'end' or '%s:%s' % mark.groups()[1:] != slot):
                raise Unclear('markers out of order')
            end, closed = token.end, closed or bool(mark)
        elif token.kind != 'space' and (closed or token.kind != 'newline'):
            break
    if not closed:
        raise Unclear('markers out of order')
    return end


def read(text):
    """Everything at namespace scope of a source file, in order. Raises Unclear for text it cannot divide."""
    try:
        tokens = lex.lex(text)
    except lex.LexError:
        raise Unclear('an unterminated comment or literal') from None
    if any(token.kind == 'other' for token in tokens):
        raise Unclear('a character that C++98 does not know')
    if _TRIGRAPH.search(text) or any(token.kind == 'punct' and text[token.start:token.start+2] in _DIGRAPHS
                                     for token in tokens):
        raise Unclear('a digraph or trigraph')
    code, places, found, lines, fresh, index = [], [], [], [], True, 0
    while index < len(tokens):
        token = tokens[index]
        if token.text == '#' and fresh:          # a directive ends with its line
            last = index
            while last+1 < len(tokens) and tokens[last+1].kind != 'newline':
                last += 1
            found.append(Item('barrier', token.start, token.start, tokens[last].end))
            line = [t for t in tokens[index+1:last+1] if t.kind not in ('space', 'comment')]
            if len(line) > 1 and line[0].text == 'define':
                lines.append(line[1:])
            index = last
        elif token.kind == 'newline':
            fresh = True
        elif token.kind not in ('space', 'comment'):
            fresh = False
            code.append(token)
            places.append(index)
        index += 1
    try:
        pairs = lex.pairs(code)
    except lex.LexError:
        raise Unclear('unbalanced brackets') from None
    scope, at, macros = [], 0, _macros(lines)
    while at < len(code):
        text_, after = code[at].text, [t.text for t in code[at+1:at+3]]+['', '']
        if text_ == '}' or text_ == 'namespace' and '{' in after:
            last = at if text_ == '}' else at+1+after.index('{')
            names = (after[0],) if last == at+2 else ()
            if text_ == '}' and not scope:
                raise Unclear('unbalanced brackets')
            if macros.names.intersection(names):
                raise Unclear('a macro that can hide a definition')
            found.append(Item('border', code[at].start, code[at].start, code[last].end, tuple(scope), names))
            scope = scope[:-1] if text_ == '}' else [*scope, *(names or [''])]
            at = last+1
        else:
            item, at = _item(tokens, code, places, pairs, at, tuple(scope), macros)
            found.append(item)
    if scope:
        raise Unclear('unbalanced brackets')
    found.sort(key=lambda item: item.head)
    if any(left.end > right.start for left, right in zip(found, found[1:])):
        raise Unclear('a directive inside a declaration')
    return found


def _outside(code, pairs, first, last):
    """The texts of these tokens without what stands in braces."""
    found = []
    while first <= last:
        found.append(code[first].text)
        first = pairs[first]+1 if code[first].text == '{' else first+1
    return found


def _item(tokens, code, places, pairs, first, scope, macros):
    """(the thing that starts at this token, the index of the token behind it)

    It ends with a semicolon or with the body of a definition. What follows a class is another thing.
    """
    last, value = first, False
    while last < len(code) and code[last].text not in (';', '}') and (value or code[last].text != '{'):
        text = code[last].text
        value = value or text == '=' and code[last-1].text != 'operator'          # braces behind it hold values
        last = pairs[last]+1 if text in ('(', '[', '{') else last+1
    if last == len(code) or code[last].text == '}':
        raise Unclear('a declaration without an end')
    head, body = code[first:last], code[last].text == '{'
    closing = pairs[last] if body else last
    marks = [(index, mark) for index in range(places[first], places[closing]) if tokens[index].kind == 'comment'
             for mark in [_MARK.fullmatch(tokens[index].text)] if mark]
    if marks and (len(marks) > 1 or not body or marks[0][0] > places[last] or marks[0][1][1] != 'recon'):
        raise Unclear('markers out of order')
    slot = '%s:%s' % marks[0][1].groups()[1:] if marks else ''
    plain, words = _plain(head, macros) if body else None, _words(code[first:closing+1])
    texts, outside = [token.text for token in code[first:closing+1]], _outside(code, pairs, first, closing)
    if body and len(head) == 2 and head[0].text == 'extern' and {'{', *macros.names}.intersection(texts[3:]):
        raise Unclear('a linkage block that can hold a definition')
    if plain:
        kind, (names, storage) = 'function', plain
    elif len(head) > 1 and head[0].text == 'namespace' and head[1].kind == 'id' and not body:
        kind, names, storage = 'alias', tuple(token.text for token in head[1:] if token.kind == 'id'), frozenset()
    else:
        front = outside[:outside.index('{')] if '{' in outside else ()
        kind, names, storage = 'barrier', tuple(front) if '(' in front else (), frozenset()
    if macros.names.intersection(texts):
        if kind != 'function' and (names or macros.braces) and macros.names.intersection(outside):
            raise Unclear('a macro that can hide a definition')
        words |= macros.words
    end = _tail(tokens, places[closing], slot) if body else code[closing].end
    return (Item(kind, _above(tokens, places[first]), code[first].start, end, scope, names, words, slot, storage),
            closing+1)


# -- definitions and compiled functions -----------------------------------------------------------------
def _fits(item, parts, aliases):
    """Whether a definition can be the one of a compiled function, by its name alone."""
    if '' in item.scope:
        return False
    if len(item.names) == 1:
        return item.scope+item.names == parts
    full = item.scope+aliases.get(item.names[0], item.names[:1])+item.names[1:]
    return full == parts[-len(full):]


def _word(parts):
    """What stands in front of the body of every definition of a function, however it is written."""
    if parts[-1].removeprefix('operator') in _OPERATORS.values():
        return 'operator'
    return parts[-2] if parts[-1] in (CONSTRUCTOR, DESTRUCTOR) else parts[-1]


def matched(items, functions, program):
    """(definition -> names of its compiled functions, reason -> number of those without one clear definition).

    Functions of one name are told apart by their order: the compiler writes ordinary functions in the order in
    which the file defines them. The markers of the bodies have to agree with that.
    """
    aliases = {item.names[0]: item.names[1:] for item in items if item.kind == 'alias'}
    unread = {name for item in items if item.kind == 'barrier' for name in item.names}
    groups, unclear, found = {}, Counter(), {}
    for function in functions:
        known = identifiers(function.name)
        if known is None or UNNAMED in function.name:
            unclear[NAME] += 1
        else:
            groups.setdefault(known[0], {}).setdefault(known[1], []).append(function)
    defined = [item for item in items if item.kind == 'function' and not item.storage & _ELSEWHERE]
    for parts, variants in groups.items():
        here = [item for item in defined if _fits(item, parts, aliases)]
        compiled = sorted(variants.values(), key=lambda row: min((f.section, f.value) for f in row))
        if len(here) != len(compiled) or _word(parts) in unread:
            unclear[COUNT] += len(compiled)
            continue
        for item, row in zip(here, compiled):
            names = [function.name for function in row]
            ordinary = {'%d:%d' % (s.table, s.index) for s in program.ordinary(names)}
            if item in found or item.slot and ordinary and item.slot not in ordinary:
                unclear[SLOT] += 1
                found[item] = ()
            else:
                found[item] = names
    return {item: names for item, names in found.items() if names}, unclear


# -- the change -----------------------------------------------------------------------------------------
def _meets(item, other):
    """Whether a definition can use a free function or a namespace: by a name that it holds, an operator without one."""
    return len(other.names) == 1 and (other.names[0] in item.words or _JOINED in item.words
                                      or _word(other.names) == 'operator')


def _obstacle(items, order):
    """Why the items cannot take that order, or ''. `order` maps the place of an item to its new one."""
    for old, new in order.items():
        item = items[old]
        for place, other in enumerate(items) if old != new else ():
            if place == old or (old < place) == (new < order.get(place, place)):
                continue
            if other.kind not in ('function', 'border'):
                return BARRIER
            if _meets(item, other) or _meets(other, item):
                return MEANING
    return ''


def _alone(text, item):
    """Whether nothing else stands on the lines of a definition."""
    return not (text[text.rfind('\n', 0, item.start)+1:item.start]+text[item.end:].partition('\n')[0]).strip()


def change(text, functions, program, *, words=True, order=True):
    """The file with both changes, or with one of them. `functions` are the compiled ones of the file as it is."""
    items, compiled = read(text), {function.name for function in functions}
    found, unclear = matched(items, [f for f in functions if f.binding == GLOBAL], program)
    inline, places = set(), {}
    for item in items:
        names = found.get(item, ())
        ordinary = program.marked(item.slot) or program.ordinary(names)
        if ordinary and item.kind == 'function' and not item.storage & _ELSEWHERE:
            places[item] = min((symbol.section, symbol.value) for symbol in ordinary)
        elif not names or item.slot:
            continue                             # a marked body belongs to an ordinary function
        elif program.bound(names, LOCAL):
            unclear[STATIC] += 1
        elif item.storage:
            unclear[STORAGE] += 1
        elif item.names in _FIXED:
            unclear[FIXED] += 1
        elif not program.bound(names, WEAK) and program.namesakes(names, compiled):
            unclear[NAMESAKE] += 1
        elif words:
            inline.add(item)
    moves, kept = {}, ''
    if order:
        for scope in {item.scope for item in places}:
            here = [index for index, item in enumerate(items) if item.scope == scope and item in places]
            moves.update(zip(sorted(here, key=lambda index: places[items[index]]), here))
        kept = (PLACES if len({section for section, _ in places.values()}) > 1 else
                LINE if not all(_alone(text, items[old]) for old, new in moves.items() if old != new) else
                _obstacle(items, moves))
    if kept:
        moves = {}
    source, parts, at = {new: old for old, new in moves.items()}, [], 0
    for index, item in enumerate(items):
        put = items[source.get(index, index)]
        parts += [text[at:item.start], text[put.start:put.head], WORD if put in inline else '', text[put.head:put.end]]
        at = item.end
    return Change(''.join(parts)+text[at:], len(inline), sum(old != new for old, new in moves.items()),
                  dict(unclear), kept)


# -- positions of the rotation ----------------------------------------------------------------------------
def setter(tag, state):
    """A function that leaves the rotation in `state`.

    Code is generated from the last instruction to the first. The store of a
    constant, with all six registers holding values, finds no spare register,
    which puts the rotation back to its beginning. Each test of a parameter
    then takes one register.
    """
    if state not in range(STATES):
        raise ValueError('no such state')
    guards, values = ['turn_a%d' % i for i in range(state)], ['turn_'+name for name in 'uvwxyz']
    return 'extern "C" void turn_state_%s(%s) { %s { int %s; *(int*)8192 = 5; %s } }' % (
        tag, ', '.join('int '+name for name in guards+[value+'p' for value in values]),
        ' '.join('if (%s)' % name for name in guards),
        ', '.join('%s = %sp + %d' % (value, value, 3+2*i) for i, value in enumerate(values)),
        ' '.join('*(int*)%d = %s;' % (8196+4*i, value) for i, value in enumerate(values)))


def positioned(text, slots, state):
    """The file with a function in front of each of these marked bodies that puts the rotation into `state`.

    It shows whether a body is right behind other code. It is never a version of the file that anyone keeps.
    """
    parts, at = [], 0
    for item in read(text):
        if item.slot in slots:                   # on the line of the definition: every line keeps its number
            parts += [text[at:item.head], setter(item.slot.replace(':', '_'), state), ' ']
            at = item.head
    return ''.join(parts)+text[at:]


_DIAGNOSTIC = re.compile(r'\b(?:BF_ASSERT\w*|assert|Debug|DebugType\w*|__LINE__|__FILE__)\b'
                         r'|\bline[ \t]+[0-9]+\b|(?m:^[ \t]*#[ \t]*line\b)')


def same(before, after):
    """Whether two files differ in nothing but the word on unmarked functions and the places of plain definitions.

    A definition has another place only between the same other things around it.
    """
    def parts(text):
        at, rest, functions, others = 0, [], Counter(), 0
        # Preserve the enclosing definition as well as each diagnostic's line number.
        # Identical assertion text in two functions must not mask a swap. Local macros
        # can hide an assertion or __LINE__ even in a body with no visible marker.
        anchors, line = [], 1
        for item in read(text):
            plain = item.kind == 'function'
            line += text.count('\n', at, item.start)
            if (_DIAGNOSTIC.search(text[item.start:item.end])
                    or any(_DIAGNOSTIC.fullmatch(word) for word in item.words)):
                anchors.append((line, item.scope, item.slot, text[item.start:item.end]))
            line += text.count('\n', item.start, item.end)
            others += not plain and item.kind != 'border'
            rest.append((text[at:item.start], item.scope, '' if plain else text[item.start:item.end]))
            if plain:
                functions[others, item.scope, text[item.start:item.head], text[item.head:item.end], item.slot,
                          item.storage] += 1
            at = item.end
        return (rest, text[at:], anchors), functions

    try:
        (left, old), (right, new) = parts(before), parts(after)
    except Unclear:
        return False
    for place in list((new-old).elements()):
        *where, code, slot, storage = place
        if slot or storage != {'inline'} or not code.startswith(WORD):
            return False
        new[place] -= 1
        new[*where, code.removeprefix(WORD), slot, frozenset()] += 1
    return left == right and old == +new
