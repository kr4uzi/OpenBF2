"""Only closed, replayable include hypotheses may replace a failed queue view."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest

from recon import auto, auto_discover, auto_include_retry as retry, auto_plan, type_inventory
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class Includes(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.cfg = SimpleNamespace(root=root)
        self.unit = '4:7'
        self.path = 'Scene/Read.cpp'
        self.code = 'src/'+self.path
        self.files = {
            self.path: (b'// original\n#include "Read.h"\n#include <sstream>\n#include "../Item.h"\n'
                        b'#include "Unused.h"\n#if PRIVATE\n#include "Private.h"\n#endif\n'),
            'Scene/Read.h': b'class Item;\n',
            'Item.h': b'#include "Base.h"\nclass Item : public Base {};\n',
            'Base.h': b'class Base {};\n',
            'Scene/Unused.h': b'// class Item {};\nstruct Unused {};\n',
            'Scene/Private.h': b'class Private {};\n'}
        self.values = {'src/Scene/Read.h': self.files['Scene/Read.h'],
                       self.code: b'#include "Read.h"\nvoid read(Item* x) { std::ostringstream s; x->get(); }\n'}
        self.plan = dict(version=3, units={self.unit: self.code}, fragments={'4:9': [2, 3]},
                         files={k: sha256(v).hexdigest() for k, v in self.values.items()},
                         reference=sha256(self.files[self.path]).hexdigest(), pilot=[], remainder=[],
                         profile=dict(program=auto_plan.PROGRAM, spec=dict(options=['-DDEDICATED=1'])))
        self.base = auto_plan.folder(auto_discover.owner_view(self.cfg, self.unit))
        atomic_json(self.base/'plan.json', self.plan)
        for path, data in self.values.items():
            atomic_bytes(self.base/'baseline'/path, data)
        self.reject()

    def reject(self, error='invalid use of undefined type Item', line=2):
        reason = f'queue build failed {self.unit} compiler exit 1\n/checkout/{self.code}:{line}: error: {error}'
        atomic_json(self.base/'blocked.json', dict(status='blocked', plan=digest(self.plan), reason=reason))

    def derive(self):
        return retry.retry(self.base, self.unit, self.plan, self.values, self.path,
                           self.files, type_inventory.graph(self.files), {}, {})

    def test_new_boundary_trial_can_restore_used_direct_includes_before_build(self):
        names, inputs = retry._recover(self.path, self.code, self.values, self.files,
                type_inventory.graph(self.files), {}, {}, self.plan['profile'], None)
        self.assertEqual(names, ['<sstream>', '"../Item.h"'])
        self.assertNotIn('src/Scene/Unused.h', inputs)
        self.assertNotIn('src/Scene/Private.h', inputs)

    def test_header_scan_is_private_to_the_bytes_and_filters_each_request(self):
        self.files['Item.h'] = b'class Item {}; void first(); void other(); // void hidden();\n'
        graph = type_inventory.graph(self.files)

        def direct(names=None):
            return {header: found for _, header, found in
                    retry._direct(self.path, self.files, graph, declarations=names)}

        self.assertEqual(direct()['Item.h'], {'Item'})
        first = direct({'first', 'hidden'})['Item.h']
        self.assertEqual(first, {'Item', 'first'})
        first.add('injected')
        self.assertEqual(direct({'other'})['Item.h'], {'Item', 'other'})
        self.files['Item.h'] = self.files['Item.h'].replace(b'Item', b'Next')
        self.assertEqual(direct({'first'})['Item.h'], {'Next', 'first'})
        graph['edges'][self.path].remove('Item.h')
        self.assertNotIn('Item.h', direct({'first'}))

    def test_literal_closure_and_shifted_lines_are_replayed_without_changing_parent(self):
        draft, values = self.derive()
        self.assertEqual(draft['include_retry']['added'], ['<sstream>', '"../Item.h"'])
        self.assertEqual(values.keys()-self.values.keys(), {'src/Base.h', 'src/Item.h'})
        self.assertEqual(values[self.code].splitlines()[3:], self.values[self.code].splitlines()[1:])
        self.assertEqual(draft['fragments']['4:9'], [4, 5])
        self.assertEqual(auto.read(self.base/'plan.json'), self.plan)
        view = auto_discover.owner_view(self.cfg, self.unit, draft)
        folder = auto_plan.folder(view)
        self.assertEqual(folder.name, self.unit+retry.SUFFIX)
        atomic_json(folder/'plan.json', draft)
        self.assertEqual(self.derive(), (draft, values))
        self.assertEqual(auto_plan.folder(auto_discover.owner_view(self.cfg, self.unit)), folder)
        (self.base/'pause').touch()
        self.assertTrue(auto.paused(view))
        self.reject('invalid use of incomplete type Item')
        with self.assertRaisesRegex(ReconError, 'changed include retry'):
            self.derive()

    def test_ignore_unrelated_errors_non_method_lines_and_nonliteral_or_conditional_headers(self):
        self.reject('syntax error')
        self.assertIsNone(self.derive())
        self.reject(line=1)
        self.assertIsNone(self.derive())
        for prefix in (b'#include SOME_MACRO\n', b'#if PRIVATE\n', b'void code();\n'):
            files = self.files | {self.path: prefix+self.files[self.path]}
            self.assertFalse(list(retry._direct(self.path, files, type_inventory.graph(files))))

    def test_ambiguous_types_and_unresolved_closures_are_never_imported(self):
        self.files['Scene/Unused.h'] = b'class Item {};\n'
        self.assertIsNone(self.derive())
        self.files['Scene/Unused.h'] = b'class Unused {};\n'
        self.files['Item.h'] += b'#include "Absent.h"\n'
        result = self.derive()
        self.assertTrue(not result or 'src/Item.h' not in result[1])

    def test_reject_changed_or_measured_inputs_and_symlinks(self):
        (self.base/'run.json').touch()
        with self.assertRaises(ReconError):
            self.derive()
        (self.base/'run.json').unlink()
        sibling = self.base.with_name(self.unit+retry.SUFFIX)
        sibling.symlink_to(self.base)
        with self.assertRaises(ReconError):
            self.derive()
        sibling.unlink()
        (self.base/'baseline'/self.code).write_bytes(b'changed')
        with self.assertRaises(ReconError):
            self.derive()
