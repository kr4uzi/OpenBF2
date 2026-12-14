"""Producer hints and data hypotheses never supply a match."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_coverage, auto_storage as storage
from recon.util import atomic_json, digest


def axes(*, last=64, alias=False, binding=0):
    p = Writer(2)
    data = b''.join(map(u32, [*range(8), last]))
    section = p.section('.data', data, flags=3, address=0x1000, align=4)
    p.symbol('Test.cpp', kind=4, binding=0, section=0xfff1)
    if alias:
        p.symbol('alias', 0x1004, 4, kind=1, section=section, binding=0)
    p.symbol(storage.AXES, 0x1000, len(data), binding=binding, kind=1, section=section)
    image = ELF(p.build())
    sym = image.symtab[-1]
    unit = dict(table=sym.table, index=1, name='Test.cpp')
    row = dict(name=storage.AXES, check='data', state='missing',
               symbol=dict(table=sym.table, index=sym.index, address=sym.value, name=sym.name))
    return image, unit, row


class LocalData(unittest.TestCase):
    def test_scope_contents_and_extent_are_all_required(self):
        image, unit, row = axes()
        self.assertTrue(storage.local_axes(image, unit, row))
        self.assertFalse(storage.local_axes(image, dict(unit, name='Other.cpp'), row))
        self.assertFalse(storage.local_axes(image, unit, dict(row, state='different')))
        for variant in [dict(last=63), dict(binding=1), dict(alias=True)]:
            self.assertFalse(storage.local_axes(*axes(**variant)))

    def test_installed_enum_and_program_must_be_pinned(self):
        image, unit, row = axes()
        files = {storage.INPUT: b'enum E { Yaw };'}
        report = dict(program_sha256=sha256(image.data).hexdigest(), unit=unit, checks=[row])
        path = 'src/Game/Subsystem/Test.cpp'
        self.assertEqual(storage.input_include(path), '#include "../../IO/Input/Input.h"')
        self.assertFalse(storage.input_dependency(path, files, image, report))
        with patch.object(storage, '_INPUT_SHA', sha256(files[storage.INPUT]).hexdigest()):
            self.assertTrue(storage.input_dependency(path, files, image, report))
            self.assertFalse(storage.input_dependency('src/Other.cpp', files, image, report))
            self.assertFalse(storage.input_dependency(path, files, image, dict(report, checks=[row, row])))

    def test_interface_needs_unchanged_pinned_inputs(self):
        files = {storage.LOGIC: b'#include <list>\nenum EventCategory : int;\n'
                               b'enum BeginRoundState : int {};\n',
                 'Game/IEventListener.h': b'enum EventCategory { One };'}
        pins = {k:sha256(v).hexdigest() for k,v in files.items()}
        with patch.object(storage, '_DEPENDENCIES', pins):
            data = storage.declarations(files, {})[storage.LOGIC]
            self.assertIn(b'#include "IEventListener.h"', data)
            self.assertIn(b'enum BeginRoundState {};', data)
            self.assertNotIn(b'enum EventCategory', data)
            self.assertEqual(storage.declarations(files, files), {})
            self.assertEqual(storage.declarations({storage.LOGIC: files[storage.LOGIC]}, {}), {})


class OwnerHints(unittest.TestCase):
    def setUp(self):
        folder = TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.config = SimpleNamespace(root=Path(folder.name).resolve())

    def test_only_missing_provider_hints_from_nonregressing_trials(self):
        folder = self.config.root/'state/owners/blocked'
        trial = dict(state='incomplete', exact=1, regressions=[], foreign_literals=[dict(owner='3:8')])
        summary = dict(status='blocked', total=1, source='src/Consumer.cpp', trials=[trial])
        atomic_json(folder/('a'*64+'.json'), summary)
        atomic_json(folder/('b'*64+'.json'), dict(summary, source='src/Bad.cpp',
                                                   trials=[dict(trial, regressions=['lost'])]))
        self.assertEqual(auto_coverage.providers(self.config), {'3:8': ['src/Consumer.cpp']})
        atomic_json(self.config.root/summary['source'], {})
        self.assertEqual(auto_coverage.providers(self.config), {})

    def test_replay_uses_current_slot_and_rechecks_saved_hashes(self):
        profile = dict(program='demo', program_sha256='a'*64)
        unit, sid = '3:7', '3:8'
        item = dict(unit=unit, symbol=sid)
        identity = dict(profile, **item)
        context = digest([identity, {}, {}])
        body = b'{ return value; }'
        key = sha256(body).hexdigest()
        report = dict(state='unverified', percentage=100,
                      diagnostics='uninitialised data: requires unit verification')
        folder = self.config.root/'state/comparisons'/context
        atomic_json(folder/'baseline.json', dict(identity=identity, inputs={}, baseline={}))
        atomic_json(folder/key/'comparison.json', report)
        (folder/key/'body').write_bytes(body)
        best = dict(report, candidate=key, context=context, report=digest(report))
        row = dict(status='parked', best=best, runs=[dict(evidence=[best])])
        plan = dict(profile=profile, description=dict(units={unit: dict(bodies={sid:'slot'})}))
        owner = SimpleNamespace(view=self.config, items={sid:item}, state=dict(finished={sid:row}),
                                rows={sid:dict(state='different')}, key=unit, plan=plan, path='src/Test.cpp')
        files = {owner.path:b'int other() { return 2; }\nint get()\n/* recon:slot */ { return 0; } /* end:slot */\n'}
        change, = storage.retries(owner, files)
        self.assertEqual(change['changes'][owner.path], files[owner.path].replace(b'{ return 0; }', body))
        (folder/key/'body').write_bytes(b'{ return 4; }')
        self.assertEqual(list(storage.retries(owner, files)), [])
        owner.rows[sid]['state'] = 'exact'
        self.assertEqual(storage.parked(owner), {})
