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
{
     
     
     
}

 
 
 
ClassManager::~ClassManager()
{
    if (!m_classServerTree.empty())
    {
        Debug(DebugTypeError, "Core/ClassManager.cpp", 32, "").getStream()
            << m_classServerTree.size()
            << " Server(s) not released, please run DEBUG build and check result again to find out location!";
    }

    while (!m_normalSingletons.empty())
        unregisterSingleton(m_normalSingletons.rbegin()->first);
}

 

 
 
 
 
void ClassManager::createSingleton(const std::string& name, SingletonInfo& info)
/* RECON: different 33:56549 */ {
    if (*info.instance)
        (*info.instance)->release();

    *info.instance = createInstance(info.classId, info.iid, 0);


    char buffer[304];  // [CHOSEN, not recovered] unused buffer for stack size
    std::string className;
    if (!getClassName(info.classId, className))
        className = formatString("Unknown ID %d", info.classId);
}

void ClassManager::registerSingleton(const SingletonRegInfo& info)
/* RECON: different 33:46050 */ {
    {  // [CHOSEN, not recovered] scope frees the stack area before si
        char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    }  // [CHOSEN, not recovered] scope frees the stack area before si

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
    {
        className = formatString("Unknown ID %d", si.classId);
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Unknown class id " << si.classId;  // [CHOSEN, not recovered] removed diagnostic, text guessed
    }
}

void ClassManager::setDefaultClass(unsigned int iid, unsigned int classId)
{
    m_defaultClasses[iid] = classId;
}

void ClassManager::registerServer(IClassServer* server)
{
    BF_ASSERT(server);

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
        BF_ASSERT(info.create);


        ClassInfo existing;
        if (getClassInfo(c->classId, existing))
        {
            Debug(DEBUGTYPE_6, "Core/ClassManager.cpp", 122).getStream()
                << "Duplicate registration of class id " << c->classId
                << ". Already used by:" << existing.name
                << " tried to set new name:" << c->name;
        }
        if (getClassInfo(c->name, existing))
        {
            Debug(DEBUGTYPE_6, "Core/ClassManager.cpp", 126).getStream()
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

void ClassManager::unregisterServer(IClassServer* server)
{
    bool found = findServer(server);
    BF_ASSERT(found);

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
        BF_ASSERT(it != m_classInfos.end());
        m_classInfos.erase(it);
    }

    removeServer(server);
}

 

 
 
 
 
void ClassManager::initSingletons()
/* RECON: different 33:60633 */ {
    std::map<std::string, SingletonInfo>::iterator it;
    it = m_normalSingletons.begin();
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    for (; it != m_normalSingletons.end(); it++)
    {
        if (it->second.flags & 1)
            createSingleton(it->first, it->second);
    }
    m_singletonsInit = true;
}

 

 
 
 
 


 
 
 
std::string ClassManager::getPrintableSingletonList() const  // [CHOSEN, not recovered] placement to match stream cleanup registers
/* RECON: different 33:55210 */ {
    std::stringstream ss;  // [CHOSEN, not recovered] existing stream variable name retained

    std::map<std::string, void*>::const_iterator simple;  // [CHOSEN, not recovered] local name for first iterator
    ss << "\nSimple Singletons:\n------------------\n";
    for (simple = m_simpleSingletons.begin(); simple != m_simpleSingletons.end(); simple++)  // [CHOSEN, not recovered] loop form and postfix like initSingletons
        ss << simple->first << "\n";  // [CHOSEN, not recovered] chained insertion with chosen local name

    ss << "\nNormal Singletons:\n------------------\n";
    std::map<std::string, SingletonInfo>::const_iterator normal;  // [CHOSEN, not recovered] local name for second iterator
    for (normal = m_normalSingletons.begin(); normal != m_normalSingletons.end(); normal++)  // [CHOSEN, not recovered] loop form and postfix like initSingletons
        ss << normal->first << "\n";  // [CHOSEN, not recovered] chained insertion with chosen local name

    return ss.str();
}

IBase* ClassManager::createInstance(unsigned int cid, unsigned int iid, IBase* outer)
{
    ClassInfo info;
    IBase* instance = 0;
    if (getClassInfo(cid, info))
        instance = info.create(iid, outer);
    return instance;
}

 
 
 
IBase* ClassManager::createInstance(unsigned int iid, IBase* outer)
{
    unsigned int cid;
    if (!getDefaultClass(iid, cid))
        return 0;
    return createInstance(cid, iid, outer);
}

 
 
 
IBase* ClassManager::createInstance(std::string name, unsigned int iid, IBase* outer)
{
    ClassInfo info;
    IBase* instance = 0;
    if (getClassInfo(name, info))
        instance = info.create(iid, outer);
    return instance;
}

 
 

 
 
 
 
 

 
 
 
 
bool ClassManager::getClassInfo(unsigned int classId, ClassInfo& out)
{
    for (std::vector<ClassInfo>::iterator it = m_classInfos.begin(); it != m_classInfos.end(); ++it)
        if (it->classId == classId) { out = *it; return true; }
    return false;
}

 
bool ClassManager::getClassInfo(const std::string& name, ClassInfo& out)
{
    for (std::vector<ClassInfo>::iterator it = m_classInfos.begin(); it != m_classInfos.end(); ++it)
        if (equalsIgnoreCase(it->name, name)) { out = *it; return true; }
    return false;
}

 
 
bool ClassManager::getDefaultClass(unsigned int iid, unsigned int& cid)
{
    std::map<unsigned int, unsigned int>::iterator it = m_defaultClasses.find(iid);
    if (it == m_defaultClasses.end())
        return false;
    cid = it->second;
    return true;
}

 

 
void ClassManager::addRef()
/* RECON: different 33:17957 */ {
    int count = m_refCount;
    count++;
    m_refCount = count;
}

 
int ClassManager::getRef()
{
    return m_refCount;
}

 
 
int ClassManager::release()
{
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
{
    std::map<IClassServer*, std::string>::iterator it = m_classServerTree.find(server);
    if (it == m_classServerTree.end())
        return false;
    return true;
}

void ClassManager::removeServer(IClassServer* server)
/* RECON: different 33:35283 */ {
    std::map<IClassServer*, std::string>::iterator it = m_classServerTree.find(server);
    char buffer[256];  // [CHOSEN, not recovered] unused buffer for stack size
    m_classServerTree.erase(it);
    server->release();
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
{
    ClassInfo info;
    if (getClassInfo(name, info))
    {
        classId = info.classId;
        return true;
    }
    return false;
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

    char buffer[256];  // [CHOSEN, not recovered] unused buffer for stack size
    SingletonInfo& info = it->second;
    if (info.flags & 3)
    {
        if (*info.instance)
        {
            (*info.instance)->release();
            *info.instance = 0;
        }
    }

    m_normalSingletons.erase(it);
}

 
 
IBase* ClassManager::getSingleton(const std::string& name)
/* RECON: different 33:58995 */ {
    std::map<std::string, SingletonInfo>::iterator it = m_normalSingletons.find(name);
    char buffer[336];  // [CHOSEN, not recovered] unused buffer for stack size
    if (it == m_normalSingletons.end())
        return 0;
    return *it->second.instance;
}

 
 
void* ClassManager::getSingletonAs(const std::string& name, unsigned int iid)
/* RECON: different 33:32794 */ {
    std::map<std::string, SingletonInfo>::iterator it = m_normalSingletons.find(name);
    char buffer[336];  // [CHOSEN, not recovered] unused buffer for stack size
    if (it == m_normalSingletons.end())
        return 0;

    IBase* obj = *it->second.instance;
    return obj->queryInterface(iid);              
}

 
 
void ClassManager::registerSimpleSingleton(const std::string& name, void* p)
/* RECON: different 33:56987 */ {
    m_simpleSingletons.insert(std::make_pair(name, p));
    char buffer[272];  // [CHOSEN, not recovered] unused buffer for stack size
}

 
 
void ClassManager::unregisterSimpleSingleton(const std::string& name)
{
    m_simpleSingletons.erase(name);
}

 
 
void* ClassManager::getSimpleSingleton(const std::string& name) const
{
    std::map<std::string, void*>::const_iterator it = m_simpleSingletons.find(name);
    if (it == m_simpleSingletons.end())
        return 0;
    return it->second;
}

 

 
 
 
 
void ClassManager::getAllClassIncludingSubstring(const std::string& sub,
                                                 std::vector<std::string>& out) const
{
    for (std::vector<ClassInfo>::const_iterator it = m_classInfos.begin();
         it != m_classInfos.end(); ++it)
    {
        if (it->name.find(sub) != std::string::npos)
            out.push_back(it->name);
    }
}

}  
}  
