"""Weak emission evidence never establishes a source owner on its own."""
from hashlib import sha256
import json
import sqlite3
import unittest
from unittest.mock import patch

from match import ELF
from match.layout import derive
from match_fixtures import Writer
from recon import auto_plan, auto_weak_slots, disasm
from recon.config import ReconError


class WeakInventoryTests(unittest.TestCase):
    def setUp(self):
        program = Writer(2)
        program.section('.text', bytes(4), address=0x180, flags=6)
        program.symbol('Thing.cpp', binding=0, kind=4, section=0xfff1)
        program.symbol('left', 0x180, 1, binding=0)
        program.symbol('right', 0x182, 1, binding=0)
        program.symbol('_ZN5Thing4sizeEv', 0x181, 1, binding=2)
        self.program = program
        self.row = derive(ELF(program.build()))[0][1]
        self.units = {'3:1': 'World/Thing.cpp'}
        self.refs = {(0x181, 'Thing::size()'): {'Code/BF2/World/Thing.cpp'}}

    def inventory(self, *, coverage=1, failure='', override=None, profile_sha=None):
        image = ELF(self.program.build())
        profile = dict(program=auto_plan.PROGRAM, program_sha256=profile_sha or sha256(image.data).hexdigest())
        db = sqlite3.connect(':memory:')
        self.addCleanup(db.close)
        db.execute('CREATE TABLE functions(id TEXT PRIMARY KEY, name, address, metadata, coverage, failure)')
        metadata = dict(self.row, alias='false', emitted_index='1', prototype='Thing::size()')
        metadata.update(override or {})
        db.execute('INSERT INTO functions VALUES (?,?,?,?,?,?)',
                   (disasm.function_id(auto_plan.PROGRAM, self.row), self.row['name'], self.row['address'],
                    json.dumps(metadata), coverage, failure))
        with patch.object(disasm, 'open_index', return_value=db):
            return auto_weak_slots.candidates(None, image, profile, self.units, self.refs)

    def test_unique_checked_emission_site(self):
        self.assertEqual(self.inventory(), {'3:1': {'3:4': dict(
            unit='3:1', symbol='3:4', prototype='Thing::size()', address=0x181, size=1)}})
        self.assertEqual(self.inventory(coverage=0), {})
        self.assertEqual(self.inventory(failure='truncated'), {})
        with self.assertRaises(ReconError):
            self.inventory(profile_sha='0'*64)

    def test_reject_changed_listing_and_reference(self):
        for field, value in (('alias', 'true'), ('emitted_in', 'Other.cpp'), ('emitted_index', '9'),
                             ('binding', 'global'), ('size', 2), ('symbol_index', 2),
                             ('address', 0x180), ('unit_candidates', '[]'), ('prototype', 'other()')):
            with self.subTest(field=field):
                self.assertEqual(self.inventory(override={field: value}), {})
        self.refs[0x181, 'Thing::size()'].add('Code/BF2/Other/Thing.cpp')
        self.assertEqual(self.inventory(), {})

    def test_reject_wrong_owner_and_alias_in_original(self):
        self.units = {'3:2': 'World/Thing.cpp'}
        self.assertEqual(self.inventory(), {})
        self.units = {'3:1': 'World/Thing.cpp'}
        self.program.symbol('second', 0x181, 1, binding=2)
        self.assertEqual(self.inventory(), {})

    def test_decline_non_executable_section(self):
        self.program.sections[1]['flags'] = 2
        self.assertEqual(self.inventory(), {})

    def test_ambiguous_original_cannot_be_resolved_by_index(self):
        self.program.symbols[3] = ('Other.cpp', 0, 0, 0, 4, 0xfff1)
        self.assertEqual(self.inventory(), {})
