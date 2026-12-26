"""Whole-module comparisons are finite, private and independently reproducible."""
from pathlib import Path
import tempfile
from types import SimpleNamespace as Record
import unittest
from unittest.mock import patch

from match import Unusable
from recon import auto_module_run as module, auto_module_source as source, auto_receiver
from recon.config import ReconError


class Projection(unittest.TestCase):
    def test_squad_initializers_use_saved_name_and_same_constructor(self):
        def word(v):
            return v.to_bytes(4, 'little')
        names = {400+i: 'Name'+chr(97+i//26)+chr(97+i%26) for i in range(27)}
        body = bytearray(13)
        for i in range(27):
            if i == 1:
                body.extend(b'\x89\x74\x24\x04')
            elif i:
                body.extend(b'\xb8'+word(400+i)+b'\x89\x44\x24\x04')
            body.extend(b'\xc7\x04\x24'+word(800+4*i))
            if not i:
                body.extend(bytes(3)+b'\xb8'+word(400)+b'\x89\x44\x24\x04\xbe'+word(401)+bytes(4))
            body.extend(b'\xe8'+word(4096-len(body)-5))
        self.assertEqual(source._literals(body, 800, names.get), list(names.values()))
        with self.assertRaises(ValueError):
            source._literals(body, 800, lambda _: 'Duplicate')
        body[-1] += 1
        with self.assertRaises(ValueError):
            source._literals(body, 800, names.get)

    def test_partial_or_ambiguous_registry_is_rejected(self):
        name = source.CLASS
        cpp = ('void '+name+'::getClassList(...){\n'+''.join(
            f'out.push_back(ClassRegInfo{{CID_X{i}, "X{i}", &world::ClassFactory<world::X{i}>::create}});\n'
            for i in range(73))+'}\nvoid '+name+'::getSingletonList(std::vector<SingletonRegInfo>&) {}\n'
            'bool '+name+'::init(){\n'+''.join(f'{{ CID_X{i}, "X{i}" }}\n' for i in range(44))+
            ''.join(f'addConstantHelper("Word{i}",{i});\n' for i in range(6))+'}\nbool '+name+'::close(){}')
        rows = source._registry({source.REGISTRY: cpp.encode()})
        self.assertEqual(list(map(len, rows)), [73, 44, 6])
        for bad in [cpp+cpp, cpp.replace('X72', 'X71'), cpp.replace('X72', 'Y', 1)]:
            with self.assertRaises(ValueError):
                source._registry({source.REGISTRY: bad.encode()})

    def test_gap_requires_full_ordinary_interval(self):
        symbols = [Record(table=33, index=i, value=i*16, size=6, kind=2, binding=1)
                   for i in range(44)]
        image = Record(symtab=symbols)
        entries = [dict(table=33, index=i, name=module.auto_console._CONSTANT if not i else 'f'+str(i))
                   for i in range(44)]
        ops = {'33:'+str(i): 'op' for i in range(6, 44)}
        with patch.object(module, 'Ownership', return_value=Record(gaps=[dict(after=[33, 99], entries=entries)])):
            self.assertEqual(len(module._interval(image, '33:99', ops)), 44)
            symbols[10].size = 17
            with self.assertRaises(ValueError):
                module._interval(image, '33:99', ops)
            symbols[10].size = 6
            entries.pop()
            with self.assertRaises(ValueError):
                module._interval(image, '33:99', ops)

    def test_score_requires_pair_and_exact_uncontested_binding(self):
        items = {'33:'+str(i): Record(table=33, index=i, size=10*i, name=str(i)) for i in range(1, 5)}
        unit = dict(functions={sid: dict(name=s.name, state='exact', pending=s.index == 2)
                               for sid, s in items.items()}, binding_conflicts={'3'})
        judge = Record(pairs={n: items['33:'+str(n)] for n in range(1, 4)})
        report = dict(state='incomplete', object_sha256='hash', checks=[dict(check='functions', name='2',
                      function=dict(percentage=87, differing_relocations=[{}]))])
        with patch.object(module.type_check, 'unit_facts', return_value=unit):
            result = module._score(judge, report, items, list(items))
        self.assertEqual((result['paired'], result['matched_bytes'], result['hooks']), (3, 10, 1))
        self.assertEqual(result['matched'], ['33:1'])
        self.assertEqual(result['differences']['33:2']['percentage'], 87)


class ModuleQueue(unittest.TestCase):
    def setUp(self):
        self.home = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.plan = dict(profile=dict(spec=dict(options=['-DDEDICATED=1'])), revision='ref',
                         console_subset=dict(hooks=[]))
        self.parent = Record(view=object(), checkpoint='parent', plan=self.plan, path='src/M.cpp',
                             key='33:1', verify=lambda: None)
        self.config = Record(original=lambda name: 'image')
        self.record = dict(trials={}, parent='parent', complete=True)
        for obj, name, value in [(auto_receiver, '_candidate', self.parent), (auto_receiver, '_eligible', True),
                                 (auto_receiver, '_folder', self.home), (module.auto, 'paused', False),
                                 (module.ELF, 'read', object()), (module.auto_console, 'compiler_profile',
                                                                 self.plan['profile']),
                                 (module.type_inventory, 'headers', ('ref', {})),
                                 (module, '_input', (b'projection', {}))]:
            self.enterContext(patch.object(obj, name, return_value=value))
        self.enterContext(patch.object(module.calibration, 'workspace'))
        self.compile = self.enterContext(patch.object(module, '_compile'))

    def test_no_work_without_complete_frozen_parent(self):
        self.assertEqual(module.run(self.config)['status'], 'idle')
        auto_receiver._save(self.home/'trials.json', dict(self.record, complete=False))
        self.assertEqual(module.run(self.config)['status'], 'idle')
        auto_receiver._save(self.home/'trials.json', dict(self.record, parent='changed'))
        with self.assertRaises(ReconError):
            module.run(self.config)
        self.compile.assert_not_called()

    def test_pending_order(self):
        trial = dict(checkpoint='a', layout={'size': 4})
        trials = dict(SmallTemplate=dict(trial, hooks=2), BigTemplate=dict(trial, hooks=7), NoLayout={})
        self.assertEqual(module._pending(trials, {}), ['baseline', 'BigTemplate', 'SmallTemplate'])
        self.assertEqual(module._pending(trials, dict(baseline={}, BigTemplate={})), ['SmallTemplate'])

    def test_transient_failure_retries_and_judge_limit_does_not_repeat(self):
        auto_receiver._save(self.home/'trials.json', self.record)
        self.compile.side_effect = [module.comparison.CompileError('build_host: unavailable'),
                                    Unusable('unit data work bound exceeded')]
        with self.assertRaises(module.comparison.CompileError):
            module.run(self.config)
        self.assertEqual(module.run(self.config)['status'], 'comparison_limit')
        self.assertEqual(module.run(self.config), dict(status='idle', measured=1, scope='private'))
        self.assertEqual(self.compile.call_count, 2)
        path, = self.home.rglob('comparisons.json')
        self.assertEqual(auto_receiver._load(path)['baseline']['scope'], 'private')
        self.assertEqual((path.parent/'baseline/M.cpp').read_bytes(), b'projection')
        path.write_text('{}')
        with self.assertRaises(ReconError):
            module.run(self.config)

    def test_only_a_whole_receiver_limit_generates_two_more_trials(self):
        trials = dict(RopeTemplate=dict(checkpoint='a', bindings=23, layout={'size': 4}))
        limit = dict(status='comparison_limit')
        done = dict(baseline=limit, RopeTemplate=limit)
        halves = ['RopeTemplate-first', 'RopeTemplate-second']
        self.assertEqual(module._pending(trials, done), halves)
        done.update({n: limit for n in halves})
        self.assertEqual(module._pending(trials, done), [])

    def test_split_rebuilds_both_halves_with_same_ordinary_parent(self):
        self.plan['console_subset']['numbers'] = [1]
        rows = [dict(row=dict(number=i)) for i in [3, 5, 2, 4, 6]]
        layout = dict(name='RopeTemplate', bindings=rows)
        files = {'src/M.cpp': b'old', 'src/Header.h': b'header'}
        calls = []

        def offer(parent, owner, headers, image, variant, given):
            self.assertIs(parent, self.parent)
            self.assertEqual(given, {'src/Header.h': b'header'})
            calls.append([row['row']['number'] for row in variant['bindings']])
            return dict(console_subset=dict(hooks=[])), files

        with patch.object(module.auto_console_inventory, 'inventory', return_value={'33:1': {}}), \
                patch.object(module.auto_console, 'eligible', return_value=[]), \
                patch.object(auto_receiver.receivers, 'layouts', return_value=[layout]), \
                patch.object(auto_receiver, '_offer', side_effect=offer):
            for part in ('first', 'second'):
                module._split(self.parent, None, {}, 'RopeTemplate', files, dict(numbers=list(range(1, 7))), part)
            with self.assertRaises(ReconError):
                module._split(self.parent, None, {}, 'RopeTemplate', files, dict(numbers=[1, 2]), 'second')
        self.assertEqual(calls, [[2, 3], [4, 5, 6]])
