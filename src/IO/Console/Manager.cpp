/* RECON: partial 33:4550 */ #line 1 "IO/Console/Manager.cpp"
#include <iostream>
#include "Manager.h"
#include "Object.h"
#include "Wrapper.h"
#include "../../Core/ConsoleObjects.h"
#include "../../Core/StringUtil.h"

namespace dice { namespace hfe { namespace console {

 
 
 
Manager::Manager() {}

 
 
Manager::~Manager() {}

 
void Manager::registerObjects(std::vector<Object*>* objects, const char* metadata0, const char* metadata4)
/* RECON: different 33:36262 */ {
    ObjectsInfo init = { metadata0, metadata4, objects };
    ObjectsInfo* info = new ObjectsInfo(init);
    m_objectsInfo.push_back(info);
    const unsigned int group = static_cast<unsigned int>(m_objectsInfo.size() - 1);
    std::list<ConsoleObject*> wrappers;
    unsigned int index = 0;
    for (__typeof__(objects->begin()) it = objects->begin(); it != objects->end(); ++it, ++index)
    {
        Object* object = *it;
        object->m_id = (group >> 16) + index;
        addObjectToObjectVecMap(object);
        const unsigned int flags = object->getFlags();
        if (!(flags & 4)) wrappers.push_back(new Wrapper(object));
        else if (!(flags & 1)) m_objectProperties[std::string(object->getReturnObjectName())] = object;
    }
    mainConsoleObjects->registerConsoleObjects(wrappers);
}

 
void Manager::unregisterObjects(std::vector<Object*>*)
{
}

 
Object* Manager::getObjectOfId(unsigned int id) const
/* RECON: different 33:50026 */ {
    const unsigned int group = id << 16;
    const unsigned int index = id & 0xffff;
    if (group >= m_objectsInfo.size())
        return 0;
    std::vector<Object*>* objects = m_objectsInfo[group]->objects;
    if (index >= objects->size())
        return 0;
    return (*objects)[index];
}

 
void Manager::registerNameForType(const char* type, const char* displayName)
{
    m_namesForTypes[type] = displayName;
}

 
 
const char* Manager::getNameForType(const char* type) const
{
    std::map<std::string, const char*, NoCaseStringCompare>::const_iterator entry = m_namesForTypes.find(std::string(type));
    return entry != m_namesForTypes.end() ? entry->second : 0;
}

 
Object* Manager::getFunctionObjectProperty(const char* name) const
{
    std::map<std::string, Object*, NoCaseStringCompare>::const_iterator entry = m_objectProperties.find(std::string(name));
    return entry != m_objectProperties.end() ? entry->second : 0;
}

 
Object* Manager::getObjectProperty(const char* name) const
{
    return getFunctionObjectProperty(name);
}

 
void Manager::addObjectToObjectVecMap(Object* object)
{
    const char* type = object->m_type;
    std::map<const char*, std::vector<Object*>, NoCaseCharPtrCompare>::iterator entry = m_objectsByType.find(type);
    if (entry != m_objectsByType.end())
        entry->second.push_back(object);
    else
        m_objectsByType[type].push_back(object);
}

 
const std::vector<Object*>* Manager::getObjects(const char* type) const
{
    std::map<const char*, std::vector<Object*>, NoCaseCharPtrCompare>::const_iterator entry = m_objectsByType.find(type);
    if (entry == m_objectsByType.end())
        return 0;
    return &entry->second;
}

 
 
 
 
Object* Manager::getObject(const char* name, const char* type) const
{
    const std::vector<Object*>* objects = getObjects(type);
    if (!objects)
        return 0;
    for (std::vector<Object*>::const_iterator it = objects->begin(); it != objects->end(); ++it)
        if (compareIgnoreCase(name, (*it)->m_name) == 0) return *it;
    return 0;
}

 
Manager* manager = new Manager;

} } }
static int stub_end(int*) /* RECON: stub 33:4555 */ { int a[40]; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
