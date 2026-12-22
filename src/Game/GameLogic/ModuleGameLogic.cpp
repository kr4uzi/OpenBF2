#line 1 "Game/GameLogic/ModuleGameLogic.cpp"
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
    virtual ~ConsoleObjectBaseImpl() {}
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
    ~IModule() {}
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
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass142 consoleObject142;
class ConsoleClass143 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass143()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass143 consoleObject143;
class ConsoleClass156 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass156()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass156 consoleObject156;
class ConsoleClass157 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass157()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass157 consoleObject157;
class ConsoleClass158 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass158()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass158 consoleObject158;
class ConsoleClass159 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass159()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass159 consoleObject159;
class ConsoleClass160 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass160()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass160 consoleObject160;
class ConsoleClass161 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass161()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass161 consoleObject161;
class ConsoleClass191 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass191()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass191 consoleObject191;
class ConsoleClass196 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass196()
    {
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
static ConsoleClass196 consoleObject196;
class ConsoleClass197 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass197()
    {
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
static ConsoleClass197 consoleObject197;
class ConsoleClass198 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass198()
    {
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
static ConsoleClass198 consoleObject198;
class ConsoleClass211 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass211()
    {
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
    virtual bool isObjectActive() const { return gameLogic != 0; }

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
static ConsoleClass211 consoleObject211;
class ConsoleClass212 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass212()
    {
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
static ConsoleClass212 consoleObject212;
class ConsoleClass217 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass217()
    {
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
static ConsoleClass217 consoleObject217;
class ConsoleClass218 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass218()
    {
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
static ConsoleClass218 consoleObject218;
class ConsoleClass220 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass220()
    {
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
static ConsoleClass220 consoleObject220;
class ConsoleClass221 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass221()
    {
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
static ConsoleClass221 consoleObject221;
static SetConsoleClassDefaults PlayerfullAccessSetConsoleClassDefaults("Player", 2, 0);
class ConsoleClass255 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass255()
    {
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
static ConsoleClass255 consoleObject255;
class ConsoleClass256 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass256()
    {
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
static ConsoleClass256 consoleObject256;
class ConsoleClass257 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass257()
    {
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
static ConsoleClass257 consoleObject257;
class ConsoleClass258 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass258()
    {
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
static ConsoleClass258 consoleObject258;
static SetConsoleClassDefaults LocalPlayerfullAccessSetConsoleClassDefaults("LocalPlayer", 2, 0);
class ConsoleClass267 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass267()
    {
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
static ConsoleClass267 consoleObject267;
class ConsoleClass268 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass268()
    {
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
static ConsoleClass268 consoleObject268;
static SetConsoleClassDefaults CombatAreafullAccessSetConsoleClassDefaults("CombatArea", 2, 0);
class ConsoleClass304 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass304()
    {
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
static ConsoleClass304 consoleObject304;
class ConsoleClass305 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass305()
    {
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
static ConsoleClass305 consoleObject305;
class ConsoleClass308 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass308()
    {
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
static ConsoleClass308 consoleObject308;
class ConsoleClass309 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass309()
    {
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
static ConsoleClass309 consoleObject309;
class ConsoleClass310 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass310()
    {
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
static ConsoleClass310 consoleObject310;
static SetConsoleClassDefaults CombatAreaManagerfullAccessSetConsoleClassDefaults("CombatAreaManager", 2, 0);
class ConsoleClass317 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass317()
    {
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
static ConsoleClass317 consoleObject317;
class ConsoleClass318 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass318()
    {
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
static ConsoleClass318 consoleObject318;
static SetConsoleClassDefaults adminendUserAccessSetConsoleClassDefaults("admin", 1, 0);
class ConsoleClass324 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass324()
    {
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
{
    mainConsoleObjects->unregisterConsoleObjects(myList);
    return true;
}
} }
