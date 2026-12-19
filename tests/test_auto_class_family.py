"""Private class proposals stay tied to the original family and complete declarations."""
from hashlib import sha256
import json
import unittest

from recon import auto_class_family as family
from recon.config import ReconError


BASE = b"""#ifndef BASE_H
#define BASE_H
namespace demo {
class Base
{
public:
    virtual int state() const;
};
}
#endif
"""
CHILD = b"""#ifndef CHILD_H
#define CHILD_H
#include "Base.h"
namespace demo {
class Child final : public Base
{
public:
    virtual int state() const override;
    void helper() { int temp; }
private:
    /* +0x04 */ int count; // counter
};
class Other {
    int flag;
};
}
#endif
"""


def entry(name, path, data):
    return dict(name='demo::'+name, header=path, header_sha256=sha256(data).hexdigest(),
                methods=[dict(prototype='demo::'+name+'::state() const', symbols=['3:2'])])


class Family(unittest.TestCase):
    def setUp(self):
        self.files = {'Child.h': CHILD, 'Base.h': BASE}
        self.child = entry('Child', 'Child.h', CHILD)
        self.child['methods'].append(dict(prototype='demo::Child::clear()', symbols=['3:3']))
        self.child['fields'] = [dict(offset=4, size=4, getters=['demo::Child::state() const'])]
        self.base = entry('Base', 'Base.h', BASE)
        self.packet = family.packet([self.child, self.base], self.files)
        self.note = {'class': 'demo::Child', 'claim': 'count might be unsigned', 'evidence': 'check the load at 4'}
        self.answer = dict(declarations=[], returns=[], layout=[self.note], gaps=[], edits=[])
        self.change = {'class': 'demo::Child', 'anchor': 'int count;', 'action': 'replace',
                       'declaration': 'unsigned int count;'}

    def test_convert_preserve_evidence_and_replay_one_owner(self):
        self.assertEqual(json.loads(family.prompt(self.packet)), self.packet)
        self.assertEqual(self.packet['classes'][0]['fields'], self.child['fields'])
        child = self.packet['headers']['Child.h']
        self.assertNotIn('final', child)
        self.assertNotIn('override', child)
        self.assertEqual(self.packet['headers']['Base.h'], BASE.decode())
        value = json.dumps(dict(self.answer, edits=[self.change]))
        result = family.parse(self.packet, value)
        self.assertEqual(result['headers']['Child.h'], child.replace('int count;', 'unsigned int count;'))
        self.assertEqual(result['headers']['Base.h'], BASE.decode())
        self.assertEqual(family.parse(self.packet, value), result)
        self.assertEqual(self.files['Child.h'], CHILD)
        self.assertEqual(family.parse(self.packet, json.dumps(self.answer))['headers'], self.packet['headers'])
        self.assertEqual(self.packet['headers']['Child.h'], child)

    def test_insert_observed_declaration_and_retain_neighboring_comment(self):
        for action in ('before', 'after'):
            with self.subTest(action=action):
                change = dict(self.change, action=action, declaration='void clear();')
                result = family.parse(self.packet, json.dumps(dict(self.answer, edits=[change])))
                text = result['headers']['Child.h']
                self.assertIn('    void clear();\n', text)
                self.assertIn('/* +0x04 */ int count; // counter\n', text)
                self.assertEqual(text.index('clear();') < text.index('int count;'), action == 'before')

    def test_change_virtual_return_type(self):
        text = self.packet['headers']['Child.h']
        anchor, = [line.strip() for line in text.splitlines() if 'state()' in line]
        new = 'virtual unsigned int state() const;'
        edit = dict(self.change, anchor=anchor, declaration=new)
        result = family.parse(self.packet, json.dumps(dict(self.answer, edits=[edit])))
        self.assertEqual(result['headers']['Child.h'], text.replace(anchor, new))

    def test_invalid_pins_owners_and_ambiguous_sites(self):
        for bad in (dict(self.child, header_sha256='a'*64), dict(self.child, header='../Child.h')):
            with self.assertRaises(ReconError):
                family.packet([bad], self.files)
        for edit in (dict(self.change, **{'class': 'demo::Base'}), dict(self.change, anchor='int temp;'),
                     dict(self.change, anchor='int flag;', declaration='unsigned int flag;'),
                     dict(self.change, action='after', declaration='void invisible();'),
                     dict(self.change, action='after', declaration='bool count;'),
                     dict(self.change, action='delete'), dict(self.change, path='Base.h')):
            with self.subTest(edit=edit), self.assertRaises(ReconError):
                family.parse(self.packet, json.dumps(dict(self.answer, edits=[edit])))
        with self.assertRaises(ReconError):
            family.parse(self.packet, json.dumps(dict(self.answer, edits=[self.change, self.change])))
        changed = CHILD.replace(b'private:', b'private:\n    int count;')
        duplicate = family.packet([entry('Child', 'Child.h', changed)], self.files | {'Child.h': changed})
        with self.assertRaises(ReconError):
            family.parse(duplicate, json.dumps(dict(self.answer, edits=[self.change])))

    def test_only_single_cpp98_member_per_edit(self):
        for declaration in ('typedef int count;', 'int renamed;', 'int count();', 'int count = 1;',
                            'int count;\n#include "bad.h"', 'int count; int hidden;', 'int count; //',
                            'int count[9999];', '__attribute__((used)) int count;', 'int count{};',
                            'int count; }', 'auto count;', 'int&& count;', 'void count;'):
            change = dict(self.change, declaration=declaration)
            with self.subTest(declaration=declaration), self.assertRaises(ReconError):
                family.parse(self.packet, json.dumps(dict(self.answer, edits=[change])))

    def test_unsafe_or_incomplete_results_rejected(self):
        encoded = json.dumps(self.answer)
        for value in ('', 'not json', '{"edits":[],'+encoded[1:], encoded+' '*(1 << 16), '[]',
                      json.dumps(dict(self.answer, layout=[])), json.dumps(dict(self.answer, score=100)),
                      json.dumps(dict(self.answer, gaps=[dict(self.note, claim='\nmessage')])),
                      json.dumps(dict(self.answer, gaps=[dict(self.note, **{'class': 'demo::Other'})]))):
            with self.assertRaises(ReconError):
                family.parse(self.packet, value)

    def test_bounded_evidence_and_complete_drafts_only(self):
        family_rows = [dict(self.child, slots=[dict(index=i, targets=['X'*250]) for i in range(1000)])]
        family_rows.extend(dict(self.base, name='demo::Peer'+str(i)) for i in range(8))
        subject = self.child['methods'][0]['prototype']
        observations = {subject: ['mov eax,[ecx+4]']*1000, 'demo::Other()':['fake']}
        packet = family.packet(family_rows, self.files, observations=observations)
        self.assertLess(len(family.prompt(packet))+len(family.SYSTEM), 65536)
        self.assertEqual(packet['observations'].keys(), {subject})
        self.assertGreater(len(packet['observations'][subject]), 0)
        self.assertGreater(packet['classes'][0]['omitted']['slots'], 0)
        self.assertEqual(packet['headers']['Child.h'], self.packet['headers']['Child.h'])
        self.assertGreater(packet['omitted_classes'], 0)

    def test_blocked_header_keeps_evidence_and_accepts_notes_only(self):
        raw = CHILD.replace(b'#include "Base.h"', b'#include "Missing.h"')
        data = family.packet([entry('Child', 'Child.h', raw)], {'Child.h': raw})
        self.assertIn('Child.h', data['blocked'])
        self.assertEqual(family.parse(data, json.dumps(self.answer))['headers'], {})
        with self.assertRaises(ReconError):
            family.parse(data, json.dumps(dict(self.answer, edits=[self.change])))

    def test_each_class_in_the_same_header_requires_its_own_pin(self):
        other = entry('Other', 'Child.h', CHILD)
        with self.assertRaises(ReconError):
            family.packet([self.child, dict(other, header_sha256='0'*64)], self.files)
        packet = family.packet([self.child, other], self.files)
        answer = dict(self.answer, declarations=[dict(self.note, **{'class': 'demo::Other'})])
        alternate = {'class': 'demo::Other', 'anchor': 'int flag;', 'action': 'replace',
                     'declaration': 'bool flag;'}
        result = family.parse(packet, json.dumps(dict(answer, edits=[self.change, alternate])))
        self.assertIn('bool flag;', result['headers']['Child.h'])
        self.assertIn('unsigned int count;', result['headers']['Child.h'])
