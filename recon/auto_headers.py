"""Propose a production header overlay from one compared owner, entirely in memory.

The caller verifies the queue receipt before selection. It must reject conflicts,
rebuild all consumers of changed files and check the complete match and existing
facts before publishing anything. A reuse decision is also subject to that build.
"""
from itertools import groupby
import re

from . import comparison, source
from .config import ReconError


_ID = r'[A-Za-z_][a-zA-Z_0-9]*'
_PATH = re.compile(r'src/(?:[A-Za-z_0-9][A-Za-z_0-9.-]*/)*[A-Za-z_0-9][A-Za-z_0-9.-]*\.h')
_GUARD = re.compile(r'\s*#ifndef +('+_ID+r') *\n#define +\1 *\n(.*)\n#endif\s*', re.S)
_CLIENT = re.compile(r'#if +(?:\(defined\(__APPLE__\) *\|\| *defined\(BF2_LINUX_CLIENT\)\) *&& *)?!DEDICATED')
_CONSTANT = re.compile(r'(extern )?const (unsigned int|int|bool) ('+_ID+r')'
                       r'(?: *= *(true|false|(?:0[xX][0-9a-fA-F]{1,8}|0|[1-9][0-9]{0,9})[uU]?))?;')
_UNSUPPORTED = re.compile(r'\b(?:auto|nullptr|constexpr|decltype|alignas|alignof|noexcept|thread_local|'
                          r'static_assert|__typeof__|__extension__|__asm|typeof)\b|\busing\s+\w+\s*=|'
                          r'\)\s*(?:override|final|=\s*(?:default|delete))\b|'
                          r'\benum\s+(?:(?:class|struct)\b|\w+\s*:)')


def _require(ok, reason):
    if not ok:
        raise ReconError(reason)


def _clean(data):
    _require(isinstance(data, bytes) and 0 < len(data) <= 256*1024, 'missing or oversized header')
    text = data.decode('utf-8').replace('\r\n', '\n')
    _require(not re.search(r"[\x00-\x08\x0b-\x1f]|\\[ \t]*\n|\?\?[=/(')<!>-]|/\* (?:recon|end):", text),
             'unsupported control character, splice or marker')
    # Keep whitespace between tokens even for comments within a declaration.
    def strip(m):
        return ' ' + '\n'*m[0].count('\n') if m[0].startswith('/') else m[0]
    text = source.MASK.sub(strip, text)
    text = '\n'.join(line.rstrip() for line in text.splitlines()).strip()+'\n'
    return re.sub(r'\n{3,}', '\n\n', text)


def _reduce(text, dedicated, reuse):
    """Reduce only demonstrably inactive, declaration-only client groups."""
    if dedicated:
        def inactive(m):
            if not _CLIENT.fullmatch(m[1]):
                return m[0]
            declarations = m[2].strip().splitlines()
            _require(declarations and all(re.fullmatch(
                r'[\w:*& \t]+\([\w:,*&. \t]*\);', line.strip()) for line in declarations),
                'unsupported inactive client block')
            return ''
        text = re.sub(r'^(#if [^\n]*)\n([^#]*?)^#endif\n', inactive, text, flags=re.M)
    if reuse and (guard := _GUARD.fullmatch(text)):
        # A second guard around just a declaration can be ignored for the
        # equality check. Neither input's guards are changed on disk.
        body = re.sub(r'^#ifndef ('+_ID+r')\n#define \1\n'
                      r'(\s*(?:class|struct) '+_ID+r'\s*\{[^{}#]*\};\s*)^#endif\n',
                      r'\2', guard[2], flags=re.M)
        text = text[:guard.start(2)]+body+text[guard.end(2):]
    return re.sub(r'\n{3,}', '\n\n', text)


def _includes(path, text, available, dependencies):
    for line in text.splitlines():
        if not re.match(r'^\s*#\s*include\b', line):
            continue
        match = re.fullmatch(r'\s*#\s*include\s+(?:"([^"]+)"|<([^>]+)>)', line)
        _require(match, 'malformed include')
        name = match[1] or match[2]
        _require(re.fullmatch(r'[a-zA-Z_0-9./-]+', name)
                 and not {'', '.'}.intersection(name.split('/')), 'unsafe include path')
        folder = path.split('/')[:-1] if match[1] else ['src']
        for part in name.split('/'):
            if part == '..':
                _require(len(folder) > 1, 'include escapes source root')
                folder.pop()
            else:
                folder.append(part)
        relative = '/'.join(folder)
        resolved = relative if relative in available else 'src/'+name
        if match[1] or resolved in available:
            _require(resolved in dependencies, 'include outside compared header dependencies')


def _prepare(path, data, available, dependencies, *, dedicated, reuse):
    text = _reduce(_clean(data), dedicated, reuse)
    comparison.style(text, header=True)
    code = source.masked(text)
    _require(not _UNSUPPORTED.search(code), 'unsupported C++98 declaration')
    _require(code.strip(), 'empty header')
    stack = []
    close = {'(': ')', '{': '}', '[': ']'}
    for token in re.findall(r'[{}()\[\]]', code):
        if token in close:
            stack.append(close[token])
        else:
            _require(stack and stack.pop() == token, 'unbalanced header')
    _require(not stack, 'unbalanced header')
    _includes(path, text, available, dependencies)
    return text


def _constants(text):
    """Read only simple namespace constants. Fail closed on other syntax."""
    guard = _GUARD.fullmatch(text)
    if not guard:
        return None
    scope, result = [], {}
    cursor = 0
    for token in re.finditer(r'[;{}]', guard[2]):
        entry = ' '.join(guard[2][cursor:token.end()].split())
        cursor = token.end()
        if match := re.fullmatch(r'namespace ('+_ID+r') *\{', entry):
            scope.append(match[1])
        elif entry == '}' and scope:
            scope.pop()
        elif scope and (match := _CONSTANT.fullmatch(entry)):
            extern, kind, name, value = match.groups()
            key = tuple(scope), name
            if key in result or bool(extern) == bool(value):
                return None
            if value and (kind == 'bool') != (value in ('true', 'false')):
                return None
            limit = 0xffffffff if kind == 'unsigned int' else 0x7fffffff
            if value and kind != 'bool' and int(value.rstrip('uU'), 0) > limit:
                return None
            result[key] = (kind, value, entry)
        else:
            return None
    if scope or guard[2][cursor:].strip():
        return None
    return result


def _reconcile(live, wanted):
    before = _clean(live)
    comparison.style(before, header=True)
    if before == wanted:
        return None
    # Compare tokens, preserving literal contents and multi-character operators.
    if not re.search(r'''["']''', before+wanted):
        tokens = r'\w+|::|\+\+|--|->|&&|\|\||<<|>>|==|!=|<=|>=|\S'
        if re.findall(tokens, before) == re.findall(tokens, wanted):
            return None
    current, proposed = _constants(before), _constants(wanted)
    _require(current is not None and proposed is not None, 'incompatible existing header')
    for key in current.keys() & proposed.keys():
        _require(current[key][:2] == proposed[key][:2], 'conflicting constant '+key[1])
    # Keep the measured order of newly emitted constants, including a
    # namespace that closes and reopens after intervening declarations.
    missing = [key for key in proposed if key not in current]
    if not missing:
        return None
    # A broad registry should not be copied into a narrow production header.
    # Test the existing declarations alone when they form a compatible subset.
    if len(missing) > 32:
        _require(current and current.keys() <= proposed.keys(), 'too many new constants')
        return None
    lines = []
    for namespaces, additions in groupby(missing, key=lambda key: key[0]):
        lines.extend('namespace '+n+' {' for n in namespaces)
        lines.extend(proposed[key][2] for key in additions)
        lines.extend('} // namespace '+n for n in reversed(namespaces))
        lines.append('')
    text = live.decode('utf-8')
    end = text.rfind('\n#endif')
    _require(end >= 0, 'missing closing guard')
    changed = text[:end]+'\n\n'+'\n'.join(lines)+text[end:]
    comparison.style(changed, header=True)
    result = _constants(_clean(changed.encode()))
    _require(result == proposed | current and list(result) == [*current, *missing], 'ambiguous constant merge')
    return changed.encode()


def propose(live, queue, dependencies, *, dedicated=False):
    """Return trial-only changes, reusable names and blockers. Never write files."""
    changes, reused, conflicts = {}, [], {}
    dependencies = set(dependencies)
    available = live.keys() | queue.keys()
    for path in sorted(dependencies):
        try:
            _require(len(path) <= 256 and _PATH.fullmatch(path) and './' not in path, 'unsafe project header path')
            key = path.casefold()
            _require(not any(k != path and (k.casefold() == key or key.startswith(k.casefold()+'/')
                                             or k.casefold().startswith(key+'/')) for k in available),
                     'ambiguous header path')
            wanted = _prepare(path, queue.get(path), available, dependencies,
                              dedicated=dedicated is True, reuse=path in live)
            data = _reconcile(live[path], wanted) if path in live else wanted.encode()
            if data is None:
                reused.append(path)
            else:
                changes[path] = data
        except (ReconError, UnicodeError) as error:
            conflicts[path] = str(error)
    return dict(changes=changes, reused=reused, conflicts=conflicts)


def owner_inputs(path, queue):
    """Retain the input record used by the queue without importing unused device and math APIs."""
    if path != 'src/Game/GameLogic/ActionBuffer.cpp':
        return queue
    inputs = 'src/IO/Input/Input.h'
    player = 'src/Game/Common/PlayerAction.h'
    unrelated = {'src/Platform/X87Compat.h', 'src/Game/Common/PlayerActionArithmetic.h', 'src/Core/IBase.h'}
    _require({inputs, player} | unrelated <= queue.keys(), 'unexpected input record dependencies')
    record = _clean(queue[inputs])
    enum = re.findall(r'enum PlayerInputMap\s*\{[^{};]+\};', record)
    fields = re.findall(r'(template <class T, unsigned int N>\nclass Input\n\{\npublic:\n)'
                        r'([^{}]+?)\n\s*void setInputIsMapped\(', record)
    _require(len(enum) == len(fields) == 1 and 'namespace dice {\nnamespace hfe {\nnamespace io {' in record,
             'ambiguous input layout')
    head, members = fields[0]
    members = [' '.join(line.split()) for line in members.splitlines() if line.strip()]
    _require(members == ['float inputs[N];', 'unsigned long long mappingFlags;', 'unsigned int dword0;',
                         'unsigned int dword1;', 'unsigned char flag;', 'unsigned char byte1;',
                         'unsigned char byte2;', 'unsigned char byte3;'], 'unexpected input layout')
    layout = ('#ifndef IO_INPUT_H\n#define IO_INPUT_H\n\nnamespace dice {\nnamespace hfe {\nnamespace io {\n\n'
              + enum[0]+'\n\n'+head+''.join('    '+field+'\n' for field in members)
              +'};\n\n}\n}\n}\n\n#endif\n')
    action = _clean(queue[player])
    for unused in ('#include "PlayerActionArithmetic.h"\n',
                   'ActionAxisResult convertAxisToInternalResolution(float value);\n'):
        _require(action.count(unused) == 1, 'unexpected arithmetic declaration')
        action = action.replace(unused, '')
    reduced = {p: data for p, data in queue.items() if p not in unrelated}
    reduced[inputs] = layout.encode()
    reduced[player] = action.encode()
    # Align members exposed by removing the inline offset annotations.
    for name in (player, path[:-4]+'.h'):
        header = _clean(reduced[name])
        header = re.sub(r'(?m)^      (?=\S.* m_\w+)', '    ', header)
        reduced[name] = header.encode()
    return reduced
