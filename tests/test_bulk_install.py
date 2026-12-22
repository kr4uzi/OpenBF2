import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_install, remote
from recon.config import ReconError


class Install(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name).resolve()
        self.tree = self.root/'state/bulk/tree'
        for name, text in {'src/A/Kit.cpp': '#line 1 "A/Kit.cpp"\nint f() { return 1; }\n', 'src/A/Kit.h': 'int f();\n',
                           'src/A/Big.cpp': 'int g() { return 1; }\n', 'src/A/Open.cpp': 'int h() { return 1; }\n'}.items():
            self.write(self.tree/name, text)
        for key in ('one', 'two', 'three'):
            self.write(self.root/'objects'/key/'unit.o', key)
        self.write(self.root/'targets'/bulk.PROGRAM/'build.json', json.dumps(dict(
            version=1, defaults={}, option_sets=dict(old=dict(kit='k', compiler='c', options=[], includes=[])), units={
                '9:1': dict(kind='source', name='kit.cpp', source='src/A/Old.cpp', option_set='old'),
                '9:4': dict(kind='library', name='crt.c', source='', input='/crt.o', option_set='old')})))
        self.config = SimpleNamespace(root=self.root, original=lambda name: self.root/'original')
        self.write(self.root/'original', 'program')
        sets = dict(cpp=dict(kit='k', compiler='c', options=['-O2'], includes=['src']))
        units, builds, scores = {}, {}, {}
        for n, (key, name, state) in enumerate((('one', 'src/A/Kit.cpp', 'exact'), ('two', 'src/A/Big.cpp', 'exact'),
                                                ('three', 'src/A/Open.cpp', 'different')), 1):
            units[key] = dict(record=f'9:{n}', name=name, set='cpp', origin='reference')
            builds[key] = dict(status='ok', folder=self.root/'objects'/key)
            scores[key] = [['f', n, 10, state, 100]]
        closure = lambda name: {name, 'src/A/Kit.h'} if name == 'src/A/Kit.cpp' else {name}
        self.snapshot = SimpleNamespace(units=units, builds=builds, scores=scores, corpus=SimpleNamespace(
            root=self.tree, closure=closure, profile=dict(sets=sets)))
        names = {1: 'kit.cpp', 2: 'Big.cpp', 3: 'Open.cpp', 4: 'crt.c'}
        image = SimpleNamespace(symtab=[SimpleNamespace(table=9, index=n, name=v, kind=4) for n, v in names.items()])
        for target in (patch.object(bulk_install.ELF, 'read', return_value=image),
                       patch.object(bulk_install, 'examine', return_value={
                           '9:1': dict(reason='', complete=True, missing=[]),
                           '9:2': dict(reason='bound exceeded', complete=False, missing=[['9:7', '_ZN1A3runEv']])}),
                       patch.object(bulk_install.bulk_marks, 'source', return_value={'src/A/Big.cpp': {8: '/* RECON: different 9:6 */'}})):
            target.start()
            self.addCleanup(target.stop)

    def write(self, path, text):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def install(self):
        return bulk_install.install(self.config, self.snapshot)

    def names(self):
        return sorted(p.relative_to(self.root/'src').as_posix() for p in (self.root/'src').rglob('*') if p.is_file())

    def test_unfinished_files_are_marked_and_finished_files_are_not(self):
        self.install()
        self.assertEqual((self.root/'src/A/Big.cpp').read_text(), '/* RECON: partial 9:2 */ int g() '
                         '/* RECON: different 9:6 */ { return 1; }\n/* RECON: missing 9:7 A::run */\n')
        self.assertNotIn('RECON', (self.root/'src/A/kit.cpp').read_text()+(self.root/'src/A/Kit.h').read_text())

    def test_exact_units_and_their_headers_are_installed_under_the_original_name(self):
        self.write(self.root/'src/A/Kit.cpp', 'older spelling\n')
        result = self.install()
        self.assertEqual(self.names(), ['A/Big.cpp', 'A/Kit.h', 'A/kit.cpp'])
        self.assertTrue((self.root/'src/A/kit.cpp').read_text().startswith('#line 1 "A/Kit.cpp"'))
        self.assertEqual((result['files'], result['changed']), (3, 3))

    def test_only_measurable_units_are_mapped_and_others_are_kept(self):
        result = self.install()
        desc = json.loads((self.root/'targets'/bulk.PROGRAM/'build.json').read_text())
        self.assertEqual(sorted(desc['units']), ['9:1', '9:4'])
        self.assertEqual(desc['units']['9:1'], dict(kind='source', name='kit.cpp', source='src/A/kit.cpp', option_set='cpp'))
        self.assertEqual(sorted(desc['option_sets']), ['cpp', 'old'])
        self.assertEqual(result['unmeasured'], {'9:2': 'src/A/Big.cpp'})

    def test_a_file_edited_by_hand_is_never_replaced(self):
        self.install()
        self.write(self.root/'src/A/Kit.h', 'int f(); // edited\n')
        with self.assertRaisesRegex(ReconError, 'A/Kit.h'):
            self.install()
        self.assertEqual((self.root/'src/A/Kit.h').read_text(), 'int f(); // edited\n')

    def test_only_files_of_an_earlier_installation_are_removed(self):
        self.install()
        self.write(self.root/'src/A/Mine.h', 'int mine;\n')
        del self.snapshot.units['two']
        with patch.object(bulk_install, 'examine', return_value={r: dict(reason='', complete=True, missing=[]) for r in ('9:1', '9:2')}):
            result = self.install()
        self.assertEqual((self.names(), result['removed'], result['changed']), (['A/Kit.h', 'A/Mine.h', 'A/kit.cpp'], 1, 0))

    def test_names_which_differ_only_in_case_are_refused(self):
        self.snapshot.units['two']['name'] = 'src/A/KIT.cpp'
        self.snapshot.units['two']['record'] = '9:1'
        self.write(self.tree/'src/a/kit.cpp', 'int g();\n')
        self.snapshot.units['two']['name'] = 'src/a/kit.cpp'
        with self.assertRaisesRegex(ReconError, 'only in case'):
            self.install()


class Build(unittest.TestCase):
    def test_support_headers_without_a_suffix_reach_the_compiler(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            for name in ('include/cstdint', 'include/python/Python.h', 'src/a.cpp', 'src/notes', 'src/a.txt'):
                (root/name).parent.mkdir(parents=True, exist_ok=True)
                (root/name).write_text('x')
            self.assertEqual(sorted(remote.source_files(SimpleNamespace(root=root), root)),
                             ['sources/include/cstdint', 'sources/include/python/Python.h', 'sources/src/a.cpp'])

    def test_only_the_random_part_of_anonymous_names_is_ignored(self):
        def image(name, data):
            section = SimpleNamespace(name='.text', kind=1, flags=6, offset=0, size=len(data))
            symbol = SimpleNamespace(name=name, value=0, size=4, kind=2, binding=1, section=1)
            return bulk_install._content(SimpleNamespace(data=data, sections=[section], symtab=[symbol]))
        name = '_ZN42_GLOBAL__N__checkout_src_a.cpp%s1fEv'
        self.assertEqual(image(name % 'B30Gta', b'code'), image(name % 'M2Lc3a', b'code'))
        self.assertNotEqual(image(name % 'B30Gta', b'code'), image(name % 'B30Gta', b'c0de'))
        self.assertNotEqual(image('_ZN1a1fEv', b'code'), image('_ZN1b1fEv', b'code'))


if __name__ == '__main__':
    unittest.main()
