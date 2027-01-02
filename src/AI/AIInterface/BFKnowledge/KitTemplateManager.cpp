/* RECON: partial 33:4436 */ #line 1 "AI/AIInterface/BFKnowledge/KitTemplateManager.cpp"
 
#include <iostream>
#include "KitTemplateManager.h"

#include "KitTemplate.h"
#include <set>

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
#include "../../../Core/Debug.h" // [CHOSEN, not recovered] include added for guessed assert
#include "../../../IO/Console/Console.h"
#include "../SingletonServer.h"    

namespace dice {
namespace hfe {

extern ClassManager* classManager;

namespace ai {

KitTemplateManager* KitTemplateManager::m_instance = 0;

 
IKitTemplateManager::IKitTemplateManager()
/* RECON: different 33:36970 33:45585 */ {
    if (!CommonSingletonServer::m_iKitTemplateManager)
    {
         
        classManager->registerSimpleSingleton(std::string("IKitTemplateManager"), this);
        BFSingletonServer::updateStaticMethods();
    }
}

IKitTemplateManager::~IKitTemplateManager()
{
    if (CommonSingletonServer::m_iKitTemplateManager == this)
    {
         
        classManager->unregisterSimpleSingleton(std::string("IKitTemplateManager"));
        BFSingletonServer::updateStaticMethods();
    }
}

KitTemplateManager::KitTemplateManager()
    : m_active(m_byName.end())
/* RECON: different 33:19621 33:57326 */ {
     
    IKitTemplate* empty = 0;
    m_instance = this;
     
    m_byKitType.resize(13, empty);
}

KitTemplateManager::~KitTemplateManager()
{
     
    m_instance = 0;
    m_active = m_byName.begin();
    while (m_active != m_byName.end())
    {
        delete m_active->second;
        ++m_active;
    }
}

 
std::string KitTemplateManager::create(std::string name, KitType type)
{
    if (type == static_cast<KitType>(13))
        return "Error: Template '" + name + "' is of type 'KTNoKit'";

    std::map<std::string, KitTemplate*>::iterator it = m_byName.find(name);  // [CHOSEN, not recovered] name guessed, slot shows a local
    if (it != m_byName.end())
    {
        m_active = m_byName.end();
        BF_ASSERT(!"Template already exists");  // [CHOSEN, not recovered] removed diagnostic, text guessed
        return "Error: Template '" + name + "' already exists";
    }

    KitTemplate* kit = new KitTemplate(type);
    if (!kit)
    {
        m_active = m_byName.end();
        return "Error: Template '" + name + "' could not be created";
    }

    m_byName[name] = kit;
    m_byKitType[type] = kit;
    std::map<std::string, KitTemplate*>::iterator found = 0;  // [CHOSEN, not recovered] name guessed, zero store from listing
    found = m_byName.find(name);
    m_active = found;
    const std::string& file = io::mainConsole->getWorkingFile();
    if (!file.empty())
        m_workingFiles[m_active->second] = file;
    return "KitTemplate '" + name + "' successfully created";
}

void KitTemplateManager::setActive(std::string name)
/* RECON: different 33:67378 */ {
    m_active = m_byName.find(name);
}

static int stub_6(int*) /* RECON: stub 33:67378 */ { int a[40]; a[0] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
std::string KitTemplateManager::getActive()
{
    if (m_active == m_byName.end())
        return std::string("");
    return m_active->first;
}

KitTemplate* KitTemplateManager::getActiveTemplate() const
{
    if (m_active == m_byName.end())
        return 0;
    return m_active->second;
}

 
KitTemplate* KitTemplateManager::getTemplate(const std::string& name) const
{
    const __typeof__(m_byName.find(name)) found = m_byName.find(name);
    if (found == m_byName.end())
        return 0;
    return found->second;
}

 
IKitTemplate* KitTemplateManager::getTemplate(KitType type) const
{
    if (type == static_cast<KitType>(13))
        return 0;
    return m_byKitType[type];
}

 
 
const std::vector<IKitTemplate*>& KitTemplateManager::getAllTemplates() const
{
    return m_byKitType;
}

 
void KitTemplateManager::getAllUsedTemplates(std::list<KitTemplate*>& templates) const
{
    for (__typeof__(m_workingFiles.begin()) it = m_workingFiles.begin(); it != m_workingFiles.end(); ++it)
        templates.insert(templates.end(), it->first);
}

 
std::string KitTemplateManager::getWorkingFileAndPath(KitTemplate* kit) const
/* RECON: different 33:59305 */ {
    return m_workingFiles.find(kit)->second;
}

 
void KitTemplateManager::getAllUsedTemplateFiles(std::list<std::string>& files) const
{
    std::set<std::string> uniqueFiles;
    for (__typeof__(m_workingFiles.begin()) it = m_workingFiles.begin(); it != m_workingFiles.end(); ++it)
        uniqueFiles.insert(it->second);
    for (__typeof__(uniqueFiles.begin()) it = uniqueFiles.begin(); it != uniqueFiles.end(); ++it)
        files.insert(files.end(), *it);
}

 
bool KitTemplateManager::reset()
{
    m_active = m_byName.begin();
    while (m_active != m_byName.end())
    {
        delete m_active->second;
        ++m_active;
    }
    m_byName.clear();
    m_workingFiles.clear();
    return true;
}

}  
}  
}  
