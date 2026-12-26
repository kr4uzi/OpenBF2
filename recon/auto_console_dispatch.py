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
# The tables of the type information of classes with one base at offset 0 and of the other classes.
_SINGLE = '_ZTVN10__cxxabiv120__si_class_type_infoE'
_MULTIPLE = '_ZTVN10__cxxabiv121__vmi_class_type_infoE'


def _info(cls):
    return '_ZTIN4dice3hfe5world'+str(len(cls))+cls+'E'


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
        self.virtuals = {}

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
        util = _clean(self.headers.get('Scene/Object/ObjectTemplateUtil.h', b''))
        if not cid and len(code) == 31 and callee and callee.name == _WORLD+'26getActiveTemplateComponentEj':
            return self._component(code, util)
        if not cid or not callee:
            return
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

    def _component(self, code, util):
        """The one-ID component lookup: the interface identifier alone selects the component."""
        iid = self.identifier(_word(code[7:11]), 'IID')
        if not iid or not iid.startswith('IID_I') or not re.search(
                r'\bIObjectTemplateComponent\*\s+getActiveTemplateComponent\(unsigned int \w+\);', util):
            return
        self.declarations.add('class IObjectTemplateComponent;\n'
                              'IObjectTemplateComponent* getActiveTemplateComponent(unsigned int);')
        self.declarations.add('extern const unsigned int '+iid+';')
        return f'getActiveTemplateComponent({iid})', iid[4:]

    def primary(self, cls, base):
        """Whether the world class base begins every object of the world class cls.

        The type information of the original must lead from cls to base through first bases at offset 0 which
        are not virtual. Then the table of base begins the primary table of cls, so a slot called through a
        pointer to base holds in the table of cls a function of the same name.
        """
        info, goal = self.unique.get(_info(cls)), self.unique.get(_info(base))
        for _ in range(16):
            if (not info or not goal or info.kind != 1 or self.unique.get(info.name) is not info
                    or self.image.section(info.section).name != '.rodata'):
                return False
            if info is goal:
                return True
            data = self.data(info)
            # The tables of the runtime library are copies of versioned dynamic symbols.
            kind = self.unique.get(_word(data[:4])-8)
            kind = kind and kind.name.partition('@')[0]
            if kind == _SINGLE and info.size == 12:
                info = self.unique.get(_word(data[8:12]))
                continue
            # A count of bases and at least as many entries (the original's symbols can be longer). The first
            # base has its offset in the upper 24 bits and the flag of a virtual base in bit 0.
            first = _word(data[20:24])
            if (kind != _MULTIPLE or info.size < 24 or not 0 < _word(data[12:16]) <= (info.size-16)//8
                    or first >> 8 or first & 1):
                return False
            info = self.unique.get(_word(data[16:20]))
        return False

    def slot(self, cls, offset):
        """The function in a slot of the primary virtual table of a world class, as (symbol, parts).

        Every slot up to this one must name a function, so that the offset lies in the primary table.
        Without a class there is no table.
        """
        if not cls:
            return
        table = self.unique.get('_ZTVN4dice3hfe5world'+str(len(cls))+cls+'E')
        if (not table or table.kind != 1 or offset % 4 or not 0 <= offset < 2048
                or table.size < 12+offset or self.image.section(table.section).name != '.rodata'):
            return
        data = self.data(table)
        if data[:4] != bytes(4):
            return
        entries = [_word(data[8+i:12+i]) for i in range(0, offset+4, 4)]
        found = [self.unique.get(a) for a in entries]
        if any(not s or s.kind != 2 or self.unique.get(s.name) is not s for s in found):
            return
        parts = _method(found[-1].name)
        return (found[-1], parts) if parts else None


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


def _method(name):
    """(const, scope, method, parameter code) of a plain member function name in dice::hfe, or None."""
    const = name.startswith('_ZNK')
    if not name.startswith('_ZN'):
        return
    rest, parts = name[4 if const else 3:], []
    while length := re.match('[1-9][0-9]{0,3}', rest):
        stop = length.end()+int(length[0])
        part, rest = rest[length.end():stop], rest[stop:]
        if len(part) != int(length[0]) or not re.fullmatch('[A-Za-z_][A-Za-z0-9_]*', part, re.ASCII):
            return
        parts.append(part)
    if len(parts) < 4 or parts[:2] != ['dice', 'hfe'] or not rest.startswith('E'):
        return
    return const, parts[:-1], parts[-1], rest[1:]


_PADDING = (b'', bytes.fromhex('90'), bytes.fromhex('6690'), bytes.fromhex('8d7600'), bytes.fromhex('8d742600'),
            bytes.fromhex('8db600000000'), bytes.fromhex('8db42600000000'), bytes.fromhex('8dbc2700000000'))


def _call(code, at, heads):
    """A call on the object which the lookup returned: ('virtual', table offset) or ('call', relative end).

    heads maps the instructions before a direct call to those before a virtual call through edx or ecx.
    Returns the call and the position after it, or (None, None).
    """
    for direct, virtual in heads:
        if direct is not None and code.startswith(direct+b'\xe8', at):
            pos = at+len(direct)+5
            return ('call', pos+int.from_bytes(code[pos-4:pos], 'little', signed=True)), pos
        if code.startswith(virtual, at):
            pos = at+len(virtual)
            register = 0x52 if virtual[:2] == b'\x8b\x10' else 0x51
            if code.startswith(bytes([0xff, register]), pos) and len(code) >= pos+3:
                return ('virtual', code[pos+2]), pos+3
            if code.startswith(bytes([0xff, register+0x40]), pos):
                return ('virtual', int.from_bytes(code[pos+2:pos+6], 'little', signed=True)), pos+6
    return None, None


_SET = ((bytes.fromhex('890424 895c2404'), bytes.fromhex('8b10 890424 895c2404')),)
_SET_BOOL = _SET+((bytes.fromhex('890424 0fb6d3 89542404'), bytes.fromhex('8b08 0fb6d3 890424 89542404')),)
_GET = ((bytes.fromhex('890424'), bytes.fromhex('8b10 890424')),)


def _calls(origin, code, active_origin, active, ctype):
    """The setter and the getter called on the identical active lookup, or None.

    Each is ('virtual', offset in the table) or ('call', address). Check both arms like a field projection:
    the argument load, the flag, the lookup with the same arguments, the call, the store of the result and
    the jumps to the common epilogue. Reject any additional instruction.
    """
    op = bytes.fromhex
    is_bool = ctype == 'bool'
    if (not code.startswith(op('55 89e5 83ec18 8975fc 8b7508 895df8 8b5620 85d2 74'))
            or code[22:37] != op('31c0 4a 740a 8b5df8 8b75fc 89ec 5d c3')):
        return
    get = 22+code[21]
    query = active[6:-17]
    lookup = _target(active_origin, active, len(active)-17)
    write = op('8b4624')+op('0fb618' if is_bool else '8b18')
    write += query[:5]+op('c686 a0000000 00')+query[5:]+b'\xe8'
    read = op('c686 a0000000 01')+query+b'\xe8'
    after_set, after_get = 37+len(write)+4, get+len(read)+4
    if (not code.startswith(write, 37) or not code.startswith(read, get)
            or _target(origin, code, after_set-5) != lookup
            or _target(origin, code, after_get-5) != lookup):
        return
    setter, end = _call(code, after_set, _SET_BOOL if is_bool else _SET)
    getter, done = _call(code, after_get, _GET)
    # A getter takes nothing and a setter an argument, so no function can be both.
    if not setter or not getter:
        return
    if code[end:end+3] != op('31c0 eb') or end+4+code[end+3]-256 != 27 or code[end+4:get] not in _PADDING:
        return
    result = {'bool': '8886 a2000000 8d86 a2000000', 'float': '8d86 a4000000 d99e a4000000'}.get(
        ctype, '8986 a4000000 8d86 a4000000')
    tail = op(result)+b'\xeb'
    if code[done:-1] != tail or done+len(tail)+1 != len(code) or len(code)+code[-1]-256 != 27:
        return
    return (setter[0], setter[1]+(origin if setter[0] == 'call' else 0)), \
        (getter[0], getter[1]+(origin if getter[0] == 'call' else 0))


# Integral types of one width convert without an instruction, so an int binding can call an unsigned setter.
_SAME = {'int': 'ij', 'U32': 'ji', 'bool': 'b', 'float': 'f'}
_PLAIN = {'i': 'int', 'j': 'unsigned int', 'b': 'bool', 'f': 'float'}


def _accessor(ev, table, call, ctype, code=None):
    """(class or None for the view, declaration, name, parameter code) of one call, from the original names.

    A virtual call names the function in the slot of the original table of the class; a direct call names
    its target. A setter (no code given) takes a type of the width of the property, a getter nothing and
    returns the type of its setter.
    """
    kind, value = call
    if kind == 'virtual':
        found = ev.slot(table, value)
    else:
        target = ev.unique.get(value)
        found = target and target.kind == 2 and ev.unique.get(target.name) is target and (
            target, _method(target.name))
    if not found or not found[1]:
        return
    const, scope, name, params = found[1]
    if scope[:3] != ['dice', 'hfe', 'world'] or (params != 'v' if code else params not in _SAME[ctype]):
        return
    if kind == 'call' and (len(scope) != 4 or not code and const):
        return
    decl = (f'{_PLAIN[code]} {name}()'+(' const' if const else '')+';' if code else f'void {name}({_PLAIN[params]});')
    return (None if kind == 'virtual' else scope[3]), ('virtual ' if kind == 'virtual' else '')+decl, name, params


def _name(decl):
    found = re.search(r'(\w+)\(', decl)
    return found[1] if found else None


def _virtuals(ev, candidates, methods):
    """Accessors called on the object of the lookup, through its virtual table or directly.

    The names come from the original: the function in the slot of the table of the class, or the target of
    a direct call. The setter and the getter pair by name. A view whose slots disagree has no table, and
    neither has a view with a projected field layout, whose offsets do not count a table pointer. The
    declared table keeps only the slots read; the others are unnamed placeholders.
    """
    tables, users = defaultdict(dict), []
    for row, view, table, query, calls in candidates:
        found = _accessor(ev, table, calls[0], row['result'])
        found = found and (found, _accessor(ev, table, calls[1], row['result'], found[3]))
        if not found or not found[1]:
            continue
        (sv, sdecl, setter, _), (gv, gdecl, getter, _) = found
        suffix = setter[3:]
        if not setter.startswith('set') or not suffix or getter not in ('get'+suffix, 'is'+suffix, 'has'+suffix):
            continue
        slots = {call[1]: decl for call, decl in zip(calls, (sdecl, gdecl)) if call[0] == 'virtual'}
        if slots and tables[view] is not None:
            if any(tables[view].get(k, v) != v for k, v in slots.items()):
                tables[view] = None
            else:
                tables[view].update(slots)
        members = [(cls, decl) for cls, decl in ((sv, sdecl), (gv, gdecl)) if cls]
        users.append((row, view, query, sv or view, gv or view, setter, getter, bool(slots), members))
    direct = defaultdict(set)
    for *_, members in users:
        for cls, decl in members:
            direct[cls].add(_name(decl))
    for view, table in sorted(tables.items()):
        named = {_name(decl) for decl in ev.members.get(view, ())} | direct[view]
        if table and view not in ev.fields and not named & {_name(decl) for decl in table.values()}:
            lines = ['// unresolved virtual table: only the named slots are read from the original.']
            for slot in range(0, max(table)+4, 4):
                lines.append(table.get(slot, f'virtual void unresolvedSlot{slot // 4}();'))
            ev.virtuals[view] = lines
    for row, view, query, sv, gv, setter, getter, virtual, members in users:
        if virtual and view not in ev.virtuals:
            continue
        for cls, decl in members:
            ev.members[cls].add(decl)
        ctype = _TYPES[row['result']]
        cast = 'static_cast' if ',' in query else 'reinterpret_cast'
        methods[row['number']] += _execute(ctype, f'{cast}<{sv}*>({query})->{setter}(argument)',
                                           f'{cast}<{gv}*>({query})->{getter}()')


_CLASS = re.compile(r'(?m)^class\s+([A-Za-z]\w*Template)\s*:[^;{}]*\{', re.ASCII)
_FIELD = re.compile(
    r'(?m)^[ \t]*(?:/\*\s*(?:ELF\s+)?\+?(0x[\da-fA-F]+|\d+)(?:\s*/\s*PE\s+\+?0x[\da-fA-F]+)?\s*\*/\s*)?'
    r'(bool|float|int|unsigned int)\s+([A-Za-z]\w*)(?:\[([1-9]\d{0,2})\])?\s*;'
    r'(?:[ \t]*//\s*\+(0x[\da-fA-F]+)\b)?', re.ASCII)


def _members(clean, start):
    """Stop at the actual closing brace and exclude nested types and function locals."""
    cursor, depth, spans = start, 0, []
    for token in re.finditer(r'[{}]', clean[start:]):
        pos = start+token.start()
        if not depth:
            spans.append((cursor, pos))
            if token[0] == '}':
                return spans
        depth += 1 if token[0] == '{' else -1
        if not depth:
            cursor = pos+1
    return []


def _layouts(headers, wanted):
    """Keep scalar and fixed array fields with an explicit reference offset in the named class."""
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
                layouts[name] = ({}, '')
                continue
            spans = _members(clean, cls.end())
            fields = {}
            # A nested class can declare an identically named getter. Only use
            # top-level methods with a single brace pair as accessor evidence.
            accessors = [clean[start:next_start] for (start, pos), (next_start, _) in zip(spans, spans[1:])
                         if clean[pos:next_start].count('{') == 1]
            layouts[name] = fields, '\n'.join(accessors)
            for start, stop in spans:
                for hit in _FIELD.finditer(text, start, stop):
                    mark = hit[1] or hit[5]
                    if not mark or (hit[1] and hit[5]) or clean[hit.start(3):hit.end(3)] != hit[3]:
                        continue
                    offset = int(mark, 16 if mark.startswith('0x') else 10)
                    fields[offset] = None if offset in fields else (hit[2], hit[3], int(hit[4] or 0))
    return layouts


def _registered(reference, cls, query, row, slot):
    """Match the named reference receiver to the very lookup recovered from both arms."""
    form = (r'\bBF2_CONSOLE_FIELD\(\s*'+re.escape(row['name'])+r',\s*'+re.escape(row['result'])
            +r',\s*(\w+)\(\),\s*'+slot+r'\s*,')
    names = re.findall(form, reference, re.ASCII)
    if len(names) != 1:
        return False
    lookup = re.escape(query).replace(r'\ ', r'\s*')
    receiver = (r'\b'+cls+r'\s*\*\s*'+names[0]+r'\(\)\s*\{\s*return\s+static_cast<'+cls+r'\*>'
                +r'\(\s*'+lookup+r'\s*\);\s*\}')
    return len(re.findall(receiver, reference, re.ASCII)) == 1


def _binding(fields, body, reference, row, offset, cls, query):
    """An indexed property needs a bounded element and a named reference to that same element."""
    ctype = _TYPES[row['result']]
    stride = 1 if ctype == 'bool' else 4
    leaf = row['name'].split('.')[-1]
    matches = []
    for base, field in fields.items():
        if not field or field[0] != ctype:
            continue
        _, name, count = field
        index, extra = divmod(offset-base, stride)
        if extra or not 0 <= index < (count or 1):
            continue
        expr = name+(f'[{index}]' if count else '')
        if count:
            if any(base < other < base+count*stride for other in fields):
                continue
            # One registration spelling identifies an array element directly. Other
            # properties have a pair of trivial, inlined accessors in this class.
            suffix = re.escape(leaf[:1].upper()+leaf[1:])
            slot = re.escape(expr)
            getter = r'\b'+ctype+r'\s+get'+suffix+r'\(\)\s*const\s*\{\s*return\s+'+slot+r'\s*;\s*\}'
            setter = r'\bvoid\s+set'+suffix+r'\('+ctype+r'\s+(\w+)\)\s*\{\s*'+slot+r'\s*=\s*\1\s*;\s*\}'
            named = re.search(getter, body) and re.search(setter, body)
        else:
            named = name.removeprefix('m_').lower() == leaf.lower()
        if not named and not _registered(reference, cls, query, row, re.escape(expr)):
            continue
        matches.append((base, field, expr))
    if len(matches) == 1:
        return matches[0]


def _project(ev, trials, methods):
    """Project corroborated fields only. These declarations are never promotable."""
    unresolved = set()
    layouts = _layouts(ev.headers, trials) if trials else {}
    for name, candidates in trials.items():
        layout, body = layouts.get(name, ({}, ''))
        projected = {}
        supported = []
        for offset, row, query in candidates:
            bound = _binding(layout, body, ev.reference, row, offset, name, query)
            if bound:
                base, field, expr = bound
                projected[base] = field
                supported.append((field[0], row, query, expr))
        # A conflicting set of offsets invalidates the entire layout.
        cursor = 0
        members = ['// unresolved layout: only the named fields have matching read and write offsets.']
        if not projected or len({field[1] for field in projected.values()}) != len(projected):
            continue
        for offset, (ctype, member, count) in sorted(projected.items()):
            if offset < cursor:
                break
            if offset > cursor:
                members.append(f'unsigned char m_unresolved{cursor}[{offset-cursor}];')
            suffix = f'[{count}]' if count else ''
            members.append(ctype+' '+member+suffix+';')
            cursor = offset+(1 if ctype == 'bool' else 4)*(count or 1)
        else:
            ev.fields[name] = members
            for ctype, row, query, expr in supported:
                cast = 'static_cast' if query.startswith('getActiveTemplateComponent') else 'reinterpret_cast'
                field = f'{cast}<{name}*>({query})->{expr}'
                methods[row['number']] += _execute(ctype, field+' = argument', field)
                unresolved.add(row['number'])
    return unresolved


def generate(image, owner, selected, headers, reference=None):
    """Return declarations, supported class hooks and unresolved layout users."""
    ev = _Evidence(image, owner, headers, reference)
    methods = {}
    trials = defaultdict(list)
    virtual = []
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
            execute = ev.hook(row, 'executeObjectMethod')
            offset = _field_offset(*execute, origin, code, row['result'] == 'bool')
            if offset and re.search(r'\bCID_'+name+r'\b', ev.reference):
                trials[name].append((offset, row, query))
            elif not offset and (calls := _calls(*execute, origin, code, row['result'])):
                # A class lookup and a two-ID lookup return the implementation of the class they name, so
                # that class is the view and its table is read. A one-ID component lookup returns the
                # interface: its view is the interface, and the table read is that of the class of the same
                # name without the I, where the original's type information places the interface at its start.
                table = name
                if query.startswith('getActiveTemplateComponent(') and ',' not in query:
                    table = name[1:] if ev.primary(name[1:], name) else None
                virtual.append((row, name, table, query, calls))
        if body:
            methods[row['number']] = body
    unresolved = _project(ev, trials, methods)
    _virtuals(ev, virtual, methods)
    lines = sorted(ev.declarations)
    for name in sorted(ev.members.keys() | ev.fields.keys() | ev.virtuals.keys()):
        base = ' : public IPortalManager' if name == 'PortalManager' else ''
        lines.append('class '+name+base+'\n{\npublic:')
        lines.extend('    '+decl for decl in ev.virtuals.get(name, ()))
        lines.extend('    '+decl for decl in sorted(ev.members[name]))
        lines.extend('    '+decl for decl in ev.fields.get(name, ()))
        lines.append('};')
    return ''.join(line+'\n' for line in lines), methods, unresolved
