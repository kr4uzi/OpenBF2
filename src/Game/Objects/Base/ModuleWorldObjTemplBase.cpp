/* RECON: partial 33:7456 */ #line 1 "Game/Objects/Base/ModuleWorldObjTemplBase.cpp"
#include <string>
#include <utility>
#include <sstream>
#include <iostream>
#include <list>
#include <vector>
#include <cstdio>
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
extern const unsigned int CID_BundleTemplate;
extern const unsigned int CID_CameraTemplate;
extern const unsigned int CID_DynamicBundleTemplate;
extern const unsigned int CID_EntryPointTemplate;
extern const unsigned int CID_FreeCameraTemplate;
extern const unsigned int CID_LightSourceTemplate;
extern const unsigned int CID_ObjectTemplate;
extern const unsigned int CID_OverheadCameraTemplate;
extern const unsigned int CID_RotationalBundleTemplate;
extern const unsigned int CID_SimpleObjectTemplate;
class BundleTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[377];
    bool m_killHeatSeekingMissile;
};
class CameraTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[532];
    int m_pcoId;
    unsigned char m_unresolved536[4];
    int m_cameraId;
    bool m_CVMInside;
    bool m_CVMChase;
    bool m_CVMFlyBy;
    bool m_CVMTrace;
    bool m_CVMExternTrace;
    bool m_CVMFrontChase;
    bool m_CVMNose;
    unsigned char m_unresolved551[13];
    bool m_toggleMouseLook;
    unsigned char m_unresolved565[3];
    float m_followStiffness;
    float m_chaseDistance;
    float m_chaseAngle;
    unsigned char m_unresolved580[12];
    float m_cameraSwayRodLength;
    float m_cameraSwaySensitivity;
    unsigned char m_unresolved600[16];
    float m_cameraSwaySpringStrength;
    float m_cameraSwaySpringDamping;
    unsigned char m_unresolved624[80];
    float m_cameraShakeSensitivity;
    float m_cameraShakeStartSpeed;
    float m_cameraShakeMaxSpeed;
    float m_bounceLength;
    float m_bounceSensitivity;
    float m_bounceStrength;
    float m_bounceDamping;
    float m_worldFOV;
    float m_insideFOV;
    bool m_allowInsideDynamicLights;
    bool m_allowInsideStaticSun;
    unsigned char m_unresolved742[38];
    float m_insideDamageFrequency;
    float m_insideDamageThreshold;
    unsigned char m_unresolved788[12];
    int m_cockpitLod;
    int m_cockpitSubGeom;
};
class DynamicBundleTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[380];
    float respawnDelay;
};
class LightSourceTemplate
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
    virtual void unresolvedSlot11();
    virtual void unresolvedSlot12();
    virtual void unresolvedSlot13();
    virtual void unresolvedSlot14();
    virtual void unresolvedSlot15();
    virtual void unresolvedSlot16();
    virtual void unresolvedSlot17();
    virtual void unresolvedSlot18();
    virtual void unresolvedSlot19();
    virtual void unresolvedSlot20();
    virtual void unresolvedSlot21();
    virtual void unresolvedSlot22();
    virtual void unresolvedSlot23();
    virtual void unresolvedSlot24();
    virtual void unresolvedSlot25();
    virtual void unresolvedSlot26();
    virtual void unresolvedSlot27();
    virtual void unresolvedSlot28();
    virtual void unresolvedSlot29();
    virtual void unresolvedSlot30();
    virtual void unresolvedSlot31();
    virtual void unresolvedSlot32();
    virtual void unresolvedSlot33();
    virtual void unresolvedSlot34();
    virtual void unresolvedSlot35();
    virtual void unresolvedSlot36();
    virtual void unresolvedSlot37();
    virtual void unresolvedSlot38();
    virtual void unresolvedSlot39();
    virtual void unresolvedSlot40();
    virtual void unresolvedSlot41();
    virtual void unresolvedSlot42();
    virtual void unresolvedSlot43();
    virtual void unresolvedSlot44();
    virtual void unresolvedSlot45();
    virtual void unresolvedSlot46();
    virtual void unresolvedSlot47();
    virtual void unresolvedSlot48();
    virtual void unresolvedSlot49();
    virtual void unresolvedSlot50();
    virtual void unresolvedSlot51();
    virtual void unresolvedSlot52();
    virtual void unresolvedSlot53();
    virtual void unresolvedSlot54();
    virtual void unresolvedSlot55();
    virtual void unresolvedSlot56();
    virtual void unresolvedSlot57();
    virtual void unresolvedSlot58();
    virtual void unresolvedSlot59();
    virtual void unresolvedSlot60();
    virtual void setIsDynamic(bool);
    virtual bool getIsDynamic() const;
    virtual void setCastsStaticShadow(bool);
    virtual bool getCastsStaticShadow() const;
    virtual void setCastsDynamicShadow(bool);
    virtual bool getCastsDynamicShadow() const;
    virtual void setSelfLights(bool);
    virtual bool getSelfLights() const;
    virtual void setSelfShadows(bool);
    virtual bool getSelfShadows() const;
    virtual void setSupportsPerVertex(bool);
    virtual bool getSupportsPerVertex() const;
    virtual void setSupportsPerPixel(bool);
    virtual bool getSupportsPerPixel() const;
    virtual void setSupportsGlow(bool);
    virtual bool getSupportsGlow();
    virtual void setSupportsEmitter(bool);
    virtual bool getSupportsEmitter();
    virtual void setAffectLightmappedObjects(bool);
    virtual bool getAffectLightmappedObjects() const;
    virtual void setAffectingType(int);
    virtual int getAffectingType() const;
    virtual void unresolvedSlot83();
    virtual void unresolvedSlot84();
    virtual void setAttenuationRange1(float);
    virtual float getAttenuationRange1() const;
    virtual void setAttenuationRange2(float);
    virtual float getAttenuationRange2() const;
    virtual void unresolvedSlot89();
    virtual void unresolvedSlot90();
    virtual void unresolvedSlot91();
    virtual void unresolvedSlot92();
    virtual void setHDRIntensity(float);
    virtual float getHDRIntensity() const;
    virtual void setConeAngle1(float);
    virtual float getConeAngle1() const;
    virtual void setConeAngle2(float);
    virtual float getConeAngle2() const;
    virtual void unresolvedSlot99();
    virtual void unresolvedSlot100();
    virtual void setProjectorFov(float);
    virtual float getProjectorFov() const;
    virtual void setProjectorAspect(float);
    virtual float getProjectorAspect() const;
    virtual void setProjectorNear(float);
    virtual float getProjectorNear() const;
    virtual void setProjectorFar(float);
    virtual float getProjectorFar() const;
    virtual void setProjectorApplyMask(bool);
    virtual bool getProjectorApplyMask() const;
    virtual void unresolvedSlot111();
    virtual void unresolvedSlot112();
    virtual void setFov(float);
    virtual float getFov() const;
    virtual void setObjectShadows(bool);
    virtual bool getObjectShadows() const;
    virtual void setShadowIntensity(float);
    virtual float getShadowIntensity() const;
    virtual void setSoftness(float);
    virtual float getSoftness() const;
    virtual void setIntensity(float);
    virtual float getIntensity() const;
    virtual void unresolvedSlot123();
    virtual void unresolvedSlot124();
    virtual void setFlicker(float);
    virtual float getFlicker() const;
    virtual void setEnabled(bool);
    virtual bool getEnabled() const;
};
class ObjectTemplate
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
    virtual void unresolvedSlot11();
    virtual void unresolvedSlot12();
    virtual void unresolvedSlot13();
    virtual void unresolvedSlot14();
    virtual void unresolvedSlot15();
    virtual void unresolvedSlot16();
    virtual void unresolvedSlot17();
    virtual void unresolvedSlot18();
    virtual void unresolvedSlot19();
    virtual void unresolvedSlot20();
    virtual void unresolvedSlot21();
    virtual void unresolvedSlot22();
    virtual void unresolvedSlot23();
    virtual void unresolvedSlot24();
    virtual void unresolvedSlot25();
    virtual void unresolvedSlot26();
    virtual void unresolvedSlot27();
    virtual void setCullRadiusScale(float);
    virtual float getCullRadiusScale() const;
};
class OverheadCameraTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[388];
    float m_speed;
    float m_height;
};
class RotationalBundleTemplate
{
public:
    bool getRememberExcessInput() const;
    float getLesserYawAtSpeed() const;
    void setLesserYawAtSpeed(float);
    void setRememberExcessInput(bool);
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[488];
    bool m_automaticReset;
    bool m_snapToZeroOnNoInput;
    bool m_useDeAcceleration;
    bool m_restoreRotationOnExit;
    bool m_automaticYawStabilization;
    bool m_automaticPitchStabilization;
    unsigned char m_unresolved494[6];
    bool m_startAutoRotateOnEnter;
    bool m_debugAutoRotate;
    unsigned char m_unresolved502[26];
    bool m_capMaxSpeed;
};
class SimpleObjectTemplate
{
public:
    float getTreeCollisionDiameter() const;
    void setTreeCollisionDiameter(float);
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[64];
    float m_drag;
    unsigned char m_unresolved68[24];
    float m_mass;
    unsigned char m_unresolved96[36];
    float m_gravityModifier;
    float m_floaterMod;
    unsigned char m_unresolved140[28];
    int m_otherCollisionLod;
    unsigned char m_unresolved172[16];
    int m_physicsFrequency;
    unsigned int m_collisionGroups;
    unsigned char m_unresolved196[32];
    bool m_animatedUVTranslation;
    unsigned char m_unresolved229[27];
    int m_animatedUVTranslationIndex;
    bool m_animatedUVTranslationReverse;
    unsigned char m_unresolved261[11];
    int m_animatedUVRotationIndex;
    float m_animatedUVRotationRadius;
    bool m_animatedUVRotationReverse;
    bool m_rotateAsAnimatedUV;
    unsigned char m_unresolved282[6];
    bool m_rotateAsAnimatedUVReverse;
    unsigned char m_unresolved289[31];
    float m_handleCollisionSpeed;
};


namespace {
static std::list<ConsoleObject*> gameLogicObjTemplBaseList;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCDefaultSetConsoleClassDefaults("ObjectTemplate", 2, 0);
class ConsoleClass73 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass73()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cullRadiusScale";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ObjectTemplate*>(getActiveTemplate(CID_ObjectTemplate))->getCullRadiusScale();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ObjectTemplate*>(getActiveTemplate(CID_ObjectTemplate))->setCullRadiusScale(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:64341 */ {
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
class ConsoleClass97 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass97()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "geometryPart";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:25134 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:19924 */ {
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
static ConsoleClass97 consoleObject97;
class ConsoleClass98 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass98()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collisionPart";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:44089 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:64468 */ {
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
class ConsoleClass109 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass109()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "handleCollisionSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_handleCollisionSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_handleCollisionSpeed = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:26034 */ {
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
class ConsoleClass113 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass113()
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
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:10495 */ {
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
static ConsoleClass113 consoleObject113;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCPhysicsSetConsoleClassDefaults("ObjectTemplate", 2, 1);
class ConsoleClass118 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass118()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasMobilePhysics";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:42078 */ {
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
static ConsoleClass118 consoleObject118;
class ConsoleClass119 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass119()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasCollisionPhysics";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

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
static ConsoleClass119 consoleObject119;
class ConsoleClass122 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass122()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collisionGroups";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_collisionGroups;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const unsigned int argument = *reinterpret_cast<const unsigned int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_collisionGroups = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:59795 */ {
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
            static unsigned int arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    unsigned int m_returnValue;
};
static ConsoleClass122 consoleObject122;
class ConsoleClass124 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass124()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "treeCollisionDiameter";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->getTreeCollisionDiameter();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->setTreeCollisionDiameter(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:27025 */ {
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
class ConsoleClass128 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass128()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "physicsFrequency";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_physicsFrequency;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_physicsFrequency = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:30831 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:41716 */ {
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
static ConsoleClass128 consoleObject128;
class ConsoleClass129 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass129()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "drag";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_drag;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_drag = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:51477 */ {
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
class ConsoleClass132 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass132()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "mass";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_mass;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_mass = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:41319 */ {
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
class ConsoleClass136 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass136()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gravityModifier";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_gravityModifier;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_gravityModifier = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:46631 */ {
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
static ConsoleClass136 consoleObject136;
class ConsoleClass139 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass139()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isSleeping";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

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
static ConsoleClass139 consoleObject139;
class ConsoleClass140 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass140()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "floaterMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_floaterMod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_floaterMod = argument;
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
static ConsoleClass140 consoleObject140;
class ConsoleClass141 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass141()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "otherCollisionLod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_otherCollisionLod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_otherCollisionLod = argument;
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
static ConsoleClass141 consoleObject141;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCAnimationSetConsoleClassDefaults("ObjectTemplate", 2, 23);
class ConsoleClass147 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass147()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animatedUVTranslation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVTranslation;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVTranslation = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:20919 */ {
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
static ConsoleClass147 consoleObject147;
class ConsoleClass151 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass151()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animatedUVTranslationIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVTranslationIndex;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVTranslationIndex = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:38886 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:38416 */ {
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
static ConsoleClass151 consoleObject151;
class ConsoleClass152 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass152()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animatedUVTranslationReverse";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVTranslationReverse;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVTranslationReverse = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:65981 */ {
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
static ConsoleClass152 consoleObject152;
class ConsoleClass153 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass153()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animatedUVRotation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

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
static ConsoleClass153 consoleObject153;
class ConsoleClass154 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass154()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animatedUVRotationIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVRotationIndex;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVRotationIndex = argument;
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
static ConsoleClass154 consoleObject154;
class ConsoleClass156 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass156()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animatedUVRotationRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVRotationRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVRotationRadius = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:38747 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:54706 */ {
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
static ConsoleClass156 consoleObject156;
class ConsoleClass157 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass157()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animatedUVRotationReverse";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVRotationReverse;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_animatedUVRotationReverse = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:32891 */ {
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
static ConsoleClass157 consoleObject157;
class ConsoleClass159 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass159()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "rotateAsAnimatedUV";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_rotateAsAnimatedUV;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_rotateAsAnimatedUV = argument;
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
static ConsoleClass159 consoleObject159;
class ConsoleClass161 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass161()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "rotateAsAnimatedUVReverse";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_rotateAsAnimatedUVReverse;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SimpleObjectTemplate*>(getActiveTemplate(CID_SimpleObjectTemplate))->m_rotateAsAnimatedUVReverse = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:36860 */ {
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
static ConsoleClass161 consoleObject161;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCDamageSetConsoleClassDefaults("ObjectTemplate", 2, 2);
class ConsoleClass166 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass166()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "material";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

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
static ConsoleClass166 consoleObject166;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCAISetConsoleClassDefaults("ObjectTemplate", 2, 14);
class ConsoleClass173 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass173()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isPortalPassing";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SimpleObjectTemplate) != 0; }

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
static ConsoleClass173 consoleObject173;
class ConsoleClass198 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass198()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "killHeatSeekingMissile";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_BundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<BundleTemplate*>(getActiveTemplate(CID_BundleTemplate))->m_killHeatSeekingMissile;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<BundleTemplate*>(getActiveTemplate(CID_BundleTemplate))->m_killHeatSeekingMissile = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:63331 */ {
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
class ConsoleClass207 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass207()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "respawnDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DynamicBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DynamicBundleTemplate*>(getActiveTemplate(CID_DynamicBundleTemplate))->respawnDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DynamicBundleTemplate*>(getActiveTemplate(CID_DynamicBundleTemplate))->respawnDelay = argument;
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
static ConsoleClass207 consoleObject207;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCRotationSetConsoleClassDefaults("ObjectTemplate", 2, 7);
class ConsoleClass241 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass241()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "automaticReset";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_automaticReset;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_automaticReset = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:28499 */ {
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
static ConsoleClass241 consoleObject241;
class ConsoleClass242 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass242()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "snapToZeroOnNoInput";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_snapToZeroOnNoInput;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_snapToZeroOnNoInput = argument;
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
static ConsoleClass242 consoleObject242;
class ConsoleClass243 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass243()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "useDeAcceleration";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_useDeAcceleration;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_useDeAcceleration = argument;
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
static ConsoleClass243 consoleObject243;
class ConsoleClass244 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass244()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "rememberExcessInput";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->getRememberExcessInput();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->setRememberExcessInput(argument);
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
static ConsoleClass244 consoleObject244;
class ConsoleClass245 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass245()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "lesserYawAtSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->getLesserYawAtSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->setLesserYawAtSpeed(argument);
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
static ConsoleClass245 consoleObject245;
class ConsoleClass246 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass246()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "automaticYawStabilization";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_automaticYawStabilization;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_automaticYawStabilization = argument;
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
static ConsoleClass246 consoleObject246;
class ConsoleClass247 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass247()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "automaticPitchStabilization";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_automaticPitchStabilization;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_automaticPitchStabilization = argument;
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
static ConsoleClass247 consoleObject247;
class ConsoleClass248 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass248()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startAutoRotateOnEnter";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_startAutoRotateOnEnter;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_startAutoRotateOnEnter = argument;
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
static ConsoleClass248 consoleObject248;
class ConsoleClass249 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass249()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "debugAutoRotate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_debugAutoRotate;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_debugAutoRotate = argument;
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
static ConsoleClass249 consoleObject249;
class ConsoleClass253 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass253()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "restoreRotationOnExit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_restoreRotationOnExit;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_restoreRotationOnExit = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:21693 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:34041 */ {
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
class ConsoleClass254 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass254()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "capMaxSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RotationalBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_capMaxSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RotationalBundleTemplate*>(getActiveTemplate(CID_RotationalBundleTemplate))->m_capMaxSpeed = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:20482 */ {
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
static ConsoleClass254 consoleObject254;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCCameraSetConsoleClassDefaults("ObjectTemplate", 2, 8);
class ConsoleClass267 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass267()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "pcoId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_pcoId;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_pcoId = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:61570 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:15545 */ {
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
static ConsoleClass267 consoleObject267;
class ConsoleClass268 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass268()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraId;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraId = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:47972 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:34208 */ {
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
static ConsoleClass268 consoleObject268;
class ConsoleClass270 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass270()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "CVMInside";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMInside;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMInside = argument;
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
static ConsoleClass270 consoleObject270;
class ConsoleClass271 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass271()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "CVMNose";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMNose;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMNose = argument;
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
static ConsoleClass271 consoleObject271;
class ConsoleClass272 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass272()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "CVMChase";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMChase;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMChase = argument;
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
static ConsoleClass272 consoleObject272;
class ConsoleClass273 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass273()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "CVMFrontChase";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMFrontChase;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMFrontChase = argument;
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
static ConsoleClass273 consoleObject273;
class ConsoleClass274 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass274()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "CVMFlyBy";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMFlyBy;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMFlyBy = argument;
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
static ConsoleClass274 consoleObject274;
class ConsoleClass275 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass275()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "CVMTrace";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMTrace;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMTrace = argument;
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
static ConsoleClass275 consoleObject275;
class ConsoleClass276 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass276()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "CVMExternTrace";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMExternTrace;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_CVMExternTrace = argument;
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
static ConsoleClass276 consoleObject276;
class ConsoleClass277 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass277()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "toggleMouseLook";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_toggleMouseLook;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_toggleMouseLook = argument;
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
static ConsoleClass277 consoleObject277;
class ConsoleClass280 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass280()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "followStiffness";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_followStiffness;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_followStiffness = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:28140 */ {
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
static ConsoleClass280 consoleObject280;
class ConsoleClass281 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass281()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "chaseDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_chaseDistance;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_chaseDistance = argument;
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
static ConsoleClass281 consoleObject281;
class ConsoleClass282 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass282()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "chaseAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_chaseAngle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_chaseAngle = argument;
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
static ConsoleClass282 consoleObject282;
class ConsoleClass285 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass285()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraSwayRodLength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraSwayRodLength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraSwayRodLength = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:65453 */ {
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
static ConsoleClass285 consoleObject285;
class ConsoleClass286 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass286()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraSwaySensitivity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraSwaySensitivity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraSwaySensitivity = argument;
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
static ConsoleClass286 consoleObject286;
class ConsoleClass287 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass287()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraSwayDofMin";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }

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
static ConsoleClass287 consoleObject287;
class ConsoleClass288 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass288()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraSwayDofMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }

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
static ConsoleClass288 consoleObject288;
class ConsoleClass289 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass289()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraSwayRightMin";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }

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
static ConsoleClass289 consoleObject289;
class ConsoleClass290 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass290()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraSwayRightMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }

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
static ConsoleClass290 consoleObject290;
class ConsoleClass291 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass291()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraSwaySpringStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraSwaySpringStrength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraSwaySpringStrength = argument;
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
static ConsoleClass291 consoleObject291;
class ConsoleClass292 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass292()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraSwaySpringDamping";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraSwaySpringDamping;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraSwaySpringDamping = argument;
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
static ConsoleClass292 consoleObject292;
class ConsoleClass294 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass294()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraShakeSensitivity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraShakeSensitivity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraShakeSensitivity = argument;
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
static ConsoleClass294 consoleObject294;
class ConsoleClass295 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass295()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraShakeStartSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraShakeStartSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraShakeStartSpeed = argument;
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
static ConsoleClass295 consoleObject295;
class ConsoleClass296 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass296()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cameraShakeMaxSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraShakeMaxSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cameraShakeMaxSpeed = argument;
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
static ConsoleClass296 consoleObject296;
class ConsoleClass298 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass298()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "bounceLength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_bounceLength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_bounceLength = argument;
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
static ConsoleClass298 consoleObject298;
class ConsoleClass299 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass299()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "bounceSensitivity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_bounceSensitivity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_bounceSensitivity = argument;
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
static ConsoleClass299 consoleObject299;
class ConsoleClass300 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass300()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "bounceStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_bounceStrength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_bounceStrength = argument;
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
static ConsoleClass300 consoleObject300;
class ConsoleClass301 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass301()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "bounceDamping";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_bounceDamping;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_bounceDamping = argument;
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
static ConsoleClass301 consoleObject301;
class ConsoleClass303 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass303()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "worldFOV";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_worldFOV;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_worldFOV = argument;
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
static ConsoleClass303 consoleObject303;
class ConsoleClass304 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass304()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "insideFOV";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_insideFOV;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_insideFOV = argument;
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
static ConsoleClass304 consoleObject304;
class ConsoleClass306 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass306()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "allowInsideDynamicLights";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_allowInsideDynamicLights;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_allowInsideDynamicLights = argument;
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
static ConsoleClass306 consoleObject306;
class ConsoleClass307 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass307()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "allowInsideStaticSun";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_allowInsideStaticSun;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_allowInsideStaticSun = argument;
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
static ConsoleClass307 consoleObject307;
class ConsoleClass311 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass311()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "insideDamageFrequency";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_insideDamageFrequency;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_insideDamageFrequency = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:19297 */ {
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
static ConsoleClass311 consoleObject311;
class ConsoleClass312 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass312()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "insideDamageThreshold";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_insideDamageThreshold;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_insideDamageThreshold = argument;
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
static ConsoleClass312 consoleObject312;
class ConsoleClass315 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass315()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cockpitLod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cockpitLod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cockpitLod = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:48442 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:64338 */ {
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
static ConsoleClass315 consoleObject315;
class ConsoleClass316 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass316()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cockpitSubGeom";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_CameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cockpitSubGeom;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<CameraTemplate*>(getActiveTemplate(CID_CameraTemplate))->m_cockpitSubGeom = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:38557 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:13867 */ {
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
static ConsoleClass316 consoleObject316;
class ConsoleClass320 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass320()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "worldFOV";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_FreeCameraTemplate) != 0; }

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
static ConsoleClass320 consoleObject320;
class ConsoleClass321 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass321()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "insideFOV";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_FreeCameraTemplate) != 0; }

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
static ConsoleClass321 consoleObject321;
class ConsoleClass325 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass325()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fOV";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_OverheadCameraTemplate) != 0; }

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
static ConsoleClass325 consoleObject325;
class ConsoleClass326 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass326()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "speed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_OverheadCameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<OverheadCameraTemplate*>(getActiveTemplate(CID_OverheadCameraTemplate))->m_speed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<OverheadCameraTemplate*>(getActiveTemplate(CID_OverheadCameraTemplate))->m_speed = argument;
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
static ConsoleClass326 consoleObject326;
class ConsoleClass327 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass327()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "height";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_OverheadCameraTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<OverheadCameraTemplate*>(getActiveTemplate(CID_OverheadCameraTemplate))->m_height;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<OverheadCameraTemplate*>(getActiveTemplate(CID_OverheadCameraTemplate))->m_height = argument;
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
static ConsoleClass327 consoleObject327;
class ConsoleClass334 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass334()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "entryRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EntryPointTemplate) != 0; }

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
static ConsoleClass334 consoleObject334;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCWindAffectorSetConsoleClassDefaults("ObjectTemplate", 2, 24);
class ConsoleClass350 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass350()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "windIsDynamic";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:34671 */ {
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
static ConsoleClass350 consoleObject350;
class ConsoleClass351 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass351()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "windBlowTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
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
static ConsoleClass351 consoleObject351;
class ConsoleClass352 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass352()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "widnBlowTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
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
static ConsoleClass352 consoleObject352;
class ConsoleClass354 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass354()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "windFalloff";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:12381 */ {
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
static ConsoleClass354 consoleObject354;
class ConsoleClass355 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass355()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "windRadialFalloff";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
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
static ConsoleClass355 consoleObject355;
class ConsoleClass356 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass356()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "windSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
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
static ConsoleClass356 consoleObject356;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCLightSetConsoleClassDefaults("ObjectTemplate", 2, 18);
class ConsoleClass367 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass367()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "affectingType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getAffectingType();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setAffectingType(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:26060 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:38196 */ {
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
static ConsoleClass367 consoleObject367;
class ConsoleClass368 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass368()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isDynamic";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getIsDynamic();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setIsDynamic(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:40114 */ {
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
static ConsoleClass368 consoleObject368;
class ConsoleClass369 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass369()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "castsStaticShadow";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getCastsStaticShadow();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setCastsStaticShadow(argument);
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
static ConsoleClass369 consoleObject369;
class ConsoleClass370 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass370()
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
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getCastsDynamicShadow();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setCastsDynamicShadow(argument);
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
static ConsoleClass370 consoleObject370;
class ConsoleClass371 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass371()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "selfLights";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getSelfLights();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setSelfLights(argument);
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
static ConsoleClass371 consoleObject371;
class ConsoleClass372 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass372()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "selfShadows";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getSelfShadows();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setSelfShadows(argument);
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
static ConsoleClass372 consoleObject372;
class ConsoleClass373 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass373()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supportsPerVertex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getSupportsPerVertex();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setSupportsPerVertex(argument);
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
static ConsoleClass373 consoleObject373;
class ConsoleClass374 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass374()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supportsPerPixel";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getSupportsPerPixel();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setSupportsPerPixel(argument);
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
static ConsoleClass374 consoleObject374;
class ConsoleClass375 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass375()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supportsGlow";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getSupportsGlow();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setSupportsGlow(argument);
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
static ConsoleClass375 consoleObject375;
class ConsoleClass376 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass376()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supportsEmitter";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getSupportsEmitter();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setSupportsEmitter(argument);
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
static ConsoleClass376 consoleObject376;
class ConsoleClass377 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass377()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "affectLightmappedObjects";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getAffectLightmappedObjects();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setAffectLightmappedObjects(argument);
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
static ConsoleClass377 consoleObject377;
class ConsoleClass378 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass378()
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
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getAttenuationRange1();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setAttenuationRange1(argument);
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
static ConsoleClass378 consoleObject378;
class ConsoleClass379 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass379()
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
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getAttenuationRange2();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setAttenuationRange2(argument);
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
static ConsoleClass379 consoleObject379;
class ConsoleClass382 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass382()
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
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getHDRIntensity();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setHDRIntensity(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:57037 */ {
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
static ConsoleClass382 consoleObject382;
class ConsoleClass383 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass383()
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
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getConeAngle1();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setConeAngle1(argument);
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
static ConsoleClass383 consoleObject383;
class ConsoleClass384 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass384()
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
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getConeAngle2();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setConeAngle2(argument);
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
static ConsoleClass384 consoleObject384;
class ConsoleClass387 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass387()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "projectorFov";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getProjectorFov();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setProjectorFov(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:45242 */ {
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
static ConsoleClass387 consoleObject387;
class ConsoleClass388 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass388()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "projectorAspect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getProjectorAspect();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setProjectorAspect(argument);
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
static ConsoleClass388 consoleObject388;
class ConsoleClass389 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass389()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "projectorNear";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getProjectorNear();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setProjectorNear(argument);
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
static ConsoleClass389 consoleObject389;
class ConsoleClass390 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass390()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "projectorFar";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getProjectorFar();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setProjectorFar(argument);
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
static ConsoleClass390 consoleObject390;
class ConsoleClass391 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass391()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "projectorApplyMask";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getProjectorApplyMask();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setProjectorApplyMask(argument);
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
static ConsoleClass391 consoleObject391;
class ConsoleClass392 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass392()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "enabled";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getEnabled();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setEnabled(argument);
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
static ConsoleClass392 consoleObject392;
class ConsoleClass393 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass393()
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
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getFov();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setFov(argument);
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
static ConsoleClass393 consoleObject393;
class ConsoleClass394 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass394()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "intensity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getIntensity();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setIntensity(argument);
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
static ConsoleClass394 consoleObject394;
class ConsoleClass395 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass395()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "shadowIntensity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getShadowIntensity();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setShadowIntensity(argument);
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
static ConsoleClass395 consoleObject395;
class ConsoleClass396 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass396()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "softness";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getSoftness();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setSoftness(argument);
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
static ConsoleClass396 consoleObject396;
class ConsoleClass397 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass397()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "objectShadows";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getObjectShadows();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setObjectShadows(argument);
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
static ConsoleClass397 consoleObject397;
class ConsoleClass398 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass398()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "flicker";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        gameLogicObjTemplBaseList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_LightSourceTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->getFlicker();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<LightSourceTemplate*>(getActiveTemplate(CID_LightSourceTemplate))->setFlicker(argument);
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
static ConsoleClass398 consoleObject398;
}
class GameLogicObjTemplBaseModule : public IModule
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

bool GameLogicObjTemplBaseModule::close()
/* RECON: different 33:45272 */ {
    mainConsoleObjects->unregisterConsoleObjects(gameLogicObjTemplBaseList);
    return true;
}
enum PhysicsGripFlags {
    PGFNoGrip = 1, PGFContactGrip = 2, PGFRollGrip = 4, PGFEngineGrip = 8,
    PGFRollGripWhenOccupied = 16, PGFDummyGrip = 32, PGFStaticFriction = 64,
    PGFEngineDummyGrip = 128
};

std::ostream& operator<<(std::ostream& stream, PhysicsGripFlags value)
/* RECON: different 33:34258 */ {
    switch (value)
    {
    case PGFContactGrip: return stream << "PGFContactGrip";
    case PGFRollGrip: return stream << "PGFRollGrip";
    case PGFEngineGrip: return stream << "PGFEngineGrip";
    case PGFRollGripWhenOccupied: return stream << "PGFRollGripWhenOccupied";
    case PGFDummyGrip: return stream << "PGFDummyGrip";
    case PGFStaticFriction: return stream << "PGFStaticFriction";
    case PGFEngineDummyGrip: return stream << "PGFEngineDummyGrip";
    default: return stream << "PGFNoGrip";
    }
}

std::istream& operator>>(std::istream& stream, PhysicsGripFlags& value)
/* RECON: different 33:32854 */ {
    std::string token;
    stream >> token;
    std::string numericName;
    if (token.size() <= 3)
    {
        int numeric = -1;
        if (std::sscanf(token.c_str(), "%d", &numeric) == 1)
        {
            std::ostringstream text;
            text << static_cast<PhysicsGripFlags>(numeric);
            numericName = text.str();
        }
    }
    static const char* const names[] = {"PGFNoGrip", "PGFContactGrip", "PGFRollGrip", "PGFEngineGrip",
        "PGFRollGripWhenOccupied", "PGFDummyGrip", "PGFStaticFriction", "PGFEngineDummyGrip"};
    value = PGFNoGrip;
    for (unsigned int i = 0; i < 8; ++i)
        if (token == names[i] || token == std::string("c_") + names[i] || numericName == names[i])
        { value = static_cast<PhysicsGripFlags>(1u << i); break; }
    return stream;
}
}
} }
/* RECON: missing 33:10373 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::getObjectRange */
/* RECON: missing 33:10374 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::~ConsoleClass250 */
/* RECON: missing 33:10382 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::objectHasRange */
/* RECON: missing 33:10449 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::checkObjectRange */
/* RECON: missing 33:10582 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::getReturnValueAsString */
/* RECON: missing 33:10628 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::setArgFromString */
/* RECON: missing 33:10777 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::getObjectRange */
/* RECON: missing 33:10824 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::setArgFromString */
/* RECON: missing 33:10844 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::executeObjectMethod */
/* RECON: missing 33:10862 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::~ConsoleClass184 */
/* RECON: missing 33:10884 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::~ConsoleClass96 */
/* RECON: missing 33:10887 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::objectHasRange */
/* RECON: missing 33:10903 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::checkObjectRange */
/* RECON: missing 33:10997 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::~ConsoleClass114 */
/* RECON: missing 33:11005 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass352::executeObjectMethod */
/* RECON: missing 33:11077 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::objectHasRange */
/* RECON: missing 33:11274 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::getObjectRange */
/* RECON: missing 33:11313 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::objectHasRange */
/* RECON: missing 33:11336 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::isObjectActive */
/* RECON: missing 33:11337 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::getObjectRange */
/* RECON: missing 33:11381 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::setArgFromString */
/* RECON: missing 33:11397 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::getObjectRangeAsString */
/* RECON: missing 33:11427 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::executeObjectMethod */
/* RECON: missing 33:11492 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::isObjectActive */
/* RECON: missing 33:11541 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::getObjectRange */
/* RECON: missing 33:11613 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::getReturnValueAsString */
/* RECON: missing 33:11668 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::getObjectRangeAsString */
/* RECON: missing 33:11744 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass153::executeObjectMethod */
/* RECON: missing 33:11851 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::checkObjectRange */
/* RECON: missing 33:11893 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::checkObjectRange */
/* RECON: missing 33:11913 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::~ConsoleClass381 */
/* RECON: missing 33:11969 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::executeObjectMethod */
/* RECON: missing 33:11988 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::executeObjectMethod */
/* RECON: missing 33:12384 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::setArgFromString */
/* RECON: missing 33:12477 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::getObjectRangeAsString */
/* RECON: missing 33:12715 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass350::isObjectActive */
/* RECON: missing 33:12814 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::checkObjectRange */
/* RECON: missing 33:12881 dice::hfe::world::GameLogicObjTemplBaseModule::release */
/* RECON: missing 33:12992 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::executeObjectMethod */
/* RECON: missing 33:13081 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::objectHasRange */
/* RECON: missing 33:13107 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::~ConsoleClass225 */
/* RECON: missing 33:13247 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::getObjectRangeAsString */
/* RECON: missing 33:13289 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:13404 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::setArgFromString */
/* RECON: missing 33:13638 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::checkObjectRange */
/* RECON: missing 33:13690 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::executeObjectMethod */
/* RECON: missing 33:13731 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::~ConsoleClass399 */
/* RECON: missing 33:13823 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::setArgFromString */
/* RECON: missing 33:13857 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::~ConsoleClass413 */
/* RECON: missing 33:13997 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::getReturnValueAsString */
/* RECON: missing 33:14036 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::getObjectRange */
/* RECON: missing 33:14099 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::isObjectActive */
/* RECON: missing 33:14423 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::getObjectRange */
/* RECON: missing 33:14566 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::isObjectActive */
/* RECON: missing 33:14615 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:14705 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:14839 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::isObjectActive */
/* RECON: missing 33:14910 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::getObjectRangeAsString */
/* RECON: missing 33:14967 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:15022 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::getObjectRangeAsString */
/* RECON: missing 33:15154 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::executeObjectMethod */
/* RECON: missing 33:15240 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::setArgFromString */
/* RECON: missing 33:15263 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::checkObjectRange */
/* RECON: missing 33:15274 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:15441 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::objectHasRange */
/* RECON: missing 33:15453 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::setArgFromString */
/* RECON: missing 33:15581 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::checkObjectRange */
/* RECON: missing 33:15599 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::executeObjectMethod */
/* RECON: missing 33:15764 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::setArgFromString */
/* RECON: missing 33:15823 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::getObjectRangeAsString */
/* RECON: missing 33:15838 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::getObjectRange */
/* RECON: missing 33:16158 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::isObjectActive */
/* RECON: missing 33:16174 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::~ConsoleClass185 */
/* RECON: missing 33:16256 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::checkObjectRange */
/* RECON: missing 33:16337 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::getReturnValueAsString */
/* RECON: missing 33:16406 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::isObjectActive */
/* RECON: missing 33:16476 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::setArgFromString */
/* RECON: missing 33:16522 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::getReturnValueAsString */
/* RECON: missing 33:16538 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::isObjectActive */
/* RECON: missing 33:16647 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::getReturnValueAsString */
/* RECON: missing 33:16738 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::isObjectActive */
/* RECON: missing 33:16899 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::isObjectActive */
/* RECON: missing 33:17080 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::objectHasRange */
/* RECON: missing 33:17111 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::getReturnValueAsString */
/* RECON: missing 33:17134 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::~ConsoleClass223 */
/* RECON: missing 33:17137 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::getObjectRange */
/* RECON: missing 33:17172 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::setArgFromString */
/* RECON: missing 33:17211 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::getReturnValueAsString */
/* RECON: missing 33:17270 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::setArgFromString */
/* RECON: missing 33:17386 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass325::executeObjectMethod */
/* RECON: missing 33:17417 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass321::executeObjectMethod */
/* RECON: missing 33:17548 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::executeObjectMethod */
/* RECON: missing 33:17584 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::objectHasRange */
/* RECON: missing 33:17723 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::objectHasRange */
/* RECON: missing 33:17765 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::executeObjectMethod */
/* RECON: missing 33:17787 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::getReturnValueAsString */
/* RECON: missing 33:17851 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::getObjectRangeAsString */
/* RECON: missing 33:17877 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::getObjectRangeAsString */
/* RECON: missing 33:18059 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::checkObjectRange */
/* RECON: missing 33:18088 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::isObjectActive */
/* RECON: missing 33:18300 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::getObjectRangeAsString */
/* RECON: missing 33:18341 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::getReturnValueAsString */
/* RECON: missing 33:18401 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::getReturnValueAsString */
/* RECON: missing 33:18552 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::getObjectRange */
/* RECON: missing 33:18558 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::getObjectRangeAsString */
/* RECON: missing 33:18586 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass355::executeObjectMethod */
/* RECON: missing 33:18770 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass351::executeObjectMethod */
/* RECON: missing 33:18843 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::getObjectRange */
/* RECON: missing 33:18892 dice::hfe::world::GameLogicObjTemplBaseModule::addRef */
/* RECON: missing 33:18994 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::isObjectActive */
/* RECON: missing 33:19008 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::setArgFromString */
/* RECON: missing 33:19009 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::~ConsoleClass134 */
/* RECON: missing 33:19228 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::getObjectRange */
/* RECON: missing 33:19273 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::checkObjectRange */
/* RECON: missing 33:19306 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::checkObjectRange */
/* RECON: missing 33:19317 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::getObjectRange */
/* RECON: missing 33:19433 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::isObjectActive */
/* RECON: missing 33:19599 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::checkObjectRange */
/* RECON: missing 33:19604 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::~ConsoleClass353 */
/* RECON: missing 33:19624 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::getObjectRange */
/* RECON: missing 33:19691 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::isObjectActive */
/* RECON: missing 33:19717 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::~ConsoleClass188 */
/* RECON: missing 33:19801 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::getObjectRange */
/* RECON: missing 33:19827 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::getObjectRangeAsString */
/* RECON: missing 33:19873 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::checkObjectRange */
/* RECON: missing 33:19881 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::objectHasRange */
/* RECON: missing 33:19977 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::executeObjectMethod */
/* RECON: missing 33:20172 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::isObjectActive */
/* RECON: missing 33:20193 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::getObjectRangeAsString */
/* RECON: missing 33:20227 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::objectHasRange */
/* RECON: missing 33:20297 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::~ConsoleClass283 */
/* RECON: missing 33:20348 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::objectHasRange */
/* RECON: missing 33:20378 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::isObjectActive */
/* RECON: missing 33:20400 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::~ConsoleClass231 */
/* RECON: missing 33:20496 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::~ConsoleClass224 */
/* RECON: missing 33:20577 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::~ConsoleClass238 */
/* RECON: missing 33:20581 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::getObjectRangeAsString */
/* RECON: missing 33:20600 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::~ConsoleClass381 */
/* RECON: missing 33:20630 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:20750 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::setArgFromString */
/* RECON: missing 33:20754 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::checkObjectRange */
/* RECON: missing 33:20850 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::getObjectRange */
/* RECON: missing 33:21156 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::setArgFromString */
/* RECON: missing 33:21251 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::getObjectRangeAsString */
/* RECON: missing 33:21303 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::executeObjectMethod */
/* RECON: missing 33:21347 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::getReturnValueAsString */
/* RECON: missing 33:21433 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::executeObjectMethod */
/* RECON: missing 33:21504 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::objectHasRange */
/* RECON: missing 33:21585 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::isObjectActive */
/* RECON: missing 33:21631 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::objectHasRange */
/* RECON: missing 33:21664 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::~ConsoleClass251 */
/* RECON: missing 33:21736 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::~ConsoleClass223 */
/* RECON: missing 33:21866 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::checkObjectRange */
/* RECON: missing 33:21993 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::getReturnValueAsString */
/* RECON: missing 33:22026 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::getObjectRangeAsString */
/* RECON: missing 33:22051 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::isObjectActive */
/* RECON: missing 33:22226 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::setArgFromString */
/* RECON: missing 33:22252 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:22259 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::~ConsoleClass104 */
/* RECON: missing 33:22352 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::executeObjectMethod */
/* RECON: missing 33:22487 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::getReturnValueAsString */
/* RECON: missing 33:22510 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::getReturnValueAsString */
/* RECON: missing 33:22521 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::getObjectRangeAsString */
/* RECON: missing 33:22558 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::getReturnValueAsString */
/* RECON: missing 33:22569 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:22582 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::executeObjectMethod */
/* RECON: missing 33:22662 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::~ConsoleClass193 */
/* RECON: missing 33:22913 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::executeObjectMethod */
/* RECON: missing 33:22979 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::setArgFromString */
/* RECON: missing 33:22988 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::setArgFromString */
/* RECON: missing 33:22989 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::isObjectActive */
/* RECON: missing 33:22992 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::objectHasRange */
/* RECON: missing 33:23032 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::isObjectActive */
/* RECON: missing 33:23061 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::objectHasRange */
/* RECON: missing 33:23293 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::getReturnValueAsString */
/* RECON: missing 33:23304 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::~ConsoleClass310 */
/* RECON: missing 33:23321 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::getReturnValueAsString */
/* RECON: missing 33:23437 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::objectHasRange */
/* RECON: missing 33:23492 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::executeObjectMethod */
/* RECON: missing 33:23568 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::getReturnValueAsString */
/* RECON: missing 33:23576 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::getReturnValueAsString */
/* RECON: missing 33:23598 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::objectHasRange */
/* RECON: missing 33:23823 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::objectHasRange */
/* RECON: missing 33:23875 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::executeObjectMethod */
/* RECON: missing 33:23939 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::checkObjectRange */
/* RECON: missing 33:23988 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::executeObjectMethod */
/* RECON: missing 33:24115 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::getReturnValueAsString */
/* RECON: missing 33:24117 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::~ConsoleClass237 */
/* RECON: missing 33:24127 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:24275 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::setArgFromString */
/* RECON: missing 33:24357 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::checkObjectRange */
/* RECON: missing 33:24448 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::~ConsoleClass99 */
/* RECON: missing 33:24478 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::isObjectActive */
/* RECON: missing 33:24487 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::executeObjectMethod */
/* RECON: missing 33:24496 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::setArgFromString */
/* RECON: missing 33:24612 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::setArgFromString */
/* RECON: missing 33:24712 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::objectHasRange */
/* RECON: missing 33:24790 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::getObjectRange */
/* RECON: missing 33:24816 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::getObjectRange */
/* RECON: missing 33:24987 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::getObjectRange */
/* RECON: missing 33:25087 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass289::executeObjectMethod */
/* RECON: missing 33:25193 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::~ConsoleClass195 */
/* RECON: missing 33:25225 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::executeObjectMethod */
/* RECON: missing 33:25259 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::getReturnValueAsString */
/* RECON: missing 33:25332 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::getReturnValueAsString */
/* RECON: missing 33:25366 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::getReturnValueAsString */
/* RECON: missing 33:25495 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::objectHasRange */
/* RECON: missing 33:25658 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::objectHasRange */
/* RECON: missing 33:25673 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::getObjectRangeAsString */
/* RECON: missing 33:25707 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::checkObjectRange */
/* RECON: missing 33:25786 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::~ConsoleClass120 */
/* RECON: missing 33:25812 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::isObjectActive */
/* RECON: missing 33:25864 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::~ConsoleClass252 */
/* RECON: missing 33:25921 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::getReturnValueAsString */
/* RECON: missing 33:25932 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::getObjectRangeAsString */
/* RECON: missing 33:25947 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::checkObjectRange */
/* RECON: missing 33:26049 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::getObjectRange */
/* RECON: missing 33:26053 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::getObjectRange */
/* RECON: missing 33:26054 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::checkObjectRange */
/* RECON: missing 33:26119 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::getObjectRangeAsString */
/* RECON: missing 33:26148 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::setArgFromString */
/* RECON: missing 33:26239 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::executeObjectMethod */
/* RECON: missing 33:26434 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::objectHasRange */
/* RECON: missing 33:26486 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::getObjectRangeAsString */
/* RECON: missing 33:26522 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::executeObjectMethod */
/* RECON: missing 33:26638 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::~ConsoleClass127 */
/* RECON: missing 33:26642 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass173::executeObjectMethod */
/* RECON: missing 33:26650 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::setArgFromString */
/* RECON: missing 33:26678 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::getObjectRangeAsString */
/* RECON: missing 33:26712 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::~ConsoleClass123 */
/* RECON: missing 33:26764 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::getObjectRangeAsString */
/* RECON: missing 33:26865 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::isObjectActive */
/* RECON: missing 33:26966 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::isObjectActive */
/* RECON: missing 33:26981 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::checkObjectRange */
/* RECON: missing 33:27322 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::~ConsoleClass134 */
/* RECON: missing 33:27364 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::executeObjectMethod */
/* RECON: missing 33:27393 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::~ConsoleClass234 */
/* RECON: missing 33:27535 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::setArgFromString */
/* RECON: missing 33:27560 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::getReturnValueAsString */
/* RECON: missing 33:27708 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass119::executeObjectMethod */
/* RECON: missing 33:27765 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::objectHasRange */
/* RECON: missing 33:27808 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::objectHasRange */
/* RECON: missing 33:27939 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::checkObjectRange */
/* RECON: missing 33:27946 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::~ConsoleClass107 */
/* RECON: missing 33:27995 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass354::executeObjectMethod */
/* RECON: missing 33:28111 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::getObjectRange */
/* RECON: missing 33:28192 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::getObjectRangeAsString */
/* RECON: missing 33:28220 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::getObjectRangeAsString */
/* RECON: missing 33:28477 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::checkObjectRange */
/* RECON: missing 33:28554 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::setArgFromString */
/* RECON: missing 33:28582 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::getObjectRange */
/* RECON: missing 33:28745 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::setArgFromString */
/* RECON: missing 33:28764 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::~ConsoleClass310 */
/* RECON: missing 33:28923 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::~ConsoleClass93 */
/* RECON: missing 33:28932 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::checkObjectRange */
/* RECON: missing 33:28950 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::getObjectRangeAsString */
/* RECON: missing 33:29025 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::getObjectRange */
/* RECON: missing 33:29031 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::setArgFromString */
/* RECON: missing 33:29075 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::getObjectRange */
/* RECON: missing 33:29107 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::isObjectActive */
/* RECON: missing 33:29159 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::getReturnValueAsString */
/* RECON: missing 33:29293 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::getReturnValueAsString */
/* RECON: missing 33:29327 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::getObjectRange */
/* RECON: missing 33:29348 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::checkObjectRange */
/* RECON: missing 33:29356 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::objectHasRange */
/* RECON: missing 33:29419 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::checkObjectRange */
/* RECON: missing 33:29440 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::getObjectRange */
/* RECON: missing 33:29644 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass118::executeObjectMethod */
/* RECON: missing 33:29922 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::objectHasRange */
/* RECON: missing 33:30045 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::setArgFromString */
/* RECON: missing 33:30072 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass287::executeObjectMethod */
/* RECON: missing 33:30094 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::setArgFromString */
/* RECON: missing 33:30156 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::~ConsoleClass366 */
/* RECON: missing 33:30201 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::getObjectRange */
/* RECON: missing 33:30249 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::getReturnValueAsString */
/* RECON: missing 33:30399 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::~ConsoleClass195 */
/* RECON: missing 33:30445 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass351::isObjectActive */
/* RECON: missing 33:30485 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::objectHasRange */
/* RECON: missing 33:30541 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:30610 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::objectHasRange */
/* RECON: missing 33:30657 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::getObjectRange */
/* RECON: missing 33:30674 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::isObjectActive */
/* RECON: missing 33:31037 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::isObjectActive */
/* RECON: missing 33:31117 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::setArgFromString */
/* RECON: missing 33:31170 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::executeObjectMethod */
/* RECON: missing 33:31225 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::getObjectRangeAsString */
/* RECON: missing 33:31359 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::~ConsoleClass143 */
/* RECON: missing 33:31461 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::checkObjectRange */
/* RECON: missing 33:31571 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::isObjectActive */
/* RECON: missing 33:31573 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:31680 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::getObjectRange */
/* RECON: missing 33:31944 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::getObjectRange */
/* RECON: missing 33:31949 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::getObjectRangeAsString */
/* RECON: missing 33:31995 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::checkObjectRange */
/* RECON: missing 33:32102 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::objectHasRange */
/* RECON: missing 33:32124 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::getObjectRange */
/* RECON: missing 33:32224 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::setArgFromString */
/* RECON: missing 33:32249 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::executeObjectMethod */
/* RECON: missing 33:32355 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::isObjectActive */
/* RECON: missing 33:32403 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::~ConsoleClass408 */
/* RECON: missing 33:32406 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::isObjectActive */
/* RECON: missing 33:32517 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::getReturnValueAsString */
/* RECON: missing 33:32544 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::executeObjectMethod */
/* RECON: missing 33:32607 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::getObjectRangeAsString */
/* RECON: missing 33:32706 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::executeObjectMethod */
/* RECON: missing 33:32728 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::getObjectRangeAsString */
/* RECON: missing 33:32886 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::getObjectRange */
/* RECON: missing 33:33030 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::getObjectRange */
/* RECON: missing 33:33134 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::getReturnValueAsString */
/* RECON: missing 33:33145 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::isObjectActive */
/* RECON: missing 33:33182 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::getReturnValueAsString */
/* RECON: missing 33:33250 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::getObjectRange */
/* RECON: missing 33:33313 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::executeObjectMethod */
/* RECON: missing 33:33331 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::executeObjectMethod */
/* RECON: missing 33:33361 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:33419 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::getObjectRangeAsString */
/* RECON: missing 33:33510 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::getObjectRangeAsString */
/* RECON: missing 33:33627 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::~ConsoleClass250 */
/* RECON: missing 33:33636 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::getObjectRangeAsString */
/* RECON: missing 33:33732 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::getReturnValueAsString */
/* RECON: missing 33:33744 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::checkObjectRange */
/* RECON: missing 33:33755 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::isObjectActive */
/* RECON: missing 33:33813 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::getObjectRange */
/* RECON: missing 33:33823 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::~ConsoleClass100 */
/* RECON: missing 33:33824 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::getObjectRange */
/* RECON: missing 33:33875 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::setArgFromString */
/* RECON: missing 33:33890 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::executeObjectMethod */
/* RECON: missing 33:33905 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::~ConsoleClass194 */
/* RECON: missing 33:33921 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::~ConsoleClass237 */
/* RECON: missing 33:33933 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass97::executeObjectMethod */
/* RECON: missing 33:33965 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::getObjectRangeAsString */
/* RECON: missing 33:34035 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::~ConsoleClass184 */
/* RECON: missing 33:34054 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::executeObjectMethod */
/* RECON: missing 33:34183 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::getReturnValueAsString */
/* RECON: missing 33:34228 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:34254 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::setArgFromString */
/* RECON: missing 33:34273 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::getObjectRangeAsString */
/* RECON: missing 33:34347 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::~ConsoleClass196 */
/* RECON: missing 33:34441 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::checkObjectRange */
/* RECON: missing 33:34512 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::isObjectActive */
/* RECON: missing 33:34537 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::getReturnValueAsString */
/* RECON: missing 33:34600 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::~ConsoleClass105 */
/* RECON: missing 33:34612 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::executeObjectMethod */
/* RECON: missing 33:34785 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::executeObjectMethod */
/* RECON: missing 33:34888 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::~ConsoleClass308 */
/* RECON: missing 33:34891 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::checkObjectRange */
/* RECON: missing 33:34907 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::checkObjectRange */
/* RECON: missing 33:35260 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::~ConsoleClass252 */
/* RECON: missing 33:35280 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::checkObjectRange */
/* RECON: missing 33:35289 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::objectHasRange */
/* RECON: missing 33:35450 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::getObjectRangeAsString */
/* RECON: missing 33:35499 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::isObjectActive */
/* RECON: missing 33:35602 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::getObjectRange */
/* RECON: missing 33:35743 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass356::executeObjectMethod */
/* RECON: missing 33:36015 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::objectHasRange */
/* RECON: missing 33:36109 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::setArgFromString */
/* RECON: missing 33:36167 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::setArgFromString */
/* RECON: missing 33:36184 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::executeObjectMethod */
/* RECON: missing 33:36194 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::executeObjectMethod */
/* RECON: missing 33:36259 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::objectHasRange */
/* RECON: missing 33:36326 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::setArgFromString */
/* RECON: missing 33:36350 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::getReturnValueAsString */
/* RECON: missing 33:36542 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::checkObjectRange */
/* RECON: missing 33:36554 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::~ConsoleClass412 */
/* RECON: missing 33:36608 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::getReturnValueAsString */
/* RECON: missing 33:36626 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::executeObjectMethod */
/* RECON: missing 33:36638 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::~ConsoleClass313 */
/* RECON: missing 33:36696 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass334::executeObjectMethod */
/* RECON: missing 33:36824 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::~ConsoleClass233 */
/* RECON: missing 33:36928 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::getObjectRange */
/* RECON: missing 33:36939 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::isObjectActive */
/* RECON: missing 33:37014 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::getReturnValueAsString */
/* RECON: missing 33:37033 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::getObjectRange */
/* RECON: missing 33:37091 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::isObjectActive */
/* RECON: missing 33:37124 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::checkObjectRange */
/* RECON: missing 33:37252 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::isObjectActive */
/* RECON: missing 33:37294 dice::hfe::world::GameLogicObjTemplBaseModule::queryInterface */
/* RECON: missing 33:37441 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::setArgFromString */
/* RECON: missing 33:37489 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::isObjectActive */
/* RECON: missing 33:37720 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::~ConsoleClass96 */
/* RECON: missing 33:37851 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::getObjectRangeAsString */
/* RECON: missing 33:38028 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::checkObjectRange */
/* RECON: missing 33:38120 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::executeObjectMethod */
/* RECON: missing 33:38189 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::getObjectRange */
/* RECON: missing 33:38233 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::objectHasRange */
/* RECON: missing 33:38247 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::getReturnValueAsString */
/* RECON: missing 33:38249 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::checkObjectRange */
/* RECON: missing 33:38338 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::getObjectRange */
/* RECON: missing 33:38362 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::~ConsoleClass225 */
/* RECON: missing 33:38421 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::getReturnValueAsString */
/* RECON: missing 33:38529 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::getObjectRange */
/* RECON: missing 33:38594 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::getObjectRange */
/* RECON: missing 33:38671 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::isObjectActive */
/* RECON: missing 33:38682 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::checkObjectRange */
/* RECON: missing 33:38848 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::isObjectActive */
/* RECON: missing 33:38867 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::isObjectActive */
/* RECON: missing 33:38963 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::setArgFromString */
/* RECON: missing 33:39313 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::getReturnValueAsString */
/* RECON: missing 33:39368 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::getObjectRangeAsString */
/* RECON: missing 33:39437 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::executeObjectMethod */
/* RECON: missing 33:39524 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::objectHasRange */
/* RECON: missing 33:39584 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass352::isObjectActive */
/* RECON: missing 33:39650 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::getObjectRange */
/* RECON: missing 33:39657 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::~ConsoleClass283 */
/* RECON: missing 33:39675 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::objectHasRange */
/* RECON: missing 33:39726 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::checkObjectRange */
/* RECON: missing 33:39798 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::getObjectRangeAsString */
/* RECON: missing 33:39858 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::setArgFromString */
/* RECON: missing 33:39906 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::checkObjectRange */
/* RECON: missing 33:39968 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::~ConsoleClass266 */
/* RECON: missing 33:39980 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::executeObjectMethod */
/* RECON: missing 33:39994 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::getReturnValueAsString */
/* RECON: missing 33:39997 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::~ConsoleClass366 */
/* RECON: missing 33:40000 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::isObjectActive */
/* RECON: missing 33:40099 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::checkObjectRange */
/* RECON: missing 33:40227 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::setArgFromString */
/* RECON: missing 33:40268 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass350::executeObjectMethod */
/* RECON: missing 33:40465 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::checkObjectRange */
/* RECON: missing 33:40530 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::~ConsoleClass188 */
/* RECON: missing 33:40567 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::getReturnValueAsString */
/* RECON: missing 33:40599 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::setArgFromString */
/* RECON: missing 33:40622 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::~ConsoleClass411 */
/* RECON: missing 33:40696 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::getReturnValueAsString */
/* RECON: missing 33:40711 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::executeObjectMethod */
/* RECON: missing 33:40735 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::~ConsoleClass187 */
/* RECON: missing 33:40815 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::~ConsoleClass89 */
/* RECON: missing 33:40919 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::getObjectRangeAsString */
/* RECON: missing 33:41011 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::getObjectRangeAsString */
/* RECON: missing 33:41204 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::isObjectActive */
/* RECON: missing 33:41346 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::objectHasRange */
/* RECON: missing 33:41380 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::~ConsoleClass111 */
/* RECON: missing 33:41403 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::setArgFromString */
/* RECON: missing 33:41493 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::executeObjectMethod */
/* RECON: missing 33:41559 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:41570 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::getReturnValueAsString */
/* RECON: missing 33:41704 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::objectHasRange */
/* RECON: missing 33:41738 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::checkObjectRange */
/* RECON: missing 33:41792 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::isObjectActive */
/* RECON: missing 33:42017 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::~ConsoleClass114 */
/* RECON: missing 33:42037 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::objectHasRange */
/* RECON: missing 33:42097 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::objectHasRange */
/* RECON: missing 33:42117 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::executeObjectMethod */
/* RECON: missing 33:42162 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::setArgFromString */
/* RECON: missing 33:42195 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::getReturnValueAsString */
/* RECON: missing 33:42204 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::getObjectRange */
/* RECON: missing 33:42208 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::getObjectRangeAsString */
/* RECON: missing 33:42254 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::executeObjectMethod */
/* RECON: missing 33:42427 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::setArgFromString */
/* RECON: missing 33:42444 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::isObjectActive */
/* RECON: missing 33:42571 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::getObjectRangeAsString */
/* RECON: missing 33:42678 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::executeObjectMethod */
/* RECON: missing 33:42888 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::objectHasRange */
/* RECON: missing 33:42893 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::setArgFromString */
/* RECON: missing 33:42918 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::objectHasRange */
/* RECON: missing 33:43001 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::checkObjectRange */
/* RECON: missing 33:43020 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::getReturnValueAsString */
/* RECON: missing 33:43073 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::objectHasRange */
/* RECON: missing 33:43133 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::executeObjectMethod */
/* RECON: missing 33:43194 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::getReturnValueAsString */
/* RECON: missing 33:43373 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::executeObjectMethod */
/* RECON: missing 33:43382 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::~ConsoleClass365 */
/* RECON: missing 33:43409 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::executeObjectMethod */
/* RECON: missing 33:43554 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::isObjectActive */
/* RECON: missing 33:43674 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::~ConsoleClass100 */
/* RECON: missing 33:43679 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::checkObjectRange */
/* RECON: missing 33:43860 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::executeObjectMethod */
/* RECON: missing 33:43861 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::checkObjectRange */
/* RECON: missing 33:43880 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::objectHasRange */
/* RECON: missing 33:43918 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::~ConsoleClass160 */
/* RECON: missing 33:43982 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::getReturnValueAsString */
/* RECON: missing 33:44079 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::~ConsoleClass231 */
/* RECON: missing 33:44136 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::objectHasRange */
/* RECON: missing 33:44228 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::isObjectActive */
/* RECON: missing 33:44350 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::getReturnValueAsString */
/* RECON: missing 33:44372 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::executeObjectMethod */
/* RECON: missing 33:44437 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::~ConsoleClass111 */
/* RECON: missing 33:44657 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::setArgFromString */
/* RECON: missing 33:44668 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::getObjectRangeAsString */
/* RECON: missing 33:44787 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::isObjectActive */
/* RECON: missing 33:44872 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::~ConsoleClass380 */
/* RECON: missing 33:45015 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::setArgFromString */
/* RECON: missing 33:45123 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::checkObjectRange */
/* RECON: missing 33:45130 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::executeObjectMethod */
/* RECON: missing 33:45131 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::getObjectDeltaAsString */
/* RECON: missing 33:45141 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::getReturnValueAsString */
/* RECON: missing 33:45145 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::setArgFromString */
/* RECON: missing 33:45161 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::getObjectRangeAsString */
/* RECON: missing 33:45196 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::checkObjectRange */
/* RECON: missing 33:45334 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::getReturnValueAsString */
/* RECON: missing 33:45450 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::getObjectRangeAsString */
/* RECON: missing 33:45658 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass355::isObjectActive */
/* RECON: missing 33:45718 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::executeObjectMethod */
/* RECON: missing 33:45765 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::isObjectActive */
/* RECON: missing 33:45815 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::getReturnValueAsString */
/* RECON: missing 33:45825 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::checkObjectRange */
/* RECON: missing 33:45828 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::objectHasRange */
/* RECON: missing 33:45855 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::executeObjectMethod */
/* RECON: missing 33:45856 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::~ConsoleClass186 */
/* RECON: missing 33:45873 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::checkObjectRange */
/* RECON: missing 33:45953 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::isObjectActive */
/* RECON: missing 33:46110 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::executeObjectMethod */
/* RECON: missing 33:46139 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::~ConsoleClass353 */
/* RECON: missing 33:46148 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::executeObjectMethod */
/* RECON: missing 33:46224 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::checkObjectRange */
/* RECON: missing 33:46247 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::~ConsoleClass121 */
/* RECON: missing 33:46292 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::objectHasRange */
/* RECON: missing 33:46300 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::isObjectActive */
/* RECON: missing 33:46304 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::objectHasRange */
/* RECON: missing 33:46654 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::executeObjectMethod */
/* RECON: missing 33:46655 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::executeObjectMethod */
/* RECON: missing 33:46717 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::checkObjectRange */
/* RECON: missing 33:46823 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::getObjectRange */
/* RECON: missing 33:46835 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::checkObjectRange */
/* RECON: missing 33:46882 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::getObjectRange */
/* RECON: missing 33:47000 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:47165 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::objectHasRange */
/* RECON: missing 33:47317 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::getObjectRange */
/* RECON: missing 33:47345 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::getObjectRangeAsString */
/* RECON: missing 33:47482 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::getObjectRangeAsString */
/* RECON: missing 33:47520 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::~ConsoleClass308 */
/* RECON: missing 33:47606 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass288::executeObjectMethod */
/* RECON: missing 33:47633 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::setArgFromString */
/* RECON: missing 33:47686 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::~ConsoleClass104 */
/* RECON: missing 33:47714 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::isObjectActive */
/* RECON: missing 33:47897 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::getObjectRangeAsString */
/* RECON: missing 33:47979 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::~ConsoleClass190 */
/* RECON: missing 33:48111 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass166::executeObjectMethod */
/* RECON: missing 33:48240 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::isObjectActive */
/* RECON: missing 33:48351 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::getObjectRangeAsString */
/* RECON: missing 33:48430 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass283::setArgFromString */
/* RECON: missing 33:48605 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::getReturnValueAsString */
/* RECON: missing 33:48688 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::getObjectRangeAsString */
/* RECON: missing 33:48745 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::isObjectActive */
/* RECON: missing 33:48787 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::executeObjectMethod */
/* RECON: missing 33:48879 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::setArgFromString */
/* RECON: missing 33:48896 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::~ConsoleClass410 */
/* RECON: missing 33:48987 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::objectHasRange */
/* RECON: missing 33:49013 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:49201 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::setArgFromString */
/* RECON: missing 33:49344 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::executeObjectMethod */
/* RECON: missing 33:49400 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::objectHasRange */
/* RECON: missing 33:49447 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::isObjectActive */
/* RECON: missing 33:49456 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::~ConsoleClass160 */
/* RECON: missing 33:49480 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::~ConsoleClass309 */
/* RECON: missing 33:49558 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::getReturnValueAsString */
/* RECON: missing 33:49663 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::objectHasRange */
/* RECON: missing 33:49681 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::getReturnValueAsString */
/* RECON: missing 33:49742 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::isObjectActive */
/* RECON: missing 33:49771 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::getObjectRange */
/* RECON: missing 33:49836 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::~ConsoleClass185 */
/* RECON: missing 33:49920 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass96::objectHasRange */
/* RECON: missing 33:50092 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::setArgFromString */
/* RECON: missing 33:50139 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::~ConsoleClass187 */
/* RECON: missing 33:50182 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::~ConsoleClass411 */
/* RECON: missing 33:50355 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::~ConsoleClass193 */
/* RECON: missing 33:50379 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::checkObjectRange */
/* RECON: missing 33:50515 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::~ConsoleClass135 */
/* RECON: missing 33:50722 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::getObjectRange */
/* RECON: missing 33:50975 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::getReturnValueAsString */
/* RECON: missing 33:51004 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::~ConsoleClass410 */
/* RECON: missing 33:51024 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::setArgFromString */
/* RECON: missing 33:51050 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::~ConsoleClass155 */
/* RECON: missing 33:51200 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass100::checkObjectRange */
/* RECON: missing 33:51202 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::objectHasRange */
/* RECON: missing 33:51257 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::~ConsoleClass112 */
/* RECON: missing 33:51323 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::setArgFromString */
/* RECON: missing 33:51351 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::getObjectRange */
/* RECON: missing 33:51407 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::getObjectRangeAsString */
/* RECON: missing 33:51415 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::~ConsoleClass239 */
/* RECON: missing 33:51439 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::executeObjectMethod */
/* RECON: missing 33:51532 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::getObjectRange */
/* RECON: missing 33:51535 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::isObjectActive */
/* RECON: missing 33:51539 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::setArgFromString */
/* RECON: missing 33:51615 dice::hfe::world::GameLogicObjTemplBaseModule::getRef */
/* RECON: missing 33:51621 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::getReturnValueAsString */
/* RECON: missing 33:51648 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::~ConsoleClass224 */
/* RECON: missing 33:51650 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::isObjectActive */
/* RECON: missing 33:51663 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::~ConsoleClass309 */
/* RECON: missing 33:51713 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::executeObjectMethod */
/* RECON: missing 33:51715 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::~ConsoleClass385 */
/* RECON: missing 33:51766 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::checkObjectRange */
/* RECON: missing 33:52007 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::~ConsoleClass238 */
/* RECON: missing 33:52013 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::getObjectRange */
/* RECON: missing 33:52050 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::getObjectRangeAsString */
/* RECON: missing 33:52087 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::isObjectActive */
/* RECON: missing 33:52140 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::getObjectRangeAsString */
/* RECON: missing 33:52306 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::~ConsoleClass386 */
/* RECON: missing 33:52327 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::executeObjectMethod */
/* RECON: missing 33:52359 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::getReturnValueAsString */
/* RECON: missing 33:52444 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::setArgFromString */
/* RECON: missing 33:52552 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::~ConsoleClass196 */
/* RECON: missing 33:52625 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::getObjectRangeAsString */
/* RECON: missing 33:52850 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::objectHasRange */
/* RECON: missing 33:52889 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::getObjectRange */
/* RECON: missing 33:52901 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::isObjectActive */
/* RECON: missing 33:52957 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::isObjectActive */
/* RECON: missing 33:52985 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass196::getReturnValueAsString */
/* RECON: missing 33:53077 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::~ConsoleClass234 */
/* RECON: missing 33:53084 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::checkObjectRange */
/* RECON: missing 33:53086 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::getObjectRange */
/* RECON: missing 33:53116 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::objectHasRange */
/* RECON: missing 33:53145 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::getObjectRangeAsString */
/* RECON: missing 33:53208 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::objectHasRange */
/* RECON: missing 33:53402 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::isObjectActive */
/* RECON: missing 33:53411 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::setArgFromString */
/* RECON: missing 33:53556 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::~ConsoleClass123 */
/* RECON: missing 33:53667 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::setArgFromString */
/* RECON: missing 33:53740 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::checkObjectRange */
/* RECON: missing 33:53854 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::~ConsoleClass93 */
/* RECON: missing 33:53857 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::executeObjectMethod */
/* RECON: missing 33:53902 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::~ConsoleClass135 */
/* RECON: missing 33:53971 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::getReturnValueAsString */
/* RECON: missing 33:54166 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::setArgFromString */
/* RECON: missing 33:54341 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass139::executeObjectMethod */
/* RECON: missing 33:54351 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::~ConsoleClass197 */
/* RECON: missing 33:54387 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::isObjectActive */
/* RECON: missing 33:54414 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::setArgFromString */
/* RECON: missing 33:54520 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::~ConsoleClass409 */
/* RECON: missing 33:54564 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::~ConsoleClass235 */
/* RECON: missing 33:54578 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:54623 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::getReturnValueAsString */
/* RECON: missing 33:54660 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::getReturnValueAsString */
/* RECON: missing 33:54725 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::checkObjectRange */
/* RECON: missing 33:54795 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::isObjectActive */
/* RECON: missing 33:54800 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::objectHasRange */
/* RECON: missing 33:54877 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::executeObjectMethod */
/* RECON: missing 33:54971 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::objectHasRange */
/* RECON: missing 33:54989 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::executeObjectMethod */
/* RECON: missing 33:55080 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::setArgFromString */
/* RECON: missing 33:55158 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass231::checkObjectRange */
/* RECON: missing 33:55268 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::getObjectRange */
/* RECON: missing 33:55289 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::~ConsoleClass239 */
/* RECON: missing 33:55418 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass366::getObjectRangeAsString */
/* RECON: missing 33:55474 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass113::executeObjectMethod */
/* RECON: missing 33:55513 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::~ConsoleClass92 */
/* RECON: missing 33:55534 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::getObjectRange */
/* RECON: missing 33:55586 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::getReturnValueAsString */
/* RECON: missing 33:55653 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::checkObjectRange */
/* RECON: missing 33:55777 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass290::executeObjectMethod */
/* RECON: missing 33:56153 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::getObjectRangeAsString */
/* RECON: missing 33:56170 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::setArgFromString */
/* RECON: missing 33:56259 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::getReturnValueAsString */
/* RECON: missing 33:56367 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass238::objectHasRange */
/* RECON: missing 33:56459 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::isObjectActive */
/* RECON: missing 33:56507 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::setArgFromString */
/* RECON: missing 33:56530 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::checkObjectRange */
/* RECON: missing 33:56910 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::getReturnValueAsString */
/* RECON: missing 33:56995 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::getReturnValueAsString */
/* RECON: missing 33:57126 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::getObjectRange */
/* RECON: missing 33:57173 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::checkObjectRange */
/* RECON: missing 33:57206 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::executeObjectMethod */
/* RECON: missing 33:57293 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::~ConsoleClass105 */
/* RECON: missing 33:57411 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::getReturnValueAsString */
/* RECON: missing 33:57464 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:57604 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::getObjectRangeAsString */
/* RECON: missing 33:57625 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::getReturnValueAsString */
/* RECON: missing 33:57667 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::executeObjectMethod */
/* RECON: missing 33:57695 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::getObjectRangeAsString */
/* RECON: missing 33:57698 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::setArgFromString */
/* RECON: missing 33:57716 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass320::executeObjectMethod */
/* RECON: missing 33:57728 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::getObjectRangeAsString */
/* RECON: missing 33:57761 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass190::~ConsoleClass190 */
/* RECON: missing 33:57785 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::~ConsoleClass408 */
/* RECON: missing 33:57958 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::getObjectRangeAsString */
/* RECON: missing 33:57972 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::~ConsoleClass235 */
/* RECON: missing 33:58013 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass143::~ConsoleClass143 */
/* RECON: missing 33:58089 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::executeObjectMethod */
/* RECON: missing 33:58099 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:58271 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::setArgFromString */
/* RECON: missing 33:58290 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::~ConsoleClass278 */
/* RECON: missing 33:58457 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::getObjectRangeAsString */
/* RECON: missing 33:58469 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::getReturnValueAsString */
/* RECON: missing 33:58480 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::getObjectRange */
/* RECON: missing 33:58570 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::~ConsoleClass99 */
/* RECON: missing 33:58712 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::~ConsoleClass251 */
/* RECON: missing 33:58717 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::getObjectRangeAsString */
/* RECON: missing 33:58768 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::getObjectRange */
/* RECON: missing 33:58778 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::getReturnValueAsString */
/* RECON: missing 33:58804 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::getObjectRange */
/* RECON: missing 33:58909 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::getReturnValueAsString */
/* RECON: missing 33:58959 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::objectHasRange */
/* RECON: missing 33:59078 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::getObjectRange */
/* RECON: missing 33:59170 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::checkObjectRange */
/* RECON: missing 33:59238 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass356::isObjectActive */
/* RECON: missing 33:59310 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass133::isObjectActive */
/* RECON: missing 33:59345 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:59354 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:59370 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::checkObjectRange */
/* RECON: missing 33:59453 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::getReturnValueAsString */
/* RECON: missing 33:59471 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::setArgFromString */
/* RECON: missing 33:59496 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass135::checkObjectRange */
/* RECON: missing 33:59557 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass411::checkObjectRange */
/* RECON: missing 33:59561 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::objectHasRange */
/* RECON: missing 33:59632 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::checkObjectRange */
/* RECON: missing 33:59659 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass413::~ConsoleClass413 */
/* RECON: missing 33:59663 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::~ConsoleClass107 */
/* RECON: missing 33:59821 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::objectHasRange */
/* RECON: missing 33:59830 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::executeObjectMethod */
/* RECON: missing 33:59930 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass408::objectHasRange */
/* RECON: missing 33:59949 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass120::~ConsoleClass120 */
/* RECON: missing 33:60035 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass365::~ConsoleClass365 */
/* RECON: missing 33:60470 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::~ConsoleClass155 */
/* RECON: missing 33:60477 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass112::~ConsoleClass112 */
/* RECON: missing 33:60535 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass385::~ConsoleClass385 */
/* RECON: missing 33:60623 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:60690 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass250::getObjectRange */
/* RECON: missing 33:60729 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::objectHasRange */
/* RECON: missing 33:60773 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::~ConsoleClass232 */
/* RECON: missing 33:60860 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass224::isObjectActive */
/* RECON: missing 33:60873 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass92::executeObjectMethod */
/* RECON: missing 33:60900 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::~ConsoleClass194 */
/* RECON: missing 33:60928 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass155::getObjectRangeAsString */
/* RECON: missing 33:61036 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::getObjectRange */
/* RECON: missing 33:61046 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass130::executeObjectMethod */
/* RECON: missing 33:61117 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass193::getObjectRangeAsString */
/* RECON: missing 33:61182 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::~ConsoleClass349 */
/* RECON: missing 33:61337 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::getObjectRangeAsString */
/* RECON: missing 33:61579 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass308::getObjectRange */
/* RECON: missing 33:61615 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::setArgFromString */
/* RECON: missing 33:61658 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::checkObjectRange */
/* RECON: missing 33:61788 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::getObjectRangeAsString */
/* RECON: missing 33:61925 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass187::isObjectActive */
/* RECON: missing 33:62003 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::~ConsoleClass409 */
/* RECON: missing 33:62007 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::executeObjectMethod */
/* RECON: missing 33:62081 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::getObjectRange */
/* RECON: missing 33:62126 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass353::checkObjectRange */
/* RECON: missing 33:62196 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass111::isObjectActive */
/* RECON: missing 33:62335 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::setArgFromString */
/* RECON: missing 33:62354 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:62423 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass174::getObjectRange */
/* RECON: missing 33:62471 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::getObjectRange */
/* RECON: missing 33:62633 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::setArgFromString */
/* RECON: missing 33:62687 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass107::isObjectActive */
/* RECON: missing 33:62831 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass234::checkObjectRange */
/* RECON: missing 33:62832 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass114::getObjectRangeAsString */
/* RECON: missing 33:63023 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass188::objectHasRange */
/* RECON: missing 33:63065 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass134::checkObjectRange */
/* RECON: missing 33:63124 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:63182 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:63254 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:63505 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass399::~ConsoleClass399 */
/* RECON: missing 33:63571 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::objectHasRange */
/* RECON: missing 33:63580 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass239::objectHasRange */
/* RECON: missing 33:63584 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::objectHasRange */
/* RECON: missing 33:63905 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass309::objectHasRange */
/* RECON: missing 33:63969 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::objectHasRange */
/* RECON: missing 33:64066 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::~ConsoleClass197 */
/* RECON: missing 33:64074 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass160::setArgFromString */
/* RECON: missing 33:64160 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass266::~ConsoleClass266 */
/* RECON: missing 33:64300 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass354::isObjectActive */
/* RECON: missing 33:64513 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass123::isObjectActive */
/* RECON: missing 33:64528 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::~ConsoleClass386 */
/* RECON: missing 33:64548 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::~ConsoleClass233 */
/* RECON: missing 33:64632 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass99::getObjectRange */
/* RECON: missing 33:64655 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass105::setArgFromString */
/* RECON: missing 33:64714 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass310::objectHasRange */
/* RECON: missing 33:64983 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::isObjectActive */
/* RECON: missing 33:65011 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass93::getObjectRange */
/* RECON: missing 33:65213 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass223::checkObjectRange */
/* RECON: missing 33:65262 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass313::~ConsoleClass313 */
/* RECON: missing 33:65339 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass184::executeObjectMethod */
/* RECON: missing 33:65382 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::getReturnValueAsString */
/* RECON: missing 33:65384 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass410::setArgFromString */
/* RECON: missing 33:65435 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass412::~ConsoleClass412 */
/* RECON: missing 33:65460 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass235::getObjectRange */
/* RECON: missing 33:65464 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass232::~ConsoleClass232 */
/* RECON: missing 33:65474 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::getObjectRangeAsString */
/* RECON: missing 33:65482 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass127::~ConsoleClass127 */
/* RECON: missing 33:65575 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass186::~ConsoleClass186 */
/* RECON: missing 33:65948 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass194::getObjectRange */
/* RECON: missing 33:66254 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass121::~ConsoleClass121 */
/* RECON: missing 33:66294 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass197::getObjectRangeAsString */
/* RECON: missing 33:66589 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass381::getObjectRangeAsString */
/* RECON: missing 33:66676 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass233::getObjectRangeAsString */
/* RECON: missing 33:66854 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::executeObjectMethod */
/* RECON: missing 33:66935 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass409::objectHasRange */
/* RECON: missing 33:67085 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:67182 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass349::~ConsoleClass349 */
/* RECON: missing 33:67248 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass237::setArgFromString */
/* RECON: missing 33:67460 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass251::isObjectActive */
/* RECON: missing 33:67511 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass104::getObjectRange */
/* RECON: missing 33:67539 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass225::getObjectRangeAsString */
/* RECON: missing 33:67549 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass148::objectHasRange */
/* RECON: missing 33:67600 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::setArgFromString */
/* RECON: missing 33:67622 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::isObjectActive */
/* RECON: missing 33:67644 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass252::objectHasRange */
/* RECON: missing 33:67879 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass278::~ConsoleClass278 */
/* RECON: missing 33:67922 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass98::executeObjectMethod */
/* RECON: missing 33:67978 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass386::isObjectActive */
/* RECON: missing 33:67987 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass150::getObjectRangeAsString */
/* RECON: missing 33:68038 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass131::getObjectRange */
/* RECON: missing 33:68099 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass195::executeObjectMethod */
/* RECON: missing 33:68158 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass380::~ConsoleClass380 */
/* RECON: missing 33:68215 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass185::getReturnValueAsString */
/* RECON: missing 33:68355 dice::hfe::world::_GLOBAL__N_Game_Objects_Base_ModuleWorldObjTemplBase.cppB5UIPb::ConsoleClass89::checkObjectRange */
