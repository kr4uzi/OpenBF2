"""The publication candidate contains only the two stream units and their headers."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import comparison, stream_checks, stream_tree as tree
from recon.config import ReconError


def fingerprint(text):
    return sha256(text.encode()).hexdigest()


def guarded(name, body):
    return '#ifndef '+name+'\n#define '+name+'\n'+body+'\n#endif\n'


def fixture():
    ids = ['IStream', 'INonlinearStream', 'IMemMapStream', 'IMemStream', 'IAsyncStream', 'IAsyncResult']
    identifiers = '\n'.join('extern const unsigned int IID_'+name+';' for name in reversed(ids))
    return {
        tree.DEBUG: guarded('CORE_DEBUG_H', '''#include <sstream>
#include <string>
namespace dice {
namespace hfe {
enum DebugType { Extra = 1, DebugTypeAssert = 3, Other = 5 };
void unused();
class Debug
{
public:
    Debug(DebugType type, const std::string& file, int line, const std::string& name);
    ~Debug();
    void unused();
private:
    std::ostringstream output;
};
void more();
}
}'''),
        tree.BASE: guarded('CORE_IBASE_H', '''#ifndef BF2_HFE_IBASE_DEFINED
#define BF2_HFE_IBASE_DEFINED
class IBase { public: virtual void release() = 0; };
#endif'''),
        tree.IDS: guarded('CORE_IDS_H', '''namespace dice { namespace hfe {
extern const unsigned int IID_IBase;
const unsigned int unused = 7;
namespace io {
'''+identifiers+'\nextern const unsigned int CID_Unused;\n} } }'),
        tree.STREAM: guarded('IO_STREAM_ISTREAM_H', '''#include <string>
#include <vector>
#include "../../Core/IBase.h"
class IStream {};
bool calcSeek();
inline bool read(IStream*, std::string&)
{
    return false;
}'''),
        tree.MEMORY: guarded('IO_STREAM_MEMSTREAM_H', '''#include "IStream.h"
#include "../../Core/Ids.h"
// external comments 0xABCDEF
class MemStream { public: void clear(); };'''),
        tree.CPP: '''#include "MemStream.h"
#include "../../Core/Debug.h"
#include <iostream>
static const bool streamChecks = false;

// comment 0x123456
void MemStream::clear()
{
    const char* label = "a // b";
}
'''+''.join(
            'void MemStream::'+method+'()\n{\n    if (streamChecks && !('+predicate+'))\n'
            '        Debug(DebugTypeAssert, __FILE__, __LINE__, "'+predicate+'");\n}\n'
            for method, predicate in stream_checks.CHECKS.items()),
        tree.UTILITY: '''#include "IStream.h"
#include <iostream>
bool calcSeek()
{
    return true;
}
''',
        'IO/ModuleFile.cpp': 'void unrelated();',
    }


class StreamTree(unittest.TestCase):
    def setUp(self):
        self.sources = fixture()
        self.pins = {k: fingerprint(v) for k, v in self.sources.items() if k != 'IO/ModuleFile.cpp'}
        self.assertEqual(self.pins.keys(), tree.PINS.keys())
        self.enterContext(patch.object(tree, 'PINS', self.pins))

    def test_order_independent_isolated_subset(self):
        saved = self.sources.copy()
        result = tree.candidate(self.sources)
        self.assertEqual(self.sources, saved)
        self.assertEqual(result, tree.candidate(dict(reversed(saved.items()))))
        self.assertEqual(result.keys(), self.pins.keys())
        for text in result.values():
            comparison.style(text.replace(tree.ASSERT_MACRO, ''), header=True)
            self.assertNotIn('0x', text)
            self.assertTrue(text.endswith('\n'))
        self.assertIn('const char* label = "a // b";', result[tree.CPP])
        self.assertIn('bool calcSeek()', result[tree.UTILITY])
        self.assertIn('bool calcSeek();', result[tree.STREAM])
        self.assertIn('#include <iostream>', result[tree.CPP])
        self.assertIn('#include <iostream>', result[tree.UTILITY])

    def test_macro_owns_location_and_stringizes_each_call_site(self):
        result = tree.candidate(self.sources)
        cpp, debug = result[tree.CPP], result[tree.DEBUG]
        self.assertTrue(debug.endswith(tree.ASSERT_MACRO+'\n\n#endif\n'))
        self.assertIn('static const bool assertionsEnabled = false;', debug)
        self.assertEqual(debug.count('#define BF_ASSERT(condition)'), 1)
        self.assertEqual(debug.count('__FILE__, __LINE__, #condition'), 1)
        self.assertIn('::dice::hfe::assertionsEnabled && !(condition)', debug)
        self.assertEqual(cpp.count('BF_ASSERT('), 7)
        self.assertIn('BF_ASSERT(!m_buffer);', cpp)
        for method, condition in stream_checks.CHECKS.items():
            self.assertIn('MemStream::'+method+'()\n{\n    BF_ASSERT('+condition+');', cpp)
        for token in ('streamChecks', 'Debug(', '__LINE__', '__FILE__'):
            self.assertNotIn(token, cpp)
        with self.assertRaises(ReconError):
            comparison.style(tree.ASSERT_MACRO, header=True)

    def test_mismatched_expression_text_is_rejected_even_after_repinning(self):
        cpp = self.sources[tree.CPP].replace('"!m_buffer"', '"m_buffer"')
        with patch.dict(self.pins, {tree.CPP: fingerprint(cpp)}), self.assertRaisesRegex(ValueError, 'setMaxSize'):
            tree.candidate({**self.sources, tree.CPP: cpp})

    def test_minimal_header_surface(self):
        result = tree.candidate(self.sources)
        self.assertNotIn('BF2_HFE_IBASE_DEFINED', result[tree.BASE])
        self.assertIn('virtual void release() = 0;', result[tree.BASE])
        self.assertNotIn('inline bool read(', result[tree.STREAM])
        self.assertNotIn('<vector>', result[tree.STREAM])
        ids = result[tree.IDS]
        self.assertEqual(ids.count('extern const unsigned int IID_'), 7)
        self.assertLess(ids.index('IID_IBase'), ids.index('namespace io'))
        self.assertLess(ids.index('namespace io'), ids.index('IID_IAsyncResult'))
        self.assertNotIn('CID_', ids)
        self.assertNotIn('unused', ids)
        debug = result[tree.DEBUG]
        self.assertIn('DebugTypeAssert = 3', debug)
        self.assertIn('Debug(DebugType type', debug)
        self.assertIn('~Debug();', debug)
        self.assertIn('std::ostringstream output;', debug)
        for unrelated in ('Extra', 'Other', 'unused', 'more'):
            self.assertNotIn(unrelated, debug)

    def test_each_input_required_and_pinned(self):
        for path in self.pins:
            for missing in (False, True):
                sources = self.sources.copy()
                if missing:
                    del sources[path]
                else:
                    sources[path] += '\n'
                before = sources.copy()
                with self.subTest(path=path, missing=missing), self.assertRaises(ValueError):
                    tree.candidate(sources)
                self.assertEqual(before, sources)

    def test_changed_anchors_and_unsupported_style_after_repin(self):
        for path, before, after, error in [
                (tree.IDS, 'IID_IAsyncResult', 'missing', ValueError),
                (tree.BASE, 'BF2_HFE_IBASE_DEFINED', 'other', ValueError),
                (tree.DEBUG, 'DebugTypeAssert = 3', 'DebugTypeAssert = 4', ValueError),
                (tree.STREAM, 'inline bool read', 'inline bool hidden', ValueError),
                (tree.MEMORY, 'class MemStream', '#pragma once\nclass MemStream', ReconError),
                (tree.UTILITY, 'return true;', 'asm("nop"); return true;', ReconError)]:
            text = self.sources[path].replace(before, after)
            with self.subTest(path=path), patch.dict(self.pins, {path: fingerprint(text)}):
                with self.assertRaises(error):
                    tree.candidate({**self.sources, path: text})
