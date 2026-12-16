"""Propose missing per-file initialization and event linkage from the original object scope."""
from hashlib import sha256
import re
import struct

from match import Unusable

from . import auto_serialization, auto_storage, source


_INIT = '_Z41__static_initialization_and_destruction_0ii'
_BASE = 'src/Game/Common/GameEvent.h'
_SCOPE = re.compile(r'(?m)^namespace dice \{\s+namespace hfe \{')


def _code(image, symbol):
    section = image.section(symbol.section)
    if (symbol.kind != 2 or section.flags & 6 != 6 or not 0 < symbol.size <= 4096
            or image.relocated(symbol.value, symbol.size)):
        return b''
    return image.bytes(symbol.section, symbol.value-section.address, symbol.size)


def _missing(image, scoped, rows, name, size):
    """A data name shared by many objects still needs a separate local definition in each."""
    symbols = [s for s in scoped if s.name == name]
    if len(symbols) != 1:
        return
    s, = symbols
    if (s.kind, s.binding, s.visibility, s.size) != (1, 0, 0, size):
        return
    section = image.section(s.section)
    if ((section.kind, section.name, section.flags) != (8, '.bss', 3)
            or image.at(s.value, size)[0] != s.section or image.relocated(s.value, size)
            or any(other is not s and other.section == s.section and other.kind != 3
                   and other.value < s.value+size and other.value+max(other.size, 1) > s.value
                   for other in image.symbols)):
        return
    observed = [r for r in rows if r['name'] == name]
    if (len(observed) == 1 and observed[0]['check'] == 'bss' and observed[0]['state'] == 'missing'
            and observed[0].get('symbol') == dict(table=s.table, index=s.index, name=name, address=s.value)):
        return s


def _squad_names(image, code, target):
    """Require the 27 distinct string literals and a common constructor for successive array elements."""
    names = []
    calls = set()
    for index in range(27):
        # The first argument is the element address. The other argument
        # stores surround it in different orders under register allocation.
        dest = b'\xc7\x04\x24'+struct.pack('<I', target+index*4)
        if code.count(dest) != 1:
            return
        start = code.index(dest)
        pos = start+(23 if index == 0 else 7)
        if not index:
            first = start
            operand = start+10
        else:
            step = start-first-41-(index-1)*25
            if step != 0 and not (index == 26 and step == 2 and code[start-6:start-4] == b'\x31\xdb'):
                return
            operand = start-9-step
        if pos+5 > len(code) or code[pos] != 0xe8:
            return
        calls.add(pos+5+int.from_bytes(code[pos+1:pos+5], 'little', signed=True))
        # Read only bounded, plain names directly loaded from the read-only section.
        if not 0xb8 <= code[operand] <= 0xbb:
            return
        addr = int.from_bytes(code[operand+1:operand+5], 'little')
        sec, offset = image.at(addr, 16)
        if image.section(sec).name != '.rodata' or image.section(sec).flags != 2:
            return
        value = image.bytes(sec, offset, 16)
        match = re.match(rb'([A-Z][a-z]{2,13})\0', value)
        if not match or image.relocated(addr, match.end()):
            return
        names.append(match[1].decode('ascii'))
    if len(calls) == 1 and len(set(names)) == 27:
        return names


def _statics(image, scoped, rows, text, vector):
    code = source.masked(text)
    starts = list(_SCOPE.finditer(code))
    if len(starts) != 1 or re.search(r'[{}]', code[:starts[0].start()]):
        return text
    initializers = [s for s in scoped if s.name == _INIT and not s.binding]
    if len(initializers) != 1:
        return text
    data = _code(image, initializers[0])
    if not data:
        return text
    extra = ''
    vector_object = _missing(image, scoped, rows, auto_storage.ZERO, 12)
    if (vector_object and 'zeroVec' not in code and b'Vec3() : x(0), y(0), z(0) {}' in vector
            and b'float x, y, z;' in vector):
        stores = b''.join(b'\xa3'+struct.pack('<I', vector_object.value+4*i) for i in range(3))
        if data.count(b'\xb8\0\0\0\0'+stores) == 1:
            extra = 'namespace world {\nstatic const Vec3 zeroVec;\n}\n'
    table = _missing(image, scoped, rows, auto_storage.SQUADS, 108)
    if table and 'defaultSquadNames' not in code and any(
            r['check'] == 'startup' and r['name'] == '__tcf_1' and r['state'] == 'missing' for r in rows):
        names = _squad_names(image, data, table.value)
        if names:
            quoted = ['"'+s+'"' for s in names]
            extra += ('static const std::string defaultSquadNames[] = {\n    '+
                      ',\n    '.join(', '.join(quoted[i:i+6]) for i in range(0, len(quoted), 6))+'\n};\n')
    if extra:
        pos = starts[0].end()
        text = text[:pos]+'\n\n'+extra+text[pos:]
        if 'defaultSquadNames' in extra and '#include <string>' not in code:
            text = '#include <string>\n'+text
    # Other static data can already have created the compiler initializer.
    # The missing stream object and the original destructor are independent evidence.
    streams = _missing(image, scoped, rows, '_ZSt8__ioinit', 1)
    if (streams and not re.search(r'(?m)^\s*#\s*include\s*<iostream>', code)
            and any(r['check'] == 'startup' and r['name'] == '__tcf_0' and r['state'] == 'missing' for r in rows)
            and b'\xc7\x04\x24'+struct.pack('<I', streams.value) in data):
        text = '#include <iostream>\n'+text
    return text


def _member(header, cls, declaration):
    """Do not move a definition into a sibling class that happens to declare the same method."""
    matches = list(re.finditer(r'(?m)^class '+cls+r'(?: : public \w+)?\s*\{', header))
    if len(matches) != 1 or header.count(declaration) != 1:
        return False
    start = matches[0].start()
    pos = header.index(declaration)
    stack = 0
    for brace in re.findall('[{}]', source.masked(header[start:pos])):
        stack += 1 if brace == '{' else -1
        if stack <= 0:
            return False
    return stack == 1


def _event_id(image, scoped, rows, cls, text, header):
    """A weak getter reads the external constant named by this file's own startup wrapper."""
    method = f'_ZNK4dice3hfe{len(cls)}{cls}7getTypeEv'
    if not any(r['check'] == 'functions' and r['state'] == 'different' and r['name'] == method
               and r.get('reason') == 'symbol binding differs' for r in rows):
        return
    const = re.search(r'(?m)^namespace \{\s*(const int (GE\w+) = ([0-9]{1,5});)', text, re.ASCII)
    if not const or const[0] not in source.masked(text) or str(int(const[3])) != const[3]:
        return
    name = const[2]
    mangled = f'_ZN4dice3hfe{len(name)}{name}E'
    if len([s for s in scoped if s.name == '_GLOBAL__I_'+mangled and s.kind == 2 and not s.binding]) != 1:
        return
    obj, = [s for s in image.symtab if s.name == mangled]
    getter, = image.functions[method]
    section = image.section(obj.section)
    if ((obj.kind, obj.binding, obj.visibility, obj.size, section.name, section.flags) != (1, 1, 0, 4, '.rodata', 2)
            or image.relocated(obj.value, 4) or getter.binding != 2
            or image.bytes(obj.section, obj.value-section.address, 4) != struct.pack('<I', int(const[3]))
            or _code(image, getter) != b'\x55\xa1'+struct.pack('<I', obj.value)+b'\x89\xe5\x5d\xc3'):
        return
    definition = re.compile(r'(?m)^int +'+cls+r'::getType\(\) const\s*\{\s*return '+name+r';\s*\}\n')
    decl = re.compile(r'(?m)^    virtual int +getType\(\) const;')
    anchor = 'class '+cls+' : public '
    if (len(definition.findall(text)) != 1 or len(decl.findall(header)) != 1 or header.count(anchor) != 1
            or name in header or len(re.findall(r'\b'+name+r'\b', text)) != 2
            or not _member(header, cls, decl.search(header)[0])):
        return
    tail = text[const.end():]
    if re.match(r'^\s*\}', tail):
        tail = tail.lstrip()[1:]
    else:
        tail = '\n\nnamespace {'+tail
    text = definition.sub('', text[:const.start()]+const[1]+tail)
    header = header.replace(anchor, 'extern const int '+name+';\n\n'+anchor)
    header = decl.sub('    virtual int getType() const { return '+name+'; }', header)
    return text, header


def _inline_constructor(rows, cls, text, header):
    """Move a unique, non-slotted extra constructor into its own declaration."""
    prefix = f'_ZN4dice3hfe{len(cls)}{cls}C'
    constructors = [r for r in rows if r['check'] == 'functions' and r['name'].startswith(prefix)]
    if (len(constructors) != 2 or any(r['state'] != 'extra' for r in constructors)
            or {r['name'][len(prefix):len(prefix)+2] for r in constructors} != {'1E', '2E'}
            or len({r['name'][len(prefix)+2:] for r in constructors}) != 1):
        return text, header
    hits = list(re.finditer(r'(?m)^'+cls+'::'+cls+r'\(([^(){};]+)\)([^#;{}]*)\{([^#{}]*)\}\n', text))
    if len(hits) != 1 or '/*' in hits[0][0]:
        return text, header
    ctor, = hits
    signature = cls+'('+ctor[1]+')'
    if not _member(header, cls, signature+';') or len(ctor[0]) > 2048:
        return text, header
    inline = ctor[0][len(cls)+2:].rstrip().replace('\n', '\n    ')
    return text[:ctor.start()]+text[ctor.end():], header.replace(signature+';', inline)


def _base_destructor(image, rows, cls, header):
    """Both deleting and complete-object destructors must call the out-of-line base."""
    declaration = '    virtual ~GameEvent() {}'
    if not _member(header, 'GameEvent', declaration):
        return header
    target, = image.functions['_ZN4dice3hfe9GameEventD2Ev']
    if target.binding != 1 or not target.section:
        return header
    for n, offset in ((0, 21), (1, 18)):
        method = f'_ZN4dice3hfe{len(cls)}{cls}D{n}Ev'
        if not any(r['check'] == 'headers' and r['name'] == method and r['state'] == 'different' for r in rows):
            return header
        symbol, = image.functions[method]
        data = _code(image, symbol)
        if (symbol.binding != 2 or len(data) < offset+5 or data[offset] != 0xe8
                or symbol.value+offset+5+int.from_bytes(data[offset+1:offset+5], 'little', signed=True) != target.value):
            return header
    return header.replace(declaration, '    virtual ~GameEvent();')


def propose(image, path, files, writable, report):
    """Propose changes only to new staging files, never to the existing production headers."""
    if (image is None or report.get('program_sha256') != auto_serialization.PROGRAM_SHA or path not in writable
            or sha256(image.data).hexdigest() != report['program_sha256']):
        return
    try:
        unit = report['unit']
        owner = image.file_record(unit['index'])
        if (owner.table != unit['table'] or owner.name != unit['name'] or owner.name != path.split('/')[-1]):
            return
        scoped = [s for s in image.symtab if s.scope == owner.scope]
        rows = report['checks']
        text = _statics(image, scoped, rows, files[path].decode(), files.get('src/Math/Vec3.h', b''))
        edits = {}
        sibling = path[:-4]+'.h'
        event = re.fullmatch(r'src/Game/(?:GameEvents|Common)/(\w+Event)\.cpp', path, re.ASCII)
        if event:
            cls = event[1]
            if sibling in writable:
                header = files[sibling].decode()
                linked = _event_id(image, scoped, rows, cls, text, header)
                if linked:
                    text, header = linked
                text, header = _inline_constructor(rows, cls, text, header)
                if header.encode() != files[sibling]:
                    edits[sibling] = header.encode()
            if _BASE in writable:
                header = _base_destructor(image, rows, cls, files[_BASE].decode())
                if header.encode() != files[_BASE]:
                    edits[_BASE] = header.encode()
        if text.encode() != files[path]:
            edits[path] = text.encode()
        return edits
    except (KeyError, ValueError, Unusable, struct.error):
        return
