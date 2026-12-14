"""Source hypotheses are bounded, preserve slots, and carry no match verdict."""
from copy import deepcopy
import json
import unittest

from recon import auto_completion as completion, auto_slots


def row(check, name, state='missing', **kw):
    return dict(check=check, name=name, state=state, **kw)


def report(*rows, name='Sample.cpp', index=1):
    return dict(unit=dict(table=33, index=index, name=name), program_sha256=completion._GAME,
                checks=list(rows), weak_symbols=[])


def paired(name, index, state='exact'):
    return row('functions', name, state, function=dict(original=dict(table=33, index=index, address=index*16)))


class TaskTests(unittest.TestCase):
    def test_skip_foreign_and_undecided_boundaries(self):
        doc = report(paired('_ZN1A1fEv', 3), row('boundary', 'neighbor', 'boundary'),
                     row('extent', 'other', 'unverified'), row('data', 'object', size=8),
                     paired('_ZN1AC2Ev', 4, 'different'), paired('_ZN1AD2Ev', 5, 'different'),
                     row('functions', 'method', 'different', reason='symbol binding differs'),
                     row('functions', 'helper', 'extra'), row('coverage', '.text', 'unverified'))
        doc['header_copies'] = [row('headers', 'foreign', 'different')]
        tasks = completion.tasks(doc)
        self.assertEqual([t['kind'] for t in tasks],
                         ['data', 'constructor', 'destructor', 'binding', 'extra', 'coverage'])
        self.assertEqual(tasks[1]['evidence']['symbol'], '33:4')
        self.assertEqual(tasks, json.loads(json.dumps(tasks)))

    def test_task_bound(self):
        tasks = completion.tasks(report(*[row('startup', 'x'*5000, reason='y'*2000)]*100))
        self.assertEqual(len(tasks), 64)
        self.assertLess(len(json.dumps(tasks)), 40000)


class ProposalTests(unittest.TestCase):
    def test_client_constructor_requires_both_variants_and_literal_initializer(self):
        path = 'src/Game/GameServer/ClientInfo.cpp'
        text = 'ClientInfo::ClientInfo()\n    : m_playerName("Player")\n    , m_clanTag()\n{\n}\n'
        rows = [paired('_ZN4dice3hfe10ClientInfoC'+n+'Ev', i, 'different')
                for n, i in [('1', 57747), ('2', 54105)]]
        for r in rows:
            r['function']['original_size'] = 138
        doc = report(*rows, name='ClientInfo.cpp', index=85)
        trial, = completion.proposals(path, {path: text.encode()}, doc)
        self.assertIn(b'm_clanTag("")', trial['changes'][path])
        self.assertIsNone(completion._client_constructor(text.replace('Player', 'Other'), rows))
        self.assertIsNone(completion._client_constructor(text, rows[:1]))
        rows[1]['state'] = 'exact'
        self.assertIsNone(completion._client_constructor(text, rows))

    def test_inline_only_when_no_destructor_variant_is_required(self):
        path, header = 'src/Thing.cpp', 'src/Thing.h'
        files = {path: b'Thing::~Thing()\n{\n    cleanup();\n}\n',
                 header: b'class Thing\n{\npublic:\n    ~Thing();\n};\n'}
        doc = report(row('functions', '_ZN5ThingD1Ev', 'extra'),
                     row('functions', '_ZN5ThingD2Ev', 'extra'), name='Thing.cpp')
        proposal, = completion.proposals(path, files, doc)
        self.assertNotIn(b'~Thing', proposal['changes'][path])
        self.assertIn(b'cleanup();', proposal['changes'][header])
        doc['checks'][1]['state'] = 'missing'
        self.assertFalse(list(completion.proposals(path, files, doc)))

    def test_startup_requires_both_linked_facts_and_safe_input(self):
        path = 'src/Sample.cpp'
        files = {path: b'int f();\n'}
        doc = report(row('startup', completion._INITIALIZER))
        self.assertFalse(list(completion.proposals(path, files, doc)))
        doc['checks'].append(row('bss', '_ZSt8__ioinit'))
        trial, = completion.proposals(path, files, doc)
        self.assertEqual(trial['changes'], {path: b'#include <iostream>\nint f();\n'})
        self.assertFalse(list(completion.proposals(path, trial['changes'], doc)))
        for name, data in (('src/../Sample.cpp', b'abc'), ('src/Other.cpp', b'abc'), (path, b'\xff')):
            self.assertFalse(list(completion.proposals(name, {name: data}, doc)))

    def test_typed_axes_copy_and_inline_are_guarded_and_nonmutating(self):
        path, sibling = 'src/Game/GameLogic/ActionBuffer.cpp', 'src/Game/GameLogic/ActionBuffer.h'
        files = {
            path: b'namespace dice {\nnamespace hfe {\nvoid ActionBuffer::popFront()\n{\n    drop();\n}\n}\n}\n',
            sibling: b'class ActionBuffer {\npublic:\n    void popFront();\n};\n',
            completion._INPUT: (b'enum PlayerInputMap { PIYaw=0, PIPitch=1, PIRoll=2, PIThrottle=3, '
                                b'PIMouseLookX=4, PIMouseLookY=5, PICameraX=6, PICameraY=7, PINone=64 };'),
            completion._ACTION: b'class PlayerAction {\npublic:\n    PlayerAction() {}\n};\n'}
        doc = report(row('data', completion._AXES, symbol=dict(table=33, index=572)),
                     paired(completion._INSERT, 38931, 'different'),
                     row('functions', '_ZN4dice3hfe12ActionBuffer8popFrontEv', 'extra'),
                     name='ActionBuffer.cpp', index=571)
        before = deepcopy((files, doc))
        trials = list(completion.proposals(path, files, doc))
        self.assertEqual([t['kind'] for t in trials], ['combined', 'data', 'constructor', 'extra'])
        changes = trials[0]['changes']
        self.assertIn(b'static PlayerInputMap playerInputAxes[]', changes[path])
        self.assertIn(b'PICameraY, PINone', changes[path])
        self.assertIn(b'PlayerAction(const PlayerAction&);', changes[completion._ACTION])
        self.assertIn(b'drop();', changes[sibling])
        self.assertNotIn(b'popFront', changes[path])
        self.assertEqual(before, (files, doc))
        self.assertEqual(trials, list(completion.proposals(path, files, doc)))
        # A matching table in a different unit cannot authorize a new header dependency.
        vote = 'src/Game/GameServer/Vote.cpp'
        other = report(row('data', completion._AXES, symbol=dict(table=33, index=994)),
                       name='Vote.cpp', index=992)
        self.assertFalse(list(completion.proposals(vote, files | {vote: files[path]}, other)))
        files[completion._INPUT] = files[completion._INPUT].replace(b'PINone=64', b'PINone=65')
        self.assertNotIn('data', [t['kind'] for t in completion.proposals(path, files, doc)])
        doc['program_sha256'] = '0'*64
        self.assertEqual([t['kind'] for t in completion.proposals(path, files, doc)], ['extra'])

    def test_inline_binding_needs_weak_original_and_own_declaration(self):
        path, header = 'src/A.cpp', 'src/A.h'
        files = {path: b'A::~A()\n{\n}\n', header: b'class A {\npublic:\n    ~A();\n};\n'}
        name = '_ZN1AD1Ev'
        doc = report(row('functions', name, 'different', reason='symbol binding differs'), name='A.cpp')
        self.assertFalse(list(completion.proposals(path, files, doc)))
        doc['weak_symbols'] = [dict(symbol=dict(name=name))]
        trial, = completion.proposals(path, files, doc)
        self.assertEqual(trial['kind'], 'binding')
        self.assertNotIn(b'~A();', trial['changes'][header])
        files[header] = b'class A {};\nclass B {\n    ~A();\n};\n'
        self.assertFalse(list(completion.proposals(path, files, doc)))

    def test_order_moves_intact_methods_and_refuses_shared_data_or_overloads(self):
        path = 'src/Sample.cpp'
        text, slots, rejected = auto_slots.map_slots('void A::b() {}\nvoid A::a() {}\n',
                                                    {'33:4': 'A::a()', '33:5': 'A::b()'})
        self.assertFalse(rejected)
        doc = report(paired('_ZN1A1bEv', 5), paired('_ZN1A1aEv', 4),
                     row('order', 'functions', 'different'))
        trial, = completion.proposals(path, {path: text.encode()}, doc)
        updated = trial['changes'][path].decode()
        self.assertLess(updated.index('A::a'), updated.index('A::b'))
        for slot in slots.values():
            self.assertEqual(auto_slots.declarations(text, slot, ''), auto_slots.declarations(updated, slot, ''))
        for extra in ('int value;', 'void A::b(int) {}', '#if USE'):
            changed = text.replace('void A::a', extra+'\nvoid A::a')
            self.assertFalse(list(completion.proposals(path, {path: changed.encode()}, doc)))

    def test_paired_map_info_changes_only_for_the_known_bodies(self):
        path = 'src/Game/MapInfo.cpp'
        text = b'''MapInfo::MapInfo()
{
    m_maxNumberOfPlayers = 16;
    m_commanderEnabled = true;
    m_challengeOrdinal = 0;
    m_netBufferDirty = true;
}
void MapInfo::clear()
/* recon:slot_33_65410 */ {
    m_gameMode = getEmptyString();
    m_levelPath = getEmptyString();
    m_mapName = getEmptyString();
    m_maxNumberOfPlayers = 16;
} /* end:slot_33_65410 */
'''
        doc = report(paired('_ZN4dice3hfe7MapInfoC2Ev', 53945, 'different'),
                     paired('_ZN4dice3hfe7MapInfoC1Ev', 46412, 'different'),
                     paired('_ZN4dice3hfe7MapInfo5clearEv', 65410, 'different'),
                     name='MapInfo.cpp', index=119)
        trials = list(completion.proposals(path, {path: text}, doc))
        self.assertEqual([t['kind'] for t in trials], ['combined', 'constructor', 'assignment'])
        changed = trials[0]['changes'][path]
        self.assertIn(b'm_challengeOrdinal(0)', changed)
        self.assertIn(b'm_gameMode = m_levelPath = m_mapName = getEmptyString();', changed)
        self.assertIn(b'/* end:slot_33_65410 */', changed)
        doc['checks'][-1]['state'] = 'exact'
        self.assertFalse(list(completion.proposals(path, {path: text.replace(b'16;', b'10;')}, doc)))

    def test_demo_helpers_require_both_extras(self):
        path = 'src/Game/DemoAvailableInfo.cpp'
        files = {path: b'namespace {\nvoid writeAnnouncedString(io::BitStream&) {}\n'
                       b'void readAnnouncedString(io::BitStream&) {}\n}\n'}
        doc = report(row('functions', '_GLOBAL__N_20writeAnnouncedStringE', 'extra'),
                     name='DemoAvailableInfo.cpp', index=91)
        self.assertFalse(list(completion.proposals(path, files, doc)))
        doc['checks'].append(row('functions', '_GLOBAL__N_19readAnnouncedStringE', 'extra'))
        trial, = completion.proposals(path, files, doc)
        self.assertEqual(trial['changes'][path].count(b'inline void'), 2)
