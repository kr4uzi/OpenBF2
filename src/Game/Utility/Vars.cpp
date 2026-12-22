/* RECON: partial 33:1111 */ #line 1 "Game/Utility/Vars.cpp"
 
 

#include "Vars.h"
#include "../../Platform/X87Compat.h"

#include <cstdio>        
#include <cstdlib>       
#include <cstring>       
#include <list>

#include "../../Core/Debug.h"         
#include "../../Core/StringUtil.h"    

namespace dice {
namespace hfe {

namespace {

 
enum ConfigType
{
    CONFIG_INT    = 0,    
    CONFIG_FLOAT  = 1,    
    CONFIG_VEC3   = 2,    
    CONFIG_STRING = 3     
};

 
 
struct ConfigValue
{
    ConfigType   myType;       
    std::string  myName;       
    Vec3   myVec3;       
    union {                    
        int      myInt;
        float    myFloat;
    };
    std::string  myValue;      

    ConfigValue() : myType(CONFIG_STRING), myInt(0) /* RECON: unverified */ {}    

     
    std::string& GetValue()
    /* RECON: unverified */ {
        char s[76];
        if ( myType == CONFIG_VEC3 )       { sprintf(s, "%f/%f/%f", myVec3.x, myVec3.y, myVec3.z); myValue.assign(s, strlen(s)); }
        else if ( myType == CONFIG_FLOAT ) { sprintf(s, "%f", myFloat); myValue.assign(s, strlen(s)); }
        else if ( myType == CONFIG_INT )   { sprintf(s, "%d", myInt);   myValue.assign(s, strlen(s)); }
         
        return myValue;
    }

     
     
    bool SetValue(const char* s)
    /* RECON: unverified */ {
        if ( s )
            myValue.assign(s, strlen(s));
        if ( myType == CONFIG_VEC3 )
        {
            if ( sscanf(myValue.c_str(), "%f/%f/%f", &myVec3.x, &myVec3.y, &myVec3.z) != 3 )
                return false;
        }
        else if ( myType == CONFIG_FLOAT )
        {
#if DEDICATED && !defined(_MSC_VER)
             
#if defined(BF2X87_NATIVE_EXTENDED)
             
             
            volatile float parsed = (atof(myValue.c_str()));
            myFloat = ((float)(parsed));
#else
            myFloat = ((float)((atof(myValue.c_str()))));
#endif
#else
            myFloat = (float)atof(myValue.c_str());
#endif
        }
        else if ( myType == CONFIG_INT )
        {
            myInt = atoi(myValue.c_str());
        }
        return true;
    }

     
     
    bool CastTo(ConfigType requested)
    /* RECON: unverified */ {
        if ( myType != CONFIG_STRING )
            return requested == myType;
        myType = requested;
        SetValue(0);             
        return true;
    }
};

 
inline bool operator<(const ConfigValue& a, const ConfigValue& b)
/* RECON: unverified */ {
    return a.myName < b.myName;
}

typedef std::list<ConfigValue> ConfigValueList;

 
inline ConfigValueList& configValues()
/* RECON: unverified */ {
    static ConfigValueList* values = new ConfigValueList;    
    return *values;
}

 
bool g_profilingEnabled = false;    

 
ConfigValueList::iterator FindConfigValue(const char* name)
/* RECON: unverified */ {
    ConfigValueList& cfg = configValues();
    for ( ConfigValueList::iterator it = cfg.begin(); it != cfg.end(); ++it )
    {
        if ( compareIgnoreCase(name, it->myName.c_str()) == 0 )
            return it;
    }
    return cfg.end();
}

 
 
char* DumpConfigValues(const std::string& filter)
/* RECON: unverified */ {
    ConfigValueList& cfg = configValues();
    std::string out;
    cfg.sort();
    for ( ConfigValueList::iterator it = cfg.begin(); it != cfg.end(); ++it )
    {
        if ( compareIgnoreCase(filter.c_str(), it->myName.c_str(), (int)filter.length()) == 0 )
        {
            out += it->myName;
            out += " ";
            out += it->GetValue();
            out += "\n";
        }
    }
    return strdup(out.c_str());
}

}  

 
int* Vars::getInt(const char* name, int defaultValue)
/* RECON: different 33:18940 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
    {
        ConfigValue cv;
        cv.myType = CONFIG_INT;
        cv.myName = name;
        cv.myInt  = defaultValue;
        cfg.insert(cfg.begin(), cv);           
        return &cfg.front().myInt;
    }
    if ( !it->CastTo(CONFIG_INT) )
    {
        Debug(DEBUGTYPE_6, "Game/Utility/Vars.cpp", 203)
            << "Failed to cast config value " << name << " to Int";
    }
    return &it->myInt;
}

 
float* Vars::getFloat(const char* name, float defaultValue)
/* RECON: different 33:45474 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
    {
        ConfigValue cv;
        cv.myType  = CONFIG_FLOAT;
        cv.myName  = name;
        cv.myFloat = defaultValue;
        cfg.insert(cfg.begin(), cv);
        return &cfg.front().myFloat;
    }
    if ( !it->CastTo(CONFIG_FLOAT) )
    {
        Debug(DEBUGTYPE_6, "Game/Utility/Vars.cpp", 232)
            << "Failed to cast config value " << name << " to Float";
    }
    return &it->myFloat;
}

 
Vec3* Vars::getVec3(const char* name, const Vec3& defaultValue)
/* RECON: different 33:27387 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
    {
        ConfigValue cv;
        cv.myType   = CONFIG_VEC3;
        cv.myName   = name;
        cv.myVec3.x = defaultValue.x;
        cv.myVec3.y = defaultValue.y;
        cv.myVec3.z = defaultValue.z;
        cfg.insert(cfg.begin(), cv);
        return &cfg.front().myVec3;
    }
    if ( !it->CastTo(CONFIG_VEC3) )
    {
        Debug(DEBUGTYPE_6, "Game/Utility/Vars.cpp", 261)
            << "Failed to cast config value " << name << " to Vec3";
    }
    return &it->myVec3;
}

 
 
const char* Vars::getString(const char* name, const char* defaultValue)
/* RECON: different 33:19094 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
    {
        if ( defaultValue )
        {
            ConfigValue cv;
            cv.myType = CONFIG_STRING;
            cv.myName = name;
            if ( !cv.SetValue(defaultValue) )
            {
                Debug(DEBUGTYPE_6, "Game/Utility/Vars.cpp", 302)
                    << "Invalid default value " << defaultValue << " for parameter " << name;
            }
            cfg.insert(cfg.begin(), cv);
            return cfg.front().GetValue().c_str();
        }
        return "";
    }
    return it->GetValue().c_str();
}

 
int Vars::queryInt(const char* name)
/* RECON: different 33:26776 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
        return 0;
    if ( !it->CastTo(CONFIG_INT) )
    {
        Debug(DEBUGTYPE_6, "Game/Utility/Vars.cpp", 331)
            << "Failed to cast config value " << name << " to Int";
    }
    return it->myInt;
}

 
float Vars::queryFloat(const char* name)
/* RECON: different 33:31479 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
        return 0.0f;
    if ( !it->CastTo(CONFIG_FLOAT) )
    {
        Debug(DEBUGTYPE_6, "Game/Utility/Vars.cpp", 357)
            << "Failed to cast config value " << name << " to Float";
    }
    return it->myFloat;
}

 
const Vec3& Vars::queryVec3(const char* name)
/* RECON: different 33:60322 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
        return Vec3::getZero();
    if ( !it->CastTo(CONFIG_VEC3) )
    {
        Debug(DEBUGTYPE_6, "Game/Utility/Vars.cpp", 380)
            << "Failed to cast config value " << name << " to Vec3";
    }
    return it->myVec3;
}

 
const char* Vars::queryString(const char* name)
/* RECON: different 33:47671 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
        return "";
    return it->GetValue().c_str();
}

 
 
bool Vars::setValue(const char* name, const char* value)
/* RECON: different 33:45647 */ {
    ConfigValueList& cfg = configValues();
    ConfigValueList::iterator it = FindConfigValue(name);
    if ( it == cfg.end() )
    {
        getString(name, value);
        return false;
    }
    it->SetValue(value);
    return true;
}

 
std::string Vars::get(std::string name)
{
    return std::string( getString(name.c_str(), "") );
}

 
bool Vars::set(std::string name, std::string value)
/* RECON: different 33:23691 */ {
    return setValue(name.c_str(), value.c_str());
}

 
std::string Vars::list(const std::string& filter)
/* RECON: different 33:37914 */ {
    char* dump = DumpConfigValues(filter);
    std::string result(dump);
    if ( dump )
        free(dump);
    return result;
}

 
void Vars::enableProfiling(bool enable)
/* RECON: different 33:33964 */ {
    g_profilingEnabled = enable;
}

}  
}  
/* RECON: missing 33:36314 _GLOBAL__N_Game_Utility_Vars.cppg4euLb::ConfigValue::SetValue */
/* RECON: missing 33:44630 _ZNSt4listIN38_GLOBAL__N_Game_Utility_Vars.cppg4euLb11ConfigValueESaIS1_EE4sortEv */
/* RECON: missing 33:47794 _ZNSt4listIN38_GLOBAL__N_Game_Utility_Vars.cppg4euLb11ConfigValueESaIS1_EE6insertESt14_List_iteratorIS1_RS1_PS1_ERKS1_ */
/* RECON: missing 33:50007 _ZNSt4listIN38_GLOBAL__N_Game_Utility_Vars.cppg4euLb11ConfigValueESaIS1_EE5mergeERS3_ */
/* RECON: missing 33:55293 _ZNSt10_List_baseIN38_GLOBAL__N_Game_Utility_Vars.cppg4euLb11ConfigValueESaIS1_EE7__clearEv */
/* RECON: missing 33:60437 _GLOBAL__N_Game_Utility_Vars.cppg4euLb::ConfigValue::GetValue */
/* RECON: missing 33:66337 _GLOBAL__N_Game_Utility_Vars.cppg4euLb::ConfigValue::CastTo */
