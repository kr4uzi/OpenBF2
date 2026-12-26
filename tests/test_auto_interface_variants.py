"""Private reference-count and ID proposals require matching local evidence."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_interface_variants as variants, auto_ref_family as family, build, stream_tree
from recon.config import ReconError


_SOURCE = '''#include "../Example.h"
#include "../../Core/Ids.h"
namespace dice {
namespace hfe {
void Example::addRef() { ++m_count; }
int Example::release()
{
    const int remaining = m_count - 1;
    const bool last = (m_count == 1);
    m_count = remaining;
    if (last && this)
        delete this;
    return remaining;
}
void* Example::queryInterface(unsigned int iid) const
{
    if (iid == IID_Base || iid == IID_Example)
        return const_cast<Example*>(this);
    return 0;
}
void Example::check() { BF_ASSERT(flag); /* line 99 */ }
}
}
'''
_HEADER = b'''#include "Base.h"
namespace dice {
namespace hfe {
class Example {
public:
    virtual int getRef() { return m_count; }
    virtual int release();
    virtual void addRef();
    virtual void* queryInterface(unsigned int) const;
    int m_count;
};
}
}
'''
_IDS = b'''#ifndef CORE_IDS_H
#define CORE_IDS_H
namespace dice {
namespace hfe {
extern const unsigned int IID_Base;
const unsigned int IID_Example = 7;
const unsigned int CID_Unused = 42;
}
}
#endif
'''
_LIVE = b'''#ifndef CORE_IDS_H
#define CORE_IDS_H
namespace dice {
namespace hfe {
extern const unsigned int IID_Base;
}
}
#endif
'''


def binary(linked, *, offset=8, address=0x2000, classes=('Example',), direct=False, projected=False):
    writer = Writer(2 if linked else 1)
    methods = [
        ('6getRefEv', bytes.fromhex('5589e58b45085d8b4008c3')),
        ('7releaseEv', bytes.fromhex('5589e583ec08895dfc8b55088b5a084b85db895a08751985d274158b02891424ff5058'
                                     '8db6000000008dbc270000000089d88b5dfc89ec5dc3')),
        ('6addRefEv', bytes.fromhex('5589e58b55088b42')+bytes([offset, 64, 137, 66, offset, 93, 195])),
        ('14queryInterfaceEj', b'\x3b\x0d'+u32(address)+b'\xc3'),
    ]
    if projected:
        methods[3] = ('14queryInterfaceEj', bytes.fromhex('5589e58b4d0c3b0d')+u32(0x2040)
                      +bytes.fromhex('8b450889c274163b0d')+u32(address)
                      +bytes.fromhex('740e83c00431d23b0d')+u32(0x2080)+bytes.fromhex('0f44d05d89d0c3'))
    if direct:
        # The call target is ten bytes ahead of the return address. Its
        # displacement contains a newline, which must be treated as data.
        methods[1] = ('7releaseEv', bytes.fromhex('5589e583ec08895dfc8b45088b58084b85db8958087409'
                                                 '89d88b5dfc89ec5dc3890424e80a000000ebed'))
    address = 0x1000 if linked else 0
    writer.section('.text', b''.join(data for _, data in methods)*len(classes), address=address, flags=6)
    for cls in classes:
        for name, data in methods:
            prefix = '_ZNK' if name == '14queryInterfaceEj' else '_ZN'
            writer.symbol(prefix+'4dice3hfe'+str(len(cls))+cls+name, address, len(data), binding=2 if linked else 1)
            address += len(data)
    if linked:
        section = writer.section('.rodata', u32(7), flags=2, address=0x2000, align=4)
        writer.symbol('_ZN4dice3hfe11IID_ExampleE', 0x2000, 4, kind=1, section=section)
    return ELF(writer.build())


class InterfaceTests(unittest.TestCase):
    def setUp(self):
        self.image = binary(True)
        self.obj = binary(False)
        self.wanted = {build.record_key(v[0]): n for n, v in self.image.functions.items()}
        getter, = [k for k, n in self.wanted.items() if 'getRef' in n]
        del self.wanted[getter]
        self.facts = ['checks function '+getter, 'binding '+getter]
        self.owner = SimpleNamespace(path='src/Objects/Private/Example.cpp',
                                     rows={'3:99': dict(facts=self.facts)})
        self.header = 'src/Objects/Example.h'
        self.files = {self.header: _HEADER, self.owner.path: _SOURCE.encode(), variants.REGISTRY: _IDS}

    def choices(self, reference=_SOURCE):
        return list(family._alternatives(self.image, self.obj, self.owner, self.files, self.header,
                                         reference, set(), self.wanted))

    def inline(self, *, count='remaining', guard='remaining == 0'):
        """The release and getter already passed the same unit's comparison."""
        text = _SOURCE[:_SOURCE.index('int Example::release()')]+_SOURCE[_SOURCE.index('void* Example::'):]
        self.files[self.owner.path] = text.encode()
        release = ('    virtual int release() {\n'
                   '        // Keep the pre-deletion value\n'
                   '        const int '+count+' = --m_count;\n'
                   '        if ('+guard+') delete this;\n'
                   '        return '+count+';\n    }')
        self.files[self.header] = _HEADER.replace(b'    virtual int release();', release.encode())
        self.release, = [k for k, n in self.wanted.items() if 'release' in n]
        self.add, = [k for k, n in self.wanted.items() if 'addRef' in n]
        self.facts.extend(['header_copies function '+self.release, 'binding '+self.release])
        self.wanted = {}
        return text

    def increments(self):
        return [r for r in self.choices() if r[0] == 'counter increment']

    def test_existing_release_and_getter_can_offer_unrequested_increment(self):
        original = self.inline()
        proposal, = self.increments()
        self.assertEqual(proposal[1], [self.add])
        edits = proposal[2]
        self.assertEqual(set(edits), {self.header, self.owner.path})
        header = edits[self.header]
        self.assertIn(b'volatile int m_count;', header)
        self.assertIn(b'virtual void addRef() { ++m_count; }', header)
        self.assertIn(b'int remaining = m_count;\n        --remaining;\n        m_count = remaining;', header)
        self.assertIn(b'if (remaining == 0) delete this;', header)
        self.assertIn(b'// Keep the pre-deletion value', header)
        self.assertNotIn(b'Example::addRef', edits[self.owner.path])
        marker = 'void Example::check() { BF_ASSERT(flag); /* line 99 */ }'
        self.assertEqual(original.splitlines().index(marker),
                         edits[self.owner.path].decode().splitlines().index(marker))

    def test_direct_release_keeps_original_deallocation_and_checks_target(self):
        self.inline()
        self.image = binary(True, direct=True)
        self.files[self.header] = self.files[self.header].replace(b'delete this;', b'operator delete(this);')
        release, = self.image.functions['_ZN4dice3hfe7Example7releaseEv']
        target = release.value+release.size-2+10
        self.assertFalse(self.increments())
        self.image.plt[target] = '_ZdaPv'
        self.assertFalse(self.increments())
        self.image.plt[target] = '_ZdlPv'
        proposal, = self.increments()
        self.assertEqual(proposal[1], [self.add])
        header = proposal[2][self.header]
        self.assertIn(b'volatile int m_count;', header)
        self.assertIn(b'if (remaining == 0) operator delete(this);', header)
        self.assertNotIn(b'delete this;', header)
        original = self.files[self.header]
        for other in (b'delete this;', b'operator delete(other);', b'operator delete[](this);'):
            self.files[self.header] = original.replace(b'operator delete(this);', other)
            self.assertFalse(self.increments())
        self.files[self.header] = original
        self.image = binary(True)
        self.assertFalse(self.increments())

    def test_multiple_counters_are_tried_together_then_individually(self):
        self.inline()
        self.image = binary(True, classes=('Example', 'Sibling'))
        self.obj = binary(False, classes=('Example', 'Sibling'))
        for path in (self.header, self.owner.path):
            self.files[path] += self.files[path].replace(b'Example', b'Sibling')
        for name, symbols in self.image.functions.items():
            if 'Sibling' in name and ('getRef' in name or 'release' in name):
                sid = build.record_key(symbols[0])
                self.facts.extend(['checks function '+sid, 'binding '+sid])
        reference = _SOURCE+_SOURCE.replace('Example', 'Sibling')
        both, one, other = [r for r in self.choices(reference) if r[0] == 'counter increment']
        self.assertEqual(len(both[1]), 2)
        self.assertEqual(both[1], sorted(one[1]+other[1]))
        self.assertEqual(both[2][self.header].count(b'volatile int m_count;'), 2)
        self.assertNotIn(b'::addRef', both[2][self.owner.path])
        self.assertEqual(one[2][self.header].count(b'volatile int m_count;'), 1)
        self.assertEqual(other[2][self.header].count(b'volatile int m_count;'), 1)

    def test_inline_counter_requires_both_prior_bindings_and_contents(self):
        self.inline()
        for fact in list(self.facts):
            with self.subTest(fact=fact):
                self.facts.remove(fact)
                self.assertFalse(self.increments())
                self.facts.append(fact)
        self.image = binary(True, offset=12)
        self.assertFalse(self.increments())

    def test_inline_counter_preserves_null_check_and_multiline_getter(self):
        self.inline(guard='remaining == 0 && this != 0')
        data = self.files[self.header]
        data = data.replace(b'{ return m_count; }', b'{\n        return m_count;\n    }')
        self.files[self.header] = data.replace(b'int m_count;', b'/* +0x08 */ int    m_count; // counter')
        proposal, = self.increments()
        output = proposal[2][self.header]
        self.assertIn(b'/* +0x08 */ volatile int    m_count; // counter', output)
        self.assertIn(b'if (remaining == 0 && this != 0) delete this;', output)

    def test_inline_counter_declines_foreign_or_unrecognized_operations(self):
        self.inline(guard='!remaining')
        original = self.files[self.header]
        self.assertTrue(self.increments())
        for before, after in [(b'--m_count', b'--m_other'), (b'return m_count;', b'return m_other;'),
                              (b'delete this;', b'delete object;'), (b'int m_count;', b'long m_count;'),
                              (b'int m_count;', b'/* +0x10 */ int m_count;'),
                              (b'return remaining;', b'return remaining - 1;'),
                              (b'if (!remaining)', b'if (!remaining && allowed)')]:
            with self.subTest(after=after):
                self.files[self.header] = original.replace(before, after)
                self.assertFalse(self.increments())
        self.files[self.header] = original
        self.assertFalse(any(k == 'counter increment' for k, *_ in self.choices(
            _SOURCE.replace('++m_count', '++other'))))
        self.files[self.header] += b'int line = __LINE__;\n'
        self.assertFalse(self.choices())

    def test_group_before_independent_checks(self):
        grouped, linked, pair, *others = self.choices()
        self.assertEqual(grouped[:2], ('linked queryInterface', sorted(self.wanted)))
        self.assertEqual((len(linked[1]), len(pair[1])), (1, 2))
        self.assertEqual(pair[0], 'reference count')
        self.assertNotIn(variants.REGISTRY, pair[2])
        self.assertTrue(any(label == 'release' for label, *_ in others))
        edits = grouped[2]
        header = edits[self.header]
        self.assertIn(b'volatile int m_count;', header)
        self.assertIn(b'int remaining = m_count;', header)
        self.assertIn(b'#include "../Core/Ids.h"', header)
        self.assertNotIn(b'||', header)
        self.assertEqual(header.count(b'return const_cast<Example*>(this)'), 2)
        self.assertIn(b'extern const unsigned int IID_Example;', edits[variants.REGISTRY])
        self.assertEqual(_SOURCE.splitlines().index('void Example::check() { BF_ASSERT(flag); /* line 99 */ }'),
                         edits[self.owner.path].decode().splitlines().index(
                             'void Example::check() { BF_ASSERT(flag); /* line 99 */ }'))

    def test_typed_receiver_alias_keeps_id_order_and_base_types(self):
        body = '''{
    Example* const instance =
        const_cast<Example*>(this);
    if (iid == IID_Base
        || iid == IID_Example)
        return static_cast<Primary*>(instance);
    if (iid == other::IID_Second)
        return static_cast<other::Secondary*>(instance);
    return 0;
}'''
        cpp = _SOURCE[:_SOURCE.index('{', _SOURCE.index('::queryInterface'))]+body+'\n}\n}\n'
        self.files[self.owner.path] = cpp.encode()
        self.assertFalse(any(label == 'linked interface casts' for label, *_ in self.choices(cpp)))
        self.image = binary(True, projected=True)
        target, = self.image.functions['_ZNK4dice3hfe7Example14queryInterfaceEj']
        code = variants.auto_startup._code(self.image, target)
        proposals = self.choices(cpp)
        variants_only = [(members, edits) for label, members, edits in proposals if label == 'linked interface casts']
        self.assertEqual(len(variants_only), 2)
        members, edits = variants_only[-1]
        self.assertEqual(len(members), 1)
        header = edits[self.header].decode()
        self.assertNotIn('instance', header)
        self.assertEqual(header.count('return static_cast<Primary*>(const_cast<Example*>(this));'), 2)
        self.assertEqual(header.count('return &static_cast<other::Secondary&>(*const_cast<Example*>(this));'), 1)
        self.assertLess(header.index('== IID_Base'), header.index('== IID_Example'))
        self.assertLess(header.index('== IID_Example'), header.index('== other::IID_Second'))
        self.assertIn('return 0;', header)
        self.assertNotIn('||', header)
        self.assertNotIn('Example::queryInterface', edits[self.owner.path].decode())
        self.assertTrue(any(label == 'linked queryInterface' for label, *_ in proposals))
        for old, changed in [('(this)', '(other)'), ('Example* const', 'Example*'),
                             ('return 0;', 'return instance;'), ('Primary*', 'void*'),
                             ('Primary*>(instance)', 'Primary*>(other)'), ('||', '&&'),
                             ('IID_Base', 'read()'), ('const_cast<Example*>', 'const_cast<Other*>'),
                             ('iid == other::', 'alias == other::'), ('iid ==', 'instance =='),
                             ('other::Secondary', 'Primary'), ('|| iid == IID_Example', '')]:
            with self.subTest(changed=changed):
                self.assertIsNone(variants._interface_returns(body.replace(old, changed), 'example::Example', self.files, code))
        for pos in (18, 26, 29):
            amended = code[:pos]+bytes([code[pos]+1])+code[pos+1:]
            self.assertIsNone(variants._interface_returns(body, 'example::Example', self.files, amended))
        self.files['src/Primary.h'] = b'Primary* operator &(Primary&);'
        self.assertIsNone(variants._interface_returns(body, 'example::Example', self.files, code))

    def test_related_private_header_requires_a_requested_and_unique_definition(self):
        self.inline()
        consumer = 'src/Objects/Private/Consumer.cpp'
        self.files[consumer] = self.files.pop(self.owner.path)
        self.owner.path = consumer
        sibling, self.header = self.header, 'src/Objects/Private/Consumer.h'
        self.files[self.header] = b'// No interface class here.\n'
        self.assertFalse(self.choices())
        self.wanted = {build.record_key(entries[0]): name for name, entries in self.image.functions.items()
                       if name.endswith(('6addRefEv', '14queryInterfaceEj'))}
        increment, linked = self.choices()
        self.assertEqual(increment[:2], ('counter increment', [self.add]))
        self.assertEqual(increment[2].keys(), {consumer, sibling})
        self.assertIn(b'volatile int m_count;', increment[2][sibling])
        self.assertEqual(linked[0], 'linked queryInterface')
        self.assertEqual(linked[2].keys(), {consumer, sibling, variants.REGISTRY})
        self.assertIn(b'#include "../Core/Ids.h"', linked[2][sibling])
        self.assertEqual(linked[2][consumer].count(b'\n'), self.files[consumer].count(b'\n'))
        self.assertFalse(self.choices(_SOURCE.replace('++m_count', '++other').replace('IID_Base', 'IID_Other')))
        with patch.dict(self.files, {'src/Other/Example.h': self.files[sibling]}):
            self.assertFalse(self.choices())
        with patch.dict(self.files, {sibling: self.files[sibling]+b'int line = __LINE__;\n'}):
            self.assertFalse(self.choices())
        with patch.dict(self.files, {sibling: self.files[sibling].replace(b'Example {', b'Other {')}):
            self.assertFalse(self.choices())

    def test_require_matched_getter_and_same_field(self):
        self.facts.pop()
        self.assertFalse(any(len(m) > 1 for _, m, _ in self.choices()))

    def test_require_matching_increment_offset(self):
        self.image = binary(True, offset=12)
        self.assertFalse(any(len(m) > 1 for _, m, _ in self.choices()))

    def test_skip_changed_reference_or_location_sensitive_header(self):
        self.assertFalse(any(len(m) > 1 for _, m, _ in self.choices(_SOURCE.replace('++m_count', '++other'))))
        self.files[self.header] += b'int line = __LINE__;\n'
        self.assertFalse(self.choices())

    def test_missing_identifier_read_or_include(self):
        self.image = binary(True, address=0x2300)
        self.assertFalse(any(k.startswith('linked ') for k, *_ in self.choices()))
        self.assertIsNone(variants._include_registry(self.owner.path, self.header, '', _HEADER.decode()))

    def test_projected_registry_requires_proof_for_other_installed_externs(self):
        live = _LIVE.replace(b'namespace hfe {', b'namespace hfe {\nextern const unsigned int IID_Example;')
        with patch.dict(stream_tree.PINS, {stream_tree.IDS: sha256(_IDS).hexdigest()}):
            self.assertEqual(variants.project_registry(self.image, self.files, _IDS, live), live)
        bad = _IDS.replace(b'IID_Example = 7;', b'IID_Example = 9;')
        with patch.dict(stream_tree.PINS, {stream_tree.IDS: sha256(bad).hexdigest()}), self.assertRaises(ReconError):
            variants.project_registry(self.image, {**self.files, variants.REGISTRY: bad}, bad, live)

    def test_narrow_pinned_registry_before_shared_merge(self):
        proposed = self.choices()[0][2][variants.REGISTRY]
        with patch.dict(stream_tree.PINS, {stream_tree.IDS: sha256(_IDS).hexdigest()}):
            output = variants.project_registry(self.image, self.files, proposed, _LIVE)
            self.assertIn(b'extern const unsigned int IID_Example;', output)
            self.assertIn(b'extern const unsigned int IID_Base;', output)
            self.assertNotIn(b'CID_Unused', output)
            conflict = _LIVE.replace(b'extern const unsigned int IID_Base;', b'const unsigned int IID_Base = 1;')
            with self.assertRaises(ReconError):
                variants.project_registry(self.image, self.files, proposed, conflict)
