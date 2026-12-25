/* RECON: partial 33:6000 */ #line 1 "Game/GameLogic/ScoreSystem/ModuleScoreSystem.cpp"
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
namespace world {


namespace {
static std::list<ConsoleObject*> ScoreSystemList;
static SetConsoleClassDefaults ScoreManagerfullAccessSetConsoleClassDefaults("ScoreManager", 2, 0);
class ConsoleClass24 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass24()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "death";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:43246 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:27160 */ {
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
static ConsoleClass24 consoleObject24;
class ConsoleClass25 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass25()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "kill";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:66962 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:49772 */ {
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
static ConsoleClass25 consoleObject25;
class ConsoleClass26 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass26()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:13644 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:15020 */ {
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
static ConsoleClass26 consoleObject26;
class ConsoleClass28 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass28()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "inDirectKill";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:62856 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:36180 */ {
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
static ConsoleClass28 consoleObject28;
class ConsoleClass29 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass29()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "TK";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:19148 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:54488 */ {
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
static ConsoleClass29 consoleObject29;
class ConsoleClass31 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass31()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "soldierRevive";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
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
class ConsoleClass32 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass32()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "repair";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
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
static ConsoleClass32 consoleObject32;
class ConsoleClass34 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass34()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "flagCapture";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:28392 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:55778 */ {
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
static ConsoleClass34 consoleObject34;
class ConsoleClass35 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass35()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "flagReturn";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:16220 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:39241 */ {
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
static ConsoleClass35 consoleObject35;
class ConsoleClass37 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass37()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "objective";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:58175 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:12504 */ {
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
static ConsoleClass37 consoleObject37;
class ConsoleClass38 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass38()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "driverPassenger";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:44234 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:67654 */ {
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
static ConsoleClass38 consoleObject38;
class ConsoleClass39 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass39()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "teamDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:26952 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:27662 */ {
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
static ConsoleClass39 consoleObject39;
class ConsoleClass40 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass40()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "teamVehicleDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:41592 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:26949 */ {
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
static ConsoleClass40 consoleObject40;
class ConsoleClass45 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass45()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "healScoreLimit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:19684 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:66817 */ {
        if (index == 1)
        {
            static float arg;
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
    float m_returnValue;
};
static ConsoleClass45 consoleObject45;
class ConsoleClass46 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass46()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "repairScoreLimit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:14383 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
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
    float m_returnValue;
};
static ConsoleClass46 consoleObject46;
class ConsoleClass48 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass48()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "teamDamageLimit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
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
    float m_returnValue;
};
static ConsoleClass48 consoleObject48;
class ConsoleClass49 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass49()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "teamVehicleDamageLimit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        ScoreSystemList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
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
    float m_returnValue;
};
static ConsoleClass49 consoleObject49;
}
class ScoreSystemModule : public IModule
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

bool ScoreSystemModule::init()
/* RECON: unverified 33:34716 */ {
    mainConsoleObjects->registerConsoleObjects(ScoreSystemList);
    return true;
}
}
} }
/* RECON: missing 33:10476 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::setArgFromString */
/* RECON: missing 33:10494 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::executeObjectMethod */
/* RECON: missing 33:10695 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::executeObjectMethod */
/* RECON: missing 33:10729 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::isObjectActive */
/* RECON: missing 33:12136 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::getObjectRangeAsString */
/* RECON: missing 33:12904 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::getObjectRange */
/* RECON: missing 33:13230 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::isObjectActive */
/* RECON: missing 33:13439 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::checkObjectRange */
/* RECON: missing 33:14228 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::isObjectActive */
/* RECON: missing 33:15520 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::isObjectActive */
/* RECON: missing 33:17578 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::~ConsoleClass47 */
/* RECON: missing 33:18008 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::isObjectActive */
/* RECON: missing 33:18690 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::executeObjectMethod */
/* RECON: missing 33:21607 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::~ConsoleClass33 */
/* RECON: missing 33:22322 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::checkObjectRange */
/* RECON: missing 33:22603 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::getObjectRange */
/* RECON: missing 33:23636 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::getReturnValueAsString */
/* RECON: missing 33:25183 dice::hfe::world::ScoreSystemModule::queryInterface */
/* RECON: missing 33:25256 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::executeObjectMethod */
/* RECON: missing 33:25360 dice::hfe::world::ScoreSystemModule::release */
/* RECON: missing 33:26306 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::isObjectActive */
/* RECON: missing 33:26550 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::executeObjectMethod */
/* RECON: missing 33:26602 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::setArgFromString */
/* RECON: missing 33:27095 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::isObjectActive */
/* RECON: missing 33:28007 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::executeObjectMethod */
/* RECON: missing 33:28488 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::executeObjectMethod */
/* RECON: missing 33:28593 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass31::isObjectActive */
/* RECON: missing 33:28884 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::getObjectRangeAsString */
/* RECON: missing 33:29730 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::getObjectRangeAsString */
/* RECON: missing 33:29852 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::~ConsoleClass36 */
/* RECON: missing 33:32040 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::~ConsoleClass30 */
/* RECON: missing 33:32551 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::isObjectActive */
/* RECON: missing 33:34096 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::getReturnValueAsString */
/* RECON: missing 33:34182 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::~ConsoleClass47 */
/* RECON: missing 33:34311 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:34475 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass45::executeObjectMethod */
/* RECON: missing 33:35458 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::checkObjectRange */
/* RECON: missing 33:35832 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::getObjectRange */
/* RECON: missing 33:36487 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::executeObjectMethod */
/* RECON: missing 33:36637 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass37::executeObjectMethod */
/* RECON: missing 33:36677 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:37739 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::objectHasRange */
/* RECON: missing 33:38168 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::executeObjectMethod */
/* RECON: missing 33:38546 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass24::executeObjectMethod */
/* RECON: missing 33:39153 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::objectHasRange */
/* RECON: missing 33:39468 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::objectHasRange */
/* RECON: missing 33:40002 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::getReturnValueAsString */
/* RECON: missing 33:40011 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::getReturnValueAsString */
/* RECON: missing 33:40042 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::isObjectActive */
/* RECON: missing 33:41070 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::getObjectRangeAsString */
/* RECON: missing 33:42586 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::checkObjectRange */
/* RECON: missing 33:42748 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass40::isObjectActive */
/* RECON: missing 33:43396 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::isObjectActive */
/* RECON: missing 33:44463 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass32::isObjectActive */
/* RECON: missing 33:44814 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::~ConsoleClass33 */
/* RECON: missing 33:45909 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass48::executeObjectMethod */
/* RECON: missing 33:46618 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::getReturnValueAsString */
/* RECON: missing 33:47814 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::getObjectRangeAsString */
/* RECON: missing 33:48428 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::checkObjectRange */
/* RECON: missing 33:48815 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass46::executeObjectMethod */
/* RECON: missing 33:50499 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::getObjectRange */
/* RECON: missing 33:51164 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass38::executeObjectMethod */
/* RECON: missing 33:51402 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::objectHasRange */
/* RECON: missing 33:51838 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::executeObjectMethod */
/* RECON: missing 33:52739 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::setArgFromString */
/* RECON: missing 33:53314 dice::hfe::world::ScoreSystemModule::getRef */
/* RECON: missing 33:53372 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::setArgFromString */
/* RECON: missing 33:54665 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass39::isObjectActive */
/* RECON: missing 33:55515 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass26::executeObjectMethod */
/* RECON: missing 33:55729 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass33::objectHasRange */
/* RECON: missing 33:56284 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::executeObjectMethod */
/* RECON: missing 33:56391 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::isObjectActive */
/* RECON: missing 33:57369 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass28::isObjectActive */
/* RECON: missing 33:57975 dice::hfe::world::ScoreSystemModule::addRef */
/* RECON: missing 33:59243 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::isObjectActive */
/* RECON: missing 33:59382 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::executeObjectMethod */
/* RECON: missing 33:59473 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass47::getObjectRange */
/* RECON: missing 33:60096 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass49::isObjectActive */
/* RECON: missing 33:60870 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass36::~ConsoleClass36 */
/* RECON: missing 33:62432 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass25::isObjectActive */
/* RECON: missing 33:62491 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::executeObjectMethod */
/* RECON: missing 33:62536 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass27::setArgFromString */
/* RECON: missing 33:63625 dice::hfe::world::ScoreManager::create */
/* RECON: missing 33:64538 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::executeObjectMethod */
/* RECON: missing 33:65035 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass29::isObjectActive */
/* RECON: missing 33:65949 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::isObjectActive */
/* RECON: missing 33:66354 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass34::executeObjectMethod */
/* RECON: missing 33:66819 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass30::~ConsoleClass30 */
/* RECON: missing 33:68136 dice::hfe::world::_GLOBAL__N_Game_GameLogic_ScoreSystem_ModuleScoreSystem.cppTjQeLb::ConsoleClass35::isObjectActive */
