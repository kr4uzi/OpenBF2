"""Chained owner trials use synthetic compiler output and the ordinary unit judge."""
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer
from recon import auto, auto_owners as owners, auto_plan, build, comparison
from recon.config import ReconError
from recon.util import atomic_json, digest
from test_auto_bootstrap import BootstrapFixture
from test_stream_startup import file_record, startup


def object_with_extras(names):
    obj = Writer(1)
    file_record(obj, 'MemStream.cpp')
    code = obj.section('.text', bytes(66+len(names)), flags=6)
    obj.symbol(startup.INIT, size=66, binding=0, section=code)
    for offset, name in enumerate(names, 66):
        obj.symbol(name, offset, 1, binding=0, section=code)
    handle = obj.symbol(startup.HANDLE, kind=0, section=0)
    obj.relocation(code, [(45, handle, 1)])
    return ELF(obj.build())


class OwnerChain(BootstrapFixture):
    def setUp(self):
        super().setUp()
        self.enterContext(patch.object(owners, 'RUNTIME', '5:1'))
        self.source, self.header = 'src/MemStream.cpp', 'src/MemStream.h'
        self.folder = auto_plan.folder(self.config)
        tree = self.folder/'current'
        (tree/'src/X.h').unlink()
        (tree/self.header).write_text('class A {\n    void first();\n    void second();\n};\n')
        old = (tree/self.source).read_text()
        (tree/self.source).write_text(old.replace('#include "X.h"', '#include "MemStream.h"\n'
                                                 'void A::first()\n{\n}\nvoid A::second()\n{\n}'))
        compiler = build.compile_step

        def compile_step(config, kit, command, work):
            if command[0] != 'sh':
                text = (config.root/self.source).read_text()
                self.obj = object_with_extras(['_ZN1A'+str(len(n))+n+'Ev' for n in ('first', 'second')
                                               if 'void A::'+n in text])
            result = compiler(config, kit, command, work)
            if command[0] != 'sh':
                extra = ' /checkout/src/IO/Input/Input.h' if 'IO/Input/Input.h' in text else ''
                (work/'unit.d').write_text('obj: /checkout/src/MemStream.cpp /checkout/src/MemStream.h'+extra)
            return result

        self.enterContext(patch.object(build, 'compile_step', compile_step))
        self.image = ELF.read(self.config.original('fixture'))
        plan = auto.read(self.folder/'plan.json')
        rows = auto_plan.measure(self.config, plan, self.image, tree, plan['pilot'], assisted=True)
        snapshot = dict(plan=digest(plan), results=rows)
        atomic_json(self.folder/'baseline.json', snapshot)
        atomic_json(self.folder/'checks'/(digest(snapshot)+'.json'), snapshot)
        atomic_json(self.folder/'run.json', dict(baseline=digest(snapshot), snapshot=digest(snapshot),
                                                files=comparison.source_inputs(tree)))
        self.owner, = owners.candidates(self.config)
        desc = plan['description']
        del desc['units'][self.owner.key]
        self.args = self.config, self.image, self.owner, {}, desc, self.profile, plan['units']
        self.start = self.compiles

    def test_two_extra_definitions_require_successive_reports_and_fresh_replay(self):
        short = {}
        with self.assertRaisesRegex(ReconError, 'no complete'):
            owners.attempt(*self.args, 1, short, retain=True)
        self.assertEqual(self.compiles-self.start, 2)
        self.assertEqual([t['counts']['extra'] for t in short['trials']], [2, 1])
        # A retained tree is diagnostic only. A new attempt must not import it.
        (self.root/short['retained']/self.source).write_text('corrupted diagnostic file')
        result = {}
        changes, desc = owners.attempt(*self.args, 2, result)
        self.assertEqual(self.compiles-self.start, 5)
        self.assertEqual(result['trials'][:2], short['trials'])
        self.assertEqual(result['trials'][2]['parent'], 1)
        self.assertEqual(result['trials'][2]['state'], 'complete')
        self.assertEqual(desc['units'][self.owner.key]['runtime'], '5:1')
        self.assertNotIn(b'A::', changes[self.source])
        for name in (b'first', b'second'):
            self.assertIn(b'void '+name+b'()\n    {', changes[self.header])
        replay = {}
        self.assertEqual(owners.attempt(*self.args, 2, replay), (changes, desc))
        self.assertEqual(replay, result)
        self.assertEqual(self.compiles-self.start, 8)
        self.owner.verify()
        self.assertFalse((self.root/'src').exists())

    def test_added_live_dependency_propagates_and_duplicates_do_not_spend_a_build(self):
        proposals = owners._proposals
        name = owners.auto_storage.INPUT
        self.args[3][name] = b'extern int value;\n'

        def choices(owner, files, report, image):
            yield dict(kind='same', reason='already tried', changes={self.source: files[self.source]})
            for option in proposals(owner, files, report, image):
                if b'IO/Input/Input.h' not in files[self.source]:
                    option['changes'][self.source] = b'#include "IO/Input/Input.h"\n'+option['changes'][self.source]
                    option['reused'] = [name]
                yield option

        result = {}
        with patch.object(owners, '_proposals', choices):
            changes, _ = owners.attempt(*self.args, 2, result)
        self.assertEqual(self.compiles-self.start, 3)
        self.assertEqual(result['reused'], [name])
        self.assertNotIn(name, changes)
        self.assertIn(b'IO/Input/Input.h', changes[self.source])

    def test_regression_cannot_seed_a_chain(self):
        result = {}
        with patch.object(owners, 'check_history', side_effect=[([], []), (['lost fact'], [])]), \
                self.assertRaisesRegex(ReconError, 'no complete'):
            owners.attempt(*self.args, 3, result, retain=True)
        self.assertEqual(self.compiles-self.start, 2)
        self.assertNotIn('retained', result)
        self.assertEqual(result['trials'][-1]['regressions'], ['lost fact'])

    def test_fresh_proposal_cannot_expand_writable_paths(self):
        proposals = owners._proposals

        def choices(owner, files, report, image):
            if report['counts']['extra'] == 1:
                yield dict(kind='header', reason='outside', changes={'src/New.h': b'int n;\n'})
            else:
                yield from proposals(owner, files, report, image)

        with patch.object(owners, '_proposals', choices), self.assertRaisesRegex(ReconError, 'outside'):
            owners.attempt(*self.args, 2, {})
        self.assertEqual(self.compiles-self.start, 2)

    def test_reused_header_keeps_the_original_partial_trial_and_both_definitions(self):
        header = (self.folder/'current'/self.header).read_bytes()
        self.args[3][self.header] = header
        result = {}
        changes, desc = owners.attempt(*self.args, 2, result, allow_partial=True)
        self.assertEqual(self.compiles-self.start, 1)
        self.assertEqual(result['selected_trial'], 0)
        self.assertEqual(result['reused'], [self.header])
        self.assertEqual(result['trials'][0]['counts']['extra'], 2)
        self.assertIn('partial', desc['units'][self.owner.key])
        self.assertEqual(set(changes), {self.source})
        self.assertEqual(changes[self.source].count(b'void A::'), 2)
        self.assertEqual(self.args[3][self.header], header)

    def test_proposals_needing_a_reused_header_neither_seed_nor_crowd_out_a_source_trial(self):
        self.args[3][self.header] = (self.folder/'current'/self.header).read_bytes()
        proposals = owners._proposals

        def choices(owner, files, report, image):
            inline, = proposals(owner, files, report, image)
            yield dict(inline, kind='combined')
            yield inline
            yield dict(kind='startup', reason='source only',
                       changes={self.source: b'#include <iostream>\n'+files[self.source]})

        result = {}
        with patch.object(owners, '_proposals', choices), \
                patch.object(owners.auto_startup, 'propose', return_value=None) as startup, \
                self.assertRaisesRegex(ReconError, 'no complete'):
            owners.attempt(*self.args, 1, result)
        self.assertEqual(self.compiles-self.start, 2)
        self.assertEqual([t['kind'] for t in result['trials']], ['source', 'startup'])
        seed = startup.call_args.args[2]
        self.assertTrue(seed[self.source].startswith(b'#include <iostream>'))
        self.assertEqual(seed[self.source].count(b'void A::'), 2)
        self.assertEqual(seed[self.header], self.args[3][self.header])

    def test_failed_build_counts_and_untried_sibling_remains_available(self):
        proposals = owners._proposals
        trial = owners.trial

        def choices(owner, files, report, image):
            yield from proposals(owner, files, report, image)
            if report['counts']['extra'] == 2:
                yield dict(kind='sibling', reason='alternative', changes={self.header: files[self.header]+b'\n'})

        def compare(config, image, owner, files, *args):
            if b'A::' not in files[self.source]:
                raise comparison.CompileError('fixture build failed')
            return trial(config, image, owner, files, *args)

        result = {}
        with patch.object(owners, '_proposals', choices), patch.object(owners, 'trial', compare), \
                self.assertRaisesRegex(ReconError, 'no complete'):
            owners.attempt(*self.args, 3, result)
        self.assertEqual([t['kind'] for t in result['trials']], ['source', 'extra', 'extra', 'sibling'])
        self.assertEqual(result['trials'][2]['state'], 'failed')
        self.assertEqual(result['trials'][-1]['counts']['extra'], 2)
