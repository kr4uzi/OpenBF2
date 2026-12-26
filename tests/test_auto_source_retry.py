"""Compiler diagnostics can locate a dependency. The existing matcher still proves the method."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from recon import auto, auto_discover, auto_fragments, auto_plan, auto_source_retry as retry, type_inventory
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class SourceRetry(unittest.TestCase):
    def setUp(self):
        self.cfg = SimpleNamespace(root=Path(self.enterContext(tempfile.TemporaryDirectory())).resolve())
        self.unit, self.symbol = '5:2', '5:3'
        self.path, self.code = 'Toy.cpp', 'src/Toy.cpp'
        self.raw = (b'#include "Toy.h"\n#include "Utils.h"\n#include <string.h>\n\nnamespace N {\n'
                    b'namespace {\nconst int limit = 7;\n'
                    b'int read(int i) { return i+limit; }\nint read() { return read(0); }\n'
                    b'int other() {return 1;}\n}\n'
                    b'int Toy::f() { return convert(read()); }\n}\n')
        self.files = {self.path: self.raw, 'Toy.h': b'namespace N { struct Toy { int f(); }; }\n',
                      'Utils.h': b'namespace N { int convert(int i); }\n'}
        self.targets = {self.symbol: 'N::Toy::f()'}
        marked, slots, _, spans = auto_fragments.extract(self.path, self.raw, self.targets, preserve_lines=True)
        self.values = {self.code: marked.encode(), 'src/Toy.h': self.files['Toy.h']}
        spec = dict(kit='gcc336-i386', compiler='g++-3.3', options=['-O2', '-DDEDICATED=1'], includes=['src'])
        entry = dict(kind='source', name=self.path, source=self.code, option_set='candidate', bodies=slots)
        desc = dict(version=1, defaults={}, option_sets=dict(candidate=spec), units={self.unit: entry})
        self.plan = dict(version=3, units={self.unit: self.code}, fragments=spans, description=desc,
                         files={k: sha256(v).hexdigest() for k, v in self.values.items()},
                         reference=sha256(self.raw).hexdigest(), pilot=[],
                         remainder=[dict(symbol=k, prototype=v) for k, v in self.targets.items()],
                         profile=dict(program=auto_plan.PROGRAM, spec=spec))
        self.base = auto_plan.folder(auto_discover.owner_view(self.cfg, self.unit))
        atomic_json(self.base/'plan.json', self.plan)
        for path, data in self.values.items():
            atomic_bytes(self.base/'baseline'/path, data)
        self.reject('read', 'convert')

    def reject(self, *names, line=12):
        prefix = f'queue build failed {self.unit} compiler exit 1\n'
        reason = prefix+''.join(f"/checkout/{self.code}:{line}: error: \x60{name}' undeclared\n" for name in names)
        atomic_json(self.base/'blocked.json', dict(status='blocked', plan=digest(self.plan), reason=reason))

    def derive(self):
        return retry.retry(self.base, self.unit, self.plan, self.values, self.path,
                           self.files, type_inventory.graph(self.files), {}, {}, None)

    def test_pinned_overloads_storage_and_diagnosed_header_keep_original_lines(self):
        plan, values = self.derive()
        self.assertEqual(plan['source_retry']['helpers'], ['limit', 'read'])
        self.assertEqual(plan['source_retry']['added'], ['"Utils.h"'])
        code = values[self.code].decode()
        self.assertNotIn('other', code)
        self.assertEqual(code.count('int read('), 2)
        self.assertIn('int Toy::f()', code.splitlines()[11])
        self.assertEqual(plan['fragments'], self.plan['fragments'])
        self.assertEqual(auto.read(self.base/'plan.json'), self.plan)
        view = auto_discover.owner_view(self.cfg, self.unit, plan)
        folder = auto_plan.folder(view)
        self.assertEqual(folder.name, self.unit+retry.SUFFIX)
        atomic_json(folder/'plan.json', plan)
        self.assertEqual(self.derive(), (plan, values))
        (self.base/'pause').touch()
        self.assertTrue(auto.paused(view))
        self.reject('read')
        with self.assertRaisesRegex(ReconError, 'changed source retry'):
            self.derive()

    def test_reject_undocumented_diagnoses_moved_assertions_and_conditional_helpers(self):
        self.reject('read', line=11)
        self.assertIsNone(self.derive())
        self.reject('other')
        self.assertIsNone(self.derive())
        raw = self.raw.replace(b'convert(read());', b'__LINE__ + read();')
        original, *_ = auto_fragments.extract(self.path, raw, self.targets)
        with self.assertRaisesRegex(ValueError, 'changed retained method'):
            retry._restore(self.plan, original, self.path, raw, {'read'})
        text = ('#if FLAG\nstatic int pick() {return 1;}\n#endif\n'
                'void method(){static int pick;}\nnamespace { int f(){return __LINE__;} }')
        self.assertEqual(retry._helpers(text, {'pick', 'f'}), ([], []))
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            retry._helpers('namespace A {static int x;}\nnamespace B {static int x;}\n', {'x'})

    def test_reject_measured_changed_or_linked_parent(self):
        (self.base/'run.json').touch()
        with self.assertRaisesRegex(ReconError, 'changed source retry inputs'):
            self.derive()
        (self.base/'run.json').unlink()
        self.base.with_name(self.unit+retry.SUFFIX).symlink_to(self.base)
        with self.assertRaisesRegex(ReconError, 'linked source retry'):
            self.derive()

    def test_helpers_can_require_a_class_and_a_c_library_declaration(self):
        raw = self.raw.replace(b'const int limit = 7;', b'extern Value* input;').replace(
            b'return i+limit;', b'return i+input->size()+strlen("ok");')
        original, *_ = auto_fragments.extract(self.path, raw, self.targets, preserve_lines=True)
        helpers, _, _, needed = retry._restore(self.plan, original, self.path, raw, {'read'})
        self.assertEqual(helpers, ['input', 'read'])
        self.assertEqual(needed, {'Value', 'strlen'})
