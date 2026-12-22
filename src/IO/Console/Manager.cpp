/* RECON: partial 33:4550 */ #line 1 "IO/Console/Manager.cpp"
 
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

 
void Manager::addObjectToObjectVecMap(Object* object)
/* RECON: different 33:33338 */ {
    m_objectsByType[object->m_type].push_back(object);
}

 
Object* Manager::getObject(const char* name, const char* type) const
/* RECON: different 33:39865 */ {
    __typeof__(getObjects(type)) objects = getObjects(type);
    if (objects)
        for (__typeof__(objects->begin()) it = objects->begin(); it != objects->end(); ++it)
            if (compareIgnoreCase(name, (*it)->m_name) == 0) return *it;
    return 0;
}

 
void Manager::unregisterObjects(std::vector<Object*>*)
{
}

 
 
Object* Manager::getObjectOfId(unsigned int id) const
/* RECON: different 33:50026 */ {
    const unsigned int group = id << 16;
    const unsigned int index = id & 0xffff;
    if (group < m_objectsInfo.size())
    {
        __typeof__(m_objectsInfo[group]->objects) objects = m_objectsInfo[group]->objects;
        if (index < objects->size())
            return (*objects)[index];
    }
    return 0;
}

 
Object* Manager::getFunctionObjectProperty(const char* name) const
/* RECON: different 33:58042 */ {
    const __typeof__(m_objectProperties.find(std::string(name))) entry = m_objectProperties.find(std::string(name));
    return entry == m_objectProperties.end() ? 0 : entry->second;
}

 
Object* Manager::getObjectProperty(const char* name) const
{
    return getFunctionObjectProperty(name);
}

 
const std::vector<Object*>* Manager::getObjects(const char* type) const
/* RECON: different 33:16700 */ {
    const __typeof__(m_objectsByType.find(type)) entry = m_objectsByType.find(type);
    return entry == m_objectsByType.end() ? 0 : &entry->second;
}

 
void Manager::registerNameForType(const char* type, const char* displayName)
/* RECON: different 33:50364 */ {
    m_namesForTypes[std::string(type)] = displayName;
}

 
 
 
 
const char* Manager::getNameForType(const char* type) const
/* RECON: different 33:45174 */ {
    const __typeof__(m_namesForTypes.find(std::string(type))) entry = m_namesForTypes.find(std::string(type));
    return entry == m_namesForTypes.end() ? 0 : entry->second;
}

 
Manager* manager = new Manager;

} } }
