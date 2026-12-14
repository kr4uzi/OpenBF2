"""Exercise the C++98 source split with a tiny linked ELF and synthetic snippets."""
from copy import copy
from hashlib import sha256
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import stream_source as stream


PREFIX = '_ZN4dice3hfe2io9MemStream'
SOURCE = '''#include "MemStream.h"
#include <iostream>
namespace dice { namespace hfe { namespace io {
// seek helper
bool calcSeek(int origin, int offset, unsigned int size, unsigned int& pos)
{
    if (origin == SEEKORIGIN_BEGIN)
        return false;
    if (origin == SEEKORIGIN_CURRENT)
        return true;
    if (origin == SEEKORIGIN_END)
    {
        if (offset > 0)
            return false;
        if (static_cast<unsigned int>(-offset) > size)
            return false;
        pos = size - static_cast<unsigned int>(offset);
        return true;
    }
    return false;
}
MemStream::MemStream() : n(0) {}
MemStream::~MemStream() {}
int MemStream::read() { return n; }
// a brace } in a comment
void MemStream::clear()
{
    if (n) { n = 0; }
}
} } }
'''
HEADER = '''template <typename T>
class DummySyncResult : public IAsyncResult
{
    int m_refCount;
    int release()
    {
        const int remaining = --m_refCount;
        return remaining;
    }
    void* queryInterface(unsigned int iid) const
    {
        if (iid == IID_IBase || iid == IID_IAsyncResult)
            return const_cast<DummySyncResult*>(this);
        return 0;
    }
};
struct Other {
    int m_refCount;
};
'''


def linked():
    w = Writer(2)
    w.section('.text', bytes(64), address=0x1000, flags=6)
    w.section('.rodata', u32(27), address=0x3000)
    # Each weak-to-global transition is bounded by neighbouring file anchors.
    for file, name, pos in [('prior.cpp', 'prior', 0), ('StreamUtil.cpp', '_GLOBAL__I_'+stream.SEEK, 8),
                            ('MemStream.cpp', 'startup', 40)]:
        w.symbol(file, kind=4, binding=0, section=0xfff1)
        w.symbol(name, 0x1000+pos, 1, binding=0)
    w.symbol('priorWeak', 0x1001, 1, binding=2)
    w.symbol(stream.SEEK, 0x1002, 5)
    w.symbol('utilityWeak', 0x1009, 1, binding=2)
    for n, suffix in enumerate(('C2Ev', 'C1Ev', 'D2Ev', 'D1Ev', 'D0Ev')):
        w.symbol(PREFIX+suffix, 0x1010+n, 1)
    w.symbol(PREFIX+'4readEv', 0x1020, 2)
    w.symbol(PREFIX+'5clearEv', 0x1018, 2)
    w.symbol(stream.IID, 0x3000, 4, section=2, kind=1)
    return ELF(w.build())


class StreamSource(unittest.TestCase):
    def setUp(self):
        self.program = linked()
        self.sources = {stream.CPP: SOURCE, stream.HEADER: HEADER,
                        stream.IDS: 'const unsigned int IID_IAsyncResult  = 27u;\n'}
        self.pins = {k: sha256(v.encode()).hexdigest() for k, v in self.sources.items()}
        self.sources['IO/ModuleFile.cpp'] = '// retained'
        self.enterContext(patch.object(stream, 'PINS', self.pins))
        for field, file in (('UTILITY', 'StreamUtil.cpp'), ('STREAM', 'MemStream.cpp')):
            symbol = next(s for s in self.program.symtab if s.name == file)
            self.enterContext(patch.object(stream, field, f'{symbol.table}:{symbol.index}'))

    def test_split_reorders_whole_methods_by_address(self):
        before = self.sources.copy()
        result = stream.candidate(self.sources, self.program)
        self.assertEqual(self.sources, before)
        self.assertEqual(result.keys(), before.keys() | {stream.PATH})
        self.assertEqual(result['IO/ModuleFile.cpp'], before['IO/ModuleFile.cpp'])
        cpp, util, header = result[stream.CPP], result[stream.PATH], result[stream.HEADER]
        self.assertIn('MemStream::MemStream() : n(0) {}\nMemStream::~MemStream() {}', cpp)
        self.assertLess(cpp.index('::clear()'), cpp.index('::read()'))
        self.assertIn('if (n) { n = 0; }\n}', cpp)
        self.assertNotIn('bool calcSeek(', cpp)
        self.assertNotIn('MemStream::', util)
        self.assertIn('#include "IStream.h"', util)
        self.assertIn('#include <iostream>', util)
        self.assertEqual(util.count('bool calcSeek('), 1)
        self.assertLess(util.index('SEEKORIGIN_END'), util.index('SEEKORIGIN_CURRENT'))
        self.assertIn('if (offset > 0 || static_cast<unsigned int>(-offset) > size)', util)
        self.assertIn('pos = size - static_cast<unsigned int>(offset);', util)
        self.assertEqual(result[stream.IDS], 'extern const unsigned int IID_IAsyncResult;\n')
        self.assertEqual(header.count('volatile int m_refCount;'), 1)
        self.assertIn('struct Other {\n    int m_refCount;', header)
        self.assertIn('int remaining = m_refCount;\n        --remaining;\n        m_refCount = remaining;', header)
        self.assertIn('if (iid == IID_IBase)\n', header)
        self.assertIn('if (iid == IID_IAsyncResult)\n', header)
        self.assertEqual(header.count('return const_cast<DummySyncResult*>(this);'), 2)

    def test_changed_inputs_existing_utility_and_missing_sources(self):
        with self.assertRaises(ValueError):
            stream.candidate({**self.sources, stream.PATH: 'existing'}, self.program)
        for name in self.pins:
            for missing in (False, True):
                sources = self.sources.copy()
                if missing:
                    del sources[name]
                else:
                    sources[name] += '\n'
                with self.subTest(name=name, missing=missing), self.assertRaises(ValueError):
                    stream.candidate(sources, self.program)

    def test_ambiguous_or_contradictory_symbol_evidence(self):
        for name, changes in [(stream.IID, {}), (stream.IID, dict(binding=2)), (stream.IID, dict(size=2)),
                              (stream.SEEK, {}), (stream.SEEK, dict(value=0x1024)),
                              ('StreamUtil.cpp', {}), ('_GLOBAL__I_'+stream.SEEK, dict(name='other')),
                              (PREFIX+'4readEv', dict(value=0x1019)), (PREFIX+'5clearEv', dict(binding=2))]:
            image = linked()
            symbol = next(s for s in image.symtab if s.name == name)
            if changes:
                for attr, value in changes.items():
                    setattr(symbol, attr, value)
            else:
                image.symtab.append(copy(symbol))
            with self.subTest(name=name, changes=changes), self.assertRaises(ValueError):
                stream.candidate(self.sources, image)
        pos = self.program.section(2).offset
        self.program.data = self.program.data[:pos]+u32(28)+self.program.data[pos+4:]
        with self.assertRaisesRegex(ValueError, 'value'):
            stream.candidate(self.sources, self.program)

    def test_repinned_source_never_discards_extra_code(self):
        for edit in ('int additional;', 'void MemStream::extra() {}', 'int MemStream::read() { return 0; }'):
            changed = SOURCE.replace('// a brace', edit+'\n// a brace')
            self.pins[stream.CPP] = sha256(changed.encode()).hexdigest()
            with self.subTest(edit=edit), self.assertRaises(ValueError):
                stream.candidate({**self.sources, stream.CPP: changed}, self.program)
