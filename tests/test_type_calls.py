"""The migration accepts a typed adapter only after its primary slot is reviewed."""
from hashlib import sha256
import unittest

from recon.type_calls import migrate


RAW = '''#include "IO/Stream/MemStream.h"
template<class Fn> inline Fn slot(void* object, unsigned int ordinal) {
    return (*static_cast<Fn**>(object))[ordinal];
}
int streamLength(dice::hfe::io::MemStream* stream) {
    typedef int (*Size)(dice::hfe::io::MemStream*);
    return slot<Size>(stream, 14)(stream);
}
'''
NAMED = RAW.replace('    typedef int (*Size)(dice::hfe::io::MemStream*);\n', '').replace(
    'slot<Size>(stream, 14)(stream)', 'stream->getSize()')
DIRECT = '''#include "IO/Stream/MemStream.h"
int streamLength(dice::hfe::io::MemStream* stream) {
    typedef int (*Size)(dice::hfe::io::MemStream*);
    void* p = stream;
    return (*static_cast<Size**>(p))[14](stream);
}
'''


def review(text):
    return dict(path='caller.cpp', sha256=sha256(text.encode()).hexdigest(), function='streamLength',
                helper='slot', receiver='stream', index=14, symbol='33:37348', method='getSize')


class CallTests(unittest.TestCase):
    def setUp(self):
        self.slot = dict(index=14, symbol='33:37348', method='getSize', parameters='',
                         const=False, return_type='int')
        self.interface = dict(owner='dice::hfe::io::MemStream', table='_ZTVN4dice3hfe2io9MemStreamE',
                              slots=[None]*14+[self.slot])
        self.sources = {'caller.cpp': RAW, 'other.cpp': RAW}

    def test_rewrites_call_and_removes_only_its_local_typedef_in_a_copy(self):
        revised, record = migrate(self.sources, self.interface, review(RAW))
        call = 'slot<Size>(stream, 14)(stream)'
        self.assertEqual(self.sources, {'caller.cpp': RAW, 'other.cpp': RAW})
        self.assertEqual(revised, {'caller.cpp': NAMED, 'other.cpp': RAW})
        self.assertEqual(record, dict(review(RAW), before=call, after='stream->getSize()', line=7,
                                     owner=self.interface['owner'], table=self.interface['table'],
                                     updated_sha256=sha256(NAMED.encode()).hexdigest()))
        with self.assertRaisesRegex(ValueError, 'stale'):
            migrate(revised, self.interface, review(RAW))

    def test_direct_lookup_requires_review_and_removes_both_local_declarations(self):
        sources = {'caller.cpp': DIRECT}
        site = dict(review(DIRECT), helper=None)
        revised, record = migrate(sources, self.interface, site)
        expected = '''#include "IO/Stream/MemStream.h"
int streamLength(dice::hfe::io::MemStream* stream) {
    return stream->getSize();
}
'''
        self.assertEqual(revised['caller.cpp'], expected)
        self.assertEqual(sources['caller.cpp'], DIRECT)
        self.assertEqual(record['before'], '(*static_cast<Size**>(p))[14](stream)')
        self.assertEqual(record['line'], 5)
        self.assertIsNone(record['helper'])
        for helper in ('slot', '', False, 0):
            with self.subTest(helper=helper), self.assertRaises(ValueError):
                migrate(sources, self.interface, dict(site, helper=helper))
        del site['helper']
        with self.assertRaises(ValueError):
            migrate(sources, self.interface, site)

    def test_direct_lookup_preserves_const(self):
        self.slot['const'] = True
        text = DIRECT.replace('dice::', 'const dice::').replace('void*', 'const void*')
        text = text.replace('Size**', 'Size* const*')
        revised, _ = migrate({'caller.cpp': text}, self.interface, dict(review(text), helper=None))
        self.assertIn('const dice::hfe::io::MemStream* stream', revised['caller.cpp'])
        self.assertIn('return stream->getSize();', revised['caller.cpp'])
        for changed in (text.replace('const void*', 'void*'), text.replace('Size* const*', 'Size**')):
            with self.subTest(changed=changed), self.assertRaises(ValueError):
                migrate({'caller.cpp': changed}, self.interface, dict(review(changed), helper=None))

    def test_direct_lookup_rejects_unproven_alias_or_different_call(self):
        for changed in (RAW, DIRECT.replace('p = stream;', 'p = other;'),
                        DIRECT.replace('p = stream;', 'p = stream; p = other;'),
                        DIRECT.replace('p = stream;', 'p = stream + 1;'),
                        DIRECT.replace('void* p = stream;', ''),
                        DIRECT.replace('>(p)', '>(stream)'), DIRECT.replace('[14]', '[56]'),
                        DIRECT.replace('Size**', 'Other**'), DIRECT.replace('typedef int', 'typedef bool'),
                        DIRECT.replace('[14](stream)', '[14](other)'), DIRECT.replace('static_cast', 'reinterpret_cast'),
                        DIRECT.replace('void* p = stream;', 'void* p = stream; /* Keep this */ int x;')):
            with self.subTest(changed=changed), self.assertRaises(ValueError):
                migrate({'caller.cpp': changed}, self.interface, dict(review(changed), helper=None))

    def test_reviewed_range_inside_a_larger_header(self):
        prefix = '#include "Other.h"\nvoid other() {} // streamLength\n'
        suffix = 'int more() { return 1; }\n'
        text = prefix+RAW+suffix
        site = dict(review(text), path='test/adapter.h', range=[4, 10])
        revised, report = migrate({site['path']: text}, self.interface, site)
        self.assertEqual(revised[site['path']], prefix+NAMED+suffix)
        self.assertEqual(report['line'], 9)
        with self.assertRaisesRegex(ValueError, 'stale'):
            migrate({site['path']: text+'\n'}, self.interface, site)
        with self.assertRaises(ValueError):
            migrate({'caller.cpp': text}, self.interface, review(text))

    def test_range_cannot_hide_conditions_or_ambiguous_context(self):
        for head, tail in (('#ifdef FOO', '#endif'), ('#define slot hidden', ''),
                           ('', '#define streamLength f'), ('', 'int streamLength();'),
                           ('void slot() {}', ''), ('namespace Other { int a;', '}'),
                           ('/*', '*/'), ('%:if 0', '%:endif'), ('// ignored'+chr(92), '')):
            text = head+'\n'+RAW+tail+'\n'
            with self.subTest(head=head, tail=tail), self.assertRaises(ValueError):
                migrate({'caller.cpp': text}, self.interface, dict(review(text), range=[2, 9]))
        for span in ([0, 8], [1, 9], [3, 8], [8, 1], [True, 8], [], '1:8', None):
            with self.subTest(span=span), self.assertRaises(ValueError):
                migrate(self.sources, self.interface, dict(review(RAW), range=span))

    def test_const_and_forwarded_parameters(self):
        text = '''template<typename F> F slot(const void* p, unsigned int i) {
    return (*static_cast<F* const*>(p))[i];
}
inline void streamLength(const Example* stream, unsigned int n, const char* label) {
    typedef void (*Action)(const Example*, unsigned int, const char*);
    slot<Action>(stream, 0)(stream, n, label);
}
'''
        entry = dict(index=0, method='show', symbol='3:2', const=True,
                     parameters='unsigned int, const char*', return_type='void')
        interface = dict(owner='Example', table='_ZTV7Example', slots=[entry])

        def convert(source):
            site = dict(review(source), method='show', index=0, symbol='3:2')
            return migrate({'caller.cpp': source}, interface, site)

        revised, record = convert(text)
        self.assertEqual(record['after'], 'stream->show(n, label)')
        self.assertIn('    stream->show(n, label);', revised['caller.cpp'])
        self.assertNotIn('typedef', revised['caller.cpp'])
        for changed in (text.replace('const Example*', 'Example*'),
                        text.replace('F* const*', 'F**'),
                        text.replace(', n, label', ', label, n'),
                        text.replace(', n, label', ', n++, label'),
                        text.replace(', n, label', ', label'),
                        text.replace('unsigned int, const char*', 'int, const char*')):
            with self.subTest(changed=changed), self.assertRaises(ValueError):
                convert(changed)

    def test_rejects_unreviewed_and_inconsistent_identity(self):
        for update in (dict(index=13), dict(index=15), dict(index=-1), dict(index=14.0),
                       dict(symbol='33:37349'), dict(method='getPosition'), dict(method='getSize(); f'),
                       dict(receiver='other'), dict(function='other'), dict(helper='other'),
                       dict(after='arbitrary'), dict(path='../caller.cpp'), dict(sha256='')):
            with self.subTest(update=update), self.assertRaises(ValueError):
                migrate(self.sources, self.interface, dict(review(RAW), **update))
        for change in (dict(owner='MemStream'), dict(table='_ZTI9MemStream'), dict(slots=[None]*15),
                       dict(slots=self.interface['slots']+[dict(self.slot, index=15)])):
            with self.subTest(change=change), self.assertRaises(ValueError):
                migrate(self.sources, dict(self.interface, **change), review(RAW))

    def test_rejects_insufficient_slot_and_signature_evidence(self):
        for update in (dict(index=13), dict(byte_offset=14), dict(subobject_offset=4),
                       dict(aliases=['other']), dict(this_adjustment=-4), dict(owner='Other'),
                       dict(state='unresolved'), dict(destructor='D0'), dict(parameters='int'),
                       dict(parameters=None), dict(return_type=None), dict(return_type='unsigned int'),
                       dict(const=True), dict(const=0)):
            interface = dict(self.interface, slots=[None]*14+[dict(self.slot, **update)])
            with self.subTest(update=update), self.assertRaises(ValueError):
                migrate(self.sources, interface, review(RAW))

    def test_reviewed_digest_alone_does_not_authorize_a_different_call(self):
        for changed in (RAW.replace('[ordinal]', '[ordinal / 4]'), RAW.replace('14)', '56)'),
                        RAW.replace('14)', '014)'), RAW.replace('14)', 'other)'),
                        RAW.replace('MemStream* stream', 'IStream* stream'),
                        RAW.replace('dice::hfe::io::MemStream*', 'void*'),
                        RAW.replace('typedef int', 'typedef long'), RAW.replace('(*Size)', '(*Other)'),
                        RAW.replace('slot<Size>(stream', 'slot<Size>(other'),
                        RAW.replace('(stream);', '(other);'), RAW.replace('(stream);', '(stream, 1);'),
                        RAW.replace('return slot', '// return slot'), RAW.replace('return slot', 'return "slot'),
                        RAW.replace('slot<Size>', 'slot/* comment */<Size>'),
                        RAW.replace('return slot', 'void* stream; return slot'),
                        '#define slot other\n'+RAW, '#if 0\n'+RAW+'#endif\n', RAW+RAW):
            with self.subTest(changed=changed), self.assertRaises(ValueError):
                migrate({'caller.cpp': changed}, self.interface, review(changed))
