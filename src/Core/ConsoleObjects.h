#line 1 "Core/ConsoleObjects.h"
 
 
 

#ifndef CORE_CONSOLEOBJECTS_H      
#define CORE_CONSOLEOBJECTS_H

#include <list>
#include <map>
#include <string>

#include "ConsoleObject.h"
#include "Hash.h"                        
#include "../IO/File/IFileSystem.h"      

namespace dice {
namespace hfe {

class ConsoleObjects
{
public:
     
     
     
    typedef std::list<ConsoleObject*> ConsoleObjectList;

     
    ConsoleObjects();


     
     
     
     
    bool registerConsoleObjects(ConsoleObjectList& objects);
    bool unregisterConsoleObjects(ConsoleObjectList& objects);

     
     
     
    const ConsoleObjectList& getConsoleObjects() const;

     
     
     
     
     
    ConsoleObject* getConsoleObject(const std::string& objectName,
                                    const std::string& methodName);


     
     
    bool        registerTypeConversion(const std::string& from, const std::string& to);
    std::string typeAsString(const std::string& type) const;

private:
     
     
    ConsoleObject* findInMultiMap(const std::string& key);

     
     

    Hash<std::string, std::string, StringHashFunc>                            m_typeConversions;
    std::multimap<std::string, ConsoleObject*, NoCaseStringCompare>           m_consoleObjectMap;
    ConsoleObjectList                                                         m_consoleObjects;
};

 
 
 
extern ConsoleObjects* mainConsoleObjects;

}  
}  

#endif  
