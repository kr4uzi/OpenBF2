/* RECON: partial 33:4557 */ #line 1 "IO/Console/ObjectWrapper.cpp"
 
#include "ObjectWrapper.h"
#include <cstring>
namespace dice { namespace hfe { namespace console {
 
ObjectWrapper::ObjectWrapper(ConsoleObject* binding)
/* RECON: different 33:63695 33:67087 */ {
    const char* name = binding->getFunctionName();
    const char* type = binding->getObjectName();
    m_name = name;
    m_binding = binding;
    m_type = type;
}
 
ObjectWrapper::~ObjectWrapper() /* RECON: different 33:20753 33:39811 33:59423 */ { delete m_binding; }
 
int ObjectWrapper::executeBinary(unsigned char* data, int count, std::string* result, void*) const
/* RECON: different 33:44800 */ {
    std::string args[10];
    int bytes = 0;
    for (int i = 0; i < count; ++i)
    {
        args[i].assign(reinterpret_cast<char*>(data + bytes));
        bytes += static_cast<int>(args[i].size()) + 1;
    }
    *result = m_binding->execute(args, count);
    return bytes;
}
 
int ObjectWrapper::compile(std::string* args, int count, unsigned char* data) const
{
    int bytes = 0;
    for (int i = 0; i < count; ++i)
    {
        const unsigned int size = static_cast<unsigned int>(args[i].size()) + 1;
        std::memcpy(data + bytes, args[i].c_str(), size);
        bytes += size;
    }
    return bytes;
}
 
int ObjectWrapper::getMaxNumArgs() const { return m_binding->getMaxNoArgs(); }
int ObjectWrapper::getMinNumArgs() const { return m_binding->getMinNoArgs(); }
 
unsigned int ObjectWrapper::getFlags() const
/* RECON: different 33:34114 */ {
    unsigned int flags = m_binding->hasReturnValue() ? 0x40 : 0x60;
    const int type = m_binding->getType();
    if (type == 1) flags |= 0x1a;
    else if (type == 2) flags |= 0x0a;
    else if (type == 3) flags |= 0x12;
    return flags;
}
 
const char* ObjectWrapper::getArgTypeName(int index) const
{
    return index == 0 ? m_binding->getReturnType() : m_binding->getArgType(index - 1);
}
} } }
