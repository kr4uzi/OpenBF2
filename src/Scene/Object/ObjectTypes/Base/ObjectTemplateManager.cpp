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

typedef Hash<std::string, const world::IObjectTemplate*, StringHashNoCaseHashFunc> TemplateNameHash; // [CHOSEN, not recovered] local name for existing hash type

template <> // [CHOSEN, not recovered] specialize only the template name table
struct TemplateNameHash::Node // [CHOSEN, not recovered] generic node lacks initializing constructor
{ // [CHOSEN, not recovered] keep existing hash node layout
    Node() /* RECON: unverified */ {} // [CHOSEN, not recovered] retain default construction for ordinary insert
    Node(Node* n, const std::string& k, const world::IObjectTemplate* v) // [CHOSEN, not recovered] constructor parameter order inferred from fields
        : next(n), key(k), value(v) /* RECON: unverified */ {} // [CHOSEN, not recovered] construct key directly in allocated node

    Node* next; // [CHOSEN, not recovered] retain generic node link name
    std::string key; // [CHOSEN, not recovered] retain generic node key name
    const world::IObjectTemplate* value; // [CHOSEN, not recovered] retain generic node value name
}; // [CHOSEN, not recovered] end of specialized node definition

template <> // [CHOSEN, not recovered] separate the observed bucket lookup call
inline bool TemplateNameHash::exists(const std::string& key, unsigned int bucket) const; // [CHOSEN, not recovered] define after the template creation code

static inline bool hasTemplateName(const TemplateNameHash& names, const std::string& key, unsigned int bucket) // [CHOSEN, not recovered] preserve search string evaluation order
/* RECON: unverified */ { // [CHOSEN, not recovered] follow existing hash chain lookup
    for (TemplateNameHash::Node* n = names.m_buckets[bucket]; n; n = n->next) // [CHOSEN, not recovered] iterator name and loop spelling inferred
    { // [CHOSEN, not recovered] compare keys within this bucket
        const char* name = key.c_str(); // [CHOSEN, not recovered] evaluate search string before stored key
        if (hashKeyStrCaseCmp(n->key.c_str(), name) == 0) // [CHOSEN, not recovered] use existing case insensitive comparator
            return true; // [CHOSEN, not recovered] express match as boolean return
    } // [CHOSEN, not recovered] end of hash chain traversal
    return false; // [CHOSEN, not recovered] express miss as boolean return
} // [CHOSEN, not recovered] end of local name lookup

template <> // [CHOSEN, not recovered] specialize lookup for this hash type
inline bool TemplateNameHash::exists(const std::string& key) const // [CHOSEN, not recovered] first lookup computes its own bucket
/* RECON: unverified */ { // [CHOSEN, not recovered] follow existing single argument interface
    return hasTemplateName(*this, key, bucketOf(key)); // [CHOSEN, not recovered] share comparison with bucket lookup
} // [CHOSEN, not recovered] end of specialized name lookup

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
{
    if (!eventManager->registerEventHandler(ECCore, this, -1000))
    {
        Debug(DEBUGTYPE_6, "Scene/Object/ObjectTypes/Base/ObjectTemplateManager.cpp", 51).getStream()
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

 
 
 

IObjectTemplate* ObjectTemplateManager::createTemplate(unsigned int classId, const std::string& name) // [CHOSEN, not recovered] parameter names retained from reconstruction
{
    const std::string localName(name); // [CHOSEN, not recovered] local name and constness inferred

    if (m_objTemplateNameHashes.exists(localName)) // [CHOSEN, not recovered] single argument lookup inferred from boolean
    {
        IObjectTemplate* existing = getTemplate(localName); // [CHOSEN, not recovered] existing pointer name inferred
        setActiveObjectTemplate(existing);
        return existing;
    }

    IObjectTemplate* temp = static_cast<IObjectTemplate*>( // [CHOSEN, not recovered] pointer name and cast spelling inferred
        classManager->createInstance(classId, IID_IObjectTemplate, 0));

    if (!temp)
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Failed to create object template " << localName; // [CHOSEN, not recovered] removed diagnostic, text guessed
        setActiveObjectTemplate(0);
        return 0;
    }

    if (m_engineInitialized)
        temp->updateFlags(0x4000, 0);

    temp->setName(localName);

    if ((temp->getFlags() & 0x2000) != 0)
    {
        temp->setId(m_soundObjectTemplateIdCounter); // [CHOSEN, not recovered] split from counter increment chosen
        ++m_soundObjectTemplateIdCounter; // [CHOSEN, not recovered] separate increment statement chosen
    }
    else
    {
        temp->setId(m_objectTemplateIdCounter); // [CHOSEN, not recovered] split from counter increment chosen
        ++m_objectTemplateIdCounter; // [CHOSEN, not recovered] separate increment statement chosen
    }

    temp->templateInitialize();

    const std::string& workingFile = io::mainConsole->getWorkingFile(); // [CHOSEN, not recovered] reference name inferred from console method
    if (!workingFile.empty())
        m_workingFolders.insert(std::make_pair(temp->getId(), workingFile)); // [CHOSEN, not recovered] pair form inferred from string copies

    m_objTemplateTree.insert(std::make_pair(temp->getId(), static_cast<const IObjectTemplate*>(temp))); // [CHOSEN, not recovered] pair and cast spelling inferred

    io::mainConsole->addAutoComplArgument(localName);

    const IObjectTemplate* entry = temp; // [CHOSEN, not recovered] local name for saved pointer
    const unsigned int insertBucket = m_objTemplateNameHashes.bucketOf(localName); // [CHOSEN, not recovered] bucket variable name inferred
    if (!m_objTemplateNameHashes.exists(localName, insertBucket)) // [CHOSEN, not recovered] use specialized lookup before inserting
    {
        m_objTemplateNameHashes.m_buckets[insertBucket] = // [CHOSEN, not recovered] direct insertion preserves key copy construction
            new TemplateNameHash::Node(m_objTemplateNameHashes.m_buckets[insertBucket], localName, entry); // [CHOSEN, not recovered] use the specialized node constructor
    }

    m_globalTemplateList.push_back(temp); // [CHOSEN, not recovered] append inferred from list insert position

    setActiveObjectTemplate(temp);
    return temp;
}

} // [CHOSEN, not recovered] leave world for hash specialization

template <> // [CHOSEN, not recovered] specialize the bucket lookup separately
inline bool TemplateNameHash::exists(const std::string& key, unsigned int bucket) const // [CHOSEN, not recovered] definition follows observed out of line call
/* RECON: different 33:42127 */ { // [CHOSEN, not recovered] use same comparison in both searches
    return hasTemplateName(*this, key, bucket); // [CHOSEN, not recovered] reuse name comparison in supplied bucket
} // [CHOSEN, not recovered] end of specialized bucket lookup

namespace world { // [CHOSEN, not recovered] resume template manager definitions


 
 
 
 
IObjectTemplate* ObjectTemplateManager::createTemplate(const std::string& className,
                                                       const std::string& name)
{
    const unsigned int cid = getClassIDFromTemplateClassName(className);    
    return createTemplate(cid, name);                                       
}

 
 
void ObjectTemplateManager::registerTemplateClass(unsigned int classId, const std::string& name)
/* RECON: different 33:39431 */ {
     
    typedef std::map<unsigned int, std::string>::iterator Iter;
    Iter it(0);
    for (it = m_tempClasses.begin(); it != m_tempClasses.end(); )
    {
        if (compareIgnoreCase(name.c_str(), it->second.c_str()) == 0)
        {
            m_tempClasses.erase(it);
            break;                                    
        }
        ++it;
    }

     
    m_tempClasses[classId] = name;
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

    if (m_workingFolders.find(temp->getId()) == m_workingFolders.end())
        m_workingFolders.insert(std::make_pair(temp->getId(), file));
    else
        m_workingFolders[temp->getId()] = file;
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
