#line 1 "Core/Registry.h"
 
#ifndef CORE_REGISTRY_H
#define CORE_REGISTRY_H

#include <string>

namespace dice { namespace hfe {

 
 

#ifndef ENUMDEF_RegKeyCategory
#define ENUMDEF_RegKeyCategory
enum RegKeyCategory { RegKeyLocalMachine = 0, RegKeyCurrentUser = 1 };
#endif


class Registry
{
public:
    Registry();
    ~Registry();
#if DEDICATED && !defined(_WIN32)
    bool getStringErrorCheck(RegKeyCategory category, const std::string& name,
                             std::string* value) const;
#endif
    std::string getString(RegKeyCategory category, const std::string& name,
                          const std::string& defaultValue, const std::string& modName) const;
};

extern Registry* registry;  

} }
#endif
