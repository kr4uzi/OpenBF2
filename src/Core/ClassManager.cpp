/* RECON: partial 33:3860 */ #line 1 "Core/ClassManager.cpp"
 
 

#include "ClassManager.h"
#include "Ids.h"                           
#include "Debug.h"                         
#include "StringUtil.h"                    
#include "Ids.h"                           
#include <map>                             
#include <algorithm>                       
#include <sstream>                         

namespace dice {
namespace hfe {

 
 
ClassManager::ClassManager()
    : m_refCount(1)              
    , m_singletonsInit(false)    
/* RECON: different 33:51806 33:57397 */ {
     
     
     
}

 
 
 
ClassManager::~ClassManager()
/* RECON: different 33:26585 33:42831 33:66220 */ {
    if (!m_classServerTree.empty())
    {
        Debug(DebugTypeError, "Core/ClassManager.cpp", 32, "")
            << m_classServerTree.size()
            << " Server(s) not released, please run DEBUG build and check result again to find out location!";
    }

    while (!m_normalSingletons.empty())
        unregisterSingleton((--m_normalSingletons.end())->first);
}

 

 
 
 
 
void ClassManager::registerServer(IClassServer* server)
/* RECON: different 33:51660 */ {
    addServer(server);

     
    std::vector<ClassRegInfo> classes;
    server->getClassList(classes);                

    for (std::vector<ClassRegInfo>::iterator c = classes.begin(); c != classes.end(); ++c)
    {
        ClassInfo info;
        info.create  = c->create;
        info.classId = c->classId;
        info.name    = c->name;
        info.server  = server;

         
        ClassInfo existing;
        if (getClassInfo(c->classId, existing))
        {
            Debug(DEBUGTYPE_6, "Core/ClassManager.cpp", 122, __FUNCTION__)
                << "Duplicate registration of class id " << c->classId
                << ". Already used by:" << existing.name
                << " tried to set new name:" << c->name;
        }
        if (getClassInfo(c->name, existing))
        {
            Debug(DEBUGTYPE_6, "Core/ClassManager.cpp", 126, __FUNCTION__)
                << "Duplicate registration of class name \"" << c->name << "\""
                << " exists already as:" << existing.name;
        }

        m_classInfos.push_back(info);
    }

     
    std::vector<SingletonRegInfo> singletons;
    server->getSingletonList(singletons);         

    for (std::vector<SingletonRegInfo>::iterator s = singletons.begin(); s != singletons.end(); ++s)
        registerSingleton(*s);                    
}

 

 
 
 
 
void ClassManager::initSingletons()
/* RECON: different 33:60633 */ {
    for (std::map<std::string, SingletonInfo>::iterator it = m_normalSingletons.begin();
         it != m_normalSingletons.end(); ++it)
    {
        if (it->second.flags & 1)
            createSingleton(it->first, it->second);
    }
    m_singletonsInit = true;
}

 

 
 
 
 
void ClassManager::createSingleton(const std::string& name, SingletonInfo& info)
/* RECON: different 33:56549 */ {
    IBase* previous = *info.instance;
    if (previous)
        previous->release();                      

    *info.instance = createInstance(info.classId, info.iid, 0);    

     
    std::string className;
    if (!getClassName(info.classId, className))
        className = formatString("Unknown ID %d", info.classId);
}


 
 
 
IBase* ClassManager::createInstance(unsigned int cid, unsigned int iid, IBase* outer)
/* RECON: different 33:59042 */ {
    ClassInfo info;
    if (!getClassInfo(cid, info))
        return 0;
    return info.create(iid, outer);
}

 
 
 
IBase* ClassManager::createInstance(unsigned int iid, IBase* outer)
{
    unsigned int cid;
    if (!getDefaultClass(iid, cid))
        return 0;
    return createInstance(cid, iid, outer);
}

 
 
 
IBase* ClassManager::createInstance(std::string name, unsigned int iid, IBase* outer)
/* RECON: different 33:54707 */ {
    ClassInfo info;
    if (!getClassInfo(name, info))
        return 0;
    return info.create(iid, outer);
}

 
 

 
 
 
 
 
void ClassManager::registerSingleton(const SingletonRegInfo& info)
/* RECON: different 33:46050 */ {
     
     
     
    SingletonInfo si;
    si.instance = info.instance;
    si.iid      = info.iid;
    si.classId  = info.classId;
    si.flags    = info.flags;

    m_normalSingletons[info.name] = si;

     
     
     
    if (si.flags & 2)
        createSingleton(info.name, si);

     
     
    std::string className;
    if (!getClassName(si.classId, className))
        className = formatString("Unknown ID %d", si.classId);
}

 
 
 
 
bool ClassManager::getClassInfo(unsigned int classId, ClassInfo& out)
/* RECON: different 33:42604 */ {
    for (std::vector<ClassInfo>::iterator it = m_classInfos.begin(); it != m_classInfos.end(); ++it)
        if (it->classId == classId) { out = *it; return true; }
    return false;
}

 
bool ClassManager::getClassInfo(const std::string& name, ClassInfo& out)
/* RECON: different 33:21597 */ {
    for (std::vector<ClassInfo>::iterator it = m_classInfos.begin(); it != m_classInfos.end(); ++it)
        if (equalsIgnoreCase(it->name, name)) { out = *it; return true; }
    return false;
}

 
 
bool ClassManager::getDefaultClass(unsigned int iid, unsigned int& cid)
/* RECON: different 33:34050 */ {
    std::map<unsigned int, unsigned int>::iterator it = m_defaultClasses.find(iid);
    if (it == m_defaultClasses.end())
        return false;
    cid = it->second;
    return true;
}

 

 
void ClassManager::addRef()
/* RECON: different 33:17957 */ {
    ++m_refCount;
}

 
int ClassManager::getRef()
/* RECON: different 33:66103 */ {
    return m_refCount;
}

 
 
int ClassManager::release()
/* RECON: different 33:35867 */ {
    --m_refCount;
    int count = m_refCount;              
    if (count == 0 && this)
        delete this;                     
    return count;
}

 
 
 
void* ClassManager::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ClassManager*>(this);
    if (iid == IID_IClassManager)
        return const_cast<ClassManager*>(this);
    return 0;
}

 
 
 
void ClassManager::addServer(IClassServer* server)
/* RECON: different 33:46765 */ {
    findServer(server);

    std::string s;
    m_classServerTree.insert(std::make_pair(server, s));

    server->addRef();                    
}

 
bool ClassManager::findServer(IClassServer* server)
/* RECON: different 33:66362 */ {
    return m_classServerTree.find(server) != m_classServerTree.end();
}

 
void ClassManager::removeServer(IClassServer* server)
/* RECON: different 33:35283 */ {
    m_classServerTree.erase(m_classServerTree.find(server));
    server->release();                   
}

 
 
 
 
void ClassManager::unregisterServer(IClassServer* server)
/* RECON: different 33:28213 */ {
    findServer(server);

     
    std::vector<SingletonRegInfo> singletons;
    server->getSingletonList(singletons);         

    for (std::vector<SingletonRegInfo>::reverse_iterator s = singletons.rbegin();
         s != singletons.rend(); ++s)
        unregisterSingleton(s->name);             

     
    std::vector<ClassRegInfo> classes;
    server->getClassList(classes);                

    for (std::vector<ClassRegInfo>::reverse_iterator c = classes.rbegin();
         c != classes.rend(); ++c)
    {
        std::vector<ClassInfo>::iterator it =
            std::find(m_classInfos.begin(), m_classInfos.end(), c->name);
        m_classInfos.erase(it);                   
    }

    removeServer(server);
}

 
 
void ClassManager::setDefaultClass(unsigned int iid, unsigned int classId)
/* RECON: different 33:33954 */ {
    m_defaultClasses[iid] = classId;
}

 
 
 
bool ClassManager::getClassName(unsigned int classId, std::string& name)
{
    ClassInfo info;
    if (!getClassInfo(classId, info))
        return false;
    name = info.name;
    return true;
}

 
 
 
bool ClassManager::getClassID(const std::string& name, unsigned int& classId)
/* RECON: different 33:14150 */ {
    ClassInfo info;
    if (!getClassInfo(name, info))
        return false;
    classId = info.classId;
    return true;
}

 
 
 
bool ClassManager::setSingletonClass(const std::string& name, unsigned int classId)
/* RECON: different 33:34204 */ {
    std::map<std::string, SingletonInfo>::iterator it = m_normalSingletons.find(name);
    if (it == m_normalSingletons.end())
        return false;

    it->second.classId = classId;

    if (m_singletonsInit)
        createSingleton(it->first, it->second);

    return true;
}

 
 
bool ClassManager::getSingletonClass(const std::string& name, unsigned int& classId)
{
    return false;
}

 
 
 
void ClassManager::unregisterSingleton(const std::string& name)
/* RECON: different 33:58004 */ {
    std::map<std::string, SingletonInfo>::iterator it = m_normalSingletons.find(name);
    if (it == m_normalSingletons.end())
        return;

    if (it->second.flags & 3)
    {
        IBase* obj = *it->second.instance;
        if (obj)
        {
            obj->release();                       
            *it->second.instance = 0;
        }
    }

    m_normalSingletons.erase(it);
}

 
 
IBase* ClassManager::getSingleton(const std::string& name)
/* RECON: different 33:58995 */ {
    std::map<std::string, SingletonInfo>::iterator it = m_normalSingletons.find(name);
    if (it == m_normalSingletons.end())
        return 0;
    return *it->second.instance;
}

 
 
void* ClassManager::getSingletonAs(const std::string& name, unsigned int iid)
/* RECON: different 33:32794 */ {
    std::map<std::string, SingletonInfo>::iterator it = m_normalSingletons.find(name);
    if (it == m_normalSingletons.end())
        return 0;

    IBase* obj = *it->second.instance;
    return obj->queryInterface(iid);              
}

 
 
void ClassManager::registerSimpleSingleton(const std::string& name, void* p)
/* RECON: different 33:56987 */ {
    m_simpleSingletons.insert(std::make_pair(name, p));
}

 
 
void ClassManager::unregisterSimpleSingleton(const std::string& name)
/* RECON: different 33:58714 */ {
    m_simpleSingletons.erase(name);
}

 
 
void* ClassManager::getSimpleSingleton(const std::string& name) const
/* RECON: different 33:22553 */ {
    std::map<std::string, void*>::const_iterator it = m_simpleSingletons.find(name);
    if (it == m_simpleSingletons.end())
        return 0;
    return it->second;
}

 

 
 
std::string ClassManager::getPrintableSingletonList() const
/* RECON: different 33:55210 */ {
    std::stringstream ss;

    ss << "\nSimple Singletons:\n------------------\n";
    for (std::map<std::string, void*>::const_iterator it = m_simpleSingletons.begin();
         it != m_simpleSingletons.end(); ++it)
        ss << it->first << "\n";

    ss << "\nNormal Singletons:\n------------------\n";
    for (std::map<std::string, SingletonInfo>::const_iterator it = m_normalSingletons.begin();
         it != m_normalSingletons.end(); ++it)
        ss << it->first << "\n";

    return ss.str();
}

 
 
void ClassManager::getAllClassIncludingSubstring(const std::string& sub,
                                                 std::vector<std::string>& out) const
/* RECON: different 33:33340 */ {
    for (std::vector<ClassInfo>::const_iterator it = m_classInfos.begin();
         it != m_classInfos.end(); ++it)
    {
        if (it->name.find(sub) != std::string::npos)
            out.push_back(it->name);
    }
}

}  
}  
