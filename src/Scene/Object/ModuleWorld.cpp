/* RECON: partial 33:9364 */ #line 1 "Scene/Object/ModuleWorld.cpp"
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

class ObjectManager;
ObjectManager* objectManager;
namespace {
static std::list<ConsoleObject*> myList;
static SetConsoleClassDefaults WindManagerfullAccessSetConsoleClassDefaults("WindManager", 2, 0);
class ConsoleClass224 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass224()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "globalWindSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:33043 */ {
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
static ConsoleClass224 consoleObject224;
static SetConsoleClassDefaults ObjectManagerfullAccessSetConsoleClassDefaults("ObjectManager", 2, 0);
class ConsoleClass229 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass229()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "drawStats";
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
    /* RECON: different 33:10796 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:54315 */ {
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
static ConsoleClass229 consoleObject229;
static SetConsoleClassDefaults ObjectfullAccessSetConsoleClassDefaults("Object", 2, 0);
class ConsoleClass235 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass235()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "attenuationRange1";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:18889 */ {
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
static ConsoleClass235 consoleObject235;
class ConsoleClass236 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass236()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "attenuationRange2";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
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
static ConsoleClass236 consoleObject236;
class ConsoleClass238 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass238()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "HDRIntensity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:13993 */ {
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
static ConsoleClass238 consoleObject238;
class ConsoleClass239 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass239()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "coneAngle1";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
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
static ConsoleClass239 consoleObject239;
class ConsoleClass240 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass240()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "coneAngle2";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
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
static ConsoleClass240 consoleObject240;
class ConsoleClass241 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass241()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fov";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        myList.push_back(this);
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
static ConsoleClass241 consoleObject241;
class ConsoleClass249 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass249()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isOvergrowth";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:63007 */ {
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
static ConsoleClass249 consoleObject249;
class ConsoleClass250 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass250()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "notInAI";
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
static ConsoleClass250 consoleObject250;
class ConsoleClass253 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass253()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "disableChildren";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:36292 */ {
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
static ConsoleClass253 consoleObject253;
class ConsoleClass257 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass257()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "group";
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
    /* RECON: different 33:17304 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:52956 */ {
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
static ConsoleClass257 consoleObject257;
class ConsoleClass266 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass266()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isVisible";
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
    /* RECON: different 33:55945 */ {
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
static ConsoleClass266 consoleObject266;
class ConsoleClass270 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass270()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasUpdate";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:13115 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:18450 */ {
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
static ConsoleClass270 consoleObject270;
class ConsoleClass271 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass271()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasCollision";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:28754 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:46232 */ {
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
static ConsoleClass271 consoleObject271;
class ConsoleClass272 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass272()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isInGrid";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:35672 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:51480 */ {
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
static ConsoleClass272 consoleObject272;
class ConsoleClass273 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass273()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isSaveable";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:20938 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:57936 */ {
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
static ConsoleClass273 consoleObject273;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCFlagsSetConsoleClassDefaults("ObjectTemplate", 2, 11);
class ConsoleClass359 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass359()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "saveInSeparateFile";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:62155 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:42409 */ {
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
static ConsoleClass359 consoleObject359;
class ConsoleClass360 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass360()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "createNotInGrid";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:15708 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:48204 */ {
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
static ConsoleClass360 consoleObject360;
class ConsoleClass361 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass361()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "createInvisible";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:60268 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:67691 */ {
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
static ConsoleClass361 consoleObject361;
class ConsoleClass362 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass362()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "createVisibleInEditor";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:36563 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:33137 */ {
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
static ConsoleClass362 consoleObject362;
class ConsoleClass363 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass363()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isNotSaveable";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:29369 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:48213 */ {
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
static ConsoleClass363 consoleObject363;
class ConsoleClass364 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass364()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "templateHasBeenUsed";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:67162 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:52637 */ {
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
static ConsoleClass364 consoleObject364;
class ConsoleClass365 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass365()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "createdInEditor";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:16537 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:29941 */ {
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
static ConsoleClass365 consoleObject365;
class ConsoleClass366 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass366()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isDestructable";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:68322 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:24516 */ {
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
static ConsoleClass366 consoleObject366;
class ConsoleClass367 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass367()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "castsDynamicShadow";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:24160 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:20089 */ {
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
static ConsoleClass367 consoleObject367;
class ConsoleClass368 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass368()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasRelativeOffset";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:16937 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:17033 */ {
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
static ConsoleClass368 consoleObject368;
class ConsoleClass371 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass371()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "preCacheObject";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:20219 */ {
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
static ConsoleClass371 consoleObject371;
static SetConsoleClassDefaults PlayerfullAccessSetConsoleClassDefaults("Player", 2, 0);
class ConsoleClass440 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass440()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isAi";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:63726 */ {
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
static ConsoleClass440 consoleObject440;
class ConsoleClass441 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass441()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isNetwork";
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

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:44672 */ {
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
static ConsoleClass441 consoleObject441;
}
class Module : public IModule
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

bool Module::close()
/* RECON: unverified 33:62820 */ {
    mainConsoleObjects->unregisterConsoleObjects(myList);
    return true;
}
}
} }
