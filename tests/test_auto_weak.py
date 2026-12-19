"""Provider hints use measured object evidence and never certify a queue candidate."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import auto_partial, auto_plan, auto_weak, headers
from recon.util import digest


def object_fact(name='data', check='data', size=4, align=4):
    return 'checks '+check+' '+json.dumps(dict(name=name, size=size, alignment=align), sort_keys=True)


class WeakTests(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.config = SimpleNamespace(root=self.root)
        p = self.program = Writer(2)
        p.section('.text', bytes(8), flags=6, address=0x1000)
        p.section('.data', bytes(16), flags=3, address=0x2000)
        p.section('.bss', kind=8, size=8, flags=3, address=0x3000)
        p.symbol('member', 0x1000, 4, binding=2)
        p.symbol('data', 0x2004, 4, binding=2, kind=1, section=2)
        p.symbol('zero', 0x3000, 4, binding=2, kind=1, section=3)
        p.symbol('_ZTV3Obj', 0x2008, 8, binding=2, kind=1, section=2)
        p.symbol('strong', 0x2000, 4, binding=1, kind=1, section=2)
        self.image = ELF(p.build())
        self.pin = sha256(self.image.data).hexdigest()
        self.profile = dict(program=auto_plan.PROGRAM, program_sha256=self.pin)

    def test_accept_only_complete_evidence_for_the_original_object(self):
        facts = ['header_copies function 5:1', 'binding 5:1', object_fact(), 'binding 5:2',
                 object_fact('zero', 'bss'), 'binding 5:3', 'binding 5:4',
                 object_fact('_ZTV3Obj', 'types', 8).replace('checks', 'header_copies'),
                 object_fact('strong'), 'binding 5:5']
        row = dict(self.profile, after=dict(facts=facts, facts_sha256=digest(facts)))
        with patch.object(headers, 'accepted_units', return_value=[(None, row)]):
            self.assertEqual(auto_partial.providers(self.root, self.image), {'5:1', '5:2', '5:3', '5:4'})
            row['program_sha256'] = '0'*64
            self.assertFalse(auto_partial.providers(self.root, self.image))

    def test_binding_and_content_must_agree_in_one_unit(self):
        symbols = auto_partial.WeakSymbols(self.image)
        for facts in ([object_fact()], ['binding 5:2'], [object_fact(size=8), 'binding 5:2'],
                      [object_fact(align=8), 'binding 5:2'], [object_fact(check='bss'), 'binding 5:2'],
                      ['checks types {', 'binding 5:4'], ['checks function 5:2', 'binding 5:2']):
            with self.subTest(facts=facts):
                self.assertFalse(list(auto_partial.bound(facts, symbols)))
        self.program.symbol('data', 0x2000, 4, binding=2, kind=1, section=2)
        symbols = auto_partial.WeakSymbols(ELF(self.program.build()))
        self.assertFalse(list(auto_partial.bound([object_fact(), 'binding 5:2'], symbols)))

    def queue(self, key, path, facts, state):
        item = dict(unit=key, symbol=key+'0')
        plan = dict(profile=self.profile, pilot=[], remainder=[item], units={key: path})
        row = dict(state=state, object_sha256='a'*64, source_sha256='b'*64,
                   facts=[f'unit {key} {self.pin}', *facts])
        return SimpleNamespace(view=self.config, state=dict(files={path: row['source_sha256']}), plan=plan,
                               rows={item['symbol']: row}, replay=[], interrupted=False)

    def test_current_rejections_prioritize_distinct_eligible_providers_only(self):
        path = 'src/Waiting.cpp'
        facts = ['checks function 5:1', 'binding 5:1', object_fact(), 'binding 5:2']
        consumer = self.queue('5:8', path, facts, 'exact')
        provider = self.queue('5:9', 'src/Lead.cpp', facts, 'different')
        policy = SimpleNamespace(scope={'5:8': path, '5:9': 'src/Lead.cpp'}, mapped={}, profile=self.profile,
                                 owners=None)
        folder = self.root/'state/owners/blocked'
        folder.mkdir(parents=True)
        record = folder/('c'*64+'.json')
        trial = dict(kind='source', state='incomplete', tasks=[], regressions=[], exact=1, partial={},
                     weak_differences=['5:1', '5:2'], object_sha256='a'*64)
        blocked = dict(source=path, status='blocked', total=1, exact=1, reason='no complete, regression-free owner',
                       trials=[trial], missing_weak=['5:1', '5:2'])

        def leads():
            record.write_text(json.dumps(blocked))
            return auto_weak.plan(self.config, [consumer, provider], policy, self.image)

        self.assertEqual(leads(), {'5:9': [path]})
        self.assertFalse(auto_partial.providers(self.root, self.image))
        with patch.object(auto_partial, 'accepted', return_value={'5:1', '5:2'}):
            self.assertFalse(leads())
        policy.mapped = {'5:9': {}}
        self.assertFalse(leads())
        policy.mapped = {}
        trial['object_sha256'] = 'f'*64
        self.assertFalse(leads())
        trial['object_sha256'] = 'a'*64
        trial['regressions'] = ['5:1']
        self.assertFalse(leads())
        trial['regressions'] = []
        blocked['missing_weak'] = ['5:2']
        self.assertEqual(leads(), {'5:9': [path]})
        row = provider.rows['5:90']
        row['facts'].remove('binding 5:2')
        self.assertFalse(leads())
        blocked['missing_weak'] = ['5:1']
        self.assertEqual(leads(), {'5:9': [path]})
        row['source_sha256'] = 'd'*64
        self.assertFalse(leads())
