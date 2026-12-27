/* RECON: partial 33:3073 */ #line 1 "Scene/Object/ObjectTypes/Base/ObjectTemplateManager.cpp"
 
 
 

#include <iostream>
#include "ObjectTemplateManager.h"
#include <cstdio>     
#include "../../../../Core/Ids.h"
#include "../../../../Game/Objects/IObject.h"
#include "../../../../Game/Objects/IObjectTemplate.h"      
#include "../../../../Game/Objects/ObjectTemplate.h"       
#include "../../../../Core/ClassManager.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/EventManager.h"
#include "../../../../Core/StringUtil.h"
#include "../../../../IO/Console/Console.h"
#include "../../ObjectManager.h"                           

 
 
 
 

namespace dice {
namespace hfe {

 
 

extern ClassManager* classManager;                   

namespace world {

 
 
static const ObjectTemplate* asObjectTemplate(const IObjectTemplate* t)
/* RECON: unverified */ {
    return reinterpret_cast<const ObjectTemplate*>(t);
}

 
 
 
ObjectTemplateManager::ObjectTemplateManager()
  : m_refCount(1),
    m_objectTemplateIdCounter(0),
    m_soundObjectTemplateIdCounter(0x1000000),       
    m_displayError(false),
    m_activeTemplate(0),
    m_engineInitialized(false)
/* RECON: different 33:14523 33:49262 */ {
    if (!eventManager->registerEventHandler(ECCore, this, -1000))
    {
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectTypes/Base/ObjectTemplateManager.cpp", 51, __FUNCTION__)
            << "Failed to register ObjectTemplateManagers as event handler for ECCore.";
    }
}

 
 
ObjectTemplateManager::~ObjectTemplateManager()
{
    eventManager->unregisterEventHandler(ECCore, this);
}

 
 
void ObjectTemplateManager::addRef()
/* RECON: different 33:17921 */ {
    int count = m_refCount;
    ++count;
    m_refCount = count;
}

int ObjectTemplateManager::getRef()
{
    return m_refCount;
}

 
 
 
int ObjectTemplateManager::release()
{
    const int count = m_refCount - 1;
    m_refCount = count;
    if (count == 0)
        delete this;                     
    return count;
}

 
 
 
 
void* ObjectTemplateManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ObjectTemplateManager*>(this);
    if (iid == IID_IObjectTemplateManager)
        return const_cast<ObjectTemplateManager*>(this);
    return 0;
}

 
unsigned int ObjectTemplateManager::getClassID() const
{
    return CID_ObjectTemplateManager;
}

 
void ObjectTemplateManager::setEngineIsInitialized()
{
    m_engineInitialized = true;
}


IObjectTemplate* ObjectTemplateManager::getActiveObjectTemplate() const
{
    return const_cast<IObjectTemplate*>(m_activeTemplate);
}

void ObjectTemplateManager::setActiveObjectTemplate(const IObjectTemplate* t)
{
    m_activeTemplate = t;
}


void ObjectTemplateManager::setDisplayError(bool displayError)
{
    m_displayError = displayError;
}

 
 
void ObjectTemplateManager::handleEvent(EventCategory  , unsigned int  ,
                                        EventNode*  , void*  )
{
}

 
void ObjectTemplateManager::writeBinary(const std::string&  ) const
{
}

void ObjectTemplateManager::readBinary(const std::string&  )
{
}

 
 
 

IObjectTemplate* ObjectTemplateManager::createTemplate(unsigned int classId, const std::string& name)
/* RECON: different 33:44280 */ {
    const std::string localName(name);

     
    const unsigned int probeBucket =
        m_objTemplateNameHashes.bucketOf(localName);

    if (m_objTemplateNameHashes.exists(localName, probeBucket))
    {
        IObjectTemplate* existing = getTemplate(localName);    
        setActiveObjectTemplate(existing);                     
        return existing;                                       
    }

     
     
     
    IObjectTemplate* temp = static_cast<IObjectTemplate*>(
        classManager->createInstance(classId, IID_IObjectTemplate, 0));

    if (!temp)
    {
        setActiveObjectTemplate(0);
        return 0;
    }

     
    if (m_engineInitialized)
        temp->updateFlags(0x4000, 0);         
                                              

    temp->setName(localName);

    if ((temp->getFlags() & 0x2000) != 0)     
        temp->setId(m_soundObjectTemplateIdCounter++);
    else
        temp->setId(m_objectTemplateIdCounter++);

    temp->templateInitialize();

     
    const std::string& workingFile = io::mainConsole->getWorkingFile();
    if (!workingFile.empty())
        m_workingFolders.insert(std::make_pair(temp->getId(), workingFile));

     
    m_objTemplateTree.insert(std::make_pair(temp->getId(), static_cast<const IObjectTemplate*>(temp)));

    io::mainConsole->addAutoComplArgument(localName);          

     
     
     
    const unsigned int insertBucket =
        m_objTemplateNameHashes.bucketOf(localName);
    if (!m_objTemplateNameHashes.exists(localName, insertBucket))
        m_objTemplateNameHashes.insert(localName, temp, insertBucket);    

     
     
    m_globalTemplateList.push_back(temp);

    setActiveObjectTemplate(temp);
    return temp;
}


 
 
 
 
IObjectTemplate* ObjectTemplateManager::createTemplate(const std::string& className,
                                                       const std::string& name)
{
    const unsigned int cid = getClassIDFromTemplateClassName(className);    
    return createTemplate(cid, name);                                       
}

 
 
void ObjectTemplateManager::registerTemplateClass(unsigned int classId, const std::string& name)
/* RECON: different 33:39431 */ {
     
    typedef std::map<unsigned int, std::string>::iterator Iter;
    for (Iter it = m_tempClasses.begin(); it != m_tempClasses.end(); )
    {
        if (compareIgnoreCase(name.c_str(), it->second.c_str()) == 0)
        {
            m_tempClasses.erase(it);
            break;                                    
        }
        ++it;
    }

     
    Iter slot = m_tempClasses.lower_bound(classId);
    if (slot == m_tempClasses.end() || classId < slot->first)
        slot = m_tempClasses.insert(slot, std::make_pair(classId, std::string()));

    slot->second.assign(name);
}


 
 
void ObjectTemplateManager::getTemplateClasses(
    std::list<std::pair<unsigned int, std::string> >& out) const
{
    typedef std::map<unsigned int, std::string>::const_iterator Iter;
    Iter it;
    for (it = m_tempClasses.begin(); it != m_tempClasses.end(); ++it)
        out.push_back(std::pair<unsigned int, std::string>(it->first, it->second));
}


 
 
const std::string& ObjectTemplateManager::getWorkingFolderAndFile(
    const std::string& templateName) const
/* RECON: different 33:27921 */ {
    static const std::string emptyString;

    IObjectTemplate* temp = getTemplate(templateName);
    if (!temp)
        return emptyString;

    typedef std::map<unsigned int, std::string>::const_iterator Iter;
    Iter it = m_workingFolders.find(temp->getId());
    if (it == m_workingFolders.end())
        return emptyString;
    return it->second;
}

const std::string& ObjectTemplateManager::getClassNameFromTemplateClassID(unsigned int classId) const
/* RECON: different 33:37802 */ {
    static const std::string noClass("UnknownTemplateClass");

    typedef std::map<unsigned int, std::string>::const_iterator Iter;
    Iter it = m_tempClasses.find(classId);
    if (it != m_tempClasses.end())
        return it->second;
    return noClass;
}

 
 
unsigned int ObjectTemplateManager::getClassIDFromTemplateClassName(const std::string& name) const
{
    typedef std::map<unsigned int, std::string>::const_iterator Iter;
    Iter it;
    const std::string& className = name;
    const std::string::size_type length = className.length();
    for (it = m_tempClasses.begin(); it != m_tempClasses.end(); ++it)
    {
        if (length == it->second.length() &&
            compareIgnoreCase(className.c_str(), it->second.c_str(),
                              static_cast<int>(className.length())) == 0)
        {
            return it->first;
        }
    }
    return 0;
}


 
 
 
IObjectTemplate* ObjectTemplateManager::getTemplate(const std::string& name) const
/* RECON: different 33:30856 */ {
    const IObjectTemplate* found = 0;
    if (name.empty())
        return 0;

    m_objTemplateNameHashes.get(name, found);         
    return const_cast<IObjectTemplate*>(found);
}


 
 
 
IObjectTemplate* ObjectTemplateManager::getTemplate(const std::string& name,
                                                    unsigned int classId) const
{
    IObjectTemplate* t = getTemplate(name);
    if (t && t->getClassID() == classId)
        return t;
    return 0;
}


 
 
IObjectTemplate* ObjectTemplateManager::getTemplate(const IObjectTemplate* t,
                                                    unsigned int classId) const
{
    if (t && t->getClassID() == classId)
        return const_cast<IObjectTemplate*>(t);
    return 0;
}


 
 
IObjectTemplate* ObjectTemplateManager::getTemplate(unsigned int templateId) const
{
    typedef std::map<unsigned int, const IObjectTemplate*>::const_iterator Iter;
    Iter it = m_objTemplateTree.find(templateId);
    if (it == m_objTemplateTree.end())
        return 0;
    return const_cast<IObjectTemplate*>(it->second);
}

 
 
IObjectTemplate* ObjectTemplateManager::getTemplate(IObject* obj, unsigned int classId) const
/* RECON: different 33:54657 */ {
    if (!obj)
        return 0;
    const IObjectTemplate* t = obj->getTemplate();
    if (!t)
        return 0;
    if (t->getClassID() == classId)
        return const_cast<IObjectTemplate*>(obj->getTemplate());
    return 0;
}

 
 
 
IObject* ObjectTemplateManager::getObjectOfCIDAndInputId(IObject* obj, unsigned int cid,
                                                         int id) const
/* RECON: different 33:14170 */ {
    if (!obj || !obj->getTemplate())
        return 0;

    if (obj->getTemplate()->getClassID() == cid && obj->getInputId() == id)
        return obj;

    for (IObject* child = obj->getChild(); child; child = child->getSibling())
    {
        IObject* found = getObjectOfCIDAndInputId(child, cid, id);
        if (found)
            return found;
    }
    return 0;
}

 
 
 
IObject* ObjectTemplateManager::getObjectOfIIDAndInputId(IObject* obj, unsigned int iid,
                                                         int id) const
/* RECON: different 33:62506 */ {
    if (!obj)
        return 0;
    if (!obj->queryInterface(iid))
        return 0;
    if (obj->getInputId() == id)
        return obj;

    for (IObject* child = obj->getChild(); child; child = child->getSibling())
    {
        IObject* found = getObjectOfIIDAndInputId(child, iid, id);
        if (found)
            return found;
    }
    return 0;
}

 
 
bool ObjectTemplateManager::renameTemplate(const std::string& from, const std::string& to)
/* RECON: different 33:39234 */ {
    const IObjectTemplate* found = 0;

    if (from.empty())
        return false;

    m_objTemplateNameHashes.get(to, found);
    if (found)
        return false;                     

    m_objTemplateNameHashes.get(from, found);
    if (!found)
        return false;                     

    const unsigned int bucket =
        m_objTemplateNameHashes.bucketOf(to);
    if (!m_objTemplateNameHashes.exists(to, bucket))
        m_objTemplateNameHashes.insert(to, found, bucket);

    return true;                          
}

 
 
 
void ObjectTemplateManager::deleteAll(bool onlyRuntimeCreated)
{
    typedef std::list<IObjectTemplate*>::iterator Iter;
    Iter it(0);

    if (!onlyRuntimeCreated)
    {
        for (it = m_globalTemplateList.begin(); it != m_globalTemplateList.end(); ++it)
            (*it)->release();                           

        m_objTemplateNameHashes.clear();
        m_globalTemplateList.clear();
        m_workingFolders.clear();
        m_objTemplateTree.clear();
    }
    else
    {
        for (it = m_globalTemplateList.begin(); it != m_globalTemplateList.end(); )
        {
            IObjectTemplate* t = *it++;
            if ((t->getFlags() & 0x4000) != 0)          
                deleteTemplate(t);                      
        }
    }

    m_activeTemplate = 0;
    m_objectTemplateIdCounter = 0;                      
}


 
 
 
 
 
void ObjectTemplateManager::deleteAllNotUsed()
{
    typedef std::list<IObjectTemplate*>::iterator Iter;
    Iter it(0);
    for (it = m_globalTemplateList.begin(); it != m_globalTemplateList.end(); )
    {
        Iter next = it;
        ++next;                                         
        IObjectTemplate* t = *it;
        if ((t->getFlags() & 0x20) == 0)                
            deleteTemplate(t);                          
        it = next;
    }
}


 
 
bool ObjectTemplateManager::deleteTemplate(const std::string& name)
{
    deleteTemplate(getTemplate(name));
}

 
 
 
bool ObjectTemplateManager::deleteTemplate(IObjectTemplate* t)
/* RECON: different 33:36802 */ {
    if (t)
    {
        if (t == m_activeTemplate)
            m_activeTemplate = 0;

        io::mainConsole->removeAutoComplArgument(t->getName());

        m_objTemplateNameHashes.remove(t->getName());       

        m_globalTemplateList.remove(t);
        m_objTemplateTree.erase(t->getId());
        m_workingFolders.erase(t->getId());

        t->release();
    }
}


 
 
 
bool ObjectTemplateManager::setWorkingFolderAndFile(const std::string& templateName,
                                                    const std::string& file)
/* RECON: different 33:66748 */ {
    IObjectTemplate* temp = getTemplate(templateName);
    if (!temp)
        return false;

    typedef std::map<unsigned int, std::string>::iterator Iter;
    const unsigned int id = temp->getId();

    if (m_workingFolders.find(id) == m_workingFolders.end())
    {
        m_workingFolders.insert(std::make_pair(id, file));
    }
    else
    {
        Iter slot = m_workingFolders.lower_bound(id);
        if (slot == m_workingFolders.end() || id < slot->first)
            slot = m_workingFolders.insert(slot, std::make_pair(id, std::string()));
        slot->second.assign(file);
    }
    return true;
}


 
 


 
 
void ObjectTemplateManager::getAllUsedTemplates(std::vector<const IObjectTemplate*>& out) const
{
    typedef std::list<IObjectTemplate*>::const_iterator Iter;
    for (Iter it = m_globalTemplateList.begin(); it != m_globalTemplateList.end(); ++it)
    {
        if (((*it)->getFlags() & 0x20) != 0)               
            out.push_back(*it);
    }
}

 
 
void ObjectTemplateManager::preCacheObjects() const
{
    typedef std::list<IObjectTemplate*>::const_iterator Iter;
    for (Iter it = m_globalTemplateList.begin(); it != m_globalTemplateList.end(); ++it)
    {
        const IObjectTemplate* t = *it;

        const bool wantsPreCache  = (t->getFlags() & 0x40) != 0;      
        const bool alreadyPreCached = (t->getFlags() & 0x20) != 0;    

        if (t->getClassID() == CID_ObjectSpawnerTemplate ||           
            (wantsPreCache && !alreadyPreCached))
        {
            t->preCache();                                            
        }
    }

    objectManager->destroyObjects();                                  
}


 
std::list<IObjectTemplate*>* ObjectTemplateManager::getGlobalTemplateList()
{
    return &m_globalTemplateList;
}

 

}  
}  
}  
/* RECON: missing 33:42127 dice::hfe::Hash::exists */
