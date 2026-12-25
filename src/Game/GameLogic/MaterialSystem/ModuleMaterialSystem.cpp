/* RECON: partial 33:6053 */ #line 1 "Game/GameLogic/MaterialSystem/ModuleMaterialSystem.cpp"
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
static std::list<ConsoleObject*> BFMaterialManagerList;
static SetConsoleClassDefaults MaterialfullAccessSetConsoleClassDefaults("Material", 2, 0);
class ConsoleClass28 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass28()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "type";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass28 consoleObject28;
class ConsoleClass32 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass32()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "friction";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass32 consoleObject32;
class ConsoleClass33 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass33()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "elasticity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass33 consoleObject33;
class ConsoleClass34 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass34()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "resistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass34 consoleObject34;
class ConsoleClass35 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass35()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "projectileCollisionHardness";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass35 consoleObject35;
class ConsoleClass36 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass36()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damageLoss";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass36 consoleObject36;
class ConsoleClass37 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass37()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minDamageLoss";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass37 consoleObject37;
class ConsoleClass38 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass38()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxDamageLoss";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass38 consoleObject38;
class ConsoleClass39 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass39()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "penetrationDeviation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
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
static ConsoleClass39 consoleObject39;
class ConsoleClass40 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass40()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "overrideNeverPenetrate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
        m_argTypes[0] = "bool";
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
static ConsoleClass40 consoleObject40;
class ConsoleClass41 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass41()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasWaterPhysics";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
        m_argTypes[0] = "bool";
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
static ConsoleClass41 consoleObject41;
class ConsoleClass42 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass42()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isBarbwire";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
        m_argTypes[0] = "bool";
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
static ConsoleClass42 consoleObject42;
class ConsoleClass44 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass44()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isSeeThrough";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
        m_argTypes[0] = "bool";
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
static ConsoleClass44 consoleObject44;
static SetConsoleClassDefaults MaterialManagerfullAccessSetConsoleClassDefaults("MaterialManager", 2, 0);
class ConsoleClass55 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass55()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damageMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        BFMaterialManagerList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:26233 */ {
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
static ConsoleClass55 consoleObject55;
}
class BFMaterialSystemModule : public IModule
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

bool BFMaterialSystemModule::init()
/* RECON: unverified 33:15096 */ {
    mainConsoleObjects->registerConsoleObjects(BFMaterialManagerList);
    return true;
}
}
} }
/* RECON: missing 33:10735 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::getObjectRangeAsString */
/* RECON: missing 33:10866 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::~ConsoleClass26 */
/* RECON: missing 33:11041 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::getObjectRangeAsString */
/* RECON: missing 33:11268 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::executeObjectMethod */
/* RECON: missing 33:11546 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::executeObjectMethod */
/* RECON: missing 33:11990 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::getObjectRangeAsString */
/* RECON: missing 33:12803 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::~ConsoleClass51 */
/* RECON: missing 33:13201 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::getObjectRange */
/* RECON: missing 33:14942 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::checkObjectRange */
/* RECON: missing 33:15095 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::getObjectRangeAsString */
/* RECON: missing 33:15609 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::~ConsoleClass59 */
/* RECON: missing 33:15626 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::executeObjectMethod */
/* RECON: missing 33:16182 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::getObjectRange */
/* RECON: missing 33:16501 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::getObjectRangeAsString */
/* RECON: missing 33:17665 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::objectHasRange */
/* RECON: missing 33:17837 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:18798 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::isObjectActive */
/* RECON: missing 33:18935 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::getObjectRange */
/* RECON: missing 33:19257 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::isObjectActive */
/* RECON: missing 33:19264 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::executeObjectMethod */
/* RECON: missing 33:19346 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::getObjectRangeAsString */
/* RECON: missing 33:19654 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::executeObjectMethod */
/* RECON: missing 33:20629 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::setArgFromString */
/* RECON: missing 33:21675 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::~ConsoleClass61 */
/* RECON: missing 33:22717 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::getObjectRange */
/* RECON: missing 33:23536 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::executeObjectMethod */
/* RECON: missing 33:23597 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::objectHasRange */
/* RECON: missing 33:23792 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::getObjectRange */
/* RECON: missing 33:24206 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::~ConsoleClass51 */
/* RECON: missing 33:24998 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass34::isObjectActive */
/* RECON: missing 33:30023 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::checkObjectRange */
/* RECON: missing 33:30660 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::setArgFromString */
/* RECON: missing 33:31088 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::getObjectRangeAsString */
/* RECON: missing 33:31123 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::executeObjectMethod */
/* RECON: missing 33:31332 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::getObjectRange */
/* RECON: missing 33:31448 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass55::isObjectActive */
/* RECON: missing 33:31586 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::checkObjectRange */
/* RECON: missing 33:32121 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::~ConsoleClass50 */
/* RECON: missing 33:32187 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:32841 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::setArgFromString */
/* RECON: missing 33:33442 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::isObjectActive */
/* RECON: missing 33:33717 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::checkObjectRange */
/* RECON: missing 33:33764 dice::hfe::world::MaterialManager::create */
/* RECON: missing 33:35148 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::~ConsoleClass53 */
/* RECON: missing 33:35381 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::objectHasRange */
/* RECON: missing 33:35582 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass44::executeObjectMethod */
/* RECON: missing 33:36342 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::setArgFromString */
/* RECON: missing 33:36732 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::setArgFromString */
/* RECON: missing 33:36977 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::executeObjectMethod */
/* RECON: missing 33:37287 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::~ConsoleClass50 */
/* RECON: missing 33:38542 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::isObjectActive */
/* RECON: missing 33:40119 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::getObjectRange */
/* RECON: missing 33:40276 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::~ConsoleClass43 */
/* RECON: missing 33:40619 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::setArgFromString */
/* RECON: missing 33:40859 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::getReturnValueAsString */
/* RECON: missing 33:41938 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::objectHasRange */
/* RECON: missing 33:42256 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::getObjectRangeAsString */
/* RECON: missing 33:43118 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::executeObjectMethod */
/* RECON: missing 33:43311 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::isObjectActive */
/* RECON: missing 33:43602 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::objectHasRange */
/* RECON: missing 33:43986 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::executeObjectMethod */
/* RECON: missing 33:44385 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:44489 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::getReturnValueAsString */
/* RECON: missing 33:44915 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::objectHasRange */
/* RECON: missing 33:45755 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::~ConsoleClass61 */
/* RECON: missing 33:46446 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::executeObjectMethod */
/* RECON: missing 33:46505 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::executeObjectMethod */
/* RECON: missing 33:46593 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass33::isObjectActive */
/* RECON: missing 33:46751 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::checkObjectRange */
/* RECON: missing 33:47042 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::getObjectRange */
/* RECON: missing 33:47230 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::isObjectActive */
/* RECON: missing 33:48191 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::isObjectActive */
/* RECON: missing 33:49165 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass42::isObjectActive */
/* RECON: missing 33:49250 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::checkObjectRange */
/* RECON: missing 33:51386 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::objectHasRange */
/* RECON: missing 33:51509 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::getReturnValueAsString */
/* RECON: missing 33:52814 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::getReturnValueAsString */
/* RECON: missing 33:53685 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass37::isObjectActive */
/* RECON: missing 33:53728 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::isObjectActive */
/* RECON: missing 33:54131 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::~ConsoleClass59 */
/* RECON: missing 33:54403 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::isObjectActive */
/* RECON: missing 33:54452 dice::hfe::world::BFMaterialSystemModule::getRef */
/* RECON: missing 33:54494 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::checkObjectRange */
/* RECON: missing 33:54679 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::getObjectRangeAsString */
/* RECON: missing 33:54985 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass51::executeObjectMethod */
/* RECON: missing 33:55464 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::isObjectActive */
/* RECON: missing 33:55470 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::executeObjectMethod */
/* RECON: missing 33:55614 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::getReturnValueAsString */
/* RECON: missing 33:55971 dice::hfe::world::BFMaterialSystemModule::release */
/* RECON: missing 33:56052 dice::hfe::world::BFMaterialSystemModule::addRef */
/* RECON: missing 33:56132 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::checkObjectRange */
/* RECON: missing 33:56560 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::setArgFromString */
/* RECON: missing 33:58075 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::setArgFromString */
/* RECON: missing 33:58785 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::executeObjectMethod */
/* RECON: missing 33:58882 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::executeObjectMethod */
/* RECON: missing 33:58954 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::getReturnValueAsString */
/* RECON: missing 33:59602 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::~ConsoleClass27 */
/* RECON: missing 33:59617 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass27::objectHasRange */
/* RECON: missing 33:60160 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass32::isObjectActive */
/* RECON: missing 33:60682 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::setArgFromString */
/* RECON: missing 33:61458 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::~ConsoleClass53 */
/* RECON: missing 33:61562 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass40::isObjectActive */
/* RECON: missing 33:61610 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass36::executeObjectMethod */
/* RECON: missing 33:61736 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::getReturnValueAsString */
/* RECON: missing 33:61758 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::isObjectActive */
/* RECON: missing 33:61947 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::executeObjectMethod */
/* RECON: missing 33:62351 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::isObjectActive */
/* RECON: missing 33:62390 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::getObjectRange */
/* RECON: missing 33:62607 dice::hfe::world::BFMaterialSystemModule::queryInterface */
/* RECON: missing 33:62715 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass35::isObjectActive */
/* RECON: missing 33:63373 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass41::isObjectActive */
/* RECON: missing 33:63444 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass38::executeObjectMethod */
/* RECON: missing 33:63839 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass26::~ConsoleClass26 */
/* RECON: missing 33:64436 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::objectHasRange */
/* RECON: missing 33:64469 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass28::executeObjectMethod */
/* RECON: missing 33:65472 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass59::executeObjectMethod */
/* RECON: missing 33:65785 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass53::isObjectActive */
/* RECON: missing 33:66187 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass61::getReturnValueAsString */
/* RECON: missing 33:66350 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::executeObjectMethod */
/* RECON: missing 33:67079 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass60::getReturnValueAsString */
/* RECON: missing 33:67143 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass50::checkObjectRange */
/* RECON: missing 33:67409 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass39::isObjectActive */
/* RECON: missing 33:67702 dice::hfe::world::_GLOBAL__N_Game_GameLogic_MaterialSystem_ModuleMaterialSystem.cpp4nw3ua::ConsoleClass43::~ConsoleClass43 */
