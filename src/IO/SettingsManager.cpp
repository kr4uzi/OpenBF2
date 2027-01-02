/* RECON: partial 33:4503 */ #line 1 "IO/SettingsManager.cpp"
 
 
 
#include <iostream>
#include "SettingsManager.h"
#include "File/File.h"                 

#include "Console/Console.h"
#include "../Core/Debug.h"                   
#include "../Core/SettingsRepostitory.h"     
#include "../Core/StringUtil.h"              


namespace dice {
namespace hfe {
namespace io {

 

 
SettingsManagerBase* settingsManager = new SettingsManagerBase();

 
void initSettingsManager()
{
}

 
 
 
SettingsManagerBase::SettingsManagerBase()
/* RECON: different 33:28733 33:32342 */ {
     
}


 
 
static inline float getFloatDefault(SettingsManagerBase* manager, const std::string& name) // [CHOSEN, not recovered] helper and its name are guessed
/* RECON: unverified */ {
    std::map<std::string, float>::const_iterator d;
    if ((d = manager->m_floatDefaults.find(name)) != manager->m_floatDefaults.end())
        return d->second;
    return -1.0f;
}

static inline int getIntDefault(SettingsManagerBase* manager, const std::string& name) // [CHOSEN, not recovered] helper and its name are guessed
/* RECON: unverified */ {
    std::map<std::string, int>::const_iterator d;
    if ((d = manager->m_intDefaults.find(name)) != manager->m_intDefaults.end())
        return d->second;
    return -1;
}

static inline unsigned int getU32Default(SettingsManagerBase* manager, const std::string& name) // [CHOSEN, not recovered] helper and its name are guessed
/* RECON: unverified */ {
    std::map<std::string, unsigned int>::const_iterator d;
    if ((d = manager->m_U32Defaults.find(name)) != manager->m_U32Defaults.end())
        return d->second;
    return 0;
}

static inline std::string getStringDefault(SettingsManagerBase* manager, const std::string& name) // [CHOSEN, not recovered] helper and its name are guessed
/* RECON: unverified */ {
    std::map<std::string, std::string>::const_iterator d;
    if ((d = manager->m_stringDefaults.find(name)) != manager->m_stringDefaults.end())
        return d->second;
    return "UnSet";
}

static inline bool getBoolDefault(SettingsManagerBase* manager, const std::string& name) // [CHOSEN, not recovered] helper and its name are guessed
/* RECON: unverified */ {
    std::map<std::string, bool>::const_iterator d;
    if ((d = manager->m_boolDefaults.find(name)) != manager->m_boolDefaults.end())
        return d->second;
    return false;
}

bool SettingsManagerBase::save(const std::string& file, VariableSet set)
{
    File f;


    std::map<VariableSet, std::set<std::string> >::const_iterator group = m_variableSets.find(set);
    if (group == m_variableSets.end())
        return false;

    const std::set<std::string>& names = group->second;

    if (!f.open(file, FileMode(0), FileAccess(2), 0))
        return false;

    BF_ASSERT(f.isOpen()); // [CHOSEN, not recovered] frame shows compiled-out Debug, condition guessed

    f.write(formatString("rem\nrem Settingsfile automatically saved by bf2\nrem\n"));

    std::set<std::string>::iterator i = 0;
    for (i = m_registeredVars.begin();
         i != m_registeredVars.end();
         ++i)
    {
        const std::string& name = *i;

        if (names.find(name) == names.end())
            continue;                                                 

        if (settings->floatExists(name))
        {
            f.write(formatString("SettingsManager.floatSet %s %f\n",
                                 name.c_str(),
                                 settings->floatGet(name, getFloatDefault(this, name)))); // [CHOSEN, not recovered] call of guessed inline helper
        }
        else if (settings->intExists(name))
        {
            f.write(formatString("SettingsManager.intSet %s %d\n",
                                 name.c_str(),
                                 settings->intGet(name, getIntDefault(this, name)))); // [CHOSEN, not recovered] call of guessed inline helper
        }
        else if (settings->U32Exists(name))
        {
            f.write(formatString("SettingsManager.U32Set %s %d\n",
                                 name.c_str(),
                                 settings->U32Get(name, getU32Default(this, name)))); // [CHOSEN, not recovered] call of guessed inline helper
        }
        else if (settings->stringExists(name))
        {
            f.write(formatString("SettingsManager.stringSet %s \"%s\"\n",
                                 name.c_str(),
                                 settings->stringGet(name, getStringDefault(this, name)).c_str())); // [CHOSEN, not recovered] call of guessed inline helper
        }
        else if (settings->boolExists(name))
        {
            f.write(formatString("SettingsManager.boolSet %s %d\n",
                                 name.c_str(),
                                 settings->boolGet(name, getBoolDefault(this, name)))); // [CHOSEN, not recovered] call of guessed inline helper
        }
    }

    f.close();
    return true;
}




static inline bool isRegisteredFloat(const std::string& name) // [CHOSEN, not recovered] helper placement, form and names inferred
/* RECON: unverified */ { // [CHOSEN, not recovered] start of inferred helper body
    SettingsManagerBase* sm = settingsManager; // [CHOSEN, not recovered] local pointer and name inferred
    return sm->m_registeredVars.find(name) != sm->m_registeredVars.end() // [CHOSEN, not recovered] conditional return form inferred
        ? settings->floatExists(name) : false; // [CHOSEN, not recovered] conditional expression for Boolean result
} // [CHOSEN, not recovered] end of inferred helper body

static inline bool isRegisteredInt(const std::string& name) // [CHOSEN, not recovered] helper placement, form and names inferred
/* RECON: unverified */ { // [CHOSEN, not recovered] start of inferred helper body
    SettingsManagerBase* sm = settingsManager; // [CHOSEN, not recovered] local pointer and name inferred
    return sm->m_registeredVars.find(name) != sm->m_registeredVars.end() // [CHOSEN, not recovered] conditional return form inferred
        ? settings->intExists(name) : false; // [CHOSEN, not recovered] conditional expression for Boolean result
} // [CHOSEN, not recovered] end of inferred helper body

static inline bool isRegisteredU32(const std::string& name) // [CHOSEN, not recovered] helper placement, form and names inferred
/* RECON: unverified */ { // [CHOSEN, not recovered] start of inferred helper body
    SettingsManagerBase* sm = settingsManager; // [CHOSEN, not recovered] local pointer and name inferred
    return sm->m_registeredVars.find(name) != sm->m_registeredVars.end() // [CHOSEN, not recovered] conditional return form inferred
        ? settings->U32Exists(name) : false; // [CHOSEN, not recovered] conditional expression for Boolean result
} // [CHOSEN, not recovered] end of inferred helper body

static inline bool isRegisteredString(const std::string& name) // [CHOSEN, not recovered] helper placement, form and names inferred
/* RECON: unverified */ { // [CHOSEN, not recovered] start of inferred helper body
    SettingsManagerBase* sm = settingsManager; // [CHOSEN, not recovered] local pointer and name inferred
    return sm->m_registeredVars.find(name) != sm->m_registeredVars.end() // [CHOSEN, not recovered] conditional return form inferred
        ? settings->stringExists(name) : false; // [CHOSEN, not recovered] conditional expression for Boolean result
} // [CHOSEN, not recovered] end of inferred helper body

static inline bool isRegisteredVec3(const std::string& name) // [CHOSEN, not recovered] helper placement, form and names inferred
/* RECON: unverified */ { // [CHOSEN, not recovered] start of inferred helper body
    SettingsManagerBase* sm = settingsManager; // [CHOSEN, not recovered] local pointer and name inferred
    return sm->m_registeredVars.find(name) != sm->m_registeredVars.end() // [CHOSEN, not recovered] conditional return form inferred
        ? settings->Vec3Exists(name) : false; // [CHOSEN, not recovered] conditional expression for Boolean result
} // [CHOSEN, not recovered] end of inferred helper body

static inline bool isRegisteredBool(const std::string& name) // [CHOSEN, not recovered] helper placement, form and names inferred
/* RECON: unverified */ { // [CHOSEN, not recovered] start of inferred helper body
    SettingsManagerBase* sm = settingsManager; // [CHOSEN, not recovered] local pointer and name inferred
    return sm->m_registeredVars.find(name) != sm->m_registeredVars.end() // [CHOSEN, not recovered] conditional return form inferred
        ? settings->boolExists(name) : false; // [CHOSEN, not recovered] conditional expression for Boolean result
} // [CHOSEN, not recovered] end of inferred helper body

std::string getType(const std::string& name) // [CHOSEN, not recovered] parameter name guessed, moved for register state
/* RECON: different 33:11758 */ {
    if (isRegisteredFloat(name)) // [CHOSEN, not recovered] test via inferred helper
        return "float"; // [CHOSEN, not recovered] early return form inferred

    if (isRegisteredInt(name)) // [CHOSEN, not recovered] test via inferred helper
        return "int"; // [CHOSEN, not recovered] early return form inferred

    if (isRegisteredU32(name)) // [CHOSEN, not recovered] test via inferred helper
        return "U32"; // [CHOSEN, not recovered] early return form inferred

    if (isRegisteredString(name)) // [CHOSEN, not recovered] test via inferred helper
        return "string"; // [CHOSEN, not recovered] early return form inferred

    if (isRegisteredVec3(name)) // [CHOSEN, not recovered] test via inferred helper
        return "Vec3"; // [CHOSEN, not recovered] early return form inferred

    if (isRegisteredBool(name)) // [CHOSEN, not recovered] test via inferred helper
        return "bool"; // [CHOSEN, not recovered] early return form inferred

    return ""; // [CHOSEN, not recovered] empty literal and return form inferred
}

bool SettingsManagerBase::registerUserVar(const std::string& name, bool save, VariableSet set)
/* RECON: different 33:62164 */ {
    BF_ASSERT(m_registeredVars.find(name) == m_registeredVars.end()); // [CHOSEN, not recovered] removed diagnostic, text guessed

    if (m_registeredVars.find(name) != m_registeredVars.end())
    {
        Debug(DEBUGTYPE_6, "IO/SettingsManager.cpp", 115)
            << "Var " << name << " is already registred";
        return false;
    }

    m_registeredVars.insert(name);

    if (save)
    {
        std::map<VariableSet, std::set<std::string> >::iterator group = m_variableSets.find(set);
        if (group == m_variableSets.end())
        {
            std::set<std::string> names;
            m_variableSets.insert(std::make_pair(set, names));
        }

        group = m_variableSets.find(set);
        group->second.insert(name);
    }

    return true;
}

 
bool SettingsManagerBase::registerDevVar(const std::string&, bool, VariableSet)
{
    return true;
}

 
 
 
std::string SettingsManagerBase::listKeys()
{
    std::set<std::string>::iterator i;
    std::string type;
    std::string out;

    out += formatString("Registered SettingsManagerVariables\n");

    for (i = m_registeredVars.begin();
         i != m_registeredVars.end();
         ++i)
    {
        type = getType(*i);
        if (!type.empty())
            out += formatString("%s %s\n", i->c_str(), type.c_str());
    }

    return out;
}

 
void shutdownSettingsManager()
/* RECON: different 33:59549 */ {
    if (!settingsManager)
        return;

     
     
    delete settingsManager;


}

bool SettingsManagerBase::load(const std::string& file) // [CHOSEN, not recovered] placed at file end for register state only
/* RECON: different 33:34656 */ {
    const int savedAccess = mainConsole->getAccess();
    mainConsole->setAccess(1);


    const bool ok = mainConsole->run(file, "", "", "", "", "", "", "", "", Console::ignoredString_);

    BF_ASSERT(mainConsole); // [CHOSEN, not recovered] removed diagnostic, text guessed
    mainConsole->setAccess(savedAccess);
    return ok;
}

}  
}  
}  
/* RECON: missing 33:26576 std::map::~map */
/* RECON: missing 33:34173 std::map::~map */
/* RECON: missing 33:47215 std::map::~map */
