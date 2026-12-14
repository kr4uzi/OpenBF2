"""Offline guards for fixed-setting, post-evaluation source diagnostics."""
from copy import deepcopy
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import prepare_abi as abi
import report_abi as report


class SourceStudyTests(unittest.TestCase):
    def setUp(self):
        def component(unit):
            source = abi.dice.BASE+'/dir/'+unit+'.cpp'
            return dict(version=1, program='example', program_sha256='elf', language='c++',
                        kit='kit', options=['-fno-pic'], macros=['DEDICATED=1'],
                        includes=[abi.dice.BASE], units={unit: source}, axes={},
                        pins={source: 'cpp', abi.dice.BASE+'/a.h': 'shared'},
                        probes=[dict(unit=unit, symbol='symbol'+unit)])
        self.first, self.last = component('a'), component('b')
        self.first['axes']['settings'] = [['-O2'], ['-O3']]

    def test_one_setting_preserves_cohorts_and_basenames(self):
        saved = deepcopy((self.first, self.last))
        doc, pins = abi.combine(self.first, self.last, 'cache/snapshot')
        self.assertEqual(doc['axes'], {})
        self.assertEqual(doc['options'], ['-fno-pic', '-O2'])
        self.assertEqual(doc['macros'], ['DEDICATED=1'])
        self.assertEqual(doc['units']['b'], 'cache/snapshot/dir/b.cpp')
        self.assertEqual(doc['probes'], self.first['probes']+self.last['probes'])
        self.assertEqual(len(pins), 3)
        self.assertEqual(saved, (self.first, self.last))

    def test_no_cross_study_drift(self):
        for changed in (dict(macros=[]), dict(program_sha256='other'), dict(axes={'x': [[]]}),
                        dict(units=self.first['units']), dict(probes=self.first['probes']),
                        dict(pins={abi.dice.BASE+'/a.h': 'changed'}), dict(pins={'other/a.h': 'shared'})):
            with self.subTest(changed=changed), self.assertRaises(ValueError):
                abi.combine(self.first, dict(self.last, **changed), 'cache/test')

    def test_build_requires_real_source_identity_and_pinned_dependencies(self):
        doc = self.first
        src = '/checkout/'+doc['units']['a']
        deps = {'/checkout/'+n: dict(path='/checkout/'+n, sha256=h) for n, h in doc['pins'].items()}
        identity = dict(compiler_sha256='driver')
        option = dict(options=['-O2'])
        row = dict(source=src, dependencies=deps, identity=dict(identity, options=option))
        report.verify_build(row, 'a', doc, identity, option)
        for change in (dict(failure='compile'), dict(source='other'), dict(identity={}),
                       dict(dependencies={}), dict(dependencies=deps | {src: dict(path=src, sha256='other')})):
            with self.subTest(change=change), self.assertRaises(ValueError):
                report.verify_build(dict(row, **change), 'a', doc, identity, option)

    def test_no_credit_for_equal_count_or_unverified_bytes(self):
        rows = {s: dict(address=i*10, unit='u', size=10) for i, s in enumerate('ab')}
        old = dict(a=dict(state='exact'), b=dict(state='different'))
        new = dict(a=dict(state='unverified', percentage=100), b=dict(state='exact'))
        result = report.delta(rows, old, new)
        self.assertEqual(result['total']['after'], dict(exact=1, exact_bytes=10))
        self.assertEqual(result['lost'], ['a'])
        self.assertEqual(result['gained'], ['b'])
        with self.assertRaises(ValueError):
            report.delta(rows, old, {'b': new['b']})
        rows['b']['address'] = 9
        with self.assertRaises(ValueError):
            report.delta(rows, old, new)

    def test_whole_unit_can_reject_new_table_match(self):
        before = dict(unit_state='incomplete', facts=['binding 33:1'], camera_table=['different'])
        after = dict(unit_state='incomplete', facts=['binding 33:2'], camera_table=['exact'])
        with patch.object(report, 'unit_facts', side_effect=[before, after]):
            row = report.changes(None, {'unit': None}, {'unit': None})['unit']
        self.assertEqual(row['camera_table']['after'], ['exact'])
        self.assertEqual(row['lost_facts'], ['binding 33:1'])

    def test_no_acceptance_of_incomplete_or_stale_evidence(self):
        inputs = dict(manifest=self.first)
        study = SimpleNamespace(fingerprint=report.digest(inputs), doc=self.first)
        study.folder = abi.ROOT
        with patch('pathlib.Path.read_bytes', return_value=report.dumps(inputs).encode()):
            for result in (None, dict(spec={}, status='blocked'),
                           dict(spec={}, status='measured', builds={}),
                           dict(spec={'options': ['-O3']}, status='measured')):
                with self.subTest(result=result), self.assertRaises(ValueError):
                    report.replay(study, inputs, result, {})

    def test_matrix_transform_stops_on_source_drift(self):
        with self.assertRaises(ValueError):
            abi.matrix_source_edits.apply({'Math/Mat3.cpp': 'm[0] = rhs.m[0] * lhs.m[0];'})

    def test_vector_declaration_guard(self):
        with self.assertRaises(ValueError):
            abi.vector_source_edits.apply({'Math/Vec3.h': 'struct Vec3 {};'})

    def test_camera_rejects_partial_surface(self):
        text = ('    // ICameraObject, the part\n    virtual int getPcoId();\n'
                '    virtual void init();\n    // Camera virtual surface.\n'
                '    // the per-mode transformation family\n')
        with self.assertRaises(ValueError):
            abi.geometry_source_edits.camera(text)
