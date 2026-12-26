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
        for name, text in {'src/A/Kit.cpp': '#line 1 "A/kit.cpp"\nint f() { return 1; }\n', 'src/A/Kit.h': 'int f();\n',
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
            # The original record of the first unit spells its name in lower case.
            units[key] = dict(record=f'9:{n}', name=name, path=name.replace('Kit', 'kit'), set='cpp', origin='reference')
            builds[key] = dict(status='ok', folder=self.root/'objects'/key)
            scores[key] = [['f', n, 10, state, 100]]
        closure = lambda name: {name, 'src/A/Kit.h'} if name == 'src/A/Kit.cpp' else {name}
        self.snapshot = SimpleNamespace(units=units, builds=builds, scores=scores, corpus=SimpleNamespace(
            root=self.tree, closure=closure, profile=dict(sets=sets)))
        for target in (patch.object(bulk_install, 'examine', return_value={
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
        self.assertTrue((self.root/'src/A/kit.cpp').read_text().startswith('#line 1 "A/kit.cpp"'))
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
        self.write(self.tree/'src/a/kit.cpp', 'int g();\n')
        self.snapshot.units['two'].update(name='src/a/kit.cpp', path='src/a/kit.cpp')
        with self.assertRaisesRegex(ReconError, 'only in case'):
            self.install()

    def test_two_sources_are_never_installed_under_one_name(self):
        self.snapshot.units['two'].update(path='src/A/kit.cpp')
        with self.assertRaisesRegex(ReconError, 'two sources would be installed as src/A/kit.cpp'):
            self.install()

    def module(self, size):
        """A generated module of the second record beside its reference source."""
        self.write(self.tree/'console/A/Big.cpp', 'int module() { return 1; }\n')
        self.write(self.root/'objects/module/unit.o', 'module')
        self.snapshot.units['module'] = dict(record='9:2', name='console/A/Big.cpp', path='src/A/Big.cpp', set='cpp',
                                             origin='console', seed='12345678')
        self.snapshot.builds['module'] = dict(status='ok', folder=self.root/'objects/module')
        self.snapshot.scores['module'] = [['module', 20, size, 'exact', 100], ['open', 21, 90, 'different', 80]]

    def test_a_record_takes_the_unit_with_more_exact_bytes(self):
        self.module(11)
        self.assertEqual(bulk_install.selected(self.snapshot), {'9:1': 'one', '9:2': 'module', '9:3': 'three'})
        files, units, keys = bulk_install.plan(self.config, self.snapshot)
        self.assertEqual(files, {'src/A/kit.cpp': 'src/A/Kit.cpp', 'src/A/Kit.h': 'src/A/Kit.h',
                                 'src/A/Big.cpp': 'console/A/Big.cpp'})
        self.assertEqual(units['9:2'], dict(kind='source', name='Big.cpp', source='src/A/Big.cpp', option_set='cpp',
                                            seed='12345678'))
        self.assertEqual(keys, ['one', 'module'])

    def test_the_unit_of_a_generated_main_source_is_not_installed(self):
        key = 'reference:9:5'
        self.snapshot.units[key] = dict(record='9:5', name='src/A/Made.cpp', path='src/A/Made.cpp', set='cpp',
                                        origin='reference')
        self.snapshot.builds[key] = dict(status='ok', folder=self.root/'objects/one')
        self.snapshot.scores[key] = [['m', 5, 10, 'exact', 100]]
        # The unit of a source which is the main source of its record is installed like a listed one.
        self.write(self.tree/'src/A/Own.cpp', 'int own() { return 1; }\n')
        self.write(self.root/'objects/own/unit.o', 'own')
        self.snapshot.units['reference:9:6'] = dict(record='9:6', name='src/A/Own.cpp', path='src/A/Own.cpp', set='cpp',
                                                    origin='reference')
        self.snapshot.builds['reference:9:6'] = dict(status='ok', folder=self.root/'objects/own')
        self.snapshot.scores['reference:9:6'] = [['own', 6, 10, 'exact', 100]]
        self.snapshot.corpus.joined = {
            '9:5': dict(kind='C', main='A/Made.cpp', sources=[dict(source='A/Open.cpp', place='after', address=5)]),
            '9:6': dict(kind='B', sources=[dict(source='A/Own.cpp', place='main', address=6)]),
            '9:1': dict(kind='A', sources=[dict(source='A/Big.cpp', place='after', address=1)])}
        self.assertNotIn('9:5', bulk_install.selected(self.snapshot))
        self.assertEqual(bulk_install.selected(self.snapshot)['9:6'], 'reference:9:6')
        files, units, keys = bulk_install.plan(self.config, self.snapshot)
        self.assertEqual((sorted(units), keys), (['9:1', '9:2', '9:6'], ['one', 'two', 'reference:9:6']))
        self.assertNotIn('src/A/Made.cpp', files)
        self.assertEqual(files['src/A/Own.cpp'], 'src/A/Own.cpp')
        # The switch lets them in.
        with patch.object(bulk_install.bulk_join, 'INSTALL_GENERATED', True):
            self.assertEqual(bulk_install.selected(self.snapshot)['9:5'], key)

    def test_a_record_keeps_its_reference_source_when_the_module_has_no_more(self):
        self.module(10)
        self.assertEqual(bulk_install.selected(self.snapshot)['9:2'], 'two')
        files, units, keys = bulk_install.plan(self.config, self.snapshot)
        self.assertEqual((files['src/A/Big.cpp'], keys), ('src/A/Big.cpp', ['one', 'two']))
        self.assertNotIn('seed', units['9:2'])

    def test_a_module_is_installed_in_the_place_of_its_record_and_marked(self):
        self.module(11)
        with patch.object(bulk_install.bulk_marks, 'source', return_value={
                'console/A/Big.cpp': {13: '/* RECON: different 9:8 */'}}) as marks:
            self.install()
        self.assertEqual(marks.call_args.args[1:], (['one', 'module'], ['console/A/Big.cpp', 'src/A/Kit.cpp', 'src/A/Kit.h']))
        self.assertEqual((self.root/'src/A/Big.cpp').read_text(), '/* RECON: partial 9:2 */ int module() '
                         '/* RECON: different 9:8 */ { return 1; }\n/* RECON: missing 9:7 A::run */\n')
        self.assertFalse((self.root/'console').exists())

    def compare(self, built, measured):
        """compile_installed for the second record, whose production object has the name `built`."""
        manifest = dict(units=[dict(unit='9:2', status='built', object='built.o', option_set='cpp')])
        images = {'built.o': image(ANONYMOUS % built), str(self.root/'objects/module/unit.o'): image(ANONYMOUS % measured)}
        with patch.object(bulk_install.comparison, 'source_inputs', return_value={}), \
                patch.object(bulk_install.auto_build, 'installed', return_value=manifest), \
                patch.object(bulk_install.ELF, 'read', side_effect=lambda path: images[str(path)]):
            return bulk_install.compile_installed(self.config, self.snapshot)

    def test_the_measured_object_of_a_record_is_the_one_installed(self):
        self.module(11)
        self.assertEqual(self.compare('a9uMva', 'a9uMva'), dict(built=1, failed=[], different=[]))

    def test_a_seeded_object_must_repeat_the_original_part_of_anonymous_names(self):
        self.module(11)
        self.assertEqual(self.compare('Zz9Qqb', 'a9uMva')['different'], ['9:2'])
        # Without a seed the compiler draws that part at random.
        del self.snapshot.units['module']['seed']
        self.assertEqual(self.compare('Zz9Qqb', 'a9uMva')['different'], [])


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
        content = bulk_install._content
        self.assertEqual(content(image(ANONYMOUS % 'B30Gta')), content(image(ANONYMOUS % 'M2Lc3a')))
        self.assertNotEqual(content(image(ANONYMOUS % 'B30Gta')), content(image(ANONYMOUS % 'B30Gta', b'c0de')))
        self.assertNotEqual(content(image('_ZN1a1fEv')), content(image('_ZN1b1fEv')))

    def test_a_seeded_object_keeps_the_whole_anonymous_names(self):
        content = lambda image: bulk_install._content(image, seeded=True)
        self.assertEqual(content(image(ANONYMOUS % 'B30Gta')), content(image(ANONYMOUS % 'B30Gta')))
        self.assertNotEqual(content(image(ANONYMOUS % 'B30Gta')), content(image(ANONYMOUS % 'M2Lc3a')))
        # Type names in the data carry the namespace name too.
        data = (ANONYMOUS % 'B30Gta').encode()
        self.assertNotEqual(content(image('_ZN1a1fEv', data)), content(image('_ZN1a1fEv', data.replace(b'B30', b'M2L'))))


ANONYMOUS = '_ZN42_GLOBAL__N__checkout_src_a.cpp%s1fEv'


def image(name, data=b'code'):
    """An object with one section and one function symbol."""
    section = SimpleNamespace(name='.text', kind=1, flags=6, offset=0, size=len(data))
    symbol = SimpleNamespace(name=name, value=0, size=4, kind=2, binding=1, section=1)
    return SimpleNamespace(data=data, sections=[section], symtab=[symbol])


if __name__ == '__main__':
    unittest.main()
