"""Exercise the isolated factory transformation with synthetic source files."""
from hashlib import sha256
import re
import unittest
from unittest.mock import patch

from recon import stream_factory as factory
from recon.stream_registration import EXPECTED


IDS = 'Core/Ids.h'
CLASS = 'Core/ClassManager.h'
SOURCE = 'IO/Stream/MemStream.cpp'
BODY = '''IBase* MemStream::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;
    MemStream* instance = new MemStream();
    return instance->resolve(iid);
}'''


def digest(text):
    return sha256(text.encode()).hexdigest()


class StreamFactory(unittest.TestCase):
    def setUp(self):
        self.rows = [dict(name=name, label='dice.hfe.io.'+suffix, value=value, allocation=size)
                     for name, suffix, value, size in EXPECTED]
        self.peers = ''.join('class '+r['name']+' { public: static IBase* create(unsigned int, IBase*); };\n'
                             for r in self.rows if r['name'] != 'MemStream')
        self.sources = {
            IDS: 'const unsigned int CID_Unrelated = 7u;\n'+''.join(
                f"const unsigned int CID_{r['name']}   = {r['value']}u;\n" for r in reversed(self.rows)),
            CLASS: '''struct ClassRegInfo
{
    unsigned int classId;
    std::string name;
    IBase* (*create)(unsigned int, IBase*);
};
''',
            SOURCE: 'int before();\n\n// create - fixture\n'+BODY+'\n\n} // namespace io\n',
            'IO/Stream/MemStream.h': 'class MemStream;\n',
            'other.cpp': 'void unrelated();\n',
        }
        self.pins = {path: digest(self.sources[path]) for path in (IDS, CLASS, SOURCE)}
        self.assertEqual(self.pins.keys(), factory.PINS.keys())
        self.enterContext(patch.object(factory, 'PINS', self.pins))

    def test_ordered_inline_factories_and_registration(self):
        saved = self.sources.copy()
        result = factory.candidate(self.sources, self.rows, self.peers)
        self.assertEqual(self.sources, saved)
        self.assertEqual(factory.MODULE_PATH, 'IO/ModuleFile.cpp')
        self.assertEqual(result.keys(), saved.keys() | {factory.MODULE_PATH})
        for path in saved.keys()-self.pins.keys():
            self.assertEqual(result[path], saved[path])
        self.assertIn('int before();', result[SOURCE])
        self.assertIn('} // namespace io', result[SOURCE])
        self.assertNotIn('MemStream::create', result[SOURCE])
        self.assertNotIn('// create -', result[SOURCE])
        self.assertIn('const unsigned int CID_Unrelated = 7u;', result[IDS])
        self.assertEqual(result[CLASS].count('ClassRegInfo('), 1)
        self.assertIn(': classId(id), name(label), create(fn) {}', result[CLASS])
        self.assertIn('IBase* (*create)(unsigned int, IBase*);', result[CLASS])
        module = result[factory.MODULE_PATH]
        self.assertIn(self.peers.rstrip(), module)
        definitions, registrations = module.split('void FileModule::getClassList')
        names = [row['name'] for row in self.rows]
        self.assertEqual(re.findall(r'inline IBase\* (\w+)::create\(', definitions), names)
        self.assertEqual(registrations.count('out.push_back('), len(names))
        self.assertEqual(re.findall(r'&(\w+)::create', registrations), names)
        for row in self.rows:
            name, label = row['name'], row['label']
            self.assertEqual(result[IDS].count('CID_'+name), 1)
            self.assertIn('extern const unsigned int CID_'+name+';', result[IDS])
            self.assertIn('inline '+BODY.replace('MemStream', name), definitions)
            self.assertIn(f'ClassRegInfo(CID_{name}, "{label}", &{name}::create)', registrations)

    def test_changed_or_missing_input(self):
        for path in self.pins:
            for missing in (True, False):
                sources = self.sources.copy()
                if missing:
                    del sources[path]
                else:
                    sources[path] += '\n'
                saved = sources.copy()
                with self.subTest(path=path, missing=missing), self.assertRaises(ValueError):
                    factory.candidate(sources, self.rows, self.peers)
                self.assertEqual(sources, saved)

    def test_missing_rewrite_anchors_even_if_repinned(self):
        for path, anchor in ((SOURCE, 'MemStream::create'), (CLASS, 'struct ClassRegInfo'),
                             (IDS, 'CID_UnixFileSystem')):
            text = self.sources[path].replace(anchor, 'absent')
            with self.subTest(path=path), patch.dict(self.pins, {path: digest(text)}):
                with self.assertRaises(ValueError):
                    factory.candidate({**self.sources, path: text}, self.rows, self.peers)

    def test_existing_module_and_inconsistent_registrations(self):
        sources = {**self.sources, factory.MODULE_PATH: '// existing module'}
        with self.assertRaises(ValueError):
            factory.candidate(sources, self.rows, self.peers)
        self.assertEqual(sources[factory.MODULE_PATH], '// existing module')
        for rows in (self.rows[:-1], self.rows[::-1], self.rows+[self.rows[0]],
                     [dict(self.rows[0], value=7), *self.rows[1:]],
                     [dict(self.rows[0], label='wrong'), *self.rows[1:]]):
            with self.subTest(first=rows[0], count=len(rows)), self.assertRaises(ValueError):
                factory.candidate(self.sources, rows, self.peers)


class FactoryChecks(unittest.TestCase):
    def test_transfer_requires_same_body_and_corrected_binding(self):
        symbol, name = '1:2', 'factory'
        row = dict(name=name, pending=None, state='exact')
        fact = 'checks function '+symbol
        original = dict(facts=[fact], functions={symbol: row}, binding_conflicts=[name])
        revised = dict(functions={})
        module = dict(facts=[fact, 'binding '+symbol], functions={symbol: row}, binding_conflicts=[])
        self.assertTrue(factory.moved(original, revised, module, symbol))
        self.assertFalse(factory.moved(original, original, module, symbol))
        for change in (dict(state='different'), dict(pending='unresolved'), dict(name='other')):
            other = dict(functions={symbol: dict(row, **change)})
            self.assertFalse(factory.moved(original, revised, dict(module, **other), symbol))
            self.assertFalse(factory.moved(dict(original, **other), revised, module, symbol))
        for change in (dict(facts=[fact]), dict(facts=['binding '+symbol]), dict(binding_conflicts=[name])):
            self.assertFalse(factory.moved(original, revised, dict(module, **change), symbol))
        self.assertFalse(factory.moved(dict(original, binding_conflicts=[]), revised, module, symbol))

    def test_verified_requires_exact_pointer_relocations_and_both_judges(self):
        evidence = dict(consumer='1:2', rows=[dict(symbol='1:3', offset=4, target='ctor')])
        field = dict(offset=4, state='equal', kind='R_386_32', original_target='ctor', candidate_target='ctor')
        checks = {'1:2': dict(state='exact', relocation_fields=[field]), '1:3': dict(state='exact')}
        functions = {'1:2': dict(name='register', state='exact', pending=None),
                     '1:3': dict(name='ctor', state='exact', pending=None)}
        unit = dict(functions=functions, binding_conflicts=[])
        self.assertTrue(factory.verified(evidence, checks, unit))
        for bad in ([], [field, field], [dict(field, kind='R_386_PC32')], [dict(field, state='unresolved')],
                    [dict(field, offset=5)], [dict(field, candidate_target='other')],
                    [dict(field, original_target='other')]):
            checks['1:2']['relocation_fields'] = bad
            self.assertFalse(factory.verified(evidence, checks, unit))
        checks['1:2']['relocation_fields'] = [field]
        self.assertFalse(factory.verified(evidence, checks, dict(unit, binding_conflicts=['ctor'])))
        functions['1:3']['pending'] = 'unresolved'
        self.assertFalse(factory.verified(evidence, checks, unit))
        functions['1:3']['pending'] = None
        checks['1:2'].update(state='unverified', percentage=100)
        self.assertFalse(factory.verified(evidence, checks, unit))

    def test_companion_may_only_add_the_named_source(self):
        from types import SimpleNamespace
        from recon import type_check
        baseline = SimpleNamespace(doc=dict(units={'1:1': 'src/original.cpp'}))
        item = SimpleNamespace(sources={'original.cpp': 'source'}, prefix='src/')
        for files, companion in (({'added.cpp': ''}, None), ({}, ('1:1', 'new.cpp')),
                                 ({}, ('1:2', 'original.cpp')), ({}, ('1:2', 'missing.cpp')),
                                 ({'new.cpp': '', 'other.h': ''}, ('1:2', 'new.cpp'))):
            with self.subTest(companion=companion), self.assertRaises(ValueError):
                type_check.measure(item, baseline, item.sources | files, None, companion=companion)
        self.assertEqual(baseline.doc, dict(units={'1:1': 'src/original.cpp'}))
