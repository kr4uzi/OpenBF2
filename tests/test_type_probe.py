"""Read synthetic ELF relocation addends through the disposable layout probe."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import type_probe


OWNER = 'ns::Example'
HEADER = 'Foo/Example.h'
TEXT = 'namespace ns { class Example { int first; int second; }; }'


def fixture(size=8, second=4, kind=1, wrong_target=False, missing=False, duplicate=False):
    obj = Writer(1)
    section = obj.section('.data', u32(size)+u32(0)+u32(second), align=4, flags=3)
    obj.symbol('ReconProbeSize', 0, 4, kind=1, section=section)
    if duplicate:
        obj.symbol('ReconProbeSize', 0, 4, kind=1, section=section)
    obj.symbol('_ZN2ns7Example16ReconProbeFieldsE', 4, 8, kind=1, section=section)
    ref = obj.symbol('ReconProbeInstance', kind=0, section=0)
    target = obj.symbol('another', kind=0, section=0) if wrong_target else ref
    fields = [(4, ref, 1)]
    if not missing:
        fields.append((8, target, kind))
    obj.relocation(section, fields)
    return obj.build()


class LayoutProbeTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory()))
        sources = {HEADER: TEXT, 'Example.cpp': '// original'}
        config = SimpleNamespace(root=self.root)
        pins = {}
        for path, text in sources.items():
            src = self.root/'snapshot'/path
            src.parent.mkdir(parents=True, exist_ok=True)
            src.write_text(text)
            pins['snapshot/'+path] = sha256(text.encode()).hexdigest()
        doc = dict(includes=['snapshot'], pins=pins, kit='test', options=['-O2'], macros=['TEST=1'])
        plan = dict(header=HEADER, table='_ZTVN2ns7ExampleE')
        self.item = SimpleNamespace(doc=doc, config=config, prefix='snapshot/', sources=sources, plan=plan)
        self.search = SimpleNamespace(doc=doc, config=config, inputs=dict(compiler='g++'), fingerprint='pinned')
        self.output = self.root/'diagnostics'

    def test_disposable_copy_private_members_and_zero_offset(self):
        def compile_step(config, kit, command, work):
            self.assertEqual(kit, 'test')
            self.assertEqual(command[:5], ['g++', '-O2', '-DTEST=1', '-I', '/checkout/snapshot'])
            self.assertIs(config.kit_config, self.item.config)
            temp = config.root/'snapshot'
            header = (temp/HEADER).read_text()
            self.assertIn('static const void* ReconProbeFields[];', header)
            self.assertIn('// converted', header)
            unit = (temp/'ReconProbeLayout.cpp').read_text()
            self.assertIn('extern ns::Example ReconProbeInstance;', unit)
            self.assertIn('&ReconProbeInstance.first', unit)
            self.assertNotIn('unknown', unit)
            (work/'unit.d').write_text('unit.o: '+command[-3]+' /checkout/snapshot/'+HEADER)
            (work/'unit.o').write_bytes(fixture())
            return SimpleNamespace(returncode=0)

        selected = dict(name=OWNER, fields=[dict(name=n) for n in ('first', 'second', 'unknown')])
        overlay = {**self.item.sources, HEADER: TEXT+' // converted'}
        with patch.object(type_probe.build, 'compile_step', side_effect=compile_step) as step:
            report = type_probe.probe(self.item, self.search, overlay, selected, self.output)
        step.assert_called_once()
        self.assertEqual(report['size'], 8)
        self.assertEqual(report['offsets'], {'first': 0, 'second': 4})
        self.assertEqual(report['missing'], ['unknown'])
        self.assertEqual(report['status'], 'diagnostic')
        self.assertEqual(json.loads((self.output/'probe.json').read_text()), report)
        self.assertEqual((self.root/'snapshot'/HEADER).read_text(), TEXT)
        self.assertNotIn('ReconProbe', overlay[HEADER])
        self.assertFalse(list((self.root/'cache/work').iterdir()))

    def test_malformed_or_missing_evidence(self):
        for options in (dict(kind=2), dict(wrong_target=True), dict(second=8),
                        dict(size=0), dict(duplicate=True), dict(missing=True)):
            with self.subTest(options=options), self.assertRaises(ValueError):
                type_probe._read(ELF(fixture(**options)), OWNER, ['first', 'second'])

    def test_unsupported_source_or_conflicting_owner(self):
        for header, text, name in ((HEADER, TEXT, 'ns::Other'), (HEADER, TEXT+TEXT, OWNER),
                                   ('../x.h', TEXT, OWNER), (HEADER, TEXT+' // ReconProbe', OWNER)):
            with self.subTest(name=name), self.assertRaises(ValueError):
                type_probe._source(header, text, OWNER, dict(name=name))

    def test_no_arbitrary_body_or_field_expression(self):
        declaration = dict(name=OWNER)
        with patch.object(type_probe.build, 'compile_step') as compile_step:
            for changes, fields in (({'Example.cpp': 'changed'}, []), ({'More.h': ''}, []),
                                    ({}, ['first); void f(']), ({}, ['first', 'first'])):
                overlay = {**self.item.sources, **changes}
                declaration['fields'] = [dict(name=n) for n in fields]
                with self.assertRaises(ValueError):
                    type_probe.probe(self.item, self.search, overlay, declaration, self.output)
            compile_step.assert_not_called()
