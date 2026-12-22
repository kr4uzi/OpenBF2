/* RECON: partial 33:4422 */ #line 1 "AI/AIInterface/BFKnowledge/AITemplateManager.cpp"
 

#include "AITemplateManager.h"

#include <set>

#include "AITemplate.h"
#include "AITemplatePlugInManager.h"

#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../../Core/Debug.h"
#include "../../../IO/Console/Console.h"      

namespace dice {
namespace hfe {

namespace ai {

AITemplateManager* AITemplateManager::m_instance = 0;

AITemplateManager::AITemplateManager()
/* RECON: different 33:31323 33:65668 */ {
     
     
    m_instance = this;
    m_active = 0;
}

 
AITemplateManager::~AITemplateManager()
/* RECON: unverified 33:27304 33:36620 */ {
    reset();
    m_instance = 0;
}

 
 
int AITemplateManager::reset()
{
    m_active = 0;
    std::map<std::string, MgrTemplate*, NoCaseStringCompare>::iterator it(0);
    for (it = m_byName.begin(); it != m_byName.end(); ++it)
    {
        if (it->second)
        {
            delete it->second->m_template;
            delete it->second;
        }
    }
    return 1;
}

 
 
 
std::string AITemplateManager::create(std::string name)
/* RECON: different 33:23074 */ {
    if (m_byName.find(name) != m_byName.end())
    {
        Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/AITemplateManager.cpp", 38, "")
            << "Template '" << name << "' already exists";
        m_active = 0;
        return "Error: Template '" + name + "' already exists";
    }

    m_active = checkPointer(new MgrTemplate);
    m_active->m_name = name;
    m_active->m_template = checkPointer(new AITemplate(name));
    m_byName[name] = m_active;

     
    const std::string& workingFile = io::mainConsole->getWorkingFile();
    if (!workingFile.empty())
        m_workingFiles[m_active->m_template] = workingFile;

    return "AITemplate '" + name + "' successfully created";
}

 
 
std::string AITemplateManager::addPlugIn(std::string name)
/* RECON: different 33:14155 */ {
    if (m_active)
    {
        AITemplatePlugIn* const plugIn = AITemplatePlugInManager::m_instance->getTemplatePlugIn(name);
        if (plugIn)
        {
            m_active->m_template->addPlugIn(plugIn);
            return "Successfully added plugin " + name;
        }
        return "AITemplatePlugIn '" + name + "' doesn't exist";
    }
    return "Error: No active template";
}

 
 
void AITemplateManager::setActive(std::string name)
/* RECON: different 33:11233 */ {
    std::map<std::string, MgrTemplate*, NoCaseStringCompare>::iterator it = m_byName.find(name);
    if (it == m_byName.end())
        m_active = 0;
    else
        m_active = it->second;
}

 
 
std::string AITemplateManager::getActive() const
/* RECON: different 33:13607 */ {
    if (m_active)
        return m_active->m_name;
    return "";
}

 
AITemplate* AITemplateManager::getActiveTemplate() const
{
    if (m_active)
        return m_active->m_template;
    return 0;
}

 
void AITemplateManager::createWreckTemplates()
{
    for (std::map<std::string, MgrTemplate*, NoCaseStringCompare>::iterator it = m_byName.begin();
         it != m_byName.end(); ++it)
    {
        if (it->second)
            it->second->m_template->createWreckTemplate();
    }
}

 
 
AITemplate* AITemplateManager::getTemplate(std::string name)
{
    std::map<std::string, MgrTemplate*, NoCaseStringCompare>::iterator it = m_byName.find(name);
    if (it != m_byName.end())
        return it->second->m_template;

    return 0;
}

 
void AITemplateManager::getAllUsedTemplates(std::list<AITemplate*>& out) const
{
    for (std::map<AITemplate*, std::string>::const_iterator it = m_workingFiles.begin();
         it != m_workingFiles.end(); ++it)
        out.insert(out.end(), it->first);
}

 
std::string AITemplateManager::getWorkingFileAndPath(AITemplate* object) const
/* RECON: different 33:61634 */ {
    return m_workingFiles.find(object)->second;
}

 
void AITemplateManager::getAllUsedTemplateFiles(std::list<std::string>& out) const
{
    std::set<std::string> files;
    for (std::map<AITemplate*, std::string>::const_iterator it = m_workingFiles.begin();
         it != m_workingFiles.end(); ++it)
        files.insert(it->second);
    for (std::set<std::string>::const_iterator it = files.begin(); it != files.end(); ++it)
        out.insert(out.end(), *it);
}

}  
}  
}  
