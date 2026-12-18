"""Binding hypotheses must preserve owned source slots and match a virtual declaration."""
import unittest

from recon import auto_completion, auto_weak_inline


class InlineTests(unittest.TestCase):
    def setUp(self):
        self.header = ('namespace ns {\nclass Obj : public Base {\npublic:\n'
                       '    virtual int  id() const; // slot\n    virtual ~Obj();\n};\n}\n')
        self.text = ('namespace ns {\nnamespace {\nconst int ObjId = 56;\n}\n'
                     'int Obj::id() const\n{\n    return ObjId;\n}\n'
                     'Obj::~Obj() {} // old\n}\n')
        self.name = '_ZNK2ns3Obj2idEv'

    def test_move_const_getter_with_unique_local_literal_preserves_lines(self):
        text, header = auto_weak_inline.move(self.text, self.header, self.name)
        self.assertIn('    virtual int  id() const { return 56; } // slot', header)
        self.assertNotIn('Obj::id', text)
        self.assertIn('const int ObjId = 56;', text)
        self.assertEqual(self.text.count('\n'), text.count('\n'))
        self.assertEqual(self.header.count('\n'), header.count('\n'))
        self.assertIsNone(auto_weak_inline.move(text, header, self.name))

    def test_both_destructor_variants_propose_the_same_edit(self):
        proposals = [auto_weak_inline.move(self.text, self.header, '_ZN2ns3ObjD'+n+'Ev') for n in ('0', '1')]
        self.assertEqual(proposals[0], proposals[1])
        text, header = proposals[0]
        self.assertIn('virtual ~Obj() {}', header)
        self.assertNotIn('Obj::~Obj()', text)
        self.assertIsNone(auto_weak_inline.move(self.text.replace('{}', '{ reset(); }'), self.header,
                                                 '_ZN2ns3ObjD0Ev'))

    def test_boundaries_ambiguity_and_unsupported_declarations(self):
        for header in [self.header.replace('namespace ns', 'namespace other'), self.header*2,
                       self.header.replace('const;', ';'), self.header.replace('const;', 'const = 0;'),
                       self.header.replace('virtual int', 'int'), self.header.replace('int  id', 'long  id'),
                       self.header.replace('id()', 'id(int)'), '#if SERVER\n'+self.header+'#endif\n']:
            with self.subTest(header=header):
                self.assertIsNone(auto_weak_inline.move(self.text, header, self.name))
        for text in [self.text*2, self.text.replace('return', '/* recon:slot */ return'),
                     self.text.replace('return ObjId', 'return lookup()'), self.text.replace('56', '056'),
                     self.text.replace('56', '2147483648'), self.text.replace('56', 'other'),
                     self.text+'int a = ObjId;\n']:
            with self.subTest(text=text):
                self.assertIsNone(auto_weak_inline.move(text, self.header, self.name))

    def test_completion_needs_a_weak_binding_difference_and_one_sibling(self):
        path, sibling = 'src/obj.cpp', 'src/Obj.h'
        files = {path: self.text.replace('return ObjId', 'return 2').encode(), sibling: self.header.encode()}
        row = dict(name=self.name, check='functions', state='different', reason='symbol binding differs')
        report = dict(unit=dict(index=4, table=3, name='obj.cpp'), checks=[row])
        self.assertFalse(list(auto_completion.proposals(path, files, report)))
        report['weak_symbols'] = [dict(symbol=dict(name=self.name), state='different')]
        proposal, = auto_completion.proposals(path, files, report)
        self.assertEqual(proposal['kind'], 'binding')
        self.assertIn(b'virtual int  id() const { return 2; }', proposal['changes'][sibling])
        self.assertFalse(list(auto_completion.proposals(path, files | {'src/OBJ.h': files[sibling]}, report)))
        row['reason'] = 'bytes differ'
        self.assertFalse(list(auto_completion.proposals(path, files, report)))
