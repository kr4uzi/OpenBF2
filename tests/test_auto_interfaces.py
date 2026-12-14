"""Partial virtual interfaces need both ABI evidence and a reviewed source site."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from match.pe import PE
from recon import auto_interfaces as interfaces, auto_reconcile, interface_evidence as evidence
from recon.config import ReconError
from test_match_pe import image


class PrefixTests(unittest.TestCase):
    def test_partial_order_and_unsupported_shapes(self):
        methods = {0: (0, 'read', 'count'), 4: (3, 'choose', 'selector')}
        source = interfaces.declaration('a::Reader', methods, 1).decode()
        self.assertEqual(source.count('virtual '), 4)
        self.assertIn('protected:\n    virtual ~Reader() = 0;', source)
        self.assertIn('private:\n    virtual void unknown2() = 0;', source)
        self.assertIn('public:\n    virtual void choose(int index)', source)
        for bad in ({}, {3: (3, 'bad', 'count')}, {1: (1, 'bad', 'count')},
                    {2: (0, 'call', 'selector')}, {0: (0, 'bad()', 'selector')},
                    methods | {5: (4, 'read', 'count')}, {0: (0, 'read', 'unsure')}):
            with self.assertRaises(ReconError):
                interfaces.declaration('a::Reader', bad, 1)

    def test_caller_and_header_reconciled_together(self):
        helper = '#  define BF2_VCALL\ninline void geomSetLod(void* g, int index) {}'
        body = ('/* recon:slot_33_22232 */ { void* g = object_detail::LayoutAccess::geometry(p);\n'
                'std::vector<void*> instances; if (geomSubGeometryCount(g)) geomSetLod(g, 1); } ')
        code = ('#include "../GeometryPartAccess.h"\n'+helper+'\nvoid test() '+body+'/* end:slot_33_22232 */')
        files = {interfaces.ADAPTER: b'fixture', interfaces.CAMERA: code.encode()}
        snapshot = files.copy()
        observed = dict(linux=dict(sites={28: [], 30: [], 31: []}), renderers={'renddx9': dict(destructor_slot=13)})

        def propose(queue, live=None):
            return auto_reconcile.prepare(interfaces.CAMERA, queue, live or {}, config=object(), dedicated=True)
        with patch.object(interfaces, '_HELPERS', sha256(helper.encode()).hexdigest()), \
                patch.object(interfaces, '_BODY', sha256(body.encode()).hexdigest()), \
                patch.object(interfaces, '_ADAPTER', sha256(b'fixture').hexdigest()), \
                patch.object(evidence, 'inspect', return_value=observed):
            result, _, proposal = propose(files)
            self.assertEqual(files, snapshot)
            self.assertNotIn(interfaces.ADAPTER, result)
            self.assertIn(b'geom::IGeometry*', result[interfaces.CAMERA])
            self.assertIn(b'g->getSubGeometryCount()', result[interfaces.CAMERA])
            self.assertNotIn(b'BF2_VCALL', result[interfaces.CAMERA])
            self.assertNotIn(b'geometry_part', result[interfaces.CAMERA])
            self.assertEqual(proposal['changes'].keys(), {interfaces.HEADER})
            self.assertIn(b'Partial interface', proposal['changes'][interfaces.HEADER])
            self.assertEqual(propose(files, proposal['changes'])[2]['reused'], [interfaces.HEADER])
            typed = interfaces.isolated(object(), files)
            self.assertEqual(typed.keys(), files.keys())
            self.assertEqual(typed[interfaces.ADAPTER], result[interfaces.HEADER])
            self.assertIn(b'g->setLod(1)', typed[interfaces.CAMERA])
            self.assertEqual(propose(typed)[0], result)
            edited = typed | {interfaces.CAMERA: typed[interfaces.CAMERA].replace(b'g->setLod(1)', b'g->setLod(2)')}
            self.assertIn(b'g->setLod(2)', propose(edited)[0][interfaces.CAMERA])
            with self.assertRaisesRegex(ReconError, 'unexpected typed'):
                propose(typed | {interfaces.CAMERA: code.encode()})
            other = {interfaces.HEADER: b'class Other {};'}
            self.assertIn(interfaces.HEADER, propose(files, other)[2]['conflicts'])
            for value in (code.replace('g, 1', 'g, 2'), code.replace('int index', 'int i'),
                          code+'\nvoid f() { geomSetLod(0, 0); }'):
                with self.assertRaises(ReconError):
                    propose(files | {interfaces.CAMERA: value.encode()})
            with self.assertRaises(ReconError):
                propose(files | {interfaces.ADAPTER: b'other'})
            with self.assertRaises(ReconError):
                interfaces.project(None, interfaces.CAMERA, files)
            observed['linux']['sites'].pop(30)
            with self.assertRaises(ReconError):
                propose(files)
        self.assertEqual(interfaces.pins({interfaces.CAMERA}, {}), {})
        pins = interfaces.pins(files.keys(), {interfaces.HEADER: 'changed'})
        self.assertEqual(pins[interfaces.HEADER], 'changed')


class EvidenceTests(unittest.TestCase):
    def test_argument_shapes_and_counts_required(self):
        getter = ['8b02', '891424', 'ff5078', '48', '7e00']
        select = ['8b13', '891c24', '89442404', 'ff5270']
        level = ['8b03', '89542404', '891c24', 'ff507c']
        stream = getter*2 + select*3 + level*2

        def collect(code):
            return evidence._dispatch([dict(offset=i, bytes=v) for i, v in enumerate(code)])
        self.assertEqual(set(collect(stream)), {28, 30, 31})
        for bad in (stream[:-1], stream+level, ['8b12']+stream[1:], stream[:-2]+['890424', 'ff507c']):
            with self.assertRaises(ValueError):
                collect(bad)

    def test_reference_field_delete_argument_and_cleanup(self):
        data = image()
        release = bytes.fromhex('834108ff 56 8b7108 85f6 7507 8b01 6a01 ff5034 8bc6 5e c3')
        delete = bytes.fromhex('558bec 56 8bf1 e810000000 f6450801 7409 56 e810000000 83c404 8bc6 5e5d c20400')
        data[0x200:0x200+len(release)] = release
        data[0x220:0x220+len(delete)] = delete
        pe = PE(data)
        self.assertEqual(evidence._release(pe, set(), 0x1000, 8), 13)
        self.assertTrue(evidence._deleting(pe, set(), 0x1020))
        with self.assertRaises(ValueError):
            evidence._release(pe, set(), 0x1000, 4)
        with self.assertRaises(ValueError):
            evidence._deleting(pe, {0x1021}, 0x1020)
        data[0x220+14] = 0
        self.assertFalse(evidence._deleting(PE(data), set(), 0x1020))
        data[0x200+15] = 0
        with self.assertRaises(ValueError):
            evidence._release(PE(data), set(), 0x1000, 8)

    def test_count_and_selection_have_to_agree(self):
        data = image()
        count = bytes.fromhex('8b8110000000 8b8824000000 0520000000 85c9 7503 33c0 c3 8b4008 2bc1 c1f805 c3')
        level = bytes.fromhex('558bec 8b4508 83f8ff 8b9110000000 52 7517 33c0 '
                              '888118000000 898114000000 8b01 ff506c 5d c20400')
        data[0x200:0x200+len(count)] = count
        data[0x230:0x230+len(level)] = level
        slots = [0]*29+[0x1000, 0x1030]
        self.assertTrue(evidence._selectors(PE(data), set(), slots))
        data[0x230+len(level)-5] += 4
        self.assertFalse(evidence._selectors(PE(data), set(), slots))


class InterfaceWork(unittest.TestCase):
    def test_parked_worker_receives_private_declaration_and_leaves_queue_untouched(self):
        from pathlib import Path
        import tempfile
        from types import SimpleNamespace
        from recon import auto, auto_interface_worker as typed, auto_plan, comparison
        from recon.util import atomic_bytes, atomic_json

        config = SimpleNamespace(root=Path(self.enterContext(tempfile.TemporaryDirectory())).resolve(),
                                 extended_queue=True)
        root = auto_plan.folder(config)/'current'
        marker = dict(units={'3:1': interfaces.CAMERA}, description={'version': 1})
        atomic_json(root/'targets'/auto_plan.PROGRAM/'build.json', marker['description'])
        atomic_bytes(root/interfaces.ADAPTER, b'old')
        atomic_bytes(root/interfaces.CAMERA, b'old definition')
        state = dict(files=comparison.source_inputs(root))
        before = dict(state='different', dependencies={'/checkout/'+interfaces.ADAPTER: {}}, facts=[])
        changed = {interfaces.ADAPTER: b'class IGeometry {};', interfaces.CAMERA: b'new definition'}
        item = dict(unit='3:1', symbol=interfaces.CALLER)

        def prepare(unit, config, plan, item, original):
            unit.inputs = comparison.source_inputs(unit.tree)
            unit.source = interfaces.CAMERA
            unit.before = dict(original, source_sha256=unit.inputs[unit.source], dependencies={
                '/checkout/'+interfaces.ADAPTER: dict(sha256=unit.inputs[interfaces.ADAPTER])})
            unit.task = dict(declarations='')

        def solve(config, task, unit, **options):
            self.assertIn('class IGeometry', task['declarations'])
            self.assertEqual((unit.tree/interfaces.CAMERA).read_bytes(), b'new definition')
            self.assertEqual((root/interfaces.CAMERA).read_bytes(), b'old definition')
            return dict(status='parked')

        with patch.object(interfaces, 'isolated', return_value=changed), \
                patch.object(auto.Candidate, '__init__', prepare), patch.object(typed.Typed, 'measure'), \
                patch.object(typed.loop, '_solve', side_effect=solve) as worker:
            self.assertEqual(typed.run(config, marker, state, item, before, 'key')['status'], 'parked')
            self.assertFalse(worker.call_args.args[2].tree.exists())
            self.assertEqual(comparison.source_inputs(root), state['files'])
            atomic_bytes(root/interfaces.ADAPTER, b'foreign')
            with self.assertRaisesRegex(ReconError, 'changed interface worker'):
                typed.run(config, marker, state, item, before, 'key')
            worker.assert_called_once()
