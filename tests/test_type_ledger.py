"""Evidence that holds for one object never certifies a whole declaration."""
import json
from pathlib import Path
from types import SimpleNamespace
import tempfile
import unittest

from recon import type_ledger
from recon.util import file_hash
from test_type_stage import evidence, unit


class LedgerTests(unittest.TestCase):
    def setUp(self):
        self.evidence = e = evidence()
        e.update(program='test', original='original')
        e['table']['hierarchy']['b']['bases'] = []
        e['table']['groups'][0].update(address_point=40, types=['c'])
        e['layout']['ambiguities'] = []
        self.unit = unit()
        self.interface = dict(fields=[dict(offset=4, name='m_ref', type='int')], slots=[])
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()

    def test_data_and_body_are_separate_from_source_hints(self):
        props = type_ledger.properties(self.evidence, self.interface, self.unit)
        self.assertTrue(props['bases'][0]['corroborated'])
        self.assertTrue(props['fields'][0]['corroborated'])
        self.assertEqual(props['fields'][0]['hint']['name'], 'm_ref')
        self.assertTrue(props['groups'][0]['slots'][0]['target_supported'])
        self.assertTrue(props['table_supported'])
        self.assertEqual(props['size']['compiled_size'], 12)
        del self.unit['types']['_ZTS1B']
        self.unit['functions']['2:3']['pending'] = 'open'
        props = type_ledger.properties(self.evidence, {}, self.unit)
        self.assertFalse(props['bases'][0]['corroborated'])
        self.assertFalse(props['fields'][0]['corroborated'])
        self.assertFalse(props['groups'][0]['slots'][0]['target_supported'])
        self.assertIsNone(props['size']['compiled_size'])

    def test_a_supported_adjustment_does_not_establish_the_target(self):
        table = self.evidence['table']
        name = next(iter(self.evidence['signatures']))
        thunk = dict(name='thunk', symbol='2:5', target_name=name, this_adjustment=-16)
        table['groups'].append(dict(slots=[dict(index=0, targets=[thunk])], types=[],
                                    subobject_offset=16, address_point=100))
        self.evidence['layout']['thunks'] = [dict(symbol='2:5', target='2:3')]
        self.unit['binding_conflicts'].append('f3')
        row = type_ledger.properties(self.evidence, {}, self.unit)['groups'][1]['slots'][0]
        self.assertTrue(row['thunk_supported'])
        self.assertFalse(row['target_supported'])

    def test_independent_setter_and_reader_without_constructor(self):
        access = self.evidence['layout']['fields'][0]['evidence']
        access[0] = dict(access='write', symbol='2:5', setter='setRef')
        self.assertTrue(type_ledger.properties(self.evidence, {}, self.unit)['fields'][0]['corroborated'])
        access[0]['symbol'] = '2:3'
        self.assertFalse(type_ledger.properties(self.evidence, {}, self.unit)['fields'][0]['corroborated'])

    def test_content_addressed_history_rejects_tampering_and_missing_consumers(self):
        item = SimpleNamespace(config=SimpleNamespace(root=self.root), prefix='in/',
                               plan=dict(unit='2:7', header='C.h'), doc=dict(units={'2:7': 'in/C.cpp'}),
                               interface=self.interface, evidence=self.evidence)
        search = SimpleNamespace(inputs=dict(compiler_sha256='compiler', judge_sha256='judge'),
                                 fingerprint='study')
        row = dict(sha256='a', dependencies={'/checkout/in/C.h': dict(sha256='h')})
        measurement = dict(builds={'2:7': row}, spec={'compiler': 'g++'})

        def save():
            return type_ledger.persist(item, search, measurement, {'2:7': self.unit}, proposal='digest')

        result = save()
        self.assertEqual(result, save())
        path = self.root/result['ledger']
        self.assertEqual(file_hash(path), result['ledger_sha256'])
        self.assertEqual(json.loads(path.read_bytes())['header']['publication'], 'unreviewed')
        row['sha256'] = 'b'
        self.assertNotEqual(save()['ledger'], result['ledger'])
        row['sha256'] = 'a'
        path.write_text('{}')
        with self.assertRaisesRegex(ValueError, 'changed type ledger'):
            save()
        row['dependencies'].clear()
        with self.assertRaisesRegex(ValueError, 'missing type owner'):
            save()
