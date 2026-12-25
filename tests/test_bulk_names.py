from types import SimpleNamespace
import unittest

from recon import bulk_names
from recon.config import ReconError


class Names(unittest.TestCase):
    def test_a_seed_gives_the_six_characters_of_its_name(self):
        numbers = [1, 61, 62, 0x12345678, 0x80000000, 0xffffffff, *range(7, 1 << 32, 39916801)]
        for number in numbers:
            name = bulk_names.suffix(number)
            seed = bulk_names.seed(name)
            self.assertRegex(seed, r'\A[0-9j-o]{8}\Z')
            self.assertEqual((bulk_names.value(seed), bulk_names.suffix(bulk_names.value(seed))), (number, name))

    def test_a_number_without_a_seed_of_eight_characters_takes_a_ninth(self):
        # Every digit keeps or exchanges the assumption, and the number of exchanges is odd.
        for number in (0xaaaaaaae, 0xfbbbbbbb, 0xeeeaeeee):
            seed = bulk_names.seed(bulk_names.suffix(number))
            self.assertRegex(seed, r'\A0[0-9j-o]{8}\Z')
            self.assertEqual(bulk_names.value(seed), number)

    def test_the_value_rotates_four_bits_for_each_character(self):
        self.assertEqual(bulk_names.value(''), 0)
        self.assertEqual(bulk_names.value('1'), 0x31)
        self.assertEqual(bulk_names.value('12'), 0x310 ^ 0x32)
        self.assertEqual(bulk_names.value('123456789'), bulk_names.value('23456789') ^ 0x31)
        self.assertEqual(bulk_names.suffix(0), 'aaaaaa')
        self.assertEqual(bulk_names.suffix(62*62+1), 'babaaa')

    def test_a_name_which_no_number_gives_is_refused(self):
        for name in ('aaaaaf', '99999e', 'aaaaa', 'aaaaaaa'):
            with self.subTest(name=name), self.assertRaises(ReconError):
                bulk_names.seed(name)

    def test_only_a_path_with_one_set_of_characters_is_known(self):
        names = ['_ZN34_GLOBAL__N_A_Kit.cppB30Gta3runEv', '_ZN34_GLOBAL__N_A_Kit.cppB30Gta4stopEv',
                 '_ZN34_GLOBAL__N_A_Two.cppB30Gta3runEv', '_ZN34_GLOBAL__N_A_Two.cppM2Lc3a3runEv',
                 '_ZN31_GLOBAL__N__ZN3Kit3runEvB30Gta1fEv', '_ZN30_GLOBAL__N_lib_c.cM2Lc3a1fEv',
                 '_ZN33_GLOBAL__N_A_Far.cppB30Gtz1fEv', '_ZN3Kit3runEv']
        image = SimpleNamespace(symtab=[SimpleNamespace(name=n) for n in names])
        self.assertEqual(bulk_names.suffixes(image), {'A_Kit.cpp': 'B30Gta', 'lib_c.c': 'M2Lc3a'})

    def test_a_label_replaces_what_a_name_cannot_hold(self):
        self.assertEqual(bulk_names.label('Game/Objects/kit.cpp'), 'Game_Objects_kit.cpp')
        self.assertEqual(bulk_names.label('a-b/c d$.cpp'), 'a_b_c_d$.cpp')


if __name__ == '__main__':
    unittest.main()
