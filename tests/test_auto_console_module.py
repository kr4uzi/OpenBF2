"""A simple lifecycle pair requires its exact receiver, local list and target calls."""
import unittest

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_console_module as module


EMPTY = ('', '', {})
REGISTRY = '_ZN4dice3hfe18mainConsoleObjectsE'


def routine(address, target, *, second=False, objects=0x2000, manager=0x2004):
    code = (b'\x55\xb9' if second else b'\x55\xb8')+u32(objects)+b'\x89\xe5\x83\xec\x08'
    load = b'\xa1'+u32(manager)
    code += load+b'\x89\x4c\x24\x04' if second else b'\x89\x44\x24\x04'+load
    return code+b'\x89\x04\x24\xe8'+u32(target-address-28)+b'\x89\xec\xb8'+u32(1)+b'\x5d\xc3'


class Lifecycle(unittest.TestCase):
    def setUp(self):
        self.headers = {
            'Core/Modules.h': b'namespace world { BF2_MODULE( DemoModule ); }\n',
            'Core/ClassManager.h': b'''class IClassServer;
class IClassServer
{
public:
    virtual void addRef() = 0;
    virtual int getRef() = 0;
    virtual int release() = 0;
    virtual void* queryInterface(unsigned int iid) const = 0;
    virtual void getClassList(std::vector<ClassRegInfo>&) = 0;
    virtual void getSingletonList(std::vector<SingletonRegInfo>&) = 0;
};
''',
            'Core/IModule.h': b'''class IModule : public IClassServer
{
public:
    virtual bool init() = 0; // initialization
    /* virtual bool omitted() = 0; */
    virtual bool close() = 0;
};
'''}
        self.owner = dict(namespace='dice::hfe::world', anonymous='_GLOBAL__N_x', unit='4:1')

    def image(self, *, skip='', duplicate='', other_module=False, bad_call=False,
              unscoped=False, flags=6, list_binding=0, space='5world', **kwargs):
        writer = Writer(2)
        prefix = '_ZN4dice3hfe'+space
        target = '_ZN4dice3hfe14ConsoleObjects'
        tail = 'ERSt4listIPNS0_13ConsoleObjectESaIS4_EE'
        code = (bytes(16)+routine(0x1010, 0x1002 if bad_call else 0x1000, **kwargs)
                +routine(0x1035, 0x1003 if bad_call else 0x1001, second=True, **kwargs))
        writer.section('.text', code, flags=flags, address=0x1000)
        data = writer.section('.bss', size=12, kind=8, address=0x2000, flags=3)
        if not unscoped:
            writer.symbol('Demo.cpp', binding=0, kind=4, section=0xfff1)
        entries = {
            'list': (prefix+'12_GLOBAL__N_x6myListE', 0x2000, 4, list_binding, 1, data),
            'manager': (REGISTRY, 0x2004, 4, 1, 1, data),
            'register': (target+'22registerConsoleObjects'+tail, 0x1000, 1, 1, 2, 1),
            'unregister': (target+'24unregisterConsoleObjects'+tail, 0x1001, 1, 1, 2, 1),
            'init': (prefix+'10DemoModule4initEv', 0x1010, 37, 1, 2, 1),
            'close': (prefix+'10DemoModule5closeEv', 0x1035, 37, 1, 2, 1),
        }
        if other_module:
            entries['other'] = (prefix+'11OtherModule4initEv', 0x1010, 37, 1, 2, 1)
        for key, (title, value, size, binding, kind, section) in entries.items():
            if key != skip:
                for _ in range(2 if key == duplicate else 1):
                    writer.symbol(title, value, size, binding=binding, kind=kind, section=section)
        return ELF(writer.build())

    def recover(self, *, name='myList', **kwargs):
        return module.lifecycle(self.image(**kwargs), self.owner, self.headers, name)

    def test_two_instruction_orders_and_signed_backward_calls(self):
        declarations, body, ids = self.recover()
        self.assertIn('class IModule : public IClassServer', declarations)
        self.assertIn('extern ConsoleObjects* mainConsoleObjects;', declarations)
        self.assertIn('virtual void* queryInterface(unsigned int iid) const;', body)
        self.assertIn('mainConsoleObjects->registerConsoleObjects(myList);', body)
        self.assertIn('mainConsoleObjects->unregisterConsoleObjects(myList);', body)
        self.assertNotIn('omitted', declarations+body)
        self.assertEqual(ids, {'4:6': 'dice::hfe::world::DemoModule::init()',
                               '4:7': 'dice::hfe::world::DemoModule::close()'})

    def test_reject_wrong_list_receiver_destination_and_return(self):
        for case in (dict(objects=0x2004), dict(manager=0x2000), dict(bad_call=True)):
            with self.subTest(case=case):
                self.assertEqual(self.recover(**case), EMPTY)
        control = routine(0x1000, 0x1040)
        self.assertTrue(module._call(control, 0x1000, 0x2000, 0x2004, 0x1040))
        for index in (0, 1, 6, 11, 18, 20, 23, 24, 31, 36):
            bad = bytearray(control)
            bad[index] ^= 1
            self.assertFalse(module._call(bad, 0x1000, 0x2000, 0x2004, 0x1040))
        self.assertFalse(module._call(control[:-1], 0x1000, 0x2000, 0x2004, 0x1040))

    def test_reject_missing_duplicate_or_misplaced_storage(self):
        for key in ('list', 'manager'):
            self.assertEqual(self.recover(skip=key), EMPTY)
            self.assertEqual(self.recover(duplicate=key), EMPTY)
        self.assertEqual(self.recover(list_binding=1), EMPTY)
        self.assertEqual(self.recover(unscoped=True), EMPTY)
        self.owner['unit'] = '4:99'
        self.assertEqual(self.recover(), EMPTY)

    def test_no_guess_for_unrelated_owners_or_names(self):
        for name in ('', 'otherList', 'list; unrelated()', 'list.value', '10name'):
            self.assertEqual(self.recover(name=name), EMPTY)
        for field, value in (('namespace', 'other'), ('namespace', 'dice::hfe'), ('anonymous', '_GLOBAL__N_other')):
            with self.subTest(field=field, value=value):
                original = self.owner[field]
                self.owner[field] = value
                self.assertEqual(self.recover(), EMPTY)
                self.owner[field] = original

    def test_the_module_is_sought_in_the_namespace_of_its_owner(self):
        for space, mangled in (('dice::hfe::animationTools', '14animationTools'), ('dice::hfe', '')):
            with self.subTest(space=space):
                self.assertEqual(self.recover(space=mangled), EMPTY)
                self.owner['namespace'] = space
                _, body, ids = self.recover(space=mangled)
                self.assertIn('mainConsoleObjects->registerConsoleObjects(myList);', body)
                self.assertEqual(ids, {'4:6': space+'::DemoModule::init()', '4:7': space+'::DemoModule::close()'})
                self.assertEqual(self.recover(), EMPTY)
                self.owner['namespace'] = 'dice::hfe::world'
        for space in ('dice', 'dice::hfex', 'hfe::dice', ''):
            self.owner['namespace'] = space
            self.assertEqual(self.recover(), EMPTY)

    def test_partial_pair_does_not_invent_absent_or_ambiguous_methods(self):
        for case in (dict(skip='register'), dict(duplicate='register'), dict(duplicate='init')):
            with self.subTest(case=case):
                _, body, ids = self.recover(**case)
                self.assertNotIn('DemoModule::init()', body)
                self.assertEqual(list(ids.values()), ['dice::hfe::world::DemoModule::close()'])
        self.headers['Core/Modules.h'] += b'namespace world { BF2_MODULE(OtherModule); }\n'
        self.assertEqual(self.recover(other_module=True), EMPTY)

    def test_different_module_macro_is_not_evidence(self):
        self.headers['Core/Modules.h'] = b'BF2_MODULE_EV(DemoModule); BF2_MODULE(DemoModule2);\n'
        self.assertEqual(self.recover(), EMPTY)

    def test_require_executable_section(self):
        for flags in (0, 2, 4):
            with self.subTest(flags=flags):
                self.assertEqual(self.recover(flags=flags), EMPTY)

    def test_exactly_one_uncommented_declaration(self):
        declaration = self.headers['Core/Modules.h']
        comments = b'// BF2_MODULE(DemoModule);\n/*\nBF2_MODULE( DemoModule );\n*/\n'
        self.headers['Core/Modules.h'] = comments
        self.assertEqual(self.recover(), EMPTY)
        self.headers['Core/Modules.h'] = comments+declaration
        self.assertEqual(len(self.recover()[2]), 2)
        self.headers['Core/Modules.h'] += declaration
        self.assertEqual(self.recover(), EMPTY)

    def test_missing_and_unsupported_interface_headers(self):
        for name in ('Core/IModule.h', 'Core/ClassManager.h'):
            with self.subTest(name=name):
                original = self.headers.pop(name)
                with self.assertRaises((KeyError, ValueError)):
                    self.recover()
                for bad in (original*2, original.replace(b'= 0;', b'{}'), original.replace(b'virtual ', b'')):
                    self.headers[name] = bad
                    with self.assertRaises(ValueError):
                        self.recover()
                self.headers[name] = original
