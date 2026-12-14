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
