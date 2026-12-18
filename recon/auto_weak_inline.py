"""Try class-body definitions for simple virtual members emitted with strong binding."""
import re

from . import source as cpp, type_declarations, type_signatures


def method(name):
    """Return just the source-level name for uncomplicated Itanium members."""
    if not name.startswith('_ZN'):
        return
    try:
        parts, tail = type_signatures._names(name[4:] if name.startswith('_ZNK') else name[3:])
    except ValueError:
        return
    if parts and re.fullmatch('D[012]Ev', tail):
        parts.append('~'+parts[-1])
    elif len(parts) < 2 or not tail.startswith('E'):
        return
    return '::'.join(parts)


def _literal(value, prefix, text, header):
    """A file-local integer name would be out of scope in the header."""
    if re.fullmatch(r'[A-Za-z_]\w*', value):
        word = r'\b'+value+r'\b'
        if len(re.findall(word, cpp.masked(text))) != 2 or re.search(word, cpp.masked(header)):
            return
        constants = re.findall(r'(?m)^[ \t]*const\s+int\s+'+word+r'\s*=\s*(\d+)\s*;', cpp.masked(prefix))
        if len(constants) != 1:
            return
        value = constants[0]
    if re.fullmatch(r'0|[1-9][0-9]{0,9}', value) and int(value) < 1 << 31:
        return value


def move(text, header, name):
    """Preserve the virtual declaration, slot boundaries and subsequent line numbers."""
    qualified = method(name)
    if not qualified or not name.endswith('Ev'):
        return
    owner, member = qualified.rsplit('::', 1)
    definitions = cpp.definitions(text).get(qualified, [])
    if len(definitions) != 1 or definitions[0][2]:
        return
    lo, hi, _ = definitions[0]
    lines = text.splitlines(True)
    implementation = ''.join(lines[lo-1:hi])
    destructor = member.startswith('~')
    const = name.startswith('_ZNK')
    signature = ('' if destructor else r'int\s+')+re.escape(owner.split('::')[-1]+'::'+member)
    signature += r'\s*\(\s*\)\s*'+(r'const\s*' if const else '')
    statement = '' if destructor else r'return\s+(\w+)\s*;\s*'
    match = re.fullmatch(r'\s*'+signature+r'\{\s*'+statement+r'\}[ \t]*(?://[^\n]*)?\s*', implementation)
    if not match or 'recon:' in implementation:
        return
    body = ' {}'
    if not destructor:
        value = _literal(match[1], ''.join(lines[:lo-1]), text, header)
        if value is None:
            return
        body = ' { return '+value+'; }'
    classes = [row for row in type_declarations.analyze(header)['declarations'] if row['name'] == owner]
    if len(classes) != 1:
        return
    methods = [m for m in classes[0]['virtuals'] if m['name'] == member]
    if len(methods) != 1:
        return
    decl = methods[0]
    if (not decl['standalone'] or decl['pure'] or decl['parameters'].strip() or decl['const'] != const
            or decl['return_type'] != ('' if destructor else 'int')):
        return
    declarations = header.splitlines(True)
    pos = decl['line']-1
    line = declarations[pos]
    end = cpp.masked(line).find(';')
    if end < 0:
        return
    declarations[pos] = line[:end]+body+line[end+1:]
    lines[lo-1:hi] = [re.sub(r'[^\r\n]', '', implementation)]
    return ''.join(lines), ''.join(declarations)
