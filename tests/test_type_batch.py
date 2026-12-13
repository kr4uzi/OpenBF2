"""Mechanical header trials with local fixtures and a stubbed build boundary."""
from copy import deepcopy
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch

from recon import type_batch as batch, type_catalog as catalog
from recon.__main__ import parser
from recon.config import ReconError
from recon.util import atomic_json, digest


def target(name='C'):
    return {'class': name, 'unit': '2:1', 'imports': [], 'variants': ['converted', 'order']}


class CatalogTests(unittest.TestCase):
    def test_unsupported_and_duplicate_rows_stay_in_queue(self):
        files = {'a.h': b'#include "b.h"\nstruct C {}; struct D {};',
                 'b.h': b'#include HEADER\nstruct C {};', 'bad.h': b'\xff'}
        tables = {n: dict(name='_ZTV1'+n, symbol=str(i)) for i, n in enumerate('CDE')}
        with patch.object(catalog, 'TypeEvidence'), patch.object(catalog, 'linked', return_value=(
                tables, {'bad': 'unknown type'})):
            result = catalog.index('rev', files, 'game', NS(data=b'image'))
        self.assertEqual(set(result.classes), {'D'})
        self.assertNotIn('header', tables['C'])
        self.assertEqual(tables['D']['header'], 'a.h')
        summary = result.record['summary']
        self.assertEqual((summary['parsed'], summary['unique_pairs'], summary['include_edges']), (2, 1, 1))
        self.assertLessEqual({'duplicate', 'unsupported table', 'include', 'no declaration', 'header'},
                             set(summary['queue']))

    def test_base_identity_check(self):
        table = dict(type='x', hierarchy={'x': dict(name='_ZTI1D', bases=[])}, groups=[], table='1:2')
        reader = NS(objects={'_ZTV1C': object()}, describe=lambda name: table)
        tables, issues = catalog.linked(reader)
        self.assertFalse(tables)
        self.assertIn('identity differs', issues['_ZTV1C'])


class BatchTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name).resolve()
        self.config = NS(root=self.root, path=lambda name: self.root/name)
        self.plan = dict(version=1, revision='rev', snapshot={}, targets=[target()])
        self.folder = self.root/'state/types/batches/test'
        self.context = NS(config=self.config, plan=self.plan, inputs={}, folder=self.folder, search=NS(),
                          suffix='batches/test')

    def test_strict_bounds_and_plan(self):
        args = parser().parse_args(['types', 'batch', 'p', '--limit', '2'])
        self.assertFalse(args.retry_blocked)
        batch.validate(self.plan, 'rev', args.limit)
        for limit in [False, 0, -1, 65]:
            with self.assertRaises(ValueError):
                batch.validate(self.plan, 'rev', limit)
        for extra in [dict(revision='elsewhere'), dict(targets=[]), dict(version=True),
                      dict(targets=[target(), target()]), dict(unknown=True)]:
            with self.assertRaises((ValueError, ReconError)):
                batch.validate(dict(self.plan, **extra), 'rev', 1)
        for extra in [dict(variants=['guess']), dict(variants=['order', 'order']), dict(imports=['x', 'x'])]:
            with self.assertRaises(ValueError):
                batch.validate(dict(self.plan, targets=[dict(target(), **extra)]), 'rev', 1)

    def test_only_related_pinned_clean_headers_can_be_imported(self):
        from recon.type_inventory import graph
        files = {'c.h': b'#include "b.h"\nstruct C {};', 'b.h': b'enum B : int { A };',
                 'other.h': b'// unrelated', 'x.h': b'// unused'}
        analyses, classes, _ = catalog.declarations(files)
        record = dict(tables={'C': dict(name='_ZTV1C', symbol='2:3', header='c.h')}, graph=graph(files))
        self.context.catalog = NS(analyses=analyses, record=record, classes={'C': classes['C'][0]})
        self.context.doc = dict(units={'2:1': 'snap/c.cpp'}, program='game', program_sha256='abc')
        self.context.prefix = 'snap/'
        sources = self.context.sources = {p: 'kept' for p in files}
        evidence = dict(original='abc', table=dict(table='2:3', hierarchy={}))
        with patch.object(batch.types, 'inspect', return_value=evidence), patch.object(
                batch.type_reconcile, 'compare', return_value={}):
            for name in ['other.h', '../c.h', 'c.h']:
                with self.assertRaisesRegex(ValueError, 'dependencies'):
                    batch.prepare(self.context, dict(target(), imports=[name]))
            case = batch.prepare(self.context, dict(target(), imports=['b.h']))
            self.assertEqual(case.converted['other.h'], 'kept')
            self.assertNotIn(': int', case.converted['b.h'])
            self.assertTrue(all(s == 'kept' for s in sources.values()))
            del sources['b.h']
            with self.assertRaisesRegex(ValueError, 'missing pinned'):
                batch.prepare(self.context, dict(target(), imports=['b.h']))
            analyses['c.h']['issues'].append('unknown macro')
            with self.assertRaisesRegex(ValueError, 'unknown macro'):
                batch.prepare(self.context, target())

    def test_diagnostic_does_not_convert_hints_to_proof(self):
        layout = dict(minimum_size=20, allocations=[dict(size=24)])
        case = NS(item=NS(evidence=dict(layout=layout)), declaration=dict(fields=[dict(name='f', offset=8)]),
                  record=dict(reconciliation=dict(fields=[dict(field='f', offset=8, agrees=True)])))
        probe = dict(size=16, offsets=dict(f=12))
        result = batch.layout_report(case, probe)
        self.assertEqual(len(result['conflicts']), 3)
        self.assertFalse(result['fields'][0]['agrees'])
        layout['allocations'] = []
        result = batch.layout_report(case, dict(size=32, offsets={'f': 8}))
        self.assertEqual(result['conflicts'], [])
        self.assertEqual(result['minimum'], 20)
        self.assertEqual(result['allocations'], [])

    def test_reuse_and_retry_do_not_starve_independent_trials(self):
        self.plan['targets'].insert(0, target('Missing'))

        def prepare(context, entry):
            if entry['class'] == 'Missing':
                raise ValueError('no class')
            return NS(item=NS(), record={'owner': entry['class']}, converted={}, declaration={})

        ledger = {'fake': 'opaque payload'}
        key = digest(ledger)
        path = 'state/types/ledger/'+key+'.json'
        atomic_json(self.root/path, ledger)
        success = dict(status='measured', ledger=path, ledger_sha256=key, review=[])
        with patch.object(batch, 'prepare', side_effect=prepare), patch.object(
                batch, 'diagnostic', return_value={}), patch.object(
                batch, 'compare', side_effect=[ValueError('compile failed'), success.copy(), success.copy()]) as run:
            first = batch.execute(self.context, 1, False)
            self.assertEqual((first['new'], first['pending'], first['blocked']), (1, 1, 3))
            second = batch.execute(self.context, 1, False)
            self.assertEqual((second['new'], second['reused'], second['measured']), (1, 1, 1))
            third = batch.execute(self.context, 2, False)
            self.assertEqual((third['new'], third['reused']), (0, 2))
            self.assertEqual(run.call_count, 2)
            last = batch.execute(self.context, 1, True)
            self.assertEqual((last['new'], last['reused'], last['measured']), (1, 1, 2))
            self.assertEqual(len(json.loads((self.folder/'queue.json').read_text())), 2)
            self.assertFalse((self.root/'src').exists())
            atomic_json(self.root/path, {})
            with self.assertRaisesRegex(ValueError, 'changed trial ledger'):
                batch.execute(self.context, 1, False)

    def test_failed_diagnostic_can_be_retried_without_hiding_other_results(self):
        prepared = NS(item=NS(), record={'owner': 'C'}, converted={}, declaration={})
        ledger = {'properties': {}}
        key = digest(ledger)
        path = 'state/types/ledger/'+key+'.json'
        atomic_json(self.root/path, ledger)
        success = dict(status='measured', ledger=path, ledger_sha256=key, review=[])
        with patch.object(batch, 'prepare', return_value=prepared), patch.object(
                batch, 'diagnostic', side_effect=[{'error': 'failed'}, {}, {}]), patch.object(
                batch, 'compare', side_effect=[success.copy() for _ in range(4)]) as run:
            batch.execute(self.context, 2, False)
            again = batch.execute(self.context, 1, True)
            self.assertEqual((again['new'], again['reused'], again['measured']), (1, 1, 2))
            final = batch.execute(self.context, 1, True)
            self.assertEqual((final['new'], final['reused']), (1, 1))
            self.assertEqual(run.call_count, 4)

    def test_shortlist_excludes_regressions_and_preserves_ties(self):
        row = dict(owner='C', table_supported=True, supported_fields=2, supported_methods=1,
                   supported_thunks=1, after=dict(exact=3), lost=[], lost_facts={}, failures=['open_types'])
        cases = [dict(row, variant='converted'), dict(row, variant='order', supported_methods=3),
                 dict(row, variant='inline', supported_methods=3),
                 dict(row, variant='lost', supported_methods=4, lost=['2:2']),
                 dict(row, variant='bad', supported_methods=6, lost_facts={'9': ['changed']}),
                 dict(row, variant='other', supported_methods=8, failures=['missing owner dependency c.h']),
                 dict(row, variant='none', table_supported=False, supported_methods=9)]
        self.assertEqual(batch.shortlist(cases), {'C': ['order', 'inline']})

    def test_corrupted_result_and_artifact_are_rejected(self):
        path = self.folder/'a.cpp'
        path.parent.mkdir(parents=True)
        path.write_text('abc')
        batch.save(self.folder, dict(status='blocked', review=['compile failed']))
        path.write_text('def')
        with self.assertRaisesRegex(ValueError, 'changed trial artifact'):
            batch.load(self.config, self.folder)
        atomic_json(self.folder/'result.json', dict(row={}, files={}))
        with self.assertRaisesRegex(ValueError, 'changed trial record'):
            batch.load(self.config, self.folder)

    def test_memoized_unit_judgment_respects_unit_bytes_and_class(self):
        observe = batch.observe_once()
        evidence = dict(table=dict(name='_ZTV1C', hierarchy={'c': dict(name='_ZTI1C')}))
        facts = dict(facts={'same': True}, types={'_ZTV1C': [], '_ZTS1C': [], '_ZTV1D': []})
        with patch.object(batch.type_check, 'facts', return_value=deepcopy(facts)) as assess:
            a = observe(None, NS(data=b'obj'), '2:1', evidence)
            evidence['table']['name'] = '_ZTV1D'
            b = observe(None, NS(data=b'obj'), '2:1', evidence)
            self.assertEqual(set(a['types']), {'_ZTV1C', '_ZTS1C'})
            self.assertEqual(set(b['types']), {'_ZTV1D', '_ZTS1C'})
            self.assertEqual(a['facts'], b['facts'])
            observe(None, NS(data=b'obj'), '2:2', evidence)
            observe(None, NS(data=b'changed'), '2:1', evidence)
            self.assertEqual(assess.call_count, 3)
