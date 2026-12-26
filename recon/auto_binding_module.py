"""Reconstruct complete registry modules for a fresh, bounded console owner trial."""
from contextlib import closing
from hashlib import sha256
import re
from textwrap import dedent, indent

from match.layout import derive
from . import (auto_console_inventory, auto_console_registration, auto_headers, auto_receiver_layout,
               build, disasm, emission, source, type_declarations, type_evidence, type_inventory)
from .config import ReconError


def _scope(name):
    return ''.join(str(len(s))+s for s in name.split('::'))


def _macro(text, name):
    """Only one literal expansion, checked against its complete expected body by each caller."""
    raw, = re.findall(r'(?m)^#define '+re.escape(name)+r'[ \t]+\\\r?\n'
                      r'((?:[^\n]*\\\r?\n)*[^\n]*)', source.masked(text))
    return dedent(re.sub(r'[ \t]*\\\r?\n', '\n', raw)).strip()


def _reference_names(scope):
    return ['_ZN'+scope+n for n in ('6addRefEv', '6getRefEv', '7releaseEv')]+['_ZNK'+scope+'14queryInterfaceEj']


class _Evidence:
    def __init__(self, image, db, unit):
        self.image = image
        self.db = db
        self.types = type_evidence.TypeEvidence(image)
        self.layout = derive(image)[0]
        self.scope = tuple(map(int, unit.split(':')))
        self.emitted = {r['name'] for r in self.layout if r['binding'] == 'weak'
                        and r['unit_basis'] in ('anchored', 'bounded') and not r['unit_candidates']
                        and (r['symbol_table'], r['emitted_index']) == self.scope}

    def instructions(self, row):
        return auto_console_inventory._instructions(self.db, self.image, row)

    def initialization(self):
        """Recover store order only in the same straight-line list insertion as the registration."""
        init, = [r for r in self.layout if r['name'] == auto_console_inventory._INIT
                 and r['unit_basis'] == 'record' and (r['unit_table'], r['unit_index']) == self.scope]
        insert, = self.image.functions[auto_console_registration._INSERT]
        for target, fields, _ in auto_console_registration._calls(self.instructions(init), init['address']):
            if target == insert.value:
                yield fields

    def constructs(self, point):
        """Verify new(8), the complete module address point and the reference count."""
        section, = [s for s in self.image.sections if s.name == '.text']
        pattern = (rb'\xc7\x04\x24\x08\0\0\0\xe8(.{4})\xc7\0'+re.escape(point.to_bytes(4, 'little'))
                   +rb'\xc7\x40\x04\x01\0\0\0')
        site, = re.finditer(pattern, self.image.bytes(self.image.sections.index(section), 0, section.size), re.S)
        address = section.address+site.start()
        caller, = [r for r in self.layout if r['address'] <= address
                   and address+len(site[0]) <= r['address']+r['size']]
        starts = {i['offset']+caller['address']-address for i in self.instructions(caller)}
        target = (address+12+int.from_bytes(site[1], 'little', signed=True)) & 0xffffffff
        return {0, 7, 12, 18} <= starts and self.image.plt.get(target) == '_Znwj'


def _initializers(text, evidence, family):
    """The function name precedes the derived vptr in each confirmed insertion."""
    name, = re.findall(r'(?m)^static std::list<ConsoleObject\*> (\w+);$', text)
    calls = list(evidence.initialization())
    header = 'class ConsoleObjectBaseImpl : public ConsoleObject\n{\n'
    if text.count(header) != 1:
        return
    text = text.replace(header, header+'protected:\n'
                        '    ConsoleObjectBaseImpl(const char* objectName, const char* functionName)\n'
                        '        : m_objectName(objectName), m_functionName(functionName) {}\n')
    for row in family['classes'].values():
        obj = evidence.image.symtab[int(row['object'].split(':')[1])]
        p = obj.value
        fields, = [f for f in calls if p in f and f.get(f.get(('arg', 12))) == p]
        order = list(fields)
        cls = family['namespace']+'::'+family['anonymous']+'::ConsoleClass'+str(row['number'])
        table, = evidence.types.objects['_ZTVN'+_scope(cls)+'E']
        if (build.record_key(obj) != row['object'] or fields[p] != table.value+8
                or auto_console_inventory._literal(evidence.image, fields[p+12]) != row['name']
                or order.index(p+12) >= order.index(p) or order.index(p+161) >= order.index(p+160)
                or fields[p+160] != ('byte value', 0) or fields[p+161] not in (('byte value', 0), ('byte value', 1))):
            return
        old = auto_console_registration._constructor(row, name, fields[p+161] == ('byte value', 1))
        if text.count(old) != 1:
            return
        new, flags = re.subn(r'(        m_hasReturnValue = false;\n)(        m_isDynamic = \w+;\n)', r'\2\1', old)
        new, names = re.subn(r'(    \{\n        m_type = 1;)\n        m_objectName = (\w+);\n'
                             r'        m_functionName = ("[^"]+");', r'        : ConsoleObjectBaseImpl(\2, \3)\n\1', new)
        if flags != 1 or names != 1:
            return
        text = text.replace(old, new)
    return text.encode()


def _table(evidence, names):
    """Only unambiguous single public inheritance with one complete primary vtable."""
    table = evidence.types.describe('_ZTVN'+_scope(names[0])+'E')
    key = table['type']
    for i, name in enumerate(names):
        node = table['hierarchy'][key]
        if node['name'] != '_ZTIN'+_scope(name)+'E':
            raise ValueError('inconsistent class hierarchy')
        if i+1 < len(names):
            base, = node['bases']
            if not base['public'] or base['offset']:
                raise ValueError('unsupported inheritance')
            key = base['type']
        elif node['bases']:
            raise ValueError('incomplete hierarchy')
    group, = table['groups']
    methods = []
    for slot in group['slots']:
        target, = slot['targets']
        methods.append(target['name'])
    return group['address_point'], methods


def _factory_site(evidence, name, table):
    """Observe the guard, allocation, constructor, query and release in the linked factory."""
    from . import auto_console_dispatch as dispatch
    image = evidence.image
    tag = str(len(name))+name
    prefix = dispatch._WORLD
    factory = prefix+'12ClassFactoryINS1_'+tag+'EE6createEjPNS0_5IBaseE'
    addr, code = auto_receiver_layout._definition(image, factory, 2)
    start, body = auto_receiver_layout._definition(image, prefix+tag+'C1Ev', 1)
    op = bytes.fromhex
    if (factory not in evidence.emitted or len(code) != 89 or code[:10] != op('5589e583ec18895df88b')
            or code[10:17] not in [op(s+'0c8975fc85'+test) for s, test in (
                ('45', 'c0'), ('4d', 'c9'), ('55', 'd2'), ('5d', 'db'))]
            or code[17:35] != op('740d31c08b5df88b75fc89ec5dc390c70424')
            or code[39] != 0xe8 or image.plt.get(dispatch._target(addr, code, 39)) != '_Znwj'
            or code[44:50] != op('89042489c3e8') or dispatch._target(addr, code, 49) != start
            or code[54:] != op('8b45088b13891c2489442404ff520c85c089c6740489f0ebc68b03891c24ff5008ebf2')
            or not body.startswith(op('5589e557565383ec')) or len(body) < 18
            or not 0 < body[8] <= 124 or body[8] % 4 or body[9:18] != op('8b7d08c707')+table.to_bytes(4, 'little')):
        raise ValueError('unsupported factory')
    ctor, = [r for r in evidence.layout if r['address'] == start and r['name'] == prefix+tag+'C1Ev']
    return int.from_bytes(code[35:39], 'little'), [bytes.fromhex(i['bytes']) for i in evidence.instructions(ctor)]


def _fields(image, projected, primary, size, body):
    """Cross-check annotations with individual stores and both accessors for each property."""
    scope = _scope(primary['name'])
    if not primary['fields'] or primary['fields'][0]['name'] != 'm_refCount':
        return False
    offset = 4
    expected = []
    for field in primary['fields']:
        if field['offset'] != offset or offset > 127:
            return False
        typ, member = field['type'], field['name']
        displacement = bytes([offset])
        if re.fullmatch(r'std::(?:map|set|vector)<[\w:<>*, ]+>', typ):
            # The IA-32 trees and vector each occupy three words. Every
            # first word is initialized, and the complete size is checked below.
            if body.count(b'\xc7\x47'+displacement+b'\0'*4) != 1:
                return False
            offset += 12
            continue
        if typ not in ('int', 'bool') or not re.fullmatch(r'm_[a-z]\w*', member, re.ASCII):
            return False
        is_bool = typ == 'bool'
        counter = member == 'm_refCount'
        value = int(counter).to_bytes(1 if is_bool else 4, 'little')
        store = (b'\xc6' if is_bool else b'\xc7')+b'\x47'+displacement+value
        if body.count(store) != 1 or counter and (is_bool or offset != 4):
            return False
        suffix = 'Ref' if counter else member[2].upper()+member[3:]
        get = 'get'+suffix
        getter = ('_ZN' if counter else '_ZNK')+scope+str(len(get))+get+'Ev'
        _, read = auto_receiver_layout._definition(image, getter, 2 if counter else 1)
        if read != bytes.fromhex('5589e58b45085d'+('0fb640' if is_bool else '8b40'))+displacement+b'\xc3':
            return False
        if not counter:
            put = 'set'+suffix
            setter = '_ZN'+scope+str(len(put))+put+('Eb' if is_bool else 'Ei')
            _, write = auto_receiver_layout._definition(image, setter, 1)
            if write != bytes.fromhex('5589e58b550c8b4508'+('8850' if is_bool else '8950'))+displacement+b'\x5d\xc3':
                return False
            expected.extend([typ+' '+get+'() const;', 'void '+put+'('+typ+');'])
        offset += 4
    methods = re.findall(r'(?m)^    (.*;)$', projected)
    return bool(expected) and sorted(methods) == sorted(expected) and offset == size


def _factory(text, evidence, family, headers):
    """Replace the registry declaration only when a complete direct receiver is available."""
    ns = family['namespace']+'::'
    prototype = 'template<class T> struct ClassFactory\n{\n    static IBase* create(unsigned int, IBase*);\n};'
    if ns != 'dice::hfe::world::' or text.count(prototype) != 1:
        return
    name, = re.findall(r'&ClassFactory<(\w+)>::create', text)
    projected, = re.findall(r'(?ms)^class I\w+ : public IBase \{\};\nclass '+name+
                            r' : public I\w+\n\{\npublic:\n[^{}]*^\};', text)
    base, = re.findall(r'class (\w+) : public IBase ', projected)
    data, = [v for k, v in headers.items() if k.endswith('/'+name+'.h')]
    declarations = type_declarations.analyze(data.decode('utf-8-sig'))['declarations']
    primary, = [d for d in declarations if d['name'] == ns+name]
    parent, = [d for d in declarations if d['name'] == ns+base]
    for cls, supertype in ((primary, base), (parent, 'IBase')):
        if cls['issues'] or cls['bases'] != [dict(name=supertype, public=True, virtual=False)]:
            return
    parent_methods = [v['name'].replace('~'+base, '~'+name) for v in parent['virtuals']]
    members = [v['name'] for v in primary['virtuals']]
    if (parent['fields'] or len(set(members)) != len(members)
            or members != ['addRef', 'getRef', 'release', 'queryInterface']+parent_methods):
        return
    point, methods = _table(evidence, (ns+name, ns+base, 'dice::hfe::IBase'))
    labels = []
    for row in primary['virtuals']:
        member = row['name']
        prefix = ('_ZNK' if row['const'] else '_ZN')+_scope(ns+name)
        if member == '~'+name:
            labels.extend([prefix+'D1Ev', prefix+'D0Ev'])
        else:
            labels.append(prefix+str(len(member))+member+'E')
    if (methods[:4] != _reference_names(_scope(ns+name)) or len(labels) != len(methods)
            or not all(a.startswith(b) for a, b in zip(methods, labels))):
        return
    size, body = _factory_site(evidence, name, point)
    if not _fields(evidence.image, projected, primary, size, body):
        return
    source_text = auto_headers._clean(data).strip()
    (full, storage), = re.findall(r'(?s)namespace dice \{\s*namespace hfe \{\s*namespace world \{\s*'
                                 r'([^#]*?)\s*extern IBase\* (\w+);\s*\}\s*\}\s*\}\s*#endif', source_text)
    if family['anchor'] != '_ZN'+_scope(ns+storage)+'E':
        return
    # Nested records may remain incomplete only for pointer-only dependencies.
    for entry in re.finditer(r'(?ms)^    struct (\w+)\n    \{\n.*?^    \};', full):
        rest = full.replace(entry[0], '')
        if re.search(r'\b'+entry[1]+r'\b(?!\s*\*)', rest):
            return
        full = full.replace(entry[0], '    struct '+entry[1]+';')
    standalone = full.replace('virtual ~'+base+'() {}', '')
    if (type_declarations.analyze(full)['issues'] or emission._DIAGNOSTIC.search(full)
            or re.search(r'\)\s*(?:const\s*)?\{|\b(?:extern|inline|static|friend|template|operator)\b', standalone)):
        return
    full = '\n'.join(l.rstrip() for l in full.splitlines() if l.strip())
    full += '\ntypedef char check_sizeof_'+name+'[(sizeof('+name+') == '+str(size)+') ? 1 : -1];'
    template = _macro(headers['Core/ClassFactory.h'].decode('utf-8-sig'), 'DICE_HFE_CLASSFACTORY_TEMPLATE')+';'
    if re.sub(r'\s+', '', template) != (
            'template<typenameT>structClassFactory{static::dice::hfe::IBase*create(unsignedintiid,'
            '::dice::hfe::IBase*outer){if(outer)return0;T*object=newT;::dice::hfe::IBase*result='
            '(::dice::hfe::IBase*)object->queryInterface(iid);if(!result)object->release();returnresult;}};'):
        return
    # A const reference in the outer namespace may use an incomplete declaration.
    # Its linked spelling is authoritative even when the pinned header aliases it.
    for length, referred in sorted(set(re.findall(r'RKNS0_(\d+)(\w+)E', '\n'.join(methods)))):
        if (str(len(referred)) != length or not re.search(r'\b'+referred+r'\s*&', full)
                or re.search(r'\b'+referred+r'\b(?!\s*&)', full)):
            return
        text = text.replace('class IBase\n', 'struct '+referred+';\nclass IBase\n')
    includes = ''.join('#include <'+n+'>\n' for n in ('map', 'set') if 'std::'+n+'<' in full)
    return (includes+text.replace(projected, full).replace(prototype, template)).encode()


def _module(text, evidence, family, headers):
    """Recover the inline reference methods preceding the console hooks in a simple module."""
    from . import auto_console_module, auto_id_linkage, auto_interface_variants, auto_startup
    image = evidence.image
    if emission._DIAGNOSTIC.search(text) or text.count('namespace {\n') != 1:
        return
    names = re.findall(r'(?m)^class (\w+) : public IModule$', text, re.ASCII)
    if len(names) != 1:
        return
    cls, = names
    _, declarations = auto_console_module._declarations(headers)
    old = ('class '+cls+' : public IModule\n{\npublic:\n'+declarations+
           '\nprivate:\n    int m_refCount;\n};\n')
    if text.count(old) != 1:
        return
    registry = headers['Core/ModuleRegistry.cpp'].decode('utf-8-sig')
    if len(re.findall(r'(?m)^BF2_MODULE_IBASE\('+cls+r'\)$', source.masked(registry))) != 1:
        return
    macro = _macro(headers['Core/Modules.h'].decode('utf-8-sig'), 'BF2_MODULE(name)')
    signature = ''.join(declarations.split()).replace('unsignedintiid)', 'unsignedint)')
    if ''.join(macro.split()) != ('classname:publicIModule{public:name():m_refCount(1){}'+signature+
                                  'private:intm_refCount;}'):
        return
    template = _macro(registry, 'BF2_MODULE_IBASE(cls)')
    if re.sub(r'\s+', '', template) != (
            'voidcls::addRef(){++m_refCount;}intcls::getRef(){returnm_refCount;}'
            'intcls::release(){intn=--m_refCount;if(n==0)deletethis;returnn;}'
            'void*cls::queryInterface(unsignedintiid)const{if(iid==IID_IBase||iid==IID_IClassServer)'
            'return(void*)this;return(iid==IID_IModule)?(void*)this:0;}'):
        return
    ids = ('IID_IBase', 'IID_IClassServer', 'IID_IModule')
    entries = auto_headers._constants(auto_headers._clean(headers['Core/Ids.h']))
    if not entries:
        return
    wanted = [(('dice', 'hfe'), name) for name in ids]
    verified = auto_id_linkage._declarations(image, {k: entries[k] for k in wanted if k in entries})
    if len(verified) != len(wanted):
        return
    scope = _scope(family['namespace']+'::'+cls)
    names = _reference_names(scope)
    point, methods = _table(evidence, (family['namespace']+'::'+cls, 'dice::hfe::IModule',
                                     'dice::hfe::IClassServer', 'dice::hfe::IBase'))
    if methods != names+['_ZN'+scope+n for n in (
            '12getClassListERSt6vectorINS0_12ClassRegInfoESaIS4_EE',
            '16getSingletonListERSt6vectorINS0_16SingletonRegInfoESaIS4_EE', '4initEv', '5closeEv')]:
        return
    if not set(names) <= evidence.emitted or not evidence.constructs(point):
        return
    ids = ['_ZN4dice3hfe'+str(len(n))+n+'E' for n in ids]
    symbols = [s for s in image.symtab if s.name in names+ids]
    matched = {s.name: s for s in symbols}
    if len(matched) != len(symbols) or set(matched) != set(names+ids):
        return
    methods = [matched[n] for n in names]
    if (any(s.kind != 2 or s.binding != 2 or s.visibility or not 0 < s.section < len(image.sections) for s in methods)
            or any(a.section != b.section or a.value+a.size > b.value for a, b in zip(methods, methods[1:]))):
        return
    add, get, release, query = [auto_startup._code(image, s) for s in methods]
    call = auto_interface_variants._DIRECT_RELEASE.fullmatch(release)
    base, server, module = (matched[n].value.to_bytes(4, 'little') for n in ids)
    if (add != bytes.fromhex('5589e58b55088b4204408942045dc3')
            or get != bytes.fromhex('5589e58b45085d8b4004c3') or not call or call[1] != b'\x04'
            or image.plt.get(methods[2].value+call.end(2)+int.from_bytes(call[2], 'little', signed=True)) != '_ZdlPv'
            or query != bytes.fromhex('5589e58b550c3b15')+base+bytes.fromhex('8b4d0889c874133b15')+server+
                        bytes.fromhex('740b31c03b15')+module+bytes.fromhex('0f44c15dc3')):
        return
    bodies = re.findall(r'\{[^{}]+\}', template)
    if len(bodies) != 4:
        return
    # Split the predecrement to retain the observed single load and store.
    # The zero branch deallocates directly. Require the projected bases to
    # have empty nonvirtual destructors before using that spelling.
    if ('~IModule() {}' not in text or '~IBase() {}' not in text or 'virtual ~IBase' in text
            or 'virtual ~IModule' in text or 'delete this;' not in bodies[2] or 'int n = --m_refCount;' not in bodies[2]):
        return
    bodies[2] = bodies[2].replace('int n = --m_refCount;', 'int n = m_refCount; --n; m_refCount = n;')
    bodies[2] = bodies[2].replace(' delete this;', '\n    operator delete(this);')
    bodies[2] = '{\n'+indent(bodies[2][1:-1].strip().replace('; ', ';\n'), '    ')+'\n}'
    query = auto_interface_variants._split_returns(bodies[3])
    if query == bodies[3]:
        return
    bodies[3] = re.sub(r'\s+return \(iid', '\n    return (iid', query).rstrip()[:-1].rstrip()+'\n}'
    lines = declarations.splitlines()
    for i, body in enumerate(bodies):
        suffix = ' '+body if '\n' not in body else '\n'+indent(body, '    ')
        lines[i] = lines[i].removesuffix(';')+suffix
    lines.insert(0, '    '+cls+'() : m_refCount(1) {}')
    revised = old.replace(declarations, '\n'.join(lines)).replace('int m_refCount;', 'volatile int m_refCount;')
    ibase, = re.findall(r'(?ms)^class IBase\n\{.*?^\};\n', text)
    text = text.replace(ibase, '').replace('class IClassServer\n', ibase+'class IClassServer : public IBase\n')
    externs = ''.join(verified[k][2]+'\n' for k in wanted)
    return text.replace(old, '').replace('class IModule :', externs+'class IModule :').replace(
        'namespace {\n', revised+'\nnamespace {\n').encode()


def _ordered(text, image, family):
    """Keep declarations and constructors fixed. Move only complete generated overrides."""
    numbers = re.findall(r'(?m)^class ConsoleClass([1-9]\d*) : public ConsoleObjectBaseImpl$', text)
    if (not numbers or len(numbers) != len(set(numbers)) or set(map(int, numbers)) != family['classes'].keys()
            or emission._DIAGNOSTIC.search(text)):
        return
    edits = []
    for number in numbers:
        row = family['classes'].get(int(number))
        if not row or set(row['hooks']) != auto_console_inventory._REQUIRED:
            return
        hook_order = {}
        for name, sid in row['hooks'].items():
            symbol = image.symtab[int(sid.split(':')[1])]
            if (build.record_key(symbol) != sid or symbol.kind != 2 or symbol.binding != 2
                    or auto_console_inventory._parse(symbol.name) != (
                        family['namespace'], family['anonymous'], int(number), name)):
                return
            if name not in ('D0', 'D1'):
                hook_order[name] = symbol
        order = sorted(hook_order, key=lambda n: hook_order[n].value)
        if any(hook_order[a].section != hook_order[b].section
               or hook_order[a].value+hook_order[a].size > hook_order[b].value
               for a, b in zip(order, order[1:])):
            return
        name = 'ConsoleClass'+number
        region = re.search(r'(?ms)^class '+name+r' : public ConsoleObjectBaseImpl\n\{\npublic:\n'
                           r'.*?(^    virtual .*?)^private:\n', text)
        if not region or emission._DIAGNOSTIC.search(region[1]) or '#' in region[1]:
            return
        lines, methods, positions = region[1].splitlines(True), {}, []
        definitions = source.definitions(region[1])
        if definitions.keys() != hook_order.keys():
            return
        for hook, entries in definitions.items():
            if len(entries) != 1:
                return
            start, end, _ = entries[0]
            body = ''.join(lines[start-1:end])
            if not body.startswith('    virtual ') or not body.endswith('}\n'):
                return
            methods[hook] = body
            positions.append((start-1, end))
        if ''.join(methods.values()).replace('\n\n', '\n') != region[1].replace('\n\n', '\n'):
            return
        for (start, end), hook in reversed(list(zip(positions, order))):
            lines[start:end] = [methods[hook]]
        changed = ''.join(lines)
        if changed != region[1]:
            edits.append((region.start(1), region.end(1), changed))
    for start, end, changed in reversed(edits):
        text = text[:start]+changed+text[end:]
    return text.encode()


def _projection(owner, image, data, missing):
    """Rebuild the frozen input from registered declarations and linked facts before editing."""
    from . import auto_console as console, auto_slots
    family = auto_console_inventory.inventory(owner.view, image, units={owner.key}).get(owner.key)
    if not family or family['namespace'] != 'dice::hfe::world':
        return
    selected = console.eligible(family)
    n = len(selected)
    if not 0 < n <= console.MAX_CLASSES or n != len(family['classes']):
        return
    path = console._SOURCES[family['anchor']]
    if (owner.path != 'src/'+path or not any(sid in missing for row in selected
                                             for sid in row['hooks'].values())):
        return
    revision, headers = type_inventory.headers(owner.view, sources=[path, 'Core/ModuleRegistry.cpp'])
    if revision != owner.plan['revision'] or sha256(headers[path]).hexdigest() != owner.plan['reference']:
        return
    raw, plan = console.expand(owner.view, image, family, selected, headers)
    if (plan['coverage'] != dict(constructors=n, active=n, dispatch=n, unresolved_layouts=0)
            or not plan['initializers'] or plan['registration_blockers'] or plan['unresolved_layouts']
            or set(plan['lists']) != {'classes', 'singletons'} or len(plan['lifecycle']) != 2
            or plan['lifecycle'] != {k: v['prototype'] for k, v in owner.items.items()}
            or b'unresolved layout' in raw or emission._DIAGNOSTIC.search(data.decode())):
        return
    marked, slots, rejected = auto_slots.map_slots(raw.decode(), plan['lifecycle'])
    if (rejected or slots != owner.plan['description']['units'][owner.key]['bodies']
            or sha256(marked.encode()).hexdigest() != owner.plan['files'][owner.path]
            or owner.clean(marked.encode()) != data):
        return
    ordered = _ordered(data.decode(), image, family)
    if not ordered:
        return
    db = disasm.open_index(owner.view, console.PROGRAM, expected_sha=sha256(image.data).hexdigest())
    if db is not None:
        with closing(db):
            evidence = _Evidence(image, db, owner.key)
            if module := _module(ordered.decode(), evidence, family, headers):
                if factory := _factory(module.decode(), evidence, family, headers):
                    return _initializers(factory.decode(), evidence, family)


def proposals(owner, image, data, missing):
    if (not missing or owner.plan.get('console_family') != owner.key
            or 'console_subset' in owner.plan or owner.exact != len(owner.items)):
        return
    try:
        candidate = _projection(owner, image, data, missing)
    except (ValueError, KeyError, IndexError, ReconError):
        return
    if candidate:
        yield dict(kind='console-module', changes={owner.path: candidate},
                   reason='Recheck the linked factory, module interface and ordered console methods.')
