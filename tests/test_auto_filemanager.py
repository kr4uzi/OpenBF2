"""Linux file manager drafts stay private and retain the measured size check."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import auto_filemanager as manager, comparison


HEADER = manager.HEADER
SETTINGS = 'src/Game/GameServer/ServerSettings.h'
RESERVED = 'src/Game/GameServer/ReservedSlots.cpp'
FILES = {
    'src/Core/IBase.h': b'class IBase { public: virtual int getRef() = 0; };\n',
    'src/IO/File/IFileSystem.h': b'class IFileManager : public IBase {};\n',
    HEADER: b'''class FileManager : public IFileManager
{
      void*           pVMT;
      int             m_refCount;
      bool            m_isLastFileOpenedFromArchive;
      bool            m_permitMountArchives;

      bool            byte42;
      bool            byte43;
};
typedef char check_sizeof_FileManager_____0x5C[(sizeof(FileManager) == 0x5C) ? 1 : -1];
''',
    SETTINGS: b'std::vector<std::string> m_nicks;\n',
    RESERVED: b'''void ReservedSlots::save(std::ostream& stream)
{
    for (const std::string& nick : m_nicks)
        stream << "nick" << nick << std::endl;
}
std::string ReservedSlots::list()
/* recon:slot_1_1 */ {
    std::string result;
    for (const std::string& nick : m_nicks)
    {
        result += nick;
        result += "\\n";
    }
    return result;
} /* end:slot_1_1 */
''',
}


class FileManager(unittest.TestCase):
    def setUp(self):
        for table in (manager._LAYOUT, manager._LOOPS):
            self.enterContext(patch.dict(table, {p: sha256(FILES[p]).hexdigest() for p in table}))

    def test_server_layout_with_one_vptr_and_implicit_tail_padding(self):
        files = {k: FILES[k] for k in manager._LAYOUT}
        result = manager.project(files)
        self.assertEqual(files[HEADER], FILES[HEADER])
        self.assertEqual({p for p in result if result[p] != files[p]}, {HEADER})
        comparison.style(result[HEADER].decode(), header=True)
        self.assertIn(b'public IFileManager\n{\n      int             m_refCount;', result[HEADER])
        self.assertIn(b'm_permitMountArchives;\n};', result[HEADER])
        self.assertIn(b'check_sizeof_FileManager_____0x44[(sizeof(FileManager) == 0x44) ? 1 : -1];',
                      result[HEADER])
        self.assertIs(manager.project(result), result)

    def test_both_nickname_loops_keep_body_boundaries_and_string_literals(self):
        after = manager.project(FILES)[RESERVED]
        self.assertEqual(after.count(b'std::vector<std::string>::const_iterator'), 2)
        self.assertEqual(after.count(b'it != m_nicks.end(); ++it'), 2)
        self.assertIn(b'stream << "nick" << *it << std::endl;', after)
        self.assertIn(b'result += *it;', after)
        self.assertIn(b'result += "\\n";', after)
        self.assertIn(b'/* recon:slot_1_1 */ {', after)
        self.assertIn(b'} /* end:slot_1_1 */', after)
        self.assertEqual(after.count(b'\n'), FILES[RESERVED].count(b'\n'))

    def test_changed_or_absent_pins_cannot_authorize_a_rewrite(self):
        for key in FILES:
            changed = FILES | {key: FILES[key] + b' '}
            missing = {p: data for p, data in FILES.items() if p != key}
            for files in (changed, missing):
                with self.subTest(key=key, missing=key not in files):
                    result = manager.project(files)
                    if key in manager._LAYOUT:
                        self.assertIs(result, files)
                    else:
                        self.assertEqual(result.get(RESERVED), files.get(RESERVED))
                        self.assertIn(b'sizeof(FileManager) == 0x44', result[HEADER])
