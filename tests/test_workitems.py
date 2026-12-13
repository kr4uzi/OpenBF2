"""Invented bytes and symbols exercise source-work grouping without models."""
import copy
import csv
import json
from unittest.mock import patch

from recon.config import Config, ReconError
from recon import workitems as wi
from recon import symbols
from support import RootCase, make_elf
import test_worker_config


class WorkItemTests(RootCase):
    fixture = test_worker_config.WorkerConfigTests.fixture

    def config(self):
        c = self.fixture()
        c.data['programs'] = {'a': dict(step=2), 'b': dict(step=1), 'c': dict(step=3)}
        return c

    def row(self, program, address, name, body=b'\xc3', **extra):
        return dict(program=program, address=address, size=len(body), body=body,
                    name=name, binding='global', unit='', **extra)

    def test_clones_shared_transitivity_and_representatives(self):
        c = self.config()
        rows = [self.row('a', 20, 'alias'), self.row('a', 10, 'shared'),
                self.row('b', 50, 'shared', b'\x90\xc3'), self.row('c', 80, 'alone', b'xyz')]
        output, report = wi.build(c, rows)
        self.assertEqual(report['work_items'], 2)
        group = output[:3]
        self.assertEqual({r['item_id'] for r in group}, {'item-000001'})
        self.assertEqual({r['kind'] for r in group}, {'clones+shared'})
        self.assertEqual({r['first_step'] for r in group}, {1})
        self.assertEqual({r['representative_address'] for r in group}, {'0xa'})
        self.assertEqual([r['clone_role'] for r in group], ['representative', 'member', ''])
        self.assertEqual(json.loads(group[0]['members_per_program']), {'a': 2, 'b': 1})
        self.assertEqual(group[0]['total_bytes'], 4)
        self.assertEqual(report['largest_clone_groups'][0]['hex'], 'c3')
        self.assertEqual(wi.build(c, list(reversed(rows))), (output, report))
        self.assertEqual(report['programs']['a']['members'], 1)
        self.assertEqual(report['programs']['a']['no_request_share'], .5)
        self.assertEqual(report['first_step_summary']['functions'], 1)
        self.assertEqual(report['first_step_summary']['bytes'], 2)

    def test_local_names_require_unique_equal_records_and_names_on_each_side(self):
        c = self.config()
        def local(program, address, unit, unique=True, body=b'a'):
            row = self.row(program, address, 'helper', body)
            row.update(binding='local', unit=unit, unit_unique=unique)
            return row
        for unit, unique, count in [('same.cpp', True, 1), ('other.cpp', True, 2), ('same.cpp', False, 2), ('', True, 2)]:
            with self.subTest(unit=unit, unique=unique):
                out, report = wi.build(c, [local('a', 1, 'same.cpp'), local('b', 2, unit, unique, b'b')])
                self.assertEqual(report['work_items'], count)
        # Two scopes sharing the same file/name in a program cannot name-join.
        rows = [local('a', 1, 'same.cpp'), local('a', 2, 'same.cpp', body=b'b'),
                local('b', 3, 'same.cpp', body=b'c')]
        self.assertEqual(wi.build(c, rows)[1]['work_items'], 3)
        # A local and a public name have different linkage.
        rows[2]['binding'] = 'global'
        self.assertEqual(wi.build(c, rows)[1]['work_items'], 3)

    def test_empty_symbols_no_clone_long_bodies_no_hex_and_size_tiers(self):
        c = self.config()
        rows = [self.row('a', 1, 'one', b''), self.row('a', 2, 'two', b''),
                self.row('a', 3, 'three', b'x'*129), self.row('a', 4, 'four', b'x'*129)]
        output, report = wi.build(c, rows)
        self.assertEqual(report['work_items'], 3)
        self.assertEqual(report['largest_clone_groups'][0]['hex'], '')
        self.assertEqual(output[2]['tier'], 'medium')
        self.assertEqual(report['programs']['a']['tiers']['medium']['members'], 1)

    def test_function_body_and_output_bounds(self):
        c = self.config()
        rows = [self.row('a', 1, 'f')]
        with patch.object(wi, 'MAX_FUNCTIONS', 0), self.assertRaisesRegex(ReconError, 'function limit'):
            wi.build(c, rows)
        with patch.object(wi, 'MAX_BODY_BYTES', 0), self.assertRaisesRegex(ReconError, 'body byte limit'):
            wi.build(c, rows)
        rows[0]['size'] = 2
        with self.assertRaisesRegex(ReconError, 'body size'):
            wi.build(c, rows)

    def original_config(self):
        c = self.fixture()
        (self.root/'original').write_bytes(make_elf())
        c.data['originals'] = {'fixture': str(self.root)}
        c.data['programs'] = {'a': dict(root='fixture', file='original', step=1)}
        return c

    def test_stage_generates_symbols_if_missing_and_repeatable_bounded_outputs(self):
        c = self.original_config()
        report = wi.workitems(c)
        before = [(self.root/p).read_bytes() for p in wi.OUTPUTS]
        self.assertEqual(report['functions'], 4)
        self.assertEqual(wi.workitems(c), report)
        self.assertEqual(before, [(self.root/p).read_bytes() for p in wi.OUTPUTS])
        with (self.root/wi.OUTPUTS[0]).open() as stream:
            self.assertEqual(len(list(csv.DictReader(stream))), 4)
        with patch.object(wi, 'MAX_OUTPUT_BYTES', 1), self.assertRaisesRegex(ReconError, 'output byte limit'):
            wi.workitems(c)
        with patch.object(wi, 'MAX_TABLE_BYTES', 1), self.assertRaisesRegex(ReconError, 'symbol table byte limit'):
            wi.workitems(c)
        path = self.root/'targets/a/symbols.csv'
        path.write_text(path.read_text().replace('0x00001000', '0x99999999'))
        with self.assertRaisesRegex(ReconError, 'range exceeds'):
            wi.workitems(c)

    def test_largest_twenty_and_deterministic_ties(self):
        c = self.config()
        rows = [self.row('a', i*10+j, f'f{i}_{j}', bytes([i])) for i in range(25) for j in range(2)]
        report = wi.build(c, rows)[1]
        self.assertEqual(len(report['largest_clone_groups']), 20)
        self.assertEqual(report['largest_clone_groups'][0]['address'], '0x0')

    def test_input_row_count_body_bytes_and_csv_shape_are_bounded(self):
        c = self.original_config()
        symbols.symbols(c)
        with patch.object(wi, 'MAX_FUNCTIONS', 1), self.assertRaisesRegex(ReconError, 'function limit'):
            wi.workitems(c)
        with patch.object(wi, 'MAX_BODY_BYTES', 1), self.assertRaisesRegex(ReconError, 'body byte limit'):
            wi.workitems(c)
        path = self.root/'targets/a/symbols.csv'
        data = path.read_text()
        path.write_text('bad,header\n')
        with self.assertRaisesRegex(ReconError, 'invalid symbol table header'):
            wi.workitems(c)
        path.write_text(data+'incomplete\n')
        with self.assertRaisesRegex(ReconError, 'invalid symbol table row'):
            wi.workitems(c)

    def test_workitem_stage_inputs_missing_output_and_cli_json(self):
        from recon.stages import registered
        c = self.original_config()
        stage = next(s for s in registered(c) if s.name == 'workitems')
        before = stage.inputs(c)
        self.assertFalse(stage.outputs_exist(c))
        stage.action(c)
        self.assertTrue(stage.outputs_exist(c))
        # The newly generated symbol table becomes an explicit input.
        after = stage.inputs(c)
        self.assertNotEqual(before, after)
        (self.root/'targets/work-items.md').unlink()
        self.assertFalse(stage.outputs_exist(c))
        (self.root/'recon.local.toml').write_text('[originals]\nfixture='+json.dumps(str(self.root))+'\n[programs.a]\nroot="fixture"\nfile="original"\nstep=1\n')
        # Reuse the production size tiers with stand-in enabled models.
        with patch('recon.__main__.Config', return_value=c):
            import contextlib, io
            from recon.__main__ import main
            with contextlib.redirect_stdout(io.StringIO()) as output:
                self.assertEqual(main(['--root', str(self.root), 'workitems', '--json']), 0)
        self.assertEqual(json.loads(output.getvalue())['functions'], 4)
