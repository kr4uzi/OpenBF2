#line 1 "Core/ConsoleObjects.cpp"
 

 
#include <iostream>

#include "ConsoleObjects.h"

#include <string.h>      

namespace dice {
namespace hfe {

namespace {

 
inline bool prefixMatchesNoCase(const char* s, const char* prefix, size_t n)
{
#ifdef _MSC_VER
    return _strnicmp(s, prefix, n) == 0;
#else
    return strncasecmp(s, prefix, n) == 0;
#endif
}

 
 
inline std::string registryKey(const ConsoleObject* object)
{
    return std::string(object->getObjectName()) + std::string(object->getFunctionName());
}

}  

 
 
 
 
 
 
ConsoleObjects::ConsoleObjects()
{
}

 
 
bool ConsoleObjects::registerConsoleObjects(ConsoleObjectList& objects)
{
    for (ConsoleObjectList::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        ConsoleObject* object = *it;

        m_consoleObjectMap.insert(std::make_pair(registryKey(object), object));
        m_consoleObjects.insert(m_consoleObjects.end(), object);
    }

    return true;    
}

 
 
 
bool ConsoleObjects::unregisterConsoleObjects(ConsoleObjectList& objects)
{
    for (ConsoleObjectList::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        ConsoleObject* object = *it;

        m_consoleObjectMap.erase(registryKey(object));

         
         
         
        ConsoleObjectList::iterator found = m_consoleObjects.begin();
        while (found != m_consoleObjects.end() && *found != object)
            ++found;

        if (found != m_consoleObjects.end())
            m_consoleObjects.erase(found);
    }

    return true;
}

 
 
 
const ConsoleObjects::ConsoleObjectList& ConsoleObjects::getConsoleObjects() const
{
    return m_consoleObjects;
}

 
 
 
 
 
 
 
ConsoleObject* ConsoleObjects::findInMultiMap(const std::string& key)
{
    std::multimap<std::string, ConsoleObject*, NoCaseStringCompare>::iterator it =
        m_consoleObjectMap.lower_bound(key);
    const std::multimap<std::string, ConsoleObject*, NoCaseStringCompare>::iterator end =
        m_consoleObjectMap.upper_bound(key);

    for (; it != end; ++it)
    {
        ConsoleObject* object = it->second;
        if (object->isActive())
            return object;
    }

    return 0;
}

 
 
 
 
 
 
 
ConsoleObject* ConsoleObjects::getConsoleObject(const std::string& objectName,
                                                const std::string& methodName)
{
    ConsoleObject* object = findInMultiMap(objectName + methodName);

    if (object == 0 && prefixMatchesNoCase(methodName.c_str(), "get", 3))
    {
         
         
         
         
        const std::string bare = methodName.substr(3);

        object = findInMultiMap(objectName + bare);
        if (object != 0 && object->getType() != 1 && object->getType() != 3)
            object = 0;
    }

    if (object == 0 && prefixMatchesNoCase(methodName.c_str(), "set", 3))
    {
        const std::string bare = methodName.substr(3);

        object = findInMultiMap(objectName + bare);
        if (object != 0 && object->getType() != 1 && object->getType() != 2)
            object = 0;
    }

    return object;
}

 
 
 
bool ConsoleObjects::registerTypeConversion(const std::string& from, const std::string& to)
{
    return m_typeConversions.insertUnique(from, to);
}

 

 
 
 
 
 
 
std::string ConsoleObjects::typeAsString(const std::string& type) const
{
    std::string converted;

    if (m_typeConversions.get(type, converted))
        return converted;

    return type;
}

 
 
 
 
 
#if !defined(BF2_IMAGE_AIDLL)
namespace {
ConsoleObjects g_mainConsoleObjects;       
}

ConsoleObjects* mainConsoleObjects = &g_mainConsoleObjects;    
#endif  

}  
}  
