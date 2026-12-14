"""Advisory cross-image links using only synthetic linked images and listings."""
import json
import sqlite3
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.pe import PE
from recon import correspondence as links
from test_retail_dispatch import fixture as clock_image
from test_retail_event import windows_fixture
from test_retail_stream_interface import fixture
from test_retail_streams import windows
from test_retail_tables import shape


class Correspondence(unittest.TestCase):
    def setUp(self):
        self.ev, read = fixture()
        self.enterContext(patch.object(links.disasm, 'read_function', read))
        self.enterContext(patch.object(links.streams, 'SAMPLE', 'Probe'))
        self.enterContext(patch.object(links.streams, 'COHORT', ()))
        self.metadata = dict(program='test', sha256='abc')

    def observe(self, indexed=None, **options):
        pe, fixups = windows(**options)
        with patch.object(links.clock, 'highlow', return_value=fixups):
            matches = links._observe(self.ev, object(), pe, self.metadata, indexed)
        return {m['linux_slot']: m for m in matches.values()}

    def test_unique_stream_prefix_and_alias_ambiguity(self):
        observations = self.observe()
        self.assertEqual(set(observations), set(range(12)))
        linux = dict(unit='5:1')
        def link(slot):
            return links._link(linux, observations[slot], observations[slot])
        self.assertEqual(link(3)['confidence'], 'high')
        self.assertEqual(link(3)['editor']['rva'], 0x1000)
        self.assertEqual(link(1)['confidence'], 'medium')
        self.assertFalse(link(1)['ambiguity'])
        self.assertIn('projected', link(1)['basis'][-1])
        self.assertEqual(link(4)['confidence'], 'low')
        self.assertTrue(any('shared' in reason for reason in link(4)['ambiguity']))
        wrong = dict(observations[3], site=dict(observations[3]['site'], slot=4))
        self.assertIsNone(links._link(linux, observations[3], wrong))
        self.assertFalse(self.observe(duplicate=True))
        self.assertFalse(self.observe(second=98))

    def test_maximal_run_and_changed_index(self):
        table = dict(rva=100, slots=list(range(14)))
        self.assertEqual(links._prefixes([table])[1], (104, list(range(1, 13))))
        pe, fixups = windows(duplicate=True)
        tables = links.editor_index.tables(pe, fixups)
        for pin, runs in (('other', tables), ('abc', tables[:1])):
            with self.subTest(pin=pin), self.assertRaisesRegex(ValueError, 'stale'):
                self.observe(dict(sha256=pin, tables=runs), duplicate=True)

    def test_disagreeing_event_number_blocks_projection(self):
        proposal = dict(shape(), getter='getType')
        with (patch.object(links.events, 'COHORT', ()),
              patch.object(links.retail_interface, 'interface', return_value=proposal),
              patch.object(links.retail_interface, 'number', return_value=42)):
            for value in (42, 43):
                pe = windows_fixture(number=value)
                observed = list(links._events(self.ev, pe, links.clock.highlow(pe)))
                self.assertEqual(len(observed), int(value == 42))

    def test_clock_writer_is_an_interior_site_only(self):
        sites = {n: dict(symbol=f'5:{i}', name=n, call_offset=3) for i, n in enumerate(links.clock.METHODS)}
        pe = PE(clock_image())
        with patch.object(links.clock, '_linux', return_value=dict(sites=sites)):
            for editor in (True, False):
                rows = dict(links._clock(self.ev, None, pe, links.clock.highlow(pe), editor))
                self.assertEqual(set(rows), {'voteInProgress', 'timeRemaining'})
        row = dict(basis='clock', site=rows['timeRemaining'])
        hint = links._link(dict(unit='5:1'), row, row)
        self.assertEqual(hint['confidence'], 'medium')
        self.assertIn('unresolved', hint['basis'][-1])
        wrong = dict(row, site=dict(row['site'], dispatch_slot=7))
        self.assertIsNone(links._link(dict(unit='5:1'), row, wrong))

    def test_weak_emission_never_supplies_ownership(self):
        symbol = self.ev.program.function('_ZNK4dice3hfe2io5Probe14queryInterfaceEj')
        sid = links.key(symbol)
        proto = 'dice::hfe::io::Probe::queryInterface(unsigned int) const'
        rows = {sid: dict(binding='weak', emitted_index=4, unit_basis='bounded', unit_candidates='')}
        with patch.object(links.type_signatures, '_prototype', return_value=proto):
            result = links._linux(self.ev, None, rows, symbol.name)
        self.assertIsNone(result['unit'])
        self.assertEqual(result['emitted_unit'], f'{symbol.table}:4')

    def test_build_checks_linux_listing_and_requested_identity(self):
        symbol = self.ev.program.function('_ZNK4dice3hfe2io5Probe14queryInterfaceEj')
        sid = links.key(symbol)
        entry = dict(prototype='dice::hfe::io::Probe::queryInterface(unsigned int) const',
                     symbol_index=symbol.index, symbol_table=symbol.table,
                     name=symbol.name, size=symbol.size, address=symbol.value)

        def database(*args, **kwargs):
            db = sqlite3.connect(':memory:')
            db.execute('CREATE TABLE functions(name,address,metadata)')
            db.execute('INSERT INTO functions VALUES(?,?,?)', (symbol.name, symbol.value, json.dumps(entry)))
            return db

        pe, fixups = windows()
        def images(config, index):
            for name in ('editor', 'retail'):
                yield pe, dict(self.metadata, program=name), None

        with (patch.object(links.retail, '_original', return_value=(self.ev.program, 'linux')),
              patch.object(links.disasm, 'open_index', side_effect=database),
              patch.object(links.clock, 'highlow', return_value=fixups),
              patch.object(links, '_images', side_effect=images)):
            args = SimpleNamespace(), {}
            result = links.build(*args)
            self.assertEqual(set(result), {sid})
            self.assertEqual(result[sid][0]['linux']['prototype'], entry['prototype'])
            self.assertEqual(result, links.build(*args, [dict(symbol=sid, size=symbol.size)]))
            self.assertFalse(links.build(*args, [dict(symbol=sid, address=symbol.value+1)]))
            with self.assertRaisesRegex(ValueError, 'conflicting'):
                links.build(*args, [dict(symbol=sid), dict(symbol=sid, size=symbol.size+1)])
            entry['symbol_index'] += 1
            self.assertFalse(links.build(*args))
