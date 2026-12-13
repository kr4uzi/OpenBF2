"""Produce the two ia32 stream sources and their five project headers for remeasurement."""
from hashlib import sha256
import re

from . import comparison, source, stream_checks


DEBUG = 'Core/Debug.h'
BASE = 'Core/IBase.h'
IDS = 'Core/Ids.h'
STREAM = 'IO/Stream/IStream.h'
MEMORY = 'IO/Stream/MemStream.h'
CPP = 'IO/Stream/MemStream.cpp'
UTILITY = 'IO/Stream/StreamUtil.cpp'
PINS = {
    DEBUG: '7809a84248c6d3e575fbeefae5b174ae86381c57b9522262f1a68d99b7560e0d',
    BASE: '4ac4a8ca66211665722d45c8c952e632edfac3dab070deb2d59387aec2cdeff0',
    IDS: '9e4c1476b503c5af6164f5adea2c4f4985d5361563445c5e4b17a7ecca08f4e3',
    STREAM: '6b58d5c0b97466602842771ce0adedff308eff3ef32b66dd8e1461f99a0b9942',
    MEMORY: '2407b2c19f2006261d29b342628ae53c7434ec9ed0c11b0da8997207ac977cd2',
    CPP: '6d2af8145d66a2f65d0bfad0d053a51c08f82e5600b419a45be2321af4217632',
    UTILITY: 'e8b2df93756a296947c265b20f7d5ea18491e7d0c21e8e7953a0662830497b52',
}


def _clean(text):
    """Omit reference commentary, preserving string literals and namespace labels."""
    text = source.MASK.sub(lambda m: '' if m[0].startswith('//') and
                           not m[0].startswith('// namespace ') else m[0], text)
    lines = [line.rstrip() for line in text.splitlines()]
    text = re.sub(r'\n{3,}', '\n\n', '\n'.join(lines).strip())+'\n'
    return re.sub(r'^(public:|private:)\n\n', r'\1\n', text, flags=re.M)


def _ids(text):
    names = ['IBase', 'IStream', 'INonlinearStream', 'IMemMapStream',
             'IMemStream', 'IAsyncStream', 'IAsyncResult']
    root, io = text.split('namespace io {')
    declarations = ['extern const unsigned int IID_'+name+';' for name in names]
    for i, declaration in enumerate(declarations):
        if (io if i else root).count(declaration) != 1:
            raise ValueError('missing or repeated interface identifier '+names[i])
    return '\n'.join(['#ifndef CORE_IDS_H', '#define CORE_IDS_H', '',
                     'namespace dice {', 'namespace hfe {', '', declarations[0], '',
                     'namespace io {', '', *declarations[1:], '', '} // namespace io',
                     '} // namespace hfe', '} // namespace dice', '', '#endif', ''])


def _debug(text):
    # The disabled expressions still construct full temporary objects in
    # the compiler front end. Preserve the string and stream member types.
    first = text.index('enum DebugType')
    end = text.index('\n};', text.index('class Debug\n{'))
    constructor = text.index('    Debug(DebugType ')
    destructor = text.index('    ~Debug();', constructor)+len('    ~Debug();')
    private = text.index('private:', destructor)
    if not re.search(r'\bDebugTypeAssert\s*=\s*3,', text[first:constructor]):
        raise ValueError('unexpected debug assertion type')
    return (text[:first]+'// Release assertions are type checked but never evaluated.\n'
            'static const bool assertionsEnabled = false;\n\nenum DebugType { DebugTypeAssert = 3 };\n\nclass Debug\n{\npublic:\n'+
            text[constructor:destructor]+'\n\n'+text[private:end]+
            '\n};\n\n} // namespace hfe\n} // namespace dice\n\n#endif\n')


# This is an owner-reviewed definition, never a macro supplied by a worker.
# Keep the front end's diagnostic expression even in the release build.
ASSERT_MACRO = r"""#define BF_ASSERT(condition) \
    do { \
        if (::dice::hfe::assertionsEnabled && !(condition)) \
            ::dice::hfe::Debug(::dice::hfe::DebugTypeAssert, __FILE__, __LINE__, #condition); \
    } while (false)"""


def _assertions(text):
    switch = 'static const bool streamChecks = false;\n\n'
    if text.count(switch) != 1:
        raise ValueError('unexpected stream release switch')
    text = text.replace(switch, '')
    for method, predicate in stream_checks.CHECKS.items():
        start = text.index('MemStream::'+method+'(')
        end = text.index('\n}', start)
        expanded = ('    if (streamChecks && !('+predicate+'))\n'
                    '        Debug(DebugTypeAssert, __FILE__, __LINE__, "'+predicate+'");')
        if text.count(expanded, start, end) != 1:
            raise ValueError('changed assertion in '+method)
        call = '    BF_ASSERT('+predicate+');'
        text = text[:start]+text[start:end].replace(expanded, call)+text[end:]
    if 'streamChecks' in text or 'Debug(' in text or text.count('BF_ASSERT(') != len(stream_checks.CHECKS):
        raise ValueError('unexpected stream assertion sites')
    return text


def candidate(sources):
    """Return a fresh map containing only pinned project inputs of the two units."""
    for name, pin in PINS.items():
        text = sources.get(name)
        if not isinstance(text, str) or sha256(text.encode()).hexdigest() != pin:
            raise ValueError('missing or changed stream input '+name)
    result = {name: _clean(sources[name]) for name in PINS}
    result[IDS] = _ids(result[IDS])
    result[DEBUG] = _debug(result[DEBUG])
    # The normal header guard suffices in this tree.
    guard = '#ifndef BF2_HFE_IBASE_DEFINED\n#define BF2_HFE_IBASE_DEFINED\n'
    base = result[BASE]
    if base.count(guard) != 1 or base.count('#endif') != 2:
        raise ValueError('unexpected IBase guards')
    result[BASE] = base.replace(guard, '').replace('#endif\n', '', 1)
    # The free string reader is absent from both units. Keep only the
    # interfaces and the declaration of the out-of-line seek helper.
    stream = result[STREAM]
    start = stream.index('inline bool read(IStream*')
    end = stream.index('\n}', start)+2
    result[STREAM] = (stream[:start]+stream[end:]).replace('#include <string>\n#include <vector>\n', '')
    result[CPP] = _assertions(result[CPP])
    result[UTILITY] = result[UTILITY].replace('        pos = size - static_cast<unsigned int>(offset);',
        '        // Preserve the end-relative subtraction even for negative offsets.\n'
        '        pos = size - static_cast<unsigned int>(offset);')
    for name, text in result.items():
        text = re.sub(r'\n{3,}', '\n\n', text)
        text = re.sub(r' + = 0;$', ' = 0;', text, flags=re.M)
        comparison.style(text, header=True)
        result[name] = text
    # Check all variable content with the standard rules before inserting
    # the one fixed assertion definition inside the debug header guard.
    result[DEBUG] = result[DEBUG].removesuffix('#endif\n')+ASSERT_MACRO+'\n\n#endif\n'
    return result
