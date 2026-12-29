#line 1 "IO/SettingsManager.h"
 
 
 

#ifndef IO_SETTINGSMANAGER_H         
#define IO_SETTINGSMANAGER_H

#include <map>
#include <set>
#include <string>

#include "../Math/Vec3.h"           

namespace dice {
namespace hfe {
namespace io {

 
 

#ifndef ENUMDEF_VariableSet
#define ENUMDEF_VariableSet
enum VariableSet { VariableSet_UNRECOVERED = 0 };
#endif


class SettingsManagerBase
{
public:
    SettingsManagerBase();

     
     
    bool load(const std::string& file);

     
    bool save(const std::string& file, VariableSet);

    bool registerUserVar(const std::string&, bool, VariableSet);
    void registerVar(const std::string& name, const int& defaultValue, bool archive, VariableSet set);
    void registerVar(const std::string& name, const unsigned int& defaultValue, bool archive, VariableSet set);
    void registerVar(const std::string& name, const bool& defaultValue, bool archive, VariableSet set);
    void registerVar(const std::string& name, const float& defaultValue, bool archive, VariableSet set);
    void registerVar(const std::string& name, const std::string& defaultValue, bool archive, VariableSet set);
     
     
    bool registerDevVar(const std::string&, bool, VariableSet);

     
    std::string listKeys();

#if !DEDICATED
     
     
    bool floatSet(std::string& name, const float& value);
    bool U32Set(std::string& name, const unsigned int& value);
    bool intSet(std::string& name, const int& value);
    std::string stringGet(const std::string& name);
    bool boolGet(const std::string& name);
    int intGet(const std::string& name);
    float floatGet(const std::string& name);
    unsigned int U32Get(const std::string& name);
#endif

 
public:
     
     
      std::set<std::string>                        m_intUnknown;
      std::map<std::string, int>                   m_intDefaults;
      std::set<std::string>                        m_floatUnknown;
      std::map<std::string, float>                 m_floatDefaults;
      std::set<std::string>                        m_U32Unknown;
      std::map<std::string, unsigned int>          m_U32Defaults;
      std::set<std::string>                        m_boolUnknown;
      std::map<std::string, bool>                  m_boolDefaults;
      std::set<std::string>                        m_stringUnknown;
      std::map<std::string, std::string>           m_stringDefaults;
      std::set<std::string>                        m_Vec3Unknown;
      std::map<std::string, Vec3>                  m_Vec3Defaults;

     
      std::set<std::string>                        m_registeredVars;
      std::map<VariableSet, std::set<std::string> > m_variableSets;
};

 
std::string getType(const std::string& name);

 
extern SettingsManagerBase* settingsManager;     

void initSettingsManager();
void shutdownSettingsManager();

}  
}  
}  

#endif  
