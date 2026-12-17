"""Project the pinned file manager draft for the Linux IA-32 server."""
from hashlib import sha256


HEADER = 'src/IO/File/FileManager.h'
_LAYOUT = {
    HEADER: '9791f0417c814db4ad314310540c156f386072d8333f2070dc460426a7726bfb',
    'src/IO/File/IFileSystem.h': '34eb2e61f6b6c2f8d7022d271a35785aab8bed261e1a0d70200a1d7c1c90e4b8',
    'src/Core/IBase.h': '4ac4a8ca66211665722d45c8c952e632edfac3dab070deb2d59387aec2cdeff0',
}
_RESERVED = 'src/Game/GameServer/ReservedSlots.cpp'
_LOOPS = {
    _RESERVED: 'ef8cccf89d8de4919bbd5d85a603aa27e6ce4cc6200a69373a02e28130e6b4af',
    'src/Game/GameServer/ServerSettings.h': 'bac5213f45efe869e0d9ab9213c839186720ae23deb6d36950cec808a31fde0b',
}


def _pinned(files, pins):
    return all(name in files and sha256(files[name]).hexdigest() == pin for name, pin in pins.items())


def project(files):
    """Return a derived draft without modifying the failed enrollment."""
    if not _pinned(files, _LAYOUT):
        return files
    # FileManager::create at 0x084fd7e0 requests 0x44 bytes. The constructor
    # at 0x08483af0 writes the inherited vptr at 0 and the count at 4.
    # The two observed flags are at 0x40 and 0x41. Leave tail padding implicit.
    header = files[HEADER].replace(b'      void*           pVMT;\n', b'')
    header = header.replace(b'\n      bool            byte42;\n      bool            byte43;\n', b'')
    header = header.replace(b'check_sizeof_FileManager_____0x5C[(sizeof(FileManager) == 0x5C)',
                            b'check_sizeof_FileManager_____0x44[(sizeof(FileManager) == 0x44)')
    result = files | {HEADER: header}
    if _pinned(files, _LOOPS):
        # ReservedSlots::save (0x080ba4e0) and list (0x080baa60) both step
        # by one string and compare against the vector end on each iteration.
        source = files[_RESERVED].replace(
            b'for (const std::string& nick : m_nicks)',
            b'for (std::vector<std::string>::const_iterator it = m_nicks.begin(); it != m_nicks.end(); ++it)')
        source = source.replace(b' << nick << ', b' << *it << ')
        result[_RESERVED] = source.replace(b'result += nick;', b'result += *it;')
    return result
