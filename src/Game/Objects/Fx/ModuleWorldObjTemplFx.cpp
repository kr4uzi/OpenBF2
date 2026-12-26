/* RECON: partial 33:7872 */ #line 1 "Game/Objects/Fx/ModuleWorldObjTemplFx.cpp"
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
extern const unsigned int CID_AirDraftEffectBundleTemplate;
extern const unsigned int CID_DecalTemplate;
extern const unsigned int CID_EffectBundleTemplate;
extern const unsigned int CID_EmitterTemplate;
extern const unsigned int CID_EnvMapTemplate;
extern const unsigned int CID_GroundEffectBundleTemplate;
extern const unsigned int CID_MeshParticleSystemTemplate;
extern const unsigned int CID_NonScreenAlignedParticleSystemTemplate;
extern const unsigned int CID_ParticleSystemEmitterTemplate;
extern const unsigned int CID_ParticleTemplate;
extern const unsigned int CID_SpriteParticleSystemTemplate;
extern const unsigned int CID_TrailSystemTemplate;
extern const unsigned int CID_WheelEffectBundleTemplate;
class DecalTemplate
{
public:
    bool getAnimationEnable() const;
    bool getAnimationRandomizedStartFrame() const;
    bool getIsStatic() const;
    bool getUsedOnTransparentMaterials() const;
    float getAnimationSpeed() const;
    float getRandomColorIntensity() const;
    float getRandomRotation() const;
    float getRandomSize() const;
    float getRotation() const;
    float getSize();
    unsigned int getAnimationFrameCount() const;
    unsigned int getAnimationFrameCountX() const;
    unsigned int getAnimationFrameHeight() const;
    unsigned int getAnimationFrameWidth() const;
    void setAnimationEnable(bool);
    void setAnimationFrameCount(unsigned int);
    void setAnimationFrameCountX(unsigned int);
    void setAnimationFrameHeight(unsigned int);
    void setAnimationFrameWidth(unsigned int);
    void setAnimationRandomizedStartFrame(bool);
    void setAnimationSpeed(float);
    void setIsStatic(bool);
    void setRandomColorIntensity(float);
    void setRandomRotation(float);
    void setRandomSize(float);
    void setRotation(float);
    void setSize(float);
    void setUsedOnTransparentMaterials(bool);
};
class EffectBundleTemplate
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
    virtual void unresolvedSlot61();
    virtual void unresolvedSlot62();
    virtual void unresolvedSlot63();
    virtual void unresolvedSlot64();
    virtual void unresolvedSlot65();
    virtual void unresolvedSlot66();
    virtual void unresolvedSlot67();
    virtual void unresolvedSlot68();
    virtual void unresolvedSlot69();
    virtual void unresolvedSlot70();
    virtual void unresolvedSlot71();
    virtual void unresolvedSlot72();
    virtual void unresolvedSlot73();
    virtual void unresolvedSlot74();
    virtual void unresolvedSlot75();
    virtual void unresolvedSlot76();
    virtual void unresolvedSlot77();
    virtual void unresolvedSlot78();
    virtual void unresolvedSlot79();
    virtual void setEmitFrequencyScaleFactorLowerBound(float);
    virtual float getEmitFrequencyScaleFactorLowerBound() const;
};
class EmitterTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[356];
    float m_emitterSpeedScale;
    bool m_startAtCreation;
    unsigned char m_unresolved361[7];
    float m_intensityAtSpeed;
    float m_lodDistance;
    unsigned char m_unresolved376[532];
    bool m_useCameraOrientation;
    unsigned char m_unresolved909[227];
    bool m_hasOverDamage;
    bool m_noPhysics;
    bool m_addChild;
    unsigned char m_unresolved1139[2];
    bool m_moveToWaterSurface;
    unsigned char m_unresolved1142[6];
    bool m_randomizeGeomPart;
    unsigned char m_unresolved1149[3];
    int m_geometryPartId;
};
class EnvMapTemplate
{
public:
    bool getIsStatic() const;
    void setIsStatic(bool);
};
class MeshParticleSystemTemplate
{
public:
    bool getWriteZ() const;
    void setWriteZ(bool);
};
class NonScreenAlignedParticleSystemTemplate
{
public:
    bool getAnimationEnable() const;
    bool getAnimationPlayOnce() const;
    bool getAnimationRandomizedStartFrame() const;
    float getAnimationSpeed() const;
    float getRandomRotation() const;
    float getRandomRotationSpeed() const;
    float getRotationSpeed() const;
    float getSelfShadowIntensity() const;
    unsigned int getAnimationFrameCount() const;
    unsigned int getAnimationFrameCountX() const;
    unsigned int getAnimationFrameHeight() const;
    unsigned int getAnimationFrameWidth() const;
    void setAnimationEnable(bool);
    void setAnimationFrameCount(unsigned int);
    void setAnimationFrameCountX(unsigned int);
    void setAnimationFrameHeight(unsigned int);
    void setAnimationFrameWidth(unsigned int);
    void setAnimationPlayOnce(bool);
    void setAnimationRandomizedStartFrame(bool);
    void setAnimationSpeed(float);
    void setRandomRotation(float);
    void setRandomRotationSpeed(float);
    void setRotationSpeed(float);
    void setSelfShadowIntensity(float);
};
class ParticleSystemEmitterTemplate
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
    virtual void unresolvedSlot61();
    virtual void unresolvedSlot62();
    virtual void unresolvedSlot63();
    virtual void unresolvedSlot64();
    virtual void unresolvedSlot65();
    virtual void unresolvedSlot66();
    virtual void unresolvedSlot67();
    virtual void unresolvedSlot68();
    virtual void unresolvedSlot69();
    virtual void unresolvedSlot70();
    virtual void unresolvedSlot71();
    virtual void unresolvedSlot72();
    virtual void unresolvedSlot73();
    virtual void unresolvedSlot74();
    virtual void unresolvedSlot75();
    virtual void unresolvedSlot76();
    virtual void unresolvedSlot77();
    virtual void unresolvedSlot78();
    virtual void unresolvedSlot79();
    virtual void unresolvedSlot80();
    virtual void setSpeedFromParticle(float);
    virtual float getSpeedFromParticle() const;
};
class ParticleTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[68];
    bool m_hasCollisionPhysics;
    unsigned char m_unresolved69[3];
    unsigned int m_collisionGroups;
    unsigned char m_unresolved76[8];
    bool m_hasMobilePhysics;
    unsigned char m_unresolved85[27];
    float m_mass;
    unsigned char m_unresolved116[41];
    bool m_usedOnTransparentSurface;
    unsigned char m_unresolved158[2];
    float m_floaterMod;
    int m_otherCollisionLod;
};
class SpriteParticleSystemTemplate
{
public:
    bool getAnimationEnable() const;
    bool getAnimationPlayOnce() const;
    bool getAnimationRandomizedStartFrame() const;
    bool getNearCullingEnable() const;
    float getAnimationSpeed() const;
    float getRandomRotation() const;
    float getRandomRotationSpeed() const;
    float getRotationSpeed() const;
    float getSelfShadowIntensity() const;
    float getWindAgingFactor() const;
    float getWindSpeedAgeDistance() const;
    unsigned int getAnimationFrameCount() const;
    unsigned int getAnimationFrameCountX() const;
    unsigned int getAnimationFrameHeight() const;
    unsigned int getAnimationFrameWidth() const;
    void setAnimationEnable(bool);
    void setAnimationFrameCount(unsigned int);
    void setAnimationFrameCountX(unsigned int);
    void setAnimationFrameHeight(unsigned int);
    void setAnimationFrameWidth(unsigned int);
    void setAnimationPlayOnce(bool);
    void setAnimationRandomizedStartFrame(bool);
    void setAnimationSpeed(float);
    void setNearCullingEnable(bool);
    void setRandomRotation(float);
    void setRandomRotationSpeed(float);
    void setRotationSpeed(float);
    void setSelfShadowIntensity(float);
    void setWindAgingFactor(float);
    void setWindSpeedAgeDistance(float);
};
class SpriteParticleSystemTemplateBase
{
public:
    float getDirectionalScale() const;
    void setDirectionalScale(float);
};
class TrailSystemTemplate
{
public:
    bool getAnimationEnable() const;
    float getAnimationSpeed() const;
    float getFadeInFactor() const;
    float getFadeOutFactor() const;
    float getMinTrailVelocity() const;
    float getTextureOffsetVelocity() const;
    float getTextureTileFactor() const;
    unsigned int getAnimationFrameCount() const;
    unsigned int getAnimationFrameCountX() const;
    unsigned int getAnimationFrameHeight() const;
    unsigned int getAnimationFrameWidth() const;
    unsigned int getNumPlanes() const;
    void setAnimationEnable(bool);
    void setAnimationFrameCount(unsigned int);
    void setAnimationFrameCountX(unsigned int);
    void setAnimationFrameHeight(unsigned int);
    void setAnimationFrameWidth(unsigned int);
    void setAnimationSpeed(float);
    void setFadeInFactor(float);
    void setFadeOutFactor(float);
    void setMinTrailVelocity(float);
    void setNumPlanes(unsigned int);
    void setTextureOffsetVelocity(float);
    void setTextureTileFactor(float);
};
class WheelEffectBundleTemplate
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
    virtual void unresolvedSlot61();
    virtual void unresolvedSlot62();
    virtual void unresolvedSlot63();
    virtual void unresolvedSlot64();
    virtual void unresolvedSlot65();
    virtual void unresolvedSlot66();
    virtual void unresolvedSlot67();
    virtual void unresolvedSlot68();
    virtual void setEmitDirectionZFromSpeedDof(bool);
    virtual bool getEmitDirectionZFromSpeedDof() const;
};


namespace {
static std::list<ConsoleObject*> objTempFxList;
static SetConsoleClassDefaults ObjectTemplatefullAccessSetConsoleClassDefaults("ObjectTemplate", 2, 0);
class ConsoleClass83 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass83()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isStatic";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EnvMapTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EnvMapTemplate*>(getActiveTemplate(CID_EnvMapTemplate))->getIsStatic();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EnvMapTemplate*>(getActiveTemplate(CID_EnvMapTemplate))->setIsStatic(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:55885 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:55184 */ {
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
class ConsoleClass88 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass88()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isStatic";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getIsStatic();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setIsStatic(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:49837 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "usedOnTransparentMaterials";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getUsedOnTransparentMaterials();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setUsedOnTransparentMaterials(argument);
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
static ConsoleClass89 consoleObject89;
class ConsoleClass92 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass92()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomColorIntensity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getRandomColorIntensity();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setRandomColorIntensity(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:66236 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
class ConsoleClass94 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass94()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getRandomSize();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setRandomSize(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:67687 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "size";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getSize();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setSize(argument);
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
        m_functionName = "randomRotation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getRandomRotation();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setRandomRotation(argument);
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
        m_functionName = "rotation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getRotation();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setRotation(argument);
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
        m_functionName = "animationEnable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getAnimationEnable();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setAnimationEnable(argument);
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
static ConsoleClass98 consoleObject98;
class ConsoleClass99 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass99()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getAnimationSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setAnimationSpeed(argument);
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
        m_functionName = "animationFrameWidth";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getAnimationFrameWidth();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setAnimationFrameWidth(argument);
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
static ConsoleClass100 consoleObject100;
class ConsoleClass101 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass101()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getAnimationFrameHeight();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setAnimationFrameHeight(argument);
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
static ConsoleClass101 consoleObject101;
class ConsoleClass104 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass104()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationRandomizedStartFrame";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getAnimationRandomizedStartFrame();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setAnimationRandomizedStartFrame(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:60523 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:45693 */ {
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
static ConsoleClass104 consoleObject104;
class ConsoleClass105 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass105()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameCount";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getAnimationFrameCount();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setAnimationFrameCount(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:43466 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:20528 */ {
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
static ConsoleClass105 consoleObject105;
class ConsoleClass106 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass106()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameCountX";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DecalTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->getAnimationFrameCountX();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DecalTemplate*>(getActiveTemplate(CID_DecalTemplate))->setAnimationFrameCountX(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:62333 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:51432 */ {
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
static ConsoleClass106 consoleObject106;
class ConsoleClass114 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass114()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "useCameraOrientation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_useCameraOrientation;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_useCameraOrientation = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:20151 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:35262 */ {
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
        m_functionName = "looping";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:21831 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass115 consoleObject115;
class ConsoleClass116 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass116()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startAtCreation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_startAtCreation;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_startAtCreation = argument;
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
static ConsoleClass116 consoleObject116;
class ConsoleClass117 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass117()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "intensityAtSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_intensityAtSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_intensityAtSpeed = argument;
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
static ConsoleClass117 consoleObject117;
class ConsoleClass118 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass118()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "addEmitterSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "emitterSpeedScale";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_emitterSpeedScale;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_emitterSpeedScale = argument;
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
static ConsoleClass119 consoleObject119;
class ConsoleClass121 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass121()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startProbability";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
class ConsoleClass122 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass122()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "lodDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_lodDistance;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_lodDistance = argument;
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
static ConsoleClass122 consoleObject122;
class ConsoleClass140 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass140()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zRotationSnap";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:47238 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "hasOverDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_hasOverDamage;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_hasOverDamage = argument;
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
static ConsoleClass141 consoleObject141;
class ConsoleClass142 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass142()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "noPhysics";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_noPhysics;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_noPhysics = argument;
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
        m_functionName = "showInFirstPerson";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
class ConsoleClass144 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass144()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "showInThirdPerson";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass144 consoleObject144;
class ConsoleClass145 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass145()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "addChild";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_addChild;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_addChild = argument;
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
static ConsoleClass145 consoleObject145;
class ConsoleClass146 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass146()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "moveToWaterSurface";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_moveToWaterSurface;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_moveToWaterSurface = argument;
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
static ConsoleClass146 consoleObject146;
class ConsoleClass155 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass155()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomizeGeomPart";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_randomizeGeomPart;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_randomizeGeomPart = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:32668 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass155 consoleObject155;
class ConsoleClass156 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass156()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "useGeomPart";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_geometryPartId;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EmitterTemplate*>(getActiveTemplate(CID_EmitterTemplate))->m_geometryPartId = argument;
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
static ConsoleClass156 consoleObject156;
class ConsoleClass167 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass167()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:54596 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass167 consoleObject167;
class ConsoleClass168 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass168()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "usedOnTransparentSurface";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_usedOnTransparentSurface;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_usedOnTransparentSurface = argument;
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
static ConsoleClass168 consoleObject168;
class ConsoleClass170 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass170()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:24618 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:10994 */ {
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
static ConsoleClass170 consoleObject170;
class ConsoleClass172 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass172()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_hasMobilePhysics;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_hasMobilePhysics = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:55233 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass172 consoleObject172;
class ConsoleClass173 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass173()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_hasCollisionPhysics;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_hasCollisionPhysics = argument;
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
static ConsoleClass173 consoleObject173;
class ConsoleClass180 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass180()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_collisionGroups;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const unsigned int argument = *reinterpret_cast<const unsigned int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_collisionGroups = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:62822 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass180 consoleObject180;
class ConsoleClass188 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass188()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_mass;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_mass = argument;
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:24011 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass188 consoleObject188;
class ConsoleClass192 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass192()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:13270 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass192 consoleObject192;
class ConsoleClass193 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass193()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_floaterMod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_floaterMod = argument;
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
static ConsoleClass193 consoleObject193;
class ConsoleClass194 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass194()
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
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_otherCollisionLod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ParticleTemplate*>(getActiveTemplate(CID_ParticleTemplate))->m_otherCollisionLod = argument;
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
static ConsoleClass194 consoleObject194;
class ConsoleClass198 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass198()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sizeModifierX";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:38926 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
class ConsoleClass199 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass199()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sizeModifierY";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass199 consoleObject199;
class ConsoleClass200 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass200()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sizeModifierZ";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass200 consoleObject200;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCEmitterSetConsoleClassDefaults("ObjectTemplate", 2, 21);
class ConsoleClass267 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass267()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isLocalSystem";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:50630 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass267 consoleObject267;
class ConsoleClass268 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass268()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "emitFrequency";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
class ConsoleClass269 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass269()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "emitTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass269 consoleObject269;
class ConsoleClass270 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass270()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "emitDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass270 consoleObject270;
class ConsoleClass271 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass271()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isLooping";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass271 consoleObject271;
class ConsoleClass272 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass272()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isStaticSystem";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass272 consoleObject272;
class ConsoleClass274 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass274()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "nearCullingEnable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getNearCullingEnable();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setNearCullingEnable(argument);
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
class ConsoleClass280 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass280()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "preWarmTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:49976 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "randomSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass281 consoleObject281;
class ConsoleClass282 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass282()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "emitSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass282 consoleObject282;
class ConsoleClass290 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass290()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "radialDirection";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:48046 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "randomRadialDirection";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass291 consoleObject291;
class ConsoleClass294 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass294()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "blurryVisionTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:67018 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:37428 */ {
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
        m_functionName = "blurryVisionHoldTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:49891 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "minGasCloudRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass296 consoleObject296;
class ConsoleClass297 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass297()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxGasCloudRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass297 consoleObject297;
class ConsoleClass298 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass298()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gasCloudRadiusTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass298 consoleObject298;
class ConsoleClass299 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass299()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gasCloudDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass299 consoleObject299;
class ConsoleClass301 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass301()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "showInFirstPerson";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass301 consoleObject301;
class ConsoleClass302 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass302()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "showInThirdPerson";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass302 consoleObject302;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCRenderingSetConsoleClassDefaults("ObjectTemplate", 2, 22);
class ConsoleClass311 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass311()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "writeZ";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_MeshParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<MeshParticleSystemTemplate*>(getActiveTemplate(CID_MeshParticleSystemTemplate))->getWriteZ();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<MeshParticleSystemTemplate*>(getActiveTemplate(CID_MeshParticleSystemTemplate))->setWriteZ(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:34974 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass311 consoleObject311;
class ConsoleClass317 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass317()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "numPlanes";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getNumPlanes();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setNumPlanes(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:20269 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:14500 */ {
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
static ConsoleClass317 consoleObject317;
class ConsoleClass319 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass319()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "textureTileFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getTextureTileFactor();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setTextureTileFactor(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:29818 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:46430 */ {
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
static ConsoleClass319 consoleObject319;
class ConsoleClass320 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass320()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "textureOffsetVelocity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getTextureOffsetVelocity();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setTextureOffsetVelocity(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:57661 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCAnimationSetConsoleClassDefaults("ObjectTemplate", 2, 23);
class ConsoleClass328 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass328()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationEnable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getAnimationEnable();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setAnimationEnable(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:43524 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass328 consoleObject328;
class ConsoleClass329 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass329()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationPlayOnce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getAnimationPlayOnce();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setAnimationPlayOnce(argument);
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
static ConsoleClass329 consoleObject329;
class ConsoleClass330 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass330()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getAnimationSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setAnimationSpeed(argument);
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
static ConsoleClass330 consoleObject330;
class ConsoleClass331 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass331()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameWidth";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getAnimationFrameWidth();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setAnimationFrameWidth(argument);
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
static ConsoleClass331 consoleObject331;
class ConsoleClass332 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass332()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getAnimationFrameHeight();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setAnimationFrameHeight(argument);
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
static ConsoleClass332 consoleObject332;
class ConsoleClass335 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass335()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationRandomizedStartFrame";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getAnimationRandomizedStartFrame();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setAnimationRandomizedStartFrame(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:62746 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:65672 */ {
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
static ConsoleClass335 consoleObject335;
class ConsoleClass336 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass336()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameCount";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getAnimationFrameCount();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setAnimationFrameCount(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:18730 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:27357 */ {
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
static ConsoleClass336 consoleObject336;
class ConsoleClass337 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass337()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameCountX";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getAnimationFrameCountX();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setAnimationFrameCountX(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:29095 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:51893 */ {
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
static ConsoleClass337 consoleObject337;
class ConsoleClass338 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass338()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationEnable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getAnimationEnable();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setAnimationEnable(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:60082 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:52124 */ {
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
static ConsoleClass338 consoleObject338;
class ConsoleClass339 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass339()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getAnimationSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setAnimationSpeed(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:10965 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass339 consoleObject339;
class ConsoleClass340 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass340()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameWidth";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getAnimationFrameWidth();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setAnimationFrameWidth(argument);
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
static ConsoleClass340 consoleObject340;
class ConsoleClass341 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass341()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getAnimationFrameHeight();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setAnimationFrameHeight(argument);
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
static ConsoleClass341 consoleObject341;
class ConsoleClass344 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass344()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameCount";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getAnimationFrameCount();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setAnimationFrameCount(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:23409 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:29683 */ {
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
static ConsoleClass344 consoleObject344;
class ConsoleClass345 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass345()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameCountX";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getAnimationFrameCountX();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setAnimationFrameCountX(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:61907 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:61960 */ {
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
static ConsoleClass345 consoleObject345;
class ConsoleClass347 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass347()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationEnable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getAnimationEnable();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setAnimationEnable(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:35463 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass347 consoleObject347;
class ConsoleClass348 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass348()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationPlayOnce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getAnimationPlayOnce();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setAnimationPlayOnce(argument);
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
static ConsoleClass348 consoleObject348;
class ConsoleClass349 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass349()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getAnimationSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setAnimationSpeed(argument);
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
static ConsoleClass349 consoleObject349;
class ConsoleClass350 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass350()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameWidth";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getAnimationFrameWidth();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setAnimationFrameWidth(argument);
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
static ConsoleClass350 consoleObject350;
class ConsoleClass351 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass351()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getAnimationFrameHeight();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setAnimationFrameHeight(argument);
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
static ConsoleClass351 consoleObject351;
class ConsoleClass354 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass354()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationRandomizedStartFrame";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getAnimationRandomizedStartFrame();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setAnimationRandomizedStartFrame(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:48081 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:62208 */ {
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
static ConsoleClass354 consoleObject354;
class ConsoleClass355 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass355()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameCount";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getAnimationFrameCount();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setAnimationFrameCount(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:58914 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:44862 */ {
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
static ConsoleClass355 consoleObject355;
class ConsoleClass356 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass356()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animationFrameCountX";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getAnimationFrameCountX();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setAnimationFrameCountX(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:19989 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:17763 */ {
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
static ConsoleClass356 consoleObject356;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCParticleSetConsoleClassDefaults("ObjectTemplate", 2, 19);
class ConsoleClass362 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass362()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeToLive";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:33742 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    /* RECON: different 33:50019 */ {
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
static ConsoleClass362 consoleObject362;
class ConsoleClass363 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass363()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomTimeToLive";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:43525 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass363 consoleObject363;
class ConsoleClass365 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass365()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "LightAffectionFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass365 consoleObject365;
class ConsoleClass371 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass371()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fadeInFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getFadeInFactor();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setFadeInFactor(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:44178 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass371 consoleObject371;
class ConsoleClass372 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass372()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fadeOutFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getFadeOutFactor();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setFadeOutFactor(argument);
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
static ConsoleClass372 consoleObject372;
class ConsoleClass373 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass373()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minTrailVelocity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TrailSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->getMinTrailVelocity();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TrailSystemTemplate*>(getActiveTemplate(CID_TrailSystemTemplate))->setMinTrailVelocity(argument);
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
static ConsoleClass373 consoleObject373;
class ConsoleClass375 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass375()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomIntensity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass375 consoleObject375;
class ConsoleClass376 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass376()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "selfShadowIntensity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getSelfShadowIntensity();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setSelfShadowIntensity(argument);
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
static ConsoleClass376 consoleObject376;
class ConsoleClass377 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass377()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "selfShadowIntensity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getSelfShadowIntensity();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setSelfShadowIntensity(argument);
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
static ConsoleClass377 consoleObject377;
class ConsoleClass378 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass378()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "lightMapIntensityOffset";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass378 consoleObject378;
class ConsoleClass379 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass379()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "alphaCull";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass379 consoleObject379;
class ConsoleClass381 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass381()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ParticleMaxSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass381 consoleObject381;
class ConsoleClass382 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass382()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass382 consoleObject382;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCPhysicsSetConsoleClassDefaults("ObjectTemplate", 2, 1);
class ConsoleClass387 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass387()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "directionalScale";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_MeshParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplateBase*>(getActiveTemplate(CID_MeshParticleSystemTemplate))->getDirectionalScale();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplateBase*>(getActiveTemplate(CID_MeshParticleSystemTemplate))->setDirectionalScale(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:22588 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "alignRotationToSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass388 consoleObject388;
class ConsoleClass396 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass396()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomRotationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getRandomRotationSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setRandomRotationSpeed(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:34775 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
        m_functionName = "rotationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getRotationSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setRotationSpeed(argument);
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
static ConsoleClass397 consoleObject397;
class ConsoleClass400 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass400()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomRotationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getRandomRotationSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setRandomRotationSpeed(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:19643 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass400 consoleObject400;
class ConsoleClass401 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass401()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "rotationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getRotationSpeed();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setRotationSpeed(argument);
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
static ConsoleClass401 consoleObject401;
class ConsoleClass404 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass404()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomRotation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getRandomRotation();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setRandomRotation(argument);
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
static ConsoleClass404 consoleObject404;
class ConsoleClass406 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass406()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "randomRotation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->getRandomRotation();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<NonScreenAlignedParticleSystemTemplate*>(getActiveTemplate(CID_NonScreenAlignedParticleSystemTemplate))->setRandomRotation(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:30662 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass406 consoleObject406;
class ConsoleClass412 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass412()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gravity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:36291 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass412 consoleObject412;
class ConsoleClass414 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass414()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "airResistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:32753 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass414 consoleObject414;
class ConsoleClass416 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass416()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "windAffectionFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:16375 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass416 consoleObject416;
class ConsoleClass417 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass417()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "speedFromParticle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ParticleSystemEmitterTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ParticleSystemEmitterTemplate*>(getActiveTemplate(CID_ParticleSystemEmitterTemplate))->getSpeedFromParticle();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ParticleSystemEmitterTemplate*>(getActiveTemplate(CID_ParticleSystemEmitterTemplate))->setSpeedFromParticle(argument);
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
static ConsoleClass417 consoleObject417;
class ConsoleClass419 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass419()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collisionEnable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass419 consoleObject419;
class ConsoleClass420 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass420()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collisionSpeedAlongNormal";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass420 consoleObject420;
class ConsoleClass421 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass421()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collisionSpeedAlongPlane";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass421 consoleObject421;
class ConsoleClass423 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass423()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "forceToWaterSurface";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass423 consoleObject423;
class ConsoleClass424 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass424()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "waterSurfaceOffset";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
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
static ConsoleClass424 consoleObject424;
class ConsoleClass426 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass426()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "windAgingFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getWindAgingFactor();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setWindAgingFactor(argument);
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
static ConsoleClass426 consoleObject426;
class ConsoleClass427 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass427()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "windSpeedAgeDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SpriteParticleSystemTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->getWindSpeedAgeDistance();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SpriteParticleSystemTemplate*>(getActiveTemplate(CID_SpriteParticleSystemTemplate))->setWindSpeedAgeDistance(argument);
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
static ConsoleClass427 consoleObject427;
class ConsoleClass434 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass434()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AirDraftEffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass434 consoleObject434;
class ConsoleClass435 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass435()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AirDraftEffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass435 consoleObject435;
class ConsoleClass436 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass436()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "engineInfluence";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AirDraftEffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass436 consoleObject436;
class ConsoleClass437 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass437()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "alignEffectTransformation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AirDraftEffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass437 consoleObject437;
class ConsoleClass443 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass443()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxTriggerDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GroundEffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:22473 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass443 consoleObject443;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCEffectBundleSettingsSetConsoleClassDefaults("ObjectTemplate", 2, 25);
class ConsoleClass478 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass478()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startOnEffects";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass478 consoleObject478;
class ConsoleClass479 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass479()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "stopOnEffects";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass479 consoleObject479;
class ConsoleClass480 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass480()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startAtCreation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass480 consoleObject480;
class ConsoleClass481 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass481()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "speedFromPhysics";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass481 consoleObject481;
class ConsoleClass483 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass483()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "emitDirectionZFromSpeedDof";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_WheelEffectBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<WheelEffectBundleTemplate*>(getActiveTemplate(CID_WheelEffectBundleTemplate))->getEmitDirectionZFromSpeedDof();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<WheelEffectBundleTemplate*>(getActiveTemplate(CID_WheelEffectBundleTemplate))->setEmitDirectionZFromSpeedDof(argument);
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
static ConsoleClass483 consoleObject483;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCAlphaIntensitySetConsoleClassDefaults("ObjectTemplate", 2, 26);
class ConsoleClass490 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass490()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "alphaIntensityUsed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:12616 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass490 consoleObject490;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCEmitFrequencySetConsoleClassDefaults("ObjectTemplate", 2, 27);
class ConsoleClass501 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass501()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "emitScaleFactorUsed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:58547 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass501 consoleObject501;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCEmitSpeedSetConsoleClassDefaults("ObjectTemplate", 2, 28);
class ConsoleClass512 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass512()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "emitSpeedScaleUsed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:14529 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass512 consoleObject512;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCStartAgeSetConsoleClassDefaults("ObjectTemplate", 2, 29);
class ConsoleClass523 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass523()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startAgeUsed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:29387 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass523 consoleObject523;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCSoundIntensitySetConsoleClassDefaults("ObjectTemplate", 2, 30);
class ConsoleClass534 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass534()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "soundIntensityUsed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:40078 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass534 consoleObject534;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCAgeScaleSetConsoleClassDefaults("ObjectTemplate", 2, 31);
class ConsoleClass545 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass545()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "AgeScaleFactorUsed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:66584 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass545 consoleObject545;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCLodSettingsSetConsoleClassDefaults("ObjectTemplate", 2, 32);
class ConsoleClass555 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass555()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "emitFrequencyScaleFactorLowerBound";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<EffectBundleTemplate*>(getActiveTemplate(CID_EffectBundleTemplate))->getEmitFrequencyScaleFactorLowerBound();
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<EffectBundleTemplate*>(getActiveTemplate(CID_EffectBundleTemplate))->setEmitFrequencyScaleFactorLowerBound(argument);
            return 0;
        }
        return 0;
    }

    virtual std::string getReturnValueAsString() const
    /* RECON: different 33:33118 */ {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass555 consoleObject555;
class ConsoleClass556 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass556()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startLodPercentageOfLodDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass556 consoleObject556;
class ConsoleClass558 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass558()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minDistanceUnderWaterSurface";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass558 consoleObject558;
class ConsoleClass559 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass559()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxDistanceUnderWaterSurface";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass559 consoleObject559;
class ConsoleClass560 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass560()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "lodDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass560 consoleObject560;
class ConsoleClass561 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass561()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasAltEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass561 consoleObject561;
class ConsoleClass562 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass562()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isUnderwaterEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass562 consoleObject562;
class ConsoleClass563 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass563()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "effectChangeWaterHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTempFxList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_EffectBundleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass563 consoleObject563;
static SetConsoleClassDefaults ParticlesfullAccessSetConsoleClassDefaults("Particles", 2, 0);
class ConsoleClass572 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass572()
    /* RECON: unverified */ {
        m_type = 1;
        m_objectName = mDefaultStaticObjectName;
        m_functionName = "enableParticles";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = false;
        objTempFxList.push_back(this);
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
static ConsoleClass572 consoleObject572;
}
class GameLogicObjTemplFxModule : public IModule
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

bool GameLogicObjTemplFxModule::close()
/* RECON: unverified 33:24846 */ {
    mainConsoleObjects->unregisterConsoleObjects(objTempFxList);
    return true;
}
}
} }
/* RECON: missing 33:10422 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::checkObjectRange */
/* RECON: missing 33:10458 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::checkObjectRange */
/* RECON: missing 33:10459 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::checkObjectRange */
/* RECON: missing 33:10460 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::getObjectRangeAsString */
/* RECON: missing 33:10481 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass501::isObjectActive */
/* RECON: missing 33:10520 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::getObjectRangeAsString */
/* RECON: missing 33:10536 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::getObjectRange */
/* RECON: missing 33:10549 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::getObjectRangeAsString */
/* RECON: missing 33:10557 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::~ConsoleClass518 */
/* RECON: missing 33:10569 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::setArgFromString */
/* RECON: missing 33:10685 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::executeObjectMethod */
/* RECON: missing 33:10691 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::isObjectActive */
/* RECON: missing 33:10747 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::isObjectActive */
/* RECON: missing 33:10762 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::objectHasRange */
/* RECON: missing 33:10790 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::checkObjectRange */
/* RECON: missing 33:10846 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::getObjectRange */
/* RECON: missing 33:10902 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::~ConsoleClass398 */
/* RECON: missing 33:10952 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::setArgFromString */
/* RECON: missing 33:11012 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::setArgFromString */
/* RECON: missing 33:11028 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::objectHasRange */
/* RECON: missing 33:11031 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::isObjectActive */
/* RECON: missing 33:11039 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::isObjectActive */
/* RECON: missing 33:11065 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::~ConsoleClass530 */
/* RECON: missing 33:11082 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::getReturnValueAsString */
/* RECON: missing 33:11127 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::~ConsoleClass278 */
/* RECON: missing 33:11135 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::isObjectActive */
/* RECON: missing 33:11222 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::getObjectRangeAsString */
/* RECON: missing 33:11295 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:11361 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::checkObjectRange */
/* RECON: missing 33:11369 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::getObjectRange */
/* RECON: missing 33:11375 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::executeObjectMethod */
/* RECON: missing 33:11377 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::~ConsoleClass206 */
/* RECON: missing 33:11417 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::isObjectActive */
/* RECON: missing 33:11503 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::getReturnValueAsString */
/* RECON: missing 33:11524 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass290::isObjectActive */
/* RECON: missing 33:11597 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::getObjectRange */
/* RECON: missing 33:11601 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::~ConsoleClass289 */
/* RECON: missing 33:11604 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::getObjectRange */
/* RECON: missing 33:11616 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::getReturnValueAsString */
/* RECON: missing 33:11719 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::~ConsoleClass511 */
/* RECON: missing 33:11749 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::getObjectRange */
/* RECON: missing 33:11752 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::getObjectRange */
/* RECON: missing 33:11787 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::setArgFromString */
/* RECON: missing 33:11807 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::objectHasRange */
/* RECON: missing 33:11817 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::getObjectRangeAsString */
/* RECON: missing 33:11821 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::setArgFromString */
/* RECON: missing 33:11844 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::isObjectActive */
/* RECON: missing 33:11863 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::getObjectRange */
/* RECON: missing 33:11884 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::objectHasRange */
/* RECON: missing 33:11912 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::objectHasRange */
/* RECON: missing 33:11915 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::setArgFromString */
/* RECON: missing 33:11995 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:12004 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::executeObjectMethod */
/* RECON: missing 33:12031 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::setArgFromString */
/* RECON: missing 33:12045 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::~ConsoleClass321 */
/* RECON: missing 33:12047 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::checkObjectRange */
/* RECON: missing 33:12098 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass298::isObjectActive */
/* RECON: missing 33:12163 dice::hfe::world::GameLogicObjTemplFxModule::release */
/* RECON: missing 33:12173 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::~ConsoleClass136 */
/* RECON: missing 33:12185 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::checkObjectRange */
/* RECON: missing 33:12186 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::checkObjectRange */
/* RECON: missing 33:12346 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::getObjectRange */
/* RECON: missing 33:12365 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::~ConsoleClass515 */
/* RECON: missing 33:12367 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::objectHasRange */
/* RECON: missing 33:12535 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::getReturnValueAsString */
/* RECON: missing 33:12567 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::objectHasRange */
/* RECON: missing 33:12583 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::getObjectRangeAsString */
/* RECON: missing 33:12633 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::setArgFromString */
/* RECON: missing 33:12635 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::objectHasRange */
/* RECON: missing 33:12650 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::executeObjectMethod */
/* RECON: missing 33:12681 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::~ConsoleClass476 */
/* RECON: missing 33:12706 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::~ConsoleClass129 */
/* RECON: missing 33:12827 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::getObjectRange */
/* RECON: missing 33:12849 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::checkObjectRange */
/* RECON: missing 33:12850 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::checkObjectRange */
/* RECON: missing 33:12869 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::executeObjectMethod */
/* RECON: missing 33:12917 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::getReturnValueAsString */
/* RECON: missing 33:12922 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::getObjectRange */
/* RECON: missing 33:13003 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass434::executeObjectMethod */
/* RECON: missing 33:13008 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::~ConsoleClass492 */
/* RECON: missing 33:13033 dice::hfe::world::GameLogicObjTemplFxModule::addRef */
/* RECON: missing 33:13108 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::checkObjectRange */
/* RECON: missing 33:13154 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::isObjectActive */
/* RECON: missing 33:13211 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::executeObjectMethod */
/* RECON: missing 33:13242 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::~ConsoleClass314 */
/* RECON: missing 33:13279 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:13300 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::~ConsoleClass171 */
/* RECON: missing 33:13303 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::~ConsoleClass504 */
/* RECON: missing 33:13313 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::getObjectRange */
/* RECON: missing 33:13348 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::isObjectActive */
/* RECON: missing 33:13353 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:13354 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::~ConsoleClass500 */
/* RECON: missing 33:13407 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::objectHasRange */
/* RECON: missing 33:13464 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::getObjectRange */
/* RECON: missing 33:13492 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::checkObjectRange */
/* RECON: missing 33:13542 dice::hfe::world::GameLogicObjTemplFxModule::getRef */
/* RECON: missing 33:13565 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::isObjectActive */
/* RECON: missing 33:13566 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::getObjectRange */
/* RECON: missing 33:13605 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::getReturnValueAsString */
/* RECON: missing 33:13620 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::isObjectActive */
/* RECON: missing 33:13722 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::checkObjectRange */
/* RECON: missing 33:13732 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::getReturnValueAsString */
/* RECON: missing 33:13800 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::executeObjectMethod */
/* RECON: missing 33:13801 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::executeObjectMethod */
/* RECON: missing 33:13835 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::getObjectRangeAsString */
/* RECON: missing 33:13843 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::~ConsoleClass93 */
/* RECON: missing 33:13871 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::getReturnValueAsString */
/* RECON: missing 33:13931 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::isObjectActive */
/* RECON: missing 33:13972 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::getReturnValueAsString */
/* RECON: missing 33:14046 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::setArgFromString */
/* RECON: missing 33:14063 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::setArgFromString */
/* RECON: missing 33:14096 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::objectHasRange */
/* RECON: missing 33:14156 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass362::executeObjectMethod */
/* RECON: missing 33:14245 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::getObjectRange */
/* RECON: missing 33:14263 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::~ConsoleClass352 */
/* RECON: missing 33:14265 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::setArgFromString */
/* RECON: missing 33:14292 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::isObjectActive */
/* RECON: missing 33:14303 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::getObjectRangeAsString */
/* RECON: missing 33:14305 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::checkObjectRange */
/* RECON: missing 33:14360 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::~ConsoleClass169 */
/* RECON: missing 33:14361 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::~ConsoleClass519 */
/* RECON: missing 33:14402 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::getReturnValueAsString */
/* RECON: missing 33:14409 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::executeObjectMethod */
/* RECON: missing 33:14472 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::objectHasRange */
/* RECON: missing 33:14507 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::checkObjectRange */
/* RECON: missing 33:14511 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::objectHasRange */
/* RECON: missing 33:14597 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::objectHasRange */
/* RECON: missing 33:14600 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::objectHasRange */
/* RECON: missing 33:14686 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::getObjectRangeAsString */
/* RECON: missing 33:14696 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::isObjectActive */
/* RECON: missing 33:14737 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::executeObjectMethod */
/* RECON: missing 33:14855 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::~ConsoleClass410 */
/* RECON: missing 33:14856 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::checkObjectRange */
/* RECON: missing 33:14857 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::checkObjectRange */
/* RECON: missing 33:14890 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::objectHasRange */
/* RECON: missing 33:14899 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::~ConsoleClass407 */
/* RECON: missing 33:14915 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass270::executeObjectMethod */
/* RECON: missing 33:14979 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::~ConsoleClass310 */
/* RECON: missing 33:15001 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::~ConsoleClass185 */
/* RECON: missing 33:15006 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:15086 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::objectHasRange */
/* RECON: missing 33:15102 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::~ConsoleClass309 */
/* RECON: missing 33:15227 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::getObjectRange */
/* RECON: missing 33:15261 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::getReturnValueAsString */
/* RECON: missing 33:15277 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::isObjectActive */
/* RECON: missing 33:15377 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::~ConsoleClass370 */
/* RECON: missing 33:15429 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass363::executeObjectMethod */
/* RECON: missing 33:15462 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::~ConsoleClass283 */
/* RECON: missing 33:15474 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::~ConsoleClass126 */
/* RECON: missing 33:15504 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::setArgFromString */
/* RECON: missing 33:15557 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::executeObjectMethod */
/* RECON: missing 33:15598 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::isObjectActive */
/* RECON: missing 33:15615 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::executeObjectMethod */
/* RECON: missing 33:15621 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::checkObjectRange */
/* RECON: missing 33:15633 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::objectHasRange */
/* RECON: missing 33:15649 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::getReturnValueAsString */
/* RECON: missing 33:15707 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::checkObjectRange */
/* RECON: missing 33:15744 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::objectHasRange */
/* RECON: missing 33:15835 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::getReturnValueAsString */
/* RECON: missing 33:15849 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::getObjectRangeAsString */
/* RECON: missing 33:15912 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass198::executeObjectMethod */
/* RECON: missing 33:15913 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::executeObjectMethod */
/* RECON: missing 33:15937 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::isObjectActive */
/* RECON: missing 33:15938 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::isObjectActive */
/* RECON: missing 33:15973 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::getObjectRange */
/* RECON: missing 33:15990 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::checkObjectRange */
/* RECON: missing 33:15997 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::getObjectRange */
/* RECON: missing 33:16045 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::objectHasRange */
/* RECON: missing 33:16047 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::setArgFromString */
/* RECON: missing 33:16048 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::setArgFromString */
/* RECON: missing 33:16089 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::~ConsoleClass547 */
/* RECON: missing 33:16102 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::getObjectRange */
/* RECON: missing 33:16112 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::getReturnValueAsString */
/* RECON: missing 33:16113 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass282::isObjectActive */
/* RECON: missing 33:16139 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::objectHasRange */
/* RECON: missing 33:16173 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass269::executeObjectMethod */
/* RECON: missing 33:16312 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::executeObjectMethod */
/* RECON: missing 33:16370 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::getObjectRangeAsString */
/* RECON: missing 33:16394 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::~ConsoleClass279 */
/* RECON: missing 33:16424 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::isObjectActive */
/* RECON: missing 33:16516 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::~ConsoleClass514 */
/* RECON: missing 33:16560 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::getObjectRangeAsString */
/* RECON: missing 33:16577 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::checkObjectRange */
/* RECON: missing 33:16578 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::~ConsoleClass136 */
/* RECON: missing 33:16602 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::~ConsoleClass489 */
/* RECON: missing 33:16616 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::isObjectActive */
/* RECON: missing 33:16673 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::getReturnValueAsString */
/* RECON: missing 33:16686 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::getObjectRangeAsString */
/* RECON: missing 33:16744 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::setArgFromString */
/* RECON: missing 33:16757 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::checkObjectRange */
/* RECON: missing 33:16772 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::~ConsoleClass438 */
/* RECON: missing 33:16799 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass388::executeObjectMethod */
/* RECON: missing 33:16876 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::getObjectRange */
/* RECON: missing 33:16981 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::executeObjectMethod */
/* RECON: missing 33:16990 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::~ConsoleClass505 */
/* RECON: missing 33:17038 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::~ConsoleClass76 */
/* RECON: missing 33:17042 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::getObjectRangeAsString */
/* RECON: missing 33:17115 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::~ConsoleClass313 */
/* RECON: missing 33:17142 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::executeObjectMethod */
/* RECON: missing 33:17179 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::getObjectRangeAsString */
/* RECON: missing 33:17206 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::getObjectRangeAsString */
/* RECON: missing 33:17346 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::objectHasRange */
/* RECON: missing 33:17424 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::setArgFromString */
/* RECON: missing 33:17425 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::executeObjectMethod */
/* RECON: missing 33:17433 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::getObjectRangeAsString */
/* RECON: missing 33:17438 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::getReturnValueAsString */
/* RECON: missing 33:17472 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::getReturnValueAsString */
/* RECON: missing 33:17546 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::~ConsoleClass415 */
/* RECON: missing 33:17590 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::objectHasRange */
/* RECON: missing 33:17649 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::~ConsoleClass492 */
/* RECON: missing 33:17655 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::isObjectActive */
/* RECON: missing 33:17672 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::executeObjectMethod */
/* RECON: missing 33:17718 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::getObjectRangeAsString */
/* RECON: missing 33:17727 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::getObjectRange */
/* RECON: missing 33:17793 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::~ConsoleClass137 */
/* RECON: missing 33:17822 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::~ConsoleClass476 */
/* RECON: missing 33:17910 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::setArgFromString */
/* RECON: missing 33:17911 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::setArgFromString */
/* RECON: missing 33:17931 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::executeObjectMethod */
/* RECON: missing 33:17953 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::isObjectActive */
/* RECON: missing 33:17992 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::getObjectRangeAsString */
/* RECON: missing 33:18005 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass479::executeObjectMethod */
/* RECON: missing 33:18010 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::isObjectActive */
/* RECON: missing 33:18057 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::isObjectActive */
/* RECON: missing 33:18221 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::objectHasRange */
/* RECON: missing 33:18280 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::getObjectRangeAsString */
/* RECON: missing 33:18397 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::setArgFromString */
/* RECON: missing 33:18453 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass512::executeObjectMethod */
/* RECON: missing 33:18484 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::getObjectRangeAsString */
/* RECON: missing 33:18522 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::setArgFromString */
/* RECON: missing 33:18549 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass295::executeObjectMethod */
/* RECON: missing 33:18588 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::~ConsoleClass284 */
/* RECON: missing 33:18673 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass379::isObjectActive */
/* RECON: missing 33:18722 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::executeObjectMethod */
/* RECON: missing 33:18805 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::checkObjectRange */
/* RECON: missing 33:18865 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::getObjectRange */
/* RECON: missing 33:18910 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::setArgFromString */
/* RECON: missing 33:19020 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::executeObjectMethod */
/* RECON: missing 33:19033 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:19128 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::checkObjectRange */
/* RECON: missing 33:19166 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::~ConsoleClass153 */
/* RECON: missing 33:19167 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::~ConsoleClass503 */
/* RECON: missing 33:19211 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::objectHasRange */
/* RECON: missing 33:19245 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::~ConsoleClass284 */
/* RECON: missing 33:19272 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass296::executeObjectMethod */
/* RECON: missing 33:19310 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::getObjectRange */
/* RECON: missing 33:19327 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::isObjectActive */
/* RECON: missing 33:19334 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::setArgFromString */
/* RECON: missing 33:19362 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::objectHasRange */
/* RECON: missing 33:19375 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::~ConsoleClass278 */
/* RECON: missing 33:19382 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::checkObjectRange */
/* RECON: missing 33:19389 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::~ConsoleClass550 */
/* RECON: missing 33:19396 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::checkObjectRange */
/* RECON: missing 33:19467 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::isObjectActive */
/* RECON: missing 33:19468 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass436::executeObjectMethod */
/* RECON: missing 33:19470 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::~ConsoleClass494 */
/* RECON: missing 33:19484 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::executeObjectMethod */
/* RECON: missing 33:19495 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::getObjectRangeAsString */
/* RECON: missing 33:19652 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::objectHasRange */
/* RECON: missing 33:19728 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::objectHasRange */
/* RECON: missing 33:19826 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::getReturnValueAsString */
/* RECON: missing 33:19828 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::getObjectRange */
/* RECON: missing 33:19898 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::getObjectRange */
/* RECON: missing 33:19935 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::executeObjectMethod */
/* RECON: missing 33:19990 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::getReturnValueAsString */
/* RECON: missing 33:20041 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::setArgFromString */
/* RECON: missing 33:20047 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::getObjectRange */
/* RECON: missing 33:20078 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::checkObjectRange */
/* RECON: missing 33:20150 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::getObjectRangeAsString */
/* RECON: missing 33:20163 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::~ConsoleClass548 */
/* RECON: missing 33:20184 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::getObjectRange */
/* RECON: missing 33:20194 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::~ConsoleClass322 */
/* RECON: missing 33:20203 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::getObjectRangeAsString */
/* RECON: missing 33:20240 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::executeObjectMethod */
/* RECON: missing 33:20251 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass379::executeObjectMethod */
/* RECON: missing 33:20257 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::getReturnValueAsString */
/* RECON: missing 33:20286 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::getObjectRange */
/* RECON: missing 33:20302 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::checkObjectRange */
/* RECON: missing 33:20367 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::~ConsoleClass189 */
/* RECON: missing 33:20368 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::~ConsoleClass539 */
/* RECON: missing 33:20414 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::getReturnValueAsString */
/* RECON: missing 33:20423 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::~ConsoleClass368 */
/* RECON: missing 33:20506 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::getObjectRange */
/* RECON: missing 33:20650 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::getReturnValueAsString */
/* RECON: missing 33:20668 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass115::executeObjectMethod */
/* RECON: missing 33:20863 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::getReturnValueAsString */
/* RECON: missing 33:20883 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::setArgFromString */
/* RECON: missing 33:20897 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass272::isObjectActive */
/* RECON: missing 33:21026 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::~ConsoleClass71 */
/* RECON: missing 33:21037 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass378::isObjectActive */
/* RECON: missing 33:21073 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::getObjectRangeAsString */
/* RECON: missing 33:21099 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::~ConsoleClass283 */
/* RECON: missing 33:21227 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::executeObjectMethod */
/* RECON: missing 33:21306 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::getReturnValueAsString */
/* RECON: missing 33:21380 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:21448 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::setArgFromString */
/* RECON: missing 33:21484 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::executeObjectMethod */
/* RECON: missing 33:21535 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::~ConsoleClass315 */
/* RECON: missing 33:21641 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::isObjectActive */
/* RECON: missing 33:21765 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::setArgFromString */
/* RECON: missing 33:21801 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::~ConsoleClass310 */
/* RECON: missing 33:21853 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::getObjectRange */
/* RECON: missing 33:21928 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::checkObjectRange */
/* RECON: missing 33:21971 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::setArgFromString */
/* RECON: missing 33:22124 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::executeObjectMethod */
/* RECON: missing 33:22215 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::getObjectRange */
/* RECON: missing 33:22228 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::getObjectRangeAsString */
/* RECON: missing 33:22248 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::objectHasRange */
/* RECON: missing 33:22329 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass423::isObjectActive */
/* RECON: missing 33:22341 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::executeObjectMethod */
/* RECON: missing 33:22344 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::getObjectRange */
/* RECON: missing 33:22386 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::executeObjectMethod */
/* RECON: missing 33:22442 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::executeObjectMethod */
/* RECON: missing 33:22443 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::executeObjectMethod */
/* RECON: missing 33:22482 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::getObjectRangeAsString */
/* RECON: missing 33:22533 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::objectHasRange */
/* RECON: missing 33:22535 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::isObjectActive */
/* RECON: missing 33:22576 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::setArgFromString */
/* RECON: missing 33:22581 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::getObjectRange */
/* RECON: missing 33:22591 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::setArgFromString */
/* RECON: missing 33:22644 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::setArgFromString */
/* RECON: missing 33:22645 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::setArgFromString */
/* RECON: missing 33:22659 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::~ConsoleClass187 */
/* RECON: missing 33:22660 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::~ConsoleClass537 */
/* RECON: missing 33:22682 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::getObjectRange */
/* RECON: missing 33:22740 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::~ConsoleClass285 */
/* RECON: missing 33:22767 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::~ConsoleClass185 */
/* RECON: missing 33:22902 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::isObjectActive */
/* RECON: missing 33:22933 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::checkObjectRange */
/* RECON: missing 33:22962 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::executeObjectMethod */
/* RECON: missing 33:23014 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::setArgFromString */
/* RECON: missing 33:23019 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::isObjectActive */
/* RECON: missing 33:23131 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::getObjectRange */
/* RECON: missing 33:23137 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:23138 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::isObjectActive */
/* RECON: missing 33:23139 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::isObjectActive */
/* RECON: missing 33:23163 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::isObjectActive */
/* RECON: missing 33:23212 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::checkObjectRange */
/* RECON: missing 33:23244 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::getReturnValueAsString */
/* RECON: missing 33:23328 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::setArgFromString */
/* RECON: missing 33:23349 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::~ConsoleClass75 */
/* RECON: missing 33:23461 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::isObjectActive */
/* RECON: missing 33:23494 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::objectHasRange */
/* RECON: missing 33:23566 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::objectHasRange */
/* RECON: missing 33:23628 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::objectHasRange */
/* RECON: missing 33:23632 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::getReturnValueAsString */
/* RECON: missing 33:23662 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::~ConsoleClass204 */
/* RECON: missing 33:23712 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::executeObjectMethod */
/* RECON: missing 33:23714 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::getReturnValueAsString */
/* RECON: missing 33:23731 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::setArgFromString */
/* RECON: missing 33:23775 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::executeObjectMethod */
/* RECON: missing 33:23776 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass501::executeObjectMethod */
/* RECON: missing 33:23806 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::getReturnValueAsString */
/* RECON: missing 33:23814 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::~ConsoleClass518 */
/* RECON: missing 33:23857 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass271::executeObjectMethod */
/* RECON: missing 33:23895 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::objectHasRange */
/* RECON: missing 33:23896 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::objectHasRange */
/* RECON: missing 33:23937 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::setArgFromString */
/* RECON: missing 33:23994 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::getObjectRangeAsString */
/* RECON: missing 33:24005 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::executeObjectMethod */
/* RECON: missing 33:24021 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::objectHasRange */
/* RECON: missing 33:24026 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::~ConsoleClass407 */
/* RECON: missing 33:24042 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::executeObjectMethod */
/* RECON: missing 33:24097 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::~ConsoleClass184 */
/* RECON: missing 33:24136 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass534::isObjectActive */
/* RECON: missing 33:24185 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::isObjectActive */
/* RECON: missing 33:24187 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::~ConsoleClass288 */
/* RECON: missing 33:24201 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::~ConsoleClass527 */
/* RECON: missing 33:24210 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::isObjectActive */
/* RECON: missing 33:24288 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::checkObjectRange */
/* RECON: missing 33:24324 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass121::executeObjectMethod */
/* RECON: missing 33:24338 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::isObjectActive */
/* RECON: missing 33:24340 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::isObjectActive */
/* RECON: missing 33:24362 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::executeObjectMethod */
/* RECON: missing 33:24403 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::setArgFromString */
/* RECON: missing 33:24432 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::isObjectActive */
/* RECON: missing 33:24434 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::executeObjectMethod */
/* RECON: missing 33:24466 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::~ConsoleClass511 */
/* RECON: missing 33:24509 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::objectHasRange */
/* RECON: missing 33:24528 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::getObjectRangeAsString */
/* RECON: missing 33:24549 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::~ConsoleClass549 */
/* RECON: missing 33:24571 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::setArgFromString */
/* RECON: missing 33:24573 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:24602 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::isObjectActive */
/* RECON: missing 33:24610 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::getReturnValueAsString */
/* RECON: missing 33:24631 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::getObjectRange */
/* RECON: missing 33:24643 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::~ConsoleClass132 */
/* RECON: missing 33:24647 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::checkObjectRange */
/* RECON: missing 33:24650 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::~ConsoleClass369 */
/* RECON: missing 33:24656 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass170::executeObjectMethod */
/* RECON: missing 33:24658 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::getObjectRangeAsString */
/* RECON: missing 33:24669 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::executeObjectMethod */
/* RECON: missing 33:24670 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::executeObjectMethod */
/* RECON: missing 33:24692 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::setArgFromString */
/* RECON: missing 33:24705 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::checkObjectRange */
/* RECON: missing 33:24708 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::getReturnValueAsString */
/* RECON: missing 33:24796 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::setArgFromString */
/* RECON: missing 33:24938 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::setArgFromString */
/* RECON: missing 33:24942 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::isObjectActive */
/* RECON: missing 33:25092 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::getObjectRange */
/* RECON: missing 33:25215 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::objectHasRange */
/* RECON: missing 33:25257 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::getObjectRange */
/* RECON: missing 33:25336 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::executeObjectMethod */
/* RECON: missing 33:25423 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::isObjectActive */
/* RECON: missing 33:25430 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::executeObjectMethod */
/* RECON: missing 33:25441 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::~ConsoleClass139 */
/* RECON: missing 33:25559 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::checkObjectRange */
/* RECON: missing 33:25560 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::getObjectRange */
/* RECON: missing 33:25574 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::~ConsoleClass504 */
/* RECON: missing 33:25582 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::~ConsoleClass353 */
/* RECON: missing 33:25675 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::~ConsoleClass203 */
/* RECON: missing 33:25680 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:25703 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::isObjectActive */
/* RECON: missing 33:25739 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::getObjectRange */
/* RECON: missing 33:25818 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::isObjectActive */
/* RECON: missing 33:25841 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass267::isObjectActive */
/* RECON: missing 33:25846 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::isObjectActive */
/* RECON: missing 33:25858 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::checkObjectRange */
/* RECON: missing 33:25990 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::getReturnValueAsString */
/* RECON: missing 33:26027 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::checkObjectRange */
/* RECON: missing 33:26032 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::checkObjectRange */
/* RECON: missing 33:26082 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::~ConsoleClass507 */
/* RECON: missing 33:26195 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::~ConsoleClass186 */
/* RECON: missing 33:26196 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::~ConsoleClass536 */
/* RECON: missing 33:26206 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::executeObjectMethod */
/* RECON: missing 33:26207 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::executeObjectMethod */
/* RECON: missing 33:26245 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::checkObjectRange */
/* RECON: missing 33:26329 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::getObjectRangeAsString */
/* RECON: missing 33:26346 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::objectHasRange */
/* RECON: missing 33:26377 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::getObjectRange */
/* RECON: missing 33:26487 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::setArgFromString */
/* RECON: missing 33:26523 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::checkObjectRange */
/* RECON: missing 33:26530 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::~ConsoleClass286 */
/* RECON: missing 33:26591 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::isObjectActive */
/* RECON: missing 33:26620 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::~ConsoleClass183 */
/* RECON: missing 33:26621 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::~ConsoleClass533 */
/* RECON: missing 33:26622 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::~ConsoleClass137 */
/* RECON: missing 33:26624 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::executeObjectMethod */
/* RECON: missing 33:26625 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::executeObjectMethod */
/* RECON: missing 33:26626 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass572::executeObjectMethod */
/* RECON: missing 33:26631 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::setArgFromString */
/* RECON: missing 33:26656 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::checkObjectRange */
/* RECON: missing 33:26676 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::getObjectRange */
/* RECON: missing 33:26677 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::getReturnValueAsString */
/* RECON: missing 33:26692 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::getReturnValueAsString */
/* RECON: missing 33:26727 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::isObjectActive */
/* RECON: missing 33:26774 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::objectHasRange */
/* RECON: missing 33:26777 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::objectHasRange */
/* RECON: missing 33:26804 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::getObjectRange */
/* RECON: missing 33:26832 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::getReturnValueAsString */
/* RECON: missing 33:26835 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass271::isObjectActive */
/* RECON: missing 33:26848 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::checkObjectRange */
/* RECON: missing 33:26854 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::getObjectRange */
/* RECON: missing 33:26868 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::objectHasRange */
/* RECON: missing 33:26880 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::getObjectRange */
/* RECON: missing 33:26888 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::~ConsoleClass517 */
/* RECON: missing 33:26890 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::~ConsoleClass124 */
/* RECON: missing 33:26899 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::checkObjectRange */
/* RECON: missing 33:26935 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::getObjectRange */
/* RECON: missing 33:26964 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::setArgFromString */
/* RECON: missing 33:27059 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::objectHasRange */
/* RECON: missing 33:27121 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::getReturnValueAsString */
/* RECON: missing 33:27124 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::isObjectActive */
/* RECON: missing 33:27139 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::objectHasRange */
/* RECON: missing 33:27186 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::getReturnValueAsString */
/* RECON: missing 33:27214 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::objectHasRange */
/* RECON: missing 33:27300 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::objectHasRange */
/* RECON: missing 33:27316 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::checkObjectRange */
/* RECON: missing 33:27425 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::getObjectRange */
/* RECON: missing 33:27437 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::objectHasRange */
/* RECON: missing 33:27458 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::getObjectRangeAsString */
/* RECON: missing 33:27472 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::setArgFromString */
/* RECON: missing 33:27484 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::isObjectActive */
/* RECON: missing 33:27508 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::getObjectRangeAsString */
/* RECON: missing 33:27548 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass562::executeObjectMethod */
/* RECON: missing 33:27585 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::getReturnValueAsString */
/* RECON: missing 33:27588 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::isObjectActive */
/* RECON: missing 33:27617 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::~ConsoleClass497 */
/* RECON: missing 33:27653 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::~ConsoleClass201 */
/* RECON: missing 33:27668 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::isObjectActive */
/* RECON: missing 33:27707 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::getObjectRangeAsString */
/* RECON: missing 33:27745 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:27747 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::executeObjectMethod */
/* RECON: missing 33:27748 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::executeObjectMethod */
/* RECON: missing 33:27815 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::getReturnValueAsString */
/* RECON: missing 33:27882 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::~ConsoleClass187 */
/* RECON: missing 33:27883 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::~ConsoleClass537 */
/* RECON: missing 33:27888 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::setArgFromString */
/* RECON: missing 33:27911 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::isObjectActive */
/* RECON: missing 33:27917 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::objectHasRange */
/* RECON: missing 33:27934 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::~ConsoleClass153 */
/* RECON: missing 33:27935 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::~ConsoleClass503 */
/* RECON: missing 33:27981 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::checkObjectRange */
/* RECON: missing 33:28012 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::objectHasRange */
/* RECON: missing 33:28035 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::getReturnValueAsString */
/* RECON: missing 33:28045 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::getReturnValueAsString */
/* RECON: missing 33:28083 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::getObjectRange */
/* RECON: missing 33:28118 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::getReturnValueAsString */
/* RECON: missing 33:28237 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::objectHasRange */
/* RECON: missing 33:28260 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::~ConsoleClass551 */
/* RECON: missing 33:28345 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::~ConsoleClass148 */
/* RECON: missing 33:28408 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::setArgFromString */
/* RECON: missing 33:28417 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::setArgFromString */
/* RECON: missing 33:28494 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::getObjectRange */
/* RECON: missing 33:28535 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::getObjectRange */
/* RECON: missing 33:28551 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::getObjectRangeAsString */
/* RECON: missing 33:28651 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::executeObjectMethod */
/* RECON: missing 33:28751 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::getReturnValueAsString */
/* RECON: missing 33:28808 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::getObjectRangeAsString */
/* RECON: missing 33:28853 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::executeObjectMethod */
/* RECON: missing 33:28867 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::setArgFromString */
/* RECON: missing 33:28964 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::isObjectActive */
/* RECON: missing 33:29068 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::isObjectActive */
/* RECON: missing 33:29091 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::~ConsoleClass322 */
/* RECON: missing 33:29224 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::isObjectActive */
/* RECON: missing 33:29226 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::~ConsoleClass496 */
/* RECON: missing 33:29244 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::objectHasRange */
/* RECON: missing 33:29256 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::checkObjectRange */
/* RECON: missing 33:29257 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::checkObjectRange */
/* RECON: missing 33:29265 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::getReturnValueAsString */
/* RECON: missing 33:29384 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::getReturnValueAsString */
/* RECON: missing 33:29385 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::objectHasRange */
/* RECON: missing 33:29394 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass280::isObjectActive */
/* RECON: missing 33:29400 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::objectHasRange */
/* RECON: missing 33:29408 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::isObjectActive */
/* RECON: missing 33:29421 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::objectHasRange */
/* RECON: missing 33:29529 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::~ConsoleClass508 */
/* RECON: missing 33:29719 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::isObjectActive */
/* RECON: missing 33:29722 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass490::isObjectActive */
/* RECON: missing 33:29739 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::getReturnValueAsString */
/* RECON: missing 33:29772 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::executeObjectMethod */
/* RECON: missing 33:29781 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::~ConsoleClass150 */
/* RECON: missing 33:29782 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::~ConsoleClass500 */
/* RECON: missing 33:29802 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass559::executeObjectMethod */
/* RECON: missing 33:29889 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::~ConsoleClass383 */
/* RECON: missing 33:29904 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::getObjectRangeAsString */
/* RECON: missing 33:29953 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::getReturnValueAsString */
/* RECON: missing 33:29974 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::objectHasRange */
/* RECON: missing 33:30063 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::objectHasRange */
/* RECON: missing 33:30104 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::checkObjectRange */
/* RECON: missing 33:30114 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::checkObjectRange */
/* RECON: missing 33:30115 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::executeObjectMethod */
/* RECON: missing 33:30116 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::executeObjectMethod */
/* RECON: missing 33:30141 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::checkObjectRange */
/* RECON: missing 33:30158 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::~ConsoleClass438 */
/* RECON: missing 33:30196 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::~ConsoleClass515 */
/* RECON: missing 33:30242 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::~ConsoleClass368 */
/* RECON: missing 33:30258 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::getObjectRange */
/* RECON: missing 33:30298 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::isObjectActive */
/* RECON: missing 33:30316 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::getObjectRange */
/* RECON: missing 33:30372 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::executeObjectMethod */
/* RECON: missing 33:30446 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::~ConsoleClass399 */
/* RECON: missing 33:30482 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::setArgFromString */
/* RECON: missing 33:30560 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::getObjectRangeAsString */
/* RECON: missing 33:30562 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::checkObjectRange */
/* RECON: missing 33:30586 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::getObjectRange */
/* RECON: missing 33:30651 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::setArgFromString */
/* RECON: missing 33:30711 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::~ConsoleClass139 */
/* RECON: missing 33:30755 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass490::executeObjectMethod */
/* RECON: missing 33:30769 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::checkObjectRange */
/* RECON: missing 33:30819 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::getObjectRange */
/* RECON: missing 33:30842 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::getObjectRange */
/* RECON: missing 33:30932 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::getReturnValueAsString */
/* RECON: missing 33:30934 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::executeObjectMethod */
/* RECON: missing 33:31043 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::setArgFromString */
/* RECON: missing 33:31098 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::executeObjectMethod */
/* RECON: missing 33:31105 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::executeObjectMethod */
/* RECON: missing 33:31106 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass545::executeObjectMethod */
/* RECON: missing 33:31132 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::checkObjectRange */
/* RECON: missing 33:31153 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::objectHasRange */
/* RECON: missing 33:31181 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::isObjectActive */
/* RECON: missing 33:31187 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass295::isObjectActive */
/* RECON: missing 33:31231 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::getObjectRange */
/* RECON: missing 33:31244 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass423::executeObjectMethod */
/* RECON: missing 33:31260 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::~ConsoleClass286 */
/* RECON: missing 33:31310 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::getReturnValueAsString */
/* RECON: missing 33:31388 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::setArgFromString */
/* RECON: missing 33:31397 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass267::executeObjectMethod */
/* RECON: missing 33:31422 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass272::executeObjectMethod */
/* RECON: missing 33:31453 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::~ConsoleClass205 */
/* RECON: missing 33:31455 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::getObjectRangeAsString */
/* RECON: missing 33:31521 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::setArgFromString */
/* RECON: missing 33:31564 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass270::isObjectActive */
/* RECON: missing 33:31568 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::getReturnValueAsString */
/* RECON: missing 33:31575 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::checkObjectRange */
/* RECON: missing 33:31576 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::checkObjectRange */
/* RECON: missing 33:31595 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::~ConsoleClass152 */
/* RECON: missing 33:31599 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::setArgFromString */
/* RECON: missing 33:31606 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::checkObjectRange */
/* RECON: missing 33:31717 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::setArgFromString */
/* RECON: missing 33:31747 dice::hfe::world::GameLogicObjTemplFxModule::queryInterface */
/* RECON: missing 33:31810 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::checkObjectRange */
/* RECON: missing 33:31814 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::isObjectActive */
/* RECON: missing 33:31821 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::setArgFromString */
/* RECON: missing 33:31893 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::objectHasRange */
/* RECON: missing 33:31918 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::getObjectRange */
/* RECON: missing 33:31957 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::getObjectRangeAsString */
/* RECON: missing 33:32050 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::~ConsoleClass204 */
/* RECON: missing 33:32051 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass435::executeObjectMethod */
/* RECON: missing 33:32105 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::~ConsoleClass74 */
/* RECON: missing 33:32191 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::setArgFromString */
/* RECON: missing 33:32192 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::setArgFromString */
/* RECON: missing 33:32204 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::checkObjectRange */
/* RECON: missing 33:32205 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::checkObjectRange */
/* RECON: missing 33:32264 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::checkObjectRange */
/* RECON: missing 33:32265 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::checkObjectRange */
/* RECON: missing 33:32284 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::getObjectRangeAsString */
/* RECON: missing 33:32299 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::checkObjectRange */
/* RECON: missing 33:32326 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::getObjectRange */
/* RECON: missing 33:32464 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::getObjectRange */
/* RECON: missing 33:32531 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::~ConsoleClass293 */
/* RECON: missing 33:32534 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::executeObjectMethod */
/* RECON: missing 33:32567 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::getObjectRangeAsString */
/* RECON: missing 33:32611 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::getObjectRange */
/* RECON: missing 33:32615 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::setArgFromString */
/* RECON: missing 33:32616 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::setArgFromString */
/* RECON: missing 33:32673 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::~ConsoleClass514 */
/* RECON: missing 33:32701 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::checkObjectRange */
/* RECON: missing 33:32768 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::getObjectRangeAsString */
/* RECON: missing 33:32772 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::getReturnValueAsString */
/* RECON: missing 33:32795 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::~ConsoleClass495 */
/* RECON: missing 33:32800 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::setArgFromString */
/* RECON: missing 33:32801 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::setArgFromString */
/* RECON: missing 33:32808 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::isObjectActive */
/* RECON: missing 33:32819 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::checkObjectRange */
/* RECON: missing 33:32820 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::checkObjectRange */
/* RECON: missing 33:32837 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::isObjectActive */
/* RECON: missing 33:32844 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::objectHasRange */
/* RECON: missing 33:32870 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::isObjectActive */
/* RECON: missing 33:32906 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::setArgFromString */
/* RECON: missing 33:32958 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::isObjectActive */
/* RECON: missing 33:33010 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::getObjectRange */
/* RECON: missing 33:33025 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::getObjectRange */
/* RECON: missing 33:33051 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::getObjectRangeAsString */
/* RECON: missing 33:33052 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::getObjectRangeAsString */
/* RECON: missing 33:33195 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::getObjectRangeAsString */
/* RECON: missing 33:33317 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::isObjectActive */
/* RECON: missing 33:33318 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::isObjectActive */
/* RECON: missing 33:33411 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::isObjectActive */
/* RECON: missing 33:33459 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:33483 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::isObjectActive */
/* RECON: missing 33:33501 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::executeObjectMethod */
/* RECON: missing 33:33502 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::~ConsoleClass314 */
/* RECON: missing 33:33565 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::getReturnValueAsString */
/* RECON: missing 33:33569 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::setArgFromString */
/* RECON: missing 33:33613 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::checkObjectRange */
/* RECON: missing 33:33651 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::isObjectActive */
/* RECON: missing 33:33660 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::getObjectRangeAsString */
/* RECON: missing 33:33661 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::executeObjectMethod */
/* RECON: missing 33:33662 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::executeObjectMethod */
/* RECON: missing 33:33686 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::getObjectRange */
/* RECON: missing 33:33802 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::getReturnValueAsString */
/* RECON: missing 33:33814 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass192::executeObjectMethod */
/* RECON: missing 33:33829 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::getObjectRangeAsString */
/* RECON: missing 33:33835 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::setArgFromString */
/* RECON: missing 33:33847 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::objectHasRange */
/* RECON: missing 33:33879 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::getObjectRange */
/* RECON: missing 33:33909 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass298::executeObjectMethod */
/* RECON: missing 33:33928 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::~ConsoleClass405 */
/* RECON: missing 33:34060 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::checkObjectRange */
/* RECON: missing 33:34139 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::isObjectActive */
/* RECON: missing 33:34242 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::getObjectRangeAsString */
/* RECON: missing 33:34277 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::isObjectActive */
/* RECON: missing 33:34312 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::~ConsoleClass342 */
/* RECON: missing 33:34321 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass381::isObjectActive */
/* RECON: missing 33:34336 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::objectHasRange */
/* RECON: missing 33:34363 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::~ConsoleClass266 */
/* RECON: missing 33:34371 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass297::executeObjectMethod */
/* RECON: missing 33:34390 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::isObjectActive */
/* RECON: missing 33:34453 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::getObjectRangeAsString */
/* RECON: missing 33:34478 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::getObjectRangeAsString */
/* RECON: missing 33:34497 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:34498 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::~ConsoleClass516 */
/* RECON: missing 33:34555 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::getObjectRangeAsString */
/* RECON: missing 33:34560 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::objectHasRange */
/* RECON: missing 33:34571 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::getObjectRangeAsString */
/* RECON: missing 33:34584 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::setArgFromString */
/* RECON: missing 33:34650 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::getObjectRange */
/* RECON: missing 33:34704 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::executeObjectMethod */
/* RECON: missing 33:34724 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::getObjectRange */
/* RECON: missing 33:34763 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::~ConsoleClass530 */
/* RECON: missing 33:34806 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::objectHasRange */
/* RECON: missing 33:34841 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::getReturnValueAsString */
/* RECON: missing 33:34861 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::getReturnValueAsString */
/* RECON: missing 33:34866 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::objectHasRange */
/* RECON: missing 33:34875 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::~ConsoleClass321 */
/* RECON: missing 33:34883 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::objectHasRange */
/* RECON: missing 33:34909 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::objectHasRange */
/* RECON: missing 33:34951 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::objectHasRange */
/* RECON: missing 33:34952 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::objectHasRange */
/* RECON: missing 33:35009 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::~ConsoleClass149 */
/* RECON: missing 33:35039 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::getObjectRangeAsString */
/* RECON: missing 33:35111 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::getObjectRange */
/* RECON: missing 33:35114 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::getReturnValueAsString */
/* RECON: missing 33:35126 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::~ConsoleClass190 */
/* RECON: missing 33:35127 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::~ConsoleClass540 */
/* RECON: missing 33:35138 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::checkObjectRange */
/* RECON: missing 33:35174 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::isObjectActive */
/* RECON: missing 33:35214 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::executeObjectMethod */
/* RECON: missing 33:35215 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::executeObjectMethod */
/* RECON: missing 33:35230 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::executeObjectMethod */
/* RECON: missing 33:35322 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::getObjectRange */
/* RECON: missing 33:35351 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::checkObjectRange */
/* RECON: missing 33:35603 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::~ConsoleClass508 */
/* RECON: missing 33:35630 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::getReturnValueAsString */
/* RECON: missing 33:35631 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::getReturnValueAsString */
/* RECON: missing 33:35671 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::checkObjectRange */
/* RECON: missing 33:35739 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::objectHasRange */
/* RECON: missing 33:35787 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::~ConsoleClass316 */
/* RECON: missing 33:35863 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::setArgFromString */
/* RECON: missing 33:35952 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::checkObjectRange */
/* RECON: missing 33:36072 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::~ConsoleClass494 */
/* RECON: missing 33:36092 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::executeObjectMethod */
/* RECON: missing 33:36093 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::executeObjectMethod */
/* RECON: missing 33:36148 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass480::executeObjectMethod */
/* RECON: missing 33:36192 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::~ConsoleClass289 */
/* RECON: missing 33:36299 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::~ConsoleClass548 */
/* RECON: missing 33:36307 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::objectHasRange */
/* RECON: missing 33:36373 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::~ConsoleClass394 */
/* RECON: missing 33:36394 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::~ConsoleClass544 */
/* RECON: missing 33:36407 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::objectHasRange */
/* RECON: missing 33:36444 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::~ConsoleClass206 */
/* RECON: missing 33:36463 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::objectHasRange */
/* RECON: missing 33:36497 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::getReturnValueAsString */
/* RECON: missing 33:36513 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::checkObjectRange */
/* RECON: missing 33:36552 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::getObjectRangeAsString */
/* RECON: missing 33:36561 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::executeObjectMethod */
/* RECON: missing 33:36576 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass381::executeObjectMethod */
/* RECON: missing 33:36607 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::objectHasRange */
/* RECON: missing 33:36700 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::~ConsoleClass191 */
/* RECON: missing 33:36701 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::~ConsoleClass541 */
/* RECON: missing 33:36706 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::isObjectActive */
/* RECON: missing 33:36716 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::getObjectRangeAsString */
/* RECON: missing 33:36756 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::objectHasRange */
/* RECON: missing 33:36820 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::objectHasRange */
/* RECON: missing 33:36837 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::isObjectActive */
/* RECON: missing 33:36843 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::getObjectRangeAsString */
/* RECON: missing 33:36885 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::getObjectRangeAsString */
/* RECON: missing 33:36890 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::executeObjectMethod */
/* RECON: missing 33:36897 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::executeObjectMethod */
/* RECON: missing 33:36910 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::getReturnValueAsString */
/* RECON: missing 33:36934 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass561::executeObjectMethod */
/* RECON: missing 33:36943 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::setArgFromString */
/* RECON: missing 33:36953 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::~ConsoleClass179 */
/* RECON: missing 33:36954 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::~ConsoleClass529 */
/* RECON: missing 33:36956 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass414::isObjectActive */
/* RECON: missing 33:37022 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::setArgFromString */
/* RECON: missing 33:37065 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::getObjectRange */
/* RECON: missing 33:37093 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::isObjectActive */
/* RECON: missing 33:37096 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::getObjectRange */
/* RECON: missing 33:37109 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::checkObjectRange */
/* RECON: missing 33:37136 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::checkObjectRange */
/* RECON: missing 33:37185 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::setArgFromString */
/* RECON: missing 33:37186 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::setArgFromString */
/* RECON: missing 33:37201 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::executeObjectMethod */
/* RECON: missing 33:37207 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::checkObjectRange */
/* RECON: missing 33:37264 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::checkObjectRange */
/* RECON: missing 33:37279 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::setArgFromString */
/* RECON: missing 33:37280 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::setArgFromString */
/* RECON: missing 33:37301 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::isObjectActive */
/* RECON: missing 33:37325 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::checkObjectRange */
/* RECON: missing 33:37326 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::checkObjectRange */
/* RECON: missing 33:37344 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::getObjectRange */
/* RECON: missing 33:37366 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::getReturnValueAsString */
/* RECON: missing 33:37383 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::~ConsoleClass334 */
/* RECON: missing 33:37392 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::checkObjectRange */
/* RECON: missing 33:37423 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::setArgFromString */
/* RECON: missing 33:37426 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:37434 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::getObjectRangeAsString */
/* RECON: missing 33:37440 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::~ConsoleClass134 */
/* RECON: missing 33:37587 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::isObjectActive */
/* RECON: missing 33:37629 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::~ConsoleClass196 */
/* RECON: missing 33:37698 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::getObjectRange */
/* RECON: missing 33:37732 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::executeObjectMethod */
/* RECON: missing 33:37781 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::isObjectActive */
/* RECON: missing 33:37817 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass291::executeObjectMethod */
/* RECON: missing 33:37824 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::~ConsoleClass202 */
/* RECON: missing 33:37905 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass419::isObjectActive */
/* RECON: missing 33:38064 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::isObjectActive */
/* RECON: missing 33:38071 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::getObjectRangeAsString */
/* RECON: missing 33:38094 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::getObjectRange */
/* RECON: missing 33:38131 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::~ConsoleClass496 */
/* RECON: missing 33:38151 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::~ConsoleClass506 */
/* RECON: missing 33:38164 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::executeObjectMethod */
/* RECON: missing 33:38192 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::getObjectRangeAsString */
/* RECON: missing 33:38193 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::getObjectRangeAsString */
/* RECON: missing 33:38212 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::getObjectRangeAsString */
/* RECON: missing 33:38217 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:38314 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::getObjectRange */
/* RECON: missing 33:38369 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass420::isObjectActive */
/* RECON: missing 33:38397 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::getObjectRangeAsString */
/* RECON: missing 33:38453 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::executeObjectMethod */
/* RECON: missing 33:38479 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass140::executeObjectMethod */
/* RECON: missing 33:38486 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::getReturnValueAsString */
/* RECON: missing 33:38515 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::getObjectRangeAsString */
/* RECON: missing 33:38596 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::setArgFromString */
/* RECON: missing 33:38615 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::getObjectRange */
/* RECON: missing 33:38617 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass375::isObjectActive */
/* RECON: missing 33:38633 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::executeObjectMethod */
/* RECON: missing 33:38648 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::getObjectRange */
/* RECON: missing 33:38750 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass143::executeObjectMethod */
/* RECON: missing 33:38777 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::~ConsoleClass129 */
/* RECON: missing 33:38826 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::~ConsoleClass405 */
/* RECON: missing 33:38854 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::getObjectRange */
/* RECON: missing 33:38873 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::getReturnValueAsString */
/* RECON: missing 33:38995 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::objectHasRange */
/* RECON: missing 33:39037 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::checkObjectRange */
/* RECON: missing 33:39077 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::getReturnValueAsString */
/* RECON: missing 33:39121 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::isObjectActive */
/* RECON: missing 33:39260 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::getObjectRange */
/* RECON: missing 33:39261 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::getObjectRangeAsString */
/* RECON: missing 33:39290 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::~ConsoleClass333 */
/* RECON: missing 33:39350 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::isObjectActive */
/* RECON: missing 33:39387 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::isObjectActive */
/* RECON: missing 33:39406 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::getReturnValueAsString */
/* RECON: missing 33:39409 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::objectHasRange */
/* RECON: missing 33:39452 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::objectHasRange */
/* RECON: missing 33:39493 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::~ConsoleClass475 */
/* RECON: missing 33:39521 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass424::isObjectActive */
/* RECON: missing 33:39540 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::checkObjectRange */
/* RECON: missing 33:39541 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::checkObjectRange */
/* RECON: missing 33:39562 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::getObjectRangeAsString */
/* RECON: missing 33:39628 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::getObjectRangeAsString */
/* RECON: missing 33:39686 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::checkObjectRange */
/* RECON: missing 33:39709 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::executeObjectMethod */
/* RECON: missing 33:39712 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::~ConsoleClass493 */
/* RECON: missing 33:39862 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::checkObjectRange */
/* RECON: missing 33:39863 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::executeObjectMethod */
/* RECON: missing 33:39893 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::isObjectActive */
/* RECON: missing 33:39933 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::getObjectRangeAsString */
/* RECON: missing 33:39987 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::objectHasRange */
/* RECON: missing 33:40043 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::~ConsoleClass342 */
/* RECON: missing 33:40053 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::objectHasRange */
/* RECON: missing 33:40061 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::objectHasRange */
/* RECON: missing 33:40118 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::getReturnValueAsString */
/* RECON: missing 33:40137 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::~ConsoleClass343 */
/* RECON: missing 33:40139 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::executeObjectMethod */
/* RECON: missing 33:40188 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::~ConsoleClass166 */
/* RECON: missing 33:40189 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::~ConsoleClass516 */
/* RECON: missing 33:40194 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::checkObjectRange */
/* RECON: missing 33:40198 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::getReturnValueAsString */
/* RECON: missing 33:40199 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::getReturnValueAsString */
/* RECON: missing 33:40221 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::getObjectRange */
/* RECON: missing 33:40239 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::executeObjectMethod */
/* RECON: missing 33:40274 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::~ConsoleClass279 */
/* RECON: missing 33:40283 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::objectHasRange */
/* RECON: missing 33:40342 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass523::isObjectActive */
/* RECON: missing 33:40429 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::executeObjectMethod */
/* RECON: missing 33:40433 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::isObjectActive */
/* RECON: missing 33:40441 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::objectHasRange */
/* RECON: missing 33:40459 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::getObjectRangeAsString */
/* RECON: missing 33:40485 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::checkObjectRange */
/* RECON: missing 33:40486 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::checkObjectRange */
/* RECON: missing 33:40522 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::~ConsoleClass522 */
/* RECON: missing 33:40576 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass296::isObjectActive */
/* RECON: missing 33:40648 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::getObjectRange */
/* RECON: missing 33:40691 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::~ConsoleClass195 */
/* RECON: missing 33:40716 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::getReturnValueAsString */
/* RECON: missing 33:40744 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::getObjectRange */
/* RECON: missing 33:40767 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::objectHasRange */
/* RECON: missing 33:40783 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::setArgFromString */
/* RECON: missing 33:40826 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::setArgFromString */
/* RECON: missing 33:40835 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::setArgFromString */
/* RECON: missing 33:40836 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::setArgFromString */
/* RECON: missing 33:40902 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::isObjectActive */
/* RECON: missing 33:40915 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::~ConsoleClass71 */
/* RECON: missing 33:40935 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::getReturnValueAsString */
/* RECON: missing 33:40975 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::executeObjectMethod */
/* RECON: missing 33:41008 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::getReturnValueAsString */
/* RECON: missing 33:41010 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::getObjectRange */
/* RECON: missing 33:41016 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::~ConsoleClass178 */
/* RECON: missing 33:41017 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::~ConsoleClass528 */
/* RECON: missing 33:41019 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:41032 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::checkObjectRange */
/* RECON: missing 33:41080 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::setArgFromString */
/* RECON: missing 33:41111 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass438::getReturnValueAsString */
/* RECON: missing 33:41177 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::isObjectActive */
/* RECON: missing 33:41205 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::~ConsoleClass413 */
/* RECON: missing 33:41248 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass280::executeObjectMethod */
/* RECON: missing 33:41294 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::executeObjectMethod */
/* RECON: missing 33:41317 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::objectHasRange */
/* RECON: missing 33:41388 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::executeObjectMethod */
/* RECON: missing 33:41423 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::isObjectActive */
/* RECON: missing 33:41426 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::objectHasRange */
/* RECON: missing 33:41546 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::getObjectRangeAsString */
/* RECON: missing 33:41576 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::objectHasRange */
/* RECON: missing 33:41590 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::getReturnValueAsString */
/* RECON: missing 33:41604 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:41626 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::~ConsoleClass277 */
/* RECON: missing 33:41719 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::executeObjectMethod */
/* RECON: missing 33:41790 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::isObjectActive */
/* RECON: missing 33:41834 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::isObjectActive */
/* RECON: missing 33:41895 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::checkObjectRange */
/* RECON: missing 33:42010 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::objectHasRange */
/* RECON: missing 33:42074 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::checkObjectRange */
/* RECON: missing 33:42138 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::getReturnValueAsString */
/* RECON: missing 33:42164 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::checkObjectRange */
/* RECON: missing 33:42165 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::checkObjectRange */
/* RECON: missing 33:42190 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::setArgFromString */
/* RECON: missing 33:42350 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::getObjectRangeAsString */
/* RECON: missing 33:42371 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::objectHasRange */
/* RECON: missing 33:42450 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass414::executeObjectMethod */
/* RECON: missing 33:42451 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::executeObjectMethod */
/* RECON: missing 33:42528 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::getReturnValueAsString */
/* RECON: missing 33:42561 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::isObjectActive */
/* RECON: missing 33:42562 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::getObjectRangeAsString */
/* RECON: missing 33:42573 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::getObjectRangeAsString */
/* RECON: missing 33:42591 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::getObjectRange */
/* RECON: missing 33:42605 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::setArgFromString */
/* RECON: missing 33:42635 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::objectHasRange */
/* RECON: missing 33:42642 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::executeObjectMethod */
/* RECON: missing 33:42650 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass443::executeObjectMethod */
/* RECON: missing 33:42655 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::getObjectRangeAsString */
/* RECON: missing 33:42756 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::getObjectRange */
/* RECON: missing 33:42781 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::~ConsoleClass151 */
/* RECON: missing 33:42799 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::setArgFromString */
/* RECON: missing 33:42820 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::executeObjectMethod */
/* RECON: missing 33:42824 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::~ConsoleClass128 */
/* RECON: missing 33:42873 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::getObjectRange */
/* RECON: missing 33:42901 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::setArgFromString */
/* RECON: missing 33:42912 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::getObjectRange */
/* RECON: missing 33:42934 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::getReturnValueAsString */
/* RECON: missing 33:42997 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::getObjectRange */
/* RECON: missing 33:43004 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::getObjectRangeAsString */
/* RECON: missing 33:43034 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::getObjectRange */
/* RECON: missing 33:43070 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::executeObjectMethod */
/* RECON: missing 33:43094 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::getObjectRange */
/* RECON: missing 33:43096 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::getObjectRangeAsString */
/* RECON: missing 33:43100 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::getObjectRangeAsString */
/* RECON: missing 33:43122 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::getObjectRange */
/* RECON: missing 33:43130 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::getObjectRange */
/* RECON: missing 33:43161 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::getReturnValueAsString */
/* RECON: missing 33:43198 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::getReturnValueAsString */
/* RECON: missing 33:43222 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::getReturnValueAsString */
/* RECON: missing 33:43227 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::getObjectRangeAsString */
/* RECON: missing 33:43241 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::setArgFromString */
/* RECON: missing 33:43242 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::setArgFromString */
/* RECON: missing 33:43288 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:43295 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::checkObjectRange */
/* RECON: missing 33:43352 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass420::executeObjectMethod */
/* RECON: missing 33:43379 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::getObjectRangeAsString */
/* RECON: missing 33:43414 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::objectHasRange */
/* RECON: missing 33:43416 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::executeObjectMethod */
/* RECON: missing 33:43430 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:43441 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::executeObjectMethod */
/* RECON: missing 33:43443 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::getObjectRange */
/* RECON: missing 33:43476 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::getObjectRangeAsString */
/* RECON: missing 33:43563 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::setArgFromString */
/* RECON: missing 33:43581 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass297::isObjectActive */
/* RECON: missing 33:43654 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::objectHasRange */
/* RECON: missing 33:43675 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::getReturnValueAsString */
/* RECON: missing 33:43684 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::checkObjectRange */
/* RECON: missing 33:43704 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::~ConsoleClass76 */
/* RECON: missing 33:43769 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::~ConsoleClass315 */
/* RECON: missing 33:43780 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::checkObjectRange */
/* RECON: missing 33:43792 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::objectHasRange */
/* RECON: missing 33:43814 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::objectHasRange */
/* RECON: missing 33:43929 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::getObjectRange */
/* RECON: missing 33:43946 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::~ConsoleClass196 */
/* RECON: missing 33:43947 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::~ConsoleClass171 */
/* RECON: missing 33:43998 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::getObjectRange */
/* RECON: missing 33:44002 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::executeObjectMethod */
/* RECON: missing 33:44009 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::executeObjectMethod */
/* RECON: missing 33:44072 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::~ConsoleClass176 */
/* RECON: missing 33:44073 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::~ConsoleClass526 */
/* RECON: missing 33:44179 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::getReturnValueAsString */
/* RECON: missing 33:44236 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::executeObjectMethod */
/* RECON: missing 33:44273 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::setArgFromString */
/* RECON: missing 33:44293 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::~ConsoleClass366 */
/* RECON: missing 33:44360 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::checkObjectRange */
/* RECON: missing 33:44373 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::~ConsoleClass415 */
/* RECON: missing 33:44383 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::getReturnValueAsString */
/* RECON: missing 33:44390 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::objectHasRange */
/* RECON: missing 33:44399 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::isObjectActive */
/* RECON: missing 33:44500 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::~ConsoleClass72 */
/* RECON: missing 33:44545 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::checkObjectRange */
/* RECON: missing 33:44571 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::~ConsoleClass190 */
/* RECON: missing 33:44572 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::~ConsoleClass540 */
/* RECON: missing 33:44578 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::executeObjectMethod */
/* RECON: missing 33:44579 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::executeObjectMethod */
/* RECON: missing 33:44635 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass299::executeObjectMethod */
/* RECON: missing 33:44687 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::~ConsoleClass72 */
/* RECON: missing 33:44703 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::checkObjectRange */
/* RECON: missing 33:44740 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::~ConsoleClass474 */
/* RECON: missing 33:44758 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::getObjectRange */
/* RECON: missing 33:44810 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::getReturnValueAsString */
/* RECON: missing 33:44909 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::checkObjectRange */
/* RECON: missing 33:45016 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::setArgFromString */
/* RECON: missing 33:45017 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::setArgFromString */
/* RECON: missing 33:45065 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::getReturnValueAsString */
/* RECON: missing 33:45076 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::~ConsoleClass313 */
/* RECON: missing 33:45128 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::isObjectActive */
/* RECON: missing 33:45150 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::isObjectActive */
/* RECON: missing 33:45183 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::checkObjectRange */
/* RECON: missing 33:45201 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::executeObjectMethod */
/* RECON: missing 33:45275 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::objectHasRange */
/* RECON: missing 33:45320 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::getObjectRangeAsString */
/* RECON: missing 33:45428 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::~ConsoleClass394 */
/* RECON: missing 33:45433 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::executeObjectMethod */
/* RECON: missing 33:45489 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::executeObjectMethod */
/* RECON: missing 33:45616 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::checkObjectRange */
/* RECON: missing 33:45617 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::checkObjectRange */
/* RECON: missing 33:45635 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:45695 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::objectHasRange */
/* RECON: missing 33:45705 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::setArgFromString */
/* RECON: missing 33:45754 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:45838 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::executeObjectMethod */
/* RECON: missing 33:45876 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::checkObjectRange */
/* RECON: missing 33:45967 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::checkObjectRange */
/* RECON: missing 33:45997 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::checkObjectRange */
/* RECON: missing 33:45999 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::setArgFromString */
/* RECON: missing 33:46024 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::getReturnValueAsString */
/* RECON: missing 33:46038 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass405::getObjectRangeAsString */
/* RECON: missing 33:46052 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::getObjectRangeAsString */
/* RECON: missing 33:46086 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::executeObjectMethod */
/* RECON: missing 33:46133 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::setArgFromString */
/* RECON: missing 33:46150 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::checkObjectRange */
/* RECON: missing 33:46250 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::~ConsoleClass191 */
/* RECON: missing 33:46251 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::~ConsoleClass541 */
/* RECON: missing 33:46282 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::getObjectRangeAsString */
/* RECON: missing 33:46294 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass118::executeObjectMethod */
/* RECON: missing 33:46340 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass437::executeObjectMethod */
/* RECON: missing 33:46357 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::isObjectActive */
/* RECON: missing 33:46374 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::executeObjectMethod */
/* RECON: missing 33:46438 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::getObjectRange */
/* RECON: missing 33:46495 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::getObjectRangeAsString */
/* RECON: missing 33:46502 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass294::isObjectActive */
/* RECON: missing 33:46531 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::~ConsoleClass175 */
/* RECON: missing 33:46532 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::~ConsoleClass525 */
/* RECON: missing 33:46547 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:46564 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::getReturnValueAsString */
/* RECON: missing 33:46588 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass282::executeObjectMethod */
/* RECON: missing 33:46728 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::getReturnValueAsString */
/* RECON: missing 33:46736 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::~ConsoleClass552 */
/* RECON: missing 33:46763 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::getReturnValueAsString */
/* RECON: missing 33:46825 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::getObjectRangeAsString */
/* RECON: missing 33:46831 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::objectHasRange */
/* RECON: missing 33:46859 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::getObjectRange */
/* RECON: missing 33:46861 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::getObjectRangeAsString */
/* RECON: missing 33:46876 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::getObjectRange */
/* RECON: missing 33:46972 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::~ConsoleClass75 */
/* RECON: missing 33:47009 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::getObjectRangeAsString */
/* RECON: missing 33:47024 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::checkObjectRange */
/* RECON: missing 33:47048 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass365::executeObjectMethod */
/* RECON: missing 33:47071 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass378::executeObjectMethod */
/* RECON: missing 33:47186 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::getObjectRange */
/* RECON: missing 33:47209 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::getReturnValueAsString */
/* RECON: missing 33:47262 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::~ConsoleClass309 */
/* RECON: missing 33:47307 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass268::isObjectActive */
/* RECON: missing 33:47334 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::~ConsoleClass391 */
/* RECON: missing 33:47342 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::getReturnValueAsString */
/* RECON: missing 33:47364 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::executeObjectMethod */
/* RECON: missing 33:47378 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::~ConsoleClass277 */
/* RECON: missing 33:47400 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::~ConsoleClass316 */
/* RECON: missing 33:47525 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::setArgFromString */
/* RECON: missing 33:47590 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass382::isObjectActive */
/* RECON: missing 33:47604 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::getObjectRangeAsString */
/* RECON: missing 33:47617 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::checkObjectRange */
/* RECON: missing 33:47620 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::isObjectActive */
/* RECON: missing 33:47695 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass558::executeObjectMethod */
/* RECON: missing 33:47696 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::getReturnValueAsString */
/* RECON: missing 33:47701 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::isObjectActive */
/* RECON: missing 33:47805 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::~ConsoleClass489 */
/* RECON: missing 33:47890 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::~ConsoleClass527 */
/* RECON: missing 33:47910 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::getObjectRangeAsString */
/* RECON: missing 33:47971 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::objectHasRange */
/* RECON: missing 33:47985 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::getObjectRange */
/* RECON: missing 33:48020 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::isObjectActive */
/* RECON: missing 33:48065 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::executeObjectMethod */
/* RECON: missing 33:48082 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::getReturnValueAsString */
/* RECON: missing 33:48128 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::objectHasRange */
/* RECON: missing 33:48133 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::getObjectRangeAsString */
/* RECON: missing 33:48146 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::isObjectActive */
/* RECON: missing 33:48171 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::executeObjectMethod */
/* RECON: missing 33:48172 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::executeObjectMethod */
/* RECON: missing 33:48309 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::~ConsoleClass132 */
/* RECON: missing 33:48341 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass412::executeObjectMethod */
/* RECON: missing 33:48384 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::setArgFromString */
/* RECON: missing 33:48386 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::getObjectRangeAsString */
/* RECON: missing 33:48389 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:48445 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::setArgFromString */
/* RECON: missing 33:48473 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::isObjectActive */
/* RECON: missing 33:48549 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::~ConsoleClass390 */
/* RECON: missing 33:48588 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::getObjectRangeAsString */
/* RECON: missing 33:48629 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::~ConsoleClass93 */
/* RECON: missing 33:48669 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::setArgFromString */
/* RECON: missing 33:48675 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass139::getObjectRangeAsString */
/* RECON: missing 33:48683 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::setArgFromString */
/* RECON: missing 33:48724 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::~ConsoleClass475 */
/* RECON: missing 33:48726 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass281::executeObjectMethod */
/* RECON: missing 33:48729 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::getObjectRangeAsString */
/* RECON: missing 33:48766 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::setArgFromString */
/* RECON: missing 33:48802 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::getObjectRange */
/* RECON: missing 33:48841 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::getObjectRange */
/* RECON: missing 33:48847 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::getReturnValueAsString */
/* RECON: missing 33:48866 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::setArgFromString */
/* RECON: missing 33:48885 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::isObjectActive */
/* RECON: missing 33:48897 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::~ConsoleClass393 */
/* RECON: missing 33:48906 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::checkObjectRange */
/* RECON: missing 33:48933 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::~ConsoleClass73 */
/* RECON: missing 33:48953 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass72::checkObjectRange */
/* RECON: missing 33:48960 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::~ConsoleClass203 */
/* RECON: missing 33:48964 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::getReturnValueAsString */
/* RECON: missing 33:49005 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::checkObjectRange */
/* RECON: missing 33:49018 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::getObjectRange */
/* RECON: missing 33:49133 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::~ConsoleClass493 */
/* RECON: missing 33:49146 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::objectHasRange */
/* RECON: missing 33:49187 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::getObjectRangeAsString */
/* RECON: missing 33:49253 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass302::isObjectActive */
/* RECON: missing 33:49305 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::isObjectActive */
/* RECON: missing 33:49316 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass394::checkObjectRange */
/* RECON: missing 33:49377 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::setArgFromString */
/* RECON: missing 33:49387 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::getObjectRange */
/* RECON: missing 33:49436 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::getReturnValueAsString */
/* RECON: missing 33:49437 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::~ConsoleClass352 */
/* RECON: missing 33:49453 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass563::executeObjectMethod */
/* RECON: missing 33:49475 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::executeObjectMethod */
/* RECON: missing 33:49536 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::getObjectRange */
/* RECON: missing 33:49548 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::getReturnValueAsString */
/* RECON: missing 33:49576 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::~ConsoleClass353 */
/* RECON: missing 33:49590 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::setArgFromString */
/* RECON: missing 33:49630 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::setArgFromString */
/* RECON: missing 33:49652 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::~ConsoleClass195 */
/* RECON: missing 33:49673 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::getObjectRangeAsString */
/* RECON: missing 33:49739 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::setArgFromString */
/* RECON: missing 33:49827 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::checkObjectRange */
/* RECON: missing 33:49845 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::getObjectRange */
/* RECON: missing 33:49851 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass515::isObjectActive */
/* RECON: missing 33:49858 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::setArgFromString */
/* RECON: missing 33:49886 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass481::executeObjectMethod */
/* RECON: missing 33:49955 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::~ConsoleClass538 */
/* RECON: missing 33:49956 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::~ConsoleClass573 */
/* RECON: missing 33:50058 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::setArgFromString */
/* RECON: missing 33:50211 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::getReturnValueAsString */
/* RECON: missing 33:50229 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::isObjectActive */
/* RECON: missing 33:50276 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::isObjectActive */
/* RECON: missing 33:50476 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::~ConsoleClass201 */
/* RECON: missing 33:50501 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::setArgFromString */
/* RECON: missing 33:50530 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::setArgFromString */
/* RECON: missing 33:50532 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::checkObjectRange */
/* RECON: missing 33:50579 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::getObjectRangeAsString */
/* RECON: missing 33:50765 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::getObjectRangeAsString */
/* RECON: missing 33:50898 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass416::isObjectActive */
/* RECON: missing 33:50916 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::objectHasRange */
/* RECON: missing 33:50947 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::getObjectRangeAsString */
/* RECON: missing 33:50967 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::executeObjectMethod */
/* RECON: missing 33:51055 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::~ConsoleClass103 */
/* RECON: missing 33:51103 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::checkObjectRange */
/* RECON: missing 33:51124 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::objectHasRange */
/* RECON: missing 33:51140 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::checkObjectRange */
/* RECON: missing 33:51187 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::isObjectActive */
/* RECON: missing 33:51195 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::~ConsoleClass126 */
/* RECON: missing 33:51231 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::isObjectActive */
/* RECON: missing 33:51248 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::getReturnValueAsString */
/* RECON: missing 33:51280 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::~ConsoleClass517 */
/* RECON: missing 33:51306 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::getReturnValueAsString */
/* RECON: missing 33:51362 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass281::isObjectActive */
/* RECON: missing 33:51363 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::objectHasRange */
/* RECON: missing 33:51471 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::objectHasRange */
/* RECON: missing 33:51546 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::getObjectRangeAsString */
/* RECON: missing 33:51633 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::getObjectRangeAsString */
/* RECON: missing 33:51736 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::objectHasRange */
/* RECON: missing 33:51796 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::isObjectActive */
/* RECON: missing 33:51912 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::setArgFromString */
/* RECON: missing 33:51914 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::isObjectActive */
/* RECON: missing 33:51964 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::~ConsoleClass333 */
/* RECON: missing 33:51991 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass199::executeObjectMethod */
/* RECON: missing 33:51992 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::executeObjectMethod */
/* RECON: missing 33:52028 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::getObjectRangeAsString */
/* RECON: missing 33:52054 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::setArgFromString */
/* RECON: missing 33:52080 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::isObjectActive */
/* RECON: missing 33:52101 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::setArgFromString */
/* RECON: missing 33:52102 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::setArgFromString */
/* RECON: missing 33:52131 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::objectHasRange */
/* RECON: missing 33:52181 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::~ConsoleClass124 */
/* RECON: missing 33:52187 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::getReturnValueAsString */
/* RECON: missing 33:52198 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::getObjectRange */
/* RECON: missing 33:52257 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::~ConsoleClass367 */
/* RECON: missing 33:52357 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::~ConsoleClass549 */
/* RECON: missing 33:52392 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:52396 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::objectHasRange */
/* RECON: missing 33:52437 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::getReturnValueAsString */
/* RECON: missing 33:52456 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass200::executeObjectMethod */
/* RECON: missing 33:52498 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::getReturnValueAsString */
/* RECON: missing 33:52503 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::checkObjectRange */
/* RECON: missing 33:52534 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::~ConsoleClass74 */
/* RECON: missing 33:52571 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass476::isObjectActive */
/* RECON: missing 33:52582 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::getObjectRangeAsString */
/* RECON: missing 33:52627 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::getObjectRange */
/* RECON: missing 33:52634 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass302::executeObjectMethod */
/* RECON: missing 33:52659 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass167::executeObjectMethod */
/* RECON: missing 33:52660 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass517::executeObjectMethod */
/* RECON: missing 33:52699 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::getObjectRangeAsString */
/* RECON: missing 33:52764 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::getObjectRangeAsString */
/* RECON: missing 33:52796 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::getObjectRange */
/* RECON: missing 33:52804 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::executeObjectMethod */
/* RECON: missing 33:53007 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::objectHasRange */
/* RECON: missing 33:53032 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::setArgFromString */
/* RECON: missing 33:53097 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::isObjectActive */
/* RECON: missing 33:53130 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::~ConsoleClass169 */
/* RECON: missing 33:53131 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::~ConsoleClass519 */
/* RECON: missing 33:53157 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::objectHasRange */
/* RECON: missing 33:53166 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass511::checkObjectRange */
/* RECON: missing 33:53180 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::objectHasRange */
/* RECON: missing 33:53235 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass290::executeObjectMethod */
/* RECON: missing 33:53256 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::getReturnValueAsString */
/* RECON: missing 33:53279 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::~ConsoleClass134 */
/* RECON: missing 33:53323 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::getReturnValueAsString */
/* RECON: missing 33:53335 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass492::getObjectRange */
/* RECON: missing 33:53358 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass333::getObjectRange */
/* RECON: missing 33:53359 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::getObjectRange */
/* RECON: missing 33:53374 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::objectHasRange */
/* RECON: missing 33:53376 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::~ConsoleClass287 */
/* RECON: missing 33:53392 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::executeObjectMethod */
/* RECON: missing 33:53515 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::isObjectActive */
/* RECON: missing 33:53516 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::getObjectRangeAsString */
/* RECON: missing 33:53531 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass362::isObjectActive */
/* RECON: missing 33:53535 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::checkObjectRange */
/* RECON: missing 33:53559 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass74::executeObjectMethod */
/* RECON: missing 33:53565 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::getReturnValueAsString */
/* RECON: missing 33:53633 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::~ConsoleClass410 */
/* RECON: missing 33:53695 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::~ConsoleClass179 */
/* RECON: missing 33:53696 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::~ConsoleClass529 */
/* RECON: missing 33:53749 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::isObjectActive */
/* RECON: missing 33:53834 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::setArgFromString */
/* RECON: missing 33:54032 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::objectHasRange */
/* RECON: missing 33:54120 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::objectHasRange */
/* RECON: missing 33:54127 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::~ConsoleClass551 */
/* RECON: missing 33:54175 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::setArgFromString */
/* RECON: missing 33:54176 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::setArgFromString */
/* RECON: missing 33:54295 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::isObjectActive */
/* RECON: missing 33:54369 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::isObjectActive */
/* RECON: missing 33:54389 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::objectHasRange */
/* RECON: missing 33:54439 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::executeObjectMethod */
/* RECON: missing 33:54446 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass475::checkObjectRange */
/* RECON: missing 33:54471 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass382::executeObjectMethod */
/* RECON: missing 33:54511 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::getObjectRange */
/* RECON: missing 33:54614 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::~ConsoleClass202 */
/* RECON: missing 33:54697 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass294::executeObjectMethod */
/* RECON: missing 33:54699 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::~ConsoleClass102 */
/* RECON: missing 33:54713 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::objectHasRange */
/* RECON: missing 33:54755 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::objectHasRange */
/* RECON: missing 33:54952 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::getObjectRangeAsString */
/* RECON: missing 33:54981 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::objectHasRange */
/* RECON: missing 33:54997 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::getReturnValueAsString */
/* RECON: missing 33:55068 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::~ConsoleClass505 */
/* RECON: missing 33:55115 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::~ConsoleClass131 */
/* RECON: missing 33:55124 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::objectHasRange */
/* RECON: missing 33:55159 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::isObjectActive */
/* RECON: missing 33:55181 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass512::isObjectActive */
/* RECON: missing 33:55194 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::getObjectRangeAsString */
/* RECON: missing 33:55231 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::getReturnValueAsString */
/* RECON: missing 33:55288 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::setArgFromString */
/* RECON: missing 33:55400 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::getReturnValueAsString */
/* RECON: missing 33:55431 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::checkObjectRange */
/* RECON: missing 33:55432 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::checkObjectRange */
/* RECON: missing 33:55434 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::executeObjectMethod */
/* RECON: missing 33:55444 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::isObjectActive */
/* RECON: missing 33:55481 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass301::isObjectActive */
/* RECON: missing 33:55517 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::checkObjectRange */
/* RECON: missing 33:55518 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::checkObjectRange */
/* RECON: missing 33:55546 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::setArgFromString */
/* RECON: missing 33:55548 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass268::executeObjectMethod */
/* RECON: missing 33:55597 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass415::objectHasRange */
/* RECON: missing 33:55601 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass166::objectHasRange */
/* RECON: missing 33:55664 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::checkObjectRange */
/* RECON: missing 33:55680 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass552::~ConsoleClass552 */
/* RECON: missing 33:55704 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::objectHasRange */
/* RECON: missing 33:55761 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::getObjectRange */
/* RECON: missing 33:55802 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::objectHasRange */
/* RECON: missing 33:55811 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::getObjectRange */
/* RECON: missing 33:55823 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::setArgFromString */
/* RECON: missing 33:55849 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::getObjectRangeAsString */
/* RECON: missing 33:55911 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::getObjectRangeAsString */
/* RECON: missing 33:55964 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::isObjectActive */
/* RECON: missing 33:56018 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::objectHasRange */
/* RECON: missing 33:56040 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::getReturnValueAsString */
/* RECON: missing 33:56048 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass419::executeObjectMethod */
/* RECON: missing 33:56086 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::executeObjectMethod */
/* RECON: missing 33:56103 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::isObjectActive */
/* RECON: missing 33:56136 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:56151 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:56180 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass315::getObjectRange */
/* RECON: missing 33:56182 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::executeObjectMethod */
/* RECON: missing 33:56191 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::executeObjectMethod */
/* RECON: missing 33:56198 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::isObjectActive */
/* RECON: missing 33:56229 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::objectHasRange */
/* RECON: missing 33:56241 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::isObjectActive */
/* RECON: missing 33:56258 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass416::executeObjectMethod */
/* RECON: missing 33:56297 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::getReturnValueAsString */
/* RECON: missing 33:56371 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::setArgFromString */
/* RECON: missing 33:56393 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass144::executeObjectMethod */
/* RECON: missing 33:56453 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass301::executeObjectMethod */
/* RECON: missing 33:56486 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::objectHasRange */
/* RECON: missing 33:56517 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::getReturnValueAsString */
/* RECON: missing 33:56580 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::getObjectRange */
/* RECON: missing 33:56584 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::getReturnValueAsString */
/* RECON: missing 33:56608 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::objectHasRange */
/* RECON: missing 33:56626 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::~ConsoleClass176 */
/* RECON: missing 33:56627 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::~ConsoleClass526 */
/* RECON: missing 33:56642 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::getObjectRangeAsString */
/* RECON: missing 33:56692 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::getReturnValueAsString */
/* RECON: missing 33:56699 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::~ConsoleClass391 */
/* RECON: missing 33:56701 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass560::executeObjectMethod */
/* RECON: missing 33:56895 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::~ConsoleClass127 */
/* RECON: missing 33:56927 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::getReturnValueAsString */
/* RECON: missing 33:56953 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::objectHasRange */
/* RECON: missing 33:56999 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass412::isObjectActive */
/* RECON: missing 33:57001 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::getObjectRangeAsString */
/* RECON: missing 33:57014 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::~ConsoleClass367 */
/* RECON: missing 33:57020 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::objectHasRange */
/* RECON: missing 33:57061 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::getObjectRange */
/* RECON: missing 33:57067 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::setArgFromString */
/* RECON: missing 33:57104 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::isObjectActive */
/* RECON: missing 33:57131 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass103::getReturnValueAsString */
/* RECON: missing 33:57199 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::getReturnValueAsString */
/* RECON: missing 33:57210 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::getObjectRange */
/* RECON: missing 33:57212 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::~ConsoleClass135 */
/* RECON: missing 33:57221 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::~ConsoleClass138 */
/* RECON: missing 33:57239 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::objectHasRange */
/* RECON: missing 33:57307 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::executeObjectMethod */
/* RECON: missing 33:57324 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::executeObjectMethod */
/* RECON: missing 33:57340 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::setArgFromString */
/* RECON: missing 33:57436 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass137::executeObjectMethod */
/* RECON: missing 33:57457 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::getObjectRangeAsString */
/* RECON: missing 33:57466 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass516::getObjectRange */
/* RECON: missing 33:57485 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::getObjectRange */
/* RECON: missing 33:57506 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass148::getReturnValueAsString */
/* RECON: missing 33:57578 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::~ConsoleClass550 */
/* RECON: missing 33:57623 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::checkObjectRange */
/* RECON: missing 33:57647 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass352::isObjectActive */
/* RECON: missing 33:57684 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::objectHasRange */
/* RECON: missing 33:57813 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::setArgFromString */
/* RECON: missing 33:57820 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::~ConsoleClass393 */
/* RECON: missing 33:57908 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::setArgFromString */
/* RECON: missing 33:57921 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass196::checkObjectRange */
/* RECON: missing 33:58008 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass504::getReturnValueAsString */
/* RECON: missing 33:58145 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass190::getObjectRangeAsString */
/* RECON: missing 33:58156 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass393::getObjectRangeAsString */
/* RECON: missing 33:58188 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::setArgFromString */
/* RECON: missing 33:58300 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::getObjectRangeAsString */
/* RECON: missing 33:58396 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::executeObjectMethod */
/* RECON: missing 33:58426 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::getObjectRangeAsString */
/* RECON: missing 33:58548 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::getReturnValueAsString */
/* RECON: missing 33:58565 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass367::getReturnValueAsString */
/* RECON: missing 33:58584 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::checkObjectRange */
/* RECON: missing 33:58626 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass495::~ConsoleClass495 */
/* RECON: missing 33:58630 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::setArgFromString */
/* RECON: missing 33:58631 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::setArgFromString */
/* RECON: missing 33:58638 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::checkObjectRange */
/* RECON: missing 33:58669 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass342::isObjectActive */
/* RECON: missing 33:58819 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::objectHasRange */
/* RECON: missing 33:58922 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass523::executeObjectMethod */
/* RECON: missing 33:59014 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::~ConsoleClass152 */
/* RECON: missing 33:59135 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::objectHasRange */
/* RECON: missing 33:59168 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::~ConsoleClass369 */
/* RECON: missing 33:59235 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass151::getReturnValueAsString */
/* RECON: missing 33:59261 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::~ConsoleClass538 */
/* RECON: missing 33:59262 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass573::~ConsoleClass573 */
/* RECON: missing 33:59278 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::getReturnValueAsString */
/* RECON: missing 33:59300 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass375::executeObjectMethod */
/* RECON: missing 33:59312 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass179::executeObjectMethod */
/* RECON: missing 33:59313 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass529::executeObjectMethod */
/* RECON: missing 33:59323 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::executeObjectMethod */
/* RECON: missing 33:59328 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::~ConsoleClass183 */
/* RECON: missing 33:59329 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass533::~ConsoleClass533 */
/* RECON: missing 33:59363 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass204::getReturnValueAsString */
/* RECON: missing 33:59387 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::~ConsoleClass288 */
/* RECON: missing 33:59408 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::getObjectRangeAsString */
/* RECON: missing 33:59419 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::~ConsoleClass130 */
/* RECON: missing 33:59427 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::getObjectRange */
/* RECON: missing 33:59432 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::~ConsoleClass175 */
/* RECON: missing 33:59433 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::~ConsoleClass525 */
/* RECON: missing 33:59464 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass288::getReturnValueAsString */
/* RECON: missing 33:59474 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::~ConsoleClass127 */
/* RECON: missing 33:59488 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::isObjectActive */
/* RECON: missing 33:59508 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::isObjectActive */
/* RECON: missing 33:59517 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::getObjectRange */
/* RECON: missing 33:59524 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::setArgFromString */
/* RECON: missing 33:59530 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::objectHasRange */
/* RECON: missing 33:59565 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass201::getReturnValueAsString */
/* RECON: missing 33:59577 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::executeObjectMethod */
/* RECON: missing 33:59589 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::executeObjectMethod */
/* RECON: missing 33:59661 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass508::checkObjectRange */
/* RECON: missing 33:59691 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::~ConsoleClass413 */
/* RECON: missing 33:59729 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass544::~ConsoleClass544 */
/* RECON: missing 33:59730 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::executeObjectMethod */
/* RECON: missing 33:59851 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::objectHasRange */
/* RECON: missing 33:59929 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::getObjectRange */
/* RECON: missing 33:59940 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::getObjectRange */
/* RECON: missing 33:60006 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::executeObjectMethod */
/* RECON: missing 33:60065 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::objectHasRange */
/* RECON: missing 33:60170 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass514::getObjectRange */
/* RECON: missing 33:60193 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::executeObjectMethod */
/* RECON: missing 33:60380 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::checkObjectRange */
/* RECON: missing 33:60449 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass368::setArgFromString */
/* RECON: missing 33:60469 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::~ConsoleClass366 */
/* RECON: missing 33:60489 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass71::isObjectActive */
/* RECON: missing 33:60499 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::checkObjectRange */
/* RECON: missing 33:60518 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::getObjectRangeAsString */
/* RECON: missing 33:60581 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass283::getObjectRange */
/* RECON: missing 33:60582 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::getReturnValueAsString */
/* RECON: missing 33:60657 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::isObjectActive */
/* RECON: missing 33:60679 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::getObjectRangeAsString */
/* RECON: missing 33:60695 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::isObjectActive */
/* RECON: missing 33:60749 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass496::getObjectRangeAsString */
/* RECON: missing 33:60755 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass291::isObjectActive */
/* RECON: missing 33:60858 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::~ConsoleClass522 */
/* RECON: missing 33:60869 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass478::executeObjectMethod */
/* RECON: missing 33:60874 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass369::isObjectActive */
/* RECON: missing 33:60887 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::getReturnValueAsString */
/* RECON: missing 33:60971 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::setArgFromString */
/* RECON: missing 33:60972 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass525::setArgFromString */
/* RECON: missing 33:60997 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass363::isObjectActive */
/* RECON: missing 33:61031 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass76::checkObjectRange */
/* RECON: missing 33:61042 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass286::getReturnValueAsString */
/* RECON: missing 33:61056 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::isObjectActive */
/* RECON: missing 33:61074 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::setArgFromString */
/* RECON: missing 33:61131 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass191::getObjectRange */
/* RECON: missing 33:61148 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::getReturnValueAsString */
/* RECON: missing 33:61205 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass195::getReturnValueAsString */
/* RECON: missing 33:61250 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::getObjectRange */
/* RECON: missing 33:61258 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::~ConsoleClass474 */
/* RECON: missing 33:61286 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::executeObjectMethod */
/* RECON: missing 33:61287 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::executeObjectMethod */
/* RECON: missing 33:61288 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass75::getObjectRange */
/* RECON: missing 33:61305 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::objectHasRange */
/* RECON: missing 33:61379 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::getObjectRangeAsString */
/* RECON: missing 33:61392 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::setArgFromString */
/* RECON: missing 33:61403 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass366::getObjectRange */
/* RECON: missing 33:61493 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::checkObjectRange */
/* RECON: missing 33:61574 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass176::executeObjectMethod */
/* RECON: missing 33:61575 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass526::executeObjectMethod */
/* RECON: missing 33:61581 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::getReturnValueAsString */
/* RECON: missing 33:61595 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::setArgFromString */
/* RECON: missing 33:61680 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass316::getObjectRangeAsString */
/* RECON: missing 33:61768 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::getObjectRangeAsString */
/* RECON: missing 33:61785 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass149::getReturnValueAsString */
/* RECON: missing 33:61786 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass73::~ConsoleClass73 */
/* RECON: missing 33:61798 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass126::checkObjectRange */
/* RECON: missing 33:61900 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass131::executeObjectMethod */
/* RECON: missing 33:61931 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass556::executeObjectMethod */
/* RECON: missing 33:62084 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass314::getReturnValueAsString */
/* RECON: missing 33:62120 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass497::~ConsoleClass497 */
/* RECON: missing 33:62156 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::getObjectRange */
/* RECON: missing 33:62283 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::executeObjectMethod */
/* RECON: missing 33:62284 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass534::executeObjectMethod */
/* RECON: missing 33:62320 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::isObjectActive */
/* RECON: missing 33:62363 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass365::isObjectActive */
/* RECON: missing 33:62413 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::isObjectActive */
/* RECON: missing 33:62422 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::checkObjectRange */
/* RECON: missing 33:62434 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass124::getObjectRange */
/* RECON: missing 33:62492 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::getObjectRange */
/* RECON: missing 33:62508 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::getObjectRange */
/* RECON: missing 33:62545 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::setArgFromString */
/* RECON: missing 33:62583 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::isObjectActive */
/* RECON: missing 33:62598 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::~ConsoleClass189 */
/* RECON: missing 33:62599 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::~ConsoleClass539 */
/* RECON: missing 33:62601 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass138::getReturnValueAsString */
/* RECON: missing 33:62641 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::~ConsoleClass128 */
/* RECON: missing 33:62647 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::checkObjectRange */
/* RECON: missing 33:62673 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::getReturnValueAsString */
/* RECON: missing 33:62690 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::getObjectRangeAsString */
/* RECON: missing 33:62703 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass174::~ConsoleClass174 */
/* RECON: missing 33:62712 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::getReturnValueAsString */
/* RECON: missing 33:62809 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::~ConsoleClass312 */
/* RECON: missing 33:62910 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass353::getObjectRange */
/* RECON: missing 33:62911 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::getObjectRange */
/* RECON: missing 33:62968 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass549::getObjectRangeAsString */
/* RECON: missing 33:63052 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::~ConsoleClass287 */
/* RECON: missing 33:63079 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass399::~ConsoleClass399 */
/* RECON: missing 33:63125 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::getObjectRangeAsString */
/* RECON: missing 33:63132 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::~ConsoleClass90 */
/* RECON: missing 33:63212 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass474::isObjectActive */
/* RECON: missing 33:63233 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::objectHasRange */
/* RECON: missing 33:63248 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass334::~ConsoleClass334 */
/* RECON: missing 33:63262 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass136::setArgFromString */
/* RECON: missing 33:63284 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::objectHasRange */
/* RECON: missing 33:63332 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass388::isObjectActive */
/* RECON: missing 33:63400 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::isObjectActive */
/* RECON: missing 33:63419 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::getObjectRangeAsString */
/* RECON: missing 33:63451 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass518::getObjectRangeAsString */
/* RECON: missing 33:63627 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::getReturnValueAsString */
/* RECON: missing 33:63653 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass152::getReturnValueAsString */
/* RECON: missing 33:63694 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass175::objectHasRange */
/* RECON: missing 33:63801 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::getObjectRangeAsString */
/* RECON: missing 33:63818 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass322::isObjectActive */
/* RECON: missing 33:63840 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass293::~ConsoleClass293 */
/* RECON: missing 33:63858 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass398::~ConsoleClass398 */
/* RECON: missing 33:63902 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::objectHasRange */
/* RECON: missing 33:63927 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass537::getObjectRange */
/* RECON: missing 33:63953 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass410::getReturnValueAsString */
/* RECON: missing 33:63987 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::getObjectRangeAsString */
/* RECON: missing 33:64038 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::getObjectRangeAsString */
/* RECON: missing 33:64114 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::getObjectRange */
/* RECON: missing 33:64145 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass494::getObjectRangeAsString */
/* RECON: missing 33:64292 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::getObjectRange */
/* RECON: missing 33:64318 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass134::getObjectRangeAsString */
/* RECON: missing 33:64327 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass370::~ConsoleClass370 */
/* RECON: missing 33:64420 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass127::checkObjectRange */
/* RECON: missing 33:64438 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass310::executeObjectMethod */
/* RECON: missing 33:64471 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass284::setArgFromString */
/* RECON: missing 33:64503 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass522::setArgFromString */
/* RECON: missing 33:64624 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::checkObjectRange */
/* RECON: missing 33:64667 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass391::executeObjectMethod */
/* RECON: missing 33:64726 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass507::~ConsoleClass507 */
/* RECON: missing 33:64758 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::getObjectRange */
/* RECON: missing 33:64784 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass186::~ConsoleClass186 */
/* RECON: missing 33:64785 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::~ConsoleClass536 */
/* RECON: missing 33:64799 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::getReturnValueAsString */
/* RECON: missing 33:64842 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::executeObjectMethod */
/* RECON: missing 33:64857 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass133::~ConsoleClass133 */
/* RECON: missing 33:64873 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::setArgFromString */
/* RECON: missing 33:64959 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass313::getObjectRangeAsString */
/* RECON: missing 33:64982 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass545::isObjectActive */
/* RECON: missing 33:65073 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass185::getReturnValueAsString */
/* RECON: missing 33:65177 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass299::isObjectActive */
/* RECON: missing 33:65226 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass551::executeObjectMethod */
/* RECON: missing 33:65403 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass547::~ConsoleClass547 */
/* RECON: missing 33:65415 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass189::getReturnValueAsString */
/* RECON: missing 33:65605 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass500::getObjectRangeAsString */
/* RECON: missing 33:65630 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass169::executeObjectMethod */
/* RECON: missing 33:65631 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass519::executeObjectMethod */
/* RECON: missing 33:65633 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass187::getReturnValueAsString */
/* RECON: missing 33:65635 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::executeObjectMethod */
/* RECON: missing 33:65641 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass178::~ConsoleClass178 */
/* RECON: missing 33:65642 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::~ConsoleClass528 */
/* RECON: missing 33:65665 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass309::checkObjectRange */
/* RECON: missing 33:65670 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass277::getObjectRange */
/* RECON: missing 33:65800 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass184::~ConsoleClass184 */
/* RECON: missing 33:65811 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass421::executeObjectMethod */
/* RECON: missing 33:65836 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::setArgFromString */
/* RECON: missing 33:65886 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass489::objectHasRange */
/* RECON: missing 33:65909 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass527::setArgFromString */
/* RECON: missing 33:66095 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass205::~ConsoleClass205 */
/* RECON: missing 33:66111 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass132::setArgFromString */
/* RECON: missing 33:66133 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass407::checkObjectRange */
/* RECON: missing 33:66157 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass150::getObjectRangeAsString */
/* RECON: missing 33:66188 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::~ConsoleClass383 */
/* RECON: missing 33:66194 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::getObjectRangeAsString */
/* RECON: missing 33:66205 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass279::setArgFromString */
/* RECON: missing 33:66383 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass505::executeObjectMethod */
/* RECON: missing 33:66391 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::isObjectActive */
/* RECON: missing 33:66439 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass539::isObjectActive */
/* RECON: missing 33:66447 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::~ConsoleClass266 */
/* RECON: missing 33:66503 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass541::isObjectActive */
/* RECON: missing 33:66540 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass528::getObjectRangeAsString */
/* RECON: missing 33:66586 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass129::isObjectActive */
/* RECON: missing 33:66709 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass343::~ConsoleClass343 */
/* RECON: missing 33:66719 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass135::~ConsoleClass135 */
/* RECON: missing 33:66756 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass183::isObjectActive */
/* RECON: missing 33:66760 dice::hfe::world::ClassFactory::create */
/* RECON: missing 33:66780 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::setArgFromString */
/* RECON: missing 33:66805 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass206::getObjectRangeAsString */
/* RECON: missing 33:66815 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass530::isObjectActive */
/* RECON: missing 33:66818 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass424::executeObjectMethod */
/* RECON: missing 33:66831 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass390::~ConsoleClass390 */
/* RECON: missing 33:66892 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass548::getReturnValueAsString */
/* RECON: missing 33:66924 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass287::getObjectRangeAsString */
/* RECON: missing 33:66950 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass321::executeObjectMethod */
/* RECON: missing 33:67046 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass383::setArgFromString */
/* RECON: missing 33:67078 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass171::getObjectRangeAsString */
/* RECON: missing 33:67141 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass266::objectHasRange */
/* RECON: missing 33:67255 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::getObjectRangeAsString */
/* RECON: missing 33:67282 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass540::objectHasRange */
/* RECON: missing 33:67310 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::executeObjectMethod */
/* RECON: missing 33:67370 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass538::isObjectActive */
/* RECON: missing 33:67477 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass278::objectHasRange */
/* RECON: missing 33:67518 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass130::setArgFromString */
/* RECON: missing 33:67522 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass421::isObjectActive */
/* RECON: missing 33:67551 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::checkObjectRange */
/* RECON: missing 33:67657 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass536::objectHasRange */
/* RECON: missing 33:67744 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass493::checkObjectRange */
/* RECON: missing 33:67747 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass550::getObjectRange */
/* RECON: missing 33:67754 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::objectHasRange */
/* RECON: missing 33:67797 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass202::getReturnValueAsString */
/* RECON: missing 33:67904 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass269::isObjectActive */
/* RECON: missing 33:67918 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::checkObjectRange */
/* RECON: missing 33:67920 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass93::getObjectRange */
/* RECON: missing 33:67954 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::getObjectRange */
/* RECON: missing 33:67990 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass203::getReturnValueAsString */
/* RECON: missing 33:68039 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass102::getReturnValueAsString */
/* RECON: missing 33:68056 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass90::executeObjectMethod */
/* RECON: missing 33:68059 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass289::getObjectRangeAsString */
/* RECON: missing 33:68066 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass413::isObjectActive */
/* RECON: missing 33:68125 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass506::~ConsoleClass506 */
/* RECON: missing 33:68126 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass285::~ConsoleClass285 */
/* RECON: missing 33:68178 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass128::getObjectRange */
/* RECON: missing 33:68340 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass153::checkObjectRange */
/* RECON: missing 33:68341 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass503::checkObjectRange */
/* RECON: missing 33:68369 dice::hfe::world::_GLOBAL__N_Game_Objects_Fx_ModuleWorldObjTemplFx.cppxYqcab::ConsoleClass312::~ConsoleClass312 */
