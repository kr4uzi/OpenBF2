"""Rewrite one reviewed ia32 dispatch adapter in a disposable source map.

The caller supplies a validated primary interface, including the reviewed
return types. This step checks the use of one slot. It cannot infer the
receiver's class from an erased pointer or establish ABI equivalence.
"""
from hashlib import sha256
import re

from .comparison import style
from .config import ReconError
from .source import masked
from .type_signatures import qualified


_SITE = {'path', 'sha256', 'function', 'helper', 'receiver', 'index', 'method', 'symbol'}
_ID = r'[a-zA-Z_][a-zA-Z_0-9]*'
_TYPE = re.compile(rf'(?:const )?(?:(?:signed |unsigned )?(?:int|char|short|long)|'
                   rf'{_ID}(?:::{_ID})*)(?: const)?(?:\s*[*&])?')
_TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|\w+|::|\S', re.S)


def _require(ok, reason):
    if not ok:
        raise ValueError('virtual call: '+reason)


def _slot(interface, site):
    _require(isinstance(site, dict) and set(site)-{'range'} == _SITE and
             all(isinstance(site[k], str) for k in _SITE-{'index', 'helper'}), 'invalid call review')
    helper = site['helper']
    _require((helper is None or isinstance(helper, str) and re.fullmatch(_ID, helper))
             and all(re.fullmatch(_ID, site[k]) for k in ('function', 'receiver', 'method'))
             and re.fullmatch(r'[1-9][0-9]*:[1-9][0-9]*', site['symbol']), 'invalid name or symbol')
    _require(isinstance(interface, dict) and isinstance(interface.get('slots'), list)
             and interface.get('subobject_offset', 0) == 0,
             'missing validated interface')
    table = interface.get('table')
    _require(isinstance(table, str) and table.startswith('_ZTV') and
             qualified(table) == interface.get('owner'), 'table and receiver type disagree')
    index = site['index']
    _require(type(index) is int and 0 <= index < len(interface['slots']), 'invalid primary slot')
    slot = interface['slots'][index]
    _require(isinstance(slot, dict) and type(slot.get('index')) is int and
             all(slot.get(k) == site[k] for k in ('index', 'method', 'symbol')) and
             slot.get('state', 'resolved') == 'resolved' and not slot.get('destructor') and
             slot.get('owner', interface['owner']) == interface['owner'] and
             slot.get('subobject_offset', 0) == 0 and slot.get('byte_offset', 4*index) == 4*index and
             not slot.get('aliases') and 'this_adjustment' not in slot,
             'unresolved or inconsistent primary slot')
    _require(not any(i != index and isinstance(row, dict) and
                     any(row.get(k) == site[k] for k in ('symbol', 'method', 'index'))
                     for i, row in enumerate(interface['slots'])), 'ambiguous virtual method')
    _require(type(slot.get('const')) is bool and isinstance(slot.get('parameters'), str) and
             isinstance(slot.get('return_type'), str) and _TYPE.fullmatch(slot['return_type']),
             'missing or unsupported signature')
    return slot


def _scope(text, site):
    """An optional one-based inclusive line range must stand alone at file scope."""
    try:
        style(text, header=True)
    except ReconError as error:
        raise ValueError('virtual call: '+str(error)) from error
    if 'range' not in site:
        return 0, len(text)
    lines = text.splitlines(keepends=True)
    span = site['range']
    _require(isinstance(span, list) and len(span) == 2 and all(type(n) is int for n in span)
             and 1 <= span[0] <= span[1] <= len(lines), 'invalid source range')
    start = sum(map(len, lines[:span[0]-1]))
    end = sum(map(len, lines[:span[1]]))
    code = masked(text)
    _require(code[start:end] == masked(text[start:end]), 'range crosses comment or literal')
    # Quoted include names are blanked by masked(). Allow only literal includes
    # in the surrounding source, rejecting conditionals and macro definitions.
    includes = r'(?m)^[ \t]*#[ \t]*include[ \t]+(?:<[\w./-]+>)?[ \t\r]*$'
    head = re.sub(includes, '', code[:start])
    outside = head+'\n'+re.sub(includes, '', code[end:])
    _require(not re.search(r'#|<:|:>', outside), 'unsupported preprocessing or digraph')
    _require(not any(name and re.search(rf"\b{name}\b", outside)
                     for name in (site['function'], site['helper'])),
             'ambiguous helper or caller outside range')
    _require((not head.strip() or head.rstrip().endswith((';', '}'))) and
             all(head.count(a) == head.count(b) for a, b in ('{}', '()', '[]')),
             'adapter must start at file scope')
    return start, end


class _Adapter:
    """Recognize a single forwarding function and optional helper, retaining source offsets."""

    def __init__(self, text):
        # Only leading includes are allowed. Do not interpret conditional code,
        # macro bodies or literal text as a helper, typedef or expression.
        prefix = re.match(r'(?:\s*#\s*include[ \t]+(?:"[\w./-]+"|<[\w./-]+>)[ \t]*\r?\n)*', text)
        self.tokens = [m for m in _TOKEN.finditer(text, prefix.end())
                       if not m[0].startswith(('//', '/*'))]
        self.pos = 0

    def accept(self, word):
        if self.pos < len(self.tokens) and self.tokens[self.pos][0] == word:
            self.pos += 1
            return True
        return False

    def expect(self, spelling):
        for token in _TOKEN.findall(spelling):
            _require(self.accept(token), 'expected '+token+' in reviewed adapter')

    def name(self):
        _require(self.pos < len(self.tokens) and re.fullmatch(_ID, self.tokens[self.pos][0]),
                 'expected simple identifier')
        self.pos += 1
        return self.tokens[self.pos-1][0]

    def helper(self, name, const):
        self.expect('template <')
        _require(self.accept('class') or self.accept('typename'), 'expected helper template')
        fn = self.name()
        self.expect('>')
        self.accept('inline')
        self.expect(f'{fn} {name} ( '+('const ' if const else '')+'void *')
        obj = self.name()
        self.expect(', unsigned int')
        ordinal = self.name()
        ptr = '* const *' if const else '**'
        self.expect(f') {{ return (*static_cast<{fn}{ptr}>({obj}))[{ordinal}]; }}')

    def wrapper(self, owner, slot, site):
        receiver = site['receiver']
        this = ('const ' if slot['const'] else '')+owner+'*'
        result = slot['return_type']
        params = [p.strip() for p in slot['parameters'].split(',')] if slot['parameters'] else []
        self.accept('inline')
        self.expect(f"{result} {site['function']} ({this} {receiver}")
        args = []
        for param in params:
            _require(_TYPE.fullmatch(param) and param != 'void', 'unsupported parameter type')
            self.expect(', '+param)
            args.append(self.name())
        _require(len(set([receiver, *args])) == 1+len(args), 'duplicate parameter')
        self.expect(') {')
        typedef = self.pos
        self.expect('typedef '+result+' (*')
        alias = self.name()
        self.expect(') ('+', '.join([this, *params])+');')
        if site['helper'] is None:
            # Only a local alias derived directly from the typed receiver is
            # admissible. An existing void pointer supplies no class evidence.
            self.expect('const void*' if slot['const'] else 'void*')
            local = self.name()
            _require(local not in (alias, receiver, *args), 'ambiguous receiver alias')
            self.expect(f'= {receiver};')
            ptr = '* const *' if slot['const'] else '**'
            lookup = f"(*static_cast<{alias}{ptr}>({local}))[{site['index']}]"
        else:
            lookup = f"{site['helper']}<{alias}>({receiver}, {site['index']})"
        declaration = self.tokens[typedef].start(), self.tokens[self.pos-1].end()
        if result != 'void':
            self.expect('return')
        first = self.pos
        self.expect(lookup)
        self.expect('(' + ', '.join([receiver, *args]) + ')')
        start, end = self.tokens[first].start(), self.tokens[self.pos-1].end()
        self.expect(';}')
        _require(self.pos == len(self.tokens), 'ambiguous adapter or extra source')
        return declaration, start, end, f"{receiver}->{slot['method']}({', '.join(args)})"


def migrate(sources, interface, site):
    """Return a new source map and review record. Never write or publish a file."""
    slot = _slot(interface, site)
    path = site['path']
    _require(all(re.fullmatch(r'[\w-][\w.-]*', p) for p in path.split('/')) and
             isinstance(sources, dict) and isinstance(sources.get(path), str), 'missing or unsafe source')
    text = sources[path]
    _require(sha256(text.encode()).hexdigest() == site['sha256'], 'stale source digest')
    base, limit = _scope(text, site)
    adapter = _Adapter(text[base:limit])
    if site['helper'] is not None:
        adapter.helper(site['helper'], slot['const'])
    declaration, start, end, after = adapter.wrapper(interface['owner'], slot, site)
    start, end = base+start, base+end
    left, right = (base+n for n in declaration)
    before = text[start:end]
    _require('/' not in before and '/' not in text[left:right], 'call or declaration contains comments')
    # The complete body was checked above. The local declarations have no other uses.
    line = text.rfind('\n', 0, left)+1
    newline = text.find('\n', right)
    if newline >= 0 and not text[line:left].strip() and not text[right:newline].strip():
        left, right = line, newline+1
    elif text[right:right+1] == ' ':
        right += 1
    revised = sources.copy()
    revised[path] = text[:left]+text[right:start]+after+text[end:]
    report = dict(site, owner=interface['owner'], table=interface['table'],
                  line=text.count('\n', 0, start)+1, before=before, after=after,
                  updated_sha256=sha256(revised[path].encode()).hexdigest())
    return revised, report
