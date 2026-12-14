"""Source hypotheses for the already measured registry and stream units."""


def apply(sources, exploratory):
    """Modify only the supplied diagnostic snapshot, preserving full units."""
    def replace(file, old, new, count=1):
        if sources[file].count(old) != count:
            raise ValueError('unexpected reference text in '+file+' for '+old)
        sources[file] = sources[file].replace(old, new)

    header = 'Animation/BoneAnimation/BoneManager.h'
    source = 'Animation/BoneAnimation/BoneManager.cpp'
    # No standalone constructor in the executable. The singleton and its
    # guard have the same function-local name in the original symbol table.
    replace(header, '    BoneManager();',
            '    BoneManager() : m_invalidName("Invalid bone name index") {}')
    replace(source, '''// Initializes an empty bone registry and its fallback name.

BoneManager::BoneManager()
    : m_invalidName("Invalid bone name index")
{
}

''', '')
    replace(source, 'static BoneManager instance;\n    return instance;',
            'static BoneManager boneManager;\n    return boneManager;')

    # The original exports non-const methods. Both lookups compare signed
    # short indices and use the string overload, avoiding conversion to C strings.
    for signature in ('getBoneNameIndex(const std::string& name)', 'getBoneName(short index)', 'debugInfo()'):
        for file in (header, source):
            replace(file, signature+' const', signature)
    replace(source, 'for (size_t i = 0; i < m_names.size(); ++i)\n    {\n        if (hfe::compareIgnoreCase(name.c_str(), m_names[i].c_str()) == 0)',
            'for (short i = 0; i < static_cast<short>(m_names.size()); ++i)\n    {\n        if (hfe::compareIgnoreCase(name, m_names[i]) == 0)', 2)
    replace(source, 'return static_cast<int>(m_names.size()) - 1;',
            'return static_cast<short>(m_names.size() - 1);')
    replace(source, 'for (size_t i = 0; i < m_names.size(); ++i)',
            'for (int i = 0; i < static_cast<int>(m_names.size()); ++i)')

    if not exploratory:
        return
    # The stream destructor calls delete[] without restoring two base
    # vtable pointers. Test implicit destructors throughout that base chain.
    base = 'Core/IBase.h'
    start = sources[base].index('\nprotected:')
    end = sources[base].index('\n};', start)
    replace(base, sources[base][start:end], '')
    replace(base, 'and nonvirtual destructor.', 'and implicit destructor.')
    for file, classes in [('IO/Stream/IStream.h', ('IStream', 'INonlinearStream')),
                          ('IO/Stream/MemStream.h', ('IMemMapStream', 'IMemStream', 'IAsyncStream'))]:
        for name in classes:
            replace(file, '\nprotected:\n    ~'+name+'() {}\n', '')
