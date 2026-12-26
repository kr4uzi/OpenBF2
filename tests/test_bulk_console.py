"""Generated console modules of the bulk corpus: which files are named by their path, and the saved result."""
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_console, bulk_console


PATH = 'Game/Tool/ModuleTool.cpp'
NAME = '_GLOBAL__N_Game_Tool_ModuleTool.cppAbCdEf'
SUFFIXES = {'Game_Tool_ModuleTool.cpp': 'AbCdEf'}


def owner(**changes):
    return dict(dict(anchor=None, file='ModuleTool.cpp', anonymous=NAME, deterministic=False,
                     namespace='dice::hfe::tool', classes={}), **changes)


class Named(unittest.TestCase):
    def test_a_module_file_named_by_its_reference_path_and_the_original_characters_is_accepted(self):
        self.assertEqual(bulk_console._named(owner(), PATH, SUFFIXES), owner(deterministic=True, source=PATH))

    def test_every_other_owner_stays_as_the_inventory_gave_it(self):
        for change, path, suffixes in (
                (dict(anchor=auto_console._PORTAL), PATH, SUFFIXES),
                (dict(file='Tool.cpp', anonymous='_GLOBAL__N_Game_Tool_Tool.cppAbCdEf'), 'Game/Tool/Tool.cpp',
                 {'Game_Tool_Tool.cpp': 'AbCdEf'}),
                ({}, 'Game/Tool/moduletool.cpp', {'Game_Tool_moduletool.cpp': 'AbCdEf'}),
                ({}, 'Game/Other/ModuleTool.cpp', {'Game_Other_ModuleTool.cpp': 'AbCdEf'}),
                ({}, PATH, {'Game_Tool_ModuleTool.cpp': 'AbCdEg'}),
                ({}, PATH, {}),
                ({}, '', SUFFIXES)):
            with self.subTest(change=change, path=path, suffixes=suffixes):
                given = owner(**change)
                self.assertIs(bulk_console._named(given, path, suffixes), given)


class Modules(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        (self.root/'original').write_bytes(b'program')
        self.config = SimpleNamespace(root=self.root, data=dict(reference=dict(commit='c')),
                                      original=lambda name: self.root/'original')
        self.owners = {'33:1': owner(), '33:2': owner(anchor=auto_console._PORTAL, deterministic=True,
                                                      file='ModulePortal.cpp'),
                       '33:3': owner(file='ModuleOther.cpp', anonymous=NAME.replace('Tool.cpp', 'Other.cpp')),
                       '33:4': owner()}
        self.calls = []

        def headers(config, sources):
            self.calls.append(sources)
            return 'revision', {}

        def expand(config, image, owner, selected, headers, bound):
            if owner['file'] == 'ModuleOther.cpp':
                raise KeyError('declaration')
            return owner['file'].encode(), {}
        for target, name, value in (
                (bulk_console.bulk_names, 'suffixes',
                 lambda image: dict(SUFFIXES, **{'Game_Tool_ModuleOther.cpp': 'AbCdEf'})),
                (bulk_console.auto_console_inventory, 'inventory', lambda config, image: self.inventory()),
                (bulk_console.auto_console, 'eligible', lambda owner: [1] if owner['deterministic'] else []),
                (bulk_console.type_inventory, 'headers', headers), (bulk_console.auto_console, 'expand', expand)):
            self.enterContext(patch.object(target, name, value))
        self.read = 0

    def inventory(self):
        self.read += 1
        return self.owners

    def test_each_module_takes_the_folder_of_its_source_and_the_name_of_its_record(self):
        sources = {'33:1': PATH, '33:2': 'Scene/Other.cpp', '33:3': 'Game/Tool/ModuleOther.cpp'}
        portal = auto_console._SOURCES[auto_console._PORTAL]
        expected = {'33:1': (PATH, 'ModuleTool.cpp'),
                    '33:2': (str(Path(portal).with_name('ModulePortal.cpp')), 'ModulePortal.cpp')}
        self.assertEqual(bulk_console.modules(self.config, None, sources), expected)
        # A module which lacks a declaration is left out. A record without a reference source is not tried.
        self.assertEqual(self.calls, [[path, 'Core/ModuleRegistry.cpp']
                                      for path in (PATH, portal, 'Game/Tool/ModuleOther.cpp')])

    def test_the_result_is_reused_until_a_source_path_changes(self):
        sources = {'33:1': PATH}
        first = bulk_console.modules(self.config, None, sources)
        self.assertEqual((bulk_console.modules(self.config, None, sources), self.read), (first, 1))
        self.assertEqual(sorted(bulk_console.modules(self.config, None, {'33:4': PATH})), ['33:2', '33:4'])
        self.assertEqual(self.read, 2)


if __name__ == '__main__':
    unittest.main()
