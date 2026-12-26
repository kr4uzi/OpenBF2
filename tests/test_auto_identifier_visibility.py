"""ID reads moved to a class keep their measured direct include."""
from hashlib import sha256
import json
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

import test_auto_ref_family as example
from recon import auto_owner_slice, auto_ref_family, auto_specialist


class IdentifierVisibility(unittest.TestCase):
    def setUp(self):
        self.path = 'src/Game/Impl/Example.cpp'
        self.header = 'src/Game/Example.h'
        self.registry = 'src/Core/Ids.h'
        self.include = '#include "../../Core/Ids.h"'
        self.carried = '#include "../Core/Ids.h"'
        self.cpp = ('// Source preamble\n#include "../Example.h"\n\n'+self.include+'\n'
                    +example._TEXT.split('\n', 1)[1]+'void trace() { BF_ASSERT(flag); /* line 20 */ }\n')
        self.original = '#ifndef EXAMPLE_H\n#define EXAMPLE_H\n#include "Base.h"\n'+example._HEADER+'#endif\n'
        self.files = {self.path: self.cpp.encode(), self.header: self.original.encode(),
                      self.registry: b'extern const unsigned int IID_Base;\n'}
        self.pins = {name: sha256(value).hexdigest() for name, value in self.files.items()}
        self.deps = {'/checkout/src/Game/Impl/../../Core/Ids.h':
                     dict(path='/checkout/'+self.registry, sha256=self.pins[self.registry])}
        self.owner = SimpleNamespace(path=self.path, clean=Mock(), rows={'3:22': dict(facts=[])},
                                     state=dict(files=self.pins), dependencies=self.deps)
        self.name = '_ZNK4dice3hfe7Example14queryInterfaceEj'
        self.answer = json.dumps(dict(body='{ if (iid == IID_Base) return const_cast<Example*>(this); return 0; }'))

    def specialist(self, *, cpp=None, declaration=None, answer=None):
        current = '{ return iid == IID_Base ? const_cast<Example*>(this) : 0; }'
        packet = dict(kind='provider', symbol='3:4', header=declaration or self.original, current=current)
        job = auto_specialist.Job(SimpleNamespace(state=self.owner.state), {}, self.header, packet, 1,
                                  (self.owner, self.name, cpp or self.cpp, []))
        return auto_specialist._validate(job, answer or self.answer)

    def test_move_rebases_include_and_preserves_every_source_line(self):
        edits = self.specialist()
        self.assertEqual(edits.keys(), {self.path, self.header})
        self.assertIn(self.carried+'\n#include "Base.h"', edits[self.header].decode())
        self.assertEqual(edits[self.path].count(b'\n'), self.cpp.count('\n'))
        self.assertEqual(edits[self.path].splitlines()[-1], self.cpp.splitlines()[-1].encode())
        self.assertNotIn(b'Example::queryInterface', edits[self.path])

    def test_comment_is_not_a_visible_include(self):
        before = '/*\n'+self.carried+'\n*/\n'+self.original
        after = self.specialist(declaration=before)[self.header].decode()
        self.assertIn(self.carried+'\n#include "Base.h"', after)

    def test_existing_include_or_identifier_declaration_is_unchanged(self):
        for prefix in (self.carried, 'extern const unsigned int IID_Base;'):
            with self.subTest(prefix=prefix):
                before = self.original.replace('#include "Base.h"', '#include "Base.h"\n'+prefix)
                after = self.specialist(declaration=before)[self.header].decode()
                self.assertEqual(after.count(self.carried), before.count(self.carried))

    def test_direct_include_and_exact_compiler_pin_are_required(self):
        for fragment in ('', '/*\n'+self.include+'\n*/'):
            with self.subTest(include=fragment):
                changed = self.specialist(cpp=self.cpp.replace(self.include, fragment))
                self.assertNotIn(self.carried, changed[self.header].decode())
        with self.assertRaisesRegex(ValueError, 'preprocessor'):
            self.specialist(cpp=self.cpp.replace(self.include, '#if 0\n'+self.include+'\n#endif'))
        with patch.dict(self.deps, {}, clear=True):
            self.assertNotIn(self.carried, self.specialist()[self.header].decode())
        with patch.dict(self.pins, {self.registry: 'b'*64}):
            self.assertNotIn(self.carried, self.specialist()[self.header].decode())
        with patch.dict(self.pins, {}, clear=True):
            self.assertNotIn(self.carried, self.specialist()[self.header].decode())

    def test_custom_answer_cannot_add_a_dependency_or_shift_diagnostics(self):
        invented = json.dumps(dict(body='{ return iid == IID_Unknown ? const_cast<Example*>(this) : 0; }'))
        self.assertNotIn(self.carried, self.specialist(answer=invented)[self.header].decode())
        with self.assertRaisesRegex(ValueError, 'diagnostic'):
            self.specialist(declaration=self.original+'void trace() { BF_ASSERT(flag); /* line 22 */ }\n')

    def test_reference_and_owner_proposals_use_the_same_checked_dependency(self):
        families = auto_ref_family._alternatives(example.binary(linked=True), example.binary(linked=False),
                                                 self.owner, self.files, self.header, self.cpp, set())
        edits = next(values for family, ids, values in families if family == 'queryInterface')
        self.assertIn(self.carried, edits[self.header].decode())
        report = dict(checks=[dict(check='functions', state='different', name=self.name,
                                   reason='symbol binding differs')],
                      weak_symbols=[dict(state='different', symbol=dict(table=3, index=4, name=self.name))])
        trial = auto_owner_slice.propose(self.owner, self.files, self.files, report, ['3:4'], preserve=True)
        self.assertEqual(edits[self.header], trial['changes'][self.header])
