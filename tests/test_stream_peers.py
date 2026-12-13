from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import stream_peers as peers


def interface(name, parent='IBase'):
    return f'class {name} : public {parent}\n{{\npublic:\n    virtual int other() = 0;\n}};\n'


def concrete(name, parent, records='', fields='', ctor='();'):
    return f'''class {name} : public {parent}
{{
public:
{records}
    {name}{ctor}
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual int other();
    static IBase* create(unsigned int, IBase*);
private:
    /* omitted */ int m_refCount; // preserve
{fields}
}};
'''


class StreamPeers(unittest.TestCase):
    def setUp(self):
        texts = {
            'IFileSystem.h': (interface('IFileSystem')+interface('IArchiveHandler')+
                              interface('IFileManager', 'IFileSystem')),
            'FileManager.h': concrete('FileManager', 'IFileManager', fields='''    void* pVMT;
    struct MergeDirectory { int count; };
    std::list<MergeDirectory> m_dirs;
    bool byte42;'''),
            'FileChangeManager.h': interface('IFileChangeManager')+interface('IDirectoryChangeListener')+
                concrete('FileChangeManager', 'IFileChangeManager, public IDirectoryChangeListener',
                         '    struct File\n    {\n        long long when;\n    };',
                         '    std::vector<File> m_changes;'),
            'ZipArchive.h': concrete('ZipArchiveHandler', 'IArchiveHandler', ctor='() : m_refCount(1) {}'),
            'UnixFileSystem.h': concrete('UnixFileSystem', 'IFileSystem'),
            'BufferedStream.h': interface('IBufferedStream', 'IStream')+
                concrete('BufferedStream', 'IBufferedStream, public INonlinearStream, public IAsyncStream',
                         fields='    struct Buffer { int size; };\n    Buffer read, write;'),
        }
        self.files = {k: v.encode() for k, v in texts.items()}
        self.assertEqual(peers.PINS.keys(), self.files.keys())
        pins = {k: sha256(v).hexdigest() for k, v in self.files.items()}
        self.enterContext(patch.object(peers, 'PINS', pins))
        self.read = self.enterContext(patch.object(peers.type_inventory, 'headers',
                                                   return_value=('revision', self.files)))

    def test_declarations_only(self):
        text = peers.declarations(None)
        self.read.assert_called_once_with(None, 'Code/BF2/IO/File')
        self.assertEqual(text.count('static IBase* create(unsigned int, IBase*);'), 5)
        self.assertEqual(text.count('virtual void* queryInterface('), 5)
        self.assertEqual(text.count('int m_refCount;'), 5)
        self.assertEqual(text.count('virtual int other();'), 1)
        self.assertEqual(text.count('virtual int other() = 0;'), 1)
        for expected in ('#include <list>', '#include "../Core/SmartPtr.h"',
                         'IFileManager : public IFileSystem', 'public IDirectoryChangeListener',
                         'struct MergeDirectory', 'std::list<MergeDirectory> m_dirs;',
                         'int64_t when;', 'std::vector<File> m_changes;', 'm_refCount(1)',
                         'public INonlinearStream, public IAsyncStream', 'Buffer read, write;'):
            self.assertIn(expected, text)
        for excluded in ('::create', 'MemStream', 'byte42', 'pVMT', 'long long', '/*', '//'):
            self.assertNotIn(excluded, text)

    def test_each_header_required_and_pinned(self):
        for name, data in self.files.copy().items():
            self.files[name] += b'\n'
            with self.subTest(changed=name), self.assertRaisesRegex(ValueError, name):
                peers.declarations(None)
            del self.files[name]
            with self.subTest(missing=name), self.assertRaisesRegex(ValueError, name):
                peers.declarations(None)
            self.files[name] = data
