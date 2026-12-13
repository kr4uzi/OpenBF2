"""Declaration context for the isolated ModuleFile factory comparison."""
from hashlib import sha256
import re

from . import type_inventory


PINS = {
    'IFileSystem.h': 'eb6863bbf7ff080969bb7fcb88470d2a50bad1d11ad97e4aea8273b21b09f09e',
    'FileManager.h': '2f720923f1d22e25eef0be68dbccad797345b07fec24eb8287ad758f9b26496f',
    'FileChangeManager.h': 'e2e3cb38fce0656d554288a136054e54dd1d17bf52ca621d9d4431f1b169087b',
    'UnixFileSystem.h': '32d09775b677c7c3787a204eaefff65d133804266f8344b16a65f2fea5f88743',
    'ZipArchive.h': 'a563a1f9f49e48ef4e354f8a2790caa7c4e2f00dd1130949cf6cd4f402af1559',
    'BufferedStream.h': '47670ab586e411bd28dc8079d50cbb5a5321e501416755f9679b36de99000205',
}


def _declaration(text, name):
    start = text.index('class '+name+' : public ')
    return text[start:text.index('\n};', start)+3]


def _reduced(text, name):
    # Preserve direct bases, construction, IBase overrides and the members
    # used by sizeof. Peer vtables and unrelated operations are out of scope.
    head, public = _declaration(text, name).split('\n{\npublic:\n')
    public, private = public.split('\nprivate:\n')
    parts = [head, '{', 'public:']
    if name == 'FileChangeManager':
        records = public[public.index('    struct File\n'):public.index('    FileChangeManager();')]
        parts.append(records.rstrip().replace('long long', 'int64_t'))
    parts.extend(line for line in public.splitlines()
                 if line.strip().startswith(name+'()') or
                 re.match(r'    virtual \w+\*? +(?:addRef|getRef|release|queryInterface)\(', line))
    parts.extend(['    static IBase* create(unsigned int, IBase*);', 'private:'])
    # The compiler supplies the vptr and tail alignment in FileManager.
    parts.extend('    '+line.strip() for line in private.splitlines()
                 if re.search(r'\bm_\w+;$', line) or line.strip().startswith('struct MergeDirectory '))
    parts.append('};')
    return '\n'.join(parts)


def declarations(config):
    _, files = type_inventory.headers(config, 'Code/BF2/IO/File')
    headers = {}
    for name, pin in PINS.items():
        if name not in files or sha256(files[name]).hexdigest() != pin:
            raise ValueError('missing or changed factory peer '+name)
        text = re.sub(r'//[^\n]*|/\*.*?\*/', '', files[name].decode('utf-8-sig'), flags=re.S)
        headers[name] = '\n'.join(line.rstrip() for line in text.splitlines() if line.strip())
    parts = ['''#include <list>
#include <stdint.h>
#include "../Core/SmartPtr.h"

namespace dice { namespace hfe {
struct NoCaseStringCompare { bool operator()(const std::string&, const std::string&) const; };
namespace io {
class IArchive;
class IFileChangeListener;''']
    for path, names in [('IFileSystem.h', ('IFileSystem', 'IArchiveHandler', 'IFileManager')),
                        ('FileChangeManager.h', ('IFileChangeManager', 'IDirectoryChangeListener'))]:
        for name in names:
            parts.append(_declaration(headers[path], name).splitlines()[0]+' {};')
    for name in ('FileManager', 'FileChangeManager', 'UnixFileSystem', 'ZipArchiveHandler'):
        path = 'ZipArchive.h' if name == 'ZipArchiveHandler' else name+'.h'
        parts.append(_reduced(headers[path], name))
    for name in ('IBufferedStream', 'BufferedStream'):
        parts.append(_declaration(headers['BufferedStream.h'], name))
    parts.append('} } }\n')
    return '\n'.join(parts)
