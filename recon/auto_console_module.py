"""Recover simple module registration calls from the original receiver, list and callee."""
from collections import defaultdict
import re

from . import build


def _call(code, address, objects, manager, callee):
    """Two observed instruction orders for passing the same two pointers."""
    if len(code) != 37 or code[:2] not in (b'\x55\xb8', b'\x55\xb9'):
        return False
    if code[2:6] != objects.to_bytes(4, 'little') or code[6:11] != b'\x89\xe5\x83\xec\x08':
        return False
    load = b'\xa1'+manager.to_bytes(4, 'little')
    if code[11:20] != (b'\x89\x44\x24\x04'+load if code[1] == 184 else load+b'\x89\x4c\x24\x04'):
        return False
    return (code[20:24] == b'\x89\x04\x24\xe8' and
            address+28+int.from_bytes(code[24:28], 'little', signed=True) == callee and
            code[28:] == b'\x89\xec\xb8\x01\x00\x00\x00\x5d\xc3')


def _declarations(headers):
    """Use only the plain virtual declarations from the pinned module interfaces."""
    fields = []
    for path, name, count in (('ClassManager', 'IClassServer', 6), ('IModule', 'IModule', 2)):
        text = headers['Core/'+path+'.h'].decode('utf-8-sig')
        clean = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)
        body, = re.findall(r'class '+name+r'\b[^;{}]*\{(.*?)\n\};', clean, re.S)
        methods = [line.strip() for line in body.splitlines() if line.strip().startswith('virtual ')]
        if len(methods) != count or not all(re.fullmatch(r'virtual [\w *():&,<>]+\s*=\s*0;', m) for m in methods):
            raise ValueError('unsupported module virtual declarations')
        fields.append('    '+'\n    '.join(methods))
    return '''struct ClassRegInfo;
struct SingletonRegInfo;
class IClassServer
{
public:
'''+fields[0]+'''
};
class IModule : public IClassServer
{
public:
'''+fields[1]+'''
protected:
    ~IModule() {}
};
class ConsoleObjects
{
public:
    bool registerConsoleObjects(std::list<ConsoleObject*>&);
    bool unregisterConsoleObjects(std::list<ConsoleObject*>&);
};
extern ConsoleObjects* mainConsoleObjects;
''', '\n'.join(re.sub(r'\s*=\s*0;', ';', m) for m in fields)


def lifecycle(image, owner, headers, name):
    """Do not reduce more complex init/close routines to a single list call."""
    if not name or not re.fullmatch(r'[A-Za-z_]\w*', name, re.ASCII):
        return '', '', {}
    space = owner['namespace']
    if space not in ('dice::hfe', 'dice::hfe::world'):
        return '', '', {}
    prefix = '_ZN4dice3hfe'+('5world' if space.endswith('::world') else '')
    labels = defaultdict(list)
    candidates = []
    for s in image.symtab:
        if s.kind not in (1, 2) or not (0 < s.section < len(image.sections)):
            continue
        labels[s.name].append(s)
        if s.binding == 1 and s.kind == 2 and s.size == 37 and s.name.startswith(prefix):
            if found := re.fullmatch(r'(\d+)([A-Za-z_]\w*?)(4init|5close)Ev', s.name[len(prefix):], re.ASCII):
                if str(len(found[2])) == found[1]:
                    candidates.append((found[2], found[3][1:], s))
    anon = owner['anonymous']
    obj = labels[prefix+str(len(anon))+anon+str(len(name))+name+'E']
    manager = labels['_ZN4dice3hfe18mainConsoleObjectsE']
    if (len(obj) != 1 or len(manager) != 1 or obj[0].kind != 1 or manager[0].kind != 1
            or obj[0].size != 4 or manager[0].size != 4 or obj[0].binding or manager[0].binding != 1
            or not obj[0].scope or '%d:%d' % obj[0].scope != owner['unit']):
        return '', '', {}
    calls, ids = {}, {}
    for cls, method, symbol in candidates:
        call = ('un' if method == 'close' else '')+'registerConsoleObjects'
        target = labels['_ZN4dice3hfe14ConsoleObjects'+str(len(call))+call+'ERSt4listIPNS0_13ConsoleObjectESaIS4_EE']
        if (len(target) != 1 or target[0].kind != 2 or len(labels[symbol.name]) != 1
                or target[0].binding != 1 or any(image.section(s.section).flags & 6 != 6
                                                for s in (symbol, target[0]))):
            continue
        section = image.section(symbol.section)
        raw = image.bytes(symbol.section, symbol.value-section.address, symbol.size)
        if not _call(raw, symbol.value, obj[0].value, manager[0].value, target[0].value):
            continue
        clean = re.sub(rb'//[^\n]*|/\*.*?\*/', b'', headers['Core/Modules.h'], flags=re.S)
        if len(re.findall(rb'\bBF2_MODULE\(\s*'+cls.encode()+rb'\s*\)', clean)) != 1:
            continue
        if calls and (cls not in calls or method in calls[cls]):
            return '', '', {}
        calls.setdefault(cls, {})[method] = call
        ids[build.record_key(symbol)] = space+'::'+cls+'::'+method+'()'
    if not calls:
        return '', '', {}
    cls, = calls
    declarations, methods = _declarations(headers)
    body = 'class '+cls+' : public IModule\n{\npublic:\n'+methods+'\nprivate:\n    int m_refCount;\n};\n'
    for method in ('init', 'close'):
        if method in calls[cls]:
            body += ('\nbool '+cls+'::'+method+'()\n{\n    mainConsoleObjects->'+calls[cls][method]+
                     '('+name+');\n    return true;\n}\n')
    return declarations, body, ids



_REGISTRY = 'Core/ModuleRegistry.cpp'
_RECORDS = '''class IBase;
struct ClassRegInfo
{
    unsigned int classId;
    std::string name;
    IBase* (*create)(unsigned int, IBase*);
    ClassRegInfo(unsigned int id, const std::string& n, IBase* (*factory)(unsigned int, IBase*))
        : classId(id), name(n), create(factory) {}
};
struct SingletonRegInfo
{
    std::string name;
    IBase** instance;
    unsigned int iid;
    unsigned int classId;
    int flags;
    SingletonRegInfo(const std::string& n, IBase** p, unsigned int i, unsigned int c, int f)
        : name(n), instance(p), iid(i), classId(c), flags(f) {}
};'''


def registry(image, owner, headers, declarations, body):
    """Recognize the single factory plus one singleton form in the module registry.

    The reference combines many original files and uses aggregate initialization
    from a newer language. Only expand this form with the matching two original
    functions, string addresses, constants, factory and singleton storage.
    """
    if owner['namespace'] != 'dice::hfe::world' or _REGISTRY not in headers:
        return declarations, body, {}
    modules = re.findall(r'\bclass (\w+) : public IModule\b', body, re.ASCII)
    if len(modules) != 1 or '::init()' not in body or '::close()' not in body:
        return declarations, body, {}
    cls, = modules
    text = re.sub(r'//[^\n]*|/\*.*?\*/|\s+', '', headers[_REGISTRY].decode('utf-8-sig'), flags=re.S)
    found = re.findall(
        r'void'+cls+r'::getClassList\(std::vector<ClassRegInfo>&out\)\{out.push_back\(ClassRegInfo\{'
        r'CID_(\w+),"([\w.]+)",&world::ClassFactory<world::\1>::create\}\);\}'
        r'void'+cls+r'::getSingletonList\(std::vector<SingletonRegInfo>&out\)\{out.push_back\(SingletonRegInfo\{'
        r'"\1",&(\w+),IID_I\1,CID_\1,1\}\);\}', text, flags=re.ASCII)
    if len(found) != 1:
        return declarations, body, {}
    name, description, storage = found[0]
    prefix = '_ZN4dice3hfe5world'

    def symbol(part):
        return prefix+str(len(part))+part

    if symbol(storage)+'E' != owner['anchor']:
        return declarations, body, {}
    targets = dict(
        factory=prefix+'12ClassFactoryINS1_'+str(len(name))+name+'EE6createEjPNS0_5IBaseE',
        receiver=owner['anchor'], cid=symbol('CID_'+name)+'E', iid=symbol('IID_I'+name)+'E',
        classes=symbol(cls)+'12getClassListERSt6vectorINS0_12ClassRegInfoESaIS4_EE',
        singletons=symbol(cls)+'16getSingletonListERSt6vectorINS0_16SingletonRegInfoESaIS4_EE')
    wanted = set(targets.values())
    symbols = [s for s in image.symtab if s.name in wanted and 0 < s.section < len(image.sections)]
    if len(symbols) != len(wanted) or {s.name for s in symbols} != wanted:
        return declarations, body, {}
    known = {s.name: s for s in symbols}
    entries = {k: known[v] for k, v in targets.items()}
    for key, s in entries.items():
        data = key in ('receiver', 'cid', 'iid')
        if (s.kind != (1 if data else 2) or not s.binding or data and s.size != 4
                or not data and image.section(s.section).flags & 6 != 6):
            return declarations, body, {}

    def raw(key):
        s = entries[key]
        return image.bytes(s.section, s.value-image.section(s.section).address, s.size)

    def word(key):
        return entries[key].value.to_bytes(4, 'little')

    ids = headers['Core/Ids.h'].decode('utf-8-sig')
    cid, iid = (int.from_bytes(raw(k), 'little') for k in ('cid', 'iid'))
    for tag, value in (('CID_', cid), ('IID_I', iid)):
        if not re.search(r'\bconst\s+unsigned\s+int\s+'+tag+name+r'\s*=\s*'+str(value)+r'u?\s*;', ids):
            return declarations, body, {}
    classes, singletons = raw('classes'), raw('singletons')
    from .auto_console_inventory import _literal
    if (len(classes) < 70 or len(singletons) < 77 or classes[25:26] != b'\xb8' or singletons[1:2] != b'\xba'
            or _literal(image, int.from_bytes(classes[26:30], 'little')) != description
            or _literal(image, int.from_bytes(singletons[2:6], 'little')) != name
            or b'\xc7\x45\xd8'+raw('cid') not in classes or b'\xc7\x45\xe0'+word('factory') not in classes
            or (b'\xc7\x45\xcc'+word('receiver')+b'\xc7\x45\xd0'+raw('iid')+b'\xc7\x45\xd4'+raw('cid')
                +b'\xc7\x45\xd8\x01\x00\x00\x00') not in singletons):
        return declarations, body, {}
    fragment = f'''template<class T> struct ClassFactory
{{
    static IBase* create(unsigned int, IBase*);
}};
const unsigned int CID_{name} = {cid}u;
const unsigned int IID_I{name} = {iid}u;

void {cls}::getClassList(std::vector<ClassRegInfo>& out)
{{
    out.push_back(ClassRegInfo(CID_{name}, "{description}",
                               &ClassFactory<{name}>::create));
}}

void {cls}::getSingletonList(std::vector<SingletonRegInfo>& out)
{{
    out.push_back(SingletonRegInfo("{name}", &{storage}, IID_I{name}, CID_{name}, 1));
}}

'''
    at = body.index('bool '+cls+'::init()')
    return (declarations.replace('struct ClassRegInfo;\nstruct SingletonRegInfo;', _RECORDS),
            body[:at]+fragment+body[at:],
            {k: build.record_key(entries[k]) for k in ('classes', 'singletons')})
