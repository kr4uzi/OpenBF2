"""Split the isolated stream source using the linked file and definition order."""
from hashlib import sha256
import re

from match.layout import derive
from . import source
from .type_evidence import unique
from .type_signatures import _names


UTILITY = '33:4509'
STREAM = '33:4677'
PATH = 'IO/Stream/StreamUtil.cpp'
SEEK = '_ZN4dice3hfe2io8calcSeekENS1_10SeekOriginEijRj'
IID = '_ZN4dice3hfe2io16IID_IAsyncResultE'
CPP = 'IO/Stream/MemStream.cpp'
HEADER = 'IO/Stream/MemStream.h'
IDS = 'Core/Ids.h'
PINS = {
    CPP: '2b04e12f8a94c19c014ad7e44cec6f65c9d0e0d9b9970242a3c50cbdbbea36c4',
    HEADER: 'ad8a8d204538981980e5d3a2eb61504d981a74653a7588244f911bdaa70160f1',
    IDS: 'df1fae8f6bfd3dcd43e1f5303a529f1b571873fc8fec1302c4c973d526b27b0f',
}


def _order(program):
    """Use only non-overlapping, file-attributed global definitions, never vtable order."""
    rows, files, _ = derive(program)
    for name, expected in [('StreamUtil.cpp', UTILITY), ('MemStream.cpp', STREAM)]:
        record = unique([f for f in files if f['file'] == name], name)
        if f"{record['table']}:{record['index']}" != expected:
            raise ValueError('unexpected file identity '+name)
    seek = unique([r for r in rows if r['name'] == SEEK], 'calcSeek')
    init = unique([r for r in rows if r['name'] == '_GLOBAL__I_'+SEEK], 'calcSeek initializer')
    if (seek['binding'] != 'global' or init['unit_basis'] != 'record' or
            any(r['unit'] != 'StreamUtil.cpp' or r['section'] != '.text' or not r['size']
                for r in (seek, init)) or seek['address']+seek['size'] > init['address']):
        raise ValueError('unexpected calcSeek placement')

    prefix = '_ZN4dice3hfe2io9MemStream'
    methods, end = [], 0
    for row in rows:  # derive orders the linked functions by address.
        if row['binding'] != 'global' or not row['name'].startswith(prefix):
            continue
        if (row['unit'] != 'MemStream.cpp' or row['section'] != '.text' or
                row['address'] < end or not row['size']):
            raise ValueError('ambiguous MemStream definition order')
        end = row['address']+row['size']
        parts, suffix = _names(row['name'][len(prefix):])
        if not parts and suffix in ('C2Ev', 'C1Ev', 'D2Ev', 'D1Ev', 'D0Ev'):
            methods.append(suffix)
        elif len(parts) == 1 and suffix.startswith('E'):
            methods.append(parts[0])
        else:
            raise ValueError('unexpected MemStream symbol')
    if methods[:5] != ['C2Ev', 'C1Ev', 'D2Ev', 'D1Ev', 'D0Ev'] or len(set(methods)) != len(methods):
        raise ValueError('unexpected MemStream lifetime or duplicate method')
    return methods[5:]


def _identifiers(text, program):
    symbol = unique([s for s in program.symtab if s.name == IID], 'IID_IAsyncResult')
    if symbol.kind != 1 or symbol.size != 4 or symbol.binding != 1 or symbol.visibility:
        raise ValueError('unexpected IID_IAsyncResult definition')
    section, offset = program.at(symbol.value, 4)
    desc = program.section(section)
    if section != symbol.section or desc.kind != 1 or desc.flags & 7 != 2:
        raise ValueError('unexpected IID_IAsyncResult section')
    number = int.from_bytes(program.bytes(section, offset, 4), 'little')
    text, count = re.subn(r'^const unsigned int IID_IAsyncResult += '+str(number)+r'u;$',
                          'extern const unsigned int IID_IAsyncResult;', text, flags=re.M)
    if count != 1:
        raise ValueError('unexpected IID_IAsyncResult value')
    return text


def _once(text, old, new):
    if text.count(old) != 1:
        raise ValueError('missing or repeated source pattern '+old)
    return text.replace(old, new)


def _dummy(text):
    start = text.index('class DummySyncResult :')
    end = text.index('\n};', start)
    block = _once(text[start:end], '    int m_refCount;', '    volatile int m_refCount;')
    block = _once(block, '        const int remaining = --m_refCount;', '''        int remaining = m_refCount;
        --remaining;
        m_refCount = remaining;''')
    block = _once(block, 'if (iid == IID_IBase || iid == IID_IAsyncResult)', '''if (iid == IID_IBase)
            return const_cast<DummySyncResult*>(this);
        if (iid == IID_IAsyncResult)''')
    return text[:start]+block+text[end:]


def _split(text, order):
    lines = text.splitlines(keepends=True)
    found = source.definitions(text)
    prefix = 'dice::hfe::io::MemStream::'
    first, last, _ = unique(found['dice::hfe::io::calcSeek'], 'calcSeek body')
    _, previous, _ = unique(found[prefix+'~MemStream'], 'MemStream destructor')
    ranges = {name[len(prefix):]: unique(matches, name) for name, matches in found.items()
              if name.startswith(prefix) and name != prefix+'~MemStream'}
    if not order or ranges.keys() != set(order) or last >= previous:
        raise ValueError('source and linked MemStream definitions differ')
    # The constructor initializer list is outside source.definitions. Leave
    # the entire constructor/destructor pair intact. Discard only comment gaps.
    while first > 1 and lines[first-2].startswith('//'):
        first -= 1
    head = ''.join(lines[:first-1]).rstrip()+'\n\n'+''.join(lines[last:previous]).lstrip()
    head = re.sub(r'^// Memory-backed stream operations and seek calculation\..*$',
                  '// Memory-backed stream operations.', head, flags=re.M)
    head = re.sub(r'^// static init: ELF .*\n// Engine .*\n\n', '', head, flags=re.M)
    for begin, end, _ in sorted(ranges.values()):
        if begin <= previous or source.masked(''.join(lines[previous:begin-1])).strip():
            raise ValueError('unexpected code between MemStream methods')
        previous = end
    bodies = [''.join(lines[begin-1:end]).rstrip() for begin, end, _ in (ranges[n] for n in order)]
    stream = head.rstrip()+'\n\n'+'\n\n'.join(bodies)+'\n'+''.join(lines[previous:])

    seek = ''.join(lines[first-1:last])
    current = seek.index('    if (origin == SEEKORIGIN_CURRENT)')
    relative = seek.index('    if (origin == SEEKORIGIN_END)', current)
    final = seek.index('    return false;\n}', relative)
    seek = seek[:current]+seek[relative:final]+seek[current:relative]+seek[final:]
    seek = _once(seek, '''if (offset > 0)
            return false;
        if (static_cast<unsigned int>(-offset) > size)''',
                 'if (offset > 0 || static_cast<unsigned int>(-offset) > size)')
    utility = '''#include "IStream.h"
#include <iostream>

namespace dice { namespace hfe { namespace io {

'''+seek+'''
} // namespace io
} // namespace hfe
} // namespace dice
'''
    return stream, utility


def candidate(sources, program):
    """Return a private source map for the stream and utility unit comparison."""
    if PATH in sources or program.kind != 2:
        raise ValueError('expected a new StreamUtil.cpp and a linked executable')
    for path, pin in PINS.items():
        if path not in sources or sha256(sources[path].encode()).hexdigest() != pin:
            raise ValueError('changed stream source '+path)
    result = sources.copy()
    result[IDS] = _identifiers(sources[IDS], program)
    result[HEADER] = _dummy(sources[HEADER])
    result[CPP], result[PATH] = _split(sources[CPP], _order(program))
    return result
