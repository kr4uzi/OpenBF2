/* RECON: partial 33:4408 */ #line 1 "AI/AIInterface/BFKnowledge/WeaponTemplateManager.cpp"
 
#include <iostream>
#include "WeaponTemplateManager.h"

#include <set>

#include "WeaponTemplate.h"

#include "../../../Core/Debug.h"  // [CHOSEN, not recovered] header for the removed diagnostic
#include "../../../IO/Console/Console.h"

namespace dice {
namespace hfe {

namespace ai {

WeaponTemplateManager* WeaponTemplateManager::m_instance = 0;

WeaponTemplateManager::WeaponTemplateManager(int kind)
    : m_kind(kind)
/* RECON: different 33:55731 */ {
    char buffer[300];  // [CHOSEN, not recovered] unused buffer for stack size
     
     
    m_instance = this;
    m_active = 0;
}

 
 
WeaponTemplateManager::~WeaponTemplateManager()
{
    reset();
    m_instance = 0;
}

 
std::string WeaponTemplateManager::create(std::string name)
{
    if (m_byName.find(name) != m_byName.end())
    {
        m_active = 0;
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Template already exists: " << name;  // [CHOSEN, not recovered] removed diagnostic, text guessed
        return "Error: Template '" + name + "' already exists";
    }

    m_active = new MgrTemplate;
    m_active->m_name = name;
    m_active->m_template = new WeaponTemplate(m_kind);
    m_byName[name] = m_active;

     
    const std::string& workingFile = io::mainConsole->getWorkingFile();
    if (!workingFile.empty())
        m_workingFiles[m_active->m_template] = workingFile;

    return "WeaponTemplate '" + name + "' successfully created";
}

 
 
void WeaponTemplateManager::setActive(std::string name)
/* RECON: different 33:39130 */ {
    std::map<std::string, MgrTemplate*, NoCaseStringCompare>::iterator it = m_byName.find(name);
    if (it == m_byName.end())
        m_active = 0;
    else
        m_active = it->second;
}

 
std::string WeaponTemplateManager::getActive() const
{
    if (!m_active)
        return "";
    return m_active->m_name;
}

 
WeaponTemplate* WeaponTemplateManager::getActiveTemplate() const
{
    if (m_active)
        return m_active->m_template;
    return 0;
}

WeaponTemplate* WeaponTemplateManager::getTemplate(const std::string& name)
{
    std::map<std::string, MgrTemplate*, NoCaseStringCompare>::iterator it = m_byName.find(name);
    if (it != m_byName.end())
        return it->second->m_template;

    return 0;
}

 
void WeaponTemplateManager::getAllUsedTemplates(std::list<WeaponTemplate*>& out) const
{
    for (std::map<WeaponTemplate*, std::string>::const_iterator it = m_workingFiles.begin();
         it != m_workingFiles.end(); ++it)
        out.insert(out.end(), it->first);
}
 
std::string WeaponTemplateManager::getWorkingFileAndPath(WeaponTemplate* object) const
/* RECON: different 33:36411 */ {
    return m_workingFiles.find(object)->second;
}

 
void WeaponTemplateManager::getAllUsedTemplateFiles(std::list<std::string>& out) const
{
    std::set<std::string> files;
    for (std::map<WeaponTemplate*, std::string>::const_iterator it = m_workingFiles.begin();
         it != m_workingFiles.end(); ++it)
        files.insert(it->second);
    for (std::set<std::string>::const_iterator it = files.begin(); it != files.end(); ++it)
        out.insert(out.end(), *it);
}

 
int WeaponTemplateManager::reset()
{
    m_active = 0;
    std::map<std::string, MgrTemplate*, NoCaseStringCompare>::iterator it;
    it = m_byName.begin();
    while (it != m_byName.end())
    {
        if (it->second)
        {
            delete it->second->m_template;
            delete it->second;
        }
        std::map<std::string, MgrTemplate*, NoCaseStringCompare>::iterator next = it;
        next++;
        m_byName.erase(it);
        it = next;
    }
    m_workingFiles.clear();
    return 1;
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:4414 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
