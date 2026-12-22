/* RECON: partial 33:6152 */ #line 1 "Game/Main/ModuleBF2.cpp"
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
struct ClassRegInfo;
struct SingletonRegInfo;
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
class BF2Engine;
extern BF2Engine* bf2Engine;
class BF2Engine
{
public:
    int getLockFPS() const;
    void setLockFPS(int);
};

class IGame;
IGame* game;
namespace {
static std::list<ConsoleObject*> myList;
static SetConsoleClassDefaults GamefullAccessSetConsoleClassDefaults("Game", 2, 0);
class ConsoleClass234 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass234()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "simulationRate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:65830 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:25126 */ {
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
static ConsoleClass234 consoleObject234;
static SetConsoleClassDefaults GameendUserAccessSetConsoleClassDefaults("Game", 1, 0);
class ConsoleClass242 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass242()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "lockFps";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const /* RECON: unverified 33:19372 */ { return bf2Engine != 0; }
    virtual void* executeObjectMethod()
    /* RECON: unverified 33:34049 */ {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = bf2Engine->getLockFPS();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            bf2Engine->setLockFPS(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:48623 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:32184 */ {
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
static ConsoleClass242 consoleObject242;
class ConsoleClass244 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass244()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "allowToggleFullscreen";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const /* RECON: unverified 33:17993 */ { return bf2Engine != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:65078 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:10426 */ {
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
static ConsoleClass244 consoleObject244;
}
class ModuleBF2 : public IModule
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

bool ModuleBF2::init()
/* RECON: unverified 33:30260 */ {
    mainConsoleObjects->registerConsoleObjects(myList);
    return true;
}

bool ModuleBF2::close()
/* RECON: different 33:26957 */ {
    mainConsoleObjects->unregisterConsoleObjects(myList);
    return true;
}
} }
/* RECON: missing 33:10655 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::getObjectRange */
/* RECON: missing 33:11567 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::getObjectRangeAsString */
/* RECON: missing 33:11618 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::objectHasRange */
/* RECON: missing 33:11919 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::setArgFromString */
/* RECON: missing 33:12513 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::executeObjectMethod */
/* RECON: missing 33:12531 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::getObjectRangeAsString */
/* RECON: missing 33:13077 dice::hfe::ModuleBF2::queryInterface */
/* RECON: missing 33:13146 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::~ConsoleClass278 */
/* RECON: missing 33:14579 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::objectHasRange */
/* RECON: missing 33:14606 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::objectHasRange */
/* RECON: missing 33:14613 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::setArgFromString */
/* RECON: missing 33:14679 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::executeObjectMethod */
/* RECON: missing 33:15489 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::~ConsoleClass238 */
/* RECON: missing 33:15490 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::setArgFromString */
/* RECON: missing 33:15878 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::executeObjectMethod */
/* RECON: missing 33:15919 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::getObjectRangeAsString */
/* RECON: missing 33:16051 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::checkObjectRange */
/* RECON: missing 33:16657 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::getObjectRangeAsString */
/* RECON: missing 33:16959 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::setArgFromString */
/* RECON: missing 33:17744 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::executeObjectMethod */
/* RECON: missing 33:17828 dice::hfe::ModuleBF2::getRef */
/* RECON: missing 33:18433 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::getReturnValueAsString */
/* RECON: missing 33:18445 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::getObjectRange */
/* RECON: missing 33:18905 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::~ConsoleClass265 */
/* RECON: missing 33:19321 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::getReturnValueAsString */
/* RECON: missing 33:19444 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::checkObjectRange */
/* RECON: missing 33:19849 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::objectHasRange */
/* RECON: missing 33:19901 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::~ConsoleClass271 */
/* RECON: missing 33:20461 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::isObjectActive */
/* RECON: missing 33:20615 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::~ConsoleClass238 */
/* RECON: missing 33:20842 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::getObjectRange */
/* RECON: missing 33:21022 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::getObjectRangeAsString */
/* RECON: missing 33:21354 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::isObjectActive */
/* RECON: missing 33:21787 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::executeObjectMethod */
/* RECON: missing 33:21815 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::~ConsoleClass278 */
/* RECON: missing 33:21989 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::~ConsoleClass255 */
/* RECON: missing 33:22194 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::isObjectActive */
/* RECON: missing 33:22236 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::objectHasRange */
/* RECON: missing 33:22238 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::executeObjectMethod */
/* RECON: missing 33:22735 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::objectHasRange */
/* RECON: missing 33:22968 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::~ConsoleClass264 */
/* RECON: missing 33:23220 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::~ConsoleClass276 */
/* RECON: missing 33:24051 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::getObjectRangeAsString */
/* RECON: missing 33:25177 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::executeObjectMethod */
/* RECON: missing 33:25599 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::setArgFromString */
/* RECON: missing 33:25701 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::isObjectActive */
/* RECON: missing 33:26168 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::executeObjectMethod */
/* RECON: missing 33:26858 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::executeObjectMethod */
/* RECON: missing 33:26885 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::getObjectRange */
/* RECON: missing 33:27042 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::getObjectRange */
/* RECON: missing 33:27075 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::~ConsoleClass245 */
/* RECON: missing 33:27093 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::isObjectActive */
/* RECON: missing 33:27465 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::getObjectRange */
/* RECON: missing 33:27681 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::~ConsoleClass255 */
/* RECON: missing 33:27833 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::getObjectRangeAsString */
/* RECON: missing 33:28050 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::setArgFromString */
/* RECON: missing 33:28152 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::getReturnValueAsString */
/* RECON: missing 33:28951 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::getReturnValueAsString */
/* RECON: missing 33:29555 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass244::executeObjectMethod */
/* RECON: missing 33:29937 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::objectHasRange */
/* RECON: missing 33:30137 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::setArgFromString */
/* RECON: missing 33:30162 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::getReturnValueAsString */
/* RECON: missing 33:30801 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::executeObjectMethod */
/* RECON: missing 33:31058 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::getObjectRange */
/* RECON: missing 33:31131 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::setArgFromString */
/* RECON: missing 33:31164 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::checkObjectRange */
/* RECON: missing 33:31987 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::getObjectRange */
/* RECON: missing 33:32295 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::executeObjectMethod */
/* RECON: missing 33:32414 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::isObjectActive */
/* RECON: missing 33:32427 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::~ConsoleClass277 */
/* RECON: missing 33:32432 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::isObjectActive */
/* RECON: missing 33:32498 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::getObjectRange */
/* RECON: missing 33:32516 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::checkObjectRange */
/* RECON: missing 33:32738 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::getReturnValueAsString */
/* RECON: missing 33:33081 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::isObjectActive */
/* RECON: missing 33:33329 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::isObjectActive */
/* RECON: missing 33:33734 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::executeObjectMethod */
/* RECON: missing 33:33791 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::setArgFromString */
/* RECON: missing 33:34235 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::checkObjectRange */
/* RECON: missing 33:34486 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::setArgFromString */
/* RECON: missing 33:34798 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::objectHasRange */
/* RECON: missing 33:34871 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::checkObjectRange */
/* RECON: missing 33:36124 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::checkObjectRange */
/* RECON: missing 33:36319 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::getObjectRangeAsString */
/* RECON: missing 33:36461 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::~ConsoleClass233 */
/* RECON: missing 33:36592 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::checkObjectRange */
/* RECON: missing 33:36988 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::setArgFromString */
/* RECON: missing 33:37276 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::~ConsoleClass269 */
/* RECON: missing 33:37743 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::getObjectRange */
/* RECON: missing 33:37818 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::getObjectRange */
/* RECON: missing 33:38591 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::getObjectRange */
/* RECON: missing 33:38619 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::getReturnValueAsString */
/* RECON: missing 33:38713 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::~ConsoleClass265 */
/* RECON: missing 33:39036 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass234::executeObjectMethod */
/* RECON: missing 33:39308 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::executeObjectMethod */
/* RECON: missing 33:39352 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::checkObjectRange */
/* RECON: missing 33:39744 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::getObjectRangeAsString */
/* RECON: missing 33:40229 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::~ConsoleClass271 */
/* RECON: missing 33:42169 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::objectHasRange */
/* RECON: missing 33:42235 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::checkObjectRange */
/* RECON: missing 33:42258 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::~ConsoleClass266 */
/* RECON: missing 33:42755 dice::hfe::ModuleBF2::release */
/* RECON: missing 33:43160 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::setArgFromString */
/* RECON: missing 33:43533 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::~ConsoleClass276 */
/* RECON: missing 33:43550 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::checkObjectRange */
/* RECON: missing 33:43816 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::~ConsoleClass272 */
/* RECON: missing 33:44138 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::checkObjectRange */
/* RECON: missing 33:44416 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::getReturnValueAsString */
/* RECON: missing 33:44648 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::executeObjectMethod */
/* RECON: missing 33:44789 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::getObjectRangeAsString */
/* RECON: missing 33:44791 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::objectHasRange */
/* RECON: missing 33:46128 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::executeObjectMethod */
/* RECON: missing 33:46368 dice::hfe::GameServer::create */
/* RECON: missing 33:47014 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::~ConsoleClass264 */
/* RECON: missing 33:47353 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::objectHasRange */
/* RECON: missing 33:47613 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::~ConsoleClass270 */
/* RECON: missing 33:48937 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::getObjectRangeAsString */
/* RECON: missing 33:49125 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::setArgFromString */
/* RECON: missing 33:49185 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::~ConsoleClass237 */
/* RECON: missing 33:49193 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::~ConsoleClass270 */
/* RECON: missing 33:49487 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::isObjectActive */
/* RECON: missing 33:49684 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::checkObjectRange */
/* RECON: missing 33:49935 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::setArgFromString */
/* RECON: missing 33:51605 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::getReturnValueAsString */
/* RECON: missing 33:51842 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::checkObjectRange */
/* RECON: missing 33:52267 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::isObjectActive */
/* RECON: missing 33:52386 dice::hfe::ModuleBF2::addRef */
/* RECON: missing 33:52510 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass234::isObjectActive */
/* RECON: missing 33:53154 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::isObjectActive */
/* RECON: missing 33:53290 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::~ConsoleClass232 */
/* RECON: missing 33:53575 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::getReturnValueAsString */
/* RECON: missing 33:54470 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::getReturnValueAsString */
/* RECON: missing 33:55070 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::~ConsoleClass233 */
/* RECON: missing 33:55461 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass238::getReturnValueAsString */
/* RECON: missing 33:56049 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::executeObjectMethod */
/* RECON: missing 33:56688 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::getObjectRangeAsString */
/* RECON: missing 33:56705 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::isObjectActive */
/* RECON: missing 33:57427 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::objectHasRange */
/* RECON: missing 33:57715 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::~ConsoleClass269 */
/* RECON: missing 33:57948 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::~ConsoleClass232 */
/* RECON: missing 33:58958 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::~ConsoleClass237 */
/* RECON: missing 33:59362 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass270::isObjectActive */
/* RECON: missing 33:59733 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::getReturnValueAsString */
/* RECON: missing 33:60209 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::getObjectRange */
/* RECON: missing 33:60455 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass272::~ConsoleClass272 */
/* RECON: missing 33:60770 dice::hfe::world::PlayerManager::create */
/* RECON: missing 33:61199 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass232::getObjectRange */
/* RECON: missing 33:62411 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::getObjectRange */
/* RECON: missing 33:63060 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::getReturnValueAsString */
/* RECON: missing 33:63298 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::getObjectRangeAsString */
/* RECON: missing 33:63512 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass237::objectHasRange */
/* RECON: missing 33:63936 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass265::isObjectActive */
/* RECON: missing 33:64337 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass278::getObjectRange */
/* RECON: missing 33:64427 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::getObjectRangeAsString */
/* RECON: missing 33:64679 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::setArgFromString */
/* RECON: missing 33:65079 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::getReturnValueAsString */
/* RECON: missing 33:65169 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::~ConsoleClass245 */
/* RECON: missing 33:65192 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass264::getObjectRangeAsString */
/* RECON: missing 33:65220 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass245::getObjectRangeAsString */
/* RECON: missing 33:65708 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass255::checkObjectRange */
/* RECON: missing 33:66028 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::setArgFromString */
/* RECON: missing 33:66045 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::getReturnValueAsString */
/* RECON: missing 33:66416 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::objectHasRange */
/* RECON: missing 33:66755 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass269::checkObjectRange */
/* RECON: missing 33:67112 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass233::objectHasRange */
/* RECON: missing 33:67193 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass277::~ConsoleClass277 */
/* RECON: missing 33:67846 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass266::~ConsoleClass266 */
/* RECON: missing 33:67902 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass276::objectHasRange */
/* RECON: missing 33:68398 dice::hfe::_GLOBAL__N__ZN4dice3hfe4gameE::ConsoleClass271::isObjectActive */
