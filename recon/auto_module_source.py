"""Reassemble an ordinary module interval from split reference sources.

The collision checker uses declaration projections, so this is private input.
"""
from collections import defaultdict
import re

from . import auto_console, auto_console_module, comparison, source


REGISTRY = 'Core/ModuleRegistry.cpp'
MODULE = auto_console._SOURCES[auto_console._CONSTANT]
CLASS = 'GameLogicObjTemplBFModule'
_PREFIX = '_ZN4dice3hfe5world'


def _one(text, start, end):
    if text.count(start) != 1 or end not in text.split(start)[1]:
        raise ValueError('ambiguous reference region '+start)
    return text.split(start)[1].split(end, 1)[0]


def _registry(headers):
    text = headers[REGISTRY].decode('utf-8-sig')
    body = _one(text, 'void '+CLASS+'::getClassList(', 'void '+CLASS+'::getSingletonList(')
    init = _one(text, 'bool '+CLASS+'::init()', 'bool '+CLASS+'::close()')
    registrations = re.findall(
        r'out\.push_back\(ClassRegInfo\{CID_(\w+), "([\w.]+)", &world::ClassFactory<world::\1>::create\}\);', body)
    labels = re.findall(r'\{ CID_(\w+),\s+"(\w+)" \}', init)
    constants = re.findall(r'addConstantHelper\("(\w+)",(\d+)\);', init)
    if (len(registrations) != 73 or body.count('out.push_back') != len(registrations)
            or len(labels) != 44 or len(constants) != 6
            or len(dict(registrations)) != len(registrations) or len(dict(labels)) != len(labels)
            or text.count('void '+CLASS+'::getSingletonList(std::vector<SingletonRegInfo>&) {}') != 1):
        raise ValueError('incomplete module registrations')
    return registrations, labels, constants


def _ids(image, headers, entries, labels):
    symbols = defaultdict(list)
    for symbol in image.symtab:
        if symbol.name.startswith(_PREFIX) and 0 < symbol.section < len(image.sections):
            symbols[symbol.name].append(symbol)
    ids = source.masked(headers['Core/Ids.h'].decode('utf-8-sig'))
    result = []
    for name in sorted(dict(entries+labels)):
        tag = 'CID_'+name
        matches = re.findall(r'\bconst unsigned int +'+tag+r'\s*=\s*(\d+)u?\s*;', ids)
        symbol, = symbols[_PREFIX+str(len(tag))+tag+'E']
        if (len(matches) != 1 or symbol.kind != 1 or symbol.size != 4 or not symbol.binding
                or image.bytes(symbol.section, symbol.value-image.section(symbol.section).address, 4)
                != int(matches[0]).to_bytes(4, 'little')):
            raise ValueError('different template ID '+tag)
        result.append('const unsigned int '+tag+' = '+matches[0]+';')
    for name, _ in entries:
        fn, = symbols[_PREFIX+'12ClassFactoryINS1_'+str(len(name))+name+'EE6createEjPNS0_5IBaseE']
        if fn.kind != 2 or not fn.binding or not fn.size or image.section(fn.section).flags & 6 != 6:
            raise ValueError('unverified factory '+name)
        result.append('class '+name+';')
    return '\n'.join(result)


def _records(image, headers):
    entries, labels, constants = _registry(headers)
    declarations = _ids(image, headers, entries, labels)
    init = ['bool '+CLASS+'::init()', '{', '    mainConsoleObjects->registerConsoleObjects(objTemplBFList);']
    init.extend('    objectTemplateManager->registerTemplateClass(CID_'+name+', "'+value+'");'
                for name, value in labels)
    init.extend('    addConstantHelper("'+name+'", '+value+');' for name, value in constants)
    init.extend(['    return true;', '}'])
    body = ['void '+CLASS+'::getSingletonList(std::vector<SingletonRegInfo>&) {}',
            'void '+CLASS+'::getClassList(std::vector<ClassRegInfo>& out)', '{']
    body.extend('    out.push_back(ClassRegInfo(CID_'+n+', "'+v+'", &ClassFactory<'+n+'>::create));'
                for n, v in entries)
    body.append('}')
    return declarations+'\n'+_MANAGER+'\n'+'\n'.join(init), '\n'.join(body)


_MANAGER = '''template<class T> struct ClassFactory
{
    static IBase* create(unsigned int, IBase*);
};
class ObjectTemplateManager
{
public:
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual void setEngineIsInitialized();
    virtual void registerTemplateClass(unsigned int, const std::string&);
};
extern ObjectTemplateManager* objectTemplateManager;
'''


# Only the referenced declarations. In particular these interfaces do not
# establish a complete virtual layout and cannot be installed in production.
_HFE = '''struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float a, float b, float c) : x(a), y(b), z(c) {}
};
struct Mat4 { float m[16]; };
class SettingsRepostitory {
public:
    virtual const std::string& stringGet(const std::string&, const std::string&);
};
extern SettingsRepostitory* settings;
namespace io {
class INonlinearStream;
class File {
    INonlinearStream* m_file;
public:
    File();
    ~File();
    bool isOpen() const;
    bool write(const std::string&);
    void close();
};
class OldConsole {
public:
    virtual void output(const std::string&);
};
extern OldConsole* g_executingConsole;
extern OldConsole* mainConsole;
}
namespace ai {
enum AITextAlignmentX { AlignmentLeft };
enum AITextAlignmentY { AlignmentTop };
class IDPStaticCreator {
public:
    virtual void createStaticLine(float, unsigned int, const Vec3&, const Vec3&, float);
    virtual void createStatic3dText(float, unsigned int, const Vec3&, const std::string&, int,
                                    AITextAlignmentX, AITextAlignmentY);
};
struct CommonSingletonServer { static IDPStaticCreator* m_iDPStaticCreator; };
}
'''

_WORLD = '''struct CollisionFace { short v0, v1, v2; unsigned short material; };
class ICollisionMesh {
public:
    virtual int getFaceCount(int);
    virtual const void* getFaceVector(int);
    virtual const void* getVertexVector(int);
};
class IPhysicsNode {
public:
    virtual bool getIsMobile() const;
};
class IObjectTemplate {
public:
    virtual const std::string& getName() const;
};
class IObject {
public:
    virtual const Mat4& getAbsoluteTransformation() const;
    virtual const Vec3& getAbsolutePosition() const;
    virtual bool hasCollisionLod(int) const;
};
class ObjectPredicator {
public:
    virtual bool predicate(IObject*) = 0;
    virtual unsigned int getFlags() const = 0;
    virtual bool performCulling(IObject*) = 0;
};
namespace object_detail {
struct LayoutAccess {
    static ICollisionMesh* collisionMesh(IObject*);
    static IPhysicsNode* physicsNode(IObject*);
    static IObjectTemplate* objectTemplate(IObject*);
};
}
class ObjectManager {
public:
    virtual std::map<unsigned int, IObject*>& getAllObjectsFromGrid();
};
extern ObjectManager* objectManager;
'''


def _checker(raw, receiver=False):
    text = raw.decode('utf-8-sig')
    block = _one(text, 'namespace {\nclass ObjectChecker\n', '} // namespace')
    # The input is the dedicated Linux projection. Keep the portable arithmetic.
    block, count = re.subn(r'(?ms)^#if !DEDICATED\n[^#]*^#elif defined\(_WIN32\)\n[^#]*^#else\n([^#]*)^#endif\n',
                           r'\1', block)
    if count != 1 or '#' in block or block.count('void ObjectChecker::checkStaticCollisionMeshes(') != 1:
        raise ValueError('unsupported collision checker')
    block = block.replace('const Vec3 label = { position.x + 0.0f, height + position.y, position.z + 0.0f };',
                          'const Vec3 label(position.x + 0.0f, height + position.y, position.z + 0.0f);')
    block = re.sub(r'//[^\n]*', '', block)
    declarations = _WORLD
    if receiver:
        declarations = _WORLD[:_WORLD.index('class IObjectTemplate {')]+_WORLD[_WORLD.index('class ObjectPredicator {'):]
    return declarations+'namespace {\nclass ObjectChecker\n'+block+'}\n'


def generate(image, owner, headers, text, *, receiver=False):
    from . import auto_enum_streams
    if (owner['anchor'] != auto_console._CONSTANT or owner['namespace'] != 'dice::hfe::world'
            or text.count('void addConstantHelper(') != 1 or text.count('namespace world {') != 1
            or text.count('static std::list<ConsoleObject*> objTemplBFList;') != 1):
        raise ValueError('different module projection')
    decl, operators, symbols = auto_enum_streams.generate(image, owner, headers)
    registration, classes = _records(image, headers)
    close = 'bool '+CLASS+'::close()'
    if (text.count(close) != 1 or text.count('struct ClassRegInfo;\nstruct SingletonRegInfo;') != int(not receiver)
            or not text.rstrip().endswith('}\n} }')):
        raise ValueError('different module declaration')
    text = text.replace('struct ClassRegInfo;\nstruct SingletonRegInfo;', auto_console_module._RECORDS)
    hfe = _HFE[_HFE.index('class SettingsRepostitory'):] if receiver else _HFE
    text = text.replace('namespace world {', hfe+'\n'+_storage(image, owner)+decl+'\nnamespace world {', 1)
    text = text.replace(close, registration+'\n'+close)
    text = text.rstrip()[:-5]+classes+'\n'+operators+'\n'+_checker(headers[MODULE], receiver)+'}\n} }\n'
    text = '#include <map>\n#include <cstring>\n#include <cstdlib>\n#include <cstdio>\n#include <cfloat>\n'+text
    comparison.style(text, header=True)
    return text.encode(), symbols


def _literals(code, target, read):
    """Check all constructor calls, including names kept in the saved index register."""
    result, calls = [], set()
    saved = None
    for i in range(27):
        store = b'\xc7\x04\x24'+(target+4*i).to_bytes(4, 'little')
        if code.count(store) != 1 or (pos := code.index(store)) < 13:
            raise ValueError('missing squad initializer')
        call = pos+(28 if not i else 7)
        if code[call:call+1] != b'\xe8' or call+5 > len(code):
            raise ValueError('missing string constructor')
        calls.add(call+5+int.from_bytes(code[call+1:call+5], 'little', signed=True))
        if not i:
            if code[pos+10] != 184 or code[pos+15:pos+20] != b'\x89\x44\x24\x04\xbe':
                raise ValueError('different first constructor')
            at, saved = pos+11, pos+20
        elif code[pos-13:pos-8] == b'\x89\x74\x24\x04\xbe':
            at, saved = saved, pos-8
        elif code[pos-4:pos] == b'\x89\x74\x24\x04':
            at, saved = saved, None
        elif (0xb8 <= code[pos-9] <= 0xba and
              code[pos-4:pos] == bytes([0x89, 0x44+8*(code[pos-9]-0xb8), 0x24, 4])):
            at = pos-8
        else:
            raise ValueError('different string argument')
        name = read(int.from_bytes(code[at:at+4], 'little')) if at else None
        if not name or not re.fullmatch('[A-Z][a-z]{2,13}', name) or name in result:
            raise ValueError('ambiguous name in squad table')
        result.append(name)
    if len(calls) != 1 or saved is not None:
        raise ValueError('different string constructors')
    return result


def _storage(image, owner):
    from . import auto_console_inventory, auto_startup, auto_storage
    scope = tuple(map(int, owner['unit'].split(':')))
    local = [s for s in image.symtab if s.scope == scope and not s.binding]
    init, = [s for s in local if s.name == auto_startup._INIT and s.kind == 2 and 0 < s.size <= 1024*1024]
    code = image.bytes(init.section, init.value-image.section(init.section).address, init.size)
    def address(name, size):
        sym, = [s for s in local if s.name == name and s.kind == 1 and s.size == size
                and image.section(s.section).name == '.bss' and image.section(s.section).kind == 8]
        return sym.value
    dummy = address(_PREFIX+'8dummyVecE', 12)
    table = address(auto_storage.SQUADS, 108)
    zero = address(auto_storage.ZERO, 12)
    head = address(_PREFIX+str(len(owner['anonymous']))+owner['anonymous']+'14objTemplBFListE', 4)
    if not (dummy+12 <= table and table+108 == zero and zero+12 == head):
        raise ValueError('different module static order')
    def word(addr):
        return addr.to_bytes(4, 'little')
    if (code.count(b'\x31\xc0\x31\xd2\xa3'+word(dummy)+b'\x31\xf6\x31\xdb\x89\x35'+word(dummy+4)) != 1
            or code.count(b'\x89\x1d'+word(dummy+8)) != 1
            or code.count(b'\xb8\0\0\0\0'+b''.join(b'\xa3'+word(zero+4*i) for i in range(3))) != 1):
        raise ValueError('unverified vector initializer')
    names = _literals(code, table, lambda addr: auto_console_inventory._literal(image, addr))
    return ('namespace world { static Vec3 dummyVec; }\nstatic const std::string defaultSquadNames[] = {\n    "'
            +'", "'.join(names)+'"\n};\nnamespace world { static const Vec3 zeroVec; }\n')
