"""Private console drafts and shared declarations must have independent support."""
from contextlib import nullcontext
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match_fixtures import u32
from recon import (auto_binding_boundary as boundary, auto_binding_enum as enums, auto_binding_inputs as inputs,
                   auto_binding_owner as owner, auto_binding_virtual as virtual, auto_owner_batch, auto_owners)
from recon.config import ReconError
from support import git


class Interface(unittest.TestCase):
    def test_require_the_named_public_primary_subobject(self):
        base = dict(offset=0, public=True, type=2)
        graph = {1: dict(bases=[base]), 2: dict(name='_ZTIN1x5ITestE')}
        group = dict(subobject_offset=0, types=[1, 2], slots=[])
        evidence = dict(type=1, hierarchy=graph, groups=[group])
        with patch.object(virtual.auto_analysis, 'declaration_index') as index:
            index.return_value.describe.return_value = evidence
            self.assertEqual(virtual._table(None, 'x', 'ITest'), ('1x4Test', []))
            for bad in [dict(public=False), dict(offset=4), dict(type=1)]:
                graph[1]['bases'] = [base | bad]
                with self.assertRaises((ValueError, KeyError)):
                    virtual._table(None, 'x', 'ITest')
            graph[1]['bases'] = [base]
            graph[2]['name'] = '_ZTIN1x5OtherE'
            with self.assertRaises(ValueError):
                virtual._table(None, 'x', 'ITest')

    def test_virtual_calls_check_both_receivers_offsets_and_storage(self):
        load = 'a1785634128b10890424'
        body = ('5589e583ec18895dfc8b5d088b532085d2743131c04a74088b5dfc89ec5dc390'
                '8b43248b08c683a000000000'+load+'894c2404ff921001000031c0ebd4c683a000000001'
                +load+'ff9214010000')
        for scalar, store in [('float', '8d83a4000000d99ba4000000'), ('int', '8983a40000008d83a4000000')]:
            data = bytes.fromhex(body+store+'ebaf')
            self.assertEqual(virtual._offsets(data, 0x12345678, scalar), (68, 69))
            for bad in [data[:-1], data+b' ', data.replace(u32(272), u32(276)),
                        data.replace(u32(276), u32(279)), data.replace(u32(164), u32(168), 1),
                        data.replace(u32(0x12345678), u32(0x12345679), 1), data.replace(b'\xff\x92', b'\xff\x93')]:
                self.assertIsNone(virtual._offsets(bad, 0x12345678, scalar))
            self.assertIsNone(virtual._offsets(data, 0x12345678, 'bool'))

    def test_macro_and_two_unambiguous_public_virtuals(self):
        method = dict(access='public', pure=True, const=False, name='set', parameters='float v', return_type='void')
        methods = [method, dict(method, const=True, name='get', parameters='', return_type='float')]
        entries = [dict(byte_offset=0, targets=[dict(name='_ZN4Test3setEf')]),
                   dict(byte_offset=4, targets=[dict(name='_ZNK4Test3getEv')])]
        macro = 'BF2_CONSOLE_PROPERTY(speed, float, test, set, get, 0)'
        row = dict(result='float', name='speed')

        def pair(ref=macro, decl=methods, slots=entries, offsets=(0, 1)):
            return virtual._pair(ref, 'test', row, decl, ('4Test', slots), offsets)

        self.assertEqual(pair(), ['set', 'get'])
        for wrong in [macro*2, macro.replace('speed', 'rate'), macro.replace('test', 'other'),
                      macro.replace('set', 'assign'), macro+macro.replace('set', 'assign')]:
            self.assertIsNone(pair(ref=wrong))
        for changed in [dict(pure=False), dict(access='private'), dict(const=True), dict(parameters='int'),
                        dict(name='~Test'), dict(return_type='float')]:
            self.assertIsNone(pair(decl=[method | changed, methods[1]]))
        for changed in [dict(targets=[]), dict(targets=entries[1]['targets']*2),
                        dict(targets=[dict(name='_ZN4Test3getEv')]), dict(byte_offset=8)]:
            self.assertIsNone(pair(slots=[entries[0], entries[1] | changed]))
        for offsets in [None, (0, 4), (1, 0)]:
            self.assertIsNone(pair(offsets=offsets))

    def test_matching_full_virtual_sequence_and_pointer_scope(self):
        data = (b'namespace x { class ITest { public: virtual int get() const = 0; };\n'
                b'extern ITest *test; }')
        path = 'x/T.h'
        headers = {path: data}
        result, methods = virtual._header(headers, 'x::ITest', headers, 'test')
        self.assertEqual((result, len(methods)), (path, 1))
        for wrong in [data.replace(b'const ', b''), data.replace(b'int get', b'float get'),
                      data.replace(b'extern', b'int unused;'), data.replace(b'extern', b'} namespace y { extern'),
                      data.replace(b'public:', b'int field; public:')]:
            with self.assertRaises(ValueError):
                virtual._header({path: wrong}, 'x::ITest', headers, 'test')


class Operators(unittest.TestCase):
    def test_paired_numeric_codes_reject_fallback_or_duplicate_spelling(self):
        write = ('{ switch (static_cast<int>(x)) { case 0: out << "Off"; break; '
                 'case 2: out << "On"; break; default: break; } return out; }')
        read = ('{ std::string token; in >> token; if (token == "Off") y = static_cast<Mode>(0); '
                'else if (token == "On" || token == "ON") y = static_cast<Mode>(2); '
                'else y = static_cast<Mode>(1); return in; }')
        values = [('Off', 0), ('On', 2)]
        self.assertEqual(enums._cases('Mode', ['x', 'y'], write, read), (values, values+[('ON', 2)], 1))
        for bad in [read.replace('"ON"', '"Off"'), read.replace('(2)', '(0)'), read.replace('(1)', '(4)'),
                    read.replace('"On"', '"on"'), read.replace('return in;', 'y = x; return in;')]:
            with self.assertRaises(ValueError):
                enums._cases('Mode', ['x', 'y'], write, bad)
        for bad in [write.replace('case 2', 'case 0'), write.replace('On', 'Off'), write.replace('On', '1'),
                    write.replace('On', 'class'), write.replace('break;', 'return out;')]:
            with self.assertRaises(ValueError):
                other = read.replace('"On"', '"class"') if '"class"' in bad else read
                enums._cases('Mode', ['x', 'y'], bad, other)

    def test_reader_requires_connected_extraction_compare_and_store(self):
        code = bytearray(100)
        code[18:21] = bytes.fromhex('8b750c')
        code[24:27] = bytes.fromhex('8b7d08')
        code[42:50] = bytes.fromhex('895c2404893c24e8')
        code[54:75] = bytes.fromhex('891c24 b800100000 89442404 e800000000 85c0 7408')
        code[75:81] = bytes.fromhex('c70602000000')
        code[83:89] = bytes.fromhex('c70601000000')
        sec = SimpleNamespace(name='.rodata', kind=1, flags=2, address=4096, offset=0, size=6)
        image = SimpleNamespace(plt={54: '_ZStrsIcSt11char_traitsIcESaIcEERSt13basic_istreamIT_T0_ES7_RSbIS4_S5_T1_E',
                                     71: '_ZNKSs7compareEPKc'}, sections=[sec], data=b'Mode\0\0')
        enums._reader(image, SimpleNamespace(value=0), code, [('Mode', 1)], 2)
        for offset in [18, 42, 51, 57, 59, 67, 74, 77, 85]:
            bad = code.copy()
            bad[offset] ^= 1
            with self.assertRaises(ValueError):
                enums._reader(image, SimpleNamespace(value=0), bad, [('Mode', 1)], 2)

    def test_switch_default_holes_and_label_pointers(self):
        code = bytearray(71)
        code[12:30] = bytes.fromhex('8b450c8b5d0883f802771fff248500100000')
        code[31:36] = b'\xb8'+u32(4108)
        code[36:41] = b'\xba'+u32(4112)
        code[49:56] = bytes.fromhex('e80000000089d8')
        sec = SimpleNamespace(name='.rodata', kind=1, flags=2, address=4096, offset=0, size=19)
        image = SimpleNamespace(plt={54: '_ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKc'},
                                sections=[sec], data=u32(31)+u32(54)+u32(36)+b'Off\0On\0')
        image.bytes = lambda index, start, size: image.data[start:start+size]
        args = (image, SimpleNamespace(value=0), code, {0: 'Off', 2: 'On'})
        enums._writer(*args)
        for offset in [0, 4, 8, 12, 16]:
            prior = image.data
            image.data = prior[:offset]+bytes([prior[offset]^1])+prior[offset+1:]
            with self.assertRaises(ValueError):
                enums._writer(*args)
            image.data = prior


class Boundary(unittest.TestCase):
    def test_require_the_whole_unambiguous_interval_next_to_one_anchor(self):
        symbols, gaps = [], {}
        owner = dict(unit='8:1', file='Test.cpp')
        files = json.dumps([dict(table=8, index=1, file='Test.cpp')])
        for number in (2, 3, 4):
            name = 'fn'+str(number)
            row = dict(name=name, address=100*number, size=6, unit_basis='ambiguous', unit_index=0,
                       unit_candidates=files, binding='global')
            symbols.append(SimpleNamespace(name=name, table=8, index=number, value=row['address'], size=6,
                                           kind=2, section=1, binding=1))
            gaps['8:'+str(number)] = row, name+'()'
        image = SimpleNamespace(symtab=symbols, functions={s.name: [s] for s in symbols})
        entries = [dict(table=8, index=s.index) for s in symbols]
        layout = SimpleNamespace(gaps=[dict(after=[8, 1], entries=entries)],
                                 claim=lambda key, ids: [dict(side='after', valid=True, claimed=entries)])
        ids = list(gaps)
        self.assertEqual(list(boundary._interval(image, layout, gaps, owner, ids)), ids)
        for bad in [ids[::-1], ids+ids, ids[1:], ids[:-1], ids+['8:5']]:
            with self.assertRaises(ValueError):
                boundary._interval(image, layout, gaps, owner, bad)
        symbols.append(symbols[0])
        with self.assertRaises(ValueError):
            boundary._interval(image, layout, gaps, owner, ids)
        symbols.pop()
        gaps['8:3'][0]['size'] = 7
        with self.assertRaises(ValueError):
            boundary._interval(image, layout, gaps, owner, ids)

    def test_string_table_requires_exact_successive_constructors_and_distinct_names(self):
        table = SimpleNamespace(value=700, size=108)
        data = b''.join(bytes([65+i//26, 97+i%26])+b'a\0' for i in range(27))
        sec = SimpleNamespace(name='.rodata', kind=1, flags=2, address=0, offset=0, size=len(data))
        image = SimpleNamespace(sections=[sec], data=data, plt={10: boundary.auto_console_registration._STRING})
        calls = [(10, {('arg', 0): 700+4*i, ('arg', 4): 4*i}, None) for i in range(27)]
        self.assertEqual(len(boundary._strings(image, calls, table)), 27)
        bad = deepcopy(calls)
        bad[1][1]['arg', 4] = 0
        for changes in [bad, calls[:-1], calls[::-1], calls*2, [(11, *calls[0][1:])]+calls[1:]]:
            with self.assertRaises(ValueError):
                boundary._strings(image, changes, table)

    def test_do_not_retry_an_existing_or_excluded_owner_or_colliding_path(self):
        reference = 'Game/Example/Console.cpp'
        records = {'8:1': 'Module.cpp'}
        key, name = next(iter(records.items()))
        target = 'src/Game/Example/Module.cpp'
        profile = dict(program=boundary.console.PROGRAM, spec=dict(options=['-DDEDICATED=1']))
        row = dict(name='close', address=100, size=6, unit_basis='ambiguous', unit_index=0, binding='global',
                   unit_candidates=json.dumps([dict(table=8, index=1, file=name)]))
        prototype = 'a::Example::close()'
        index = {(100, prototype): {'Code/BF2/Core/ModuleRegistry.cpp'}}
        args = dict(config=None, image=None, records=records, gaps={'8:2': (row, prototype)}, index=index,
                    excluded=set(), inventory={}, drafts={}, profile=profile, spans=[], ownership=None, live={})
        with patch.dict(boundary.auto_binding_subset.ALIASES, {reference: (name, 'Example')}, clear=True), \
                patch.object(boundary, '_families', return_value={}) as scan:
            for override in [dict(excluded={key}), dict(drafts={key: (dict(files={}), {})}), dict(index={}),
                             dict(drafts={'8:7': (dict(files={target.lower(): ''}), {})}),
                             dict(records=records | {'8:7': name.lower()}), dict(profile={})]:
                boundary.discover(**(args | override))
            scan.assert_not_called()
            boundary.discover(**args)
            scan.assert_called_once_with(None, None, {key})


class SharedDeclaration(unittest.TestCase):
    def setUp(self):
        self.header = 'src/Example/Shared.h'
        self.live = {self.header: b'namespace a { namespace b { enum Mode {}; } }'}
        self.qualification = ('a', 'b', 'Mode')
        self.declaration = 'enum Mode\n{\n    Off = 0,\n    On = 2\n};'
        self.changed = self.live[self.header].replace(b'enum Mode {};', self.declaration.encode())
        self.path = 'src/Example/Owner.cpp'
        self.registration = '8:1'
        plan = dict(console_interval=['8:2'], units={self.registration: self.path})
        self.candidate = auto_owners.Owner(None, {}, plan, self.registration, {}, {})

    def test_only_a_single_empty_declaration_in_the_right_namespace(self):
        def generate(available):
            return boundary._enums(available, {self.qualification: self.declaration})
        path = self.header[4:]
        original = self.live[self.header]
        expected = ({path: self.changed}, '\n')
        self.assertEqual(generate({path: original}), expected)
        self.assertEqual(generate({path: self.changed}), expected)
        self.assertEqual(generate({path: original.replace(b'b {', b'other {')}), ({}, self.declaration+'\n'))
        for other in [{path: original, 'also.h': original}, {path: original.replace(b'{}', b'{ Ready }')},
                      {path: original.replace(b'{}', b': int')}, {path: self.changed.replace(b'On', b'Other')}]:
            with self.assertRaises(ValueError):
                generate(other)

    def test_reject_type_uses_and_collisions_but_ignore_literals_and_comments(self):
        prior = {self.header: self.live[self.header], 'src/other.cpp': b'// Off\nconst char* value = "On";'}
        self.assertTrue(owner._unused(prior, self.header, self.declaration, ''))
        for use in [b'Mode value;', b'int Off;', b'#define On 1', b'enum Mode {};']:
            self.assertFalse(owner._unused(prior | {'src/test.h': use}, self.header, self.declaration, ''))
            self.assertFalse(owner._unused(prior, self.header, self.declaration, use.decode()))

    def test_ordinary_comparison_must_accept_the_rederived_shared_header(self):
        selected = owner.specialize(self.candidate)
        self.assertEqual(selected.key, self.registration)
        conflict = ReconError('owner: header conflicts {...}')
        other = 'src/Other.h'
        result = ({self.path: b'body'}, {}, [other, self.header])
        with patch.object(auto_owners.Owner, 'proposal', side_effect=[conflict, result]) as ordinary, \
                patch.object(owner, '_header', return_value=(self.header, self.changed)):
            changes, _, reused = selected.proposal(self.live, {}, {}, {})
            self.assertEqual(changes, {self.header: self.changed, self.path: b'body'})
            self.assertEqual(reused, [other])
            ordinary.assert_called_with({self.header: self.changed}, {}, {}, {})
        self.assertNotEqual(self.live[self.header], self.changed)
        with patch.object(auto_owners.Owner, 'proposal', side_effect=[conflict, ReconError('other')]), \
                patch.object(owner, '_header', return_value=(self.header, self.changed)):
            with self.assertRaisesRegex(ReconError, 'other'):
                selected.proposal(self.live, {}, {}, {})

    def test_preserve_other_owners_conflicts_and_unreproducible_receipts(self):
        unmarked = auto_owners.Owner(None, {}, {}, self.registration, {}, {})
        self.assertIs(owner.specialize(unmarked), unmarked)
        selected = owner.specialize(self.candidate)
        for message in ['owner: profile drift', 'owner: header conflicts {...}']:
            with patch.object(auto_owners.Owner, 'proposal', side_effect=ReconError(message)), \
                    patch.object(owner, '_header', side_effect=ValueError('bad inputs')) as probe:
                with self.assertRaisesRegex(ReconError, message[:12]):
                    selected.proposal(self.live, {}, {}, {})
                self.assertEqual(probe.call_count, int('conflicts' in message))

    def test_preview_keeps_the_same_owner_and_changed_header(self):
        config = SimpleNamespace(compile_workers=1, owner_judges=SimpleNamespace(wave=lambda image, n: nullcontext()))
        selected = owner.specialize(self.candidate)
        conflict = ReconError('owner: header conflicts {...}')
        result = ({self.path: b'body'}, {}, [self.header])
        with patch.object(auto_owners.Owner, 'verify') as verify, \
                patch.object(auto_owners.Owner, 'proposal', side_effect=[conflict, result]), \
                patch.object(owner, '_header', return_value=(self.header, self.changed)), \
                patch.object(auto_owners, 'trial', return_value=({}, {}, True)) as trial:
            batch = auto_owner_batch.screen(config, None, [selected], self.live, {}, {}, {}, 1, False)
            detail = {}
            changes, _ = batch[selected.key].consume(config, selected, detail)
            verify.assert_called_once()
            self.assertIs(trial.call_args.args[2], selected)
            self.assertEqual(trial.call_args.args[3][self.header], self.changed)
            self.assertEqual(changes[self.header], self.changed)
            self.assertEqual(detail['headers'], [self.header])
            self.assertEqual(detail['reused'], [])


class HeaderInputs(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.folder = self.root/'queue'
        self.folder.mkdir()
        git(self.root, 'init')
        git(self.root, 'config', 'user.name', 'Fixture')
        git(self.root, 'config', 'user.email', 'fixture@example.invalid')
        self.name = 'src/Example.h'
        self.old = b'first version\n'
        (self.root/'src').mkdir()
        self.commit(self.name, self.old)
        self.live = {self.name: sha256(self.old).hexdigest()}
        self.origin = inputs.repository(self.config)
        available, prior = inputs.inputs(self.config, self.origin, self.folder, self.live)
        self.files = {self.name: b'private projection\n'}
        self.pin = inputs.freeze(self.origin, prior, available, self.files)
        (self.folder/'plan.json').write_text(json.dumps(dict(console_interval=['8:2'], console_headers=self.pin)))

    def commit(self, name, data):
        (self.root/name).write_bytes(data)
        git(self.root, 'add', '--', name)
        git(self.root, 'commit', '-m', 'fixture')

    def test_unrelated_publication_changes_neither_inputs_nor_stamp(self):
        self.commit('src/Other.h', b'unrelated\n')
        selected = inputs.freeze(self.origin, None, {'Example.h': self.old}, self.files)
        self.assertEqual(self.pin, selected)
        self.assertEqual(inputs.restore(self.origin, self.pin), {'Example.h': self.old})
        self.assertEqual(self.pin['files'], self.live)

    def test_edited_and_half_installed_header_preserve_enrolled_preimages(self):
        for publish in (False, True):
            with self.subTest(publish=publish):
                if publish:
                    self.commit(self.name, b'next version\n')
                else:
                    (self.root/self.name).write_bytes(b'pending\n')
                available, prior = inputs.inputs(self.config, self.origin, self.folder, {})
                self.assertEqual(available, {'Example.h': self.old})
                self.assertEqual(inputs.freeze(self.origin, prior, available, self.files), self.pin)
                with self.assertRaisesRegex(ValueError, 'changed console header closure'):
                    inputs.freeze(self.origin, prior, {'Example.h': b'changed'}, self.files)
        with self.assertRaisesRegex(ValueError, 'different committed'):
            inputs.freeze(self.origin, None, {'Example.h': self.old}, self.files)

    def test_no_repository_requires_an_explicit_checkout_and_all_original_hashes(self):
        private = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        with self.assertRaisesRegex(ValueError, 'repository unavailable'):
            inputs.repository(SimpleNamespace(root=private))
        config = SimpleNamespace(root=private, kit_config=self.config)
        self.assertEqual(inputs.restore(inputs.repository(config), self.pin), {'Example.h': self.old})
        with self.assertRaisesRegex(ValueError, 'ancestry'):
            inputs.restore(self.origin, self.pin | {'revision': '0'*40})
        with self.assertRaisesRegex(ValueError, 'different committed'):
            inputs.restore(self.origin, self.pin | {'files': {self.name: '0'*64}})
        with self.assertRaisesRegex(ValueError, 'invalid console header inputs'):
            inputs.restore(self.origin, self.pin | {'files': {'src/../Unrelated.h': '0'*64}})


class FactoryList(unittest.TestCase):
    def test_exact_list_order_prototype_and_symbol_identity(self):
        names = [
            '_ZN1a1b7Example12getClassListERSt6vectorINS0_12ClassRegInfoESaIS3_EE',
            '_ZN1a1b7Example16getSingletonListERSt6vectorINS0_16SingletonRegInfoESaIS3_EE',
            '_ZN1a1b5Thing6createEjPNS0_5IBaseE', '_ZN1a1b9CID_ThingE',
        ]
        registry = ('#include "Thing.h"\nnamespace a { namespace b {\n'
                    'void Example::getClassList(std::vector<ClassRegInfo>& out) {\n'
                    '    out.push_back(ClassRegInfo{CID_Thing, "a.Thing", &Thing::create});\n}\n'
                    'void Example::getSingletonList(std::vector<SingletonRegInfo>&) {}\n} }\n')
        header = ('namespace a { namespace b {\nclass Thing {\npublic:\n'
                  '    static IBase* create(unsigned int id, IBase* object);\n};\n} }\n')
        files = {'Core/ModuleRegistry.cpp': registry.encode(), 'Core/Thing.h': header.encode(),
                 'Core/Ids.h': b'namespace a { namespace b { const unsigned int CID_Thing = 25; } }'}
        data = (b'\xb8'+u32(204)+b'\xa1'+u32(200)+b'\xc7\x45\x04'+u32(135)
                +bytes.fromhex('5589e55dc3')+b'\xc3'+u32(25)+b'a.Thing\0')
        positions = [(100, 17), (117, 5), (135, 1), (200, 4)]
        symbols = [SimpleNamespace(table=1, index=i+1, name=name, value=pos, size=size, binding=2 if i == 2 else 1,
                                   kind=1 if i == 3 else 2, visibility=0, section=2 if i == 3 else 1)
                   for i, (name, (pos, size)) in enumerate(zip(names, positions))]
        sections = [SimpleNamespace(name=''), SimpleNamespace(name='.text', kind=1, flags=6, address=100),
                    SimpleNamespace(name='.rodata', kind=1, flags=2, address=200, offset=23, size=12)]
        image = SimpleNamespace(symtab=symbols, data=data, sections=sections, section=sections.__getitem__)
        def read(section, pos, size):
            start = {1: {0: 0, 17: 17, 35: 22}, 2: {0: 23}}[section][pos]
            return image.data[start:start+size]
        image.bytes = read
        decl, lists, symbols = boundary._registry(image, files, 'a::b', 'Example')
        self.assertIn('static IBase* create', decl)
        self.assertIn('ClassRegInfo(CID_Thing, "a.Thing", &Thing::create)', lists)
        self.assertEqual(symbols, ['1:2', '1:1'])
        for path, old, new in [('Core/Thing.h', b'IBase*', b'void*'), ('Core/Ids.h', b'25', b'35'),
                               ('Core/Thing.h', b'public:', b'private:'),
                               ('Core/Ids.h', b'namespace b', b'namespace c'),
                               ('Core/ModuleRegistry.cpp', b'namespace b', b'namespace c'),
                               ('Core/ModuleRegistry.cpp', b'a.Thing', b'a. Thing'),
                               ('Core/ModuleRegistry.cpp', b'a.Thing', b'a.Other'),
                               ('Core/ModuleRegistry.cpp', b'{}', b'{ doMore(); }')]:
            with self.assertRaises(ValueError):
                boundary._registry(image, files | {path: files[path].replace(old, new)}, 'a::b', 'Example')
        image.symtab.append(image.symtab[2])
        with self.assertRaises(ValueError):
            boundary._registry(image, files, 'a::b', 'Example')
