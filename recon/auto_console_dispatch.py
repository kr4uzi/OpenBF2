"""Derive scalar console hooks for private compiler trials from IA-32 evidence.

The linked calls supply the actual receivers. Reference names, declarations
and IDs only corroborate them. Unsupported hooks are omitted independently.
"""
from collections import defaultdict
import re

from . import auto_console_inventory as inventory
from .source import masked


_WORLD = '_ZN4dice3hfe5world'
_OBJECTS = _WORLD+'17addConstantHelperERKSsj'
_PORTAL = _WORLD+'13portalManagerE'
_LOGIC = '_ZN4dice3hfe9gameLogicE'
_GAME = '_ZN4dice3hfe4gameE'
_ENGINE = '_ZN4dice3hfe9bf2EngineE'
_TYPES = {'int': 'int', 'float': 'float', 'bool': 'bool', 'U32': 'unsigned int'}


def _clean(data):
    return re.sub(r'//[^\n]*|/\*.*?\*/', '', data.decode('utf-8-sig'), flags=re.S)


def _word(raw):
    return int.from_bytes(raw, 'little')


def _target(origin, raw, start):
    return origin+start+5+int.from_bytes(raw[start+1:start+5], 'little', signed=True)


class _Evidence:
    def __init__(self, image, owner, headers, reference):
        self.image, self.owner = image, owner
        self.headers, self.reference = headers, _clean(reference or b'')
        self.unique = {}
        for symbol in image.symtab:
            if symbol.binding and symbol.kind in (1, 2) and symbol.size:
                # Do not choose arbitrarily among aliases or duplicate names.
                for key in (symbol.value, symbol.name):
                    self.unique[key] = None if key in self.unique else symbol
        self.ids = {}
        # The template lookups and their identifiers belong to the world namespace.
        self.lookups = owner['anchor'] in (_OBJECTS, None) and owner['namespace'] == 'dice::hfe::world'
        if self.lookups:
            source = _clean(headers.get('Core/Ids.h', b''))
            for name, value in re.findall(
                    r'\bconst\s+unsigned\s+int\s+([CI]ID_\w+)\s*=\s*([0-9]{1,10})\s*;', source, re.ASCII):
                self.ids[name] = None if name in self.ids else int(value)
        self.declarations = set()
        self.members = defaultdict(set)
        self.fields = {}

    def symbol(self, address, kind, size=None):
        s = self.unique.get(address)
        if (s and s.kind == kind and s.binding == 1 and (size is None or s.size == size)
                and self.unique.get(s.name) is s):
            return s

    def data(self, s):
        section = self.image.section(s.section)
        return self.image.bytes(s.section, s.value-section.address, s.size)

    def hook(self, row, method):
        key = row['hooks'].get(method, '')
        if not re.fullmatch(r'[0-9]{1,9}:[0-9]{1,9}', key):
            return 0, b''
        pos = int(key.split(':')[1])
        if pos >= len(self.image.symtab):
            return 0, b''
        s = self.image.symtab[pos]
        if (inventory._key(s) != key or s.kind != 2 or s.size != row['sizes'].get(method)
                or not 0 < s.size <= 256 or inventory._parse(s.name) != (
                    self.owner['namespace'], self.owner['anonymous'], row['number'], method)):
            return 0, b''
        return s.value, self.data(s)

    def identifier(self, address, prefix):
        s = self.symbol(address, 1, 4)
        if not s or self.image.section(s.section).name != '.rodata':
            return
        match = re.fullmatch(_WORLD+r'([0-9]+)('+prefix+r'_\w+)E', s.name, re.ASCII)
        if (match and match[1] == str(len(match[2]))
                and self.ids.get(match[2]) == _word(self.data(s))):
            return match[2]

    def query(self, origin, code):
        """One-ID object lookup or two-ID component lookup followed by a null test."""
        if (len(code) not in (31, 40) or not code.startswith(bytes.fromhex('55 89e5 83ec08 a1'))
                or not code.endswith(bytes.fromhex('85c0 0f95c0 89ec 5d 0fb6c0 c3'))
                or code[-20:-16] != bytes.fromhex('890424 e8')):
            return
        cid = self.identifier(_word(code[7:11]), 'CID')
        callee = self.symbol(_target(origin, code, len(code)-17), 2)
        if not cid or not callee:
            return
        util = _clean(self.headers.get('Scene/Object/ObjectTemplateUtil.h', b''))
        if len(code) == 31:
            if (callee.name != _WORLD+'17getActiveTemplateEj' or not re.search(
                    r'\bIObjectTemplate\*\s+getActiveTemplate\(unsigned int \w+\);', util)):
                return
            self.declarations.add('class IObjectTemplate;\nIObjectTemplate* getActiveTemplate(unsigned int);')
            query = f'getActiveTemplate({cid})'
        else:
            iid = self.identifier(_word(code[16:20]), 'IID')
            if (code[11:16] != bytes.fromhex('89442404 a1') or not iid
                    or callee.name != _WORLD+'26getActiveTemplateComponentEjj' or not re.search(
                    r'\bvoid\*\s+getActiveTemplateComponent\(unsigned int \w+, unsigned int \w+\);', util)):
                return
            self.declarations.add('extern const unsigned int '+iid+';')
            self.declarations.add('void* getActiveTemplateComponent(unsigned int, unsigned int);')
            query = f'getActiveTemplateComponent({iid}, {cid})'
        self.declarations.add('extern const unsigned int '+cid+';')
        return query, cid[4:]


def _execute(ctype, store, load):
    # The zero-argument arm returns the address of the stored result.
    return f'''    virtual void* executeObjectMethod()
    {{
        if (m_argCount == 0)
        {{
            m_hasReturnValue = true;
            m_returnValue = {load};
            return &m_returnValue;
        }}
        if (m_argCount == 1)
        {{
            const {ctype} argument = *reinterpret_cast<const {ctype}*>(m_args[0]);
            m_hasReturnValue = false;
            {store};
            return 0;
        }}
        return 0;
    }}
'''


def _active(expr):
    return '    virtual bool isObjectActive() const { return '+expr+'; }\n'


def _static(ev, row):
    """The always-active renderer flags read and write a named static member."""
    _, code = ev.hook(row, 'executeObjectMethod')
    ctype = row['result']
    if ctype == 'bool':
        load, store, length = bytes.fromhex('0fb605'), b'\xa2', 75
    elif ctype == 'int':
        load, store, length = b'\xa1', b'\xa3', 65
    else:
        return ''
    if len(code) != length:
        return ''
    op = bytes.fromhex
    address = code[-8:-4]
    get = op('c681 a0000000 01')+load+address
    get += op('8881 a2000000 8d81 a2000000' if ctype == 'bool' else '8981 a4000000 8d81 a4000000')
    done = 13+len(get)
    if ctype == 'bool':
        get += op('5d c3 8db426 00000000')
    else:
        get += op('5d c3')
    put = op('31c0 4a 75')+bytes([(done-13-len(get)-5) & 255])
    put += op('8b4124')+op('0fb600' if ctype == 'bool' else '8b00')
    put += op('c681 a0000000 00')+store+address+op('31c0 eb')+bytes([(done-length) & 255])
    if code != op('5589e5 8b4d08 8b5120 85d2 75')+bytes([len(get)])+get+put:
        return ''
    obj = ev.symbol(_word(address), 1, 1 if ctype == 'bool' else 4)
    m = obj and re.fullmatch(_WORLD+r'15SoldierTemplate([0-9]+)(m_\w+)E', obj.name, re.ASCII)
    if not m or m[1] != str(len(m[2])):
        return ''
    member = m[2]
    header = _clean(ev.headers.get('Game/Objects/Game/SoldierTemplate.h', b''))
    name = re.escape(row['name'])
    if (not re.search(r'\bstatic\s+'+ctype+r'\s+'+member+r'\s*;', header)
            or not re.search(r'\bBF2_CONSOLE_PROPERTY_STATIC\('+name+r',\s*'+ctype
                             +r',\s*SoldierTemplate::'+member+r'\s*,', ev.reference)):
        return ''
    ev.members['SoldierTemplate'].add('static '+ctype+' '+member+';')
    field = 'SoldierTemplate::'+member
    return _execute(ctype, field+' = argument', field)


def _direct(ev, row, receiver, obj):
    """Only direct setter/getter calls backed by both declarations and a registration."""
    origin, code = ev.hook(row, 'executeObjectMethod')
    ctype = row['result']
    if ctype not in ('bool', 'int') or len(code) != (103 if ctype == 'bool' else 99):
        return ''
    is_bool = ctype == 'bool'
    op = bytes.fromhex
    prefix = op('5589e5 83ec18 895dfc 8b5d08 8b5320 85d2 74')
    load = b'\xa1'+obj.value.to_bytes(4, 'little')+op('890424 e8')
    # The default and both dispatch arms jump to the same epilogue.
    put = op('31c0 4a 7408 8b5dfc 89ec 5d c3 90 8b4324')+op('0fb600' if is_bool else '8b00')
    put += op('c683 a0000000 00')+(op('0fb6c0') if is_bool else b'')+op('89442404')+load
    get = op('c683 a0000000 01')+load
    result = op('8883 a2000000 8d83 a2000000' if is_bool else '8983 a4000000 8d83 a4000000')
    put_call = len(prefix)+len(put)
    get_start = put_call+9
    get_call = get_start+len(get)-1
    if (not code.startswith(prefix+bytes([get_start-len(prefix)-1])+put)
            or not code.startswith(op('31c0 eb')+bytes([(24-get_start) & 255])+get, put_call+5)
            or code[get_call+5:] != result+b'\xeb'+bytes([(24-len(code)) & 255])):
        return ''
    portal = receiver == 'portalManager'
    cls = 'PortalManager' if portal else 'BF2Engine'
    scope = ('4dice3hfe5world' if portal else '4dice3hfe')+str(len(cls))+cls
    header = _clean(ev.headers.get('Scene/Object/WorldObjTemplPortal/PortalManager.h' if portal
                                   else 'Game/Main/BF2Engine.h', b''))
    ref_receiver = r'consolePortalManager\(\)' if portal else '::dice::hfe::bf2Engine'
    reg = re.search(r'\bBF2_CONSOLE_PROPERTY\('+re.escape(row['name'])+r',\s*'+ctype+r',\s*'
                    +ref_receiver+r',\s*(set\w+),\s*(get\w+),', ev.reference, re.ASCII)
    if not reg:
        return ''
    setter, getter = reg.groups()
    set_fn = ev.symbol(_target(origin, code, put_call), 2)
    get_fn = ev.symbol(_target(origin, code, get_call), 2)
    if (not set_fn or set_fn.name != '_ZN'+scope+str(len(setter))+setter+('Eb' if is_bool else 'Ei')
            or not get_fn or get_fn.name != '_ZNK'+scope+str(len(getter))+getter+'Ev'
            or not re.search(r'\bvoid\s+'+setter+r'\('+ctype+r'(?:\s+\w+)?\);', header)
            or not re.search(r'\b'+ctype+r'\s+'+getter+r'\(\) const;', header)):
        return ''
    if portal:
        if ('class PortalManager : public IPortalManager' not in header
                or 'class IPortalManager : public IBase' not in header
                or 'static_cast<PortalManager*>(portalManager)' not in ev.reference):
            return ''
        base = _clean(ev.headers.get('Core/IBase.h', b''))
        if not all(re.search(r'\bvirtual\s+'+sig, base) for sig in (
                r'void\s+addRef\(\)', r'int\s+getRef\(\)', r'int\s+release\(\)',
                r'void\*\s+queryInterface\(unsigned int \w+\) const')):
            return ''
        ev.declarations.add('''} // namespace world
class IBase
{
public:
    virtual void addRef() = 0;
    virtual int getRef() = 0;
    virtual int release() = 0;
    virtual void* queryInterface(unsigned int) const = 0;
protected:
    ~IBase() {}
};
namespace world {
class IPortalManager : public IBase {};''')
        receiver = 'static_cast<PortalManager*>(portalManager)'
    ev.members[cls].update(('void '+setter+'('+ctype+');', ctype+' '+getter+'() const;'))
    return _execute(ctype, receiver+'->'+setter+'(argument)', receiver+'->'+getter+'()')


def _pointer(ev, row, code):
    if (len(code) != 17 or not code.startswith(bytes.fromhex('55 31c0 89e5 833d'))
            or not code.endswith(bytes.fromhex('00 5d 0f95c0 c3'))):
        return ''
    obj = ev.symbol(_word(code[7:11]), 1, 4)
    if not obj:
        return ''
    anchor = ev.owner['anchor']
    if anchor == _LOGIC and obj.name == _LOGIC:
        if 'extern IGameLogic* gameLogic;' in _clean(ev.headers.get('Game/IGameLogic.h', b'')):
            return _active('gameLogic != 0')
    if anchor == _GAME and obj.name == _ENGINE and 'extern BF2Engine* bf2Engine;' in ev.reference:
        ev.declarations.add('class BF2Engine;\nextern BF2Engine* bf2Engine;')
        return _active('bf2Engine != 0')+_direct(ev, row, 'bf2Engine', obj)
    if anchor == _PORTAL and obj.name == _PORTAL:
        header = _clean(ev.headers.get('Scene/Object/WorldObjTemplPortal/PortalManager.h', b''))
        if 'extern IBase* portalManager;' in header:
            return _active('portalManager != 0')+_direct(ev, row, 'portalManager', obj)
    return ''


def _field_offset(origin, code, active_origin, active, is_bool):
    """Recognize only a direct field write/read on the identical active lookup.

    Check both control-flow arms, including the default return. Reject even
    one additional instruction (a clamp, conversion or virtual call matters).
    """
    op = bytes.fromhex
    # Test the count at +0x20, branch to GET for zero, SET for one.
    if (not code.startswith(op('55 89e5 83ec18 8975fc 8b7508 895df8 8b5620 85d2 74'))
            or code[22:37] != op('31c0 4a 740a 8b5df8 8b75fc 89ec 5d c3')):
        return
    get = 22+code[21]
    query = active[6:-17]  # argument loads and the stores to the outgoing stack
    lookup = _target(active_origin, active, len(active)-17)
    write = op('8b4624')+op('0fb618' if is_bool else '8b18')
    write += query[:5]+op('c686 a0000000 00')+query[5:]+b'\xe8'
    read = op('c686 a0000000 01')+query+b'\xe8'
    after_set, after_get = 37+len(write)+4, get+len(read)+4
    if (not code.startswith(write, 37) or not code.startswith(read, get)
            or _target(origin, code, after_set-5) != lookup
            or _target(origin, code, after_get-5) != lookup):
        return
    # SET stores from (e)bx into the returned object. GET loads that same
    # offset into eax before publishing the byte or word and its address.
    for width, store, load in ((1, '8858' if is_bool else '8958', '0fb640' if is_bool else '8b40'),
                               (4, '8898' if is_bool else '8998', '0fb680' if is_bool else '8b80')):
        if not code.startswith(op(store), after_set):
            continue
        end = after_set+2+width
        disp = code[after_set+2:end]
        offset = int.from_bytes(disp, 'little', signed=True)
        if not 0 < offset <= 4096 or (not is_bool and offset % 4):
            return
        done = op('31c0 eb')+bytes([(27-end-4) & 255])
        if not code.startswith(done, end) or code[end+4:get] not in (
                b'', op('90'), op('6690'), op('8db426 00000000')):
            return
        result = op('8886 a2000000 8d86 a2000000' if is_bool else '8986 a4000000 8d86 a4000000')
        if code[after_get:] == op(load)+disp+result+b'\xeb'+bytes([(27-len(code)) & 255]):
            return offset


_CLASS = re.compile(r'(?m)^class\s+([A-Za-z]\w*Template)\s*:[^;{}]*\{', re.ASCII)
_FIELD = re.compile(r'(?m)^[ \t]*(?:/\*\s*\+?(0x[\da-fA-F]+|\d+)\s*\*/\s*)?'
                    r'(bool|float|int|unsigned int)\s+(m_\w+)\s*;'
                    r'(?:[ \t]*//\s*\+(0x[\da-fA-F]+)\b)?', re.ASCII)


def _layouts(headers, wanted):
    """Keep only scalar names with an explicit reference offset in the named class."""
    layouts = {}
    for path, data in headers.items():
        if not path.startswith('Game/Objects/') or not path.endswith('.h') or b'Template' not in data:
            continue
        text = data.decode('utf-8-sig')
        clean = masked(text)
        for cls in _CLASS.finditer(clean):
            name = cls[1]
            if name not in wanted:
                continue
            if name in layouts:
                layouts[name] = {}
                continue
            fields = layouts[name] = {}
            end = re.search(r'(?m)^};', clean[cls.end():])
            if not end:
                continue
            for hit in _FIELD.finditer(text, cls.end(), cls.end()+end.start()):
                mark = hit[1] or hit[4]
                if not mark or clean[hit.start(3):hit.end(3)] != hit[3]:
                    continue
                offset = int(mark, 16 if mark.startswith('0x') else 10)
                fields[offset] = None if offset in fields else (hit[2], hit[3])
    return layouts


def _project(ev, trials, methods):
    """Project corroborated fields only. These declarations are never promotable."""
    unresolved = set()
    layouts = _layouts(ev.headers, trials) if trials else {}
    for name, candidates in trials.items():
        layout = layouts.get(name, {})
        projected = {}
        supported = []
        for offset, row, query in candidates:
            field = layout.get(offset)
            if (not field or field[0] != _TYPES[row['result']]
                    or field[1][2:].lower() != row['name'].split('.')[-1].lower()):
                continue
            projected[offset] = field
            supported.append((offset, row, query))
        # A conflicting set of offsets invalidates the entire layout.
        cursor = 0
        members = ['// unresolved layout: only the named fields have matching read and write offsets.']
        if not projected or len({field[1] for field in projected.values()}) != len(projected):
            continue
        for offset, (ctype, member) in sorted(projected.items()):
            if offset < cursor:
                break
            if offset > cursor:
                members.append(f'unsigned char m_unresolved{cursor}[{offset-cursor}];')
            members.append(ctype+' '+member+';')
            cursor = offset+(1 if ctype == 'bool' else 4)
        else:
            ev.fields[name] = members
            for offset, row, query in supported:
                cast = 'static_cast' if query.startswith('getActiveTemplateComponent') else 'reinterpret_cast'
                field = f'{cast}<{name}*>({query})->{projected[offset][1]}'
                methods[row['number']] += _execute(projected[offset][0], field+' = argument', field)
                unresolved.add(row['number'])
    return unresolved


def generate(image, owner, selected, headers, reference=None):
    """Return declarations, supported class hooks and unresolved layout users."""
    ev = _Evidence(image, owner, headers, reference)
    methods = {}
    trials = defaultdict(list)
    for row in selected:
        if row['result'] not in _TYPES:
            continue
        origin, code = ev.hook(row, 'isObjectActive')
        if not ev.lookups:
            body = _pointer(ev, row, code)
        elif code == bytes.fromhex('55 b801000000 89e5 5d c3'):
            body = _active('true')+_static(ev, row)
        else:
            found = ev.query(origin, code)
            if not found:
                continue
            query, name = found
            body = _active(query+' != 0')
            offset = _field_offset(*ev.hook(row, 'executeObjectMethod'), origin, code, row['result'] == 'bool')
            if offset and re.search(r'\bCID_'+name+r'\b', ev.reference):
                trials[name].append((offset, row, query))
        if body:
            methods[row['number']] = body
    unresolved = _project(ev, trials, methods)
    lines = sorted(ev.declarations)
    for name in sorted(ev.members.keys() | ev.fields.keys()):
        base = ' : public IPortalManager' if name == 'PortalManager' else ''
        lines.append('class '+name+base+'\n{\npublic:')
        lines.extend('    '+decl for decl in sorted(ev.members[name]))
        lines.extend('    '+decl for decl in ev.fields.get(name, ()))
        lines.append('};')
    return ''.join(line+'\n' for line in lines), methods, unresolved
