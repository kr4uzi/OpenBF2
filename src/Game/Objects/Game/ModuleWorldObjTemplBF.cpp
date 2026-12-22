#line 1 "Game/Objects/Game/ModuleWorldObjTemplBF.cpp"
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
namespace io { void addConstantToAllConsoles(const std::string&, const std::string&); }
namespace world {
class IObjectTemplate;
IObjectTemplate* getActiveTemplate(unsigned int);
extern const unsigned int CID_AmbientEffectAreaTemplate;
extern const unsigned int CID_AmmoCompTemplate;
extern const unsigned int CID_AntennaObjectTemplate;
extern const unsigned int CID_AreaObjectTemplate;
extern const unsigned int CID_ControlPointTemplate;
extern const unsigned int CID_DefaultAnimationCompTemplate;
extern const unsigned int CID_DefaultCollisionCompTemplate;
extern const unsigned int CID_DefaultDetonationCompTemplate;
extern const unsigned int CID_DefaultFollowCompTemplate;
extern const unsigned int CID_DefaultPenetrateCompTemplate;
extern const unsigned int CID_DefaultSoundCompTemplate;
extern const unsigned int CID_DefaultZoomCompTemplate;
extern const unsigned int CID_DestroyableObjectTemplate;
extern const unsigned int CID_DestroyableWindowsBundleTemplate;
extern const unsigned int CID_DeviationCompTemplate;
extern const unsigned int CID_DropVehicleTemplate;
extern const unsigned int CID_ExplosivesFireCompTemplate;
extern const unsigned int CID_FireCompTemplate;
extern const unsigned int CID_FixedTargetCompTemplate;
extern const unsigned int CID_GenericFireArmTemplate;
extern const unsigned int CID_GenericProjectileTemplate;
extern const unsigned int CID_GrapplingHookRopeTemplate;
extern const unsigned int CID_ItemContainerTemplate;
extern const unsigned int CID_ItemTemplate;
extern const unsigned int CID_KitPartTemplate;
extern const unsigned int CID_KitTemplate;
extern const unsigned int CID_LPFireCompTemplate;
extern const unsigned int CID_LPTargetCompTemplate;
extern const unsigned int CID_MultiFireArmTargetCompTemplate;
extern const unsigned int CID_MultiFireCompTemplate;
extern const unsigned int CID_ObjectSpawnerTemplate;
extern const unsigned int CID_ObstacleTemplate;
extern const unsigned int CID_PlayerControlObjectTemplate;
extern const unsigned int CID_RemoteControlledObjectTemplate;
extern const unsigned int CID_ReplenishCollisionCompTemplate;
extern const unsigned int CID_ReplenishDetonationCompTemplate;
extern const unsigned int CID_ReplenishingAmmoCompTemplate;
extern const unsigned int CID_ResurrectCollisionCompTemplate;
extern const unsigned int CID_SeekClosestTargetCompTemplate;
extern const unsigned int CID_SimpleDeviationCompTemplate;
extern const unsigned int CID_SimpleTargetCompTemplate;
extern const unsigned int CID_SingleFireCompTemplate;
extern const unsigned int CID_SoldierBasedRecoilCompTemplate;
extern const unsigned int CID_SoldierDeviationCompTemplate;
extern const unsigned int CID_SoldierTemplate;
extern const unsigned int CID_StickyCollisionCompTemplate;
extern const unsigned int CID_SupplyDepotTemplate;
extern const unsigned int CID_SupplyObjectTemplate;
extern const unsigned int CID_TargetCompTemplate;
extern const unsigned int CID_TargetDeviationCompTemplate;
extern const unsigned int CID_TargetObjectTemplate;
extern const unsigned int CID_ThrownFireCompTemplate;
extern const unsigned int CID_ToggleCameraCompTemplate;
extern const unsigned int CID_TriggerTemplate;
extern const unsigned int CID_TriggerableTargetTemplate;
extern const unsigned int CID_TriggerableTemplate;
extern const unsigned int CID_TurnableRemoteControlledObjectTemplate;
extern const unsigned int CID_WeaponBasedRecoilCompTemplate;
extern const unsigned int CID_ZiplineRopeTemplate;
extern const unsigned int CID_ZiplineTemplate;
extern const unsigned int CID_ZoomCompTemplate;
extern const unsigned int IID_IProjectileCollisionCompTemplate;
extern const unsigned int IID_IProjectileDetonationCompTemplate;
extern const unsigned int IID_IProjectileFollowCompTemplate;
extern const unsigned int IID_IProjectilePenetrateCompTemplate;
extern const unsigned int IID_IProjectileSeekCompTemplate;
extern const unsigned int IID_IWeaponAmmoCompTemplate;
extern const unsigned int IID_IWeaponAnimationCompTemplate;
extern const unsigned int IID_IWeaponDeviationCompTemplate;
extern const unsigned int IID_IWeaponFireCompTemplate;
extern const unsigned int IID_IWeaponRecoilCompTemplate;
extern const unsigned int IID_IWeaponSoundCompTemplate;
extern const unsigned int IID_IWeaponTargetCompTemplate;
extern const unsigned int IID_IWeaponZoomCompTemplate;
void* getActiveTemplateComponent(unsigned int, unsigned int);
class AmbientEffectAreaTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[384];
    float m_radius;
    int m_triggerId;
    bool m_playAtEventPosition;
    unsigned char m_unresolved393[3];
    int m_numNetworkedEffects;
    unsigned char m_unresolved400[4];
    bool m_projectOnHeightmap;
    bool m_attachToEventObject;
};
class AmmoCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[8];
    int m_ammoType;
    unsigned char m_unresolved12[28];
    bool m_autoReload;
    bool m_instantReloadOnEnable;
    unsigned char m_unresolved42[10];
    int m_nrOfMags;
    int m_magSize;
    int m_reloadAmount;
    bool m_toggleWhenNoAmmo;
    bool m_reloadWithoutPlayer;
};
class AntennaObjectTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[372];
    float stiffness;
    float damping;
    float accelerationFactor;
    float speedFactor;
};
class ControlPointTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[476];
    int m_supplyValueNeeded[2];
    int m_supplyValue[2];
};
class DefaultCollisionCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[12];
    bool m_hasCollisionEffect;
};
class DefaultDetonationCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[28];
    bool m_playMaterialEffectAtSurface;
    unsigned char m_unresolved29[3];
    int m_explosionMaterial;
    float m_explosionForce;
    float m_explosionYMod;
    float m_explosionRadius;
    float m_explosionInnerConeRadius;
    float m_flashbangRadiusWithNightVision;
    float m_explosionSoldierLineOfSight;
    float m_explosionSoldierLineOfSightTimer;
    float m_explosionSoldierLineOfSightHealRate;
    float m_explosionLineOfSightMinimumDamage;
    unsigned char m_unresolved72[4];
    float m_explosionDamage;
    float m_maxDepthForExplosion;
    float m_triggerRadius;
    float m_detonateDistanceToTarget;
    float m_minDetonationSpeed;
    unsigned char m_unresolved96[6];
    bool m_useMMOnEndEffect;
    unsigned char m_unresolved103[1];
    float m_triggerVictimMinSpeed;
    unsigned char m_unresolved108[4];
    bool m_detonateOnWaterCollision;
    bool m_useCollisionNormal;
    unsigned char m_unresolved114[18];
    float m_triggerTime;
    float m_flashbang[21];
    bool m_allowFriendlyFireDetonation;
    unsigned char m_unresolved221[3];
    float m_timeUntilCanDetonate;
};
class DefaultFollowCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[12];
    float m_maxYaw;
    float m_maxPitch;
    float m_changeYaw;
    float m_changePitch;
    float m_minDist;
};
class DefaultSoundCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[12];
    bool m_noisy;
    unsigned char m_unresolved13[3];
    int m_maxSoundsPerBurst;
};
class DefaultZoomCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[40];
    int m_zoomLod;
    unsigned char m_unresolved44[12];
    float m_mouseSpeedMod;
    bool m_disableMuzzleWhenZoomed;
};
class DestroyableObjectTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[384];
    float respawnDelay;
    int nrOfRespawns;
    bool usedByAi;
    bool initiallyWalkable;
};
class DestroyableWindowsBundleTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[384];
    float respawnDelay;
    bool clientHitDetection;
};
class DeviationCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[20];
    float m_minDev;
    float m_subProjectileDev;
};
class GenericFireArmTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[432];
    float m_heatAddWhenFire;
    float m_coolDownPerSec;
    unsigned char m_unresolved440[4];
    bool m_inheritHeatFromPrimary;
    unsigned char m_unresolved445[11];
    float m_velocity;
    int m_weaponType;
    unsigned char m_unresolved464[24];
    float m_keepProjectiles;
    bool m_isSelectable;
    unsigned char m_unresolved493[1];
    bool m_isGasMask;
    bool m_isNightVision;
    float m_deployAnimationTime;
    unsigned char m_unresolved500[4];
    int m_canFireGuiIndex;
    int m_cannotFireGuiIndex;
    float m_cannotFireTimer;
    float m_crosshairFireTime;
};
class GenericProjectileTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[412];
    float m_maxTracerScaler;
    float m_minTracerScaler;
    float m_tracerScaler;
    float m_tracerSizeModifier;
    float m_timeToRemoveTK;
    unsigned char m_unresolved432[24];
    float m_tracerConvergeDistance;
    unsigned char m_unresolved460[8];
    float m_field1D4;
    unsigned char m_unresolved472[4];
    float m_projectileDamage;
    unsigned char m_unresolved480[4];
    float m_distToStartLoseDamage;
    float m_distToMinDamage;
    unsigned char m_unresolved492[48];
    float m_detonateAfterProjectileStoppedMinSpeed;
};
class GrapplingHookRopeTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[372];
    float m_maxRopeLength;
    int m_numberOfLinks;
    unsigned char m_unresolved380[4];
    float m_throwStrength;
    float m_upThrowBoost;
    float m_degradeThrowStrength;
    float m_throwStrength2;
    float m_upThrowBoost2;
    float m_degradeThrowStrength2;
    float m_dropStrength;
    float m_upDropBoost;
    float m_degradeDropStrength;
    float m_linkAttachMovement;
    float m_linkAttachTime;
    float m_dismountCheckOffset;
    float m_minYNormal;
    float m_attachClimberRadius;
    float m_climbingSpeed;
    float m_elasticity;
    float m_airFriction;
    float m_climbableAngle;
    float m_dismountAngle;
    float m_climbersAttachForce;
    float m_awakeTime;
};
class ItemContainerTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[400];
    int m_unlockLevel;
};
class KitTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[412];
    float m_timeToLiveAfterDeath;
    unsigned char m_unresolved416[4];
    int m_kitTeam;
    unsigned char m_unresolved424[4];
    int m_defaultWeaponIndex;
    int m_dropGeom;
    unsigned char m_unresolved436[4];
    float m_sprintStaminaDissipationFactor;
    unsigned char m_unresolved444[20];
    int m_abilityInVehicleMaterial;
    float m_abilityInVehicleStrength;
    float m_abilityInVehicleRadius;
};
class LPTargetCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[80];
    bool m_disableFireWhenActiveMissile;
    bool m_disableGuidanceOnReload;
};
class MultiFireArmTargetCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[64];
    float m_lockAngle;
};
class ObjectSpawnerTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[444];
    int m_controlPointId;
};
class PlayerControlObjectTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[520];
    float m_damageForBeingOutSideWorld;
    bool m_dontClearTeamOnExit;
    bool m_destroyOnExit;
    bool m_dontAllowExit;
    bool m_hasRestrictedExit;
    unsigned char m_unresolved528[12];
    float m_regWhenMinInput;
    unsigned char m_unresolved544[48];
    float m_maxVertRegAngle;
    float m_noVertRegAngle;
    unsigned char m_unresolved600[96];
    bool m_toggleWeapon;
    unsigned char m_unresolved697[3];
    unsigned int m_cockpitLod;
    unsigned int m_cockpitSubGeom;
    unsigned char m_unresolved708[16];
    float m_shakeFactor;
    unsigned char m_unresolved728[16];
    bool m_allowDucking;
    bool m_disableInputWhileDucking;
    unsigned char m_unresolved746[18];
    int m_crewKitIndex;
    unsigned char m_unresolved768[3];
    bool m_isOpenVehicle;
    float m_boundingRadiusModifierWhenOccupied;
};
class RemoteControlledObjectTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[388];
    float minTimeBetweenActivation;
    unsigned char m_unresolved392[4];
    float uavVehicleSpeed;
    float uavVehicleRadius;
    float uavVehicleFlightHeight;
    float uavVehicleSampleResolution;
};
class ReplenishCollisionCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[12];
    bool m_hasCollisionEffect;
    unsigned char m_unresolved13[3];
    float m_replenishingStrength;
};
class ResurrectCollisionCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[12];
    bool m_hasCollisionEffect;
    unsigned char m_unresolved13[3];
    float m_resurrectDamage;
    float m_restoreHP;
};
class SimpleTargetCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[64];
    bool m_useDynamicVelocity;
    unsigned char m_unresolved65[3];
    float m_minVelocity;
    float m_maxVelocity;
    float m_velocityModifier;
};
class SingleFireCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[132];
    bool m_busyUntilButtonRelease;
    bool m_onlyFireWhenProne;
    unsigned char m_unresolved134[2];
    int m_hideLod;
    int m_dropLod;
};
class SoldierBasedRecoilCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[52];
    bool m_hasRecoilForce;
    unsigned char m_unresolved53[3];
    float m_zoomModifier;
};
class SoldierDeviationCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[32];
    float m_turnDevAddPitch;
    float m_turnDevAddYaw;
    float m_turnDevSub;
    float m_turnDevMax;
    float m_speedDevAddForward;
    float m_speedDevAddStrafe;
    float m_speedDevSub;
    float m_speedDevMax;
    float m_miscDevAddJump;
    float m_miscDevSub;
    float m_miscDevMax;
    float m_devModStand;
    float m_devModCrouch;
    float m_devModLie;
    float m_devModZoom;
};
class SoldierTemplate
{
public:
    static bool m_drawCollision;
    static bool m_drawSkeleton;
    static int m_debugCharacterMode;
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[480];
    float m_sprintRecoverTime;
    float m_sprintDissipationTime;
    unsigned char m_unresolved488[4];
    float m_sprintLossAtJump;
    float m_gasMaskSprintFactor;
    unsigned char m_unresolved500[132];
    float m_ragdollLandedDelay;
};
class StickyCollisionCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[12];
    bool m_hasCollisionEffect;
    unsigned char m_unresolved13[7];
    bool m_stickToTerrain;
    bool m_stickToStaticObjects;
    bool m_stickToVehicles;
};
class SupplyObjectTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[380];
    float radius;
    int team;
    bool workOnVehicles;
    bool workOnSoldiers;
    unsigned char m_unresolved390[2];
    float damageSpeed;
    float healSpeed;
    float refillAmmoSpeed;
    float restoreSpeed;
    float healStorageSize;
    float ammoStorageSize;
    float sharedStorageSize;
    bool visibleOn3dMap;
    unsigned char m_unresolved421[7];
    bool destroyWhenEmptyStorage;
    unsigned char m_unresolved429[15];
    bool teamFromClosestCP;
};
class TargetCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[48];
    float m_maxDistance;
    bool m_setTargetAtMaxDistance;
};
class TargetDeviationCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[32];
    float m_radius;
};
class TargetObjectTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[392];
    bool disableWhenWreck;
    bool disableWhenEmptyVehicle;
    unsigned char m_unresolved394[2];
    float disableWhenEmptyVehicleDelay;
};
class ThrownFireCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[152];
    float m_randomRotationSpeed;
};
class ToggleCameraCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[28];
    int m_startCameraId;
    unsigned char m_unresolved32[4];
    bool m_useProjectileCamera;
    bool m_allowUntoggledFire;
};
class TriggerTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[384];
    int m_events;
    float m_radius;
    int m_triggerId;
    unsigned char m_unresolved396[4];
    float m_averageTimeBetweenTests;
    float m_minimumTimeBetweenTriggering;
    bool m_triggerForEachActivatingPlayer;
};
class TurnableRemoteControlledObjectTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[416];
    float turnVelocity;
};
class WeaponBasedRecoilCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[12];
    float m_recoilForce;
    unsigned char m_unresolved16[8];
    float m_recoilSize;
    unsigned char m_unresolved28[8];
    float m_cameraRecoilSpeed;
    float m_cameraRecoilSize;
};
class ZiplineTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[368];
    float m_entryRadius;
    float m_collisionStartRadius;
};
class ZoomCompTemplate
{
public:
    // unresolved layout: only the named fields have matching read and write offsets.
    unsigned char m_unresolved0[12];
    bool m_onlyZoomWhenProne;
};

void addConstantHelper(const std::string& name, unsigned int value)
{
    std::ostringstream text;
    text << value;
    io::addConstantToAllConsoles(name, text.str());
}
namespace {
static std::list<ConsoleObject*> objTemplBFList;
static SetConsoleClassDefaults ObjectfullAccessSetConsoleClassDefaults("Object", 2, 0);
class ConsoleClass237 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass237()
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
        objTemplBFList.push_back(this);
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
static ConsoleClass237 consoleObject237;
static SetConsoleClassDefaults RendererfullAccessSetConsoleClassDefaults("Renderer", 2, 0);
class ConsoleClass257 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass257()
    {
        m_type = 1;
        m_objectName = mDefaultStaticObjectName;
        m_functionName = "soldier.debugDrawSkeletons";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = false;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return true; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = SoldierTemplate::m_drawSkeleton;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            SoldierTemplate::m_drawSkeleton = argument;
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
static ConsoleClass257 consoleObject257;
class ConsoleClass258 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass258()
    {
        m_type = 1;
        m_objectName = mDefaultStaticObjectName;
        m_functionName = "soldier.debugDrawCollision";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = false;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return true; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = SoldierTemplate::m_drawCollision;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            SoldierTemplate::m_drawCollision = argument;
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
static ConsoleClass258 consoleObject258;
class ConsoleClass259 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass259()
    {
        m_type = 1;
        m_objectName = mDefaultStaticObjectName;
        m_functionName = "soldier.debugCharacterMode";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = false;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return true; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = SoldierTemplate::m_debugCharacterMode;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            SoldierTemplate::m_debugCharacterMode = argument;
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
static ConsoleClass259 consoleObject259;
static SetConsoleClassDefaults ObjectTemplatefullAccessSetConsoleClassDefaults("ObjectTemplate", 2, 0);
class ConsoleClass272 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass272()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "inventorySize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SoldierTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass272 consoleObject272;
class ConsoleClass275 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass275()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "manDownCameraOffsetInDof";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SoldierTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass275 consoleObject275;
class ConsoleClass276 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass276()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "manDownCameraOffsetInUp";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SoldierTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass276 consoleObject276;
class ConsoleClass277 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass277()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintRecoverTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SoldierTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_sprintRecoverTime;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_sprintRecoverTime = argument;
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
static ConsoleClass277 consoleObject277;
class ConsoleClass278 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass278()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintDissipationTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SoldierTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_sprintDissipationTime;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_sprintDissipationTime = argument;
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
static ConsoleClass278 consoleObject278;
class ConsoleClass280 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass280()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintLossAtJump";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SoldierTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_sprintLossAtJump;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_sprintLossAtJump = argument;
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
static ConsoleClass280 consoleObject280;
class ConsoleClass281 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass281()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "gasMaskSprintFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SoldierTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_gasMaskSprintFactor;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_gasMaskSprintFactor = argument;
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
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ragdollLandedDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SoldierTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_ragdollLandedDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SoldierTemplate*>(getActiveTemplate(CID_SoldierTemplate))->m_ragdollLandedDelay = argument;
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
class ConsoleClass300 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass300()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "antenna.stiffness";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AntennaObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AntennaObjectTemplate*>(getActiveTemplate(CID_AntennaObjectTemplate))->stiffness;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AntennaObjectTemplate*>(getActiveTemplate(CID_AntennaObjectTemplate))->stiffness = argument;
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
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "antenna.damping";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AntennaObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AntennaObjectTemplate*>(getActiveTemplate(CID_AntennaObjectTemplate))->damping;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AntennaObjectTemplate*>(getActiveTemplate(CID_AntennaObjectTemplate))->damping = argument;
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
class ConsoleClass302 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass302()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "antenna.accelerationFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AntennaObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AntennaObjectTemplate*>(getActiveTemplate(CID_AntennaObjectTemplate))->accelerationFactor;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AntennaObjectTemplate*>(getActiveTemplate(CID_AntennaObjectTemplate))->accelerationFactor = argument;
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
static ConsoleClass302 consoleObject302;
class ConsoleClass303 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass303()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "antenna.speedFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AntennaObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AntennaObjectTemplate*>(getActiveTemplate(CID_AntennaObjectTemplate))->speedFactor;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AntennaObjectTemplate*>(getActiveTemplate(CID_AntennaObjectTemplate))->speedFactor = argument;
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
class ConsoleClass308 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass308()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "itemType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ItemTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass308 consoleObject308;
class ConsoleClass309 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass309()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "yawSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ItemTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass309 consoleObject309;
class ConsoleClass310 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass310()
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ItemTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass310 consoleObject310;
class ConsoleClass311 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass311()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "teamChange";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ItemTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
class ConsoleClass314 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass314()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "unlockLevel";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ItemContainerTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ItemContainerTemplate*>(getActiveTemplate(CID_ItemContainerTemplate))->m_unlockLevel;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ItemContainerTemplate*>(getActiveTemplate(CID_ItemContainerTemplate))->m_unlockLevel = argument;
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
static ConsoleClass314 consoleObject314;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCFireArmSetConsoleClassDefaults("ObjectTemplate", 2, 16);
class ConsoleClass325 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass325()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "keepProjectiles";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_keepProjectiles;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_keepProjectiles = argument;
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
static ConsoleClass325 consoleObject325;
class ConsoleClass326 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass326()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "velocity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_velocity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_velocity = argument;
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
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "weaponType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_weaponType;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_weaponType = argument;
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
static ConsoleClass327 consoleObject327;
class ConsoleClass329 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass329()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "itemIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass329 consoleObject329;
class ConsoleClass330 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass330()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "itemType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass330 consoleObject330;
class ConsoleClass331 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass331()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "heatAddWhenFire";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_heatAddWhenFire;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_heatAddWhenFire = argument;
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
static ConsoleClass331 consoleObject331;
class ConsoleClass332 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass332()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "coolDownPerSec";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_coolDownPerSec;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_coolDownPerSec = argument;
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
static ConsoleClass332 consoleObject332;
class ConsoleClass333 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass333()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "overheatPenalty";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass333 consoleObject333;
class ConsoleClass334 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass334()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "inheritHeatFromPrimary";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_inheritHeatFromPrimary;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_inheritHeatFromPrimary = argument;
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
static ConsoleClass334 consoleObject334;
class ConsoleClass335 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass335()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hideFirstPerson";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass335 consoleObject335;
class ConsoleClass336 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass336()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "delayToUse";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass336 consoleObject336;
class ConsoleClass337 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass337()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isSelectable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_isSelectable;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_isSelectable = argument;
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
static ConsoleClass337 consoleObject337;
class ConsoleClass338 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass338()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "forceSustainedFire";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass338 consoleObject338;
class ConsoleClass340 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass340()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isGasMask";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_isGasMask;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_isGasMask = argument;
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
static ConsoleClass340 consoleObject340;
class ConsoleClass341 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass341()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isNightVision";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_isNightVision;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_isNightVision = argument;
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
static ConsoleClass341 consoleObject341;
class ConsoleClass342 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass342()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deployAnimationTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_deployAnimationTime;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_deployAnimationTime = argument;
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
static ConsoleClass342 consoleObject342;
class ConsoleClass343 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass343()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "canFireGuiIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_canFireGuiIndex;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_canFireGuiIndex = argument;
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
static ConsoleClass343 consoleObject343;
class ConsoleClass344 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass344()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cannotFireGuiIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_cannotFireGuiIndex;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_cannotFireGuiIndex = argument;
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
static ConsoleClass344 consoleObject344;
class ConsoleClass345 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass345()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cannotFireTimer";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_cannotFireTimer;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_cannotFireTimer = argument;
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
static ConsoleClass345 consoleObject345;
class ConsoleClass346 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass346()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "crosshairFireTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericFireArmTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_crosshairFireTime;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericFireArmTemplate*>(getActiveTemplate(CID_GenericFireArmTemplate))->m_crosshairFireTime = argument;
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
static ConsoleClass346 consoleObject346;
class ConsoleClass353 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass353()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.roundsPerMinute";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_FireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass353 consoleObject353;
class ConsoleClass355 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass355()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.fireLaunchDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_FireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
class ConsoleClass359 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass359()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.batchSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_FireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass359 consoleObject359;
class ConsoleClass360 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass360()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.burstSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_FireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass360 consoleObject360;
class ConsoleClass363 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass363()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.fireInCameraDof";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_FireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass363 consoleObject363;
class ConsoleClass364 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass364()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.fireInCameraDofLocked";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_FireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass364 consoleObject364;
class ConsoleClass365 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass365()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.maxProjectilesInWorld";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_FireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass365 consoleObject365;
class ConsoleClass369 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass369()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.hideWeaponAfterFiringDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass369 consoleObject369;
class ConsoleClass370 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass370()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.dropWeaponAfterFiringDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass370 consoleObject370;
class ConsoleClass371 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass371()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.showWeaponAfterReloadDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.dropWeaponAfterReloadDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.hideWeaponAfterReloadDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
class ConsoleClass374 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass374()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.dropLod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SingleFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate))->m_dropLod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SingleFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate))->m_dropLod = argument;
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
static ConsoleClass374 consoleObject374;
class ConsoleClass375 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass375()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.hideLod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SingleFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate))->m_hideLod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SingleFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate))->m_hideLod = argument;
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
static ConsoleClass375 consoleObject375;
class ConsoleClass376 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass376()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.busyUntilButtonRelease";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SingleFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate))->m_busyUntilButtonRelease;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SingleFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate))->m_busyUntilButtonRelease = argument;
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
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.onlyFireWhenProne";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SingleFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate))->m_onlyFireWhenProne;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SingleFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_SingleFireCompTemplate))->m_onlyFireWhenProne = argument;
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
class ConsoleClass383 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass383()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.useDummyProjectiles";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_MultiFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass383 consoleObject383;
class ConsoleClass386 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass386()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.radioMessageDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_LPFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass386 consoleObject386;
class ConsoleClass391 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass391()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.fireLaunchDelaySoft";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ThrownFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass391 consoleObject391;
class ConsoleClass392 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass392()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.timeToReachMaxStrengthSlow";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ThrownFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass392 consoleObject392;
class ConsoleClass393 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass393()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.pullbackTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ThrownFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.showWeaponAfterReloadDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ThrownFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
class ConsoleClass396 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass396()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.randomRotationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ThrownFireCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ThrownFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ThrownFireCompTemplate))->m_randomRotationSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ThrownFireCompTemplate*>(getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ThrownFireCompTemplate))->m_randomRotationSpeed = argument;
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
class ConsoleClass399 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass399()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.toggleWeaponTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ExplosivesFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass399 consoleObject399;
class ConsoleClass400 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass400()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.triggerChargesTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ExplosivesFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
class ConsoleClass402 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass402()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "fire.showWeaponAfterReloadDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponFireCompTemplate, CID_ExplosivesFireCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass402 consoleObject402;
class ConsoleClass407 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass407()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.autoReload";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_autoReload;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_autoReload = argument;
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
static ConsoleClass407 consoleObject407;
class ConsoleClass408 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass408()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.instantReloadOnEnable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_instantReloadOnEnable;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_instantReloadOnEnable = argument;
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
static ConsoleClass408 consoleObject408;
class ConsoleClass409 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass409()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.ammoType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_ammoType;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_ammoType = argument;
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
static ConsoleClass409 consoleObject409;
class ConsoleClass410 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass410()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.magSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_magSize;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_magSize = argument;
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
static ConsoleClass410 consoleObject410;
class ConsoleClass411 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass411()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.nrOfMags";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_nrOfMags;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_nrOfMags = argument;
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
static ConsoleClass411 consoleObject411;
class ConsoleClass412 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass412()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.reloadAmount";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_reloadAmount;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_reloadAmount = argument;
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
static ConsoleClass412 consoleObject412;
class ConsoleClass413 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass413()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.reloadTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass413 consoleObject413;
class ConsoleClass414 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass414()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.firstShotExtraTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
class ConsoleClass415 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass415()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.lastShotExtraTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass415 consoleObject415;
class ConsoleClass416 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass416()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.changeMagAt";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
class ConsoleClass418 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass418()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.minimumTimeUntilReload";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass418 consoleObject418;
class ConsoleClass419 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass419()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.toggleWhenNoAmmo";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_toggleWhenNoAmmo;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_toggleWhenNoAmmo = argument;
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
static ConsoleClass419 consoleObject419;
class ConsoleClass420 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass420()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.reloadWithoutPlayer";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_reloadWithoutPlayer;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<AmmoCompTemplate*>(getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_AmmoCompTemplate))->m_reloadWithoutPlayer = argument;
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
static ConsoleClass420 consoleObject420;
class ConsoleClass425 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass425()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.abilityDrain";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_ReplenishingAmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass425 consoleObject425;
class ConsoleClass426 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass426()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.abilityCost";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_ReplenishingAmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.abilityMaterial";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_ReplenishingAmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass427 consoleObject427;
class ConsoleClass428 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass428()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.abilityRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_ReplenishingAmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass428 consoleObject428;
class ConsoleClass429 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass429()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.abilityStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_ReplenishingAmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass429 consoleObject429;
class ConsoleClass431 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass431()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammo.onlyActiveWhileFiring";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAmmoCompTemplate, CID_ReplenishingAmmoCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass431 consoleObject431;
class ConsoleClass437 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass437()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.minDev";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_DeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_DeviationCompTemplate))->m_minDev;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_DeviationCompTemplate))->m_minDev = argument;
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
static ConsoleClass437 consoleObject437;
class ConsoleClass438 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass438()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.subProjectileDev";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_DeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_DeviationCompTemplate))->m_subProjectileDev;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_DeviationCompTemplate))->m_subProjectileDev = argument;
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
static ConsoleClass438 consoleObject438;
class ConsoleClass441 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass441()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.fireDevMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SimpleDeviationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass441 consoleObject441;
class ConsoleClass442 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass442()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.fireDevAdd";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SimpleDeviationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass442 consoleObject442;
class ConsoleClass443 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass443()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.fireDevSub";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SimpleDeviationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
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
class ConsoleClass446 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass446()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.radius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_TargetDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<TargetDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_TargetDeviationCompTemplate))->m_radius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<TargetDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_TargetDeviationCompTemplate))->m_radius = argument;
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
static ConsoleClass446 consoleObject446;
class ConsoleClass452 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass452()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.turnDevAddPitch";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_turnDevAddPitch;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_turnDevAddPitch = argument;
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
static ConsoleClass452 consoleObject452;
class ConsoleClass453 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass453()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.turnDevAddYaw";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_turnDevAddYaw;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_turnDevAddYaw = argument;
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
static ConsoleClass453 consoleObject453;
class ConsoleClass454 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass454()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.turnDevSub";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_turnDevSub;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_turnDevSub = argument;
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
static ConsoleClass454 consoleObject454;
class ConsoleClass455 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass455()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.turnDevMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_turnDevMax;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_turnDevMax = argument;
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
static ConsoleClass455 consoleObject455;
class ConsoleClass456 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass456()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.speedDevAddForward";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_speedDevAddForward;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_speedDevAddForward = argument;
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
static ConsoleClass456 consoleObject456;
class ConsoleClass457 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass457()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.speedDevAddStrafe";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_speedDevAddStrafe;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_speedDevAddStrafe = argument;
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
static ConsoleClass457 consoleObject457;
class ConsoleClass458 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass458()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.speedDevSub";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_speedDevSub;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_speedDevSub = argument;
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
static ConsoleClass458 consoleObject458;
class ConsoleClass459 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass459()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.speedDevMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_speedDevMax;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_speedDevMax = argument;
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
static ConsoleClass459 consoleObject459;
class ConsoleClass460 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass460()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.miscDevAddJump";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_miscDevAddJump;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_miscDevAddJump = argument;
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
static ConsoleClass460 consoleObject460;
class ConsoleClass461 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass461()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.miscDevSub";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_miscDevSub;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_miscDevSub = argument;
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
static ConsoleClass461 consoleObject461;
class ConsoleClass462 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass462()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.miscDevMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_miscDevMax;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_miscDevMax = argument;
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
static ConsoleClass462 consoleObject462;
class ConsoleClass463 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass463()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.devModStand";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_devModStand;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_devModStand = argument;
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
static ConsoleClass463 consoleObject463;
class ConsoleClass464 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass464()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.devModCrouch";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_devModCrouch;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_devModCrouch = argument;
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
static ConsoleClass464 consoleObject464;
class ConsoleClass465 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass465()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.devModLie";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_devModLie;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_devModLie = argument;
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
static ConsoleClass465 consoleObject465;
class ConsoleClass466 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass466()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.devModZoom";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_devModZoom;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierDeviationCompTemplate*>(getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate))->m_devModZoom = argument;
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
static ConsoleClass466 consoleObject466;
class ConsoleClass467 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass467()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.fireDevAdd";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass467 consoleObject467;
class ConsoleClass468 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass468()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.fireDevSub";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass468 consoleObject468;
class ConsoleClass469 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass469()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "deviation.fireDevMax";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponDeviationCompTemplate, CID_SoldierDeviationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass469 consoleObject469;
class ConsoleClass475 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass475()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.onlyZoomWhenProne";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ZoomCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ZoomCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ZoomCompTemplate))->m_onlyZoomWhenProne;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ZoomCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ZoomCompTemplate))->m_onlyZoomWhenProne = argument;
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
static ConsoleClass475 consoleObject475;
class ConsoleClass479 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass479()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.zoomDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass479 consoleObject479;
class ConsoleClass480 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass480()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.zoomLod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultZoomCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate))->m_zoomLod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultZoomCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate))->m_zoomLod = argument;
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
static ConsoleClass480 consoleObject480;
class ConsoleClass481 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass481()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.changeFovDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass481 consoleObject481;
class ConsoleClass482 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass482()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.zoomOutAfterFire";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass482 consoleObject482;
class ConsoleClass483 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass483()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.mouseSpeedMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultZoomCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate))->m_mouseSpeedMod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultZoomCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate))->m_mouseSpeedMod = argument;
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
static ConsoleClass483 consoleObject483;
class ConsoleClass484 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass484()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.disableMuzzleWhenZoomed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultZoomCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate))->m_disableMuzzleWhenZoomed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultZoomCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_DefaultZoomCompTemplate))->m_disableMuzzleWhenZoomed = argument;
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
static ConsoleClass484 consoleObject484;
class ConsoleClass487 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass487()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.changeCameraId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass487 consoleObject487;
class ConsoleClass489 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass489()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.startCameraId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ToggleCameraCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate))->m_startCameraId;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ToggleCameraCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate))->m_startCameraId = argument;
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
static ConsoleClass489 consoleObject489;
class ConsoleClass491 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass491()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.useProjectileCamera";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ToggleCameraCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate))->m_useProjectileCamera;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ToggleCameraCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate))->m_useProjectileCamera = argument;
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
static ConsoleClass491 consoleObject491;
class ConsoleClass492 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass492()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "zoom.allowUntoggledFire";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ToggleCameraCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate))->m_allowUntoggledFire;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ToggleCameraCompTemplate*>(getActiveTemplateComponent(IID_IWeaponZoomCompTemplate, CID_ToggleCameraCompTemplate))->m_allowUntoggledFire = argument;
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
static ConsoleClass492 consoleObject492;
class ConsoleClass499 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass499()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.hasRecoilForce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate))->m_hasRecoilForce;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate))->m_hasRecoilForce = argument;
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
static ConsoleClass499 consoleObject499;
class ConsoleClass500 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass500()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.goBackOnRecoil";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass500 consoleObject500;
class ConsoleClass503 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass503()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.zoomModifier";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SoldierBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate))->m_zoomModifier;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SoldierBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate))->m_zoomModifier = argument;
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
static ConsoleClass503 consoleObject503;
class ConsoleClass504 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass504()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.recoilGraphFrameCount";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass504 consoleObject504;
class ConsoleClass506 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass506()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.recoilGraphTotalMovement";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_SoldierBasedRecoilCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass506 consoleObject506;
class ConsoleClass509 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass509()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.recoilSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<WeaponBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate))->m_recoilSize;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<WeaponBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate))->m_recoilSize = argument;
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
static ConsoleClass509 consoleObject509;
class ConsoleClass510 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass510()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.recoilSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass510 consoleObject510;
class ConsoleClass511 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass511()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.recoilSpeedGB";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass511 consoleObject511;
class ConsoleClass512 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass512()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.recoilForce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<WeaponBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate))->m_recoilForce;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<WeaponBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate))->m_recoilForce = argument;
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
static ConsoleClass512 consoleObject512;
class ConsoleClass513 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass513()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.cameraRecoilSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<WeaponBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate))->m_cameraRecoilSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<WeaponBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate))->m_cameraRecoilSpeed = argument;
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
static ConsoleClass513 consoleObject513;
class ConsoleClass514 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass514()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "recoil.cameraRecoilSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<WeaponBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate))->m_cameraRecoilSize;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<WeaponBasedRecoilCompTemplate*>(getActiveTemplateComponent(IID_IWeaponRecoilCompTemplate, CID_WeaponBasedRecoilCompTemplate))->m_cameraRecoilSize = argument;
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
static ConsoleClass514 consoleObject514;
class ConsoleClass517 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass517()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animation.animateOnZoom";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAnimationCompTemplate, CID_DefaultAnimationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass517 consoleObject517;
class ConsoleClass518 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass518()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animation.useShiftAnimation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAnimationCompTemplate, CID_DefaultAnimationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass518 consoleObject518;
class ConsoleClass519 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass519()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animation.shiftDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAnimationCompTemplate, CID_DefaultAnimationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass519 consoleObject519;
class ConsoleClass520 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass520()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "animation.loopingFire";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponAnimationCompTemplate, CID_DefaultAnimationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass520 consoleObject520;
class ConsoleClass527 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass527()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.maxDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<TargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate))->m_maxDistance;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<TargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate))->m_maxDistance = argument;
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
static ConsoleClass527 consoleObject527;
class ConsoleClass528 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass528()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.setTargetAtMaxDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<TargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate))->m_setTargetAtMaxDistance;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<TargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate))->m_setTargetAtMaxDistance = argument;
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
static ConsoleClass528 consoleObject528;
class ConsoleClass530 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass530()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.connectionEffectOnlyWhenZoomed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass530 consoleObject530;
class ConsoleClass531 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass531()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.useCameraDirectionToTarget";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass531 consoleObject531;
class ConsoleClass532 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass532()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.sendVehicleLockWarning";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_TargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass532 consoleObject532;
class ConsoleClass535 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass535()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.lockDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_MultiFireArmTargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass535 consoleObject535;
class ConsoleClass536 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass536()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.loseLockDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_MultiFireArmTargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass536 consoleObject536;
class ConsoleClass537 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass537()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.lockAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_MultiFireArmTargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<MultiFireArmTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_MultiFireArmTargetCompTemplate))->m_lockAngle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<MultiFireArmTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_MultiFireArmTargetCompTemplate))->m_lockAngle = argument;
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
static ConsoleClass537 consoleObject537;
class ConsoleClass541 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass541()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.updateInterval";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_LPTargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass541 consoleObject541;
class ConsoleClass542 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass542()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.disableFireWhenActiveMissile";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_LPTargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<LPTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_LPTargetCompTemplate))->m_disableFireWhenActiveMissile;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<LPTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_LPTargetCompTemplate))->m_disableFireWhenActiveMissile = argument;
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
static ConsoleClass542 consoleObject542;
class ConsoleClass543 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass543()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.disableGuidanceOnReload";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_LPTargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<LPTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_LPTargetCompTemplate))->m_disableGuidanceOnReload;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<LPTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_LPTargetCompTemplate))->m_disableGuidanceOnReload = argument;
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
static ConsoleClass543 consoleObject543;
class ConsoleClass546 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass546()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.useDynamicVelocity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SimpleTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate))->m_useDynamicVelocity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SimpleTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate))->m_useDynamicVelocity = argument;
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
static ConsoleClass546 consoleObject546;
class ConsoleClass547 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass547()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.minVelocity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SimpleTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate))->m_minVelocity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SimpleTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate))->m_minVelocity = argument;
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
static ConsoleClass547 consoleObject547;
class ConsoleClass548 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass548()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.maxVelocity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SimpleTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate))->m_maxVelocity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SimpleTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate))->m_maxVelocity = argument;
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
static ConsoleClass548 consoleObject548;
class ConsoleClass549 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass549()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "target.velocityModifier";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<SimpleTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate))->m_velocityModifier;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<SimpleTargetCompTemplate*>(getActiveTemplateComponent(IID_IWeaponTargetCompTemplate, CID_SimpleTargetCompTemplate))->m_velocityModifier = argument;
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
static ConsoleClass549 consoleObject549;
class ConsoleClass555 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass555()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sound.noisy";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponSoundCompTemplate, CID_DefaultSoundCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultSoundCompTemplate*>(getActiveTemplateComponent(IID_IWeaponSoundCompTemplate, CID_DefaultSoundCompTemplate))->m_noisy;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultSoundCompTemplate*>(getActiveTemplateComponent(IID_IWeaponSoundCompTemplate, CID_DefaultSoundCompTemplate))->m_noisy = argument;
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
static ConsoleClass555 consoleObject555;
class ConsoleClass556 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass556()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sound.maxSoundsPerBurst";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IWeaponSoundCompTemplate, CID_DefaultSoundCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultSoundCompTemplate*>(getActiveTemplateComponent(IID_IWeaponSoundCompTemplate, CID_DefaultSoundCompTemplate))->m_maxSoundsPerBurst;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultSoundCompTemplate*>(getActiveTemplateComponent(IID_IWeaponSoundCompTemplate, CID_DefaultSoundCompTemplate))->m_maxSoundsPerBurst = argument;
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
static ConsoleClass556 consoleObject556;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCProjectileSetConsoleClassDefaults("ObjectTemplate", 2, 20);
class ConsoleClass563 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass563()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasOnTimeEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass563 consoleObject563;
class ConsoleClass565 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass565()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "invisible";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass565 consoleObject565;
class ConsoleClass567 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass567()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass567 consoleObject567;
class ConsoleClass568 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass568()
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_projectileDamage;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_projectileDamage = argument;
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
static ConsoleClass568 consoleObject568;
class ConsoleClass569 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass569()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damageMandownSoldiers";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass569 consoleObject569;
class ConsoleClass571 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass571()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "distToStartLoseDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_distToStartLoseDamage;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_distToStartLoseDamage = argument;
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
static ConsoleClass571 consoleObject571;
class ConsoleClass572 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass572()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "distToMinDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_distToMinDamage;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_distToMinDamage = argument;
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
static ConsoleClass572 consoleObject572;
class ConsoleClass573 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass573()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damageOwner";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass573 consoleObject573;
class ConsoleClass575 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass575()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeToRemoveTK";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_timeToRemoveTK;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_timeToRemoveTK = argument;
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
static ConsoleClass575 consoleObject575;
class ConsoleClass576 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass576()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "addToProjectileList";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass576 consoleObject576;
class ConsoleClass578 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass578()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "localPredictOnClient";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass578 consoleObject578;
class ConsoleClass579 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass579()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonateAfterProjectileStopped";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass579 consoleObject579;
class ConsoleClass580 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass580()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonateAfterProjectileStoppedMinSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_detonateAfterProjectileStoppedMinSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_detonateAfterProjectileStoppedMinSpeed = argument;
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
static ConsoleClass580 consoleObject580;
class ConsoleClass584 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass584()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "tracerInterval";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass584 consoleObject584;
class ConsoleClass585 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass585()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "tracerScaler";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_tracerScaler;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_tracerScaler = argument;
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
static ConsoleClass585 consoleObject585;
class ConsoleClass586 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass586()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxTracerScaler";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_maxTracerScaler;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_maxTracerScaler = argument;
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
static ConsoleClass586 consoleObject586;
class ConsoleClass587 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass587()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minTracerScaler";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_minTracerScaler;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_minTracerScaler = argument;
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
static ConsoleClass587 consoleObject587;
class ConsoleClass588 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass588()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "tracerSizeModifier";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_tracerSizeModifier;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_tracerSizeModifier = argument;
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
static ConsoleClass588 consoleObject588;
class ConsoleClass591 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass591()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "tracerConvergeDistance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_tracerConvergeDistance;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_tracerConvergeDistance = argument;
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
static ConsoleClass591 consoleObject591;
class ConsoleClass593 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass593()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "armingDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass593 consoleObject593;
class ConsoleClass594 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass594()
    {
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_field1D4;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GenericProjectileTemplate*>(getActiveTemplate(CID_GenericProjectileTemplate))->m_field1D4 = argument;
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
static ConsoleClass594 consoleObject594;
class ConsoleClass595 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass595()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "visibleOn3dMap";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass595 consoleObject595;
class ConsoleClass596 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass596()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "3dMapIcon";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass596 consoleObject596;
class ConsoleClass598 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass598()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "acceleration";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass598 consoleObject598;
class ConsoleClass599 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass599()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass599 consoleObject599;
class ConsoleClass600 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass600()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "useProjectileCamera";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass600 consoleObject600;
class ConsoleClass604 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass604()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "canPickup";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GenericProjectileTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass604 consoleObject604;
class ConsoleClass610 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass610()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.hasCollisionEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_DefaultCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_DefaultCollisionCompTemplate))->m_hasCollisionEffect;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_DefaultCollisionCompTemplate))->m_hasCollisionEffect = argument;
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
static ConsoleClass610 consoleObject610;
class ConsoleClass611 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass611()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.bouncing";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_DefaultCollisionCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass611 consoleObject611;
class ConsoleClass614 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass614()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.hasCollisionEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ReplenishCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ReplenishCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ReplenishCollisionCompTemplate))->m_hasCollisionEffect;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ReplenishCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ReplenishCollisionCompTemplate))->m_hasCollisionEffect = argument;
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
static ConsoleClass614 consoleObject614;
class ConsoleClass615 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass615()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.bouncing";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ReplenishCollisionCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass615 consoleObject615;
class ConsoleClass617 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass617()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.replenishingStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ReplenishCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ReplenishCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ReplenishCollisionCompTemplate))->m_replenishingStrength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ReplenishCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ReplenishCollisionCompTemplate))->m_replenishingStrength = argument;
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
static ConsoleClass617 consoleObject617;
class ConsoleClass620 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass620()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.hasCollisionEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ResurrectCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate))->m_hasCollisionEffect;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ResurrectCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate))->m_hasCollisionEffect = argument;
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
static ConsoleClass620 consoleObject620;
class ConsoleClass621 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass621()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.bouncing";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass621 consoleObject621;
class ConsoleClass622 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass622()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.resurrectDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ResurrectCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate))->m_resurrectDamage;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ResurrectCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate))->m_resurrectDamage = argument;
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
static ConsoleClass622 consoleObject622;
class ConsoleClass623 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass623()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.restoreHP";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<ResurrectCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate))->m_restoreHP;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<ResurrectCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_ResurrectCollisionCompTemplate))->m_restoreHP = argument;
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
static ConsoleClass623 consoleObject623;
class ConsoleClass626 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass626()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.hasCollisionEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<StickyCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate))->m_hasCollisionEffect;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<StickyCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate))->m_hasCollisionEffect = argument;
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
static ConsoleClass626 consoleObject626;
class ConsoleClass627 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass627()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.bouncing";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass627 consoleObject627;
class ConsoleClass628 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass628()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.maxStickAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass628 consoleObject628;
class ConsoleClass629 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass629()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.stickToTerrain";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<StickyCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate))->m_stickToTerrain;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<StickyCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate))->m_stickToTerrain = argument;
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
static ConsoleClass629 consoleObject629;
class ConsoleClass630 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass630()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.stickToStaticObjects";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<StickyCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate))->m_stickToStaticObjects;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<StickyCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate))->m_stickToStaticObjects = argument;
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
static ConsoleClass630 consoleObject630;
class ConsoleClass631 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass631()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collision.stickToVehicles";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<StickyCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate))->m_stickToVehicles;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<StickyCollisionCompTemplate*>(getActiveTemplateComponent(IID_IProjectileCollisionCompTemplate, CID_StickyCollisionCompTemplate))->m_stickToVehicles = argument;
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
static ConsoleClass631 consoleObject631;
class ConsoleClass636 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass636()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "penetrate.neverPenetrate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectilePenetrateCompTemplate, CID_DefaultPenetrateCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass636 consoleObject636;
class ConsoleClass637 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass637()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "penetrate.allowSolidPenetration";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectilePenetrateCompTemplate, CID_DefaultPenetrateCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass637 consoleObject637;
class ConsoleClass638 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass638()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "penetrate.allowLiquidPenetration";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectilePenetrateCompTemplate, CID_DefaultPenetrateCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass638 consoleObject638;
class ConsoleClass641 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass641()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionMaterial";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionMaterial;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionMaterial = argument;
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
static ConsoleClass641 consoleObject641;
class ConsoleClass642 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass642()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionRadius = argument;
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
static ConsoleClass642 consoleObject642;
class ConsoleClass643 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass643()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionInnerConeRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionInnerConeRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionInnerConeRadius = argument;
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
static ConsoleClass643 consoleObject643;
class ConsoleClass644 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass644()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangRadiusWithNightVision";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbangRadiusWithNightVision;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbangRadiusWithNightVision = argument;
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
static ConsoleClass644 consoleObject644;
class ConsoleClass645 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass645()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionSoldierLineOfSight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionSoldierLineOfSight;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionSoldierLineOfSight = argument;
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
static ConsoleClass645 consoleObject645;
class ConsoleClass646 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass646()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionSoldierLineOfSightTimer";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionSoldierLineOfSightTimer;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionSoldierLineOfSightTimer = argument;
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
static ConsoleClass646 consoleObject646;
class ConsoleClass647 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass647()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionSoldierLineOfSightHealRate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionSoldierLineOfSightHealRate;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionSoldierLineOfSightHealRate = argument;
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
static ConsoleClass647 consoleObject647;
class ConsoleClass648 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass648()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionLineOfSightMinimumDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionLineOfSightMinimumDamage;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionLineOfSightMinimumDamage = argument;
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
static ConsoleClass648 consoleObject648;
class ConsoleClass649 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass649()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionConeAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass649 consoleObject649;
class ConsoleClass650 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass650()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionYMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionYMod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionYMod = argument;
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
static ConsoleClass650 consoleObject650;
class ConsoleClass651 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass651()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionForce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionForce;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionForce = argument;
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
static ConsoleClass651 consoleObject651;
class ConsoleClass652 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass652()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.explosionDamage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionDamage;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_explosionDamage = argument;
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
static ConsoleClass652 consoleObject652;
class ConsoleClass653 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass653()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.detectionRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass653 consoleObject653;
class ConsoleClass654 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass654()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.showMineIndicationIcon";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass654 consoleObject654;
class ConsoleClass655 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass655()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.detonateDistanceToTarget";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_detonateDistanceToTarget;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_detonateDistanceToTarget = argument;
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
static ConsoleClass655 consoleObject655;
class ConsoleClass656 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass656()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.minDetonationSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_minDetonationSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_minDetonationSpeed = argument;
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
static ConsoleClass656 consoleObject656;
class ConsoleClass659 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass659()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.useMMOnEndEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_useMMOnEndEffect;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_useMMOnEndEffect = argument;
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
static ConsoleClass659 consoleObject659;
class ConsoleClass660 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass660()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.invisibleAtEndEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass660 consoleObject660;
class ConsoleClass661 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass661()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.stopAtEndEffect";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass661 consoleObject661;
class ConsoleClass662 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass662()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.triggerRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_triggerRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_triggerRadius = argument;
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
static ConsoleClass662 consoleObject662;
class ConsoleClass664 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass664()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.triggerVictimMinSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_triggerVictimMinSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_triggerVictimMinSpeed = argument;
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
static ConsoleClass664 consoleObject664;
class ConsoleClass665 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass665()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.detonateOnWaterCollision";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_detonateOnWaterCollision;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_detonateOnWaterCollision = argument;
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
static ConsoleClass665 consoleObject665;
class ConsoleClass667 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass667()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.useCollisionNormal";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_useCollisionNormal;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_useCollisionNormal = argument;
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
static ConsoleClass667 consoleObject667;
class ConsoleClass668 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass668()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.triggerAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass668 consoleObject668;
class ConsoleClass669 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass669()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.triggerTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_triggerTime;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_triggerTime = argument;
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
static ConsoleClass669 consoleObject669;
class ConsoleClass670 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass670()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.playMaterialEffectAtSurface";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_playMaterialEffectAtSurface;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_playMaterialEffectAtSurface = argument;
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
static ConsoleClass670 consoleObject670;
class ConsoleClass671 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass671()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.maxDepthForExplosion";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_maxDepthForExplosion;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_maxDepthForExplosion = argument;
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
static ConsoleClass671 consoleObject671;
class ConsoleClass672 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass672()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.radiusDetonateWithAirVehicles";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass672 consoleObject672;
class ConsoleClass674 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass674()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangBillboardMinAlpha";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[0];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[0] = argument;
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
static ConsoleClass674 consoleObject674;
class ConsoleClass675 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass675()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangBillboardMaxAlpha";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[1];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[1] = argument;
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
static ConsoleClass675 consoleObject675;
class ConsoleClass676 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass676()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangBillboardMaxRampTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[2];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[2] = argument;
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
static ConsoleClass676 consoleObject676;
class ConsoleClass677 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass677()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangBillboardMinHoldTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[3];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[3] = argument;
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
static ConsoleClass677 consoleObject677;
class ConsoleClass678 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass678()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangBillboardMaxHoldTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[4];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[4] = argument;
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
static ConsoleClass678 consoleObject678;
class ConsoleClass679 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass679()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangBillboardMinHealTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[5];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[5] = argument;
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
static ConsoleClass679 consoleObject679;
class ConsoleClass680 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass680()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangBillboardMaxHealTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[6];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[6] = argument;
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
static ConsoleClass680 consoleObject680;
class ConsoleClass682 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass682()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangAdditiveGlowMinAlpha";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[7];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[7] = argument;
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
static ConsoleClass682 consoleObject682;
class ConsoleClass683 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass683()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangAdditiveGlowMaxAlpha";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[8];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[8] = argument;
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
static ConsoleClass683 consoleObject683;
class ConsoleClass684 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass684()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangAdditiveGlowMaxRampTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[9];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[9] = argument;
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
static ConsoleClass684 consoleObject684;
class ConsoleClass685 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass685()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangAdditiveGlowMinHoldTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[10];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[10] = argument;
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
static ConsoleClass685 consoleObject685;
class ConsoleClass686 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass686()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangAdditiveGlowMaxHoldTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[11];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[11] = argument;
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
static ConsoleClass686 consoleObject686;
class ConsoleClass687 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass687()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangAdditiveGlowMinHealTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[12];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[12] = argument;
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
static ConsoleClass687 consoleObject687;
class ConsoleClass688 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass688()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangAdditiveGlowMaxHealTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[13];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[13] = argument;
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
static ConsoleClass688 consoleObject688;
class ConsoleClass690 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass690()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangMotionBlurMinAlpha";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[14];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[14] = argument;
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
static ConsoleClass690 consoleObject690;
class ConsoleClass691 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass691()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangMotionBlurMaxAlpha";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[15];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[15] = argument;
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
static ConsoleClass691 consoleObject691;
class ConsoleClass692 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass692()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangMotionBlurMaxRampTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[16];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[16] = argument;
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
static ConsoleClass692 consoleObject692;
class ConsoleClass693 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass693()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangMotionBlurMinHoldTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[17];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[17] = argument;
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
static ConsoleClass693 consoleObject693;
class ConsoleClass694 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass694()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangMotionBlurMaxHoldTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[18];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[18] = argument;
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
static ConsoleClass694 consoleObject694;
class ConsoleClass695 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass695()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangMotionBlurMinHealTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[19];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[19] = argument;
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
static ConsoleClass695 consoleObject695;
class ConsoleClass696 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass696()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.flashbangMotionBlurMaxHealTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[20];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_flashbang[20] = argument;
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
static ConsoleClass696 consoleObject696;
class ConsoleClass698 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass698()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.allowFriendlyFireDetonation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_allowFriendlyFireDetonation;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_allowFriendlyFireDetonation = argument;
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
static ConsoleClass698 consoleObject698;
class ConsoleClass699 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass699()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.timeUntilCanDetonate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_timeUntilCanDetonate;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultDetonationCompTemplate*>(getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_DefaultDetonationCompTemplate))->m_timeUntilCanDetonate = argument;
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
static ConsoleClass699 consoleObject699;
class ConsoleClass703 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass703()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "detonation.replenishingStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileDetonationCompTemplate, CID_ReplenishDetonationCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass703 consoleObject703;
class ConsoleClass706 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass706()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "seek.maxAngleLock";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileSeekCompTemplate, CID_SeekClosestTargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass706 consoleObject706;
class ConsoleClass707 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass707()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "seek.maxDistLock";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileSeekCompTemplate, CID_SeekClosestTargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass707 consoleObject707;
class ConsoleClass708 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass708()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "seek.trackingDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileSeekCompTemplate, CID_SeekClosestTargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass708 consoleObject708;
class ConsoleClass709 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass709()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "seek.reLockTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileSeekCompTemplate, CID_SeekClosestTargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass709 consoleObject709;
class ConsoleClass714 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass714()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "seek.trackingDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileSeekCompTemplate, CID_FixedTargetCompTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass714 consoleObject714;
class ConsoleClass718 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass718()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "follow.maxYaw";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_maxYaw;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_maxYaw = argument;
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
static ConsoleClass718 consoleObject718;
class ConsoleClass719 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass719()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "follow.maxPitch";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_maxPitch;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_maxPitch = argument;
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
static ConsoleClass719 consoleObject719;
class ConsoleClass720 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass720()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "follow.changeYaw";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_changeYaw;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_changeYaw = argument;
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
static ConsoleClass720 consoleObject720;
class ConsoleClass721 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass721()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "follow.changePitch";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_changePitch;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_changePitch = argument;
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
static ConsoleClass721 consoleObject721;
class ConsoleClass722 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass722()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "follow.minDist";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_minDist;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            static_cast<DefaultFollowCompTemplate*>(getActiveTemplateComponent(IID_IProjectileFollowCompTemplate, CID_DefaultFollowCompTemplate))->m_minDist = argument;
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
static ConsoleClass722 consoleObject722;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCDefaultSetConsoleClassDefaults("ObjectTemplate", 2, 0);
class ConsoleClass899 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass899()
    {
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DestroyableObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DestroyableObjectTemplate*>(getActiveTemplate(CID_DestroyableObjectTemplate))->respawnDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DestroyableObjectTemplate*>(getActiveTemplate(CID_DestroyableObjectTemplate))->respawnDelay = argument;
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
static ConsoleClass899 consoleObject899;
class ConsoleClass900 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass900()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "nrOfRespawns";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DestroyableObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DestroyableObjectTemplate*>(getActiveTemplate(CID_DestroyableObjectTemplate))->nrOfRespawns;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DestroyableObjectTemplate*>(getActiveTemplate(CID_DestroyableObjectTemplate))->nrOfRespawns = argument;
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
static ConsoleClass900 consoleObject900;
class ConsoleClass901 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass901()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "usedByAi";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DestroyableObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DestroyableObjectTemplate*>(getActiveTemplate(CID_DestroyableObjectTemplate))->usedByAi;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DestroyableObjectTemplate*>(getActiveTemplate(CID_DestroyableObjectTemplate))->usedByAi = argument;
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
static ConsoleClass901 consoleObject901;
class ConsoleClass902 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass902()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "initiallyWalkable";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DestroyableObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DestroyableObjectTemplate*>(getActiveTemplate(CID_DestroyableObjectTemplate))->initiallyWalkable;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DestroyableObjectTemplate*>(getActiveTemplate(CID_DestroyableObjectTemplate))->initiallyWalkable = argument;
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
static ConsoleClass902 consoleObject902;
class ConsoleClass908 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass908()
    {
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DestroyableWindowsBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DestroyableWindowsBundleTemplate*>(getActiveTemplate(CID_DestroyableWindowsBundleTemplate))->respawnDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DestroyableWindowsBundleTemplate*>(getActiveTemplate(CID_DestroyableWindowsBundleTemplate))->respawnDelay = argument;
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
static ConsoleClass908 consoleObject908;
class ConsoleClass912 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass912()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "clientHitDetection";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DestroyableWindowsBundleTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<DestroyableWindowsBundleTemplate*>(getActiveTemplate(CID_DestroyableWindowsBundleTemplate))->clientHitDetection;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<DestroyableWindowsBundleTemplate*>(getActiveTemplate(CID_DestroyableWindowsBundleTemplate))->clientHitDetection = argument;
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
static ConsoleClass912 consoleObject912;
class ConsoleClass921 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass921()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "spawnDelayAtStart";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass921 consoleObject921;
class ConsoleClass922 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass922()
    {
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass922 consoleObject922;
class ConsoleClass923 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass923()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "distance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass923 consoleObject923;
class ConsoleClass925 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass925()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "team";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass925 consoleObject925;
class ConsoleClass927 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass927()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "nrOfObjectToSpawn";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass927 consoleObject927;
class ConsoleClass928 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass928()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxNrOfObjectSpawned";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass928 consoleObject928;
class ConsoleClass930 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass930()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxSpawnDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass930 consoleObject930;
class ConsoleClass931 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass931()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minSpawnDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass931 consoleObject931;
class ConsoleClass932 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass932()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "useButtonRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass932 consoleObject932;
class ConsoleClass935 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass935()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damageWhenLost";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass935 consoleObject935;
class ConsoleClass936 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass936()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "holdObject";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass936 consoleObject936;
class ConsoleClass937 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass937()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "teamOnVehicle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass937 consoleObject937;
class ConsoleClass938 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass938()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "controlPointId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObjectSpawnerTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ObjectSpawnerTemplate*>(getActiveTemplate(CID_ObjectSpawnerTemplate))->m_controlPointId;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ObjectSpawnerTemplate*>(getActiveTemplate(CID_ObjectSpawnerTemplate))->m_controlPointId = argument;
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
static ConsoleClass938 consoleObject938;
class ConsoleClass946 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass946()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "copyLinksCount";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitPartTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass946 consoleObject946;
class ConsoleClass951 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass951()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeToLiveAfterDeath";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_timeToLiveAfterDeath;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_timeToLiveAfterDeath = argument;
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
static ConsoleClass951 consoleObject951;
class ConsoleClass953 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass953()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "kitTeam";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_kitTeam;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_kitTeam = argument;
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
static ConsoleClass953 consoleObject953;
class ConsoleClass954 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass954()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "unlockIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass954 consoleObject954;
class ConsoleClass955 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass955()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "defaultWeaponIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_defaultWeaponIndex;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_defaultWeaponIndex = argument;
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
static ConsoleClass955 consoleObject955;
class ConsoleClass957 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass957()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintStaminaDissipationFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_sprintStaminaDissipationFactor;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_sprintStaminaDissipationFactor = argument;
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
static ConsoleClass957 consoleObject957;
class ConsoleClass958 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass958()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "geometry.kit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass958 consoleObject958;
class ConsoleClass959 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass959()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "geometry.dropGeom";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_dropGeom;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_dropGeom = argument;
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
static ConsoleClass959 consoleObject959;
class ConsoleClass960 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass960()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "abilityRestoreRate";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass960 consoleObject960;
class ConsoleClass962 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass962()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "abilityInVehicleRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_abilityInVehicleRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_abilityInVehicleRadius = argument;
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
static ConsoleClass962 consoleObject962;
class ConsoleClass963 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass963()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "abilityInVehicleStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_abilityInVehicleStrength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_abilityInVehicleStrength = argument;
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
static ConsoleClass963 consoleObject963;
class ConsoleClass964 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass964()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "abilityInVehicleMaterial";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_KitTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_abilityInVehicleMaterial;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<KitTemplate*>(getActiveTemplate(CID_KitTemplate))->m_abilityInVehicleMaterial = argument;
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
static ConsoleClass964 consoleObject964;
class ConsoleClass973 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass973()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "radius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyDepotTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass973 consoleObject973;
class ConsoleClass974 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass974()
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyDepotTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass974 consoleObject974;
class ConsoleClass978 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass978()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "workOnVehicles";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyDepotTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass978 consoleObject978;
class ConsoleClass979 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass979()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "workOnSoldiers";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyDepotTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass979 consoleObject979;
class ConsoleClass983 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass983()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "radius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->radius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->radius = argument;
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
static ConsoleClass983 consoleObject983;
class ConsoleClass984 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass984()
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->team;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->team = argument;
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
static ConsoleClass984 consoleObject984;
class ConsoleClass985 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass985()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "workOnVehicles";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->workOnVehicles;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->workOnVehicles = argument;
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
static ConsoleClass985 consoleObject985;
class ConsoleClass986 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass986()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "workOnSoldiers";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->workOnSoldiers;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->workOnSoldiers = argument;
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
static ConsoleClass986 consoleObject986;
class ConsoleClass987 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass987()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "healSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->healSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->healSpeed = argument;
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
static ConsoleClass987 consoleObject987;
class ConsoleClass988 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass988()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damageSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->damageSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->damageSpeed = argument;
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
static ConsoleClass988 consoleObject988;
class ConsoleClass989 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass989()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "refillAmmoSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->refillAmmoSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->refillAmmoSpeed = argument;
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
static ConsoleClass989 consoleObject989;
class ConsoleClass990 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass990()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "restoreSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->restoreSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->restoreSpeed = argument;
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
static ConsoleClass990 consoleObject990;
class ConsoleClass991 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass991()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "healStorageSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->healStorageSize;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->healStorageSize = argument;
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
static ConsoleClass991 consoleObject991;
class ConsoleClass992 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass992()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ammoStorageSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->ammoStorageSize;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->ammoStorageSize = argument;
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
static ConsoleClass992 consoleObject992;
class ConsoleClass993 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass993()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sharedStorageSize";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->sharedStorageSize;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->sharedStorageSize = argument;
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
static ConsoleClass993 consoleObject993;
class ConsoleClass994 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass994()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "destroyWhenEmptyStorage";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->destroyWhenEmptyStorage;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->destroyWhenEmptyStorage = argument;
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
static ConsoleClass994 consoleObject994;
class ConsoleClass995 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass995()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "teamFromClosestCP";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->teamFromClosestCP;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->teamFromClosestCP = argument;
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
static ConsoleClass995 consoleObject995;
class ConsoleClass996 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass996()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "visibleOn3dMap";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->visibleOn3dMap;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<SupplyObjectTemplate*>(getActiveTemplate(CID_SupplyObjectTemplate))->visibleOn3dMap = argument;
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
static ConsoleClass996 consoleObject996;
class ConsoleClass997 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass997()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "3dMapIcon";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_SupplyObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass997 consoleObject997;
class ConsoleClass1003 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1003()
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ObstacleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1003 consoleObject1003;
class ConsoleClass1008 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1008()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "triggerRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AreaObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1008 consoleObject1008;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCPlayerControlObjectSetConsoleClassDefaults("ObjectTemplate", 2, 15);
class ConsoleClass1022 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1022()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "seatLeftRotationLimit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1022 consoleObject1022;
class ConsoleClass1023 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1023()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "seatRightRotationLimit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1023 consoleObject1023;
class ConsoleClass1024 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1024()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasRestrictedExit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_hasRestrictedExit;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_hasRestrictedExit = argument;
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
static ConsoleClass1024 consoleObject1024;
class ConsoleClass1028 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1028()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "exitSpeedMod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1028 consoleObject1028;
class ConsoleClass1029 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1029()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "disableSpawnPointsOnEnter";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1029 consoleObject1029;
class ConsoleClass1030 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1030()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dontClearTeamOnExit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_dontClearTeamOnExit;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_dontClearTeamOnExit = argument;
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
static ConsoleClass1030 consoleObject1030;
class ConsoleClass1031 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1031()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "destroyOnExit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_destroyOnExit;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_destroyOnExit = argument;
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
static ConsoleClass1031 consoleObject1031;
class ConsoleClass1032 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1032()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dontAllowExit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_dontAllowExit;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_dontAllowExit = argument;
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
static ConsoleClass1032 consoleObject1032;
class ConsoleClass1033 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1033()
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_damageForBeingOutSideWorld;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_damageForBeingOutSideWorld = argument;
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
static ConsoleClass1033 consoleObject1033;
class ConsoleClass1036 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1036()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "vehicleFov";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1036 consoleObject1036;
class ConsoleClass1042 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1042()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "toggleWeapon";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_toggleWeapon;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_toggleWeapon = argument;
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
static ConsoleClass1042 consoleObject1042;
class ConsoleClass1043 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1043()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cockpitLod";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_cockpitLod;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const unsigned int argument = *reinterpret_cast<const unsigned int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_cockpitLod = argument;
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
static ConsoleClass1043 consoleObject1043;
class ConsoleClass1044 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1044()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cockpitSubGeom";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_cockpitSubGeom;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const unsigned int argument = *reinterpret_cast<const unsigned int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_cockpitSubGeom = argument;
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
static ConsoleClass1044 consoleObject1044;
class ConsoleClass1049 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1049()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "regWhenMinInput";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_regWhenMinInput;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_regWhenMinInput = argument;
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
static ConsoleClass1049 consoleObject1049;
class ConsoleClass1062 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1062()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maxVertRegAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_maxVertRegAngle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_maxVertRegAngle = argument;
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
static ConsoleClass1062 consoleObject1062;
class ConsoleClass1063 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1063()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "noVertRegAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_noVertRegAngle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_noVertRegAngle = argument;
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
static ConsoleClass1063 consoleObject1063;
class ConsoleClass1067 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1067()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "shakeFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_shakeFactor;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_shakeFactor = argument;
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
static ConsoleClass1067 consoleObject1067;
class ConsoleClass1069 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1069()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintRecoverTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1069 consoleObject1069;
class ConsoleClass1070 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1070()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintDissipationTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1070 consoleObject1070;
class ConsoleClass1071 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1071()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintLimit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1071 consoleObject1071;
class ConsoleClass1072 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1072()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "sprintFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1072 consoleObject1072;
class ConsoleClass1074 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1074()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "allowDucking";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_allowDucking;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_allowDucking = argument;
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
static ConsoleClass1074 consoleObject1074;
class ConsoleClass1075 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1075()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "disableInputWhileDucking";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_disableInputWhileDucking;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_disableInputWhileDucking = argument;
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
static ConsoleClass1075 consoleObject1075;
class ConsoleClass1078 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1078()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "listenerObstruction";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1078 consoleObject1078;
class ConsoleClass1079 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1079()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "groundContactVolume";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1079 consoleObject1079;
class ConsoleClass1080 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1080()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "damagedAmbientSoundLimit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1080 consoleObject1080;
class ConsoleClass1082 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1082()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "crewKitIndex";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_crewKitIndex;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_crewKitIndex = argument;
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
static ConsoleClass1082 consoleObject1082;
class ConsoleClass1083 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1083()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "autoUseAbility";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1083 consoleObject1083;
class ConsoleClass1084 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1084()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maintainCameraOnExit";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1084 consoleObject1084;
class ConsoleClass1085 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1085()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "maintainCameraOnEnter";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1085 consoleObject1085;
class ConsoleClass1086 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1086()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "neverDrawAs1p";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1086 consoleObject1086;
class ConsoleClass1087 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1087()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isOpenVehicle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_isOpenVehicle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_isOpenVehicle = argument;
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
static ConsoleClass1087 consoleObject1087;
class ConsoleClass1089 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1089()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "boundingRadiusModifierWhenOccupied";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_boundingRadiusModifierWhenOccupied;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<PlayerControlObjectTemplate*>(getActiveTemplate(CID_PlayerControlObjectTemplate))->m_boundingRadiusModifierWhenOccupied = argument;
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
static ConsoleClass1089 consoleObject1089;
class ConsoleClass1099 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1099()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "MaxZiplineLength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ZiplineTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1099 consoleObject1099;
class ConsoleClass1100 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1100()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "EntryRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ZiplineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ZiplineTemplate*>(getActiveTemplate(CID_ZiplineTemplate))->m_entryRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ZiplineTemplate*>(getActiveTemplate(CID_ZiplineTemplate))->m_entryRadius = argument;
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
static ConsoleClass1100 consoleObject1100;
class ConsoleClass1101 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1101()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "collisionStartRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ZiplineTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ZiplineTemplate*>(getActiveTemplate(CID_ZiplineTemplate))->m_collisionStartRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ZiplineTemplate*>(getActiveTemplate(CID_ZiplineTemplate))->m_collisionStartRadius = argument;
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
static ConsoleClass1101 consoleObject1101;
class ConsoleClass1102 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1102()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "Timeout";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ZiplineTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1102 consoleObject1102;
class ConsoleClass1103 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1103()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "heightOffset";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ZiplineTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1103 consoleObject1103;
class ConsoleClass1104 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1104()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ziplineSoldierHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ZiplineTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1104 consoleObject1104;
class ConsoleClass1105 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1105()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "distanceCannotEnter";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ZiplineTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1105 consoleObject1105;
class ConsoleClass1109 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1109()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ropeScaleFactor";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ZiplineRopeTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1109 consoleObject1109;
class ConsoleClass1113 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1113()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "MaxRopeLength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_maxRopeLength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_maxRopeLength = argument;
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
static ConsoleClass1113 consoleObject1113;
class ConsoleClass1114 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1114()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "NumberOfLinks";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_numberOfLinks;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_numberOfLinks = argument;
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
static ConsoleClass1114 consoleObject1114;
class ConsoleClass1115 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1115()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeout";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1115 consoleObject1115;
class ConsoleClass1116 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1116()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "throwStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_throwStrength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_throwStrength = argument;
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
static ConsoleClass1116 consoleObject1116;
class ConsoleClass1117 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1117()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "upThrowBoost";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_upThrowBoost;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_upThrowBoost = argument;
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
static ConsoleClass1117 consoleObject1117;
class ConsoleClass1118 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1118()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "degradeThrowStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_degradeThrowStrength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_degradeThrowStrength = argument;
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
static ConsoleClass1118 consoleObject1118;
class ConsoleClass1119 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1119()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "throwStrength2";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_throwStrength2;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_throwStrength2 = argument;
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
static ConsoleClass1119 consoleObject1119;
class ConsoleClass1120 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1120()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "upThrowBoost2";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_upThrowBoost2;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_upThrowBoost2 = argument;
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
static ConsoleClass1120 consoleObject1120;
class ConsoleClass1121 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1121()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "degradeThrowStrength2";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_degradeThrowStrength2;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_degradeThrowStrength2 = argument;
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
static ConsoleClass1121 consoleObject1121;
class ConsoleClass1122 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1122()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dropStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_dropStrength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_dropStrength = argument;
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
static ConsoleClass1122 consoleObject1122;
class ConsoleClass1123 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1123()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "upDropBoost";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_upDropBoost;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_upDropBoost = argument;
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
static ConsoleClass1123 consoleObject1123;
class ConsoleClass1124 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1124()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "degradeDropStrength";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_degradeDropStrength;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_degradeDropStrength = argument;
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
static ConsoleClass1124 consoleObject1124;
class ConsoleClass1125 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1125()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dismountCheckOffset";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_dismountCheckOffset;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_dismountCheckOffset = argument;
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
static ConsoleClass1125 consoleObject1125;
class ConsoleClass1126 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1126()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minYNormal";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_minYNormal;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_minYNormal = argument;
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
static ConsoleClass1126 consoleObject1126;
class ConsoleClass1127 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1127()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "attachClimberRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_attachClimberRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_attachClimberRadius = argument;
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
static ConsoleClass1127 consoleObject1127;
class ConsoleClass1128 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1128()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "linkAttachMovement";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_linkAttachMovement;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_linkAttachMovement = argument;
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
static ConsoleClass1128 consoleObject1128;
class ConsoleClass1129 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1129()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "linkAttachTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_linkAttachTime;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_linkAttachTime = argument;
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
static ConsoleClass1129 consoleObject1129;
class ConsoleClass1130 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1130()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "climbingSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_climbingSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_climbingSpeed = argument;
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
static ConsoleClass1130 consoleObject1130;
class ConsoleClass1131 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1131()
    {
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_elasticity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_elasticity = argument;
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
static ConsoleClass1131 consoleObject1131;
class ConsoleClass1132 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1132()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "airFriction";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_airFriction;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_airFriction = argument;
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
static ConsoleClass1132 consoleObject1132;
class ConsoleClass1133 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1133()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "climbableAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_climbableAngle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_climbableAngle = argument;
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
static ConsoleClass1133 consoleObject1133;
class ConsoleClass1134 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1134()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "dismountAngle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_dismountAngle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_dismountAngle = argument;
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
static ConsoleClass1134 consoleObject1134;
class ConsoleClass1135 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1135()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "climbersAttachForce";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_climbersAttachForce;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_climbersAttachForce = argument;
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
static ConsoleClass1135 consoleObject1135;
class ConsoleClass1136 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1136()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "awakeTime";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_GrapplingHookRopeTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_awakeTime;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<GrapplingHookRopeTemplate*>(getActiveTemplate(CID_GrapplingHookRopeTemplate))->m_awakeTime = argument;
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
static ConsoleClass1136 consoleObject1136;
class ConsoleClass1165 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1165()
    {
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TargetObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1165 consoleObject1165;
class ConsoleClass1166 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1166()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "disableWhenEmptyVehicle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TargetObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TargetObjectTemplate*>(getActiveTemplate(CID_TargetObjectTemplate))->disableWhenEmptyVehicle;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TargetObjectTemplate*>(getActiveTemplate(CID_TargetObjectTemplate))->disableWhenEmptyVehicle = argument;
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
static ConsoleClass1166 consoleObject1166;
class ConsoleClass1167 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1167()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "disableWhenEmptyVehicleDelay";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TargetObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TargetObjectTemplate*>(getActiveTemplate(CID_TargetObjectTemplate))->disableWhenEmptyVehicleDelay;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TargetObjectTemplate*>(getActiveTemplate(CID_TargetObjectTemplate))->disableWhenEmptyVehicleDelay = argument;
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
static ConsoleClass1167 consoleObject1167;
class ConsoleClass1168 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1168()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "disableWhenWreck";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TargetObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TargetObjectTemplate*>(getActiveTemplate(CID_TargetObjectTemplate))->disableWhenWreck;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TargetObjectTemplate*>(getActiveTemplate(CID_TargetObjectTemplate))->disableWhenWreck = argument;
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
static ConsoleClass1168 consoleObject1168;
class ConsoleClass1172 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1172()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minTimeBetweenActivation";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RemoteControlledObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->minTimeBetweenActivation;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->minTimeBetweenActivation = argument;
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
static ConsoleClass1172 consoleObject1172;
class ConsoleClass1174 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1174()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "uavVehicleSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RemoteControlledObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->uavVehicleSpeed;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->uavVehicleSpeed = argument;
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
static ConsoleClass1174 consoleObject1174;
class ConsoleClass1175 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1175()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "uavVehicleRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RemoteControlledObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->uavVehicleRadius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->uavVehicleRadius = argument;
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
static ConsoleClass1175 consoleObject1175;
class ConsoleClass1176 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1176()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "uavVehicleFlightHeight";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RemoteControlledObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->uavVehicleFlightHeight;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->uavVehicleFlightHeight = argument;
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
static ConsoleClass1176 consoleObject1176;
class ConsoleClass1177 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1177()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "uavVehicleSampleResolution";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_RemoteControlledObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->uavVehicleSampleResolution;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<RemoteControlledObjectTemplate*>(getActiveTemplate(CID_RemoteControlledObjectTemplate))->uavVehicleSampleResolution = argument;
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
static ConsoleClass1177 consoleObject1177;
class ConsoleClass1180 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1180()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "noPassengerTimeToLive";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_DropVehicleTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1180 consoleObject1180;
class ConsoleClass1183 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1183()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "turnVelocity";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TurnableRemoteControlledObjectTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TurnableRemoteControlledObjectTemplate*>(getActiveTemplate(CID_TurnableRemoteControlledObjectTemplate))->turnVelocity;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TurnableRemoteControlledObjectTemplate*>(getActiveTemplate(CID_TurnableRemoteControlledObjectTemplate))->turnVelocity = argument;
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
static ConsoleClass1183 consoleObject1183;
class ConsoleClass1187 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1187()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "radius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AmbientEffectAreaTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_radius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_radius = argument;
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
static ConsoleClass1187 consoleObject1187;
class ConsoleClass1188 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1188()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "triggerId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AmbientEffectAreaTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_triggerId;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_triggerId = argument;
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
static ConsoleClass1188 consoleObject1188;
class ConsoleClass1189 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1189()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "playAtPlayerPosition";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AmbientEffectAreaTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_playAtEventPosition;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_playAtEventPosition = argument;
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
static ConsoleClass1189 consoleObject1189;
class ConsoleClass1190 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1190()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "playAtEventPosition";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AmbientEffectAreaTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_playAtEventPosition;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_playAtEventPosition = argument;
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
static ConsoleClass1190 consoleObject1190;
class ConsoleClass1191 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1191()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "projectOnHeightmap";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AmbientEffectAreaTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_projectOnHeightmap;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_projectOnHeightmap = argument;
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
static ConsoleClass1191 consoleObject1191;
class ConsoleClass1192 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1192()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "numNetworkedEffects";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AmbientEffectAreaTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_numNetworkedEffects;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_numNetworkedEffects = argument;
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
static ConsoleClass1192 consoleObject1192;
class ConsoleClass1194 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1194()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "attachToEventObject";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_AmbientEffectAreaTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_attachToEventObject;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<AmbientEffectAreaTemplate*>(getActiveTemplate(CID_AmbientEffectAreaTemplate))->m_attachToEventObject = argument;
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
static ConsoleClass1194 consoleObject1194;
class ConsoleClass1197 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1197()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "radius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_radius;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_radius = argument;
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
static ConsoleClass1197 consoleObject1197;
class ConsoleClass1198 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1198()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "triggerId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_triggerId;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_triggerId = argument;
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
static ConsoleClass1198 consoleObject1198;
class ConsoleClass1199 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1199()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "events";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_events;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_events = argument;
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
static ConsoleClass1199 consoleObject1199;
class ConsoleClass1200 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1200()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "chance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1200 consoleObject1200;
class ConsoleClass1201 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1201()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "averageTimeBetweenTests";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_averageTimeBetweenTests;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_averageTimeBetweenTests = argument;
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
static ConsoleClass1201 consoleObject1201;
class ConsoleClass1202 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1202()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minimumTimeBetweenTriggering";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_minimumTimeBetweenTriggering;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const float argument = *reinterpret_cast<const float*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_minimumTimeBetweenTriggering = argument;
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
static ConsoleClass1202 consoleObject1202;
class ConsoleClass1203 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1203()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "triggerForEachActivatingPlayer";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_triggerForEachActivatingPlayer;
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const bool argument = *reinterpret_cast<const bool*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<TriggerTemplate*>(getActiveTemplate(CID_TriggerTemplate))->m_triggerForEachActivatingPlayer = argument;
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
static ConsoleClass1203 consoleObject1203;
class ConsoleClass1206 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1206()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "radius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1206 consoleObject1206;
class ConsoleClass1207 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1207()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "triggerId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1207 consoleObject1207;
class ConsoleClass1208 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1208()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "events";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1208 consoleObject1208;
class ConsoleClass1209 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1209()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "chance";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1209 consoleObject1209;
class ConsoleClass1210 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1210()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "averageTimeBetweenTests";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1210 consoleObject1210;
class ConsoleClass1211 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1211()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minimumTimeBetweenTriggering";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1211 consoleObject1211;
class ConsoleClass1212 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1212()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "triggerForEachActivatingPlayer";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1212 consoleObject1212;
class ConsoleClass1214 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1214()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "notCycledIfOccupied";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1214 consoleObject1214;
class ConsoleClass1215 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1215()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hasPartner";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1215 consoleObject1215;
class ConsoleClass1219 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1219()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "movementSpeed";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTargetTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1219 consoleObject1219;
class ConsoleClass1220 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1220()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "movementType";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTargetTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1220 consoleObject1220;
class ConsoleClass1221 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1221()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "clockwise";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTargetTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1221 consoleObject1221;
class ConsoleClass1222 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1222()
    {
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTargetTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1222 consoleObject1222;
class ConsoleClass1223 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1223()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "delayBeforeStart";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTargetTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1223 consoleObject1223;
class ConsoleClass1224 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1224()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "delayBeforeCycle";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTargetTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1224 consoleObject1224;
class ConsoleClass1225 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1225()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "delayBeforeEnd";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTargetTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1225 consoleObject1225;
class ConsoleClass1226 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1226()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "cycles";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_TriggerableTargetTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1226 consoleObject1226;
class ConsoleClass1230 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1230()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "radius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1230 consoleObject1230;
class ConsoleClass1234 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1234()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "startTeam";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1234 consoleObject1234;
class ConsoleClass1235 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1235()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeToGetControl";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1235 consoleObject1235;
class ConsoleClass1236 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1236()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "timeToLoseControl";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "float";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "float";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }
        return std::string();
    }
    virtual void setArgFromString(int index, const std::string& value)
    {
        if (index == 1)
        {
            static float arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }
    }
    virtual bool objectHasRange() const { return false; }
    virtual std::pair<const void*, const void*> getObjectRange() const
    {
        return std::pair<const void*, const void*>(0, 0);
    }
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {
        return std::pair<std::string, std::string>(std::string(), std::string());
    }
    virtual bool checkObjectRange(bool) { return false; }
private:
    float m_returnValue;
};
static ConsoleClass1236 consoleObject1236;
class ConsoleClass1237 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1237()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "disableIfEnemyInsideRadius";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1237 consoleObject1237;
class ConsoleClass1238 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1238()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "disableWhenLosingControl";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1238 consoleObject1238;
class ConsoleClass1239 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1239()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "loseControlWhenEnemyClose";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1239 consoleObject1239;
class ConsoleClass1240 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1240()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "loseControlWhenNotClose";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1240 consoleObject1240;
class ConsoleClass1241 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1241()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "areaValueTeam1";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1241 consoleObject1241;
class ConsoleClass1242 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1242()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "areaValueTeam2";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1242 consoleObject1242;
class ConsoleClass1243 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1243()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "enemyTicketLossWhenCaptured";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1243 consoleObject1243;
class ConsoleClass1246 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1246()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "unableToChangeTeam";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1246 consoleObject1246;
class ConsoleClass1247 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1247()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "onlyTakeableByTeam";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1247 consoleObject1247;
class ConsoleClass1248 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1248()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "minNrToTakeControl";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "U32";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "U32";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1248 consoleObject1248;
class ConsoleClass1249 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1249()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isUnstrategicControlPoint";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1249 consoleObject1249;
class ConsoleClass1251 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1251()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "controlPointId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1251 consoleObject1251;
class ConsoleClass1257 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1257()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "showOnMinimap";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1257 consoleObject1257;
class ConsoleClass1258 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1258()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "hoistFlag";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1258 consoleObject1258;
class ConsoleClass1260 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1260()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "signalTriggerId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1260 consoleObject1260;
class ConsoleClass1264 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1264()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "isHemisphere";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1264 consoleObject1264;
class ConsoleClass1265 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1265()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "ForSoldierOnly";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1265 consoleObject1265;
class ConsoleClass1266 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1266()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "HasGreyCapturingState";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1266 consoleObject1266;
class ConsoleClass1272 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1272()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supplyGroupId";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1272 consoleObject1272;
class ConsoleClass1273 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1273()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supplyValueNeededTeam1";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ControlPointTemplate*>(getActiveTemplate(CID_ControlPointTemplate))->m_supplyValueNeeded[0];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ControlPointTemplate*>(getActiveTemplate(CID_ControlPointTemplate))->m_supplyValueNeeded[0] = argument;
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
static ConsoleClass1273 consoleObject1273;
class ConsoleClass1274 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1274()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supplyValueNeededTeam2";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ControlPointTemplate*>(getActiveTemplate(CID_ControlPointTemplate))->m_supplyValueNeeded[1];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ControlPointTemplate*>(getActiveTemplate(CID_ControlPointTemplate))->m_supplyValueNeeded[1] = argument;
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
static ConsoleClass1274 consoleObject1274;
class ConsoleClass1275 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1275()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supplyValueTeam1";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ControlPointTemplate*>(getActiveTemplate(CID_ControlPointTemplate))->m_supplyValue[0];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ControlPointTemplate*>(getActiveTemplate(CID_ControlPointTemplate))->m_supplyValue[0] = argument;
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
static ConsoleClass1275 consoleObject1275;
class ConsoleClass1276 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1276()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "supplyValueTeam2";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_ControlPointTemplate) != 0; }
    virtual void* executeObjectMethod()
    {
        if (m_argCount == 0)
        {
            m_hasReturnValue = true;
            m_returnValue = reinterpret_cast<ControlPointTemplate*>(getActiveTemplate(CID_ControlPointTemplate))->m_supplyValue[1];
            return &m_returnValue;
        }
        if (m_argCount == 1)
        {
            const int argument = *reinterpret_cast<const int*>(m_args[0]);
            m_hasReturnValue = false;
            reinterpret_cast<ControlPointTemplate*>(getActiveTemplate(CID_ControlPointTemplate))->m_supplyValue[1] = argument;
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
static ConsoleClass1276 consoleObject1276;
static SetConsoleClassDefaults ObjectTemplatefullAccessCOCHudSetConsoleClassDefaults("ObjectTemplate", 2, 9);
class ConsoleClass1285 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1285()
    {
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
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1285 consoleObject1285;
class ConsoleClass1286 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1286()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "pcoFlags";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "int";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "int";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1286 consoleObject1286;
class ConsoleClass1296 : public ConsoleObjectBaseImpl
{
public:
    ConsoleClass1296()
    {
        m_type = 1;
        m_objectName = mDefaultDynamicObjectName;
        m_functionName = "artPos";
        m_access = mDefaultAccess;
        m_category = mDefaultCategory;
        m_minNoArgs = 0;
        m_maxNoArgs = 1;
        m_returnType = "bool";
        m_hasReturnValue = false;
        m_isDynamic = true;
        objTemplBFList.push_back(this);
        m_argTypes[0] = "bool";
        m_argNeedsConversion[0] = std::string(m_argTypes[0]) == "std::string" ? 0 : -1;
    }
    virtual bool isObjectActive() const { return getActiveTemplate(CID_PlayerControlObjectTemplate) != 0; }

    virtual std::string getReturnValueAsString() const
    {
        if (m_hasReturnValue)
        {
            std::ostringstream out;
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
static ConsoleClass1296 consoleObject1296;
}
class GameLogicObjTemplBFModule : public IModule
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

bool GameLogicObjTemplBFModule::close()
{
    mainConsoleObjects->unregisterConsoleObjects(objTemplBFList);
    return true;
}
}
} }
