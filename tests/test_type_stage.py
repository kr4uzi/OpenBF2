"""Exercise proposal and validation boundaries with small independent fixtures."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
from types import SimpleNamespace
import tempfile
import unittest
from unittest.mock import patch

from recon import type_check as check, type_header, types
from recon.__main__ import parser
from recon.config import ReconError
from recon.util import atomic_json, file_hash
from test_type_calls import RAW, NAMED, review


HEADER = '''class C : public Wrong
{
public:
    C();
    virtual int getSize();
private:
    int m_size;
};
'''
SOURCE = '''int C::getSize() { return m_size; }
int C::getRef() { return m_ref; }
'''


def evidence():
    rows, signatures, fields = [], {}, []
    for i, method in enumerate(('getRef', 'getSize')):
        key = '2:'+str(3+i)
        name = '_ZN1C'+str(len(method))+method+'Ev'
        rows.append(dict(index=i, targets=[dict(name=name, symbol=key)]))
        signatures[name] = dict(state='resolved', owner='C', method=method, symbol=key,
                                weak=i == 0, aliases=[], destructor=None, parameters='', const=False)
        fields.append(dict(offset=4+4*i, size=4, getters=[method], evidence=[
            dict(symbol='2:1', variant='C1', access='write'),
            dict(symbol='2:2', variant='D1', access='read'),
            dict(symbol=key, getter=method, access='read')]))
    graph = {'c': dict(name='_ZTI1C', bases=[dict(type='b', public=True)]), 'b': dict(name='_ZTI1B')}
    table = dict(name='_ZTV1C', type='c', hierarchy=graph, groups=[dict(slots=rows, subobject_offset=0)])
    layout = dict(minimum_size=12, fields=fields, allocations=[],
                  vptr_writes=[dict(offset=0, variant='C1', symbol='2:1')])
    return dict(table=table, signatures=signatures, layout=layout)


class HeaderTests(unittest.TestCase):
    def test_synthesizes_missing_declarations_and_uses_original_order(self):
        header, source, interface = type_header.generate(HEADER, SOURCE, evidence())
        self.assertIn('class C : public ::B', header)
        self.assertEqual(interface['added'], ['getRef'])
        self.assertEqual(interface['inline'], ['getRef'])
        self.assertEqual(interface['fields'][0]['type_hint'], 'getter')
        self.assertIn('virtual int getRef();\n    virtual int getSize();', header)
        self.assertIn('int m_ref;\n    int m_size;', header)
        self.assertIn('sizeof(C) == 12', header)
        self.assertIn('inline int C::getRef()', header)
        self.assertNotIn('getRef', source)
        self.assertIn('int C::getSize()', source)

    def test_refuses_ambiguous_targets_layout_gaps_and_unknown_returns(self):
        for change in ('aliases', 'gap', 'overlap', 'unresolved', 'private', 'missing'):
            with self.subTest(change=change), self.assertRaises(ValueError):
                e = evidence()
                if change == 'aliases':
                    e['table']['groups'][0]['slots'][0]['targets'] *= 2
                if change == 'gap':
                    e['layout']['minimum_size'] += 4
                if change == 'overlap':
                    e['layout']['fields'][0]['offset'] = 0
                if change == 'unresolved':
                    next(iter(e['signatures'].values()))['state'] = 'unresolved'
                if change == 'private':
                    e['table']['hierarchy']['c']['bases'][0]['public'] = False
                if change == 'missing':
                    e['signatures'].clear()
                type_header.generate(HEADER, SOURCE, e)

    def test_complex_getter_cannot_supply_a_member_hint(self):
        for expr in ('return m_size+1;', 'int n=m_size; return 0;', 'if (m_size) { return 1; } return 0;'):
            with self.subTest(expr=expr), self.assertRaises(ValueError):
                type_header.generate(HEADER, SOURCE.replace('return m_size;', expr), evidence())
        with self.assertRaises(ValueError):
            type_header.generate(HEADER, SOURCE.replace('return m_ref;', 'return static_cast<int>(m_ref);'),
                                 evidence())

    def test_proposal_is_pinned_reproducible_and_isolated(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root, path=lambda name: root/name)
        (root/'in').mkdir()
        (root/'in/C.h').write_text(HEADER)
        (root/'in/C.cpp').write_text(SOURCE)
        pins = {p: file_hash(root/p) for p in ['in/C.h', 'in/C.cpp']}
        doc = dict(language='c++', includes=['in'], units={'2:7': 'in/C.cpp'}, program='p',
                   program_sha256='original', pins=pins)
        plan = dict(version=1, header='C.h', table='_ZTV1C', unit='2:7', snapshot={})
        atomic_json(root/'plan.json', plan)
        with patch.object(types.profiles, 'component', return_value=(doc, [])), \
                patch.object(types, 'inspect', return_value=dict(evidence(), original='original')):
            item = types.proposal(config, 'plan.json')
            self.assertEqual(item.folder, types.proposal(config, 'plan.json').folder)
            self.assertTrue(item.folder.is_relative_to(root/'state/types'))
            self.assertEqual(item.proposed['C.h'], (item.folder/'proposal.h').read_text())
            self.assertEqual(item.proposed['C.cpp'], (item.folder/'definition.cpp').read_text())
            self.assertEqual(pins, {n: file_hash(root/n) for n in pins})
            self.assertFalse((root/'src').exists())
            (root/'in/C.h').write_text(HEADER+' ')
            with self.assertRaisesRegex(ValueError, 'changed source'):
                types.proposal(config, 'plan.json')

    def test_cli_and_duplicate_requests(self):
        args = parser().parse_args(['types', 'check', 'plan.json', '--site', 'call.json'])
        self.assertEqual((args.operation, args.plan, args.site), ('check', 'plan.json', 'call.json'))
        with self.assertRaisesRegex(ValueError, 'duplicate'):
            types.unique([('index', 1), ('index', 2)])


def unit():
    return dict(unit_state='incomplete', facts=['unit', 'binding 2:1'], binding_conflicts=[],
                functions={'2:'+str(i): dict(state='exact', name='f'+str(i), pending=None) for i in range(1, 6)},
                types={s: [dict(state='exact')] for s in ('_ZTV1C', '_ZTI1C', '_ZTI1B', '_ZTS1C', '_ZTS1B')})


class ComparisonTests(unittest.TestCase):
    def test_destructor_read_does_not_replace_independent_getter(self):
        u = unit()
        u['functions']['2:3']['pending'] = 'unconfirmed'
        u['binding_conflicts'].append('f4')
        details = check.type_checks(evidence(), u)
        self.assertEqual(details['open_methods'], ['2:3', '2:4'])
        self.assertFalse(details['fields']['4']['corroborated'])
        self.assertFalse(details['fields']['8']['corroborated'])

    def test_missing_type_name_constructor_or_thunk_remains_open(self):
        u = unit()
        del u['types']['_ZTS1B']
        del u['functions']['2:1']
        e = evidence()
        e['table']['groups'][0]['slots'].append(dict(targets=[dict(symbol='2:6', this_adjustment=-4)]))
        details = check.type_checks(e, u)
        self.assertEqual(details['unconfirmed_vptr_offsets'], [0])
        self.assertEqual(details['open_types'], ['_ZTS1B'])
        self.assertEqual(details['open_thunks'], ['2:6'])

    def test_lost_probe_dependency_and_unit_fact_block_even_if_counts_agree(self):
        builds = {u: dict(sha256='a', dependencies={'/checkout/in/C.h': {}}) for u in ['2:7', '2:8']}
        item = SimpleNamespace(doc=dict(units=builds), plan=dict(header='C.h', unit='2:7'),
                               prefix='in/', evidence=evidence())
        old = dict(builds=builds, spec={}, scores=dict(probes=dict(exact=1)),
                   checks={'x': dict(state='exact'), 'y': dict(state='different')})
        new = deepcopy(old)
        new['checks']['x'], new['checks']['y'] = new['checks']['y'], new['checks']['x']
        new['builds']['2:8'] = dict(sha256='b', dependencies={})
        item.evidence['layout']['allocations'] = [dict(symbol='2:6', size=16)]
        losing = dict(unit(), facts=['unit', 'another'])
        with patch.object(check, 'facts', side_effect=[unit(), unit(), losing]):
            result, _ = check.compare(item, None, (old, builds), (new, builds))
        self.assertEqual(result['lost'], ['x'])
        self.assertEqual(result['units']['2:8']['lost_facts'], ['binding 2:1'])
        self.assertIn('missing header dependency 2:8', result['failures'])
        self.assertIn('lost unit facts 2:8', result['failures'])
        self.assertIn('conflicting allocation size', result['failures'])
        with self.assertRaisesRegex(ValueError, 'unit set'):
            check.compare(item, None, (old, builds), (new, {'2:7': {}}))


class MigrationTests(unittest.TestCase):
    def setUp(self):
        self.folder = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        slot = dict(index=14, symbol='33:37348', method='getSize', parameters='', const=False, return_type='int')
        self.item = SimpleNamespace(folder=self.folder, prefix='in/', config=SimpleNamespace(root=self.folder),
            interface=dict(table='_ZTVN4dice3hfe2io9MemStreamE', owner='dice::hfe::io::MemStream',
                           slots=[None]*14+[slot]), proposed={'caller.cpp': RAW}, plan=dict(unit='2:7'),
            doc=dict(units={'2:8': 'in/caller.cpp'}, program='p', program_sha256='digest'))
        self.site = dict(unit='2:8', caller='2:5', adapter=review(RAW))
        self.units = {'2:7': unit(), '2:8': unit()}
        self.units['2:7']['functions']['33:37348'] = dict(name='getSize', state='exact', pending=None)

    def test_invalid_review_never_starts_a_build(self):
        with patch.object(check, 'validate') as validate:
            for site in ({}, dict(self.site, unit='2:7'),
                         dict(self.site, adapter=dict(review(RAW), sha256=sha256(b'bad').hexdigest()))):
                with self.assertRaises((ValueError, ReconError)):
                    check.run(self.item, site)
            validate.assert_not_called()

    def test_caller_target_and_original_signature_are_required(self):
        search = SimpleNamespace(program=None)
        check.review_site(self.item, self.site)
        for unit_id, key in [('2:7', '33:37348'), ('2:8', '2:5')]:
            units = deepcopy(self.units)
            units[unit_id]['functions'][key]['pending'] = 'unconfirmed'
            with self.assertRaisesRegex(ValueError, 'unverified'):
                check.verify_caller(self.item, search, units, self.site)
        with patch.object(check.assessment, 'resolve'), patch.object(check.disasm, 'open_index'), \
                patch.object(check.type_signatures, '_prototype', return_value='streamLength(void*)'):
            with self.assertRaisesRegex(ValueError, 'prototype'):
                check.verify_caller(self.item, search, self.units, self.site)

    def test_write_a_named_candidate_only_after_matching_again(self):
        search = SimpleNamespace(program=None)
        result = dict(failures=[])
        comparison = dict(failures=[], units={'2:8': dict(consumed=True)})
        after = deepcopy(self.units)
        with patch.object(check.assessment, 'resolve'), patch.object(check.disasm, 'open_index'), \
                patch.object(check.type_signatures, '_prototype',
                             return_value='streamLength(dice::hfe::io::MemStream*)'), \
                patch.object(check, 'measure') as measure, \
                patch.object(check, 'compare', return_value=(comparison, after)):
            after['2:8']['functions']['2:5']['state'] = 'different'
            check.migrate(self.item, search, None, self.units, result, self.folder, self.site)
            self.assertTrue(result['failures'])
            self.assertFalse((self.folder/'named.cpp').exists())
            self.assertEqual(measure.call_args.args[2]['caller.cpp'], NAMED)
            after['2:8']['functions']['2:5']['state'] = 'exact'
            comparison['failures'].clear()
            check.migrate(self.item, search, None, self.units, dict(failures=[]), self.folder, self.site)
        self.assertEqual((self.folder/'named.cpp').read_text(), NAMED)
        self.assertEqual(self.item.proposed['caller.cpp'], RAW)
