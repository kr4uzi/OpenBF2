/* RECON: partial 33:8889 */ #line 1 "Game/Objects/Vehicle/ModuleWorldObjTemplVehicle.cpp"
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
class IObjectTemplate;
IObjectTemplate* getActiveTemplate(unsigned int);
extern const unsigned int CID_EngineTemplate;
extern const unsigned int CID_FloatingBundleTemplate;
extern const unsigned int CID_ForceObjectTemplate;
extern const unsigned int CID_LandingGearTemplate;
extern const unsigned int CID_RotorTemplate;
extern const unsigned int CID_SpringTemplate;
extern const unsigned int CID_WingTemplate;
class EngineTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[972];
    float m_differential;
    unsigned char m_unresolved976[4];
    float m_gearUp;
    float m_gearDown;
    unsigned char m_unresolved988[432];
    float m_noPropellerEffectAtSpeed;
    unsigned char m_unresolved1424[4];
    float m_heatIncrement;
    float m_coolingFactor;
    unsigned char m_unresolved1436[4];
    bool m_inverseHeatBar;
    unsigned char m_unresolved1441[23];
    float m_attackSpeed;
    unsigned char m_unresolved1468[4];
    bool m_decreaseAngleToZero;
    unsigned char m_unresolved1473[3];
    float m_spinWhenNoEngineInAir;
    bool m_constantRpm;
    unsigned char m_unresolved1481[3];
    float m_horizontalDampAngle;
    float m_horizontalDampAngleFactor;
    float m_dampHorizontalVel;
    float m_dampHorizontalVelFactor;
    float m_decreaseAngleToZeroVerticalVel;
    float m_decreaseAngleToZeroSpeed;
    float m_airFlowAffect;
    float m_noEffectAtPerpSpeed;
    bool m_canReverse;
    unsigned char m_unresolved1517[3];
    float m_trackTurnLowAmplitude;
    float m_trackTurnLowOffset;
    float m_trackTurnHighAmplitude;
    float m_trackTurnHighOffset;
    float m_trackTurnAcceleration;
    float m_trackTurnSpeed;
    float m_sprintGear1Dampen;
    float m_sprintGear2Dampen;
    float m_sprintGear3Dampen;
    float m_sprintGear4Dampen;
    float m_sprintGear5Dampen;
    float m_dampenSprintRotationalForceInAirMod;
};
class FloatingBundleTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[532];
    float m_waterHeight;
    float m_hullHeight;
    float m_floatMaxLift;
    float m_floatMinLift;
    float m_dragModifier;
    float m_sinkingSpeedMod;
};
class ForceObjectTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[360];
    float force;
    unsigned char m_unresolved364[12];
    float constantForce;
    bool isCounterForce;
    bool useAbsoluteDirection;
    unsigned char m_unresolved382[2];
    float startDelay;
    bool onlyWhenOccupied;
};
class LandingGearTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[532];
    float m_gearDownHeight;
    float m_gearUpHeight;
    float m_gearDownSpeed;
    float m_gearUpSpeed;
    float m_gearUpDelay;
    float m_gearDownDelay;
    bool m_invertGear;
};
class RotorTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[380];
    float m_changeLodAt;
    unsigned char m_unresolved384[8];
    float m_rotationSpeedMod;
    float m_rotationSpeedModBlur;
};
class SpringTemplate
{
public:
    float getDamping() const;
    float getStrength() const;
    void setDamping(float);
    void setStrength(float);
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[412];
    bool m_rotateUV;
    bool m_fixAxisSpring;
};
class WingTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[532];
    float m_wingLift;
    float m_flapLift;
    float m_pitchOffset;
    unsigned char m_unresolved544[24];
    float m_startDelay;
};


namespace {
static std::list<ConsoleObject*> objTemplVehicleList;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCPhysicsSetConsoleClassDefaults("ObjectTemplate", 2, 1);
class ConsoleClass57 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass57()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "engineType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:22247 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:22342 */ {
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
static ConsoleClass57 consoleObject57;
class ConsoleClass58 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass58()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "torque";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:53198 */ {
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
        m_functionName = "differential";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_differential;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_differential = argument;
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
class ConsoleClass60 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass60()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "numberOfGears";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass60 consoleObject60;
class ConsoleClass61 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass61()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gearUp";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_gearUp;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_gearUp = argument;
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
static ConsoleClass61 consoleObject61;
class ConsoleClass62 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass62()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gearDown";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_gearDown;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_gearDown = argument;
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
        m_functionName = "gearChangeTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
class ConsoleClass65 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass65()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "noPropellerEffectAtSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_noPropellerEffectAtSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_noPropellerEffectAtSpeed = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:64987 */ {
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
        m_functionName = "heatIncrement";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_heatIncrement;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_heatIncrement = argument;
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
        m_functionName = "coolingFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_coolingFactor;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_coolingFactor = argument;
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
class ConsoleClass68 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass68()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "inverseHeatBar";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_inverseHeatBar;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_inverseHeatBar = argument;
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
static ConsoleClass68 consoleObject68;
class ConsoleClass72 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass72()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "propRotAxis";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass72 consoleObject72;
class ConsoleClass76 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass76()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "accumulate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass76 consoleObject76;
class ConsoleClass77 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass77()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "pureRotational";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass77 consoleObject77;
class ConsoleClass78 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass78()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "horizontalSpeedMagnifier";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass78 consoleObject78;
class ConsoleClass79 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass79()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "defaultAngleOfAttack";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass79 consoleObject79;
class ConsoleClass80 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass80()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxAngleOfAttack";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass80 consoleObject80;
class ConsoleClass81 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass81()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "attackSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_attackSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_attackSpeed = argument;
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
        m_functionName = "horizontalDampAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_horizontalDampAngle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_horizontalDampAngle = argument;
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
        m_functionName = "horizontalDampAngleFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_horizontalDampAngleFactor;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_horizontalDampAngleFactor = argument;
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
static ConsoleClass83 consoleObject83;
class ConsoleClass84 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass84()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "constantRpm";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_constantRpm;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_constantRpm = argument;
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
static ConsoleClass84 consoleObject84;
class ConsoleClass85 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass85()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "spinWhenNoEngineInAir";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_spinWhenNoEngineInAir;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_spinWhenNoEngineInAir = argument;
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
static ConsoleClass85 consoleObject85;
class ConsoleClass86 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass86()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dampHorizontalVel";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_dampHorizontalVel;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_dampHorizontalVel = argument;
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
static ConsoleClass86 consoleObject86;
class ConsoleClass87 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass87()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dampHorizontalVelFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_dampHorizontalVelFactor;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_dampHorizontalVelFactor = argument;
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
static ConsoleClass87 consoleObject87;
class ConsoleClass88 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass88()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "decreaseAngleToZero";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZero;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZero = argument;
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
static ConsoleClass88 consoleObject88;
class ConsoleClass89 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass89()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "decreaseAngleToZeroVerticalVel";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZeroVerticalVel;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZeroVerticalVel = argument;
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
static ConsoleClass89 consoleObject89;
class ConsoleClass90 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass90()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "decreaseAngleToZeroSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZeroSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_decreaseAngleToZeroSpeed = argument;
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
static ConsoleClass90 consoleObject90;
class ConsoleClass91 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass91()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "airFlowAffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_airFlowAffect;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_airFlowAffect = argument;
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
static ConsoleClass91 consoleObject91;
class ConsoleClass92 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass92()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "noEffectAtPerpSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_noEffectAtPerpSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_noEffectAtPerpSpeed = argument;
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
static ConsoleClass92 consoleObject92;
class ConsoleClass93 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass93()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "canReverse";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_canReverse;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_canReverse = argument;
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
static ConsoleClass93 consoleObject93;
class ConsoleClass94 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass94()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "trackTurnLowAmplitude";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnLowAmplitude;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnLowAmplitude = argument;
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
static ConsoleClass94 consoleObject94;
class ConsoleClass95 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass95()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "trackTurnLowOffset";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnLowOffset;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnLowOffset = argument;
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
static ConsoleClass95 consoleObject95;
class ConsoleClass96 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass96()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "trackTurnHighAmplitude";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnHighAmplitude;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnHighAmplitude = argument;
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
static ConsoleClass96 consoleObject96;
class ConsoleClass97 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass97()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "trackTurnHighOffset";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnHighOffset;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnHighOffset = argument;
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
static ConsoleClass97 consoleObject97;
class ConsoleClass98 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass98()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "trackTurnAcceleration";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnAcceleration;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnAcceleration = argument;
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
static ConsoleClass98 consoleObject98;
class ConsoleClass99 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass99()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "trackTurnSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_trackTurnSpeed = argument;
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
static ConsoleClass99 consoleObject99;
class ConsoleClass100 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass100()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "audio.newStyleAudio";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass100 consoleObject100;
class ConsoleClass101 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass101()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "audio.transformationRelativeRoot";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass101 consoleObject101;
class ConsoleClass105 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass105()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintGear1Dampen";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear1Dampen;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear1Dampen = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:18603 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:30166 */ {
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
static ConsoleClass105 consoleObject105;
class ConsoleClass106 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass106()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintGear2Dampen";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear2Dampen;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear2Dampen = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:54994 */ {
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
static ConsoleClass106 consoleObject106;
class ConsoleClass107 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass107()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintGear3Dampen";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear3Dampen;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear3Dampen = argument;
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
static ConsoleClass107 consoleObject107;
class ConsoleClass108 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass108()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintGear4Dampen";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear4Dampen;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear4Dampen = argument;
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
static ConsoleClass108 consoleObject108;
class ConsoleClass109 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass109()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintGear5Dampen";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear5Dampen;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_sprintGear5Dampen = argument;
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
static ConsoleClass109 consoleObject109;
class ConsoleClass110 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass110()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dampenSprintRotationalForceInAirMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_dampenSprintRotationalForceInAirMod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EngineTemplate*>(getActiveTemplate(CID_EngineTemplate))->m_dampenSprintRotationalForceInAirMod = argument;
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
static ConsoleClass110 consoleObject110;
class ConsoleClass112 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass112()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.minRpm";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass112 consoleObject112;
class ConsoleClass113 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass113()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.maxRpm";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass113 consoleObject113;
class ConsoleClass114 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass114()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.useClutchedTorque";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass114 consoleObject114;
class ConsoleClass115 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass115()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelInertia";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass115 consoleObject115;
class ConsoleClass116 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass116()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.engineFeedbackMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass116 consoleObject116;
class ConsoleClass117 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass117()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.brakeTorque";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass117 consoleObject117;
class ConsoleClass118 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass118()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.engineBrakeTorque";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass118 consoleObject118;
class ConsoleClass119 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass119()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.frictionTorque";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass119 consoleObject119;
class ConsoleClass120 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass120()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.frictionMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass120 consoleObject120;
class ConsoleClass121 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass121()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.slopeTorqueMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass121 consoleObject121;
class ConsoleClass123 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass123()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLongFrictionMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass123 consoleObject123;
class ConsoleClass124 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass124()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLongDriveFrictionMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass124 consoleObject124;
class ConsoleClass125 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass125()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLongPeakAt";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass125 consoleObject125;
class ConsoleClass126 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass126()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLongMinDynamicFriction";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass126 consoleObject126;
class ConsoleClass127 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass127()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLongScale";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass127 consoleObject127;
class ConsoleClass129 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass129()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLatFrictionMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass129 consoleObject129;
class ConsoleClass130 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass130()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLatDriveFrictionMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass130 consoleObject130;
class ConsoleClass131 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass131()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLatPeakAt";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass131 consoleObject131;
class ConsoleClass132 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass132()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLatMinDynamicFriction";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass132 consoleObject132;
class ConsoleClass133 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass133()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "newCar2.wheelLatScale";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EngineTemplate) != 0; }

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
static ConsoleClass133 consoleObject133;
class ConsoleClass140 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass140()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "strength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpringTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate))->getStrength();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate))->setStrength(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:68206 */ {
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
static ConsoleClass140 consoleObject140;
class ConsoleClass141 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass141()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damping";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpringTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate))->getDamping();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate))->setDamping(argument);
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
static ConsoleClass141 consoleObject141;
class ConsoleClass142 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass142()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "rotateUV";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpringTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate))->m_rotateUV;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate))->m_rotateUV = argument;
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
static ConsoleClass142 consoleObject142;
class ConsoleClass143 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass143()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fixAxisSpring";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpringTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate))->m_fixAxisSpring;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpringTemplate*>(getActiveTemplate(CID_SpringTemplate))->m_fixAxisSpring = argument;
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
static ConsoleClass143 consoleObject143;
class ConsoleClass148 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass148()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "waterHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_FloatingBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_waterHeight;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_waterHeight = argument;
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
static ConsoleClass148 consoleObject148;
class ConsoleClass149 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass149()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hullHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_FloatingBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_hullHeight;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_hullHeight = argument;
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
static ConsoleClass149 consoleObject149;
class ConsoleClass150 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass150()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "floatMaxLift";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_FloatingBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_floatMaxLift;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_floatMaxLift = argument;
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
static ConsoleClass150 consoleObject150;
class ConsoleClass151 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass151()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "floatMinLift";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_FloatingBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_floatMinLift;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_floatMinLift = argument;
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
static ConsoleClass151 consoleObject151;
class ConsoleClass152 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass152()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dragModifier";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_FloatingBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_dragModifier;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_dragModifier = argument;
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
static ConsoleClass152 consoleObject152;
class ConsoleClass153 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass153()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sinkingSpeedMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_FloatingBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_sinkingSpeedMod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<FloatingBundleTemplate*>(getActiveTemplate(CID_FloatingBundleTemplate))->m_sinkingSpeedMod = argument;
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
static ConsoleClass153 consoleObject153;
class ConsoleClass159 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass159()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gearDownHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LandingGearTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearDownHeight;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearDownHeight = argument;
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
static ConsoleClass159 consoleObject159;
class ConsoleClass160 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass160()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gearUpHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LandingGearTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearUpHeight;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearUpHeight = argument;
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
static ConsoleClass160 consoleObject160;
class ConsoleClass161 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass161()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gearDownSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LandingGearTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearDownSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearDownSpeed = argument;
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
static ConsoleClass161 consoleObject161;
class ConsoleClass162 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass162()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gearUpSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LandingGearTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearUpSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearUpSpeed = argument;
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
static ConsoleClass162 consoleObject162;
class ConsoleClass163 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass163()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gearDownDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LandingGearTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearDownDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearDownDelay = argument;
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
static ConsoleClass163 consoleObject163;
class ConsoleClass164 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass164()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gearUpDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LandingGearTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearUpDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_gearUpDelay = argument;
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
static ConsoleClass164 consoleObject164;
class ConsoleClass165 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass165()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "invertGear";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LandingGearTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_invertGear;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LandingGearTemplate*>(getActiveTemplate(CID_LandingGearTemplate))->m_invertGear = argument;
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
static ConsoleClass165 consoleObject165;
class ConsoleClass166 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass166()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "debugForceGearUp";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LandingGearTemplate) != 0; }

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
static ConsoleClass166 consoleObject166;
class ConsoleClass171 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass171()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "changeLodAt";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotorTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotorTemplate*>(getActiveTemplate(CID_RotorTemplate))->m_changeLodAt;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotorTemplate*>(getActiveTemplate(CID_RotorTemplate))->m_changeLodAt = argument;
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
static ConsoleClass171 consoleObject171;
class ConsoleClass172 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass172()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "tolerance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotorTemplate) != 0; }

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
static ConsoleClass172 consoleObject172;
class ConsoleClass174 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass174()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "rotationSpeedMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotorTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotorTemplate*>(getActiveTemplate(CID_RotorTemplate))->m_rotationSpeedMod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotorTemplate*>(getActiveTemplate(CID_RotorTemplate))->m_rotationSpeedMod = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:26309 */ {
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
static ConsoleClass174 consoleObject174;
class ConsoleClass175 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass175()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "rotationSpeedModBlur";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotorTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotorTemplate*>(getActiveTemplate(CID_RotorTemplate))->m_rotationSpeedModBlur;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotorTemplate*>(getActiveTemplate(CID_RotorTemplate))->m_rotationSpeedModBlur = argument;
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
static ConsoleClass175 consoleObject175;
class ConsoleClass176 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass176()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "rotationAxle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotorTemplate) != 0; }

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
static ConsoleClass176 consoleObject176;
class ConsoleClass191 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass191()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "pitchOffset";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_WingTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate))->m_pitchOffset;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate))->m_pitchOffset = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:40687 */ {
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
class ConsoleClass193 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass193()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "wingLift";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_WingTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate))->m_wingLift;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate))->m_wingLift = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:33784 */ {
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
static ConsoleClass193 consoleObject193;
class ConsoleClass194 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass194()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "flapLift";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_WingTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate))->m_flapLift;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate))->m_flapLift = argument;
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
static ConsoleClass194 consoleObject194;
class ConsoleClass195 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass195()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "liftRegulated";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_WingTemplate) != 0; }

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
static ConsoleClass195 consoleObject195;
class ConsoleClass196 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass196()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "regulateToLift";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_WingTemplate) != 0; }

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
static ConsoleClass196 consoleObject196;
class ConsoleClass197 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass197()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "wingToRegulatorRatio";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_WingTemplate) != 0; }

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
static ConsoleClass197 consoleObject197;
class ConsoleClass198 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass198()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_WingTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate))->m_startDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<WingTemplate*>(getActiveTemplate(CID_WingTemplate))->m_startDelay = argument;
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
static ConsoleClass198 consoleObject198;
class ConsoleClass203 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass203()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "force";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ForceObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->force;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->force = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:30016 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:43056 */ {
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
static ConsoleClass203 consoleObject203;
class ConsoleClass205 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass205()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "constantForce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ForceObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->constantForce;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->constantForce = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:51088 */ {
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
static ConsoleClass205 consoleObject205;
class ConsoleClass206 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass206()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isCounterForce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ForceObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->isCounterForce;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->isCounterForce = argument;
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
static ConsoleClass206 consoleObject206;
class ConsoleClass207 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass207()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "useAbsoluteDirection";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ForceObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->useAbsoluteDirection;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->useAbsoluteDirection = argument;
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
static ConsoleClass207 consoleObject207;
class ConsoleClass208 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass208()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "onlyWhenOccupied";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ForceObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->onlyWhenOccupied;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->onlyWhenOccupied = argument;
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
static ConsoleClass208 consoleObject208;
class ConsoleClass209 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass209()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ForceObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->startDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ForceObjectTemplate*>(getActiveTemplate(CID_ForceObjectTemplate))->startDelay = argument;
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
static ConsoleClass209 consoleObject209;
static SetConsoleClassDefaults SoundfullAccessSetConsoleClassDefaults("Sound", 2, 0);
class ConsoleClass213 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass213()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultStaticObjectName;
        m_functionName = "startEngines";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = false;
        objTemplVehicleList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return true; }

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
static ConsoleClass213 consoleObject213;
}
class GameLogicObjTemplVehicleModule : public IModule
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

bool GameLogicObjTemplVehicleModule::close()
/* RECON: unverified 33:57003 */ {
    mainConsoleObjects->unregisterConsoleObjects(objTemplVehicleList);
    return true;
}
}
} }
/* RECON: missing 33:10687 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::~ConsoleClass204 */
/* RECON: missing 33:11073 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::isObjectActive */
/* RECON: missing 33:11125 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::~ConsoleClass70 */
/* RECON: missing 33:11165 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::setArgFromString */
/* RECON: missing 33:11438 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::executeObjectMethod */
/* RECON: missing 33:11448 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::~ConsoleClass181 */
/* RECON: missing 33:11999 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::executeObjectMethod */
/* RECON: missing 33:12743 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:12832 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass63::executeObjectMethod */
/* RECON: missing 33:14089 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::checkObjectRange */
/* RECON: missing 33:14164 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass79::executeObjectMethod */
/* RECON: missing 33:14524 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass127::executeObjectMethod */
/* RECON: missing 33:14689 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass77::executeObjectMethod */
/* RECON: missing 33:15017 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass133::executeObjectMethod */
/* RECON: missing 33:15431 dice::hfe::world::GameLogicObjTemplVehicleModule::getRef */
/* RECON: missing 33:15998 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::isObjectActive */
/* RECON: missing 33:16392 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::objectHasRange */
/* RECON: missing 33:16550 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::~ConsoleClass204 */
/* RECON: missing 33:16736 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::executeObjectMethod */
/* RECON: missing 33:17280 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:17724 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::isObjectActive */
/* RECON: missing 33:17773 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::getObjectRange */
/* RECON: missing 33:18185 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass130::executeObjectMethod */
/* RECON: missing 33:18196 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::getReturnValueAsString */
/* RECON: missing 33:18432 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::setArgFromString */
/* RECON: missing 33:18441 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::objectHasRange */
/* RECON: missing 33:19309 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::~ConsoleClass64 */
/* RECON: missing 33:19448 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::getObjectRange */
/* RECON: missing 33:20095 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::getObjectRange */
/* RECON: missing 33:20526 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::getObjectRange */
/* RECON: missing 33:20570 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::setArgFromString */
/* RECON: missing 33:20852 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass76::executeObjectMethod */
/* RECON: missing 33:21119 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::getObjectRange */
/* RECON: missing 33:21192 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass166::executeObjectMethod */
/* RECON: missing 33:21200 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass123::executeObjectMethod */
/* RECON: missing 33:21817 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::getReturnValueAsString */
/* RECON: missing 33:21970 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::isObjectActive */
/* RECON: missing 33:22056 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass115::executeObjectMethod */
/* RECON: missing 33:22187 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass117::executeObjectMethod */
/* RECON: missing 33:23134 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:23345 dice::hfe::world::GameLogicObjTemplVehicleModule::queryInterface */
/* RECON: missing 33:23541 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:23719 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass57::executeObjectMethod */
/* RECON: missing 33:23867 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::setArgFromString */
/* RECON: missing 33:24679 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::~ConsoleClass192 */
/* RECON: missing 33:25028 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass78::executeObjectMethod */
/* RECON: missing 33:25451 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::getReturnValueAsString */
/* RECON: missing 33:25484 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:25578 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::isObjectActive */
/* RECON: missing 33:25717 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass129::executeObjectMethod */
/* RECON: missing 33:25809 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::~ConsoleClass202 */
/* RECON: missing 33:26025 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass195::executeObjectMethod */
/* RECON: missing 33:26096 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::getObjectRangeAsString */
/* RECON: missing 33:26238 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::checkObjectRange */
/* RECON: missing 33:26690 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::setArgFromString */
/* RECON: missing 33:26729 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::getObjectRangeAsString */
/* RECON: missing 33:26807 dice::hfe::world::GameLogicObjTemplVehicleModule::release */
/* RECON: missing 33:26861 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::getObjectRangeAsString */
/* RECON: missing 33:27192 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass120::executeObjectMethod */
/* RECON: missing 33:27495 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::checkObjectRange */
/* RECON: missing 33:27943 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::getObjectRange */
/* RECON: missing 33:28103 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::objectHasRange */
/* RECON: missing 33:28986 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass172::executeObjectMethod */
/* RECON: missing 33:29252 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:29298 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::isObjectActive */
/* RECON: missing 33:29605 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::getObjectRangeAsString */
/* RECON: missing 33:29643 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass114::executeObjectMethod */
/* RECON: missing 33:29769 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::checkObjectRange */
/* RECON: missing 33:30078 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass112::executeObjectMethod */
/* RECON: missing 33:30587 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::~ConsoleClass173 */
/* RECON: missing 33:31073 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass100::executeObjectMethod */
/* RECON: missing 33:31186 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::getReturnValueAsString */
/* RECON: missing 33:31281 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::~ConsoleClass70 */
/* RECON: missing 33:31875 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::setArgFromString */
/* RECON: missing 33:32379 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass72::executeObjectMethod */
/* RECON: missing 33:32570 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass80::executeObjectMethod */
/* RECON: missing 33:32582 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:34022 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::getReturnValueAsString */
/* RECON: missing 33:34210 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::executeObjectMethod */
/* RECON: missing 33:34993 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::getReturnValueAsString */
/* RECON: missing 33:35128 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::isObjectActive */
/* RECON: missing 33:35208 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass60::executeObjectMethod */
/* RECON: missing 33:35447 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::executeObjectMethod */
/* RECON: missing 33:35558 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::executeObjectMethod */
/* RECON: missing 33:35563 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:35746 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::setArgFromString */
/* RECON: missing 33:36435 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass197::executeObjectMethod */
/* RECON: missing 33:36955 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::getReturnValueAsString */
/* RECON: missing 33:37520 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::~ConsoleClass139 */
/* RECON: missing 33:37552 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::isObjectActive */
/* RECON: missing 33:37676 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass118::executeObjectMethod */
/* RECON: missing 33:38315 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::getObjectRangeAsString */
/* RECON: missing 33:38714 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass116::executeObjectMethod */
/* RECON: missing 33:39370 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::getReturnValueAsString */
/* RECON: missing 33:39500 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::getReturnValueAsString */
/* RECON: missing 33:39591 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::getObjectRangeAsString */
/* RECON: missing 33:39602 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::~ConsoleClass181 */
/* RECON: missing 33:39708 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass101::executeObjectMethod */
/* RECON: missing 33:39807 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass113::executeObjectMethod */
/* RECON: missing 33:39905 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::checkObjectRange */
/* RECON: missing 33:39924 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::objectHasRange */
/* RECON: missing 33:40266 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass132::executeObjectMethod */
/* RECON: missing 33:40497 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::checkObjectRange */
/* RECON: missing 33:40577 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::objectHasRange */
/* RECON: missing 33:40940 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::executeObjectMethod */
/* RECON: missing 33:41095 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::getObjectRangeAsString */
/* RECON: missing 33:41548 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::getObjectRangeAsString */
/* RECON: missing 33:41562 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::executeObjectMethod */
/* RECON: missing 33:42431 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass213::executeObjectMethod */
/* RECON: missing 33:42728 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::~ConsoleClass139 */
/* RECON: missing 33:43366 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::isObjectActive */
/* RECON: missing 33:43497 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::isObjectActive */
/* RECON: missing 33:43897 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::executeObjectMethod */
/* RECON: missing 33:44480 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::getObjectRangeAsString */
/* RECON: missing 33:46694 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::getObjectRange */
/* RECON: missing 33:47167 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::executeObjectMethod */
/* RECON: missing 33:47339 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::getReturnValueAsString */
/* RECON: missing 33:48888 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::objectHasRange */
/* RECON: missing 33:49477 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass131::executeObjectMethod */
/* RECON: missing 33:49586 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::objectHasRange */
/* RECON: missing 33:49872 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass176::executeObjectMethod */
/* RECON: missing 33:50594 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::checkObjectRange */
/* RECON: missing 33:50670 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::getObjectRange */
/* RECON: missing 33:51003 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::~ConsoleClass173 */
/* RECON: missing 33:51292 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::executeObjectMethod */
/* RECON: missing 33:51498 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass125::executeObjectMethod */
/* RECON: missing 33:51752 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::getObjectRangeAsString */
/* RECON: missing 33:52088 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::checkObjectRange */
/* RECON: missing 33:53341 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::~ConsoleClass64 */
/* RECON: missing 33:53790 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::objectHasRange */
/* RECON: missing 33:53823 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::getReturnValueAsString */
/* RECON: missing 33:54155 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::executeObjectMethod */
/* RECON: missing 33:54701 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::objectHasRange */
/* RECON: missing 33:56005 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::~ConsoleClass192 */
/* RECON: missing 33:56569 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::objectHasRange */
/* RECON: missing 33:56889 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass58::executeObjectMethod */
/* RECON: missing 33:57168 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::getObjectRange */
/* RECON: missing 33:57784 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass124::executeObjectMethod */
/* RECON: missing 33:58254 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::setArgFromString */
/* RECON: missing 33:58272 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass64::setArgFromString */
/* RECON: missing 33:58415 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass204::setArgFromString */
/* RECON: missing 33:59160 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::isObjectActive */
/* RECON: missing 33:61355 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::getObjectRangeAsString */
/* RECON: missing 33:61734 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass119::executeObjectMethod */
/* RECON: missing 33:62094 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::~ConsoleClass202 */
/* RECON: missing 33:62140 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:62211 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass139::checkObjectRange */
/* RECON: missing 33:62348 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass192::setArgFromString */
/* RECON: missing 33:62430 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass121::executeObjectMethod */
/* RECON: missing 33:62887 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass138::checkObjectRange */
/* RECON: missing 33:62891 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:62914 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass70::getObjectRangeAsString */
/* RECON: missing 33:63559 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass173::checkObjectRange */
/* RECON: missing 33:64274 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::setArgFromString */
/* RECON: missing 33:64336 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass126::executeObjectMethod */
/* RECON: missing 33:64599 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass196::executeObjectMethod */
/* RECON: missing 33:64727 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::getObjectRange */
/* RECON: missing 33:65321 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:65420 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::objectHasRange */
/* RECON: missing 33:65477 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass103::checkObjectRange */
/* RECON: missing 33:66901 dice::hfe::world::GameLogicObjTemplVehicleModule::addRef */
/* RECON: missing 33:67036 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:67131 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:67244 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass102::getObjectRange */
/* RECON: missing 33:67550 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::isObjectActive */
/* RECON: missing 33:67582 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass181::getReturnValueAsString */
/* RECON: missing 33:67585 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass69::~ConsoleClass69 */
/* RECON: missing 33:67833 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::getObjectRange */
/* RECON: missing 33:68230 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:68311 dice::hfe::world::_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc::ConsoleClass202::objectHasRange */
