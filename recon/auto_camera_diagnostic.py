"""Recover the default camera mode diagnostic for a fresh Linux comparison."""
import re

from match import ELF
from . import auto_assert_lines as assertions, editor_index, retail, serialization_debug_sites, source
from .retail_dispatch import _operands, highlow
from .retail_event import Cursor, STRING_CTOR, STRING_DTOR, require
from .serialization_debug_sites import _literal
from .stream_debug_sites import _import


PATH = 'src/Game/DemoRecorder/DemoSpectatorCamera.cpp'
_SYMBOL = '_ZN4dice3hfe19DemoSpectatorCamera9intToModeEi'
_TEXT = '??$?6U?$char_traits@D@std@@@std@@YAAAV?$basic_ostream@DU?$char_traits@D@std@@@0@AAV10@PBD@Z'
_INTEGER = '??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@H@Z'
_INCLUDE = '#include "../../Core/Debug.h"'
_PREFIX = '#include "../../Platform/X87Compat.h"\n\n#include "DemoRecorder.h"'
_BLOCK = '''        {
            char msg[320];
            (void)msg;
        }'''
_METHOD = '''DemoSpectatorCamera::Mode DemoSpectatorCamera::intToMode(int value)
/* recon:slot_33_49840 */ {
    switch (value)
    {
    case 0:  return Mode_FreeFlying;
    case 1:  return Mode_FollowPlayer;
    default:
'''+_BLOCK+'''
        return Mode_FreeFlying;
    }
} /* end:slot_33_49840 */'''


def _branch(c):
    delta = c.op('0f 84', 4, signed=True)
    return c.pc+delta


def _site(c, start, filename, calls):
    """Check both switch targets, the complete default stream and the shared zero return."""
    c.pc = start
    c.op('55 8b ec 81 ec f8 00 00 00 56 8b f1 8b c6 83 e8 00')
    zero = _branch(c)
    c.op('83 e8 01')
    one = _branch(c)
    _literal(c.pe, c.absolute('68'), '0')
    c.op('8d 4d e4')
    _import(c, STRING_CTOR)
    require(c.absolute('68') == filename, 'wrong diagnostic file')
    c.op('8d 4d c8')
    _import(c, STRING_CTOR)
    c.op('8d 45 e4 50')
    line = c.op('68', 4)
    require(line == 751, 'unexpected camera diagnostic line')
    c.op('8d 4d c8 51 6a 03 8d 8d 08 ff ff ff')
    ctor = c.call()
    # The suffix and saved input are pushed first. Insertion proceeds left to right.
    _literal(c.pe, c.absolute('68'), ') in camera stream')
    c.op('56')
    insert = c.absolute('8b 35')
    dll, name = c.pe.imports.get(insert, ('', ''))
    require(dll.lower() == 'msvcp71.dll' and name == _TEXT, 'wrong diagnostic text insertion')
    c.op('83 c0 40')
    _literal(c.pe, c.absolute('68'), 'bad mode (')
    c.op('50 ff d6 83 c4 08 8b c8')
    _import(c, _INTEGER)
    c.op('50 ff d6 83 c4 08 8d 8d 08 ff ff ff')
    dtor = c.call()
    require((ctor, dtor) == calls and ctor != dtor, 'unrecognized diagnostic receiver')
    c.op('8d 4d c8')
    _import(c, STRING_DTOR)
    c.op('8d 4d e4')
    _import(c, STRING_DTOR)
    require(c.pc == zero, 'wrong free camera return')
    c.op('33 c0 5e 8b e5 5d c3')
    require(c.pc == one, 'wrong follow camera return')
    c.op('b8 01 00 00 00 5e 8b e5 5d c3')
    _operands(c.fixups, start, c.pc-start, 33, 42, 47, 56, 87, 94, 102, 116, 142, 151)
    return line


def _verify(config):
    # The original Linux symbol has no active diagnostic. Confirm that it tests
    # zero, decrements for one, and returns zero for every other input.
    elf, _ = retail._original(config, retail.LINUX, ELF)
    symbol = elf.function(_SYMBOL)
    require((symbol.table, symbol.index, symbol.binding, symbol.size) == (33, 49840, 1, 32)
            and elf.bytes(*elf.at(symbol.value, symbol.size), symbol.size) == bytes.fromhex(
                '55 31 c0 89 e5 81 ec 48 01 00 00 8b 55 08 85 d2 74 0a 4a b8 01 00 00 00 74 02 31 c0 89 ec 5d c3'),
            'different Linux mode switch')
    header = config.root/PATH.replace('.cpp', '.h')
    require(header.resolve() == header and header.stat().st_size <= 256*1024, 'invalid camera header')
    declaration = source.masked(header.read_text(encoding='utf-8'))
    require(len(re.findall(r'enum\s+Mode\s*\{\s*Mode_FreeFlying\s*=\s*0,\s*Mode_FollowPlayer\s*=\s*1\s*\}',
                           declaration)) == 1, 'different camera mode enumeration')
    debug = config.root/'src/Core/Debug.h'
    require(debug.resolve() == debug and debug.stat().st_size <= 256*1024, 'invalid diagnostic header')
    release = source.masked(debug.read_text(encoding='utf-8'))
    require(release.count('static const bool assertionsEnabled = false;') == 1
            and re.search(r'enum\s+DebugType\s*\{\s*DebugTypeAssert\s*=\s*3\s*[,}]', release),
            'changed release diagnostics')
    pe = assertions._image(config)
    fixups = highlow(pe)
    sites = serialization_debug_sites._sites(Cursor(pe, fixups))
    calls, = {tuple(row['call_rvas']) for row in sites}
    filename, = [rva for rva, info in editor_index._paths(pe).items()
                 if info['project'] and 'src/'+info['path'] == PATH]
    pointer = (pe.base+filename).to_bytes(4, 'little')
    candidates = [field-47 for field in fixups if pe.read_range(field, 4) == pointer
                  and pe.read_range(field-47, 9, executable=True) == bytes.fromhex('55 8b ec 81 ec f8 00 00 00')]
    start, = candidates
    return _site(Cursor(pe, fixups), start, filename, calls)


def replace(config, data):
    """A proposal only. The caller must compare the original and modified translation units."""
    if not isinstance(data, bytes) or b'char msg[320];' not in data:
        return data
    try:
        text = data.decode('utf-8')
        if (text.count(_METHOD) != 1 or text.count(_PREFIX) != 1 or _INCLUDE in text
                or text.count('slot_33_49840') != 2 or text.index(_METHOD) < text.index(_PREFIX)
                or re.search(r'\\[ \t]*\r?\n|\?\?/|\x00', text)):
            return data
        found = source.definitions(text).get('dice::hfe::DemoSpectatorCamera::intToMode')
        start = text[:text.index(_METHOD)].count('\n')+1
        if found != [(start, start+_METHOD.count('\n'), 'intvalue')]:
            return data
        line = _verify(config)
        replacement = f'''        if (assertionsEnabled)
            Debug(DebugTypeAssert, __FILE__, __LINE__, "0") // BF2_r.exe line {line}
                << "bad mode (" << value
                << ") in camera stream";'''
        text = text.replace(_PREFIX, _PREFIX.replace('\n\n', '\n'+_INCLUDE+'\n'))
        return text.replace(_METHOD, _METHOD.replace(_BLOCK, replacement)).encode()
    except assertions._ERRORS:
        return data


def upgrade(config, data, live):
    """Preserve the recovered camera diagnostic when replaying an older private file."""
    from .auto_serialization import DEBUG
    if DEBUG not in live or not hasattr(config, 'original_folder'):
        return data, set()
    proposed = replace(config, data)
    if proposed == data:
        return data, set()
    return proposed, {DEBUG}
