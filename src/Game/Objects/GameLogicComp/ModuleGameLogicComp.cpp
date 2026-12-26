/* RECON: partial 33:8510 */ #line 1 "Game/Objects/GameLogicComp/ModuleGameLogicComp.cpp"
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
class IObjectTemplateComponent;
IObjectTemplateComponent* getActiveTemplateComponent(unsigned int);
extern const unsigned int IID_IAbilityGLCompTemplate;
extern const unsigned int IID_IArmorGLCompTemplate;
class IAbilityGLCompTemplate
{
public:
    // unresolved virtual table: only the named slots are read from the original.
    virtual void unresolvedSlot0();
    virtual void unresolvedSlot1();
    virtual void unresolvedSlot2();
    virtual void unresolvedSlot3();
    virtual void unresolvedSlot4();
    virtual void unresolvedSlot5();
    virtual void unresolvedSlot6();
    virtual void unresolvedSlot7();
    virtual void unresolvedSlot8();
    virtual void unresolvedSlot9();
    virtual void unresolvedSlot10();
    virtual void setHasHealingAbility(bool);
    virtual bool getHasHealingAbility();
    virtual void setHasRepairingAbility(bool);
    virtual bool getHasRepairingAbility();
    virtual void setHasAmmoAbility(bool);
    virtual bool getHasAmmoAbility();
    virtual void setRadarRadius(int);
    virtual int getRadarRadius();
};
class IArmorGLCompTemplate
{
public:
    // unresolved virtual table: only the named slots are read from the original.
    virtual void unresolvedSlot0();
    virtual void unresolvedSlot1();
    virtual void unresolvedSlot2();
    virtual void unresolvedSlot3();
    virtual void unresolvedSlot4();
    virtual void unresolvedSlot5();
    virtual void unresolvedSlot6();
    virtual void unresolvedSlot7();
    virtual void unresolvedSlot8();
    virtual void unresolvedSlot9();
    virtual void unresolvedSlot10();
    virtual void setWreckHitPoints(float);
    virtual float getWreckHitPoints();
    virtual void setHitPoints(float);
    virtual float getHitPoints();
    virtual void setMaxHitPoints(float);
    virtual float getMaxHitPoints();
    virtual void unresolvedSlot17();
    virtual void unresolvedSlot18();
    virtual void setAngleMod(float);
    virtual float getAngleMod();
    virtual void setSpeedMod(float);
    virtual float getSpeedMod();
    virtual void setExplosionRadius(float);
    virtual float getExplosionRadius();
    virtual void setExplosionDamage(float);
    virtual float getExplosionDamage();
    virtual void unresolvedSlot27();
    virtual void unresolvedSlot28();
    virtual void setExplosionForce(float);
    virtual float getExplosionForce();
    virtual void setExplosionForceMax(float);
    virtual float getExplosionForceMax();
    virtual void unresolvedSlot33();
    virtual void unresolvedSlot34();
    virtual void setWreckExplosionRadius(float);
    virtual float getWreckExplosionRadius();
    virtual void setWreckExplosionDamage(float);
    virtual float getWreckExplosionDamage();
    virtual void setWreckExplosionMaterial(int);
    virtual int getWreckExplosionMaterial();
    virtual void setWreckExplosionForce(float);
    virtual float getWreckExplosionForce();
    virtual void setWreckExplosionForceMax(float);
    virtual float getWreckExplosionForceMax();
    virtual void setWreckExplosionForceMod(float);
    virtual float getWreckExplosionForceMod();
    virtual void unresolvedSlot47();
    virtual void unresolvedSlot48();
    virtual void setHpLostWhileUpSideDown(float);
    virtual float getHpLostWhileUpSideDown();
    virtual void setHpLostWhileInWater(float);
    virtual float getHpLostWhileInWater();
    virtual void setHpLostWhileInDeepWater(float);
    virtual float getHpLostWhileInDeepWater();
    virtual void setWaterDamageDelay(float);
    virtual float getWaterDamageDelay();
    virtual void setDeepWaterDamageDelay(float);
    virtual float getDeepWaterDamageDelay();
    virtual void setWaterLevel(float);
    virtual float getWaterLevel();
    virtual void setDeepWaterLevel(float);
    virtual float getDeepWaterLevel();
    virtual void setCanBeRepairedWhenWreck(bool);
    virtual bool getCanBeRepairedWhenWreck();
    virtual void unresolvedSlot65();
    virtual void unresolvedSlot66();
    virtual void setTimeToStayAsWreck(float);
    virtual float getTimeToStayAsWreck();
    virtual void setTimeToStayAfterDestroyed(float);
    virtual float getTimeToStayAfterDestroyed();
    virtual void setAlignLastEffectToHitDirection(bool);
    virtual bool getAlignLastEffectToHitDirection();
    virtual void unresolvedSlot73();
    virtual void unresolvedSlot74();
    virtual void unresolvedSlot75();
    virtual void unresolvedSlot76();
    virtual void unresolvedSlot77();
    virtual void setWreckDelay(float);
    virtual float getWreckDelay();
    virtual void setHideChildrenOnSpectacularDeath(bool);
    virtual bool getHideChildrenOnSpectacularDeath();
    virtual void setDestroyOnSpectacularDeath(bool);
    virtual bool getDestroyOnSpectacularDeath();
    virtual void setCanBeDestroyed(bool);
    virtual bool getCanBeDestroyed();
    virtual void setShowDamageAsDirt(float);
    virtual float getShowDamageAsDirt() const;
};


namespace {
static std::list<ConsoleObject*> gameLogicCompTemplList;
static SetConsoleClassDefaults ObjectTemplatefullAccessSetConsoleClassDefaults("ObjectTemplate", 2, 0);
class ConsoleClass48 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass48()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.wreckHitPoints";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWreckHitPoints();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWreckHitPoints(argument);
            return 0;
        }
        return 0;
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
        m_functionName = "armor.hitPoints";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getHitPoints();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setHitPoints(argument);
            return 0;
        }
        return 0;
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
class ConsoleClass50 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass50()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.maxHitPoints";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getMaxHitPoints();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setMaxHitPoints(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass50 consoleObject50;
class ConsoleClass52 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass52()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.angleMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getAngleMod();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setAngleMod(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass52 consoleObject52;
class ConsoleClass53 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass53()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.speedMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getSpeedMod();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setSpeedMod(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass53 consoleObject53;
class ConsoleClass55 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass55()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.explosionRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getExplosionRadius();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setExplosionRadius(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:30247 */ {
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
class ConsoleClass56 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass56()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.explosionDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getExplosionDamage();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setExplosionDamage(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass56 consoleObject56;
class ConsoleClass58 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass58()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.explosionForce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getExplosionForce();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setExplosionForce(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:43343 */ {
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
static ConsoleClass58 consoleObject58;
class ConsoleClass59 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass59()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.explosionForceMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getExplosionForceMax();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setExplosionForceMax(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass59 consoleObject59;
class ConsoleClass62 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass62()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.wreckExplosionRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWreckExplosionRadius();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWreckExplosionRadius(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass62 consoleObject62;
class ConsoleClass63 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass63()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.wreckExplosionDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWreckExplosionDamage();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWreckExplosionDamage(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass63 consoleObject63;
class ConsoleClass64 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass64()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.wreckExplosionMaterial";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWreckExplosionMaterial();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWreckExplosionMaterial(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass64 consoleObject64;
class ConsoleClass65 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass65()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.wreckExplosionForce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWreckExplosionForce();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWreckExplosionForce(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass65 consoleObject65;
class ConsoleClass66 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass66()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.wreckExplosionForceMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWreckExplosionForceMax();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWreckExplosionForceMax(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass66 consoleObject66;
class ConsoleClass67 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass67()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.wreckExplosionForceMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWreckExplosionForceMod();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWreckExplosionForceMod(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass67 consoleObject67;
class ConsoleClass70 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass70()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.hpLostWhileUpSideDown";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getHpLostWhileUpSideDown();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setHpLostWhileUpSideDown(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass70 consoleObject70;
class ConsoleClass72 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass72()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.hpLostWhileInWater";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getHpLostWhileInWater();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setHpLostWhileInWater(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass72 consoleObject72;
class ConsoleClass73 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass73()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.hpLostWhileInDeepWater";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getHpLostWhileInDeepWater();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setHpLostWhileInDeepWater(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass73 consoleObject73;
class ConsoleClass74 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass74()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.waterDamageDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWaterDamageDelay();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWaterDamageDelay(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass74 consoleObject74;
class ConsoleClass75 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass75()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.deepWaterDamageDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getDeepWaterDamageDelay();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setDeepWaterDamageDelay(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass75 consoleObject75;
class ConsoleClass76 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass76()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.waterLevel";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWaterLevel();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWaterLevel(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass76 consoleObject76;
class ConsoleClass77 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass77()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.deepWaterLevel";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getDeepWaterLevel();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setDeepWaterLevel(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass77 consoleObject77;
class ConsoleClass79 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass79()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.canBeRepairedWhenWreck";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getCanBeRepairedWhenWreck();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setCanBeRepairedWhenWreck(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass79 consoleObject79;
class ConsoleClass81 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass81()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.timeToStayAsWreck";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getTimeToStayAsWreck();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setTimeToStayAsWreck(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass81 consoleObject81;
class ConsoleClass82 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass82()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.timeToStayAfterDestroyed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getTimeToStayAfterDestroyed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setTimeToStayAfterDestroyed(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass82 consoleObject82;
class ConsoleClass83 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass83()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.alignLastEffectToHitDirection";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getAlignLastEffectToHitDirection();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setAlignLastEffectToHitDirection(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass83 consoleObject83;
class ConsoleClass84 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass84()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.wreckDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getWreckDelay();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setWreckDelay(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass84 consoleObject84;
class ConsoleClass85 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass85()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.hideChildrenOnSpectacularDeath";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getHideChildrenOnSpectacularDeath();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setHideChildrenOnSpectacularDeath(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass85 consoleObject85;
class ConsoleClass86 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass86()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.destroyOnSpectacularDeath";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getDestroyOnSpectacularDeath();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setDestroyOnSpectacularDeath(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass86 consoleObject86;
class ConsoleClass87 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass87()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.canBeDestroyed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getCanBeDestroyed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setCanBeDestroyed(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass87 consoleObject87;
class ConsoleClass88 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass88()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armor.showDamageAsDirt";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IArmorGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->getShowDamageAsDirt();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IArmorGLCompTemplate*>(getActiveTemplateComponent(IID_IArmorGLCompTemplate))->setShowDamageAsDirt(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass88 consoleObject88;
class ConsoleClass95 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass95()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ability.hasHealingAbility";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IAbilityGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IAbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate))->getHasHealingAbility();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IAbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate))->setHasHealingAbility(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:55266 */ {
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
static ConsoleClass95 consoleObject95;
class ConsoleClass96 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass96()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ability.hasRepairingAbility";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IAbilityGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IAbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate))->getHasRepairingAbility();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IAbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate))->setHasRepairingAbility(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass96 consoleObject96;
class ConsoleClass97 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass97()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ability.hasAmmoAbility";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IAbilityGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IAbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate))->getHasAmmoAbility();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IAbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate))->setHasAmmoAbility(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass97 consoleObject97;
class ConsoleClass98 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass98()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ability.radarRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicCompTemplList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IAbilityGLCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<IAbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate))->getRadarRadius();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<IAbilityGLCompTemplate*>(getActiveTemplateComponent(IID_IAbilityGLCompTemplate))->setRadarRadius(argument);
            return 0;
        }
        return 0;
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
static ConsoleClass98 consoleObject98;
}
class GameLogicCompModule : public IModule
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

bool GameLogicCompModule::init()
/* RECON: unverified 33:68271 */ {
    mainConsoleObjects->registerConsoleObjects(gameLogicCompTemplList);
    return true;
}
}
} }
/* RECON: missing 33:10500 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::~ConsoleClass80 */
/* RECON: missing 33:10517 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::getObjectRange */
/* RECON: missing 33:10931 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::isObjectActive */
/* RECON: missing 33:11074 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::executeObjectMethod */
/* RECON: missing 33:11643 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::getObjectRangeAsString */
/* RECON: missing 33:12022 dice::hfe::world::GameLogicCompModule::getRef */
/* RECON: missing 33:12058 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::getObjectRangeAsString */
/* RECON: missing 33:12232 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::executeObjectMethod */
/* RECON: missing 33:12592 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::isObjectActive */
/* RECON: missing 33:12598 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::~ConsoleClass57 */
/* RECON: missing 33:12599 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:12915 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::getObjectRangeAsString */
/* RECON: missing 33:12981 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:13094 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::objectHasRange */
/* RECON: missing 33:13388 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::checkObjectRange */
/* RECON: missing 33:14014 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::objectHasRange */
/* RECON: missing 33:14123 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::setArgFromString */
/* RECON: missing 33:14241 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::checkObjectRange */
/* RECON: missing 33:14278 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::~ConsoleClass104 */
/* RECON: missing 33:14609 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::checkObjectRange */
/* RECON: missing 33:14801 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::executeObjectMethod */
/* RECON: missing 33:15388 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::~ConsoleClass101 */
/* RECON: missing 33:15591 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::getReturnValueAsString */
/* RECON: missing 33:16059 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::executeObjectMethod */
/* RECON: missing 33:17581 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:18101 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::setArgFromString */
/* RECON: missing 33:18247 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::checkObjectRange */
/* RECON: missing 33:18589 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::getObjectRange */
/* RECON: missing 33:19091 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::checkObjectRange */
/* RECON: missing 33:19494 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::getObjectRangeAsString */
/* RECON: missing 33:19716 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::isObjectActive */
/* RECON: missing 33:20821 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::isObjectActive */
/* RECON: missing 33:20961 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::~ConsoleClass101 */
/* RECON: missing 33:21166 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::setArgFromString */
/* RECON: missing 33:21175 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::getReturnValueAsString */
/* RECON: missing 33:21189 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::getObjectRangeAsString */
/* RECON: missing 33:21543 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:22086 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::getObjectRangeAsString */
/* RECON: missing 33:22142 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::objectHasRange */
/* RECON: missing 33:24542 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::checkObjectRange */
/* RECON: missing 33:24546 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:24698 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::getObjectRange */
/* RECON: missing 33:24909 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::~ConsoleClass104 */
/* RECON: missing 33:24924 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::isObjectActive */
/* RECON: missing 33:25416 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::executeObjectMethod */
/* RECON: missing 33:25646 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::~ConsoleClass51 */
/* RECON: missing 33:26293 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:26814 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::isObjectActive */
/* RECON: missing 33:28256 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:28892 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::objectHasRange */
/* RECON: missing 33:29088 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::executeObjectMethod */
/* RECON: missing 33:29588 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::objectHasRange */
/* RECON: missing 33:29854 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::setArgFromString */
/* RECON: missing 33:30359 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::isObjectActive */
/* RECON: missing 33:30467 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::getObjectRange */
/* RECON: missing 33:30644 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:31094 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::getObjectRangeAsString */
/* RECON: missing 33:32637 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::~ConsoleClass54 */
/* RECON: missing 33:32951 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::getObjectRangeAsString */
/* RECON: missing 33:33390 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::getReturnValueAsString */
/* RECON: missing 33:33462 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::objectHasRange */
/* RECON: missing 33:33774 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::getObjectRange */
/* RECON: missing 33:33991 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::getReturnValueAsString */
/* RECON: missing 33:34383 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::checkObjectRange */
/* RECON: missing 33:34419 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::getReturnValueAsString */
/* RECON: missing 33:35608 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::getObjectRangeAsString */
/* RECON: missing 33:35878 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::setArgFromString */
/* RECON: missing 33:36051 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::objectHasRange */
/* RECON: missing 33:36339 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:37077 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::executeObjectMethod */
/* RECON: missing 33:37599 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::getReturnValueAsString */
/* RECON: missing 33:38050 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::isObjectActive */
/* RECON: missing 33:38322 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:38866 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::executeObjectMethod */
/* RECON: missing 33:39399 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::getObjectRangeAsString */
/* RECON: missing 33:39436 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::objectHasRange */
/* RECON: missing 33:39485 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::getObjectRangeAsString */
/* RECON: missing 33:39557 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:41913 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::objectHasRange */
/* RECON: missing 33:42406 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::setArgFromString */
/* RECON: missing 33:42505 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::objectHasRange */
/* RECON: missing 33:42936 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::objectHasRange */
/* RECON: missing 33:43240 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::setArgFromString */
/* RECON: missing 33:43258 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::isObjectActive */
/* RECON: missing 33:43604 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::getObjectRange */
/* RECON: missing 33:44462 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:44793 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::objectHasRange */
/* RECON: missing 33:45524 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::getObjectRange */
/* RECON: missing 33:46526 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::getObjectRange */
/* RECON: missing 33:47097 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::~ConsoleClass57 */
/* RECON: missing 33:47098 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:47721 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::getObjectRangeAsString */
/* RECON: missing 33:47921 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::checkObjectRange */
/* RECON: missing 33:48397 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::executeObjectMethod */
/* RECON: missing 33:48398 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::executeObjectMethod */
/* RECON: missing 33:48711 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::isObjectActive */
/* RECON: missing 33:48927 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::~ConsoleClass80 */
/* RECON: missing 33:49270 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::isObjectActive */
/* RECON: missing 33:49471 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::setArgFromString */
/* RECON: missing 33:49657 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:50423 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::setArgFromString */
/* RECON: missing 33:50729 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::executeObjectMethod */
/* RECON: missing 33:50752 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::~ConsoleClass91 */
/* RECON: missing 33:50789 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::getReturnValueAsString */
/* RECON: missing 33:50870 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::setArgFromString */
/* RECON: missing 33:51240 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::executeObjectMethod */
/* RECON: missing 33:51798 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:52197 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::setArgFromString */
/* RECON: missing 33:52785 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::getObjectRange */
/* RECON: missing 33:53072 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::getReturnValueAsString */
/* RECON: missing 33:53368 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::~ConsoleClass51 */
/* RECON: missing 33:53717 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::executeObjectMethod */
/* RECON: missing 33:53729 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::~ConsoleClass105 */
/* RECON: missing 33:54126 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::getObjectRange */
/* RECON: missing 33:54818 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::checkObjectRange */
/* RECON: missing 33:54819 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::checkObjectRange */
/* RECON: missing 33:55589 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass51::setArgFromString */
/* RECON: missing 33:55645 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::getObjectRangeAsString */
/* RECON: missing 33:55888 dice::hfe::world::GameLogicCompModule::queryInterface */
/* RECON: missing 33:56411 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::getObjectRange */
/* RECON: missing 33:57149 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::isObjectActive */
/* RECON: missing 33:57322 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::executeObjectMethod */
/* RECON: missing 33:58308 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::checkObjectRange */
/* RECON: missing 33:58516 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::isObjectActive */
/* RECON: missing 33:59061 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass104::getReturnValueAsString */
/* RECON: missing 33:59279 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:59630 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::getObjectRange */
/* RECON: missing 33:60139 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::getObjectRangeAsString */
/* RECON: missing 33:60146 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass89::checkObjectRange */
/* RECON: missing 33:60498 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::~ConsoleClass91 */
/* RECON: missing 33:60632 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::isObjectActive */
/* RECON: missing 33:60917 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::setArgFromString */
/* RECON: missing 33:62538 dice::hfe::world::GameLogicCompModule::addRef */
/* RECON: missing 33:62898 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::getReturnValueAsString */
/* RECON: missing 33:62918 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::getReturnValueAsString */
/* RECON: missing 33:63178 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::checkObjectRange */
/* RECON: missing 33:63250 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::getReturnValueAsString */
/* RECON: missing 33:63448 dice::hfe::world::GameLogicCompModule::release */
/* RECON: missing 33:63453 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass57::setArgFromString */
/* RECON: missing 33:63454 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::setArgFromString */
/* RECON: missing 33:63585 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::getReturnValueAsString */
/* RECON: missing 33:64126 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::getObjectRangeAsString */
/* RECON: missing 33:64547 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::getObjectRange */
/* RECON: missing 33:65147 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass90::objectHasRange */
/* RECON: missing 33:66264 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass54::~ConsoleClass54 */
/* RECON: missing 33:66360 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::~ConsoleClass105 */
/* RECON: missing 33:66400 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass103::objectHasRange */
/* RECON: missing 33:66452 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::executeObjectMethod */
/* RECON: missing 33:67051 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::~ConsoleClass60 */
/* RECON: missing 33:67118 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass105::objectHasRange */
/* RECON: missing 33:67135 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass60::getObjectRange */
/* RECON: missing 33:67263 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass101::checkObjectRange */
/* RECON: missing 33:67523 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass80::checkObjectRange */
/* RECON: missing 33:67544 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass92::getReturnValueAsString */
/* RECON: missing 33:67656 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass91::isObjectActive */
/* RECON: missing 33:67955 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass69::getReturnValueAsString */
/* RECON: missing 33:68057 dice::hfe::world::_GLOBAL__N_Game_Objects_GameLogicComp_ModuleGameLogicComp.cppzCEtrd::ConsoleClass102::getObjectRange */
