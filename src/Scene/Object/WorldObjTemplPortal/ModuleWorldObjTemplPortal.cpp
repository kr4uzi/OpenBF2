/* RECON: partial 33:9545 */ #line 1 "Scene/Object/WorldObjTemplPortal/ModuleWorldObjTemplPortal.cpp"
#include <string>
#include <utility>
#include <sstream>
#include <iostream>
#include <list>
#include <vector>
namespace dice { namespace hfe {
class ConsoleObject
{
public:
    static const char* mDefaultStaticObjectName;
    static const char* mDefaultDynamicObjectName;
    static unsigned int mDefaultAccess;
    static unsigned char mDefaultCategory;
    virtual ~ConsoleObject() {}
    virtual void*         getObject() const = 0;
    virtual const char*   getObjectName() const = 0;
    virtual const char*   getFunctionName() const = 0;
    virtual int           getType() const = 0;
    virtual int           getAccess() const = 0;
    virtual unsigned char getCategory() const = 0;
    virtual const char*   getReturnType() const = 0;
    virtual const char*   getArgType(int index) const = 0;
    virtual int           getMinNoArgs() const = 0;
    virtual int           getMaxNoArgs() const = 0;
    virtual bool          isActive() const = 0;
    virtual bool          hasRange() const = 0;
    virtual std::pair<const void*, const void*> getRange() const = 0;
    virtual std::pair<std::string, std::string> getRangeAsString() const = 0;
    virtual std::string   getDeltaAsString() const = 0;
    virtual bool          hasReturnValue() const = 0;
    virtual bool          isDynamic() const = 0;
    virtual bool          isSetGet() const = 0;
    virtual bool          hasBundledType() const = 0;
    virtual std::string   getTypeDescription() const = 0;
    virtual std::string   execute(std::string* args, int argCount) = 0;
};

class ConsoleObjectBaseImpl : public ConsoleObject
{
public:
    virtual ~ConsoleObjectBaseImpl() /* RECON: unverified */ {}
    virtual void*         getObject() const;
    virtual const char*   getObjectName() const;
    virtual const char*   getFunctionName() const;
    virtual int           getType() const;
    virtual int           getAccess() const;
    virtual unsigned char getCategory() const;
    virtual const char*   getReturnType() const;
    virtual const char*   getArgType(int index) const;
    virtual int           getMinNoArgs() const;
    virtual int           getMaxNoArgs() const;
    virtual bool          isActive() const;
    virtual bool          hasRange() const;
    virtual std::pair<const void*, const void*> getRange() const;
    virtual std::pair<std::string, std::string> getRangeAsString() const;
    virtual std::string   getDeltaAsString() const;
    virtual bool          hasReturnValue() const;
    virtual bool          isDynamic() const;
    virtual bool          isSetGet() const;
    virtual bool          hasBundledType() const;
    virtual std::string   getTypeDescription() const;
    virtual std::string   execute(std::string* args, int argCount);
    virtual bool        isObjectActive() const;
    virtual void* executeObjectMethod();
    virtual std::string getReturnValueAsString() const;
    virtual void        setArgFromString(int index,
                                         const std::string&);
    virtual bool        objectHasRange() const;
    virtual std::pair<const void*, const void*> getObjectRange() const;
    virtual std::string getObjectDeltaAsString() const;
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const;
    virtual bool checkObjectRange(bool);
    virtual bool        objectHasBundledType() const;
    virtual std::string getObjectTypeDescription() const;
protected:
     int           m_type;
     const char*   m_objectName;
     const char*   m_functionName;
     int           m_access;
     unsigned char m_category;
     int           m_minNoArgs;
     int           m_maxNoArgs;
     int           m_argCount;
     std::string*  m_args[10];
     const char*   m_returnType;
     const char*   m_argTypes[10];
     int           m_argNeedsConversion[10];
     bool          m_hasReturnValue;
     bool          m_isDynamic;
};
class SetConsoleClassDefaults
{
public:
    SetConsoleClassDefaults(const char* objectName, unsigned int access, unsigned char category);
};
class IBase;
struct ClassRegInfo
{
    unsigned int classId;
    std::string name;
    IBase* (*create)(unsigned int, IBase*);
    ClassRegInfo(unsigned int id, const std::string& n, IBase* (*factory)(unsigned int, IBase*))
        : classId(id), name(n), create(factory) /* RECON: unverified */ {}
};
struct SingletonRegInfo
{
    std::string name;
    IBase** instance;
    unsigned int iid;
    unsigned int classId;
    int flags;
    SingletonRegInfo(const std::string& n, IBase** p, unsigned int i, unsigned int c, int f)
        : name(n), instance(p), iid(i), classId(c), flags(f) /* RECON: unverified */ {}
};
class IClassServer
{
public:
    virtual void addRef() = 0;
    virtual int  getRef() = 0;
    virtual int  release() = 0;
    virtual void* queryInterface(unsigned int iid) const = 0;
    virtual void getClassList(std::vector<ClassRegInfo>&) = 0;
    virtual void getSingletonList(std::vector<SingletonRegInfo>&) = 0;
};
class IModule : public IClassServer
{
public:
    virtual bool  init() = 0;
    virtual bool  close() = 0;
protected:
    ~IModule() /* RECON: unverified */ {}
};
class ConsoleObjects
{
public:
    bool registerConsoleObjects(std::list<ConsoleObject*>&);
    bool unregisterConsoleObjects(std::list<ConsoleObject*>&);
};
extern ConsoleObjects* mainConsoleObjects;
class IBase;
namespace world {
} // namespace world
class IBase
{
public:
    virtual void addRef() = 0;
    virtual int getRef() = 0;
    virtual int release() = 0;
    virtual void* queryInterface(unsigned int) const = 0;
protected:
    ~IBase() /* RECON: unverified */ {}
};
namespace world {
class IPortalManager : public IBase {};
class PortalManager : public IPortalManager
{
public:
    bool getShowStats() const;
    int getDebugLevel() const;
    void setDebugLevel(int);
    void setShowStats(bool);
};

IBase* portalManager;
namespace {
static std::list<ConsoleObject*> objTemplPortalList;
static SetConsoleClassDefaults PortalfullAccessSetConsoleClassDefaults("Portal", 2, 0);
class ConsoleClass30 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass30()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "showStats";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplPortalList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const /* RECON: unverified 33:28358 */ { return portalManager != 0; }
    virtual void* executeObjectMethod()
    /* RECON: unverified 33:10942 */ {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<PortalManager*>(portalManager)->getShowStats();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<PortalManager*>(portalManager)->setShowStats(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:41198 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:29072 */ {
        if (index == 1)
        {
            static bool arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    bool m_returnValue;
};
static ConsoleClass30 consoleObject30;
class ConsoleClass31 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass31()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "debugLevel";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplPortalList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const /* RECON: unverified 33:16412 */ { return portalManager != 0; }
    virtual void* executeObjectMethod()
    /* RECON: unverified 33:61878 */ {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<PortalManager*>(portalManager)->getDebugLevel();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<PortalManager*>(portalManager)->setDebugLevel(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:66011 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:56680 */ {
        if (index == 1)
        {
            static int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    int m_returnValue;
};
static ConsoleClass31 consoleObject31;
}
class ObjTemplPortalModule : public IModule
{
public:
    virtual void addRef();
    virtual int  getRef();
    virtual int  release();
    virtual void* queryInterface(unsigned int iid) const;
    virtual void getClassList(std::vector<ClassRegInfo>&);
    virtual void getSingletonList(std::vector<SingletonRegInfo>&);
    virtual bool  init();
    virtual bool  close();
private:
    int m_refCount;
};

template<class T> struct ClassFactory
{
    static IBase* create(unsigned int, IBase*);
};
const unsigned int CID_PortalManager = 283933184u;
const unsigned int IID_IPortalManager = 3779117819u;

void ObjTemplPortalModule::getClassList(std::vector<ClassRegInfo>& out)
{
    out.push_back(ClassRegInfo(CID_PortalManager, "dice.hfe.world.PortalManager.Standard",
                               &ClassFactory<PortalManager>::create));
}

void ObjTemplPortalModule::getSingletonList(std::vector<SingletonRegInfo>& out)
/* RECON: unverified 33:32250 */ {
    out.push_back(SingletonRegInfo("PortalManager", &portalManager, IID_IPortalManager, CID_PortalManager, 1));
}

bool ObjTemplPortalModule::init()
/* RECON: unverified 33:17198 */ {
    mainConsoleObjects->registerConsoleObjects(objTemplPortalList);
    return true;
}

bool ObjTemplPortalModule::close()
/* RECON: unverified 33:23657 */ {
    mainConsoleObjects->unregisterConsoleObjects(objTemplPortalList);
    return true;
}
}
} }
/* RECON: missing 33:20373 dice::hfe::world::ObjTemplPortalModule::release */
/* RECON: missing 33:37529 dice::hfe::world::ClassFactory */
/* RECON: missing 33:42126 dice::hfe::world::ObjTemplPortalModule::queryInterface */
/* RECON: missing 33:47224 dice::hfe::world::ObjTemplPortalModule::addRef */
/* RECON: missing 33:60548 dice::hfe::world::ObjTemplPortalModule::getRef */
