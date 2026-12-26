"""Private weak-symbol work uses measured inputs and leaves publication to the normal replay."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_discover, auto_interface_variants as variants, auto_ref_family as family, build, stream_tree
from recon.config import ReconError

_PATH, _HEADER = 'src/Example.cpp', 'src/Example.h'
_CPP = '''namespace dice {
namespace hfe {
inline unsigned int Example::getClassID() const { return CID_Example; }
inline void* Example::queryImplementation(unsigned int id) { return id == CID_Example ? this : 0; }
}
}
'''
_IDS = b'''#ifndef CORE_IDS_H
#define CORE_IDS_H
namespace dice {
namespace hfe {
const unsigned int CID_Example = 7;
const unsigned int CID_Unused = 12;
}
}
#endif
'''


def binary(linked, entries, *, binding=None, other=False):
    writer = Writer(2 if linked else 1)
    addr = 0x1000 if linked else 0
    writer.section('.text', b''.join(data for _, data in entries), address=addr, flags=6)
    for name, data in entries:
        writer.symbol(name, addr, len(data), binding=binding or (2 if linked else 1))
        addr += len(data)
    if linked:
        section = writer.section('.rodata', u32(7)+(u32(12) if other else b''), flags=2, address=0x2000, align=4)
        writer.symbol('_ZN4dice3hfe11CID_ExampleE', 0x2000, 4, kind=1, section=section)
        if other:
            writer.symbol('_ZN4dice3hfe9CID_OtherE', 0x2004, 4, kind=1, section=section)
    return ELF(writer.build())


class DependencyJobs(unittest.TestCase):
    def prepare(self, entries, *, binding=1, cpp=_CPP, header=''):
        self.image = binary(True, entries)
        self.obj = binary(False, entries, binding=binding)
        self.wanted = {build.record_key(defs[0]): name for name, defs in self.image.functions.items()}
        self.facts = []
        self.owner = SimpleNamespace(path=_PATH, rows={'3:89': dict(facts=self.facts)})
        self.files = {_PATH: cpp.encode(), _HEADER: header.encode(), variants.REGISTRY: _IDS}

    def jobs(self, reference=None):
        return list(family._alternatives(self.image, self.obj, self.owner, self.files, _HEADER,
                                         reference or self.files[_PATH].decode(), set(), self.wanted))

    def test_getter_and_dispatch_move_together_only_for_a_shared_verified_read(self):
        cpp = _CPP.replace('inline ', '').replace('CID_Example ?', 'CID_Example || id == CID_Other ?')
        header = """#include "Core/Ids.h"
namespace dice {
namespace hfe {
class Example {
public:
    virtual unsigned int getClassID() const;
    virtual void* queryImplementation(unsigned int);
};
}
}
"""
        entries = [('_ZNK4dice3hfe7Example10getClassIDEv', b'\xa1'+u32(0x2000)+b'\xc3'),
                   ('_ZN4dice3hfe7Example19queryImplementationEj',
                    b'\x3b\x15'+u32(0x2000)+b'\x3b\x15'+u32(0x2004)+b'\xc3')]
        self.prepare(entries, cpp=cpp, header=header)
        self.image = binary(True, entries, other=True)
        self.files[variants.REGISTRY] = _IDS.replace(b'CID_Unused', b'CID_Other')
        pair, first, second = [job for job in self.jobs() if job[0].startswith('linked ')]
        self.assertEqual(pair[:2], ('linked ID pair', sorted(self.wanted)))
        self.assertEqual(first[:2], ('linked getClassID', ['4:1']))
        self.assertEqual(second[:2], ('linked queryImplementation', ['4:2']))
        edits = pair[2]
        self.assertEqual(edits[variants.REGISTRY], second[2][variants.REGISTRY])
        self.assertEqual(edits[variants.REGISTRY].count(b'extern const unsigned int'), 2)
        self.assertEqual(edits[_PATH].count(b'\n'), cpp.count('\n'))
        self.assertNotIn(b'Example::', edits[_PATH])
        self.assertIn(b'getClassID() const { return CID_Example; }', edits[_HEADER])
        self.assertEqual(edits[_HEADER].count(b'return this;'), 2)
        self.assertLess(edits[_HEADER].index(b'== CID_Example'), edits[_HEADER].index(b'== CID_Other'))
        with patch.dict(self.files, {variants.REGISTRY: self.files[variants.REGISTRY].replace(b'7;', b'8;')}):
            self.assertFalse(any(job[0] == 'linked ID pair' for job in self.jobs()))
        self.assertFalse(any(job[0] == 'linked ID pair' for job in self.jobs(
            cpp.replace('return CID_Example;', 'return CID_Other;'))))
        entries[1] = (entries[1][0], b'\x3b\x15'+u32(0x2004)+b'\xc3')
        self.image = binary(True, entries, other=True)
        self.assertFalse(any(job[0] == 'linked ID pair' for job in self.jobs()))

    def test_existing_weak_definitions_share_one_external_identifier_job(self):
        self.prepare([('_ZNK4dice3hfe7Example10getClassIDEv', b'\xa1'+u32(0x2000)+b'\xc3'),
                      ('_ZN4dice3hfe7Example19queryImplementationEj', b'\x3b\x15'+u32(0x2000)+b'\xc3')], binding=2)
        (kind, members, edits), = self.jobs()
        self.assertEqual((kind, members), ('linked weak IDs', sorted(self.wanted)))
        self.assertEqual(edits[_PATH], self.files[_PATH])
        self.assertEqual(edits[variants.REGISTRY],
                         _IDS.replace(b'const unsigned int CID_Example = 7;', b'extern const unsigned int CID_Example;'))
        self.assertFalse(self.jobs(_CPP.replace('CID_Example', 'CID_Something')))
        self.files[variants.REGISTRY] = _IDS.replace(b'= 7;', b'= 8;')
        self.assertFalse(self.jobs())

    def test_several_weak_reads_use_one_checked_registry_with_individual_fallbacks(self):
        cpp = _CPP.replace('id == CID_Example', 'id == CID_Other')
        entries = [('_ZNK4dice3hfe7Example10getClassIDEv', b'\xa1'+u32(0x2000)+b'\xc3'),
                   ('_ZN4dice3hfe7Example19queryImplementationEj', b'\x8b\x15'+u32(0x2004)+b'\xc3')]
        self.prepare(entries, binding=2, cpp=cpp)
        self.image = binary(True, entries, other=True)
        self.files[variants.REGISTRY] = _IDS.replace(b'CID_Unused', b'CID_Other')
        self.facts.extend('binding '+sid for sid in self.wanted)
        tasks = [dict(symbol=sid) for sid in self.wanted]
        wanted = family._provider_copies(self.owner, tasks, self.wanted)
        self.assertEqual(wanted, self.wanted)
        proposals = family._alternatives(self.image, self.obj, self.owner, self.files, _HEADER,
                                         cpp, set(), wanted, providers_only=True)
        combined, first, second = list(proposals)
        self.assertEqual(combined[:2], ('linked weak IDs', sorted(self.wanted)))
        self.assertEqual(first[1]+second[1], combined[1])
        for _, members, edits in (combined, first, second):
            self.assertEqual(edits.keys(), {_PATH, variants.REGISTRY})
            self.assertEqual(edits[_PATH], self.files[_PATH])
            self.assertEqual(edits[variants.REGISTRY].count(b'extern const unsigned int'), len(members))
        self.files[variants.REGISTRY] = self.files[variants.REGISTRY].replace(b'12;', b'13;')
        self.assertEqual(self.jobs()[0][1], first[1])
        self.assertEqual(len(self.jobs()), 1)

    def test_installed_sibling_needs_current_unambiguous_binding_without_content(self):
        self.prepare([('_ZNK4dice3hfe7Example10getClassIDEv', b'\xa1'+u32(0x2000)+b'\xc3')], binding=2)
        sid, = self.wanted
        jobs = [dict(symbol=sid)]
        self.facts.append('binding '+sid)
        self.assertEqual(family._provider_copies(self.owner, jobs, self.wanted), self.wanted)
        self.assertFalse(family._provider_copies(self.owner, [], self.wanted))
        self.assertFalse(family._provider_copies(self.owner, jobs, {sid: '_ZN4dice3hfe7Example6addRefEv'}))
        for fact in ('binding ', 'checks function ', 'header_copies function '):
            self.facts.append(fact+sid)
            self.assertFalse(family._provider_copies(self.owner, jobs, self.wanted))
            self.facts.pop()
        self.owner.rows['3:90'] = dict(facts=[])
        self.assertFalse(family._provider_copies(self.owner, jobs, self.wanted))

    def installed(self):
        key = '3:1'
        self.facts.extend('binding '+member for member in self.wanted)
        owner = self.owner
        owner.rows['3:89'].update(state='exact')
        owner.items = {'3:89': dict(symbol='3:89', prototype='dice::hfe::Example::step()')}
        owner.dependencies = {}
        owner.clean = lambda data: data
        root = Path(self.enterContext(TemporaryDirectory())).resolve()
        source = root/'current'/_PATH
        source.parent.mkdir(parents=True)
        source.write_bytes(self.files[_PATH])
        live = _IDS.replace(b'const unsigned int CID_Example = 7;', b'')
        inputs = {variants.REGISTRY: live, _HEADER: b'// shared\n'}
        policy = SimpleNamespace(partial={}, owners=None, mapped={}, live=family.auto_owners.hashes(inputs), sources=inputs,
                                 weak_snapshots={key: 'current'}, weak_members={key: self.wanted},
                                 weak_tasks=[dict(symbol=member, action='check local binding',
                                                  emitter=key, emitter_snapshot='current') for member in self.wanted])
        state = dict(snapshot='current', files=family.auto_owners.hashes(self.files))
        q = SimpleNamespace(root=root, interrupted=False, replay=[], refresh=lambda: None,
                            view=SimpleNamespace(pool_unit=key, root=root),
                            plan=dict(profile={}, units={key: _PATH}), policy=policy, rows=owner.rows, state=state)
        self.checked = self.enterContext(patch.object(family.auto_issue_replay, 'checked_owner', return_value=(owner, self.files)))
        self.enterContext(patch.object(family.auto_type_plan, '_identity'))
        self.cached = self.enterContext(patch.object(family.auto_data, '_cached', return_value=self.obj))
        self.enterContext(patch.object(family.auto_class_examples, '_pinned', return_value=source.read_bytes()))
        self.enterContext(patch.dict(stream_tree.PINS, {stream_tree.IDS: sha256(_IDS).hexdigest()}))
        return q

    def test_installed_sibling_allows_only_a_compatible_registry_projection(self):
        self.prepare([('_ZNK4dice3hfe7Example10getClassIDEv', b'\xa1'+u32(0x2000)+b'\xc3')], binding=2)
        member, = self.wanted
        q = self.installed()
        policy, key = q.policy, q.view.pool_unit
        _, _, proposal, edits = family._prepare(q, self.image)
        self.assertEqual(proposal['members'], [member])
        self.assertEqual(proposal['type'], 'linked weak IDs')
        self.assertEqual(edits.keys(), {_PATH, variants.REGISTRY})
        self.assertEqual(edits[_PATH], self.files[_PATH])
        self.assertIn(b'extern const unsigned int CID_Example;', edits[variants.REGISTRY])
        self.assertIn(b'const unsigned int CID_Unused = 12;', edits[variants.REGISTRY])
        with patch.dict(policy.weak_snapshots, {key: 'stale'}):
            self.assertIsNone(family._prepare(q, self.image))
        with patch.dict(policy.sources, {variants.REGISTRY: _IDS}):
            self.assertIsNone(family._prepare(q, self.image))

    def unresolved(self):
        getter = '_ZNK4dice3hfe7Example10getClassIDEv'
        query = '_ZN4dice3hfe7Example19queryImplementationEj'
        self.loads = [(getter, b'\x55\xa1'+u32(0x2000)+b'\x89\xe5\x5d\xc3'),
                      (query, bytes.fromhex('558b150020000031c089e539550c0f4445085dc3'))]
        self.prepare(self.loads, binding=2)
        self.literal = [(getter, b'\x55\xb8'+u32(7)+b'\x89\xe5\x5d\xc3'),
                        (query, bytes.fromhex('5531c089e5817d0c070000000f4445085dc3'))]
        self.obj = binary(False, self.literal, binding=2)
        q = self.installed()
        q.policy.weak_tasks.clear()
        q.policy.weak_members.clear()
        q.policy.weak_snapshots.clear()
        pin = sha256(self.image.data).hexdigest()
        q.plan['profile']['program_sha256'] = pin
        self.facts.append('unit '+q.view.pool_unit+' '+pin)
        return q

    def test_ordinary_dispatch_finds_immediate_copies_without_a_weak_task(self):
        q = self.unresolved()
        key = q.view.pool_unit
        self.enterContext(patch.object(family.auto, 'paused', return_value=False))
        self.enterContext(patch.object(family.auto, 'Candidate'))
        self.enterContext(patch.object(family, 'atomic_json'))
        compare = self.enterContext(patch.object(family.auto_repair, '_check_edits',
                                                 return_value=dict(status='rejected')))
        trial, = auto_discover._family_replays({key: q}, self.image, 1)
        self.assertEqual(trial['members'], sorted(self.wanted))
        self.checked.assert_called_once_with(q)
        self.cached.assert_called_once_with(q.view.root, key, self.owner.rows['3:89'])
        proposal, _, edits = compare.call_args.args[-3:]
        self.assertEqual(proposal['type'], 'linked weak IDs')
        self.assertEqual(edits.keys(), {_PATH, variants.REGISTRY})
        self.assertEqual(edits[_PATH], self.files[_PATH])
        self.assertIn(b'extern const unsigned int CID_Example;', edits[variants.REGISTRY])
        self.assertEqual(q.policy.weak_tasks, [])
        self.assertEqual(q.policy.weak_members, {})
        self.assertIsNone(family._prepare(q, self.image))

    def test_no_inferred_job_for_stale_unverified_or_already_matching_copies(self):
        q = self.unresolved()
        for fact in ('binding ', 'checks function ', 'header_copies function '):
            with self.subTest(fact=fact):
                prior = self.facts[:]
                self.facts.extend(fact+sid for sid in self.wanted)
                self.assertIsNone(family._prepare(q, self.image))
                self.facts[:] = prior
        with patch.dict(q.plan['profile'], program_sha256='0'*64):
            self.assertIsNone(family._prepare(q, self.image))
        with patch.dict(q.policy.weak_snapshots, {q.view.pool_unit: 'stale'}):
            self.assertIsNone(family._prepare(q, self.image))
        with patch.dict(q.rows, {'3:90': dict(facts=[], state='exact')}):
            self.assertIsNone(family._prepare(q, self.image))
        self.cached.assert_not_called()
        for entries, binding in [(self.literal, 1), (self.loads, 2),
                                 ([(n, data.replace(u32(7), u32(8))) for n, data in self.literal], 2),
                                 ([(n, data[:-1]+b'\x90') for n, data in self.literal], 2)]:
            self.cached.return_value = binary(False, entries, binding=binding)
            self.assertIsNone(family._prepare(q, self.image))
        self.cached.side_effect = ReconError('changed cached object')
        with self.assertRaisesRegex(ReconError, 'changed cached object'):
            family._prepare(q, self.image)
        self.checked.return_value = None
        self.assertIsNone(family._prepare(q, self.image))

    def test_unrelated_load_and_already_bound_members_stay_untouched(self):
        self.prepare([('_ZNK4dice3hfe7Example10getClassIDEv', b'\xa1'+u32(0x2004)+b'\xc3'),
                      ('_ZN4dice3hfe7Example19queryImplementationEj', b'\x3b\x15'+u32(0x2000)+b'\xc3')], binding=2)
        self.facts.extend(['binding 4:2', 'header_copies function 4:2'])
        self.assertFalse(self.jobs())
        self.facts.clear()
        self.wanted.clear()
        self.assertFalse(self.jobs())

    def test_split_only_simple_self_or_null_conditional(self):
        original = '{ return cid == CID_This || cid == CID_Base ? this : 0; }'
        self.assertEqual(variants._split_returns(original), '{\n    if (cid == CID_This)\n        return this;'
                         '\n    if (cid == CID_Base)\n        return this;\n    return 0;\n}')
        for other in (original.replace('this', 'other'), original.replace('CID_Base', 'read()'),
                      original.replace('||', '&&'), original.replace('0;', '1;')):
            self.assertEqual(variants._split_returns(other), other)

    def test_container_accessor_requires_content_and_unique_declaration(self):
        code = 'namespace dice {\nnamespace hfe {\n'
        cpp = code+'std::list<Node*>& Example::getNodes()\n{\n    return m_nodes;\n}\n}\n}\n'
        header = code+'class Example {\npublic:\n    virtual std::list<Node*>& getNodes();\n};\n}\n}\n'
        self.prepare([('_ZN4dice3hfe7Example8getNodesEv', b'\xc3')], cpp=cpp, header=header)
        self.assertFalse(self.jobs())
        self.facts.append('checks function 4:1')
        (_, members, edits), = self.jobs()
        self.assertEqual(members, ['4:1'])
        self.assertEqual(cpp.count('\n'), edits[_PATH].count(b'\n'))
        self.assertIn(b'getNodes() { return m_nodes; }', edits[_HEADER])
        self.files[_HEADER] = header.replace('getNodes();', 'getNodes() = 0;').encode()
        self.assertFalse(self.jobs())

    def test_both_destructor_variants_share_one_empty_body(self):
        code = 'namespace dice {\nnamespace hfe {\n'
        cpp = code+'Example::~Example() {}\n}\n}\n'
        header = code+'class Example {\npublic:\n    virtual ~Example();\n};\n}\n}\n'
        self.prepare([('_ZN4dice3hfe7ExampleD0Ev', b'\xc3'), ('_ZN4dice3hfe7ExampleD1Ev', b'\xc3')],
                     cpp=cpp, header=header)
        (_, members, edits), = self.jobs()
        self.assertEqual(members, ['4:1', '4:2'])
        self.assertIn(b'virtual ~Example() {}', edits[_HEADER])
        self.assertNotIn(b'~Example', edits[_PATH])
        self.assertFalse(self.jobs(cpp.replace('{}', '{ cleanup(); }')))
        self.wanted.pop('4:1')
        self.assertFalse(self.jobs())
