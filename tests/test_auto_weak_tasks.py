"""A rejected owner can direct a trial, never certify another translation unit."""
from hashlib import sha256
import json
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import auto_advance, auto_discover, auto_partial, auto_promote, auto_ref_family, auto_weak
from recon import auto_weak_tasks as tasks
import test_auto_ref_family as families
import test_auto_weak


NAME = '_ZN4dice3hfe7Example8getCountEv'


def binary(linked=True, alias=False, duplicate=False):
    w = Writer(2 if linked else 1)
    addr = 0x1000 if linked else 0
    w.section('.text', bytes(32), flags=6, address=addr)
    w.symbol('Example.cpp', binding=0, kind=4, section=0xfff1)
    w.symbol('start', addr, 4, binding=0)
    w.symbol('end', addr+16, 4, binding=0)
    w.symbol(NAME, addr+8, 4, binding=2 if linked else 1)
    if alias:
        w.symbol('alias', addr+8, 4, binding=2)
    if duplicate:
        w.symbol('Example.cpp', binding=0, kind=4, section=0xfff1)
    return ELF(w.build())


class Tasks(unittest.TestCase):
    def setUp(self):
        self.path = 'src/Example.cpp'
        self.scope = {'3:1': self.path}
        self.image = binary()

    def test_require_unique_extents_and_file_records(self):
        def available(image):
            return tasks.sites(image, self.scope, {'3:4'})
        self.assertEqual(available(self.image), {'3:4': ('3:1', NAME)})
        self.assertFalse(available(binary(alias=True)))
        self.assertFalse(available(binary(duplicate=True)))
        self.scope['3:7'] = self.path
        self.assertFalse(available(self.image))

    def test_reconciled_rejection_moves_eligible_draft_until_inputs_change(self):
        f = test_auto_weak.WeakTests()
        self.addCleanup(f.doCleanups)
        f.setUp()
        f.pin = f.profile['program_sha256'] = sha256(self.image.data).hexdigest()
        consumer = 'src/Consumer.cpp'
        q = f.queue('3:8', consumer, [], 'exact')
        q.plan['description'] = dict(option_sets={'opt': {}}, units={'3:8': dict(option_set='opt')})
        q.plan['remainder'][0].update(address=100, size=48)
        q.state['snapshot'] = 'checked'
        q.rows['3:80']['dependencies'] = {}
        policy = SimpleNamespace(scope={'3:8': consumer}, profile=f.profile, owners=None,
                                 providers={}, live={}, partial={}, mapped={})
        owner, = auto_weak._measured([q], policy, auto_partial.WeakSymbols(self.image))
        rules, storage, _ = auto_promote._rules()
        _, _, stamp = auto_promote._inputs(owner, policy.live, auto_advance.COMPLETION_TRIALS, rules, storage, {})
        trial = dict(kind='source', state='incomplete', tasks=[], regressions=[], exact=1, partial={},
                     weak_differences=['3:4'], object_sha256='e'*64)
        detail = dict(source=consumer, status='blocked', total=1, exact=1, reason='no complete, regression-free owner',
                      trials=[trial], missing_weak=['3:4'], headers=['src/Example.h'])
        blocked = auto_promote._rejection(owner, detail, {'units': {}}, {}, f.root)
        folder = f.root/'state/owners/blocked'
        folder.mkdir(parents=True)
        record = folder/(stamp+'.json')
        record.write_text(json.dumps(blocked))
        drafts = {key: (dict(units={key: path}, profile=f.profile, remainder=[{}]), {})
                  for key, path in {'3:6': 'src/B.cpp', **self.scope}.items()}

        def admission():
            order = ['3:8', '3:6', '3:1']
            auto_discover._providers(f.config, [q], policy, self.image, order, {'3:8': q}, drafts)
            return order

        self.assertEqual(admission(), ['3:8', '3:1', '3:6'])
        self.assertEqual(f.config.weak_providers, {'3:1': [consumer]})
        self.assertEqual(policy.weak_tasks[0]['action'], 'admit emitter')
        with patch.object(auto_partial, 'accepted', return_value={'3:4'}):
            self.assertEqual(admission(), ['3:8', '3:6', '3:1'])
            self.assertFalse(policy.weak_tasks)
            self.assertFalse(policy.providers)
        policy.live['src/Example.h'] = 'd'*64
        self.assertEqual(admission(), ['3:8', '3:6', '3:1'])
        self.assertFalse(policy.weak_yields)

    def test_local_binding_and_circular_dependencies_never_create_admission_work(self):
        policy = SimpleNamespace(scope=self.scope, owners=None, mapped={}, weak_members={}, weak_snapshots={},
                                 weak_tasks=[], weak_yields={})
        x = SimpleNamespace(key='3:1', state={'snapshot': 'now'})
        y = SimpleNamespace(key='3:2', state={'snapshot': 'now'})
        leads = {'3:2': ['x']}
        tasks.route(policy, self.image, {'x': x, 'y': y}, [x, y], {'3:4': {'x', 'y'}},
                    {'x': 1, 'y': 2}, {}, leads)
        self.assertEqual(leads, {'3:2': ['x']})
        self.assertEqual(policy.weak_members, {'3:1': {'3:4': NAME}})
        self.assertEqual([t['action'] for t in policy.weak_tasks], ['check local binding', 'resolve cycle'])

    def test_named_member_only_with_the_requested_identity_and_unchanged_diagnostics(self):
        text = families._TEXT.replace('getRef', 'getCount')
        h = 'src/Example.h'
        owner = SimpleNamespace(path=self.path, rows={'3:9': dict(facts=[])})
        files = {self.path: text.encode(), h: families._HEADER.replace('getRef', 'getCount').encode()}

        def options(sid, reference=text):
            return list(auto_ref_family._alternatives(self.image, binary(False), owner, files, h,
                                                       reference, set(), {sid: NAME}))

        self.assertFalse(options('3:1'))
        self.assertFalse(options('3:4', text.replace('m_count', 'm_value')))
        (_, ids, edits), = options('3:4')
        self.assertEqual(ids, ['3:4'])
        self.assertIn(b'virtual int getCount() { return m_count; }', edits[h])
        self.assertEqual(edits[self.path].count(b'\n'), text.count('\n'))
        files[h] += b'BF_ASSERT(x);\n'
        self.assertFalse(options('3:4'))
