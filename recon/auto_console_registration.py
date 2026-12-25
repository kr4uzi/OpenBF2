"""Project registration only for scalar properties with checked initializer evidence."""
from collections import defaultdict
from contextlib import closing
from hashlib import sha256
import re

from match.layout import derive
from . import auto_console_inventory as inventory, auto_plan, disasm
from .config import ReconError


_DEFAULTS = '_ZN4dice3hfe23SetConsoleClassDefaultsC1EPKcjh'
_INSERT = '_ZNSt4listIPN4dice3hfe13ConsoleObjectESaIS3_EE6insertESt14_List_iteratorIS3_RS3_PS3_ERKS3_'
_STRING = '_ZNSsC1EPKcRKSaIcE'
_COMPARE = '_ZNKSs7compareEPKc'
_MEMBERS = '''    static const char* mDefaultStaticObjectName;
    static const char* mDefaultDynamicObjectName;
    static unsigned int mDefaultAccess;
    static unsigned char mDefaultCategory;
'''
_DECLARATIONS = '''class SetConsoleClassDefaults
{
public:
    SetConsoleClassDefaults(const char* objectName, unsigned int access, unsigned char category);
};
'''


def _word(raw):
    return int.from_bytes(raw, 'little')


def _destination(code):
    """The supported stores address a global, a frame local or an outgoing argument."""
    mode = code[1] & 0xc7
    if mode == 5 and len(code) == 6:
        return _word(code[2:])
    if (mode, len(code)) in ((0x45, 3), (0x85, 6)):
        return 'frame', int.from_bytes(code[2:], 'little', signed=True)
    if mode == 4 and code[2:] == b'\x24':
        return 'arg', 0
    if mode == 0x44 and len(code) == 4 and code[2] == 0x24:
        return 'arg', code[3]


def _step(code, registers, stores):
    """Recognize only straight-line moves used to set up the binding and the list call."""
    op = code[0]
    if 0xb8 <= op <= 0xbf and len(code) == 5:
        registers[op-0xb8] = _word(code[1:])
    elif op == 0x31 and len(code) == 2 and code[1] >= 0xc0 and code[1] & 7 == (code[1] >> 3) & 7:
        registers[code[1] & 7] = 0
    elif op == 0xa1 and len(code) == 5:
        registers[0] = ('load', _word(code[1:]))
    elif op == 0x8b and len(code) == 6 and code[1] & 0xc7 == 5:
        registers[(code[1] >> 3) & 7] = ('load', _word(code[2:]))
    elif code[:2] == b'\x0f\xb6' and len(code) == 7 and code[2] & 0xc7 == 5:
        registers[(code[2] >> 3) & 7] = ('byte', _word(code[3:]))
    elif op == 0x8d and len(code) >= 3 and code[1] & 0xc7 in (0x45, 0x85):
        registers[(code[1] >> 3) & 7] = _destination(code)
    elif code[:2] == b'\xc6\x05' and len(code) == 7:
        stores[_word(code[2:6])] = ('byte value', code[-1])
    elif op == 0xc7 and len(code) >= 7 and not code[1] & 0x38:
        stores[_destination(code[:-4])] = _word(code[-4:])
    elif op == 0x89 and len(code) >= 2 and code[1] < 0xc0:
        stores[_destination(code)] = registers.get((code[1] >> 3) & 7)
    elif op in (0xa2, 0xa3) and len(code) == 5:
        stores[_word(code[1:])] = registers.get(0)
    elif op == 0x88 and len(code) == 6 and code[1] & 0xe7 == 5:
        stores[_word(code[2:])] = registers.get((code[1] >> 3) & 3)
    elif code != b'\x83\xec\x04':
        return False
    return None not in stores


def _calls(instructions, origin):
    """Yield snapshots at direct calls. Do not mix values across branches or unknown effects."""
    targets, decoded = inventory._decoded(instructions)
    regs, stores = {}, {}
    for i, (offset, code) in enumerate(decoded):
        if offset in targets:
            regs, stores = {}, {}
        if code[0] == 0xe8 and len(code) == 5:
            address = (origin+offset+5+_word(code[1:])) & 0xffffffff
            yield address, stores, i
            regs = {k: v for k, v in regs.items() if k in (3, 6, 7)}
            stores = {}
        elif not _step(code, regs, stores):
            regs, stores = {}, {}


def _conversion(instructions, index, obj):
    """Check that the result of compare becomes zero on equality and minus one otherwise."""
    parts = [bytes.fromhex(x['bytes']) for x in instructions[index+1:index+8]]
    # Register housekeeping interleaved with test / sete / movzx / dec / store.
    parts = [p for p in parts if p[:2] != b'\x8b\x55' and p not in
             (b'\x8d\x4a\xf4', b'\x89\xda', b'\x89\x34\x24')]
    if parts[:3] == [b'\x85\xc0', b'\x0f\x94\xc0', b'\x31\xf6']:
        parts.pop(2)
    return parts[:5] == [b'\x85\xc0', b'\x0f\x94\xc0', b'\x0f\xb6\xc0', b'\x48',
                         b'\xa3'+(obj+120).to_bytes(4, 'little')]


def _defaults(image, calls, callee):
    """Read the actual object name, access and category passed to each local defaults object."""
    groups = defaultdict(list)
    for address, values, _ in calls:
        if address == callee:
            target, literal, access, category = (values.get(('arg', n)) for n in (0, 4, 8, 12))
            name = inventory._literal(image, literal) if isinstance(literal, int) else None
            if (name and re.fullmatch('[a-zA-Z_][a-zA-Z0-9_]*', name)
                    and access in (1, 2) and category in range(256)):
                groups[target].append((name, access, category))
    return {k: v[0] for k, v in groups.items() if len(v) == 1}


def _constructors(image, instructions, calls, insert, list_address):
    """Associate insert(end(), this) with the following argument conversion in the same expansion."""
    groups = defaultdict(list)
    for i, (target, fields, _) in enumerate(calls):
        if target != insert or fields.get(('arg', 4)) != list_address or i+2 >= len(calls):
            continue
        end, instance = (fields.get(('arg', n)) for n in (8, 12))
        if (not all(isinstance(a, tuple) and a[0] == 'frame' for a in (end, instance))
                or fields.get(end) != ('load', list_address)):
            continue
        obj = fields.get(instance)
        create, args, _ = calls[i+1]
        compare, test, index = calls[i+2]
        literal = test.get(('arg', 4))
        if (not isinstance(obj, int) or obj > 0xffffffff-120
                or image.plt.get(create) != _STRING or image.plt.get(compare) != _COMPARE
                or not isinstance(literal, int) or inventory._literal(image, literal) != 'std::string'
                or not args.get(('arg', 0)) or args[('arg', 0)] != test.get(('arg', 0))
                or args.get(('arg', 4)) != args.get(obj+80) or not _conversion(instructions, index, obj)):
            continue
        groups[obj].append({**fields, obj+80: args.get(obj+80)})
    return {k: v[0] for k, v in groups.items() if len(v) == 1}


def _name(symbol, prefix):
    if symbol.name.startswith(prefix):
        part = re.fullmatch(r'([1-9][0-9]{0,2})([A-Za-z][A-Za-z0-9_]*)E', symbol.name[len(prefix):])
        if part and len(part[2]) == int(part[1]):
            return part[2]


def _constructor(row, name, dynamic):
    result = row['result']
    return f'''    ConsoleClass{row['number']}()
    {{
        m_type = 1;
        m_objectName = mDefault{'Dynamic' if dynamic else 'Static'}ObjectName;
        m_functionName = "{row['name']}";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "{result}";
        m_hasReturnValue = false;
        m_isDynamic = {'true' if dynamic else 'false'};
        {name}.push_back(this);
        m_argTypes[0] = "{result}";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }}
'''


def _dynamic(image, fields, symbol, row, globals_):
    """Confirm names, type literals, arity, default reads and both byte flags for this object."""
    address = symbol.value
    if (row['kind'] != 1 or row['min_args'] != 0 or row['max_args'] != 1
            or row['result'] not in ('bool', 'int', 'float', 'U32') or row['arguments'] != [row['result']]
            or symbol.size != (164 if row['result'] == 'bool' else 168)
            or not row['name'] or not inventory._fields(image, fields, symbol).items() <= row.items()
            or fields.get(address+160) != ('byte value', 0)
            or fields.get(address+16) != ('load', globals_['Access'])
            or fields.get(address+20) != ('byte', globals_['Category'])):
        return
    for value, name in enumerate(('StaticObjectName', 'DynamicObjectName')):
        if fields.get(address+161) == ('byte value', value) and fields.get(address+8) == ('load', globals_[name]):
            return bool(value)


def plan(config, image, owner, selected):
    """Supply private fragments. Unsupported classes retain their original unresolved markers."""
    result = dict(declarations='', members='', base_members='', preamble='', before={}, list_name='',
                  constructors={}, unsupported={}, registration={})
    numbers = [r['number'] for r in selected]
    if (not numbers or any(type(n) is not int or n <= 0 for n in numbers)
            or numbers != sorted(set(numbers)) or any(owner['classes'].get(r['number']) != r for r in selected)):
        raise ReconError('invalid console registration selection')

    def blocked(why):
        result['unsupported'] = dict.fromkeys(numbers, why)
        return result

    anchor = owner['anchor']
    if not owner['deterministic'] or anchor and owner['anonymous'] != '_GLOBAL__N_'+anchor:
        return blocked('unresolved anonymous namespace')
    scope = tuple(map(int, owner['unit'].split(':')))
    scoped = [s for s in image.symtab if s.scope == scope]
    prefix = '_ZN'+''.join(str(len(s))+s for s in owner['namespace'].split('::')+[owner['anonymous']])
    # Each defaults declaration introduces a new group. Require both the file
    # record order and increasing, non-overlapping storage in the same section.
    instances = {}
    previous = None
    for symbol in scoped:
        if symbol.kind != 1 or not (name := _name(symbol, prefix)):
            continue
        if (name in instances or not 0 < symbol.section < len(image.sections)
                or image.section(symbol.section).kind != 8 or image.section(symbol.section).flags & 7 != 3
                or previous and (previous.section != symbol.section or previous.value+previous.size > symbol.value)):
            return blocked('ambiguous binding storage order')
        instances[name] = previous = symbol
    lists = [(n, s) for n, s in instances.items() if n.endswith('List') and s.size == 4]
    init = [r for r in derive(image)[0] if r['unit_index'] == scope[1] and r['unit_table'] == scope[0]
            and r['name'] == inventory._INIT and r['unit_basis'] == 'record' and r['unit'] == owner['file']]
    entry = [s for s in scoped if s.kind == 2 and s.name.startswith('_GLOBAL__I_')
             and anchor in (None, s.name.removeprefix('_GLOBAL__I_'))]
    if len(init) != 1 or len(entry) != 1 or len(lists) != 1:
        return blocked('missing or ambiguous owner initializer or binding list')
    init, = init
    (list_name, registry), = lists
    db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=sha256(image.data).hexdigest())
    if db is None:
        return blocked('missing disassembly')
    with closing(db):
        instructions = inventory._instructions(db, image, init)
    if not instructions:
        return blocked('incomplete initializer listing')
    calls = list(_calls(instructions, init['address']))
    globals_ = {}
    expected = {_DEFAULTS: 'defaults', _INSERT: 'insert'}
    for name in ('StaticObjectName', 'DynamicObjectName', 'Access', 'Category'):
        member = 'mDefault'+name
        expected['_ZN4dice3hfe13ConsoleObject'+str(len(member))+member+'E'] = name
    for symbol in image.symtab:
        if symbol.name in expected and 0 < symbol.section < len(image.sections):
            key = expected[symbol.name]
            is_call = key in ('defaults', 'insert')
            if (key in globals_ or not symbol.binding or symbol.kind != (2 if is_call else 1)
                    or is_call and not image.section(symbol.section).flags & 4
                    or not is_call and symbol.size != (1 if key == 'Category' else 4)):
                return blocked('ambiguous registration dependency')
            globals_[key] = symbol.value
    if len(globals_) != len(expected):
        return blocked('missing registration dependency')
    defaults = _defaults(image, calls, globals_['defaults'])
    properties = _constructors(image, instructions, calls, globals_['insert'], registry.value)
    setters = sorted((s.index, n, s) for n, s in instances.items() if n.endswith('SetConsoleClassDefaults'))
    if not setters or any(s.value not in defaults for _, _, s in setters) or len(defaults) != len(setters):
        return blocked('incomplete defaults calls')
    current = None
    for row in selected:
        number = row['number']
        obj = instances.get('consoleObject'+str(number))
        if not obj or inventory._key(obj) != row['object'] or obj.size != row['size']:
            result['unsupported'][number] = 'unresolved local instance'
            continue
        dynamic = _dynamic(image, properties.get(obj.value, {}), obj, row, globals_)
        if dynamic is None:
            result['unsupported'][number] = 'unresolved list insertion or property initialization'
            continue
        earlier = [(name, s) for i, name, s in setters if i < obj.index]
        if not earlier:
            result['unsupported'][number] = 'missing defaults'
            continue
        name, setter = earlier[-1]
        values = defaults.get(setter.value)
        if (not values or setter.size != 1 or not registry.value < setter.value < obj.value
                or not name.startswith(values[0])):
            result['unsupported'][number] = 'unresolved defaults'
            continue
        if current != name:
            label, access, category = values
            result['before'][number] = f'static SetConsoleClassDefaults {name}("{label}", {access}, {category});\n'
            current = name
        result['constructors'][number] = _constructor(row, list_name, dynamic)
    if result['constructors']:
        result.update(declarations=_DECLARATIONS, members=_MEMBERS, list_name=list_name,
                      preamble=f'static std::list<ConsoleObject*> {list_name};\n',
                      registration={inventory._INIT: f"{scope[0]}:{init['symbol_index']}",
                                    entry[0].name: inventory._key(entry[0])})
    return result
