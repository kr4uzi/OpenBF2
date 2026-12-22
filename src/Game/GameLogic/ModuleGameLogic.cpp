/* RECON: partial 33:5718 */ #line 1 "Game/GameLogic/ModuleGameLogic.cpp"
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

class IGameLogic;
IGameLogic* gameLogic;
namespace {
static std::list<ConsoleObject*> myList;
static SetConsoleClassDefaults GameLogicfullAccessSetConsoleClassDefaults("GameLogic", 2, 0);
class ConsoleClass142 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass142()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maximumLevelViewDistance";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:36818 */ { return gameLogic != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:46558 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:48181 */ {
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
static ConsoleClass142 consoleObject142;
class ConsoleClass143 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass143()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "extraUAVVehicleFlightHeight";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:32216 */ { return gameLogic != 0; }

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
    /* RECON: unverified 33:47410 */ {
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
static ConsoleClass143 consoleObject143;
class ConsoleClass156 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass156()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "enableVoHelp";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:42369 */ { return gameLogic != 0; }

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
    /* RECON: unverified 33:17249 */ {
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
static ConsoleClass156 consoleObject156;
class ConsoleClass157 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass157()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supplyDropHeight";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:19711 */ { return gameLogic != 0; }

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
    /* RECON: unverified 33:26415 */ {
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
static ConsoleClass157 consoleObject157;
class ConsoleClass158 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass158()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supplyDropNumSecsToLive";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:64534 */ { return gameLogic != 0; }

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
    /* RECON: unverified 33:14574 */ {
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
static ConsoleClass158 consoleObject158;
class ConsoleClass159 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass159()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleDropHeight";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:40770 */ { return gameLogic != 0; }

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
    /* RECON: unverified 33:47529 */ {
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
static ConsoleClass159 consoleObject159;
class ConsoleClass160 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass160()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hitIndicationThreshold";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:43904 */ { return gameLogic != 0; }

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
    /* RECON: unverified 33:24836 */ {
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
static ConsoleClass160 consoleObject160;
class ConsoleClass161 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass161()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "feslEnvironment";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:59724 */ { return gameLogic != 0; }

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
    /* RECON: unverified 33:23604 */ {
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
static ConsoleClass161 consoleObject161;
class ConsoleClass191 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass191()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "setAirMouseSensitivity";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:60903 */ { return gameLogic != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:34811 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:49798 */ {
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
static ConsoleClass191 consoleObject191;
class ConsoleClass196 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass196()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "outputPlayerStats";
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
    /* RECON: different 33:27944 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:13189 */ {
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
static ConsoleClass196 consoleObject196;
class ConsoleClass197 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass197()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "spawnPlayers";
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
    /* RECON: different 33:67330 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:57549 */ {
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
static ConsoleClass197 consoleObject197;
class ConsoleClass198 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass198()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "spawnAtCameraPosition";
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
    /* RECON: different 33:41849 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:18156 */ {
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
static ConsoleClass198 consoleObject198;
class ConsoleClass211 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass211()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "defaultTimeToNextAIWave";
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
    virtual bool isObjectActive() const /* RECON: unverified 33:23864 */ { return gameLogic != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:57473 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:58794 */ {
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
static ConsoleClass211 consoleObject211;
class ConsoleClass212 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass212()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeToNextAIWave";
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
    /* RECON: different 33:28062 */ {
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
static ConsoleClass212 consoleObject212;
class ConsoleClass217 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass217()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damageForBeingOutSideWorld";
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
    /* RECON: different 33:50984 */ {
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
static ConsoleClass217 consoleObject217;
class ConsoleClass218 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass218()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeAllowedOutSideWorld";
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
    /* RECON: different 33:24149 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:67830 */ {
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
static ConsoleClass218 consoleObject218;
class ConsoleClass220 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass220()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "roundNr";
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
    /* RECON: different 33:13139 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:17026 */ {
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
static ConsoleClass220 consoleObject220;
class ConsoleClass221 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass221()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "spawnObjectSpeed";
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
    /* RECON: different 33:47441 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:24289 */ {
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
static ConsoleClass221 consoleObject221;
static SetConsoleClassDefaults PlayerfullAccessSetConsoleClassDefaults("Player", 2, 0);
class ConsoleClass255 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass255()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isAlive";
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
    /* RECON: different 33:63035 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:56561 */ {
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
static ConsoleClass255 consoleObject255;
class ConsoleClass256 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass256()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "team";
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
    /* RECON: unverified 33:66450 */ {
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
static ConsoleClass256 consoleObject256;
class ConsoleClass257 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass257()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "spawnGroup";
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
    /* RECON: different 33:49770 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:28496 */ {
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
class ConsoleClass258 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass258()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "kit";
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
    /* RECON: different 33:36472 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:15813 */ {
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
static ConsoleClass258 consoleObject258;
static SetConsoleClassDefaults LocalPlayerfullAccessSetConsoleClassDefaults("LocalPlayer", 2, 0);
class ConsoleClass267 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass267()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "firstCommanderSelectDelay";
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
    /* RECON: different 33:44021 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:30113 */ {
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
static ConsoleClass267 consoleObject267;
class ConsoleClass268 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass268()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "commanderSelectDelay";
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
    /* RECON: unverified 33:12491 */ {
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
static ConsoleClass268 consoleObject268;
static SetConsoleClassDefaults CombatAreafullAccessSetConsoleClassDefaults("CombatArea", 2, 0);
class ConsoleClass304 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass304()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "layer";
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
    /* RECON: different 33:50128 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:38991 */ {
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
static ConsoleClass304 consoleObject304;
class ConsoleClass305 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass305()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "team";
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
    /* RECON: different 33:36251 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:41219 */ {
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
static ConsoleClass305 consoleObject305;
class ConsoleClass308 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass308()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "inverted";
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
    /* RECON: different 33:28271 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:46244 */ {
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
static ConsoleClass308 consoleObject308;
class ConsoleClass309 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass309()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicles";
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
    /* RECON: different 33:64849 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:42670 */ {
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
static ConsoleClass309 consoleObject309;
class ConsoleClass310 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass310()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "usedByPathFinding";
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
    /* RECON: different 33:34164 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:68270 */ {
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
static ConsoleClass310 consoleObject310;
static SetConsoleClassDefaults CombatAreaManagerfullAccessSetConsoleClassDefaults("CombatAreaManager", 2, 0);
class ConsoleClass317 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass317()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damage";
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
    /* RECON: different 33:11322 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:60478 */ {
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
static ConsoleClass317 consoleObject317;
class ConsoleClass318 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass318()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeAllowedOutside";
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
    /* RECON: different 33:28982 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: unverified 33:24482 */ {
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
static ConsoleClass318 consoleObject318;
static SetConsoleClassDefaults adminendUserAccessSetConsoleClassDefaults("admin", 1, 0);
class ConsoleClass324 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass324()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "nextLevel";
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
    /* RECON: different 33:37055 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:45330 */ {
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
static ConsoleClass324 consoleObject324;
}
class ModuleGameLogic : public IModule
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

bool ModuleGameLogic::close()
/* RECON: unverified 33:42013 */ {
    mainConsoleObjects->unregisterConsoleObjects(myList);
    return true;
}
} }
/* RECON: missing 33:10408 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::~ConsoleClass360 */
/* RECON: missing 33:10486 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::~ConsoleClass335 */
/* RECON: missing 33:10515 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::getObjectRange */
/* RECON: missing 33:10562 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::checkObjectRange */
/* RECON: missing 33:10774 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::getObjectRange */
/* RECON: missing 33:10875 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::setArgFromString */
/* RECON: missing 33:10961 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::isObjectActive */
/* RECON: missing 33:10999 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::executeObjectMethod */
/* RECON: missing 33:11131 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::~ConsoleClass315 */
/* RECON: missing 33:11181 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::executeObjectMethod */
/* RECON: missing 33:11185 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass143::executeObjectMethod */
/* RECON: missing 33:11215 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::isObjectActive */
/* RECON: missing 33:11321 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::getObjectRange */
/* RECON: missing 33:11416 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::~ConsoleClass137 */
/* RECON: missing 33:11571 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::getReturnValueAsString */
/* RECON: missing 33:11600 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::getObjectRange */
/* RECON: missing 33:11638 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::getObjectRangeAsString */
/* RECON: missing 33:11693 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::~ConsoleClass195 */
/* RECON: missing 33:11730 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass304::executeObjectMethod */
/* RECON: missing 33:11870 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::executeObjectMethod */
/* RECON: missing 33:11904 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::getObjectRange */
/* RECON: missing 33:12046 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::isObjectActive */
/* RECON: missing 33:12133 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::~ConsoleClass350 */
/* RECON: missing 33:12259 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::~ConsoleClass204 */
/* RECON: missing 33:12497 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::getObjectRange */
/* RECON: missing 33:12542 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::getReturnValueAsString */
/* RECON: missing 33:12683 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::isObjectActive */
/* RECON: missing 33:12755 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::~ConsoleClass334 */
/* RECON: missing 33:12759 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::objectHasRange */
/* RECON: missing 33:12764 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::setArgFromString */
/* RECON: missing 33:12808 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::objectHasRange */
/* RECON: missing 33:12854 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass324::isObjectActive */
/* RECON: missing 33:12934 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::setArgFromString */
/* RECON: missing 33:12984 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::setArgFromString */
/* RECON: missing 33:13001 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::objectHasRange */
/* RECON: missing 33:13016 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::getReturnValueAsString */
/* RECON: missing 33:13098 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::executeObjectMethod */
/* RECON: missing 33:13142 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::isObjectActive */
/* RECON: missing 33:13185 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::isObjectActive */
/* RECON: missing 33:13246 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::setArgFromString */
/* RECON: missing 33:13329 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::objectHasRange */
/* RECON: missing 33:13373 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::getObjectRangeAsString */
/* RECON: missing 33:13440 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::isObjectActive */
/* RECON: missing 33:13512 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::getObjectRange */
/* RECON: missing 33:13525 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::executeObjectMethod */
/* RECON: missing 33:13590 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::~ConsoleClass202 */
/* RECON: missing 33:13664 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::getObjectRangeAsString */
/* RECON: missing 33:13670 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::objectHasRange */
/* RECON: missing 33:13742 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass158::executeObjectMethod */
/* RECON: missing 33:13754 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::getObjectRangeAsString */
/* RECON: missing 33:13949 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::checkObjectRange */
/* RECON: missing 33:14097 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass196::isObjectActive */
/* RECON: missing 33:14143 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::~ConsoleClass162 */
/* RECON: missing 33:14184 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::executeObjectMethod */
/* RECON: missing 33:14230 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::getObjectRange */
/* RECON: missing 33:14259 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::objectHasRange */
/* RECON: missing 33:14464 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::executeObjectMethod */
/* RECON: missing 33:14483 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::setArgFromString */
/* RECON: missing 33:14501 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::executeObjectMethod */
/* RECON: missing 33:14526 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::getReturnValueAsString */
/* RECON: missing 33:14535 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass267::executeObjectMethod */
/* RECON: missing 33:14647 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::setArgFromString */
/* RECON: missing 33:14655 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::objectHasRange */
/* RECON: missing 33:14812 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::getReturnValueAsString */
/* RECON: missing 33:14929 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::~ConsoleClass199 */
/* RECON: missing 33:14947 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass256::isObjectActive */
/* RECON: missing 33:14964 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::~ConsoleClass179 */
/* RECON: missing 33:15063 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::getObjectRange */
/* RECON: missing 33:15082 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::executeObjectMethod */
/* RECON: missing 33:15228 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::isObjectActive */
/* RECON: missing 33:15337 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::getReturnValueAsString */
/* RECON: missing 33:15409 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::~ConsoleClass354 */
/* RECON: missing 33:15493 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::~ConsoleClass207 */
/* RECON: missing 33:15510 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::~ConsoleClass147 */
/* RECON: missing 33:15640 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::getObjectRangeAsString */
/* RECON: missing 33:15724 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::getObjectRangeAsString */
/* RECON: missing 33:15900 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::getReturnValueAsString */
/* RECON: missing 33:15923 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::objectHasRange */
/* RECON: missing 33:15931 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::objectHasRange */
/* RECON: missing 33:15978 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::isObjectActive */
/* RECON: missing 33:15999 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass317::isObjectActive */
/* RECON: missing 33:16024 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::getObjectRangeAsString */
/* RECON: missing 33:16116 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::objectHasRange */
/* RECON: missing 33:16138 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::~ConsoleClass181 */
/* RECON: missing 33:16273 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::getObjectRangeAsString */
/* RECON: missing 33:16278 dice::hfe::ModuleGameLogic::release */
/* RECON: missing 33:16285 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::getObjectRangeAsString */
/* RECON: missing 33:16430 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::~ConsoleClass322 */
/* RECON: missing 33:16632 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass268::isObjectActive */
/* RECON: missing 33:16667 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::checkObjectRange */
/* RECON: missing 33:16755 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::executeObjectMethod */
/* RECON: missing 33:16756 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass160::executeObjectMethod */
/* RECON: missing 33:16768 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::isObjectActive */
/* RECON: missing 33:16796 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::executeObjectMethod */
/* RECON: missing 33:16807 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::checkObjectRange */
/* RECON: missing 33:16940 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::isObjectActive */
/* RECON: missing 33:16949 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::getObjectRange */
/* RECON: missing 33:17083 dice::hfe::SquadManager::create */
/* RECON: missing 33:17187 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::executeObjectMethod */
/* RECON: missing 33:17212 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::getReturnValueAsString */
/* RECON: missing 33:17297 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::getReturnValueAsString */
/* RECON: missing 33:17351 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::isObjectActive */
/* RECON: missing 33:17509 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::checkObjectRange */
/* RECON: missing 33:17532 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::getReturnValueAsString */
/* RECON: missing 33:17573 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::getObjectRange */
/* RECON: missing 33:17607 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::executeObjectMethod */
/* RECON: missing 33:17881 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::objectHasRange */
/* RECON: missing 33:17939 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::objectHasRange */
/* RECON: missing 33:17977 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::getObjectRange */
/* RECON: missing 33:17986 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::getObjectRangeAsString */
/* RECON: missing 33:18054 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::objectHasRange */
/* RECON: missing 33:18090 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::isObjectActive */
/* RECON: missing 33:18182 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::getObjectRange */
/* RECON: missing 33:18226 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::isObjectActive */
/* RECON: missing 33:18423 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::setArgFromString */
/* RECON: missing 33:18451 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass308::executeObjectMethod */
/* RECON: missing 33:18463 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::getReturnValueAsString */
/* RECON: missing 33:18511 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::getReturnValueAsString */
/* RECON: missing 33:18675 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::executeObjectMethod */
/* RECON: missing 33:18719 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::~ConsoleClass297 */
/* RECON: missing 33:18789 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::isObjectActive */
/* RECON: missing 33:18793 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::isObjectActive */
/* RECON: missing 33:18864 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::setArgFromString */
/* RECON: missing 33:18888 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::checkObjectRange */
/* RECON: missing 33:19013 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::getObjectRange */
/* RECON: missing 33:19079 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::getObjectRangeAsString */
/* RECON: missing 33:19102 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::checkObjectRange */
/* RECON: missing 33:19160 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::isObjectActive */
/* RECON: missing 33:19162 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::getObjectRange */
/* RECON: missing 33:19178 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::getReturnValueAsString */
/* RECON: missing 33:19269 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::~ConsoleClass165 */
/* RECON: missing 33:19422 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::~ConsoleClass261 */
/* RECON: missing 33:19575 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::executeObjectMethod */
/* RECON: missing 33:19600 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::checkObjectRange */
/* RECON: missing 33:19656 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass198::isObjectActive */
/* RECON: missing 33:19661 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::getReturnValueAsString */
/* RECON: missing 33:19663 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass221::isObjectActive */
/* RECON: missing 33:19682 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::isObjectActive */
/* RECON: missing 33:19705 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::~ConsoleClass351 */
/* RECON: missing 33:19752 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::isObjectActive */
/* RECON: missing 33:19983 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::getObjectRange */
/* RECON: missing 33:20002 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::setArgFromString */
/* RECON: missing 33:20026 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::objectHasRange */
/* RECON: missing 33:20114 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::~ConsoleClass169 */
/* RECON: missing 33:20116 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::~ConsoleClass144 */
/* RECON: missing 33:20127 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::~ConsoleClass259 */
/* RECON: missing 33:20140 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::~ConsoleClass203 */
/* RECON: missing 33:20155 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::~ConsoleClass294 */
/* RECON: missing 33:20234 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::setArgFromString */
/* RECON: missing 33:20328 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::getObjectRangeAsString */
/* RECON: missing 33:20384 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::executeObjectMethod */
/* RECON: missing 33:20407 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::executeObjectMethod */
/* RECON: missing 33:20520 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::setArgFromString */
/* RECON: missing 33:20588 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::getReturnValueAsString */
/* RECON: missing 33:20656 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass198::executeObjectMethod */
/* RECON: missing 33:20946 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::objectHasRange */
/* RECON: missing 33:20958 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::setArgFromString */
/* RECON: missing 33:20998 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass310::executeObjectMethod */
/* RECON: missing 33:21045 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::getObjectRangeAsString */
/* RECON: missing 33:21173 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::executeObjectMethod */
/* RECON: missing 33:21234 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::setArgFromString */
/* RECON: missing 33:21242 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::isObjectActive */
/* RECON: missing 33:21277 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::checkObjectRange */
/* RECON: missing 33:21389 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::getReturnValueAsString */
/* RECON: missing 33:21409 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::setArgFromString */
/* RECON: missing 33:21618 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::getReturnValueAsString */
/* RECON: missing 33:21674 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::getObjectRange */
/* RECON: missing 33:21681 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::getObjectRangeAsString */
/* RECON: missing 33:21770 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::checkObjectRange */
/* RECON: missing 33:21854 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::executeObjectMethod */
/* RECON: missing 33:21875 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::~ConsoleClass337 */
/* RECON: missing 33:21932 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::~ConsoleClass215 */
/* RECON: missing 33:22077 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::~ConsoleClass190 */
/* RECON: missing 33:22208 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::getObjectRangeAsString */
/* RECON: missing 33:22317 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::setArgFromString */
/* RECON: missing 33:22331 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::~ConsoleClass162 */
/* RECON: missing 33:22346 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::executeObjectMethod */
/* RECON: missing 33:22358 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::executeObjectMethod */
/* RECON: missing 33:22372 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::checkObjectRange */
/* RECON: missing 33:22495 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::objectHasRange */
/* RECON: missing 33:22518 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::executeObjectMethod */
/* RECON: missing 33:22619 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::~ConsoleClass171 */
/* RECON: missing 33:22627 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::~ConsoleClass294 */
/* RECON: missing 33:22670 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::~ConsoleClass259 */
/* RECON: missing 33:22684 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::executeObjectMethod */
/* RECON: missing 33:22773 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::~ConsoleClass349 */
/* RECON: missing 33:22778 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::~ConsoleClass152 */
/* RECON: missing 33:22787 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::~ConsoleClass306 */
/* RECON: missing 33:22844 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::executeObjectMethod */
/* RECON: missing 33:22885 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::getObjectRangeAsString */
/* RECON: missing 33:23226 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::getObjectRangeAsString */
/* RECON: missing 33:23257 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::objectHasRange */
/* RECON: missing 33:23284 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::getObjectRangeAsString */
/* RECON: missing 33:23354 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::setArgFromString */
/* RECON: missing 33:23367 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass309::executeObjectMethod */
/* RECON: missing 33:23389 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::getObjectRange */
/* RECON: missing 33:23397 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::~ConsoleClass209 */
/* RECON: missing 33:23467 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::checkObjectRange */
/* RECON: missing 33:23468 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::~ConsoleClass224 */
/* RECON: missing 33:23487 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::objectHasRange */
/* RECON: missing 33:23502 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass159::executeObjectMethod */
/* RECON: missing 33:23702 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::~ConsoleClass202 */
/* RECON: missing 33:23732 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::getObjectRange */
/* RECON: missing 33:23847 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::setArgFromString */
/* RECON: missing 33:23930 dice::hfe::ClientGameLogic::create */
/* RECON: missing 33:23932 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::setArgFromString */
/* RECON: missing 33:23951 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::getObjectRange */
/* RECON: missing 33:23976 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::~ConsoleClass206 */
/* RECON: missing 33:24049 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::checkObjectRange */
/* RECON: missing 33:24180 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::isObjectActive */
/* RECON: missing 33:24207 dice::hfe::ModuleGameLogic::addRef */
/* RECON: missing 33:24314 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::getObjectRangeAsString */
/* RECON: missing 33:24346 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::getReturnValueAsString */
/* RECON: missing 33:24395 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::checkObjectRange */
/* RECON: missing 33:24410 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::~ConsoleClass144 */
/* RECON: missing 33:24444 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::objectHasRange */
/* RECON: missing 33:24547 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::objectHasRange */
/* RECON: missing 33:24704 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::getObjectRange */
/* RECON: missing 33:24723 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass305::executeObjectMethod */
/* RECON: missing 33:24754 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::checkObjectRange */
/* RECON: missing 33:24831 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::checkObjectRange */
/* RECON: missing 33:24852 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::getObjectRange */
/* RECON: missing 33:24861 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::isObjectActive */
/* RECON: missing 33:24912 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass305::isObjectActive */
/* RECON: missing 33:24957 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::getReturnValueAsString */
/* RECON: missing 33:25063 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::objectHasRange */
/* RECON: missing 33:25198 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::~ConsoleClass164 */
/* RECON: missing 33:25240 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::isObjectActive */
/* RECON: missing 33:25290 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::getReturnValueAsString */
/* RECON: missing 33:25300 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::checkObjectRange */
/* RECON: missing 33:25351 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::executeObjectMethod */
/* RECON: missing 33:25377 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::getObjectRange */
/* RECON: missing 33:25445 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::getReturnValueAsString */
/* RECON: missing 33:25457 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::checkObjectRange */
/* RECON: missing 33:25472 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::getObjectRangeAsString */
/* RECON: missing 33:25529 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::getObjectRangeAsString */
/* RECON: missing 33:25549 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::~ConsoleClass216 */
/* RECON: missing 33:25592 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::~ConsoleClass182 */
/* RECON: missing 33:25696 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::checkObjectRange */
/* RECON: missing 33:25752 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::objectHasRange */
/* RECON: missing 33:25826 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::getObjectRange */
/* RECON: missing 33:25870 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::~ConsoleClass336 */
/* RECON: missing 33:25892 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::getObjectRange */
/* RECON: missing 33:26007 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::executeObjectMethod */
/* RECON: missing 33:26031 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:26058 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::getReturnValueAsString */
/* RECON: missing 33:26150 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::checkObjectRange */
/* RECON: missing 33:26171 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::setArgFromString */
/* RECON: missing 33:26212 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::isObjectActive */
/* RECON: missing 33:26237 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::objectHasRange */
/* RECON: missing 33:26430 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::~ConsoleClass307 */
/* RECON: missing 33:26431 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::executeObjectMethod */
/* RECON: missing 33:26448 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::getReturnValueAsString */
/* RECON: missing 33:26485 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::getReturnValueAsString */
/* RECON: missing 33:26584 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::getReturnValueAsString */
/* RECON: missing 33:26645 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::checkObjectRange */
/* RECON: missing 33:26683 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass196::executeObjectMethod */
/* RECON: missing 33:26686 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::executeObjectMethod */
/* RECON: missing 33:26697 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::getReturnValueAsString */
/* RECON: missing 33:26734 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::objectHasRange */
/* RECON: missing 33:26769 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::executeObjectMethod */
/* RECON: missing 33:26813 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::~ConsoleClass153 */
/* RECON: missing 33:27034 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::objectHasRange */
/* RECON: missing 33:27073 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::getObjectRange */
/* RECON: missing 33:27159 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::getObjectRange */
/* RECON: missing 33:27164 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::getObjectRangeAsString */
/* RECON: missing 33:27260 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::~ConsoleClass323 */
/* RECON: missing 33:27349 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::~ConsoleClass201 */
/* RECON: missing 33:27392 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::getReturnValueAsString */
/* RECON: missing 33:27422 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::setArgFromString */
/* RECON: missing 33:27427 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::objectHasRange */
/* RECON: missing 33:27453 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::isObjectActive */
/* RECON: missing 33:27631 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::getReturnValueAsString */
/* RECON: missing 33:27762 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::getObjectRange */
/* RECON: missing 33:27769 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass197::isObjectActive */
/* RECON: missing 33:27870 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::getObjectRangeAsString */
/* RECON: missing 33:27874 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass257::isObjectActive */
/* RECON: missing 33:28141 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::isObjectActive */
/* RECON: missing 33:28233 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::isObjectActive */
/* RECON: missing 33:28247 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::objectHasRange */
/* RECON: missing 33:28307 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::~ConsoleClass331 */
/* RECON: missing 33:28343 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::executeObjectMethod */
/* RECON: missing 33:28413 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::getObjectRange */
/* RECON: missing 33:28484 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::~ConsoleClass152 */
/* RECON: missing 33:28565 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass220::executeObjectMethod */
/* RECON: missing 33:28568 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::executeObjectMethod */
/* RECON: missing 33:28599 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:28619 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::objectHasRange */
/* RECON: missing 33:28658 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::getReturnValueAsString */
/* RECON: missing 33:28856 dice::hfe::ClientSquadManager::create */
/* RECON: missing 33:28862 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::setArgFromString */
/* RECON: missing 33:28924 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::objectHasRange */
/* RECON: missing 33:29079 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::getReturnValueAsString */
/* RECON: missing 33:29092 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::~ConsoleClass334 */
/* RECON: missing 33:29276 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::isObjectActive */
/* RECON: missing 33:29493 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::getObjectRange */
/* RECON: missing 33:29558 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::executeObjectMethod */
/* RECON: missing 33:29756 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::~ConsoleClass352 */
/* RECON: missing 33:29780 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::checkObjectRange */
/* RECON: missing 33:29839 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::getReturnValueAsString */
/* RECON: missing 33:29921 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::checkObjectRange */
/* RECON: missing 33:29988 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::getObjectRangeAsString */
/* RECON: missing 33:30033 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::isObjectActive */
/* RECON: missing 33:30059 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::checkObjectRange */
/* RECON: missing 33:30121 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::isObjectActive */
/* RECON: missing 33:30232 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::~ConsoleClass333 */
/* RECON: missing 33:30269 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass317::executeObjectMethod */
/* RECON: missing 33:30337 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::objectHasRange */
/* RECON: missing 33:30350 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::objectHasRange */
/* RECON: missing 33:30358 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::getReturnValueAsString */
/* RECON: missing 33:30365 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::~ConsoleClass173 */
/* RECON: missing 33:30407 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::executeObjectMethod */
/* RECON: missing 33:30604 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::getObjectRange */
/* RECON: missing 33:30618 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::objectHasRange */
/* RECON: missing 33:30684 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::getObjectRangeAsString */
/* RECON: missing 33:30744 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::isObjectActive */
/* RECON: missing 33:30826 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::getObjectRangeAsString */
/* RECON: missing 33:30970 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::~ConsoleClass200 */
/* RECON: missing 33:30984 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::getObjectRangeAsString */
/* RECON: missing 33:31075 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::objectHasRange */
/* RECON: missing 33:31097 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::checkObjectRange */
/* RECON: missing 33:31161 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::checkObjectRange */
/* RECON: missing 33:31183 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::getObjectRangeAsString */
/* RECON: missing 33:31239 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::~ConsoleClass337 */
/* RECON: missing 33:31432 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::checkObjectRange */
/* RECON: missing 33:31457 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::~ConsoleClass190 */
/* RECON: missing 33:31631 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::getObjectRange */
/* RECON: missing 33:31658 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::getObjectRangeAsString */
/* RECON: missing 33:31697 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::isObjectActive */
/* RECON: missing 33:31773 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::executeObjectMethod */
/* RECON: missing 33:32037 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::checkObjectRange */
/* RECON: missing 33:32041 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::isObjectActive */
/* RECON: missing 33:32222 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::getObjectRangeAsString */
/* RECON: missing 33:32316 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::~ConsoleClass210 */
/* RECON: missing 33:32470 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::executeObjectMethod */
/* RECON: missing 33:32661 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::getObjectRange */
/* RECON: missing 33:32715 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::getObjectRange */
/* RECON: missing 33:32791 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::getObjectRangeAsString */
/* RECON: missing 33:32912 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::getObjectRangeAsString */
/* RECON: missing 33:33062 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::checkObjectRange */
/* RECON: missing 33:33190 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::getObjectRange */
/* RECON: missing 33:33246 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::isObjectActive */
/* RECON: missing 33:33345 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::~ConsoleClass176 */
/* RECON: missing 33:33425 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::~ConsoleClass155 */
/* RECON: missing 33:33463 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::executeObjectMethod */
/* RECON: missing 33:33474 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::getObjectRange */
/* RECON: missing 33:33558 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::isObjectActive */
/* RECON: missing 33:33577 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::setArgFromString */
/* RECON: missing 33:33626 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::checkObjectRange */
/* RECON: missing 33:33652 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::objectHasRange */
/* RECON: missing 33:33680 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::executeObjectMethod */
/* RECON: missing 33:33714 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::getObjectRange */
/* RECON: missing 33:34107 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass258::executeObjectMethod */
/* RECON: missing 33:34131 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::~ConsoleClass172 */
/* RECON: missing 33:34157 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::setArgFromString */
/* RECON: missing 33:34175 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::getReturnValueAsString */
/* RECON: missing 33:34289 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::objectHasRange */
/* RECON: missing 33:34313 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::getObjectRangeAsString */
/* RECON: missing 33:34364 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::getReturnValueAsString */
/* RECON: missing 33:34402 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::executeObjectMethod */
/* RECON: missing 33:34637 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::setArgFromString */
/* RECON: missing 33:34719 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::checkObjectRange */
/* RECON: missing 33:34862 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::getObjectRange */
/* RECON: missing 33:34926 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::setArgFromString */
/* RECON: missing 33:34940 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::~ConsoleClass216 */
/* RECON: missing 33:34953 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::getReturnValueAsString */
/* RECON: missing 33:34973 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::executeObjectMethod */
/* RECON: missing 33:34998 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::getObjectRange */
/* RECON: missing 33:35041 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::executeObjectMethod */
/* RECON: missing 33:35123 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::~ConsoleClass354 */
/* RECON: missing 33:35137 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::~ConsoleClass173 */
/* RECON: missing 33:35198 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::objectHasRange */
/* RECON: missing 33:35200 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::objectHasRange */
/* RECON: missing 33:35234 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::setArgFromString */
/* RECON: missing 33:35288 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::getReturnValueAsString */
/* RECON: missing 33:35345 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::setArgFromString */
/* RECON: missing 33:35410 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::setArgFromString */
/* RECON: missing 33:35427 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::isObjectActive */
/* RECON: missing 33:35478 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::setArgFromString */
/* RECON: missing 33:35496 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::setArgFromString */
/* RECON: missing 33:35703 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass255::isObjectActive */
/* RECON: missing 33:35735 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::executeObjectMethod */
/* RECON: missing 33:35796 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::~ConsoleClass181 */
/* RECON: missing 33:35852 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::checkObjectRange */
/* RECON: missing 33:35910 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::objectHasRange */
/* RECON: missing 33:35917 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::objectHasRange */
/* RECON: missing 33:36139 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::getObjectRangeAsString */
/* RECON: missing 33:36345 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::setArgFromString */
/* RECON: missing 33:36389 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::getObjectRangeAsString */
/* RECON: missing 33:36417 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::objectHasRange */
/* RECON: missing 33:36556 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::getReturnValueAsString */
/* RECON: missing 33:36562 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::checkObjectRange */
/* RECON: missing 33:36632 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::isObjectActive */
/* RECON: missing 33:36683 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::getObjectRangeAsString */
/* RECON: missing 33:36779 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::~ConsoleClass175 */
/* RECON: missing 33:36810 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::objectHasRange */
/* RECON: missing 33:36819 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::~ConsoleClass213 */
/* RECON: missing 33:36850 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::setArgFromString */
/* RECON: missing 33:36877 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::executeObjectMethod */
/* RECON: missing 33:36917 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::objectHasRange */
/* RECON: missing 33:37026 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass304::isObjectActive */
/* RECON: missing 33:37040 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::objectHasRange */
/* RECON: missing 33:37084 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::~ConsoleClass183 */
/* RECON: missing 33:37162 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::getReturnValueAsString */
/* RECON: missing 33:37195 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass221::executeObjectMethod */
/* RECON: missing 33:37220 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::~ConsoleClass331 */
/* RECON: missing 33:37377 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass157::executeObjectMethod */
/* RECON: missing 33:37512 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::getObjectRange */
/* RECON: missing 33:37515 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::getObjectRangeAsString */
/* RECON: missing 33:37684 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::setArgFromString */
/* RECON: missing 33:37711 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::~ConsoleClass311 */
/* RECON: missing 33:37741 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass256::executeObjectMethod */
/* RECON: missing 33:37760 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::getReturnValueAsString */
/* RECON: missing 33:38053 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::executeObjectMethod */
/* RECON: missing 33:38125 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::~ConsoleClass315 */
/* RECON: missing 33:38213 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::checkObjectRange */
/* RECON: missing 33:38225 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:38243 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::checkObjectRange */
/* RECON: missing 33:38312 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::~ConsoleClass179 */
/* RECON: missing 33:38364 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass212::isObjectActive */
/* RECON: missing 33:38378 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::setArgFromString */
/* RECON: missing 33:38438 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::~ConsoleClass328 */
/* RECON: missing 33:38521 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::getObjectRangeAsString */
/* RECON: missing 33:38547 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::~ConsoleClass199 */
/* RECON: missing 33:38571 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass220::isObjectActive */
/* RECON: missing 33:38709 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::getObjectRange */
/* RECON: missing 33:38766 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::isObjectActive */
/* RECON: missing 33:38772 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::objectHasRange */
/* RECON: missing 33:38799 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::~ConsoleClass325 */
/* RECON: missing 33:38904 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::executeObjectMethod */
/* RECON: missing 33:39049 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::getObjectRange */
/* RECON: missing 33:39140 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::checkObjectRange */
/* RECON: missing 33:39201 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::setArgFromString */
/* RECON: missing 33:39251 dice::hfe::ModuleGameLogic::queryInterface */
/* RECON: missing 33:39325 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass181::checkObjectRange */
/* RECON: missing 33:39480 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::setArgFromString */
/* RECON: missing 33:39492 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::getReturnValueAsString */
/* RECON: missing 33:39507 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::~ConsoleClass207 */
/* RECON: missing 33:39561 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::getReturnValueAsString */
/* RECON: missing 33:39688 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::getObjectRangeAsString */
/* RECON: missing 33:39698 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::~ConsoleClass193 */
/* RECON: missing 33:39843 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass142::executeObjectMethod */
/* RECON: missing 33:39868 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::getReturnValueAsString */
/* RECON: missing 33:39947 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::checkObjectRange */
/* RECON: missing 33:39998 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::getObjectRange */
/* RECON: missing 33:40097 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::getReturnValueAsString */
/* RECON: missing 33:40298 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::checkObjectRange */
/* RECON: missing 33:40341 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::isObjectActive */
/* RECON: missing 33:40354 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::getObjectRange */
/* RECON: missing 33:40450 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::setArgFromString */
/* RECON: missing 33:40458 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::checkObjectRange */
/* RECON: missing 33:40472 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::~ConsoleClass155 */
/* RECON: missing 33:40511 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::objectHasRange */
/* RECON: missing 33:40517 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::getReturnValueAsString */
/* RECON: missing 33:40792 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::~ConsoleClass210 */
/* RECON: missing 33:40822 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::executeObjectMethod */
/* RECON: missing 33:40831 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::getReturnValueAsString */
/* RECON: missing 33:40837 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::~ConsoleClass330 */
/* RECON: missing 33:41193 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::getObjectRangeAsString */
/* RECON: missing 33:41329 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::isObjectActive */
/* RECON: missing 33:41341 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::isObjectActive */
/* RECON: missing 33:41362 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::setArgFromString */
/* RECON: missing 33:41396 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::getReturnValueAsString */
/* RECON: missing 33:41475 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass318::executeObjectMethod */
/* RECON: missing 33:41699 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass152::getObjectRange */
/* RECON: missing 33:41757 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::~ConsoleClass316 */
/* RECON: missing 33:41807 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::setArgFromString */
/* RECON: missing 33:41835 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass161::executeObjectMethod */
/* RECON: missing 33:41870 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::setArgFromString */
/* RECON: missing 33:41901 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::checkObjectRange */
/* RECON: missing 33:41902 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::checkObjectRange */
/* RECON: missing 33:41936 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::getObjectRange */
/* RECON: missing 33:42041 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::setArgFromString */
/* RECON: missing 33:42134 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::executeObjectMethod */
/* RECON: missing 33:42189 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::~ConsoleClass338 */
/* RECON: missing 33:42270 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass309::isObjectActive */
/* RECON: missing 33:42280 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::getObjectRange */
/* RECON: missing 33:42347 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::getObjectRange */
/* RECON: missing 33:42438 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::executeObjectMethod */
/* RECON: missing 33:42457 dice::hfe::ServerGameLogic::create */
/* RECON: missing 33:42471 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::executeObjectMethod */
/* RECON: missing 33:42540 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::getReturnValueAsString */
/* RECON: missing 33:42648 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::checkObjectRange */
/* RECON: missing 33:42993 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::getReturnValueAsString */
/* RECON: missing 33:43016 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::~ConsoleClass348 */
/* RECON: missing 33:43032 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::~ConsoleClass332 */
/* RECON: missing 33:43139 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::checkObjectRange */
/* RECON: missing 33:43166 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::~ConsoleClass351 */
/* RECON: missing 33:43315 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::~ConsoleClass165 */
/* RECON: missing 33:43412 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::executeObjectMethod */
/* RECON: missing 33:43745 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::~ConsoleClass169 */
/* RECON: missing 33:43755 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::getReturnValueAsString */
/* RECON: missing 33:43828 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::getObjectRangeAsString */
/* RECON: missing 33:43839 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::getObjectRangeAsString */
/* RECON: missing 33:43906 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass217::isObjectActive */
/* RECON: missing 33:44052 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::executeObjectMethod */
/* RECON: missing 33:44226 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::~ConsoleClass296 */
/* RECON: missing 33:44251 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::setArgFromString */
/* RECON: missing 33:44257 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::checkObjectRange */
/* RECON: missing 33:44274 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::~ConsoleClass325 */
/* RECON: missing 33:44330 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::setArgFromString */
/* RECON: missing 33:44432 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::executeObjectMethod */
/* RECON: missing 33:44494 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::~ConsoleClass163 */
/* RECON: missing 33:44507 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::getObjectRangeAsString */
/* RECON: missing 33:44542 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::checkObjectRange */
/* RECON: missing 33:44666 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::getReturnValueAsString */
/* RECON: missing 33:44731 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::executeObjectMethod */
/* RECON: missing 33:44782 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::objectHasRange */
/* RECON: missing 33:44838 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::getReturnValueAsString */
/* RECON: missing 33:44874 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::isObjectActive */
/* RECON: missing 33:44878 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::getObjectRangeAsString */
/* RECON: missing 33:45054 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::objectHasRange */
/* RECON: missing 33:45100 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass308::isObjectActive */
/* RECON: missing 33:45182 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass191::executeObjectMethod */
/* RECON: missing 33:45184 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::getObjectRange */
/* RECON: missing 33:45218 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::objectHasRange */
/* RECON: missing 33:45359 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::getObjectRangeAsString */
/* RECON: missing 33:45361 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::objectHasRange */
/* RECON: missing 33:45372 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::~ConsoleClass137 */
/* RECON: missing 33:45479 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::setArgFromString */
/* RECON: missing 33:45649 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::getObjectRangeAsString */
/* RECON: missing 33:45673 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::executeObjectMethod */
/* RECON: missing 33:45698 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::~ConsoleClass261 */
/* RECON: missing 33:45763 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::setArgFromString */
/* RECON: missing 33:45951 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::getObjectRangeAsString */
/* RECON: missing 33:46173 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::~ConsoleClass333 */
/* RECON: missing 33:46174 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass255::executeObjectMethod */
/* RECON: missing 33:46242 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::getObjectRangeAsString */
/* RECON: missing 33:46333 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::setArgFromString */
/* RECON: missing 33:46411 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::~ConsoleClass329 */
/* RECON: missing 33:46428 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::getObjectRangeAsString */
/* RECON: missing 33:46479 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::getObjectRangeAsString */
/* RECON: missing 33:46560 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::setArgFromString */
/* RECON: missing 33:46606 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::~ConsoleClass204 */
/* RECON: missing 33:46636 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::~ConsoleClass147 */
/* RECON: missing 33:46656 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::getObjectRangeAsString */
/* RECON: missing 33:46922 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::getObjectRange */
/* RECON: missing 33:46932 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::~ConsoleClass350 */
/* RECON: missing 33:46998 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::isObjectActive */
/* RECON: missing 33:47012 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::executeObjectMethod */
/* RECON: missing 33:47466 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::getObjectRange */
/* RECON: missing 33:47621 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::~ConsoleClass200 */
/* RECON: missing 33:47650 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::isObjectActive */
/* RECON: missing 33:47728 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::getObjectRange */
/* RECON: missing 33:47836 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::getObjectRange */
/* RECON: missing 33:47840 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::getObjectRangeAsString */
/* RECON: missing 33:47845 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass155::getObjectRangeAsString */
/* RECON: missing 33:47879 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass173::getReturnValueAsString */
/* RECON: missing 33:47945 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass267::isObjectActive */
/* RECON: missing 33:47980 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::getReturnValueAsString */
/* RECON: missing 33:47986 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::isObjectActive */
/* RECON: missing 33:48139 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::isObjectActive */
/* RECON: missing 33:48143 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::setArgFromString */
/* RECON: missing 33:48145 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::isObjectActive */
/* RECON: missing 33:48234 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::getReturnValueAsString */
/* RECON: missing 33:48249 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:48276 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::getObjectRange */
/* RECON: missing 33:48318 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::isObjectActive */
/* RECON: missing 33:48376 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::getObjectRange */
/* RECON: missing 33:48414 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::getObjectRange */
/* RECON: missing 33:48434 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::isObjectActive */
/* RECON: missing 33:48521 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass156::executeObjectMethod */
/* RECON: missing 33:48596 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::executeObjectMethod */
/* RECON: missing 33:48739 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::getObjectRange */
/* RECON: missing 33:48817 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::isObjectActive */
/* RECON: missing 33:48848 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::setArgFromString */
/* RECON: missing 33:48874 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::objectHasRange */
/* RECON: missing 33:48983 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::setArgFromString */
/* RECON: missing 33:49031 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::getReturnValueAsString */
/* RECON: missing 33:49059 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::checkObjectRange */
/* RECON: missing 33:49383 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass310::isObjectActive */
/* RECON: missing 33:49390 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::executeObjectMethod */
/* RECON: missing 33:49483 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::executeObjectMethod */
/* RECON: missing 33:49489 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::getObjectRangeAsString */
/* RECON: missing 33:49531 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::objectHasRange */
/* RECON: missing 33:49639 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::checkObjectRange */
/* RECON: missing 33:49714 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::getObjectRange */
/* RECON: missing 33:49746 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::getReturnValueAsString */
/* RECON: missing 33:49753 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::objectHasRange */
/* RECON: missing 33:49814 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::getObjectRangeAsString */
/* RECON: missing 33:49944 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::getObjectRangeAsString */
/* RECON: missing 33:49953 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::isObjectActive */
/* RECON: missing 33:49975 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::getObjectRangeAsString */
/* RECON: missing 33:50020 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass217::executeObjectMethod */
/* RECON: missing 33:50054 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass324::executeObjectMethod */
/* RECON: missing 33:50120 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::~ConsoleClass182 */
/* RECON: missing 33:50317 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::objectHasRange */
/* RECON: missing 33:50387 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::getReturnValueAsString */
/* RECON: missing 33:50388 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass261::isObjectActive */
/* RECON: missing 33:50394 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:50863 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::setArgFromString */
/* RECON: missing 33:50915 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::checkObjectRange */
/* RECON: missing 33:50922 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass257::executeObjectMethod */
/* RECON: missing 33:50935 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::setArgFromString */
/* RECON: missing 33:51039 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::getReturnValueAsString */
/* RECON: missing 33:51129 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::~ConsoleClass316 */
/* RECON: missing 33:51382 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::setArgFromString */
/* RECON: missing 33:51467 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::~ConsoleClass323 */
/* RECON: missing 33:51593 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::setArgFromString */
/* RECON: missing 33:51624 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::getObjectRangeAsString */
/* RECON: missing 33:51687 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass331::getObjectRangeAsString */
/* RECON: missing 33:51762 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass200::isObjectActive */
/* RECON: missing 33:51829 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::isObjectActive */
/* RECON: missing 33:52027 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::getObjectRange */
/* RECON: missing 33:52541 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::getObjectRange */
/* RECON: missing 33:52676 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::~ConsoleClass296 */
/* RECON: missing 33:52705 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass212::executeObjectMethod */
/* RECON: missing 33:52769 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::checkObjectRange */
/* RECON: missing 33:52782 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::isObjectActive */
/* RECON: missing 33:52940 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::objectHasRange */
/* RECON: missing 33:52948 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::setArgFromString */
/* RECON: missing 33:53011 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::executeObjectMethod */
/* RECON: missing 33:53080 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::checkObjectRange */
/* RECON: missing 33:53103 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::executeObjectMethod */
/* RECON: missing 33:53117 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::getObjectRangeAsString */
/* RECON: missing 33:53220 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::checkObjectRange */
/* RECON: missing 33:53330 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::~ConsoleClass314 */
/* RECON: missing 33:53448 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::~ConsoleClass177 */
/* RECON: missing 33:53464 dice::hfe::ModuleGameLogic::getRef */
/* RECON: missing 33:53523 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::setArgFromString */
/* RECON: missing 33:53663 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::setArgFromString */
/* RECON: missing 33:53724 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::getObjectRange */
/* RECON: missing 33:53768 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::~ConsoleClass260 */
/* RECON: missing 33:53793 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::setArgFromString */
/* RECON: missing 33:53811 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::getReturnValueAsString */
/* RECON: missing 33:53878 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass183::~ConsoleClass183 */
/* RECON: missing 33:53946 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::isObjectActive */
/* RECON: missing 33:53985 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass306::~ConsoleClass306 */
/* RECON: missing 33:54006 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::~ConsoleClass349 */
/* RECON: missing 33:54111 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::~ConsoleClass175 */
/* RECON: missing 33:54122 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::executeObjectMethod */
/* RECON: missing 33:54183 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::executeObjectMethod */
/* RECON: missing 33:54197 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::objectHasRange */
/* RECON: missing 33:54251 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::checkObjectRange */
/* RECON: missing 33:54305 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::isObjectActive */
/* RECON: missing 33:54421 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass224::~ConsoleClass224 */
/* RECON: missing 33:54435 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::checkObjectRange */
/* RECON: missing 33:54441 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::executeObjectMethod */
/* RECON: missing 33:54453 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::getObjectRange */
/* RECON: missing 33:54560 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::executeObjectMethod */
/* RECON: missing 33:54607 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::objectHasRange */
/* RECON: missing 33:54615 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::setArgFromString */
/* RECON: missing 33:54703 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::objectHasRange */
/* RECON: missing 33:54976 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::~ConsoleClass171 */
/* RECON: missing 33:54988 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::executeObjectMethod */
/* RECON: missing 33:55036 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::getObjectRange */
/* RECON: missing 33:55170 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass218::executeObjectMethod */
/* RECON: missing 33:55177 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::getObjectRange */
/* RECON: missing 33:55199 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:55346 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::checkObjectRange */
/* RECON: missing 33:55396 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::executeObjectMethod */
/* RECON: missing 33:55424 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::~ConsoleClass201 */
/* RECON: missing 33:55472 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::getObjectRangeAsString */
/* RECON: missing 33:55490 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::executeObjectMethod */
/* RECON: missing 33:55543 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::isObjectActive */
/* RECON: missing 33:55581 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::setArgFromString */
/* RECON: missing 33:55662 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::getReturnValueAsString */
/* RECON: missing 33:55745 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::isObjectActive */
/* RECON: missing 33:55833 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::objectHasRange */
/* RECON: missing 33:56068 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::executeObjectMethod */
/* RECON: missing 33:56096 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::isObjectActive */
/* RECON: missing 33:56133 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::executeObjectMethod */
/* RECON: missing 33:56144 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::~ConsoleClass209 */
/* RECON: missing 33:56175 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::checkObjectRange */
/* RECON: missing 33:56246 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::checkObjectRange */
/* RECON: missing 33:56250 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::isObjectActive */
/* RECON: missing 33:56253 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::getObjectRangeAsString */
/* RECON: missing 33:56332 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::~ConsoleClass295 */
/* RECON: missing 33:56498 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::checkObjectRange */
/* RECON: missing 33:56521 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass147::checkObjectRange */
/* RECON: missing 33:56604 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::getObjectRange */
/* RECON: missing 33:56616 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::getReturnValueAsString */
/* RECON: missing 33:56906 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::isObjectActive */
/* RECON: missing 33:57047 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::checkObjectRange */
/* RECON: missing 33:57053 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::isObjectActive */
/* RECON: missing 33:57056 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::checkObjectRange */
/* RECON: missing 33:57143 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::getObjectRangeAsString */
/* RECON: missing 33:57190 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass330::~ConsoleClass330 */
/* RECON: missing 33:57249 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::setArgFromString */
/* RECON: missing 33:57289 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::getObjectRange */
/* RECON: missing 33:57343 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::~ConsoleClass336 */
/* RECON: missing 33:57355 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::~ConsoleClass297 */
/* RECON: missing 33:57415 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::setArgFromString */
/* RECON: missing 33:57447 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass176::~ConsoleClass176 */
/* RECON: missing 33:57458 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::objectHasRange */
/* RECON: missing 33:57465 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::getObjectRangeAsString */
/* RECON: missing 33:57483 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::getObjectRange */
/* RECON: missing 33:57627 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass190::objectHasRange */
/* RECON: missing 33:57639 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:57707 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::getReturnValueAsString */
/* RECON: missing 33:57782 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::executeObjectMethod */
/* RECON: missing 33:57826 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::getReturnValueAsString */
/* RECON: missing 33:57844 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::isObjectActive */
/* RECON: missing 33:57929 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::objectHasRange */
/* RECON: missing 33:57932 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass207::checkObjectRange */
/* RECON: missing 33:57951 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::getObjectRange */
/* RECON: missing 33:57953 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::getReturnValueAsString */
/* RECON: missing 33:58147 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::checkObjectRange */
/* RECON: missing 33:58219 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::objectHasRange */
/* RECON: missing 33:58321 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass323::getReturnValueAsString */
/* RECON: missing 33:58442 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::objectHasRange */
/* RECON: missing 33:58531 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass350::objectHasRange */
/* RECON: missing 33:58592 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::~ConsoleClass314 */
/* RECON: missing 33:58607 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::getObjectRange */
/* RECON: missing 33:58711 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass296::getObjectRange */
/* RECON: missing 33:58828 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::getReturnValueAsString */
/* RECON: missing 33:58939 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::objectHasRange */
/* RECON: missing 33:59010 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass197::executeObjectMethod */
/* RECON: missing 33:59045 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::checkObjectRange */
/* RECON: missing 33:59096 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::getObjectRangeAsString */
/* RECON: missing 33:59147 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::isObjectActive */
/* RECON: missing 33:59164 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::setArgFromString */
/* RECON: missing 33:59375 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::getObjectRange */
/* RECON: missing 33:59628 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::~ConsoleClass353 */
/* RECON: missing 33:59746 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:59762 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::checkObjectRange */
/* RECON: missing 33:59770 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::executeObjectMethod */
/* RECON: missing 33:59972 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::checkObjectRange */
/* RECON: missing 33:60021 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::isObjectActive */
/* RECON: missing 33:60169 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::getReturnValueAsString */
/* RECON: missing 33:60192 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::objectHasRange */
/* RECON: missing 33:60206 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::getObjectRangeAsString */
/* RECON: missing 33:60317 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::~ConsoleClass214 */
/* RECON: missing 33:60342 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass210::isObjectActive */
/* RECON: missing 33:60413 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::checkObjectRange */
/* RECON: missing 33:60495 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::executeObjectMethod */
/* RECON: missing 33:60571 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::setArgFromString */
/* RECON: missing 33:60605 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::getObjectRangeAsString */
/* RECON: missing 33:60644 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass171::getReturnValueAsString */
/* RECON: missing 33:60734 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass316::getObjectRangeAsString */
/* RECON: missing 33:60763 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::objectHasRange */
/* RECON: missing 33:60766 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass211::executeObjectMethod */
/* RECON: missing 33:60805 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::~ConsoleClass328 */
/* RECON: missing 33:60861 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::setArgFromString */
/* RECON: missing 33:60986 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass144::getObjectRangeAsString */
/* RECON: missing 33:61023 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::isObjectActive */
/* RECON: missing 33:61084 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::getReturnValueAsString */
/* RECON: missing 33:61124 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::~ConsoleClass215 */
/* RECON: missing 33:61195 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::setArgFromString */
/* RECON: missing 33:61372 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::getObjectRange */
/* RECON: missing 33:61429 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::isObjectActive */
/* RECON: missing 33:61438 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::getObjectRangeAsString */
/* RECON: missing 33:61520 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::getObjectRangeAsString */
/* RECON: missing 33:61546 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass165::getObjectRangeAsString */
/* RECON: missing 33:61569 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::checkObjectRange */
/* RECON: missing 33:61627 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass169::setArgFromString */
/* RECON: missing 33:61667 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::checkObjectRange */
/* RECON: missing 33:61791 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass258::isObjectActive */
/* RECON: missing 33:61807 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:61817 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::getObjectRangeAsString */
/* RECON: missing 33:61829 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::~ConsoleClass322 */
/* RECON: missing 33:61854 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::setArgFromString */
/* RECON: missing 33:61856 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::executeObjectMethod */
/* RECON: missing 33:61874 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::~ConsoleClass295 */
/* RECON: missing 33:61899 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::getObjectRange */
/* RECON: missing 33:62193 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::setArgFromString */
/* RECON: missing 33:62194 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::setArgFromString */
/* RECON: missing 33:62224 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::isObjectActive */
/* RECON: missing 33:62306 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::objectHasRange */
/* RECON: missing 33:62399 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass175::getObjectRange */
/* RECON: missing 33:62446 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass137::executeObjectMethod */
/* RECON: missing 33:62454 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass162::getReturnValueAsString */
/* RECON: missing 33:62473 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::isObjectActive */
/* RECON: missing 33:62490 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::checkObjectRange */
/* RECON: missing 33:62522 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass337::getObjectRange */
/* RECON: missing 33:62587 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::isObjectActive */
/* RECON: missing 33:62602 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass199::isObjectActive */
/* RECON: missing 33:62642 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::~ConsoleClass260 */
/* RECON: missing 33:62678 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::executeObjectMethod */
/* RECON: missing 33:62685 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::executeObjectMethod */
/* RECON: missing 33:62691 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass215::isObjectActive */
/* RECON: missing 33:62858 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass349::getReturnValueAsString */
/* RECON: missing 33:62960 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass360::~ConsoleClass360 */
/* RECON: missing 33:63100 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::objectHasRange */
/* RECON: missing 33:63143 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass322::getReturnValueAsString */
/* RECON: missing 33:63170 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass297::objectHasRange */
/* RECON: missing 33:63462 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::~ConsoleClass335 */
/* RECON: missing 33:63476 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::getObjectRangeAsString */
/* RECON: missing 33:63478 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass328::objectHasRange */
/* RECON: missing 33:63484 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass182::setArgFromString */
/* RECON: missing 33:63633 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass315::checkObjectRange */
/* RECON: missing 33:63634 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass335::executeObjectMethod */
/* RECON: missing 33:63639 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass174::getObjectRange */
/* RECON: missing 33:63766 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::getReturnValueAsString */
/* RECON: missing 33:63942 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::getObjectRange */
/* RECON: missing 33:64048 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::checkObjectRange */
/* RECON: missing 33:64063 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::objectHasRange */
/* RECON: missing 33:64138 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::checkObjectRange */
/* RECON: missing 33:64206 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass195::~ConsoleClass195 */
/* RECON: missing 33:64350 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::objectHasRange */
/* RECON: missing 33:64402 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass354::checkObjectRange */
/* RECON: missing 33:64428 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass353::~ConsoleClass353 */
/* RECON: missing 33:64445 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::~ConsoleClass153 */
/* RECON: missing 33:64448 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass201::objectHasRange */
/* RECON: missing 33:64473 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::~ConsoleClass307 */
/* RECON: missing 33:64475 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass334::objectHasRange */
/* RECON: missing 33:64489 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass351::setArgFromString */
/* RECON: missing 33:64607 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::~ConsoleClass177 */
/* RECON: missing 33:64622 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass214::~ConsoleClass214 */
/* RECON: missing 33:64647 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::setArgFromString */
/* RECON: missing 33:64731 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass163::~ConsoleClass163 */
/* RECON: missing 33:64793 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass314::checkObjectRange */
/* RECON: missing 33:64850 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::objectHasRange */
/* RECON: missing 33:64961 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass172::~ConsoleClass172 */
/* RECON: missing 33:64988 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::getReturnValueAsString */
/* RECON: missing 33:65031 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::getObjectRangeAsString */
/* RECON: missing 33:65085 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::getReturnValueAsString */
/* RECON: missing 33:65392 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass294::checkObjectRange */
/* RECON: missing 33:65488 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass209::getReturnValueAsString */
/* RECON: missing 33:65523 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::isObjectActive */
/* RECON: missing 33:65591 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::setArgFromString */
/* RECON: missing 33:65592 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::~ConsoleClass338 */
/* RECON: missing 33:65755 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass295::getReturnValueAsString */
/* RECON: missing 33:65913 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass336::getObjectRangeAsString */
/* RECON: missing 33:66173 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass218::isObjectActive */
/* RECON: missing 33:66255 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::~ConsoleClass203 */
/* RECON: missing 33:66275 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::getObjectRange */
/* RECON: missing 33:66286 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass329::~ConsoleClass329 */
/* RECON: missing 33:66323 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass193::~ConsoleClass193 */
/* RECON: missing 33:66380 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:66653 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass268::executeObjectMethod */
/* RECON: missing 33:66726 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass216::executeObjectMethod */
/* RECON: missing 33:66810 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::~ConsoleClass348 */
/* RECON: missing 33:66838 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass332::~ConsoleClass332 */
/* RECON: missing 33:66900 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass348::getObjectRangeAsString */
/* RECON: missing 33:67021 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass179::executeObjectMethod */
/* RECON: missing 33:67030 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass153::setArgFromString */
/* RECON: missing 33:67045 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::setArgFromString */
/* RECON: missing 33:67073 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass149::isObjectActive */
/* RECON: missing 33:67288 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::isObjectActive */
/* RECON: missing 33:67392 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass164::~ConsoleClass164 */
/* RECON: missing 33:67455 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::checkObjectRange */
/* RECON: missing 33:67481 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass333::checkObjectRange */
/* RECON: missing 33:67482 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass204::objectHasRange */
/* RECON: missing 33:67561 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass318::isObjectActive */
/* RECON: missing 33:67573 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass259::checkObjectRange */
/* RECON: missing 33:67714 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::setArgFromString */
/* RECON: missing 33:67788 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::~ConsoleClass206 */
/* RECON: missing 33:67840 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass260::objectHasRange */
/* RECON: missing 33:67890 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::isObjectActive */
/* RECON: missing 33:67928 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::getReturnValueAsString */
/* RECON: missing 33:68016 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass202::isObjectActive */
/* RECON: missing 33:68025 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass166::getObjectRangeAsString */
/* RECON: missing 33:68116 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass213::~ConsoleClass213 */
/* RECON: missing 33:68163 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass177::executeObjectMethod */
/* RECON: missing 33:68179 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass352::~ConsoleClass352 */
/* RECON: missing 33:68183 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass307::setArgFromString */
/* RECON: missing 33:68185 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass206::objectHasRange */
/* RECON: missing 33:68207 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass325::getObjectRangeAsString */
/* RECON: missing 33:68291 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass338::getReturnValueAsString */
/* RECON: missing 33:68314 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass203::getObjectRange */
/* RECON: missing 33:68365 dice::hfe::_GLOBAL__N__ZN4dice3hfe9gameLogicE::ConsoleClass311::~ConsoleClass311 */
