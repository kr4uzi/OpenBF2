"""Rebuild bounded console subsets from the original, never from experiment output."""
from pathlib import Path
import re

from . import auto_console as console, auto_console_dispatch as dispatch, auto_console_inventory as inventory
from . import auto_console_module as module, build


# The reference moved the bindings. These pairs only identify where to look.
# An independently indexed lifecycle function must still belong to this unit.
ALIASES = {
    'Game/Objects/Game/ModuleWorldObjTemplGame.cpp': ('ModuleWorldObjTemplBF.cpp', 'GameLogicObjTemplBFModule'),
    'Game/GameLogic/GameLogicConsole.cpp': ('ModuleGameLogic.cpp', 'ModuleGameLogic'),
    'Game/Main/GameConsole.cpp': ('ModuleBF2.cpp', 'ModuleBF2'),
}


def destination(reference, original):
    if Path(reference).name == original:
        return reference
    alias = ALIASES.get(reference)
    if alias and alias[0] == original:
        return str(Path(reference).with_name(original))


def supported(image, owner, headers, rows):
    """Filter by implemented methods before applying the per-object work bound."""
    ref = headers[console._SOURCES[owner['anchor']]]
    _, methods, gaps = dispatch.generate(image, owner, rows, headers, ref)
    kept = []
    for row in rows:
        number = row['number']
        body = methods.get(number, '')
        if number not in gaps and 'isObjectActive(' in body and 'executeObjectMethod(' in body:
            kept.append(row)
    ordered = sorted(kept, key=lambda row: (-sum(row['sizes'].values()), row['number']))
    return sorted(ordered[:32], key=lambda row: row['number'])


def _records(image, headers):
    """Recognize the two dedicated factories and empty singleton list in the module registry."""
    text = headers['Core/ModuleRegistry.cpp'].decode('utf-8-sig')
    text = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'(?ms)^#if !DEDICATED[ \t]*\n[^#]*?^#endif\b', '', text)
    text = re.sub(r'\s+', '', text)
    match = re.findall(
        r'voidModuleBF2::getClassList\(std::vector<ClassRegInfo>&out\)\{'
        r'out.push_back\(ClassRegInfo\{CID_GameServer,"([\w.]+)",&GameServer::create\}\);'
        r'out.push_back\(ClassRegInfo\{world::CID_PlayerManager,"([\w.]+)",&world::PlayerManager::create\}\);'
        r'\}voidModuleBF2::getSingletonList\(std::vector<SingletonRegInfo>&\)\{\}', text, re.ASCII)
    if len(match) != 1:
        raise ValueError('unsupported dedicated registry')
    prefix = '_ZN4dice3hfe'
    names = {
        'classes': prefix+'9ModuleBF212getClassListERSt6vectorINS0_12ClassRegInfoESaIS3_EE',
        'singletons': prefix+'9ModuleBF216getSingletonListERSt6vectorINS0_16SingletonRegInfoESaIS3_EE',
        'GameServer': prefix+'10GameServer6createEjPNS0_5IBaseE',
        'PlayerManager': prefix+'5world13PlayerManager6createEjPNS0_5IBaseE',
        'CID_GameServer': prefix+'14CID_GameServerE',
        'CID_PlayerManager': prefix+'5world17CID_PlayerManagerE',
    }
    wanted = {v: k for k, v in names.items()}
    symbols, raw = {}, {}
    for symbol in image.symtab:
        key = wanted.get(symbol.name)
        if key is None or not 0 < symbol.section < len(image.sections):
            continue
        section = image.section(symbol.section)
        data = key.startswith('CID_')
        binding = 2 if key in ('GameServer', 'PlayerManager') else 1
        if (key in symbols or symbol.binding != binding or symbol.kind != (1 if data else 2)
                or data and symbol.size != 4 or not data and section.flags & 6 != 6):
            raise ValueError('ambiguous factory or registration')
        symbols[key] = symbol
        raw[key] = image.bytes(symbol.section, symbol.value-section.address, symbol.size)
    if symbols.keys() != names.keys() or raw['singletons'] != bytes.fromhex('55 89 e5 5d c3'):
        raise ValueError('unverified module registration')
    code = raw['classes']
    ids = headers['Core/Ids.h'].decode('utf-8-sig')
    entries = []
    cursor = 0
    for factory, label in zip(('GameServer', 'PlayerManager'), match[0]):
        cid = 'CID_'+factory
        value = int.from_bytes(raw[cid], 'little')
        if not re.search(r'\bconst\s+unsigned\s+int\s+'+cid+r'\s*=\s*'+str(value)+r'u?\s*;', ids):
            raise ValueError('class ID mismatch')
        # Require the literal, ID load and matching factory store in order.
        load = b'\xa1'+symbols[cid].value.to_bytes(4, 'little')
        store = rb'\xc7\x45.'+re.escape(symbols[factory].value.to_bytes(4, 'little'))
        found = list(re.finditer(rb'\xb8(.{4}).{0,31}?'+re.escape(load)+rb'.{0,31}?'+store, code[cursor:], re.S))
        if (len(found) != 1 or inventory._literal(image, int.from_bytes(found[0][1], 'little')) != label):
            raise ValueError('missing or conflicting factory record')
        cursor += found[0].end()
        space = 'world::' if factory == 'PlayerManager' else ''
        entries.append(f'    out.push_back(ClassRegInfo({space}{cid}, "{label}", &{space}{factory}::create));')
    return entries, {k: build.record_key(symbols[k]) for k in ('classes', 'singletons')}


def _registry(image, headers, data, details):
    entries, lists = _records(image, headers)
    old = 'struct ClassRegInfo;\nstruct SingletonRegInfo;'
    at = 'bool ModuleBF2::init()'
    text = data.decode()
    if text.count(old) != 1 or text.count(at) != 1:
        raise ValueError('missing registry declarations')
    declarations = module._RECORDS+'''
extern const unsigned int CID_GameServer;
class GameServer
{
public:
    static IBase* create(unsigned int, IBase*);
};
namespace world {
extern const unsigned int CID_PlayerManager;
class PlayerManager
{
public:
    static IBase* create(unsigned int, IBase*);
};
}'''
    fragment = ('void ModuleBF2::getClassList(std::vector<ClassRegInfo>& out)\n{\n'
                +'\n'.join(entries)+'\n}\n\nvoid ModuleBF2::getSingletonList(std::vector<SingletonRegInfo>&)\n{\n}\n\n')
    return text.replace(old, declarations).replace(at, fragment+at).encode(), dict(details, lists=lists)


def expand(config, image, owner, headers, rows):
    """Every selected class must have independently derived dispatch and registration."""
    reference = console._SOURCES[owner['anchor']]
    original, cls = ALIASES[reference]
    if owner['file'] != original:
        raise ValueError('wrong original file')
    selected = supported(image, owner, headers, rows)
    if not selected:
        raise ValueError('no fully implemented binding')
    data, details = console.expand(config, image, owner, selected, headers)
    if not details['lifecycle'] or any(p not in {owner['namespace']+'::'+cls+'::'+m+'()' for m in ('init', 'close')}
                                       for p in details['lifecycle'].values()):
        raise ValueError('unresolved original module')
    if cls == 'ModuleBF2':
        data, details = _registry(image, headers, data, details)
    return selected, data, details
