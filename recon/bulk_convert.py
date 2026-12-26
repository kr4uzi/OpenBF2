"""Mechanical C++17 to C++98 conversion of the reference. Text rules only, never a match claim.

Every rule works on masked text: literals become placeholders and comments become
blank lines, so line numbers survive and no rule can edit a string. The output is a
candidate for the compiler and the function judge, which decide what it is worth.
"""
from pathlib import Path
import re

from .util import file_hash


MASK = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'', re.S)
_NAME = r'(?<!->)(?<![\w.:])'
_BINARY = dict(mul='*', add='+', sub='-', div='/', greater='>', quietGreater='>', less='<', quietLess='<',
               greaterEqual='>=', lessEqual='<=')
_UNARY = dict(
    dict.fromkeys(('wide', 'wideExact', 'wideQuiet', 'engineRegister', 'cosineOperand', 'sineOperand'), '(%s)'),
    store='((float)(%s))', storeDouble='((double)(%s))', toIntTruncate='((int)(%s))',
    toInt64Truncate='((long long)(%s))', lowWord='((int)(%s))', lowUInt32='((unsigned int)(%s))',
    lowShort='((short)(%s))', abs='fabsf(%s)', rootFloat='sqrtf(%s)', rootDouble='sqrt(%s)',
    squareRoot='sqrtf(%s)', isNaN='((%s)!=(%s))', notLess='(!(%s))', sinValue='sinf(%s)', cosValue='cosf(%s)',
    libLogStoredFloat='logf(%s)')
_UNARY.update({f'lib{n}f{s}': n.lower()+'f(%s)' for n in ('Sin', 'Cos', 'Acos', 'Asin', 'Atan', 'Tan', 'Log', 'Log10')
               for s in ('', 'Stored')})
_UNARY.update({f'lib{n}{s}': n.lower()+'(%s)' for n in ('Acos', 'Log') for s in ('', 'Stored')})
_PAIR = dict(libPowf='powf', libPowfStored='powf', libAtan2f='atan2f', libAtan2fStored='atan2f')
_CALL = re.compile(r'(?<![\w.>])(?:(?:::)?bf2x87::)(\w+)(\s*<[\w: ]+>)?\s*\(')
_VECTORS = dict(Vec2='xy', Vec3='xyz', Vec4='xyzw')
_GLOBAL = ('wcschr', 'feraiseexcept', 'copysign', 'nextafter', 'isnan', 'snprintf', 'vsnprintf', 'strtof',
           'llabs', 'lround', 'lroundf')
_ENUM = re.compile(r'\benum\s+(?:class\s+|struct\s+)?(\w+)\s*(?::\s*[\w: ]+?)?\s*(\{[^{}]*\})\s*;')


def close(text, start, left='(', right=')'):
    """Index of the bracket closing the one at start, or -1."""
    depth = 0
    for n in range(start, len(text)):
        if text[n] == left:
            depth += 1
        elif text[n] == right:
            depth -= 1
            if not depth:
                return n
    return -1


def split(text):
    """Arguments separated by commas outside every bracket."""
    result, depth, start = [], 0, 0
    for n, c in enumerate(text):
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        elif c == ',' and not depth:
            result.append(text[start:n])
            start = n+1
    return result+[text[start:]]


def _assertions(text):
    while match := re.search(r'\bstatic_assert\s*\(', text):
        end = close(text, match.end()-1)
        stop = text.index(';', end)+1 if end > 0 and ';' in text[end:] else match.end()
        text = text[:match.start()]+'\n'*text.count('\n', match.start(), stop)+text[stop:]
    return text


def _enums(text, defined):
    text = re.sub(r'\benum\s+(?:class|struct)\b', 'enum', text)
    text = re.sub(r'\benum\s+(\w+)\s*:\s*[\w: ]+?\s*\{', r'enum \1 {', text)
    text = re.sub(r'\benum\s*:\s*[\w: ]+?\s*\{', 'enum {', text)

    def forward(m):
        # An opaque declaration needs its definition in this language version.
        name = m[1]
        if name in defined:
            return f'\n#include "enumfwd/{name}.h"\n'
        return f'\n#ifndef ENUMFWD_{name}\n#define ENUMFWD_{name}\nenum {name} {{}};\n#endif\n'
    return re.sub(r'\benum\s+(\w+)\s*:\s*[\w: ]+?\s*;', forward, text)


def _keywords(text):
    text = re.sub(r'\[\[[\w:, ()]*\]\]', '', text)
    text = re.sub(r'\bstd::nullptr_t\b|\bnullptr_t\b', 'int', text)
    text = re.sub(r'\bnullptr\b', '0', text)
    text = re.sub(r'\bnoexcept\s*(\(\s*(?:true|false)?\s*\))?', '', text)
    for _ in range(2):
        text = re.sub(r'(?<=[\w)])(\s+)(?:override|final)\b(?=\s*(?:[;{=:]|override|final|$))', r'\1', text)
    text = re.sub(r'=\s*default\s*;', '{}', text)
    text = re.sub(r'=\s*delete\s*;', ';', text)
    text = re.sub(r'\bstatic\s+constexpr\b', 'static const', text)
    text = re.sub(r'\bconstexpr\b(?=[^;={]*\()', 'inline', text)
    text = re.sub(r'\bconstexpr\b', 'const', text)
    text = re.sub(r'\bthread_local\b', '__thread', text)
    text = re.sub(r'\bexplicit\s+(?=operator)', '', text)
    text = re.sub(r'\bstd::(u?int(?:_least|_fast)?(?:8|16|32|64)_t|u?intptr_t)\b', r'\1', text)
    text = re.sub(r'\bstd::(?:move|forward<[^<>]*>)\s*\(', '(', text)
    text = re.sub(r'\bstd::('+'|'.join(_GLOBAL)+r')\b', r'\1', text)
    text = re.sub(r'\bstd::isfinite\b', 'finite', text)
    # This compiler converts a data pointer to a function pointer only in a C cast.
    while m := re.search(r'\breinterpret_cast\s*<\s*(\w*(?:Fn|Func|Function|Proc))\s*>\s*\(', text):
        end = close(text, m.end()-1)
        if end < 0:
            break
        text = text[:m.start()]+f'(({m[1]})({text[m.end():end]}))'+text[end+1:]
    return re.sub(r'\busing\s+(\w+)\s*=\s*([^;(]+);', r'typedef \2 \1;', text)


def _closers(text):
    """Separate nested template closers, leaving shifts alone."""
    n = 0
    while (n := text.find('>>', n)) >= 0:
        i, depth, outer = n-1, 0, False
        while i >= 0 and (text[i].isalnum() or text[i] in '_:<>,* &\n[]()'):
            if text[i] == '>':
                depth += 1
            elif text[i] == '<':
                if depth:
                    depth -= 1
                elif outer:
                    break
                else:
                    outer = True
            i -= 1
        if outer and i >= 0 and text[i] == '<':
            text = text[:n]+'> >'+text[n+2:]
        n += 2
    return text


def _ranges(text):
    for n, m in enumerate(list(re.finditer(r'\bfor\s*\(', text))[::-1]):
        end = close(text, m.end()-1)
        head = text[m.end():end]
        colon = re.search(r'(?<!:):(?!:)', head)
        if end < 0 or ';' in head or not colon:
            continue
        declaration, values = head[:colon.start()].strip(), head[colon.end():].strip()
        tag = f'r{n}_{m.start() % 9973}'
        if '{' in values:
            continue
        declaration = re.sub(r'\bauto\b', f'__typeof__(*i{tag})', declaration)
        text = (text[:m.start()]+f'for (__typeof__(({values}).begin()) i{tag}=({values}).begin(), '
                f'e{tag}=({values}).end(); i{tag}!=e{tag}; ++i{tag}) if (bool f{tag}=false) {{}} else '
                f'for ({declaration}=*i{tag}; !f{tag}; f{tag}=true)'+text[end+1:])
    return text


def _arithmetic(text):
    """Lower the portable x87 adapters to the plain float expressions they stand for."""
    text = re.sub(r'(?:::)?(?:\bbf2x87::)?\bAI(?:Interface|Extended)Return\s*<([^<>]*)>', r'\1', text)
    text = re.sub(r'\btemplate\s*<class Stored>\s*#if.*?#endif', '', text, flags=re.S)
    # Some namespaces pass the adapter names on to their users.
    open_ = re.search(r'using\s+namespace\s+(?:::)?(?:\w+::)*(?:bf2x87|\w+_arithmetic)\b', text)
    if 'bf2x87' not in text and not open_:
        return text
    text, local = re.subn(r'const auto root\s*=\s*\[\]\(Real value\)\s*\{.*?\};', '', text, flags=re.S)
    if open_:
        text = re.sub(r'using\s+namespace\s+(?:::)?bf2x87\s*;', '', text)
        names = '|'.join(sorted([*_BINARY, *_UNARY, *_PAIR], key=len, reverse=True))
        text = re.sub(_NAME+r'('+names+r')(?=\s*\()', r'bf2x87::\1', text)
        text = re.sub(_NAME+r'Real\b', 'float', text)
        if local:
            text = re.sub(_NAME+r'root\s*\(', 'sqrtf(', text)
    for name in set(re.findall(r'using\s+(?:::)?bf2x87::(\w+)\s*;', text)):
        text = re.sub(r'using\s+(?:::)?bf2x87::'+name+r'\s*;', '', text)
        text = re.sub(_NAME+name+(r'\b' if name == 'Real' else r'(?=\s*\()'), 'bf2x87::'+name, text)
    text = re.sub(r'(?:::)?\bbf2x87::(?:Real|Operand|EngineValue)\b(?!\s*\()', 'float', text)
    text = re.sub(r'(?:::)?\bbf2x87::(?:Real|EngineValue)\s*\(', 'float(', text)
    start = 0
    while m := _CALL.search(text, start):
        end = close(text, m.end()-1)
        if end < 0:
            break
        args, name = [a.strip() for a in split(text[m.end():end])], m[1]
        if name in _BINARY and len(args) == 2:
            value = f'(({args[0]}){_BINARY[name]}({args[1]}))'
        elif name in _UNARY and len(args) == 1:
            value = _UNARY[name].replace('%s', args[0])
        elif name in _PAIR and len(args) == 2:
            value = f'{_PAIR[name]}({args[0]},{args[1]})'
        else:
            start = m.end()
            continue
        text = text[:m.start()]+value+text[end+1:]
        start = m.start()
    return text


def _members(text):
    """Drop default member initialisers directly inside a class body."""
    out, stack, start, n = [], [], 0, 0
    while n < len(text):
        c = text[n]
        if c == '{':
            head = text[start:n]
            if stack and stack[-1] and re.fullmatch(r'\s*(?:(?!\b(?:static|typedef|enum|class|struct|union|return|operator'
                                                    r'|namespace)\b)[^(){};=])*\s*=?\s*', head) and re.search(r'\w\s+[*&]*\s*\w+(?:\[\w+\])?\s*=?\s*$', head):
                end = close(text, n, '{', '}')
                after = re.compile(r'\s*;').match(text, end+1) if end > 0 else None
                if after:
                    text = text[:start]+re.sub(r'\s*=?\s*$', '', head)+'\n'*text.count('\n', n, after.end())+';'+text[after.end():]
                    n = start
                    continue
            stack.append(bool(re.search(r'\b(?:class|struct|union)\b(?![^{]*\benum\b)[^()=]*$', head)))
            start = n+1
        elif c == '}':
            if stack:
                stack.pop()
            start = n+1
        elif c == ';':
            head = text[start:n]
            if stack and stack[-1] and '(' not in head.split('=')[0] and '=' in head and not re.search(
                    r'\b(?:static|typedef|enum|operator|using|template)\b', head):
                kept = head.split('=')[0].rstrip()
                text = text[:start]+kept+'\n'*head[len(kept):].count('\n')+text[n:]
                n = start+len(kept)+head[len(kept):].count('\n')
            start = n+1
        elif c == ':' and text[n-1:n] != ':' and text[n+1:n+2] != ':' and re.search(
                r'\b(?:public|private|protected)\s*$', text[start:n]):
            start = n+1
        elif c == '#' and text[text.rfind('\n', 0, n)+1:n].strip() == '':
            while (end := text.find('\n', n)) > 0 and text[end-1] == '\\':
                n = end+1
            n = end if end > 0 else len(text)
            start = n
            continue
        n += 1
    return text


def _braces(text):
    text = re.sub(r'\b([A-Z]\w+)\s+(\w+)\s*\{(?=[^{};]*\}\s*;)', r'\1 \2={', text)
    head = re.compile(r'(?m)^[ \t]*(?:(?:inline|static|virtual|const)\s+)*((?:\w+::)*[A-Z]\w*)\s+[\w:~]+\s*'
                      r'\([^;{}]*\)\s*(?:const\s*)?\{')
    functions = [(m.start(), m[1]) for m in head.finditer(text)]
    for m in list(re.finditer(r'\breturn\s*\{', text))[::-1]:
        end = close(text, m.end()-1, '{', '}')
        owners = [name for start, name in functions if start < m.start()]
        if not owners or end < 0:
            continue
        name, values = owners[-1], text[m.end():end]
        if name.rpartition('::')[2] in _VECTORS or not values.strip():
            text = text[:m.start()]+f'return {name}({values})'+text[end+1:]
        else:
            stop = text.find(';', end)
            text = text[:m.start()]+f'{{ {name} ret_={{{values}}}; return ret_; }}'+text[stop+1:]
    # Three or more values assigned to an existing object name a vector here.
    text = re.sub(r'(?<![\w>])([a-z]\w*)\s*=\s*\{([^{};]*,[^{};]*,[^{};]*)\}\s*;',
                  lambda m: f'{m[1]}=Vec3({m[2]});' if len(split(m[2])) == 3 and re.search(
                      r'[;{})]\s*(?:else\s*)?$', text[:m.start()]) else m[0], text)
    text = re.sub(r'(?<=[:,]) (\w+)\{\}', r' \1()', text)
    return re.sub(r'(?<=[:,]) (m_\w+)\{([^{};]*)\}', r' \1(\2)', text)


def _vectors(text):
    """The original vectors live directly in dice::hfe and have constructors."""
    while m := re.search(r'\bnamespace\s+Math\s*\{', text):
        end = close(text, m.end()-1, '{', '}')
        if end < 0:
            break
        text = text[:m.start()]+text[m.end():end]+text[end+1:]
    text = re.sub(r'\busing\s+namespace\s+(?:\w+::)*Math\s*;', '', text)
    text = re.sub(r'\busing\s+(?:\w+::)*Math::\w+\s*;', '', text)
    text = re.sub(r'\bnamespace\s+\w+\s*=\s*(?:\w+::)*Math\s*;', '', text)
    text = re.sub(r'(?<!\w)Math::(?=\w)', '', text)
    for name, fields in _VECTORS.items():
        zero = ', '.join(f'{f}(0)' for f in fields)
        args = ', '.join(f'float {f}_' for f in fields)
        values = ', '.join(f'{f}({f}_)' for f in fields)
        if not re.search(r'struct\s+'+name+r'\s*\{[^}]*?\b'+name+r'\s*\(', text):
            text = re.sub(r'(struct\s+'+name+r'\s*\{\s*float\s+x[^;]*;)',
                          lambda m: f'{m[1]} {name}() : {zero} {{}} {name}({args}) : {values} {{}}', text)
        text = re.sub(r'\b('+name+r'\s+\w+)\s*=\s*\{([^{};]*)\}(\s*[;,])',
                      lambda m: m[1]+(f'({m[2]})' if m[2].strip() else '')+m[3], text)
        text = re.sub(r'\b'+name+r'\s*\{([^{};]*)\}(?!\s*;\s*$)',
                      lambda m: f'{name}({m[1]})' if '\n' not in m[1] and ' x' not in m[1][:9] else m[0], text)
    return text


def _deduced(text):
    def named(m):
        qualifier, sign, name, value = m[1], m[3], m[4], m[5]
        kind = f'__typeof__({value.strip()})'
        if '*' in sign:
            return f'{"" if qualifier.strip() == "const" else qualifier}{kind} {name} = {value};'
        return f'{qualifier}{kind} {"&" if "&" in sign else ""}{name} = {value};'
    return re.sub(r'\b((?:static\s+|const\s+)*)auto\b\s*(const\s*)?([&*]*)\s*(?:const\s+)?(\w+)\s*=\s*([^;{}\[]'
                  r'[^;{}]*);', named, text)


def convert(text, enums=frozenset()):
    literals = []

    def mask(m):
        if m[0].startswith('/'):
            return ' '+'\n'*m[0].count('\n')
        literals.append(m[0])
        return f'\x01{len(literals)-1}\x02'

    text = MASK.sub(mask, text.lstrip('\ufeff'))
    for rule in (_assertions, _keywords, lambda t: _enums(t, enums), _closers, _members, _ranges, _arithmetic,
                 _braces, _vectors, _deduced):
        text = rule(text)
    return re.sub(r'\x01(\d+)\x02', lambda m: literals[int(m[1])], text)


def definitions(files):
    """Named enumerations and the file that defines each one."""
    result = {}
    for name in sorted(files):
        if name.endswith('.h'):
            text = re.sub(r'//[^\n]*|/\*.*?\*/', '', files[name], flags=re.S)
            for m in _ENUM.finditer(text):
                result.setdefault(m[1], (name, m[2]))
    return result


def _guard(text, names):
    """An enumeration can also arrive through its forwarding header."""
    for name in names:
        m = re.search(r'\benum\s+'+name+r'\s*\{[^{}]*\}\s*;', text)
        if m:
            text = (text[:m.start()]+f'\n#ifndef ENUMDEF_{name}\n#define ENUMDEF_{name}\n'+m[0]+'\n#endif\n'
                    + text[m.end():])
    return text


def _one(item):
    name, text, enums, local = item
    if name.startswith('External/') and not name.endswith('.cpp') or name.endswith('.c'):
        return name, text
    return name, _guard(convert(text, enums), local)


_IDENTIFIER = re.compile(r'^([ \t]*)const(\s+unsigned\s+int\s+(\w+))\s*=\s*(?:0[xX][0-9a-fA-F]+|\d+)[uU]?\s*;', re.M)


def declare(text, objects):
    """Declare identifiers which the original reads from global objects instead of building them in."""
    return _IDENTIFIER.sub(lambda m: f'{m[1]}extern const{m[2]};' if m[3] in objects else m[0], text)


def tree(files, map_=map, objects=frozenset()):
    """Convert {relative name: text}. C and vendored headers pass through unchanged.

    objects: names of global word-sized constants in the original program.
    """
    enums = definitions(files)
    local = {}
    for name, (owner, _) in enums.items():
        local.setdefault(owner, []).append(name)
    names = frozenset(enums)
    result = dict(map_(_one, [(name, files[name], names, local.get(name, ())) for name in sorted(files)]))
    for name in result:
        if name.endswith('.h') and not name.startswith('External/'):
            result[name] = declare(result[name], objects)
    for name, (_, body) in enums.items():
        result['enumfwd/'+name+'.h'] = (f'#ifndef ENUMDEF_{name}\n#define ENUMDEF_{name}\n'
                                        f'enum {name} {_vectors(body)};\n#endif\n')
    return result


def _version():
    folder = Path(__file__).with_name('bulk_include')
    return [file_hash(__file__)]+[[p.relative_to(folder).as_posix(), file_hash(p)]
                                  for p in sorted(folder.rglob('*')) if p.is_file()]


# Taken when the rules are loaded. A running process must not label its output with rules edited later.
_LOADED = _version()


def version():
    """Content identity of the loaded rules and the support headers."""
    return _LOADED
