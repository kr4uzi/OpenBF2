/* RECON: partial 33:4436 */ #line 1 "AI/AIInterface/BFKnowledge/KitTemplateManager.cpp"
 

#include "KitTemplateManager.h"

#include "KitTemplate.h"
#include <set>

#include "../../AIDLL/AI/Main/CommonSingletonServer.h"
#include "../../../Core/ClassManager.h"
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
/* RECON: unverified 33:20709 33:34881 33:41085 */ {
    if (CommonSingletonServer::m_iKitTemplateManager == this)
    {
         
        classManager->unregisterSimpleSingleton(std::string("IKitTemplateManager"));
        BFSingletonServer::updateStaticMethods();
    }
}

KitTemplateManager::KitTemplateManager()
    : m_active(m_byName.end())
/* RECON: different 33:19621 33:57326 */ {
     
    m_instance = this;
     
    m_byKitType.resize(13, 0);
}

KitTemplateManager::~KitTemplateManager()
/* RECON: unverified 33:51534 33:56654 33:60129 */ {
     
    m_instance = 0;
    m_active = m_byName.begin();
    while (m_active != m_byName.end())
    {
        delete m_active->second;
        ++m_active;
    }
}

 
std::string KitTemplateManager::create(std::string name, KitType type)
/* RECON: different 33:56111 */ {
    if (type == static_cast<KitType>(13))
        return "Error: Template '" + name + "' is of type 'KTNoKit'";

    if (m_byName.find(name) != m_byName.end())
    {
        m_active = m_byName.end();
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
    m_active = m_byName.find(name);
    const std::string& file = io::mainConsole->getWorkingFile();
    if (!file.empty())
        m_workingFiles[m_active->second] = file;
    return "KitTemplate '" + name + "' successfully created";
}

void KitTemplateManager::setActive(std::string name)
/* RECON: different 33:67378 */ {
    m_active = m_byName.find(name);
}

 
std::string KitTemplateManager::getActive()
/* RECON: different 33:25715 */ {
    if (m_active == m_byName.end())
        return std::string();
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
