/* RECON: partial 33:4428 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplatePlugInManager.cpp"
 

#include "AITemplatePlugInManager.h"

#include <set>

#include "AITemplateArmament.h"
#include "AITemplateControlInfo.h"
#include "AITemplateCover.h"
#include "AITemplateMobile.h"
#include "AITemplatePhysical.h"
#include "AITemplatePlugIn.h"
#include "AITemplateUnit.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../../Core/Debug.h"
#include "../../../IO/Console/Console.h"      

namespace dice {
namespace hfe {

namespace ai {

AITemplatePlugInManager* AITemplatePlugInManager::m_instance = 0;

AITemplatePlugInManager::AITemplatePlugInManager()
/* RECON: different 33:20953 33:23943 */ {
     
     
    m_instance = this;
    m_active = 0;
}

 
 
AITemplatePlugInManager::~AITemplatePlugInManager()
/* RECON: unverified 33:29090 33:39295 */ {
    reset();
    m_instance = 0;
}

 
 
int AITemplatePlugInManager::reset()
{
    m_active = 0;
    std::map<std::string, MgrTemplatePlugIn*>::iterator it(0);
    for (it = m_byName.begin(); it != m_byName.end(); ++it)
    {
        if (it->second)
        {
            delete it->second->m_plugIn;
            delete it->second;
        }
    }
    return 1;
}

 
std::string AITemplatePlugInManager::create(std::string type, std::string name)
/* RECON: different 33:49731 */ {
    if (m_byName.find(name) != m_byName.end())
    {
        Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/AITemplatePlugInManager.cpp", 37, "")
            << "TemplatePlugIn '" << name << "' already exists";
        m_active = 0;
        return "Error: TemplatePlugIn '" + name + "' already exists";
    }

    m_active = checkPointer(new MgrTemplatePlugIn);
    m_active->m_name = name;

    if (type == "Cover")
        m_active->m_plugIn = checkPointer(new AITemplateCover);
    else if (type == "Mobile")
        m_active->m_plugIn = checkPointer(new AITemplateMobile);
    else if (type == "Physical")
        m_active->m_plugIn = checkPointer(new AITemplatePhysical);
    else if (type == "Armament")
        m_active->m_plugIn = checkPointer(new AITemplateArmament);
    else if (type == "Unit")
        m_active->m_plugIn = checkPointer(new AITemplateUnit);
    else if (type == "ControlInfo")
        m_active->m_plugIn = checkPointer(new AITemplateControlInfo);
    else
    {
        delete m_active;
        m_active = 0;
        return "TemplatePlugIn type '" + type + "' doesn't exist";
    }

    m_byName.insert(std::make_pair(name, m_active));

     
    const std::string& workingFile = io::mainConsole->getWorkingFile();
    if (!workingFile.empty())
        m_workingFiles[m_active->m_plugIn] = workingFile;

    return "AITemplatePlugIn '" + name + "' successfully created";
}

 
void AITemplatePlugInManager::setActive(std::string name)
/* RECON: different 33:56270 */ {
    std::map<std::string, MgrTemplatePlugIn*>::iterator it = m_byName.find(name);
    if (it == m_byName.end())
        m_active = 0;
    else
        m_active = it->second;
}

 
std::string AITemplatePlugInManager::getActive() const
/* RECON: different 33:67225 */ {
    if (m_active)
        return m_active->m_name;
    return "";
}

 
AITemplatePlugIn* AITemplatePlugInManager::getActiveTemplatePlugIn() const
{
    if (m_active)
        return m_active->m_plugIn;
    return 0;
}

 
 
AITemplatePlugIn* AITemplatePlugInManager::getTemplatePlugIn(std::string name)
{
    std::map<std::string, MgrTemplatePlugIn*>::iterator it = m_byName.find(name);
    if (it != m_byName.end())
        return it->second->m_plugIn;

    return 0;
}

 
void AITemplatePlugInManager::getAllUsedTemplates(std::list<AITemplatePlugIn*>& out) const
{
    for (std::map<AITemplatePlugIn*, std::string>::const_iterator it = m_workingFiles.begin();
         it != m_workingFiles.end(); ++it)
        out.insert(out.end(), it->first);
}

 
std::string AITemplatePlugInManager::getWorkingFileAndPath(AITemplatePlugIn* object) const
/* RECON: different 33:24223 */ {
    return m_workingFiles.find(object)->second;
}

 
void AITemplatePlugInManager::getAllUsedTemplateFiles(std::list<std::string>& out) const
{
    std::set<std::string> files;
    for (std::map<AITemplatePlugIn*, std::string>::const_iterator it = m_workingFiles.begin();
         it != m_workingFiles.end(); ++it)
        files.insert(it->second);
    for (std::set<std::string>::const_iterator it = files.begin(); it != files.end(); ++it)
        out.insert(out.end(), *it);
}

}  
}  
}  
