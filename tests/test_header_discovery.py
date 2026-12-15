import unittest

from recon import header_drafts as drafts, type_inventory


class DiscoveryTest(unittest.TestCase):
    def convert(self, text, **kwargs):
        files = {'A.h': text.encode()}
        return drafts.discovery('A.h', files['A.h'], type_inventory.graph(files), **kwargs)

    def test_existing_success_is_identical(self):
        text = b'// enum Hidden : int;\nclass Item final { virtual void run() override; };\n'
        graph = type_inventory.graph({'A.h': text})
        original = drafts._convert('A.h', text, graph)
        self.assertFalse(original[2])
        self.assertEqual(drafts.discovery('A.h', text, graph, dedicated=True), original)

    def test_opaque_type_requires_unique_declaration_and_parameters_only(self):
        raw = ('namespace N {\n'
               'enum Mode : int; // mode names unavailable\n'
               'struct I {\n    virtual void process(int n, Mode mode) = 0;\n};\n}\n')
        item = self.convert(raw)
        self.assertEqual(item[0], raw.replace(' : int;', ' {};').encode())
        self.assertEqual(item[1], [dict(kind='opaque-enum', name='Mode', line=2)])
        values = {'src/A.h': item[0], 'src/A.cpp': b'// Mode\nvoid f() {}\n'}
        cache = {'A.h': item}
        drafts.check_discovery(values, cache)
        for bad in (b'enum Mode {};', b'enum Mode { Low };', b'int a = sizeof(Mode);',
                    b'Mode field;', b'void f(Mode m) { return; }', b'void f(int i = (Mode)3);'):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                drafts.check_discovery({**values, 'src/B.h': bad}, cache)
        with self.assertRaises(ValueError):
            drafts.check_discovery({**values, 'src/A.cpp': b'void f(Mode mode);'}, cache)
        # The cache also holds headers of other units and may have been superseded locally.
        drafts.check_discovery({'src/A.h': b'enum Mode { Low };', 'src/B.h': b'Mode mode;'}, cache)
        drafts.check_discovery({'src/B.h': b'Mode mode;'}, cache)

    def test_dedicated_proof_required(self):
        body = ('#ifndef CLIENT_H\n#define CLIENT_H\nstruct I {\n#if !DEDICATED\n'
                '    // client only\n    void update(int n);\n#endif\n    void reset();\n};\n#endif\n')
        self.assertTrue(self.convert(body)[2])
        data, edits, problems = self.convert(body, dedicated=True)
        self.assertFalse(problems)
        self.assertNotIn(b'update', data)
        self.assertIn(b'reset', data)
        self.assertEqual(edits[0]['kind'], 'inactive-client')
        for change in ('int field;', 'void update() {}', '#else\nvoid update();'):
            self.assertTrue(self.convert(body.replace('void update(int n);', change), dedicated=True)[2])
        self.assertTrue(self.convert(body.replace('!DEDICATED', 'DEDICATED'), dedicated=True)[2])

    def test_existing_field_and_free_template_syntax(self):
        text = ('struct A {\n    void (*notify)();\n    bool (*handler)(const char*, int);\n'
                '    enum { LIMIT = 16 };\n    char label[LIMIT + 1];\n};\n')
        self.assertEqual(self.convert(text), (text.encode(), [], []))
        self.assertTrue(drafts._convert('A.h', text.encode(), type_inventory.graph({'A.h': text.encode()}))[2])
        function = 'template <class T>\ninline T* checked(T* p) { return p; }\n'
        self.assertEqual(self.convert(function)[0], function.replace('class', 'typename').encode())

    def test_other_conversions_stay_blocked(self):
        for text in ('enum class Mode : int;', 'enum Mode : unsigned;', 'enum Mode : long;',
                     'enum Mode : int;\n#include "Missing.h"\n', 'enum Mode : int;\n#define X 2\n',
                     'enum Mode : int;\nstruct A { constexpr int i; };',
                     'struct A {\n RUN(*p);\n};', 'struct A {\n void (*callback)(OTHER(x));\n};',
                     'struct A {\n char label[UNKNOWN + 1];\n};'):
            with self.subTest(text=text):
                self.assertTrue(self.convert(text, dedicated=True)[2])

    def test_nested_map_requires_simple_balanced_cpp98_types(self):
        for member in ('std::map<WeakPtr<N::Item>, Status> values;',
                       'std::map<std::string, std::vector<Item*>, Compare> names;',
                       'std::map<std::pair<int, int>, int> ids;'):
            raw = 'struct A {\n  '+member+'\n};\n'
            self.assertEqual(self.convert(raw), (raw.encode(), [], []))
        for member in ('std::map<int, std::vector<int>> values;', 'std::map<Ptr<X>, Y> x, y;',
                       'std::map<Ptr<X>, Y[4]> names;', 'std::map<Ptr<X>, Y> names = {};'):
            with self.subTest(member=member):
                self.assertTrue(self.convert('struct A {\n  '+member+'\n};\n')[2])

    def test_ia32_keeps_width_assertion_and_rejects_non_assertions(self):
        raw = ('struct A { int value; };\n#if defined(_WIN64)\n'
               'static_assert(sizeof(A) == 16, "windows");\n'
               '#elif defined(__LP64__)\nstatic_assert(sizeof(A) == 8, "wide");\n'
               '#else\nstatic_assert(sizeof(A) == 4, "word "\n  "size");\n#endif\n')
        self.assertTrue(self.convert(raw, dedicated=True)[2])
        data, edits, errors = self.convert(raw, linux_ia32=True)
        self.assertFalse(errors)
        self.assertIn(b'(sizeof(A) == 4) ? 1 : -1', data)
        self.assertNotIn(b'== 16', data)
        self.assertEqual([e['kind'] for e in edits], ['ia32-assertions', 'size-check'])
        for change in (raw.replace('__LP64__', 'OTHER'), raw.replace('#elif', '#if'),
                       raw.replace('#else', 'int extra;\n#else'),
                       raw.replace('#else', '#define WIDTH 4\n#else'), raw.replace('== 4', '!= 4')):
            self.assertTrue(self.convert(change, linux_ia32=True)[2])

    def test_dedicated_linux_alias_matches_both_branches(self):
        raw = ('#pragma once\n#if DEDICATED && !defined(_MSC_VER)\n#include "Types.h"\n'
               'namespace app { using Time = types::Value; }\n#else\n'
               'namespace app { using Time = float; }\n#endif\n')
        def probe(text, **kwargs):
            files = {'A.h': text.encode(), 'Types.h': b'namespace types { typedef double Value; }\n'}
            return drafts.discovery('A.h', files['A.h'], type_inventory.graph(files), **kwargs)
        self.assertTrue(probe(raw, dedicated=True)[2])
        self.assertTrue(probe(raw, linux_ia32=True)[2])
        data, edits, errors = probe(raw, dedicated=True, linux_ia32=True)
        self.assertFalse(errors)
        self.assertIn(b'#include "Types.h"\nnamespace app { typedef types::Value Time; }', data)
        self.assertEqual(data.splitlines()[0].split()[1], data.splitlines()[1].split()[1])
        self.assertEqual(edits[0]['kind'], 'dedicated-alias')
        self.assertIsNone(self.convert(raw, linux_ia32=True, dedicated=True)[0])
        for change in ('using Other = float;', 'using Time = float; int value;', 'void f();'):
            self.assertTrue(probe(raw.replace('using Time = float;', change),
                                  dedicated=True, linux_ia32=True)[2])

    def test_blank_client_declarations_do_not_erase_fields(self):
        raw = 'struct A {\n#if !DEDICATED\n  void reset();\n\n  void add(int n);\n#endif\n};\n'
        self.assertTrue(self.convert(raw, linux_ia32=True)[2])
        data, _, errors = self.convert(raw, dedicated=True, linux_ia32=True)
        self.assertFalse(errors)
        self.assertNotIn(b'add', data)
        self.assertTrue(self.convert(raw.replace('void reset();', 'int field;'),
                                     linux_ia32=True, dedicated=True)[2])
