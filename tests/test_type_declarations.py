"""Offline declaration fixtures exercise only source syntax and annotation hints."""
import json
import unittest

from recon.type_declarations import analyze


class DeclarationTests(unittest.TestCase):
    def test_layout_guards_remain_compile_time_requirements(self):
        for expression in ('sizeof(Record) == 0x14',
                           'sizeof(void*) != 4 || offsetof(Record, field) == 0x10'):
            code = 'static_assert('+expression+',\r\n  "layout");\r\n'
            converted = analyze(code)
            self.assertFalse(converted['issues'])
            self.assertIn('[('+expression+') ? 1 : -1]', converted['converted'])
            self.assertEqual(converted['converted'].count('\r\n'), 2)
            self.assertFalse(analyze(converted['converted'])['changes'])
        self.assertTrue(analyze('static_assert(sizeof(A) == getSize(), "x");')['issues'])

    def test_classes_access_bases_and_nested_scope(self):
        text = '''#ifndef OBJECT_H
#define OBJECT_H
#include "Types.h"
namespace engine { namespace world {
class Forward;
class View : public Base, protected virtual ::io::Channel {
    int state;
public:
    virtual const Vec& get(Vec& v,
                           int n = 0) const = 0;
    virtual ~View();
    struct Frame { float time; };
    void reset() { struct Local {}; }
protected:
    virtual void notify() { if (state) { reset(); } }
};
} }
#endif
'''
        result = analyze(text)
        self.assertEqual(result['issues'], [])
        owner, nested = result['declarations']
        self.assertEqual((owner['name'], owner['line']), ('engine::world::View', 6))
        self.assertEqual(owner['bases'], [dict(name='Base', public=True, virtual=False),
                                          dict(name='::io::Channel', public=False, virtual=True)])
        self.assertEqual(nested['name'], 'engine::world::View::Frame')
        self.assertEqual(nested['fields'][0]['access'], 'public')
        self.assertEqual(owner['fields'], [dict(name='state', type='int', line=7,
                                                access='private', offset=None)])
        getter, destructor, notifier = owner['virtuals']
        self.assertEqual(getter, dict(name='get', return_type='const Vec&', line=9,
                                     parameters='Vec& v,\n                           int n = 0',
                                     access='public', pure=True, const=True, standalone=False))
        self.assertEqual((destructor['name'], destructor['return_type']), ('~View', ''))
        self.assertTrue(destructor['standalone'])
        self.assertEqual(notifier['access'], 'protected')
        self.assertFalse(notifier['standalone'])
        self.assertEqual(result['converted'], text)
        self.assertEqual(json.loads(json.dumps(result)), result)

    def test_out_of_line_nested_definition_is_not_its_owner(self):
        rows = analyze('namespace N { struct A { struct B; }; struct A::B { int member; }; }')
        self.assertEqual([row['name'] for row in rows['declarations']], ['N::A', 'N::A::B'])
        self.assertFalse(rows['issues'])

    def test_hint_offsets_do_not_leak_to_neighbouring_members(self):
        text = '''struct View : Base {
    /* ELF +0x04 / PE +0x0C */ unsigned int words[3];
    /* 0x10 */ std::vector<Node*> children;
    int count; // +0x14..+0x17
    // +0x100 mentioned in unrelated prose
    short size;
    float speed; // PE +0x20
    static int shared;
    typedef int Index;
    friend class Other;
};'''
        row, = analyze(text)['declarations']
        self.assertTrue(row['bases'][0]['public'])
        self.assertEqual([(v['name'], v['offset']) for v in row['fields']],
                         [('words', 4), ('children', 16), ('count', 20), ('size', None), ('speed', None)])
        self.assertEqual(row['fields'][0]['type'], 'unsigned int[3]')
        self.assertEqual(row['fields'][1]['type'], 'std::vector<Node*>')

    def test_conversion_is_contextual_and_line_preserving(self):
        text = '''// class Fake final { virtual void wrong(); };
enum Mode : int { begin = -1, next, last = 0x10 };
class Worker final : Base {
    int final;
    void override();
    const char* name() const { return "enum E : int { A }; override"; }
    int get() const override final; // override
    virtual void reset(); virtual void stop();
};
static_assert(sizeof(Worker) == 20, "record width");
'''.replace('\n', '\r\n')
        result = analyze(text)
        self.assertFalse(result['issues'])
        row, = result['declarations']
        self.assertFalse(row['bases'][0]['public'])
        self.assertEqual([v['standalone'] for v in row['virtuals']], [True, False, False])
        self.assertEqual([m['kind'] for m in result['changes']],
                         ['enum-int', 'class-final', 'method-override', 'method-final', 'size-check'])
        converted = result['converted']
        self.assertEqual(converted.count('\r\n'), text.count('\r\n'))
        for literal in ('// class Fake final', 'int final;', 'void override();',
                        '"enum E : int { A }; override"', '// override',
                        'typedef char check_sizeof_Worker_____20[(sizeof(Worker) == 20) ? 1 : -1];'):
            self.assertIn(literal, converted)
        self.assertEqual(analyze(converted)['converted'], converted)

    def test_skips_unsafe_conversions_and_macro_branches(self):
        for text in ('enum class Mode : int { a };', 'enum Mode : int;', 'enum Byte : unsigned char { ok };',
                     'enum Large : int { tooBig = 2147483648 };', 'static_assert(check(), "why");',
                     'class C { int get() noexcept override; };', 'class C { void reset() = delete; };',
                     '#if ACTIVE\nclass C final { virtual void f(); };\n#endif\n',
                     '#define SLOT(n) void n();\nclass C { SLOT(method); };\n',
                     'class C { DECLARE_METHOD(run); };', 'struct C { int a,b; };', 'class C {'):
            with self.subTest(text=text):
                result = analyze(text)
                self.assertTrue(result['issues'])
                self.assertEqual(result['converted'], text)

    def test_template_parameter_is_not_a_definition(self):
        text = '''template<class T> class Pending;
template<class T> struct Holder {
    T value;
    virtual T get() const { return value; }
};
'''
        row, = analyze(text)['declarations']
        self.assertEqual(row['name'], 'Holder')
        self.assertEqual(row['virtuals'][0]['return_type'], 'T')
