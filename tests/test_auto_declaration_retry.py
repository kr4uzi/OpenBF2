"""A declaration replay needs a failed source, a direct provider and measured header bytes."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_declaration_retry as replay, auto_discover, auto_plan, type_inventory
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


class Declarations(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.cfg = SimpleNamespace(root=self.root)
        self.unit = '4:5'
        self.path = 'Scene/File.cpp'
        self.code = 'src/'+self.path
        self.header = 'src/Scene/File.h'
        self.api = 'Game/IGame.h'
        self.base = self.root/'state/auto-pool/units'/self.unit
        self.sibling = self.base.with_name(self.unit+replay.SUFFIX)
        self.files = {
            self.path: b'#include "File.h"\n#include "../Game/IGame.h"\n#include "../Other.h"\n',
            self.api: b'#include "../Base.h"\nclass IGame {};\nextern IGame* game;\n',
            'Other.h': b'class Other {};\n', 'Base.h': b'class Base {};\n',
            'Scene/File.h': b'#ifndef FILE_H\n#define FILE_H\n\nclass File {};\n#endif\n'}
        self.values = {self.code: (b'#include "File.h"\nvoid run() /* recon:slot_4_9 */ {\n'
                                   b'    game->run();\n    BF_ASSERT(true);\n} /* end:slot_4_9 */\n'),
                       self.header: self.files['Scene/File.h']}
        self.plan = dict(version=3, units={self.unit: self.code}, fragments={'4:9': [2, 6]},
                         files=replay._hashes(self.values), reference=sha256(self.files[self.path]).hexdigest(),
                         pilot=[], remainder=[], profile=dict(program=auto_plan.PROGRAM,
                                                              spec=dict(options=['-DDEDICATED=1'])))
        self.symbol = SimpleNamespace(name='_ZN4dice3hfe4gameE', kind=1, binding=1, visibility=0,
                                      size=4, value=100, section=1)
        self.image = SimpleNamespace(symtab=[self.symbol], sections=[None, None],
                                     section=lambda i: SimpleNamespace(flags=3))
        self.evidence = replay.Evidence(self.cfg, self.image)
        self.evidence.pins = set()
        for name in (self.api, 'Base.h', 'Other.h'):
            atomic_bytes(self.root/'src'/name, self.files[name])
            self.evidence.pins.add((name, sha256(self.files[name]).hexdigest()))
        self.reject()

    def reject(self, line=3, reason="error: \x60\n game' undeclared (first use this function)"):
        for path, data in self.values.items():
            atomic_bytes(self.base/'baseline'/path, data)
        atomic_json(self.base/'plan.json', self.plan)
        message = f'queue build failed {self.unit} compiler exit 1\n/checkout/{self.code}:{line}: '+reason
        atomic_json(self.base/'blocked.json', dict(plan=digest(self.plan), status='blocked', reason=message))

    def derive(self):
        return replay.retry(self.evidence, self.base, self.unit, self.plan, self.values,
                            self.path, self.files, type_inventory.graph(self.files))

    def enroll(self):
        plan, values = self.derive()
        for name, data in values.items():
            atomic_bytes(self.sibling/'baseline'/name, data)
        atomic_json(self.sibling/'plan.json', plan)
        return plan, values

    def test_only_required_header_closure_and_no_line_movement(self):
        draft, values = self.derive()
        self.assertEqual(values.keys()-self.values.keys(), {'src/Base.h', 'src/'+self.api})
        self.assertEqual(values[self.code], self.values[self.code])
        self.assertEqual(values[self.header].splitlines()[2], b'#include "../Game/IGame.h"')
        self.assertEqual(values[self.header].count(b'\n'), self.values[self.header].count(b'\n'))
        self.assertEqual(draft['fragments'], self.plan['fragments'])
        self.assertEqual(draft['declaration_retry']['providers'], [self.api])
        self.assertEqual(auto.read(self.base/'plan.json'), self.plan)
        self.assertEqual(auto_plan.folder(auto_discover.owner_view(self.cfg, self.unit, draft)), self.sibling)

    def test_frozen_bytes_survive_a_later_accepted_extension_but_require_original_evidence(self):
        proposal = self.enroll()
        atomic_bytes(self.root/'src'/self.api, b'new declarations')
        del self.evidence.installed
        self.assertEqual(self.derive(), proposal)
        self.evidence.pins.clear()
        with self.assertRaisesRegex(ReconError, 'unknown declaration provider'):
            self.derive()

    def test_failure_after_an_include_retry_preserves_both_queues_and_pause(self):
        first = self.base
        self.base = first.with_name(self.unit+'-includes')
        self.plan['include_retry'] = {'plan': 'original'}
        self.reject()
        draft, inputs = self.enroll()
        self.assertNotIn('include_retry', draft)
        self.assertEqual(draft['declaration_retry']['parent'], self.base.name)
        view = auto_discover.owner_view(self.cfg, self.unit)
        self.assertEqual(auto_plan.folder(view), self.sibling)
        for parent in first, self.base, self.sibling:
            (parent/'pause').touch()
            self.assertTrue(auto.paused(view))
            (parent/'pause').unlink()
        self.reject(reason="error: \x60game' was not declared")
        with self.assertRaisesRegex(ReconError, 'changed declaration enrollment'):
            self.derive()

    def test_requires_direct_provider_and_a_unique_original_object(self):
        self.image.symtab.append(self.symbol)
        self.assertIsNone(self.derive())
        self.image.symtab.pop()
        self.symbol.size = 8
        self.assertIsNone(self.derive())
        self.symbol.size = 4
        self.files[self.path] = b'#if PRIVATE\n'+self.files[self.path]+b'#endif\n'
        self.plan['reference'] = sha256(self.files[self.path]).hexdigest()
        self.reject()
        self.assertIsNone(self.derive())

    def test_ignores_diagnostics_outside_fragment_and_unrelated_uses(self):
        for line in (1, 4, 17):
            self.reject(line)
            self.assertIsNone(self.derive())
        self.reject(reason="warning: \x60game' undeclared")
        self.assertIsNone(self.derive())

    def test_orphaned_inputs_never_modify_checked_plans(self):
        (self.base/'run.json').touch()
        with self.assertRaisesRegex(ReconError, 'changed failed'):
            self.derive()
        (self.base/'run.json').unlink()
        self.sibling.symlink_to(self.base)
        with self.assertRaisesRegex(ReconError, 'linked declaration'):
            self.derive()
        self.sibling.unlink()
        self.enroll()
        (self.sibling/'baseline'/self.code).write_bytes(b'different')
        with self.assertRaisesRegex(ReconError, 'changed declaration baseline'):
            self.derive()

    def test_missing_dependency_hash_rejects_replay(self):
        self.evidence.pins = {(self.api, sha256(self.files[self.api]).hexdigest())}
        self.assertIsNone(self.derive())

    def test_linked_constant_required_for_the_registry(self):
        ids = b'#ifndef IDS_H\n#define IDS_H\nnamespace dice { namespace hfe {\nconst unsigned int IID_IGameServer = 120001;\n} }\n#endif\n'
        files = {self.path: b'#include "../Core/Ids.h"\n', 'Core/Ids.h': ids}
        def candidates():
            return list(self.evidence.providers({'IID_IGameServer'}, self.path, files, type_inventory.graph(files),
                                                {'Core/Ids.h': ids}))
        with patch.object(replay.auto_id_linkage, '_declarations', return_value={}) as linked:
            self.assertFalse(candidates())
            self.assertIn((('dice', 'hfe'), 'IID_IGameServer'), linked.call_args.args[1])
            linked.return_value = {1: 'linked'}
            self.assertEqual(candidates(), [('"../Core/Ids.h"', 'Core/Ids.h')])

    def test_fill_spare_source_lines_before_using_the_owner_header(self):
        self.values[self.code] = self.values[self.code].replace(b'\nvoid', b'\n\nvoid')
        self.plan['files'] = replay._hashes(self.values)
        self.plan['fragments']['4:9'] = [3, 7]
        self.reject(4)
        draft, values = self.derive()
        self.assertEqual(draft['fragments'], self.plan['fragments'])
        self.assertEqual(values[self.code].splitlines()[2:], self.values[self.code].splitlines()[2:])
        self.assertEqual(values[self.code].splitlines()[1], b'#include "../Game/IGame.h"')
        self.assertEqual(values[self.header], self.values[self.header])

    def test_missing_blank_lines_and_shadowing_private_declarations_exclude_a_trial(self):
        self.values[self.header] = b'class File {};\n'
        self.plan['files'] = replay._hashes(self.values)
        self.reject()
        self.assertIsNone(self.derive())
        self.values[self.header] = self.files['Scene/File.h']
        self.values['src/'+self.api] = b'class IGame;\n'
        self.plan['files'] = replay._hashes(self.values)
        self.reject()
        self.assertIsNone(self.derive())

    def test_do_not_extend_private_dependencies_with_unrelated_installed_headers(self):
        self.values['src/Base.h'] = b'// frozen dependency\n'
        self.plan['files'] = replay._hashes(self.values)
        self.reject()
        proposal = self.enroll()
        self.assertEqual(proposal[1]['src/Base.h'], self.values['src/Base.h'])
        self.assertEqual(self.derive(), proposal)

    def split(self, raw, *, room=True):
        source = 'Other/Group/Methods.cpp'
        self.files[source] = raw
        self.plan['split_source'] = dict(path=source, sha256=sha256(raw).hexdigest())
        if room:
            self.values[self.code] = self.values[self.code].replace(b'\nvoid', b'\n\nvoid')
            self.plan['fragments']['4:9'] = [3, 7]
        self.plan['files'] = replay._hashes(self.values)
        self.reject(4 if room else 3)
        return source

    def test_split_rebases_only_direct_pinned_providers_and_preserves_markers(self):
        source = self.split(b'#include "../../Game/IGame.h"\n')
        draft, values = self.enroll()
        self.assertIn(b'#include "Game/IGame.h"\n', values[self.code])
        self.assertNotIn(b'../../Game/IGame.h', values[self.code])
        self.assertEqual(self.values[self.header], values[self.header])
        self.assertEqual(self.values[self.code].splitlines()[2:], values[self.code].splitlines()[2:])
        self.assertEqual(self.plan['fragments'], draft['fragments'])
        self.assertEqual(draft['split_source'], self.plan['split_source'])
        self.assertEqual(self.derive(), (draft, values))
        self.files[source] += b'// changed\n'
        with self.assertRaisesRegex(ReconError, 'changed split declaration inputs'):
            self.derive()

    def test_split_cannot_borrow_the_principal_source_preamble(self):
        self.split(b'#include "../../Other.h"\n')
        self.assertIsNone(self.derive())

    def test_split_cast_diagnostic_requires_matching_enum_in_both_pinned_headers(self):
        self.values[self.code] = self.values[self.code].replace(b'game->run()', b'static_cast<Team>(1)')
        self.files[self.api] = b'enum Team : int;\n'
        data = b'enum Team {};\n'
        atomic_bytes(self.root/'src'/self.api, data)
        self.evidence.pins.add((self.api, sha256(data).hexdigest()))
        self.split(b'#include "../../Game/IGame.h"\n')
        self.reject(4, reason="error: syntax error before \x60>' token")
        self.assertEqual(self.derive()[0]['declaration_retry']['providers'], [self.api])
        self.files[self.api] = b'enum TeamOther : int;\n'
        self.assertIsNone(self.derive())

    def test_split_skips_exhausted_source_preamble(self):
        self.split(b'#include "../../Game/IGame.h"\n', room=False)
        self.assertIsNone(self.derive())

    def test_split_refuses_shadowed_include(self):
        self.values['src/Scene/Game/IGame.h'] = b'// another provider\n'
        self.split(b'#include "../../Game/IGame.h"\n')
        self.assertIsNone(self.derive())

    def test_split_object_manager_needs_unique_original_data_and_direct_reference(self):
        manager = 'Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h'
        raw = b'extern ObjectTemplateManager* objectTemplateManager;\n'
        files = {self.path: b'#include "Object/ObjectTypes/Base/ObjectTemplateManager.h"\n', manager: raw}
        self.symbol.name = '_ZN4dice3hfe5world21objectTemplateManagerE'
        args = {'objectTemplateManager'}, self.path, files, type_inventory.graph(files), {manager: raw}
        self.assertFalse(list(self.evidence.providers(*args)))
        self.assertEqual(list(self.evidence.providers(*args, split=True)),
                         [('"Object/ObjectTypes/Base/ObjectTemplateManager.h"', manager)])
        self.image.symtab.append(self.symbol)
        self.assertFalse(list(self.evidence.providers(*args, split=True)))
