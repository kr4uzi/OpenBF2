/* RECON: partial 33:4569 */ #line 1 "IO/Console/Wrapper.cpp"
#include <iostream>
#include "Wrapper.h"
#include "Manager.h"
namespace dice { namespace hfe { namespace console {
 
Wrapper::~Wrapper() /* RECON: different 33:27741 33:37008 33:41925 */ { delete m_object; }
 
void* Wrapper::getActiveObject() const
{
    if (m_object->getFlags() & 1)
    {
        Object* property = manager->getObjectProperty(m_object->m_type);
        if (!property)
            return 0;
        if (property->getFlags() & 1)
            return 0;
        return property->getReturnObjectPtr(0);
    }
    return 0;
}
 
bool Wrapper::isActive() const
{
    if (!(m_object->getFlags() & 1)) return true;
    void* object = getActiveObject();
    if (m_object->applyConverter(object)) return true;
    return object != 0;
}
 
std::string Wrapper::execute(std::string* args, int count) { return m_object->execute(args, count, 0); }
 
int Wrapper::getType() const
/* RECON: different 33:21625 */ {
    const unsigned int flags = m_object->getFlags();
    if ((flags & 0x18) == 0x18) return 1;
    if (flags & 8) return 2;
    return (flags & 0x10) ? 3 : 0;
}
 
const char* Wrapper::getReturnType() const
{
    const char* name = manager->getNameForType(m_object->getArgTypeName(0));
    return name ? name : m_object->getArgTypeName(0);
}
const char* Wrapper::getArgType(int index) const
{
    const char* name = manager->getNameForType(m_object->getArgTypeName(index + 1));
    return name ? name : m_object->getArgTypeName(index + 1);
}
 
void* Wrapper::getObject() const { return m_object; }
const char* Wrapper::getObjectName() const { return m_object->m_type; }
const char* Wrapper::getFunctionName() const { return m_object->m_name; }
int Wrapper::getAccess() const { return 0; }
unsigned char Wrapper::getCategory() const { return 0; }
int Wrapper::getMinNoArgs() const { return m_object->getMinNumArgs(); }
int Wrapper::getMaxNoArgs() const { return m_object->getMaxNumArgs(); }
bool Wrapper::hasRange() const { return false; }
 
std::pair<const void*, const void*> Wrapper::getRange() const { return std::pair<const void*, const void*>(0, 0); }
std::pair<std::string, std::string> Wrapper::getRangeAsString() const
/* RECON: different 33:55051 */ {
    std::string first("");
    std::string second("");
    return std::pair<std::string, std::string>(first, second);
}
static int stub_17(int*) /* RECON: stub 33:55051 */ { int a[40]; a[0] = 0; a[1] = 0; stub_17(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_17(a); } return x+y+z; } std::string Wrapper::getDeltaAsString() const { return std::string(); }
bool Wrapper::hasReturnValue() const { return !(m_object->getFlags() & 0x20); }
 
bool Wrapper::isDynamic() const { return false; }
bool Wrapper::isSetGet() const { return false; }
bool Wrapper::hasBundledType() const { return false; }
std::string Wrapper::getTypeDescription() const { return ""; }
} } }
