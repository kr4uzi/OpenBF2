"""Bounded pinned-header conversion with invented declarations and linked input."""
from hashlib import sha256
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import header_drafts, type_catalog, type_inventory
from recon.util import digest, file_hash


class DraftTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = self.root = Path(temp.name).resolve()
        self.program = root/'image'
        image = Writer(2)
        image.section('.text', bytes(4), flags=6, address=0x1000)
        self.program.write_bytes(image.build())
        self.config = SimpleNamespace(root=root, original=lambda _: self.program)
        self.revision = 'a'*40
        self.files = {
            'Root.h': b'#include "Sub/Base.h"\nnamespace M { class Root final : public Base { virtual void run() override; }; }',
            'Sub/Base.h': b'#include "../Leaf.h"\nnamespace M { class Base : public ::Leaf { public: virtual void run(); }; }',
            'Leaf.h': b'class Leaf {};\n',
            'Unrelated.h': b'class Unrelated {};\n',
        }
        reader = patch.object(type_inventory, 'headers', side_effect=lambda _: (self.revision, self.files))
        reader.start()
        self.addCleanup(reader.stop)

    def generate(self, owners=('M::Root',), **kw):
        return header_drafts.generate(self.config, 'mini', owners, **kw)

    def test_dependency_order_pins_conversion_and_repeat(self):
        report = self.generate()
        self.assertEqual(report['order'], ['Leaf.h', 'Sub/Base.h', 'Root.h'])
        self.assertEqual(report['scope'], 'draft')
        self.assertEqual(report['classes']['M::Base']['path'], 'Sub/Base.h')
        self.assertEqual(report['classes']['M::Base']['bases'], ['Leaf'])
        folder = self.root/report['folder']
        self.assertTrue(folder.is_relative_to(self.root/'state'))
        self.assertEqual(json.loads((folder/'report.json').read_bytes()), report)
        self.assertFalse((self.root/'src').exists())
        self.assertFalse((folder/'tree/Unrelated.h').exists())
        data = (folder/'tree/Root.h').read_text()
        self.assertNotIn('override', data)
        self.assertNotIn(' final', data)
        for path, row in report['headers'].items():
            self.assertEqual(row['status'], 'draft')
            self.assertEqual(row['reference'], sha256(self.files[path]).hexdigest())
            self.assertEqual(row['sha256'], file_hash(folder/'tree'/path))
            self.assertTrue(row['dependency_complete'])
        self.files = dict(reversed(self.files.items()))
        self.assertEqual(self.generate(), report)
        (folder/'tree/Leaf.h').unlink()
        self.assertEqual(self.generate(), report)
        self.assertTrue((folder/'tree/Leaf.h').is_file())

    def test_cap_and_cycle_group(self):
        report = self.generate(limit=1)
        self.assertEqual(report['summary']['draft'], 1)
        self.assertEqual(report['summary']['pending'], 2)
        self.assertFalse((self.root/report['folder']/'tree/Root.h').exists())
        self.files = {'A.h': b'#include "B.h"\nclass A {};', 'B.h': b'#include "A.h"\nclass B {};'}
        small = self.generate(['A'], limit=1)
        self.assertEqual(small['cycles'], [['A.h', 'B.h']])
        self.assertEqual(small['summary']['draft'], 0)
        self.assertEqual(small['summary']['pending'], 2)
        self.files['C.h'] = b'#include "A.h"\nclass C {};'
        self.assertEqual(self.generate(['C'], limit=1)['headers']['C.h']['status'], 'pending')
        report = self.generate(['A'], limit=2)
        self.assertEqual(report['summary']['draft'], 2)
        self.assertEqual(report['headers']['B.h']['open_dependencies'], ['A.h'])
        self.assertFalse(report['headers']['A.h']['dependency_complete'])

    def test_unsupported_headers_and_open_dependencies(self):
        self.files['Leaf.h'] = b'#include "missing.h"\n#include <map>\nclass Leaf {};'
        self.files['Other.h'] = b'class Other { static constexpr int size = 3; };'
        self.files['Invalid.h'] = b'class Invalid { void f() { asm("nop"); } };'
        report = self.generate(['M::Root', 'Other', 'Invalid', 'Missing'])
        self.assertEqual(report['summary']['blocked'], 3)
        self.assertIsNone(report['classes']['Missing']['path'])
        self.assertIn('missing.h', str(report['unresolved']))
        self.assertEqual(report['headers']['Leaf.h']['external'], ['map'])
        self.assertFalse((self.root/report['folder']/'tree/Invalid.h').exists())
        self.assertEqual(report['headers']['Root.h']['open_dependencies'], ['Sub/Base.h'])
        self.assertFalse(report['headers']['Root.h']['dependency_complete'])

    def test_linked_and_declared_ancestors_both_retained(self):
        catalog = type_catalog.index(self.revision, self.files, 'mini', ELF.read(self.program))
        catalog.record['tables']['M::Root'] = dict(bases=[dict(name='Unrelated')])
        catalog.identity = digest(catalog.record)
        report = self.generate(catalog=catalog)
        self.assertIn('Unrelated.h', report['order'])
        self.assertIn('Sub/Base.h', report['order'])
        self.assertEqual(report['headers']['Root.h']['status'], 'blocked')
        self.files['Leaf.h'] += b' '
        with self.assertRaises(ValueError):
            self.generate(catalog=catalog)

    def test_duplicate_class_and_invalid_limits(self):
        self.files['duplicate.h'] = b'class Leaf {};'
        report = self.generate(['Leaf'])
        self.assertFalse(report['headers'])
        self.assertIn('ambiguous', str(report['unresolved']))
        self.assertEqual(self.generate()['headers']['Leaf.h']['status'], 'blocked')
        for invalid in (0, False, 257):
            with self.assertRaises(ValueError):
                self.generate(limit=invalid)
        with self.assertRaises(ValueError):
            self.generate(['../Root.h'])

    def test_changed_outputs_and_linked_trees_are_refused(self):
        report = self.generate()
        target = self.root/report['folder']/'tree/Leaf.h'
        target.write_bytes(b'local edit')
        with self.assertRaises(ValueError):
            self.generate()
        self.assertEqual(target.read_bytes(), b'local edit')
        target.unlink()
        target.symlink_to(self.program)
        with self.assertRaises(ValueError):
            self.generate()

    def test_deep_component_order_does_not_require_recursive_walk(self):
        graph = {str(n): [str(n-1)] if n else [] for n in range(2000)}
        self.assertEqual(list(header_drafts._components(graph)), [[str(n)] for n in range(2000)])


class DiscoveryDraftTests(unittest.TestCase):
    def draft(self, data, path='A.h', **kw):
        return header_drafts.discovery(path, data, type_inventory.graph({path: data}), **kw)

    def test_repeated_primitive_fields_are_only_a_syntax_hint(self):
        raw = b'struct Shape {\n    float x, y, z;\n    bool a, b; };\n'
        self.assertEqual(self.draft(raw), (raw, [], []))
        self.assertTrue(header_drafts._convert('A.h', raw, type_inventory.graph({'A.h': raw}))[2])
        for value in (b'float x, y = 1;', b'float x, *y;', b'float x, y : 1;', b'float x, y[N];'):
            with self.subTest(value=value):
                self.assertTrue(self.draft(raw.replace(b'float x, y, z;', value))[2])

    def test_opaque_enum_stream_parameters_exclude_bodies_and_storage(self):
        raw = (b'enum Kind : int;\nstd::ostream& operator<<(std::ostream&, Kind);\n'
               b'std::istream& operator>>(std::istream&, Kind&);\n')
        item = self.draft(raw)
        self.assertFalse(item[2])
        values, cache = {'src/A.h': item[0]}, {'A.h': item}
        header_drafts.check_discovery(values, cache)
        for data in (b'Kind memory;', b'std::ostream& operator<<(std::ostream&, Kind) {}',
                     b'std::istream& operator<<(std::istream&, Kind&);', b'enum Kind {};'):
            with self.subTest(data=data), self.assertRaises(ValueError):
                header_drafts.check_discovery(values | {'src/B.h': data}, cache)
        with self.assertRaises(ValueError):
            header_drafts.check_discovery(values | {'src/B.cpp': raw.splitlines()[1]}, cache)

    def test_declaration_lists_require_all_header_bytes(self):
        data = (b'#define GROUP(cls) \\\n    virtual ~cls(); \\\n    virtual bool f()\n'
                b'#define MEMBERS \\\n    int x; \\\n    int y\n'
                b'class A { public: GROUP(A); MEMBERS; };\n// GROUP(B);\n')
        with patch.object(header_drafts, '_CONTRACTS', {sha256(data).hexdigest(): ('GROUP', 'MEMBERS')}):
            self.assertEqual(header_drafts.contracts(data+b'\n'), data+b'\n')
            self.assertTrue(self.draft(data)[2])
            self.assertTrue(self.draft(data, dedicated=True)[2])
            converted, edits, issues = self.draft(data, dedicated=True, linux_ia32=True)
            self.assertFalse(issues)
            self.assertEqual(edits[0]['kind'], 'declaration-list')
            self.assertIn(b'virtual ~A(); virtual bool f(); int x; int y;', converted)
            self.assertIn(b'// GROUP(B);', converted)
            self.assertTrue(self.draft(data+b'\n', dedicated=True, linux_ia32=True)[2])

    def test_network_interface_is_pinned_and_incomplete(self):
        name = 'IO/Network/ProtocolLayer/NetServer.h'
        raw = (b'#if !defined(_WIN32)\n#include <atomic>\n#endif\n'
               b'struct Stats { int value; };\nclass INetServer { public: virtual int f() = 0; };\n'
               b'class NetServer : public INetServer\n{\n    std::atomic<bool> stopped;\n};\n')
        with patch.object(header_drafts, '_SERVER', sha256(raw).hexdigest()):
            self.assertTrue(self.draft(raw, name)[2])
            for path, data in [('A.h', raw), (name, raw+b'\n')]:
                self.assertTrue(self.draft(data, path, dedicated=True, linux_ia32=True)[2])
            result, _, issues = self.draft(raw, name, dedicated=True, linux_ia32=True)
            self.assertFalse(issues)
            self.assertIn(b'virtual int f() = 0;', result)
            self.assertIn(b'struct Stats { int value; };', result)
            self.assertIn(b'class NetServer;', result)
            self.assertNotIn(b'atomic', result)
