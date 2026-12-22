/* RECON: partial 33:4503 */ #line 1 "IO/SettingsManager.cpp"
 
 
 

#include "SettingsManager.h"
#include "File/File.h"                 

#include "Console/Console.h"
#include "../Core/Debug.h"                   
#include "../Core/SettingsRepostitory.h"     
#include "../Core/StringUtil.h"              


namespace dice {
namespace hfe {
namespace io {

 
static std::string g_consoleOutput;

 
SettingsManagerBase* settingsManager = new SettingsManagerBase();

 
void initSettingsManager()
{
}

 
 
 
SettingsManagerBase::SettingsManagerBase()
/* RECON: different 33:28733 33:32342 */ {
     
}


 
 
bool SettingsManagerBase::load(const std::string& file)
/* RECON: different 33:34656 */ {
    const int savedAccess = mainConsole->getAccess();
    mainConsole->setAccess(1);                        

     
    const std::string a1, a2, a3, a4, a5, a6, a7, a8;

    const bool ok = mainConsole->run(file, a1, a2, a3, a4, a5, a6, a7, a8, g_consoleOutput);

    mainConsole->setAccess(savedAccess);
    return ok;
}

 
 
 
bool SettingsManagerBase::save(const std::string& file, VariableSet set)
/* RECON: different 33:49564 */ {
    File f;

     
    std::map<VariableSet, std::set<std::string> >::iterator group = m_variableSets.find(set);
    if (group == m_variableSets.end())
        return false;

     
    if (!f.open(file, FileMode(0), FileAccess(2), 0))
        return false;

    f.write(formatString("rem\nrem Settingsfile automatically saved by bf2\nrem\n"));

    for (std::set<std::string>::iterator i = m_registeredVars.begin();
         i != m_registeredVars.end();
         ++i)
    {
        const std::string& name = *i;

        if (group->second.find(name) == group->second.end())
            continue;                                                 

        if (settings->floatExists(name))
        {
            float def = -1.0f;                                        
            std::map<std::string, float>::iterator d = m_floatDefaults.find(name);
            if (d != m_floatDefaults.end())
                def = d->second;
            f.write(formatString("SettingsManager.floatSet %s %f\n",
                                 name.c_str(), settings->floatGet(name, def)));
        }
        else if (settings->intExists(name))
        {
            int def = -1;
            std::map<std::string, int>::iterator d = m_intDefaults.find(name);
            if (d != m_intDefaults.end())
                def = d->second;
            f.write(formatString("SettingsManager.intSet %s %d\n",
                                 name.c_str(), settings->intGet(name, def)));
        }
        else if (settings->U32Exists(name))
        {
            unsigned int def = 0;
            std::map<std::string, unsigned int>::iterator d = m_U32Defaults.find(name);
            if (d != m_U32Defaults.end())
                def = d->second;
             
             
            f.write(formatString("SettingsManager.U32Set %s %d\n",
                                 name.c_str(), settings->U32Get(name, def)));
        }
        else if (settings->stringExists(name))
        {
            std::string def("UnSet");
            std::map<std::string, std::string>::iterator d = m_stringDefaults.find(name);
            if (d != m_stringDefaults.end())
                def = d->second;
            f.write(formatString("SettingsManager.stringSet %s \"%s\"\n",
                                 name.c_str(), settings->stringGet(name, def).c_str()));
        }
        else if (settings->boolExists(name))
        {
            bool def = false;
            std::map<std::string, bool>::iterator d = m_boolDefaults.find(name);
            if (d != m_boolDefaults.end())
                def = d->second;
            f.write(formatString("SettingsManager.boolSet %s %d\n",
                                 name.c_str(), settings->boolGet(name, def)));
        }
    }

    f.close();
    return true;
}

 
 
bool SettingsManagerBase::registerUserVar(const std::string& name, bool save, VariableSet set)
/* RECON: different 33:62164 */ {
    if (m_registeredVars.find(name) != m_registeredVars.end())
    {
        Debug(DEBUGTYPE_6, "IO/SettingsManager.cpp", 115)
            << "Var " << name << " is already registred";             
        return false;
    }

    m_registeredVars.insert(name);

    if (save)
    {
        if (m_variableSets.find(set) == m_variableSets.end())
            m_variableSets.insert(std::make_pair(set, std::set<std::string>()));

        m_variableSets.find(set)->second.insert(name);
    }

    return true;
}

 
bool SettingsManagerBase::registerDevVar(const std::string&, bool, VariableSet)
{
    return true;
}

 
 
std::string getType(const std::string& name)
/* RECON: different 33:11758 */ {
    if (settingsManager->m_registeredVars.find(name) != settingsManager->m_registeredVars.end()
        && settings->floatExists(name))
        return "float";

    if (settingsManager->m_registeredVars.find(name) != settingsManager->m_registeredVars.end()
        && settings->intExists(name))
        return "int";

    if (settingsManager->m_registeredVars.find(name) != settingsManager->m_registeredVars.end()
        && settings->U32Exists(name))
        return "U32";

    if (settingsManager->m_registeredVars.find(name) != settingsManager->m_registeredVars.end()
        && settings->stringExists(name))
        return "string";

    if (settingsManager->m_registeredVars.find(name) != settingsManager->m_registeredVars.end()
        && settings->Vec3Exists(name))
        return "Vec3";

    if (settingsManager->m_registeredVars.find(name) != settingsManager->m_registeredVars.end()
        && settings->boolExists(name))
        return "bool";

    return "";
}

 
std::string SettingsManagerBase::listKeys()
/* RECON: different 33:37398 */ {
    std::string out;
    std::string type;

    out += formatString("Registered SettingsManagerVariables\n");

    for (std::set<std::string>::iterator i = m_registeredVars.begin();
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

}  
}  
}  
/* RECON: missing 33:26576 _ZNSt3mapISsjSt4lessISsESaISt4pairIKSsjEEED1Ev */
/* RECON: missing 33:34173 _ZNSt3mapISsSsSt4lessISsESaISt4pairIKSsSsEEED1Ev */
/* RECON: missing 33:47215 _ZNSt3mapISsbSt4lessISsESaISt4pairIKSsbEEED1Ev */
/* RECON: missing 33:58198 _ZNKSt8_Rb_treeISsSsSt9_IdentityISsESt4lessISsESaISsEE4findERKSs */
