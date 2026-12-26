"""Private interface proposals use each class's own verified ID reads."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_interface_reads as reads, auto_interface_variants as variants, auto_ref_family as family, build

_PATH, _HEADER = 'src/Example.cpp', 'src/Example.h'
_IDS = b'''#ifndef CORE_IDS_H
#define CORE_IDS_H
namespace dice {
namespace hfe {
extern const unsigned int IID_Base;
extern const unsigned int IID_Service;
const unsigned int IID_Example = 7;
const unsigned int CID_Example = 8;
const unsigned int IID_Helper = 9;
namespace io {
const unsigned int IID_Sink = 10;
}
}
}
#endif
'''
_DECLARATION = b'''#include "Base.h"
namespace dice {
namespace hfe {
class Example : public Service, public io::Sink {
public:
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getClassID() const {
        extern unsigned int CID_Example;
        return CID_Example;
    }
    virtual unsigned int getInterfaceID() {
        extern unsigned int IID_Example;
        return IID_Example;
    }
};
}
}
'''
_TEXT = '''#include "Example.h"
#include "Core/Ids.h"
namespace dice {
namespace hfe {
class Helper : public Service {
public:
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual unsigned int getInterfaceID() const;
    int m_count;
};
void Helper::addRef()
{
    ++m_count;
}

inline int Helper::getRef()
{
    return m_count;
}

inline int Helper::release()
{
    const int count = --m_count;
    if (!count)
        delete this;
    return count;
}

void* Helper::queryInterface(unsigned int id) const
{
    if (id == IID_Base || id == IID_Service || id == IID_Helper)
        return const_cast<Helper*>(this);
    return 0;
}

unsigned int Helper::getInterfaceID() const
{
    return IID_Helper;
}

void* Example::queryInterface(unsigned int id) const
{
    Example* p = const_cast<Example*>(this);
    if (id == IID_Base || id == IID_Service ||
        id == IID_Example)
    {
        return p;
    }
    if (id == io::IID_Sink)
        return static_cast<io::Sink*>(p);
    return 0;
}

void Example::run() /* recon:example */ { BF_ASSERT(value); } /* end:example */
}
}
'''
_PRIMARY = bytes.fromhex('5589e58b550c3b15002000008b4d0889c874133b1504200000740b31c03b15102000000f44c15dc3')
_SECONDARY = bytes.fromhex('5589e58b4d0c3b0d002000008b450889c2741e3b0d0420000074163b0d08200000740e'
                           '83c00431d23b0d142000000f44d05d89d0c3')
_WIDE = bytes.fromhex('5589e583ec08895dfc8b55088b5a044b85db895a04751985d274158b02891424ff90a8000000'
                      '8d76008dbc270000000089d88b5dfc89ec5dc3')

_STORED = {
    'checks order {"name": ".rodata"}',
    'checks data {"alignment": 4, "name": "_ZN4dice3hfe11CID_ExampleE", "size": 4}',
    'checks data {"alignment": 4, "name": "_ZN4dice3hfe11IID_ExampleE", "size": 4}',
    'checks rodata {"name": ".rodata+0x0", "size": 4}',
    'checks rodata {"name": ".rodata+0x4", "size": 4}',
    'span [[2, ".rodata", 4, ""], 8200, 8208]',
}


def _load(address):
    return b'\x55\xa1'+u32(address)+b'\x89\xe5\x5d\xc3'


def binary(linked, *, primary=_PRIMARY, secondary=_SECONDARY, wide=_WIDE, address=0x2008,
           visibility=0, flags=2, duplicate=False, storage=None, relocated=False, wrong_offset=False):
    writer = Writer(2 if linked else 1)
    methods = [
        ('_ZNK4dice3hfe7Example14queryInterfaceEj', secondary, 1),
        ('_ZN4dice3hfe7Example14getInterfaceIDEv', _load(address), 2),
        ('_ZNK4dice3hfe7Example10getClassIDEv', _load(0x200c), 2),
        ('_ZNK4dice3hfe6Helper14queryInterfaceEj', primary, 1),
        ('_ZNK4dice3hfe6Helper14getInterfaceIDEv', _load(0x2010), 1),
        ('_ZN4dice3hfe6Helper6addRefEv', bytes.fromhex('5589e58b55088b4204408942045dc3'), 1),
        ('_ZN4dice3hfe6Helper6getRefEv', bytes.fromhex('5589e58b45085d8b4004c3'), 2),
        ('_ZN4dice3hfe6Helper7releaseEv', wide, 2),
    ]
    if not linked and storage:
        for i, offset in [(1, 4 if wrong_offset else 0), (2, 4)]:
            methods[i] = methods[i][0], _load(offset), 2
    address = 0x1000 if linked else 0
    writer.section('.text', b''.join(data for _, data, _ in methods), address=address, flags=6)
    for name, data, binding in methods:
        writer.symbol(name, address, len(data), binding=2 if linked else binding)
        address += len(data)
    if linked:
        words = ['8IID_Base', '11IID_Service', '11IID_Example', '11CID_Example', '10IID_Helper', '2io8IID_Sink']
        section = writer.section('.rodata', b''.join(u32(i) for i in range(5, 11)),
                                 flags=flags, address=0x2000, align=4)
        for i, word in enumerate(words):
            writer.symbol('_ZN4dice3hfe'+word+'E', 0x2000+4*i, 4, kind=1, section=section, visibility=visibility)
        if duplicate:
            writer.symbol('_ZN4dice3hfe11IID_ExampleE', 0x2008, 4, kind=1, section=section)
    elif storage:
        section = writer.section('.rodata', b''.join(map(u32, storage)), flags=flags, align=4)
        anchor = writer.symbol('', kind=3, binding=0, section=section)
        writer.relocation(1, [(len(secondary)+2, anchor, 1), (len(secondary)+12, anchor, 1)])
        sym = writer.symbol('_ZN4dice3hfe11CID_ExampleE', 4, 4, kind=1, binding=0, section=section)
        writer.symbol('_ZN4dice3hfe11IID_ExampleE', 0, 4, kind=1, binding=0, section=section)
        if relocated:
            writer.relocation(section, [(0, sym, 1)])
    return ELF(writer.build())


class InterfaceReadTests(unittest.TestCase):
    def setUp(self):
        self.image = binary(True)
        self.obj = binary(False)
        self.facts = []
        self.wanted = {}
        for name, entries in self.image.functions.items():
            key = build.record_key(entries[0])
            if self.obj.functions[name][0].binding == 2:
                self.facts.extend(['checks function '+key, 'binding '+key])
            else:
                self.wanted[key] = name
        self.owner = SimpleNamespace(path=_PATH, rows={'3:89': dict(facts=self.facts, state='exact')})
        self.files = {_PATH: _TEXT.encode(), _HEADER: _DECLARATION, variants.REGISTRY: _IDS}

    def choices(self, reference=None):
        return list(family._alternatives(self.image, self.obj, self.owner, self.files, _HEADER,
                                         reference or self.files[_PATH].decode(), set(), self.wanted))

    def dispatches(self):
        return [t for t in self.choices() if t[0] == 'linked interface dispatch']

    def inferred(self):
        return list(family._getter_dispatch(self.image, self.obj, self.owner, self.files, _HEADER, _TEXT))

    def test_group_checks_both_classes_and_keeps_source_lines(self):
        group, = family._linked_group(self.image, self.obj, self.owner, self.files, _HEADER, _TEXT, self.wanted)
        label, members, edits = group
        self.assertEqual((label, members), ('linked interface group', sorted(self.wanted)))
        self.assertEqual(group, self.inferred()[0])
        self.assertIn(b'volatile int m_count;', edits[_PATH])
        self.assertIn(b'inline void Helper::addRef()', edits[_PATH])
        self.assertIn(b'inline unsigned int Helper::getInterfaceID()', edits[_PATH])
        self.assertEqual(edits[_PATH].count(b'return const_cast<Helper*>(this);'), 3)
        self.assertIn(b'&static_cast<io::Sink&>(*const_cast<Example*>(this))', edits[_HEADER])
        self.assertNotIn(b'extern unsigned int', edits[_HEADER])
        self.assertIn(b'return CID_Example;', edits[_HEADER])
        self.assertIn(b'return IID_Example;', edits[_HEADER])
        self.assertEqual(edits[variants.REGISTRY].count(b'extern const unsigned int'), 6)
        marker = next(line for line in _TEXT.splitlines() if 'recon:' in line)
        self.assertEqual(_TEXT.splitlines().index(marker), edits[_PATH].decode().splitlines().index(marker))
        self.assertEqual(edits[_PATH].count(b'\n'), _TEXT.count('\n'))
        self.assertEqual(self.files[_PATH], _TEXT.encode())

    def test_direct_and_alias_receivers_verify_the_same_complete_branch_order(self):
        expected, = self.dispatches()
        direct = (_TEXT.replace('    Example* p = const_cast<Example*>(this);\n', '')
                  .replace('return p;', 'return const_cast<Example*>(this);')
                  .replace('return static_cast<io::Sink*>(p);',
                           '{\n        return static_cast<io::Sink*>(\n            const_cast<Example*>(this));\n    }'))
        self.files[_PATH] = direct.encode()
        found, = self.dispatches()
        self.assertEqual(found[2][_HEADER], expected[2][_HEADER])
        self.assertFalse(any(t[0] == 'linked interface dispatch' for t in self.choices(_TEXT)))

    def test_immutable_objects_getter_facts_and_jump_targets_are_mandatory(self):
        for args in [dict(visibility=2), dict(duplicate=True), dict(flags=3), dict(address=0x200c),
                     dict(secondary=_SECONDARY.replace(u32(0x2004), u32(0x2008))),
                     dict(secondary=_SECONDARY.replace(b'\x74\x1e', b'\x74\x1d')),
                     dict(secondary=_SECONDARY.replace(b'\xc0\x04', b'\xc0\x05'))]:
            with self.subTest(args=args):
                self.image = binary(True, **args)
                self.assertFalse(self.dispatches())
        self.image = binary(True)
        for fact in self.facts[:4]:
            self.facts.remove(fact)
            self.assertFalse(self.dispatches())
            self.facts.append(fact)
        self.files[variants.REGISTRY] = _IDS.replace(b'= 8;', b'= 88;')
        self.assertFalse(self.dispatches())

    def test_only_a_supported_source_form_can_use_a_base_adjustment(self):
        for old, new in [('return p;', 'return other;'), ('id == io::', 'n == io::'),
                         ('io::IID_Sink', 'other::IID_Sink'), ('io::Sink*', 'void*'),
                         ('return p;', 'p = other; return p;'), ('id == IID_Example', 'id != IID_Example')]:
            with self.subTest(new=new):
                self.files[_PATH] = _TEXT.replace(old, new).encode()
                self.assertFalse(self.dispatches())
        self.files[_PATH] = _TEXT.encode()
        self.files['src/Other.h'] = b'void* operator &(io::Sink&);'
        self.assertFalse(self.dispatches())

    def test_open_sources_and_unverified_inline_counters_do_not_qualify(self):
        self.owner.rows['3:89']['state'] = 'different'
        self.assertFalse(self.inferred())
        self.owner.rows['3:89']['state'] = 'exact'
        self.owner.rows['3:90'] = dict(state='exact', facts=[])
        self.assertFalse(self.inferred())
        del self.owner.rows['3:90']
        self.image = binary(True, wide=_WIDE.replace(b'\xa8', b'\xa9'))
        self.assertFalse(any(t[0] == 'local counter increment' for t in self.choices()))
        self.image = binary(True)
        for old, new in [('delete this', 'delete other'), ('return m_count', 'return m_other'),
                         ('int m_count;', 'long m_count;'), ('inline int Helper::getRef', 'int Helper::getRef')]:
            self.files[_PATH] = _TEXT.replace(old, new).encode()
            self.assertFalse(any(t[0] == 'local counter increment' for t in self.choices()))

    def test_already_external_ids_do_not_exclude_a_dispatch(self):
        _, _, staged = self.inferred()[0]
        self.files[variants.REGISTRY] = staged[variants.REGISTRY]
        self.assertEqual(self.inferred()[0][1], sorted(self.wanted))
        self.assertEqual(reads._reads(_PRIMARY), (False, [0x2000, 0x2004, 0x2010]))
        self.assertIsNone(reads._reads(_PRIMARY.replace(b'\x74\x13', b'\x74\x12')))

    def test_only_a_whole_verified_contribution_keeps_the_old_storage(self):
        self.obj = binary(False, storage=(7, 8))
        self.facts.extend(_STORED)
        edits = self.inferred()[0][2]
        self.assertIn(b'const unsigned int IID_Example = 7;', edits[variants.REGISTRY])
        self.assertIn(b'const unsigned int CID_Example = 8;', edits[variants.REGISTRY])
        self.assertIn(b'extern const unsigned int IID_Helper;', edits[variants.REGISTRY])
        self.assertIn(b'extern unsigned int IID_Example;', edits[_HEADER])
        self.assertIn(b' == const_cast<Example*>(this)->Example::getInterfaceID()', edits[_HEADER])
        self.assertEqual(edits[_PATH].count(b'\n'), _TEXT.count('\n'))
        for missing in _STORED:
            self.facts.remove(missing)
            self.assertFalse(self.inferred())
            self.facts.append(missing)
        for kwargs in [dict(flags=3), dict(storage=(8, 7)), dict(storage=(7, 8, 9)),
                       dict(relocated=True), dict(wrong_offset=True)]:
            self.obj = binary(False, **(dict(storage=(7, 8)) | kwargs))
            self.assertFalse(self.inferred())

    def test_queue_projects_before_retaining_storage_and_skips_stale_requests(self):
        root = Path(self.enterContext(TemporaryDirectory())).resolve()
        (root/'current/src').mkdir(parents=True)
        (root/'current'/_PATH).write_bytes(self.files[_PATH])
        self.owner.items = {'3:89': dict(prototype='dice::hfe::Example::run()')}
        self.owner.dependencies = {}
        self.owner.clean = lambda _: None
        self.obj = binary(False, storage=(7, 8))
        self.facts.extend(_STORED)
        registry = variants.REGISTRY
        installed = self.inferred()[0][2][registry]
        policy = SimpleNamespace(partial={}, live={registry: 'installed'}, sources={registry: installed})
        queue = SimpleNamespace(root=root, view=SimpleNamespace(root=root, pool_unit='3:1'), policy=policy,
                                plan=dict(units={'3:1': _PATH}, profile={}), rows=self.owner.rows,
                                state=dict(snapshot='current', files=self.files))
        self.enterContext(patch.object(family.auto_issue_replay, 'checked_owner', return_value=(self.owner, self.files)))
        self.enterContext(patch.object(family.auto_type_plan, '_identity'))
        self.enterContext(patch.object(family.auto_data, '_cached', return_value=self.obj))
        self.enterContext(patch.object(family.auto_class_examples, '_pinned', return_value=self.files[_PATH]))
        stamp, _, proposal, edits = family._prepare(queue, self.image)
        self.assertEqual(proposal['type'], 'linked interface group')
        self.assertEqual(edits[registry], installed)
        self.assertIn(b'::getInterfaceID()', edits[_HEADER])
        queue.state['type_trials'] = {stamp: dict(status='rejected')}
        self.assertNotEqual(family._prepare(queue, self.image)[0], stamp)
        policy.weak_snapshots = {'3:1': 'stale'}
        proposal = family._prepare(queue, self.image)
        if proposal:
            self.assertNotIn(proposal[2]['type'], ('linked interface group', 'linked interface dispatch'))
