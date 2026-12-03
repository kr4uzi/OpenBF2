"""Compiled registration sets must include inactive bindings and duplicates."""
import unittest
import console_registered as r


class RegisteredSets(unittest.TestCase):
    def test_complete_shape_and_multiplicity(self):
        original = dict(tu='Fixture.cpp', console_name='sound.test', original_access='2',
                        original_category='17', source_list_tag='sound', list_evidence='list 0x100 insert 0x200',
                        binary_shape='arg1=string; dynamic=0; kind=0; min=1; max=1')
        actual = dict(zip(r.FIELDS, ('sound', 'sound', 'test', '2', '17', '0', '1', '1', '0', 'std::string')))
        self.assertFalse(r.compare([original], [actual])[1])
        counts, errors = r.compare([original, original], [actual])
        self.assertEqual((2, 1, 1, 0), counts['Fixture.cpp'])
        self.assertEqual(1, len(errors))
        actual['category'] = '0'
        self.assertEqual((1, 1, 1, 1), r.compare([original], [actual])[0]['Fixture.cpp'])
        self.assertEqual('unsignedint', r.type_name('unsigned int'))
        actual.update(category='17', member='Test')
        self.assertEqual((1, 1, 1, 1), r.compare([original], [actual])[0]['Fixture.cpp'])

    def test_list_identity_supplies_inherited_constructor_tag(self):
        original = dict(tu='Fixture.cpp', console_name='sound.test', original_access='2',
                        original_category='17', source_list_tag='sound', list_evidence='list 0x100 insert 0x200',
                        binary_shape='dynamic=0; kind=0; min=0; max=0')
        inherited = dict(original, source_list_tag='', console_name='sound.other')
        actual = dict(zip(r.FIELDS, ('sound', 'sound', 'test', '2', '17', '0', '0', '0', '0', '')))
        self.assertFalse(r.compare([original, inherited], [actual, dict(actual, member='other')])[1])


if __name__ == '__main__':
    unittest.main()
