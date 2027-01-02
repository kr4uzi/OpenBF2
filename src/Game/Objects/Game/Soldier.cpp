/* RECON: partial 33:1484 */ #line 1 "Game/Objects/Game/Soldier.cpp"
 
 
 
 


#include "Soldier.h"
#include "../../../Platform/X87Compat.h"
#include "../../../Physics/SoldierArithmetic.h"
#include "../../../Physics/SoldierAnimationArithmetic.h"
#include "../../../Physics/SoldierInputArithmetic.h"
#include "../../../Physics/SoldierPlayerInputArithmetic.h"
#include "../../../Physics/SoldierContactArithmetic.h"
#include "../../../Physics/DragArithmetic.h"
#include "../GeometryPartAccess.h"    

#include <cmath>
#include <new> // [CHOSEN, not recovered] placement construction in existing storage
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "SoldierTemplate.h"
#include "Kit.h"
#include "KitTemplate.h"                    
#include "../Item.h"                        
#include "../GenericFireArmTemplate.h"      
#include "../Weapons/GenericFireArm.h"      
#include <typeinfo>
#include "../IItemTemplate.h"               
#include "../../../Core/Debug.h"            
#include "../../../Scene/Object/ObjectUtil.h"    
#include "../../../Physics/PhysicsUtil.h"   
#include "../../Python/PythonHost.h"        
#include "../../Python/PyRef.h"
#include "../../Utility/Vars.h"             
#include "../../../Sound/SoldierSound.h"    
#include "../../../Sound/NullSound.h"
#include "../../../Animation/BoneAnimation/Skeleton.h"    
#include "../../../Animation/BoneAnimation/RagDoll.h"
#include "../../../Animation/BoneAnimation/AnimationSystem.h"    
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    
#include "../ICameraObject.h"
#include "../IObject.h"
#include "../IAnimatedBundle.h"          
#include "../IWeaponObject.h"
#include "../IObjectTemplate.h"
#include "../IPlayerControlObjectTemplate.h"
#include "../IPlayer.h"
#include "../Base/SimpleObjectTemplate.h"
#include "../ObjectLayoutAccess.h"
#include <string>                                              
#include "../GameLogicComp/IArmorGLComp.h"                      
#include "../../IGameLogic.h"                     
#include "../../../Core/EventManager.h"           
#include "../GameLogicComp/ArmorGLComp.h"         
#include "../../../AI/AIInterface/AIInstance.h"   
#if !DEDICATED
#include "../Fx/EffectBundle.h"
#include "../../../Math/Plane3.h"
#include "../../../Core/Random.h"
#include "../../../Geom/IGeometryTemplate.h"
#include "../../../Physics/CollisionMesh.h"
#include "SoldierHapticProfile.h"                 
#include "../PlayerControlObjectTemplate.h"        
#include "../../HapticSettings.h"
#include "../../Main/BF2ClientSeams.h"            
#include "../../../Menu/BF2HudManager.h"          
#include "../../../Menu/HudVehicleInformation.h"  
#include "../../../Menu/Bf2MenuMapNode.h"
#endif
#include "../../../AI/AIInterface/BFKnowledge/IAIObject.h"    
#include "../../GameServer/ServerSettings.h"      
#include "../../GameLogic/ServerGameLogic.h"      
#include "../../../Scene/Object/PlayerManager.h"  
#include "../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../Core/Ids.h"
#include "../../../Physics/PointPhysicsNode.h"
#include "../../../Physics/SoldierResponse.h"
#include "../../../Physics/HeightmapCluster.h"    
#include "../../../Physics/MaterialManager.h"     
#include "../../../Physics/Material.h"            
#include "../../IGame.h"                          
#include "../ISpawnPoint.h"      
#include "../../../Core/System.h"                 
#include "../../../Math/Mat4.h"
#include "../../../Scene/Object/ObjectManager.h"      
#include "../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"  
#include "../../../Scene/Object/ObjectPredicator.h"   
#include "../../../Sound/BfSound.h"                   
#include "../../SingletonServer.h"                    
#include "../../Main/Game.h"                          
#include "../../../Scene/Object/WorldObjTemplPortal/PortalManager.h"    
#include "../../../Scene/Object/ObjectUtil.h"     

namespace dice {
namespace hfe {
namespace world {

 
void findCameras(IObject* root, int pcoId, std::map<int, ICameraObject*>& out);
 
 
void findSpawnPoints(IObject* root, std::vector<IObject*>& out);

}  


namespace world {
ICameraObject* getCommanderCameraForPlayer(const IPlayer* player);    
void postInitCameras(IObject* root);
void findPlayerInputObjects(IObject* root, std::list<IObject*>& out, bool stopAtMatchingRoot);

 
extern IBase* heightmapCluster;                   
extern IBase* materialManager;                    

 
 
namespace {

#if !DEDICATED
 
float* const g_footstepCullDistance = Vars::getFloat("soldier-footstep-effect-cull-distance", 20.0f);
float* const g_footstepOffsetY = Vars::getFloat("soldier-footstep-offset-y", -0.99f);
float* const g_footstepOffsetStand = Vars::getFloat("soldier-footstep-offset-dof-stand", 0.13f);
float* const g_footstepOffsetProne = Vars::getFloat("soldier-footstep-offset-dof-prone", 0.0f);
 
float* const g_throwHelmetVar = Vars::getFloat("soldier_throwHelmet", 0.025f);
float* const g_throwGunVar = Vars::getFloat("soldier_throwGun", 0.025f);
float* const g_throwGunForwardVar = Vars::getFloat("soldier_throwGunForward", 1.0f);
float* const g_dropMinVar = Vars::getFloat("soldier-drop-min", 0.5f);
float* const g_dropMaxVar = Vars::getFloat("soldier-drop-max", 1.5f);

 
 
double fallingFxRandom(float lower, float upper)
/* RECON: unverified */ {
    const int value = (static_cast<int>(Rand.getRaw() | 0x80u) >> 7) + 1;
    return static_cast<double>(value) * (static_cast<double>(upper) - lower)
        * (1.0 / 16777216.0) + lower;
}

 
 
Vec3 fallingFxSpin()
/* RECON: unverified */ {
    float extent = *g_dropMaxVar - *g_dropMinVar;
    const float x = static_cast<float>(fallingFxRandom(-extent, extent));
    extent = *g_dropMaxVar - *g_dropMinVar;
    const float y = static_cast<float>(fallingFxRandom(-extent, extent));
    extent = *g_dropMaxVar - *g_dropMinVar;
    const double z = fallingFxRandom(-extent, extent);
    const Vec3 spin(
        x + (x > 0.0f ? *g_dropMinVar : -*g_dropMinVar),
        y + (y > 0.0f ? *g_dropMinVar : -*g_dropMinVar),
        static_cast<float>(z + (z > 0.0 ? *g_dropMinVar : -*g_dropMinVar))
    );
    return spin;
}
#endif

float* const g_soldierTimeToEnableWeaponVar =
    Vars::getFloat("soldier-timeToEnableWeapon", 1.25f);
float* const g_lookFactorXVar          = Vars::getFloat("phy-soldier-look-factor-x", 5.0f);
float* const g_lookFactorYVar          = Vars::getFloat("phy-soldier-look-factor-y", 5.0f);
float* const g_speedToVelocityVar     = Vars::getFloat("phy-soldier-speed-factor", 1.0f);
float* const g_jumpFactorVar          = Vars::getFloat("phy-soldier-jump-factor", 1.0f);
float* const g_jumpLengthFactorVar    = Vars::getFloat("phy-soldier-jump-length-factor", 0.98f);  
float* const g_inputPressRateVar      = Vars::getFloat("phy-soldier-acceleration", 0.2f);
float* const g_inputReleaseRateVar    = Vars::getFloat("phy-soldier-deceleration", 0.2f);
 
float* const g_skydiveAtSpeedVar      = Vars::getFloat("phy-soldier-skydiveat-speed", -10.0f);
float* const g_skydiveSpeedVar        = Vars::getFloat("phy-soldier-skydive-speed", 15.0f);
float* const g_soldierDrownDamageVar  = Vars::getFloat("soldier-drown-damage", 8.0f);
float* const g_sprintSpeedVar         = Vars::getFloat("phy-soldier-sprint-speed", 7.0f);
float* const g_runSpeedVar            = Vars::getFloat("phy-soldier-run-speed", 3.9f);
float* const g_walkSpeedVar           = Vars::getFloat("phy-soldier-walk-speed", 1.5f);
float* const g_crouchSpeedVar         = Vars::getFloat("phy-soldier-crouch-speed", 2.0f);
float* const g_crawlSpeedVar          = Vars::getFloat("phy-soldier-crawl-speed", 0.8f);
float* const g_swimSpeedVar           = Vars::getFloat("phy-soldier-swim-speed", 2.0999999f);
float* const g_swimCrawlSpeedVar      = Vars::getFloat("phy-soldier-swimcrawl-speed", 3.6450002f);   
float* const g_jumpSpeedFactorVar     = Vars::getFloat("phy-soldier-inair-speed", 2.0f);
float* const g_maxTurnRatePerTickVar  = Vars::getFloat("soldier-lookSideRestore", 4.0f);
float* const g_proneWaterClearanceVar = Vars::getFloat("soldier-prone-inwater-limit", 1.1f);
float* const g_fireDelayAfterJumpVar  = Vars::getFloat("fire-delay-after-jump", 1.0f);
float* const g_proneDelayAfterJumpVar = Vars::getFloat("prone-delay-after-jump", 1.0f);
float* const g_poseUpTimerAVar        = Vars::getFloat("jump-delay-after-prone", 1.0f);
float* const g_poseDownTimerVar       = Vars::getFloat("stand-delay-from-prone", 1.0f);
float* const g_poseUpTimerBVar        = Vars::getFloat("prone-delay-from-stand", 1.0f);
float* const g_sprintRechargeDelayAfterJumpVar =
    Vars::getFloat("sprint-recharge-delay-after-jump", 1.0f);
float* const g_poseUpTimerCVar        = Vars::getFloat("fire-delay-from-prone", 0.6f);
float* const g_cameraFollowProneVar   = Vars::getFloat("camera-movement-speed-on-prone", 0.5f);
float* const g_cameraFollowCrouchVar  = Vars::getFloat("camera-movement-speed-on-crouch", 0.5f);
float* const g_cameraFollowDefaultVar = Vars::getFloat("camera-movement-speed-on-stand", 0.5f);

Vec3 lookMaxAngleDefault()
/* RECON: unverified */ {
    Vec3 v; v.x = 40.0f; v.y = 85.0f; v.z = 0.0f;     
    return v;
}
Vec3* const g_lookAngleLimitsVar = Vars::getVec3("soldier-lookMaxAngle", lookMaxAngleDefault());
float* const g_soldierStandingHeightVar =
    Vars::getFloat("coll-soldier-stand-height", 1.7f);                         
float* const g_soldierRadiusVar =
    Vars::getFloat("coll-soldier-radius", 0.25f);
 
 
} } } } namespace {
float* const g_manDownHeadInterpolateSpeed = dice::hfe::Vars::getFloat("soldier-mandown-speed", 3.0f); // [CHOSEN, not recovered] variable name and default not proven
float* const g_manDownRotInterpolateSpeed = dice::hfe::Vars::getFloat("soldier-mandown-rotspeed", 1.4f); // [CHOSEN, not recovered] variable name and default not proven
} namespace dice { namespace hfe { namespace world { namespace {

 
float g_poseTransitionTableStorage[49];               
float g_soldierSpeedsStorage[7];

struct SoldierTuningTableFill
{
    SoldierTuningTableFill()
    /* RECON: unverified */ {
         
         
        static const struct { const char* name; float fallback; } kPose[42] = {
            {"pose-crawl-crouch",0.5f},{"pose-crawl-walk",0.5f},{"pose-crawl-run",0.5f},{"pose-crawl-sprint",0.5f},{"pose-crawl-swim",0.5f},{"pose-crawl-swimCrawl",0.5f},
            {"pose-crouch-crawl",0.5f},{"pose-crouch-walk",0.25f},{"pose-crouch-run",0.25f},{"pose-crouch-sprint",0.25f},{"pose-crouch-swim",0.5f},{"pose-crouch-swimCrawl",0.5f},
            {"pose-walk-crawl",0.5f},{"pose-walk-crouch",0.25f},{"pose-walk-run",0.25f},{"pose-walk-sprint",0.25f},{"pose-walk-swim",0.5f},{"pose-walk-swimCrawl",0.5f},
            {"pose-run-crawl",0.5f},{"pose-run-crouch",0.25f},{"pose-run-walk",0.25f},{"pose-run-sprint",0.25f},{"pose-run-swim",0.5f},{"pose-run-swimCrawl",0.5f},
            {"pose-sprint-crawl",0.5f},{"pose-sprint-crouch",0.25f},{"pose-sprint-walk",0.25f},{"pose-sprint-run",0.25f},{"pose-sprint-swim",0.5f},{"pose-sprint-swimCrawl",0.5f},
             
            {"pose-sprint-crawl",0.5f},{"pose-sprint-crouch",0.5f},{"pose-sprint-walk",0.5f},{"pose-sprint-run",0.5f},{"pose-sprint-swim",0.5f},{"pose-sprint-swimCrawl",0.5f},
            {"pose-sprint-crawl",0.5f},{"pose-sprint-crouch",0.5f},{"pose-sprint-walk",0.5f},{"pose-sprint-run",0.5f},{"pose-sprint-swim",0.5f},{"pose-sprint-swimCrawl",0.5f},
        };
        int var = 0;
        for (int row = 0; row < 7; ++row)
            for (int col = 0; col < 7; ++col)
            {
                if (row == col)
                    continue;                         
                g_poseTransitionTableStorage[7 * row + col] =
                    *Vars::getFloat(kPose[var].name, kPose[var].fallback);
                ++var;
            }

         
        g_soldierSpeedsStorage[0] = *g_crawlSpeedVar;
        g_soldierSpeedsStorage[1] = *g_crouchSpeedVar;
        g_soldierSpeedsStorage[2] = *g_walkSpeedVar;
        g_soldierSpeedsStorage[3] = *g_runSpeedVar;
        g_soldierSpeedsStorage[4] = *g_sprintSpeedVar;
        g_soldierSpeedsStorage[5] = *g_swimSpeedVar;
        g_soldierSpeedsStorage[6] = *g_swimCrawlSpeedVar;
    }
} g_soldierTuningTableFill;

}  

 
 
const float& g_proneWaterClearance = *g_proneWaterClearanceVar;    
const float& g_poseUpTimerA        = *g_poseUpTimerAVar;           
const float& g_poseDownTimer       = *g_poseDownTimerVar;          
const float& g_poseUpTimerB        = *g_poseUpTimerBVar;           
const float& g_poseUpTimerC        = *g_poseUpTimerCVar;           
const float& g_inputPressRate      = *g_inputPressRateVar;         
const float& g_inputReleaseRate    = *g_inputReleaseRateVar;       
const float& g_soldierTimeToEnableWeapon =
    *g_soldierTimeToEnableWeaponVar;                                
const float& g_speedToVelocity     = *g_speedToVelocityVar;        
const float& g_jumpFactor          = *g_jumpFactorVar;             
const float& g_jumpLengthFactor    = *g_jumpLengthFactorVar;       
const float& g_skydiveSpeed        = *g_skydiveSpeedVar;           
const float& g_lookFactorX         = *g_lookFactorXVar;             
const float& g_lookFactorY         = *g_lookFactorYVar;             
const float& g_jumpSpeedFactor     = *g_jumpSpeedFactorVar;        
const float& g_fireDelayAfterJump  = *g_fireDelayAfterJumpVar;     
const float& g_proneDelayAfterJump = *g_proneDelayAfterJumpVar;    
const float& g_sprintRechargeDelayAfterJump =
    *g_sprintRechargeDelayAfterJumpVar;                             
 
const float* const g_lookAngleLimits = &g_lookAngleLimitsVar->x;   
const float& g_soldierStandingHeight = *g_soldierStandingHeightVar;  
 
static const float& g_soldierRadius  = *g_soldierRadiusVar;          
const float& g_cameraFollowProne   = *g_cameraFollowProneVar;      
const float& g_cameraFollowCrouch  = *g_cameraFollowCrouchVar;     
const float& g_cameraFollowDefault = *g_cameraFollowDefaultVar;    
const float& g_maxTurnRatePerTick  = *g_maxTurnRatePerTickVar;     
const float* const g_soldierSpeeds        = g_soldierSpeedsStorage;         
const float* const g_poseTransitionTable  = g_poseTransitionTableStorage;   

namespace {

 
inline bool  weaponHasRecoil(void* w)      /* RECON: unverified */ { return static_cast<IWeaponObject*>(w)->getHasRecoilForce(); }
inline float weaponGetPitchRecoil(void* w) /* RECON: unverified */ { return static_cast<IWeaponObject*>(w)->getPitchRecoil(); }
inline float weaponGetYawRecoil(void* w)   /* RECON: unverified */ { return static_cast<IWeaponObject*>(w)->getYawRecoil(); }
inline bool  weaponIsZoomed(void* w)       /* RECON: unverified */ { return static_cast<IWeaponObject*>(w)->getZoom() != 0; }
inline float weaponSpeedMod(void* w)       /* RECON: unverified */ { return static_cast<IWeaponObject*>(w)->getMouseSpeedMod(); }

 
 
 

 

 
 
inline PointPhysicsNode* soldierPhysicsNode(IObject* o)
/* RECON: unverified */ {
    return static_cast<PointPhysicsNode*>(static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(o)));
}
inline SoldierResponsePhysics* soldierResponsePhysics(IObject* o)
/* RECON: unverified */ {
    return static_cast<SoldierResponsePhysics*>(static_cast<IResponsePhysics*>(
        object_detail::LayoutAccess::responsePhysics(o)));
}

 
inline float conditionAxis(float v)
/* RECON: unverified */ {
    if (v < -1.0f)      v = -1.0f;
    else if (v > 1.0f)  v =  1.0f;

    const float sign = (v > 0.0f) ? 1.0f : ((v < 0.0f) ? -1.0f : 0.0f);
    float out = sign * (v * v);
    if (fabsf(out) < 0.001f)
        out = 0.0f;
    return out;
}

 
 
inline float deadzoneAction(float v)
/* RECON: unverified */ {
    return (fabsf(v) < 0.001f) ? 0.0f : v;
}

 
 
inline float mappedInput(const io::PlayerInput& in, int index)
/* RECON: unverified */ {
    return ((in.mappingFlags >> index) & 1ull) ? in.inputs[index] : 0.0f;
}

 
 
 
inline Vec3 normalisedXZ(float x, float z)
/* RECON: unverified */ {
    Vec3 v; v.x = x; v.y = 0.0f; v.z = z;
    const float lenSq = x * x + z * z;
    if (fabsf(lenSq - 1.0f) >= 1.1920929e-7f)
    {
        if (fabsf(lenSq) >= 1.1920929e-7f)
        {
            const float inv = 1.0f / sqrtf(lenSq);
            v.x *= inv; v.z *= inv;
        }
        else { v.x = 0.0f; v.z = 0.0f; }
    }
    return v;
}


 
void  sprintStateSetStamina(SprintState* state, float stamina);

 
void  skeletonClearAllIk(anim::Skeleton* skeleton) /* RECON: unverified */ { skeleton->clearAllIk(); }


 
 
inline bool weaponObjectCanBeRefilled(IWeaponObject* w)         /* RECON: unverified */ { return w->canBeRefilled(); }
inline int  weaponObjectGetAmmoInMag(IWeaponObject* w, int mag) /* RECON: unverified */ { return w->getAmmoInMag(static_cast<unsigned int>(mag)); }
inline int  weaponObjectGetMaxNrOfMags(IWeaponObject* w)        /* RECON: unverified */ { return w->getMaxNrOfMags(); }
inline int  weaponObjectGetCurrentNrOfMags(IWeaponObject* w)    /* RECON: unverified */ { return w->getCurrentNrOfMags(); }
inline int  weaponObjectGetMagSize(IWeaponObject* w)            /* RECON: unverified */ { return w->getMagSize(); }


 
 
void cameraObjectSetViewMode(ICameraObject* camera, CameraViewMode mode, IObject* object, bool reset)
/* RECON: unverified */ {
    camera->setViewMode(mode, object, reset);
}

 
 
inline io::PlayerInputMap weaponObjectGetFireInput(IWeaponObject* w) /* RECON: unverified */ { return w->getFireInput(); }

 
anim::IAnimationSystem* animationSystemCreateInstance(void* animationSystemTemplate)  
/* RECON: unverified */ {
    return static_cast<anim::AnimationSystemTemplate*>(animationSystemTemplate)->makeInstance();
}

 
 
#if defined(_MSC_VER)
void geometrySlot10(void* geometry, float fov)
/* RECON: unverified */ {
    typedef void(__thiscall* SetFovFn)(void*, float);
    ((SetFovFn)(
        (*reinterpret_cast<void***>(geometry))[0x10 / 4]))(geometry, fov);
}

void geometrySlotD8(void* geometry, bool flag)
/* RECON: unverified */ {
    typedef void(__thiscall* Fn)(void*, unsigned int);
    ((Fn)(
        (*reinterpret_cast<void***>(geometry))[0xD4 / 4]))(
            geometry, flag ? 1u : 0u);
}
#else
 
void geometrySlot10(void* geometry, float fov) /* RECON: unverified */ { geometry_part::setFov(geometry, fov); }
void geometrySlotD8(void* geometry, bool flag) /* RECON: unverified */ { geometry_part::setFirstPerson(geometry, flag ? 1u : 0u); }
#endif

 
void* animationSystemManagerGet(const std::string& name)
/* RECON: unverified */ {
    return anim::animationSystemTemplateManager->load(name);
}
void  animationSystemManagerRelease(void* systemTemplate)
/* RECON: unverified */ {
    anim::animationSystemTemplateManager->release(
        static_cast<anim::AnimationSystemTemplate*>(systemTemplate));
}

 
#if defined(_MSC_VER)
void geometrySetBoneTransforms(void* geometry, const Mat4* transforms, int boneCount)   
/* RECON: unverified */ {
    typedef void(__thiscall* SetBonesFn)(void*, const Mat4*, unsigned int);
    ((SetBonesFn)(
        (*reinterpret_cast<void***>(geometry))[0x54 / 4]))(
            geometry, transforms, static_cast<unsigned int>(boneCount));
}

void geometrySlot7C(void* geometry, int a)                                              
/* RECON: unverified */ {
    typedef void*(__thiscall* SetLodFn)(void*, int);
    ((SetLodFn)(
        (*reinterpret_cast<void***>(geometry))[0x78 / 4]))(geometry, a);
}
#else
void geometrySetBoneTransforms(void* geometry, const Mat4* transforms, int boneCount)
/* RECON: unverified */ { geometry_part::setBoneTransforms(geometry, transforms, boneCount); }                  
void geometrySlot7C(void* geometry, int a) /* RECON: unverified */ { geometry_part::setLod(geometry, a); }     
#endif

 
inline bool aiConnectionIsUp()
/* RECON: unverified */ {
    return ai::g_aiInstance != 0 && ai::aiInstance()->isBotsGame();
}

 
 
 
 
struct SoldierAiSeatPayload
{
    void* aiObject;          
    void* otherAiObject;     
    int   team;              
    int   id;                
    int   trailing;          
};
 
struct SoldierAiPlayerPayload
{
    void* aiObject;          
    int   playerId;          
};
#if defined(_M_IX86)


#endif

 
 
inline ArmorGLComp* objectArmorComp(IObject* object)
/* RECON: unverified */ {
    return static_cast<ArmorGLComp*>(object_detail::LayoutAccess::armorComponent(object));
}

 
void gameCallForSpecialist(IPlayer* player, HudNodeTypes specialist)
/* RECON: unverified */ {
    game->callForSpecialist(player, specialist);
}

 
 
 
float g_soldierLookIdleTimeSource  = 0.0f;    

}  

 
Soldier::Soldier(const SoldierTemplate* objectTemplate)
    : Bundle(reinterpret_cast<const BundleTemplate*>(objectTemplate))
    , m_refCount(1)
    , m_soldierTemplate(objectTemplate)
    , m_occupyingPlayerWeak() // [CHOSEN, not recovered] default constructor clears the same pointer
    , m_weapon1(0)
    , m_weapon2(0)
    , m_isOccupied(false)
    , m_team(0)
    , m_activeItemIndex(0)
    , m_kit(0)
    , m_kitBeingPickedUp(0)
    , m_usedVehicleWeak(0)
    , m_refBlock1D8(0)
    , m_hitByVehicleSpeedTicks(0)
    , m_dword1EC(0)
    , m_facingDegrees(0.0f)
    , m_smoothedStrafe(0.0f)
    , m_smoothedForward(0.0f)
    , m_pose(0)
    , m_requestedPose(0)
    , m_lookUpDownAngle(0.0f)
    , m_cameraPitch(0.0f)
    , m_lookLeftRightAngle(0.0f)
    , m_cameraYaw(0.0f)
    , m_float214(0)
    , m_poseInputLatch(0)
    , m_voiceSound(0)
    , m_ragDoll(0)
    , m_dword224(0)
    , m_timeToEnableWeapon(0.0f)
    , m_helmetTime(0.0f)
    , m_float230(0.0f)
    , m_soldierLookIdleTime(0.0f)
    , m_explosionForceTime(0.0f)
    , m_animSkeleton(0)
    , m_animationSystem1P(0)
    , m_collisionSkeleton(0)
    , m_float274(0.0f)
    , m_float278(0.0f)
    , m_byte27C(false)
    , m_byte27D(false)
    , m_inverseKinematicDisabled(false)
    , m_characterMode(0)
    , m_isSwimming(false)
    , m_soldierSpeedIndex(0)
    , m_poseChangeProgress(0.0f)
    , m_poseChangeDuration(0.0f)
    , m_soldierSpeed(0.0f)
    , m_isManDown(0)
    , m_soldierSound(0)
    , m_isSkyDiving(false)
    , m_lastContactMaterial(0)
    , m_medicCalled(0)
    , m_float2C8(0.0f)
    , m_currentAbility(0.0f)
    , m_dword2D0(0)
    , m_dword2D4(0)
    , m_ladderId(0)
    , m_ziplineId(0)
    , m_grapplingHookId(0)
    , m_readyToClimbTime(0.0f)
    , m_byte315(false)
    , m_float318(0.0f)
    , m_float324(0.0f)
    , m_float330(0.0f)
    , m_byte37C(false)
    , m_deployAnimationActive(false)
    , m_deployAnimationTimer(0.0f)
    , m_byte384(false)
    , m_byte385(false)
    , m_dword388(0)
    , m_weaponStowed(false)
    , m_byte38D(false)
    , m_ammoStatus(0)
    , m_inputSuppressTimer(0.0f)
    , m_byte398(false)
    , m_byte399(false)
    , m_fireDelayAfterJump(0.0f)
    , m_float3B4(0.0f)
/* RECON: different 33:25404 33:29155 */ {
    new (&m_dword2D8) std::vector<Vec3>(); // [CHOSEN, not recovered] three words used as vector storage
    m_activeWeapons[0] = 0;
    m_activeWeapons[1] = 0;
    m_activeWeapons[2] = 0;

    m_hitByVehicleSpeed.x = 0.0f;
    m_hitByVehicleSpeed.y = 0.0f;
    m_hitByVehicleSpeed.z = 0.0f;

    m_headPosition.x = 0.0f;
    m_headPosition.y = 0.0f;
    m_headPosition.z = 0.0f;

    m_explosionForce.x = 0.0f;
    m_explosionForce.y = 0.0f;
    m_explosionForce.z = 0.0f;

    m_animationSystem3P = 0;
    m_ikObject = 0;
    m_ikTemplateComponent = 0;
    m_dword26C = 0;
    m_dword270 = 0;
    for (int i = 0; i < 5; ++i)  m_byte27F[i] = false;
    m_cameraSpringDisplacement.x = 0.0f;
    m_cameraSpringDisplacement.y = 0.0f;
    m_cameraSpringDisplacement.z = 0.0f;
    m_yawDeltaThisTick = 0.0f;
    m_pitchDeltaThisTick = 0.0f;
    m_dword29C = 0;
    for (int i = 0; i < 2; ++i)  m_float31C[i] = 0.0f;
    for (int i = 0; i < 2; ++i)  m_float328[i] = 0.0f;
    for (int i = 0; i < 2; ++i)  m_float334[i] = 0.0f;
    for (int i = 0; i < 5; ++i)  m_poseTimers[i] = 0.0f;

     
     
    for (int i = 0; i < 16; ++i)
        m_mat33C.m[i] = 0.0f;
    m_mat33C.m[0]  = 1.0f;
    m_mat33C.m[5]  = 1.0f;
    m_mat33C.m[10] = 1.0f;
    m_mat33C.m[15] = 1.0f;


     
    m_playerControlObjects.insert(std::make_pair(
        0, static_cast<IPlayerControlObject*>(
               const_cast<Soldier*>(this)->queryInterface(IID_IPlayerControlObject))));

    Object::updateFlags(0x3800u, 0u);             

     
     
    m_itemObjects.assign(static_cast<size_t>(m_soldierTemplate->getInventorySize()),
                         static_cast<IObject*>(0));

     
    m_soldierSound = new SoldierSound(this);       

    m_soldierTemplate->resolveTemplateCache();
    initAnimation();                              
#if !DEDICATED
     
     
     
     
    if (getOccupingPlayer() == playerManager->getLocalHumanPlayer())          
        applyHapticProfile(static_cast<IHapticSettings*>(g_hapticSettings), HapticProfileSoldier);
#endif
    resetInstance();                              
}

 
 
 

 
static inline IResponsePhysics* getResponsePhysics(IObject* object)
/* RECON: unverified */ {
    return static_cast<IResponsePhysics*>(
        object->queryComponent(IID_IResponsePhysics, IID_IResponsePhysics));
}

void disablePhysicsOnSoldier(IObject* object)
/* RECON: different 33:15070 */ {
    typedef object_detail::LayoutAccess L;

    if (L::objectTemplate(object)->getClassID() == CID_SoldierTemplate)
    {
        Soldier* const soldier = static_cast<Soldier*>(object);
        soldier->m_smoothedForward = 0.0f;            
        soldier->m_smoothedStrafe  = 0.0f;            
    }
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(object));    
    if (node)
        node->setHasSeparatePhysicsUpdate(true);      
    IResponsePhysics* response = getResponsePhysics(object);
    if (response)
    {
        response->addToCollisionGroup(3);             
        Vec3 zero; zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
        response->setSurfacePositionalSpeed(zero);    
    }
    for (IObject* child = const_cast<IObject*>(object->getChild());
         child; child = child->getSibling())
        disablePhysicsOnSoldier(child);
}

void reenablePhysicsOnSoldier(IObject* object)
/* RECON: different 33:44148 */ {
    typedef object_detail::LayoutAccess L;

    IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(object));    
    if (node)
        node->setHasSeparatePhysicsUpdate(false);     
    IResponsePhysics* const response = static_cast<IResponsePhysics*>(
        object->queryComponent(IID_IResponsePhysics, IID_IResponsePhysics));
    if (response)
    {
        response->removeFromCollisionGroup(3);        
        Vec3 zero; zero.x = 0.0f; zero.y = 0.0f; zero.z = 0.0f;
        response->setSurfacePositionalSpeed(zero);    
    }
    for (IObject* child = const_cast<IObject*>(object->getChild());
         child; child = child->getSibling())
        reenablePhysicsOnSoldier(child);
}

 
 
 
void Soldier::disableCachedObject()
/* RECON: different 33:57571 */ {
    if (getUsedVehicle())
        abort();
    dropKit();
    if (m_kit)
        abort();

    resetInstance();                              
    reenablePhysicsOnSoldier(this);               
    SimpleObject::disableCachedObject();
}

 
void Soldier::enableCachedObject()
{
    SimpleObject::aiObjectCreate();
    hfe::ai::IAIObject* const aiObject =
        static_cast<hfe::ai::IAIObject*>(object_detail::LayoutAccess::aiObject(this));

    Bundle::enableCachedObject();

    if (aiObject)
        aiObject->init();

    gameLogic->addPco(this);
    setSprintStamina(1.0f);
}

 
 
void Soldier::init()
{
    char debugText[336];
    (void)debugText;

    SimpleObject::aiObjectCreate();

    hfe::ai::IAIObject* const aiObject = static_cast<hfe::ai::IAIObject*>(
        object_detail::LayoutAccess::aiObject(this));                    
    if (aiObject)
        aiObject->lockInit();

    Bundle::init();

    findCameras(this, getPcoId(), m_ownCameras);
    findPlayerInputObjects(this, m_playerInputs, true);

    if (getParent())
        postInitCameras(this);

    gameLogic->addPco(this);                                             
    m_medicCalled = 0;

    if (aiObject)
    {
        aiObject->unlockInit();
        aiObject->init();
    }
}

 
void Soldier::destroy(bool force)
{
    resetInstance();                              
    SimpleObject::destroy(force);
}

 
 
void Soldier::removeChild(IObject* child)
{
    Object::removeChild(child);
}

void Soldier::initNetworkableComp()
/* RECON: different 33:61681 */ {
    const IObjectTemplate* t = getTemplate();
    if (!t)
        return;

    if (t->getNetworkableInfo().empty())
        abort();

    if (!t->getNetworkableInfo().empty())
        setNetworkableComp(this, CID_SoldierNetworkable);
}

 
void Soldier::addRef()
{
    ++m_refCount;
}

 
int Soldier::getRef()
{
    return m_refCount;
}

 
 
int Soldier::release()
/* RECON: different 33:63599 */ {
    const int remaining = --m_refCount;
    if (remaining == 0)
        delete this;
    return remaining;
}

 
void* Soldier::queryInterface(unsigned int classId) const
/* RECON: different 33:51861 */ {
    Soldier* self = const_cast<Soldier*>(this);
    if (classId == IID_IBase || classId == IID_IObject)
        return static_cast<IObject*>(self);
    if (classId == IID_ISoldier)
        return static_cast<ISoldier*>(self);
    if (classId == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    if (classId == IID_IItemContainerObject)
        return static_cast<IItemContainerObject*>(self);
    return classId == IID_IPlayerControlObject ? static_cast<IPlayerControlObject*>(self) : 0;
}


 
 
void Soldier::exit()
/* RECON: different 33:12774 */ {
    m_isOccupied = false;                                                     
    if (m_ragDoll)                                                            
    {
        m_ragDoll->setIsClient(false);
#if !DEDICATED
         
        if (isDedicated())
#endif
        m_ragDoll->m_exited = true;                                         
    }
    stopTinnitus();

    if (aiConnectionIsUp() && getOccupingPlayer())
    {
        SoldierAiSeatPayload payload;
        payload.aiObject = object_detail::LayoutAccess::aiObject(this);       
        payload.otherAiObject = 0;
        payload.team = getOccupingPlayer()->getTeam();                        
        payload.id = getOccupingPlayer()->getId();                            
        payload.trailing = 0;                                                 
        eventManager->postEvent(ECAI, 2, &payload, 0.0f);                    
    }

    if (getOccupingPlayer())
        getOccupingPlayer()->setVehicle(0, -1);                               

    setOccupyingPlayerWeak(0);                                                
    purgePortalPassingObject();
}

 
 
 
void Soldier::exitPlayer()
/* RECON: different 33:37002 */ {
    typedef object_detail::LayoutAccess L;

    Kit* const kit = m_kit;                                                   
    const bool dropped = dropKit();
    if (kit && (L::parent(this) || !dropped))                                 
    {
        if (gameLogic->isServer())                                            
            objectManager->postMessage(kit, static_cast<TemplateMessage>(29), 0.0f);    
        kit->updateFlags(0u, 2u);                                             
    }

    m_isOccupied = false;                                                     
    if (m_ragDoll)                                                            
    {
        m_ragDoll->setIsClient(false);
#if !DEDICATED
         
        if (isDedicated())
#endif
        m_ragDoll->m_exited = true;
    }
    stopTinnitus();

    static_cast<IArmorGLComp*>(getArmorComponent())->fullDestroy();           
    sendMessageToItem(m_activeItemIndex, static_cast<TemplateMessage>(24), getOccupingPlayer(), false);
    setCharacterMode(1);

    if (getOccupingPlayer())
    {
        getOccupingPlayer()->setVehicle(0, -1);                               
        getOccupingPlayer()->setIsManDown(false);                             
    }

    setOccupyingPlayerWeak(0);                                                
    purgePortalPassingObject();
}

 
 
static inline IPlayerControlObject* findPcoInParents(IObject* o)
/* RECON: unverified */ {
    for (; o; o = object_detail::LayoutAccess::parent(o))
    {
        IPlayerControlObject* const p = static_cast<IPlayerControlObject*>(
            o->queryInterface(IID_IPlayerControlObject));
        if (p)
            return p;
    }
    return 0;
}

static inline void releaseWeakBlock(void* block)
/* RECON: unverified */ {
    if (!block)
        return;
    int* const count = static_cast<int*>(block);
    if (--*count == 0)
        operator delete(block);
}

static inline void assignWeakBlock(void*& dst, void* const& src)
/* RECON: unverified */ {
    releaseWeakBlock(dst);
    dst = src;
}

void Soldier::onExit()
/* RECON: different 33:10672 */ {
    typedef object_detail::LayoutAccess L;

    if (m_collisionSkeleton)                                                  
        m_collisionSkeleton->clearAllIk();

    if (m_kit)                                                                
    {
        const WeakPtr<IObject>::Ctrl* const weak = static_cast<const WeakPtr<IObject>::Ctrl*>(m_usedVehicleWeak);
        IObject* const used = weak ? weak->target : 0;
        if (used)
        {
            IObject* const root = getRootParent(used);
            IPlayerControlObject* const pco = findPcoInParents(root);
#if !DEDICATED
             
             
            if (!isDedicated() && L::abilityGLComponent(used)
                && findOwningPlayerControlObject(used))
            {
                const std::map<int, IPlayerControlObject*> pcos(*pco->getPcos());
                hudManager->getMap()->removeVehicleRadar(root);
            }
#endif
            const std::string& rootName = L::objectTemplate(root)->getName();    
            if (pco)
            {
                std::vector<std::pair<std::string, VehicleMod> >* const mods = m_kit->getKitVehicleMods();
                for (unsigned int i = 0; i < mods->size(); ++i)
                {
                    if ((*mods)[i].first == rootName)
                        pco->removeVehicleMod((*mods)[i].second);             
                }
            }
        }
    }

    void* empty = 0;
    assignWeakBlock(m_usedVehicleWeak, empty);
    releaseWeakBlock(empty);

    m_ikObject = 0;                                                           
    m_ikTemplateComponent = 0;                                                
    m_inverseKinematicDisabled = false;                                       
    m_lookLeftRightAngle = 0.0f;                                              
    m_byte38D = false;                                                        
    updateWeaponIsActiveState();
#if !DEDICATED
     
     
     
    if (getOccupingPlayer() && getOccupingPlayer() == playerManager->getLocalHumanPlayer())    
        applyHapticProfile(static_cast<IHapticSettings*>(g_hapticSettings), HapticProfileSoldier);
#endif
}

 
const std::vector<int>* Soldier::getPcoPosId()
/* RECON: different 33:37542 */ {
    static std::vector<int> dummy(0u, 0);
    return &dummy;
}

 
 
 
ICameraObject* Soldier::getActiveCamera()
{
    ICameraObject* commander = getCommanderCameraForPlayer(getOccupingPlayer());
    if (commander)
        return commander;
    return m_ownCameras.begin()->second;
}

 
 
ICameraObject* Soldier::getSoldierCamera()
{
    return m_ownCameras.begin()->second;
}

 

 
 
const Vec3& Soldier::getNameTagOffset()          { return m_soldierTemplate->getNameTagOffset(); }

const Vec3& Soldier::getRidingWithOffset()       { return m_soldierTemplate->getRidingWithOffset(); }

 
float Soldier::getRidingWithDistMod()            { return m_soldierTemplate->getRidingWithDistMod(); }
const std::string& Soldier::getSoundFilter() const /* RECON: different 33:17315 */ { return m_soldierTemplate->getSoundFilter(); }

 
void Soldier::addPlayerInputObject(IObject* object)
/* RECON: different 33:27044 */ {
    std::list<IObject*>::const_iterator it;
    it = m_playerInputs.begin();
    for (; it != m_playerInputs.end(); ++it)
    {
        if (*it == object)
            return;
    }
    m_playerInputs.insert(m_playerInputs.end(), object);
}
void Soldier::removePlayerInputObject(IObject* object)
{
    std::list<IObject*>::iterator it(0);
    for (it = m_playerInputs.begin(); it != m_playerInputs.end(); ++it)
    {
        if (*it == object)
        {
            m_playerInputs.erase(it);
            return;
        }
    }
}

int  Soldier::getItemContainerType() const       { return m_soldierTemplate->getItemContainerType(); }
bool  Soldier::getIsSprinting() const            /* RECON: different 33:15437 */ { return m_sprintState.m_isSprinting; }

 
void  Soldier::setIsSprinting(bool sprinting)    /* RECON: different 33:21500 */ { m_sprintState.m_isSprinting = sprinting; }

 
void Soldier::stopTinnitus()
{
    if (getOccupingPlayer() == playerManager->getLocalHumanPlayer())          
    {
        g_bfSound->stopTinnitus();                                            
        eventManager->postEvent(ECGameLogic, 13, g_bfSound->getTinnitusSetup(), 0.0f);    
    }
}

void Soldier::stopDrowningSound()
{
    m_soldierSound->stopDrowningSound();
}

 
 
 
IPlayer* Soldier::getOccupingPlayer() const
{
    const WeakPtr<IPlayer>::Ctrl* block = m_occupyingPlayerWeak.m_ctrl; // [CHOSEN, not recovered] read the same control pointer
    if (!block)
        return 0;
    return block->target;
}

bool Soldier::isOccupied() const                 { return m_isOccupied; }
int  Soldier::getPcoId() const                   { return 0; }

 
void Soldier::setPcoId(int)                      { }

 
std::map<int, ICameraObject*>* Soldier::getCameras()      { return &m_ownCameras; }

std::map<int, ICameraObject*>* Soldier::getOwnCameras()   { return &m_ownCameras; }
void Soldier::nextCamera()                       { }

 
void Soldier::setActiveCamera(int)               { }
std::map<int, IPlayerControlObject*>* Soldier::getPcos()  { return &m_playerControlObjects; }
void* Soldier::getWeapons()                      { return &m_weaponVec; }

IObject* Soldier::getActiveWeapon(int index) const
{
    return m_activeWeapons[index];
}
void* Soldier::getWeapons(int index)             { return &m_weapons[index]; }
IObject* Soldier::getUsedVehicle() const
{
    const WeakPtr<IObject>::Ctrl* block = static_cast<const WeakPtr<IObject>::Ctrl*>(m_usedVehicleWeak);
    if (!block)
        return 0;
    return block->target;
}

 
 
 
int  Soldier::getActiveItemIndex()               { return m_activeItemIndex; }

 
void Soldier::toggleOnWeaponLock(IObject*)       { }
int  Soldier::getSubPos()                        { return 0; }

 
int  Soldier::getSonarPos()                      { return 0; }
int  Soldier::getArtPos()                        { return 0; }
void Soldier::setTeam(int team)                  { m_team = team; }
int  Soldier::getTeam()                          { return m_team; }

 
 
void Soldier::setDefaultTeam(int)                { }
void Soldier::setTimeToLiveUnused(float)         { }
void Soldier::setObjectSpawnerId(int)            { }
int  Soldier::getObjectSpawnerId() const         { return -1; }
void Soldier::setObjectSpawnerHolding(bool)      { }

 
 
bool Soldier::getObjectSpawnerHolding() const    { return false; }
void Soldier::addVehicleMod(VehicleMod)          { }
void Soldier::removeVehicleMod(VehicleMod)       { }

 
 
int  Soldier::getVehicleMod(VehicleMod)          { return 0; }
float Soldier::getSprintFactor()                 /* RECON: unverified */ { return 0.0f; }

 
float Soldier::getShakeFactor() const            { return 1.0f; }
float Soldier::getSprintStamina() const
{
    const SprintState* state = &m_sprintState;
    return state->m_stamina;
}
void Soldier::setSprintStamina(float stamina)
{
    m_sprintState.setStamina(stamina);
}

static inline void setDissipationFactor(SprintState& state, float f)
/* RECON: unverified */ {
    state.m_staminaDissipationFactor = f;
}

void Soldier::setSprintStaminaDissipationFactor(float f)
{ setDissipationFactor(m_sprintState, f); }

void hackSetFov(IObject* object, float fov, bool once)
/* RECON: different 33:51101 */ {
    typedef object_detail::LayoutAccess L;

    while (object)
    {
        if (void* const geometry = L::geometry(object))                       
        {
            geometrySlot10(geometry, fov);                                   
            geometrySlotD8(L::geometry(object), fov > -1.0f);                 
        }
        hackSetFov(object->getChild(), fov, false);                           
        if (once)
            break;
        once = false;
        object = L::sibling(object);                                          
    }
}

 
 
 
void Soldier::resetWeaponAnimations()
/* RECON: different 33:49609 */ {
    typedef object_detail::LayoutAccess L;

    IObject* const item = getItem(m_activeItemIndex);                         
    if (!item)
        return;
    hackSetFov(item, -1.0f, true);
    if (void* const geometry = L::geometry(item))                             
        geometrySetBoneTransforms(geometry, 0, 0);                            
}

 
}
}
}

namespace {
const float& g_soldierLookAroundX = dice::hfe::world::g_lookFactorX;
const float& g_soldierLookAroundY = dice::hfe::world::g_lookFactorY;
}

namespace dice {
namespace hfe {
namespace world {

void Soldier::increaseSoldierCameraTransformation(float dx, float dy)
/* RECON: different 33:67864 */ {
    const float mod = getMouseSpeedMod();
#if DEDICATED && !defined(_MSC_VER)
    
     
    m_cameraYaw=soldier_arithmetic::cameraAngle(dx,mod,g_soldierLookAroundX,m_cameraYaw);
    m_cameraPitch=soldier_arithmetic::cameraAngle(mod,dy,g_soldierLookAroundY,m_cameraPitch);
#else
    m_cameraYaw   += dx * mod * g_soldierLookAroundX;
    m_cameraPitch += mod * dy * g_soldierLookAroundY;
#endif
    updateCameraTransformation();
}

void Soldier::setLadderId(unsigned int id)
{
    m_ladderId = id;
    m_isSwimming = false;
    updateWeaponIsActiveState();
}
IObject* Soldier::getItem(int index)
{
    if (index <= 0 || index >= (int)m_itemObjects.size())
        return 0;
    return m_itemObjects[index];
}

 
void Soldier::handlePickupOnItem(IPlayer* player, IObject* item)
{
    if (item->getTemplate()->getClassID() == CID_KitTemplate)
        pickupKit(player, item);                              
}

 
 
void Soldier::handleDropOnItem(IPlayer*, IObject* item)
{
    if (!item || item->getTemplate()->getClassID() == CID_KitTemplate)
        dropKit();
}

bool Soldier::testIfValidTransformation(SoldierPose pose, const Mat4& transform, bool flag)
{
    const int saved = m_pose;
    m_pose = static_cast<int>(pose);
    IResponsePhysics* const responsePhysics = static_cast<IResponsePhysics*>(
        object_detail::LayoutAccess::responsePhysics(this));
    const bool ok = responsePhysics->testIfValidTransformation(transform, flag);
    m_pose = saved;
    return ok;
}

 
 
bool Soldier::isNotFireingOrHaveRecoil()         { return true; }

void Soldier::bulletFlyBy(IObject* projectile, const Vec3& at, const Vec3&)
{
    SoldierSound* const sound = m_soldierSound;
    sound->bulletFlyBy(projectile->getMaterial(), at);
}
int Soldier::getKitType() const
{
    if (m_kit)
        return m_kit->getType();                              
    return 13;
}
float Soldier::getSoldierRadius() const          /* RECON: different 33:12725 */ { return g_soldierRadius; }
float Soldier::getStandingHeight() const         /* RECON: different 33:13308 */ { return g_soldierStandingHeight; }

 
 
const Vec3& Soldier::getPoseCameraPosition(int pose) const
/* RECON: different 33:51450 */ {
    if (pose > 3)
        abort();
    return m_soldierTemplate->getPoseCameraPosition(pose);
}

 
float Soldier::getNormalizedUnderwaterTime() const { return 1.0f; }

int  Soldier::getAmmoStatus()                    { return m_ammoStatus; }

 
void Soldier::setAmmoStatus(int status)          { m_ammoStatus = status; }

SoldierPose Soldier::getPose() const             { return static_cast<SoldierPose>(m_pose); }

 
 
 
 
 
SoldierPose Soldier::getRequestedPose() const    { return static_cast<SoldierPose>(m_requestedPose); }

 
void Soldier::setRequestedPose(SoldierPose pose) { m_requestedPose = static_cast<int>(pose); }
bool Soldier::getIsNewPoseRequested() const      { return m_pose != m_requestedPose; }
Kit* Soldier::getKit()                           { return m_kit; }

 
int Soldier::getLastContactMaterial() const      { return m_lastContactMaterial; }
bool  Soldier::getIsUnderwater() const           { return false; }

 
bool  Soldier::getIsSwimming() const             { return m_isSwimming; }

unsigned int Soldier::getLadderId() const        { return m_ladderId; }
void Soldier::setZiplineId(unsigned int id)      { m_ziplineId = id; }
unsigned int Soldier::getZiplineId() const       { return m_ziplineId; }
void Soldier::setGrapplingHookId(unsigned int id){ m_grapplingHookId = id; }
unsigned int Soldier::getGrapplingHookId() const { return m_grapplingHookId; }
void Soldier::setReadyToClimbTime(float t)       { m_readyToClimbTime = t; }

bool  Soldier::getIsSkyDiving() const            { return m_isSkyDiving; }
 
void Soldier::dropWeaponFx(bool useVelocity, Vec3& velocity, int lod)
{
    char debugText[312];
    (void)debugText;
#if !DEDICATED
    typedef object_detail::LayoutAccess L;
    if (m_activeItemIndex == -1 || isDedicated() || !m_soldierTemplate->m_weapObjTemplate)
        return;

    IObject* const weapon = getItem(m_activeItemIndex);
    IObject* const fallingWeapon = m_soldierTemplate->m_weapObjTemplate->createObject();
    fallingWeapon->init();
    setGeometry(fallingWeapon, static_cast<geom::IGeometryTemplate*>(
        geometry_part::getTemplate(L::geometry(weapon))));
    if (L::geometry(fallingWeapon))
        geometry_part::setLod(L::geometry(fallingWeapon), lod);

    ICollisionMesh* const weaponCollision = static_cast<ICollisionMesh*>(L::collisionMesh(weapon));
    if (weaponCollision)
    {
        CollisionMeshTemplate* const meshTemplate = weaponCollision->getTemplate();
        if (meshTemplate)
        {
             
             
            CollisionMesh* const collision = new CollisionMesh(meshTemplate);
            fallingWeapon->setComponent(IID_ICollisionMesh, collision);
            if (collision)
                collision->release();
        }
    }

    IPhysicsNode* const physics = static_cast<IPhysicsNode*>(L::physicsNode(fallingWeapon));
    physics->addRotationalSpeed(fallingFxSpin());
    if (!useVelocity)
    {
        if (m_ragDoll)
        {
            const Vec3& speed = m_ragDoll->getParticleSpeed(34);
            const float scale = *g_throwGunVar;
            const Vec3 thrown( speed.x * scale, speed.y * scale, speed.z * scale );
            physics->addPositionalSpeed(thrown);
        }
        else
        {
            physics->addPositionalSpeed(static_cast<IPhysicsNode*>(m_physicsNode)->getPositionalSpeed());
        }

        const Mat4& transform = getAbsoluteTransformation();
        const float scale = *g_throwGunForwardVar;
        const Vec3 forward( transform.m[8] * scale, transform.m[9] * scale, transform.m[10] * scale );
        physics->addPositionalSpeed(forward);
    }
    else
    {
        physics->addPositionalSpeed(velocity);
    }

    fallingWeapon->setAbsoluteTransformation(weapon->getAbsoluteTransformation());
     
    m_dword2D0 = static_cast<int>(L::objectId(fallingWeapon));
#endif
}
float Soldier::getCurrentAbility() const         { return m_currentAbility; }
void  Soldier::setCurrentAbility(float a)        { m_currentAbility = a; }

 
 
bool Soldier::taxAbility(float amount)
{
    if (m_currentAbility >= amount)
    {
        m_currentAbility -= amount;
        return true;
    }
    return false;
}

float Soldier::getFireDelayAfterJump() const     { return m_fireDelayAfterJump; }

 
 
bool Soldier::getCanFireWeapon() const
{
    return 0.0f >= m_fireDelayAfterJump && 0.0f >= m_float3B4;
}

 

 
const Mat4& Soldier::getMovementMatrix()
/* RECON: different 33:12783 */ {
    ICameraObject* camera = getSoldierCamera();
    if (!camera)
        abort();
    IObject* cameraObject = static_cast<IObject*>(camera->queryInterface(IID_IObject));
    return cameraObject->getAbsoluteTransformation();
}

 
 
void Soldier::setLookUpDownAngle(float angle)
{
    if (m_ragDoll)
        return;
    m_lookUpDownAngle = angle;
    updateCameraTransformation();                             
}

 
void Soldier::setLookLeftRightAngle(float angle)
{
    if (m_ragDoll)
        return;
    m_lookLeftRightAngle = angle;
    updateCameraTransformation();                             
}

void Soldier::resetHeadMovements()
/* RECON: different 33:34929 */ {
    m_headPosition.x = 1.0f;
    m_headPosition.y = 0.0f;
    m_headPosition.z = 0.0f;
    m_soldierLookIdleTime = g_soldierLookIdleTimeSource;
}

 
 
void Soldier::disableInverseKinematic(bool disable)
{
    if (disable)
    {
        m_inverseKinematicDisabled = true;
        if (m_collisionSkeleton)
            m_collisionSkeleton->clearAllIk();
    }
    else
    {
        m_inverseKinematicDisabled = false;
    }
}

 
 
void Soldier::playDamageAnimations()
/* RECON: different 33:16561 */ {
    typedef object_detail::LayoutAccess L;

    if (m_ragDoll)                                    
        return;
    if (!L::geometry(this))
        return;
    if (!m_characterMode)                             
        return;
    if (getParent())                                  
        return;

    if (static_cast<IArmorGLComp*>(getArmorComponent())->isDestroyed())
        return;

    IArmorGLComp* const armor = static_cast<IArmorGLComp*>(getArmorComponent());
    const Vec3& hitDirection = armor->getLastHitDirection();        
    const int   bone         = armor->getLastHitBoneIndex();        
    const Mat4& movement     = getMovementMatrix();

    const float* forward = movement.m + 8;
    const bool frontHit = hitDirection.x * forward[0]
                        + hitDirection.y * forward[1]
                        + hitDirection.z * forward[2] < 0.0f;

    const char* trigger;
    switch (bone)
    {
    case 47: trigger = frontHit ? "hitFrontHead" : "hitBackHead";   break;
    case 15:
    case 17: trigger = frontHit ? "hitFrontLeft" : "hitBackLeft";   break;
    case 31:
    case 33: trigger = frontHit ? "hitFrontRight" : "hitBackRight"; break;
    default: trigger = frontHit ? "hitFrontBody" : "hitBackBody";   break;
    }

    if (m_characterMode == 1)
        (&m_animationSystem1P)[m_characterMode * 2]->playPostTrigger(std::string(trigger), false);
}

 
 
void Soldier::setIsSkyDiving(bool skyDiving)
{
    if (skyDiving == m_isSkyDiving)
        return;
    m_isSkyDiving = skyDiving;
    if (m_activeItemIndex != -1)
    {
        m_requestedPose = 0;
        executePoseChange();                                  
    }
}

 
 
bool Soldier::hasHandWeaponActive()
/* RECON: different 33:47076 */ {
    if (!getActiveWeapon(0))
        return false;
    return (getActiveWeapon(0)->getFlags() & 1u) == 0;
}

 
 
 
 
void Soldier::sendMessageToItem(int index, TemplateMessage message, IPlayer* player, bool flag)
{
    IObject* item = getItem(index);
    if (!item)
        return;
    const bool enabled = !(item->getFlags() & 1u);
    if (enabled)
        item->handleMessage(message, player, flag);
}

 
 
 
static inline IItemObject* queryWeaponItem(IObject* weapon)
/* RECON: unverified */ {
    if (!weapon)
        return 0;
    return static_cast<IItemObject*>(weapon->queryInterface(IID_IItemObject));
}
static int stub_155(int*) /* RECON: stub 33:26142 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_155(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_155(a); } return x+y+z; }
IObject* Soldier::getWeaponFromIndex(int index) const
{
    for (unsigned int i = 0; i < m_weapons[0].size(); ++i)
    {
        IItemObject* item = queryWeaponItem(m_weapons[0][i]);
        if (item && item->getItemIndex() == index)
            return m_weapons[0][i];
    }
    return 0;
}

 
 
IObject* Soldier::getPreviousWeapon() const
/* RECON: different 33:53357 */ {
    if (m_weapon1 && static_cast<GenericFireArm*>(m_weapon1)->isSelectable())
        return m_weapon1;
    return m_weapon2;
}

 
 
void Soldier::setHitByVehicleSpeed(const Vec3& speed)
/* RECON: different 33:56693 */ {
    m_hitByVehicleSpeed = speed;
    m_hitByVehicleSpeedTicks = WorldPref::getTickCount() + 16;
}

 
void Soldier::dropHelmetFx()
{
    char debugText[312];
    (void)debugText;
    m_helmetTime = 0.0f;
#if !DEDICATED
    typedef object_detail::LayoutAccess L;
    if (isDedicated() || !m_kit)
        return;

    const KitTemplate* const kitTemplate = static_cast<const KitTemplate*>(L::objectTemplate(m_kit));
    if (kitTemplate->m_dropHeadwear.empty())
        return;
    IObjectTemplate* const helmetTemplate = objectTemplateManager->getTemplate(kitTemplate->m_dropHeadwear);
    if (!helmetTemplate)
        return;

    IObject* const helmet = helmetTemplate->createObject();
    helmet->init();
    IPhysicsNode* const physics = static_cast<IPhysicsNode*>(L::physicsNode(helmet));
    const Mat4& worldTransform = getAbsoluteTransformation();
    if (m_ragDoll)
    {
        const Vec3& speed = m_ragDoll->getParticleSpeed(47);
        const float scale = *g_throwHelmetVar;
        const Vec3 thrown( speed.x * scale, speed.y * scale, speed.z * scale );
        physics->addPositionalSpeed(thrown);
        physics->addRotationalSpeed(fallingFxSpin());
    }

     
     
    anim::Skeleton* const skeleton = m_characterMode == 0
        ? static_cast<anim::Skeleton*>(m_animSkeleton) : m_collisionSkeleton;
    Mat4 transform = Mat4::getIdentity();
    transform.fullMult(skeleton->m_transforms[47], worldTransform);
    helmet->setAbsoluteTransformation(transform);
    m_dword2D4 = static_cast<int>(L::objectId(helmet));   

    if (L::geometry(m_kit))
        geometry_part::setExcludedPart(L::geometry(m_kit), 47, true);
#endif
}

 
void Soldier::triggerFootStepEffect(int material, int footMaterial)
{
    char debugText[136];
    (void)debugText;
#if !DEDICATED
    if (isDedicated() || footMaterial < 0 || m_pose != 0)
        return;
    IPlayerControlObject* const control = static_cast<IPlayerControlObject*>(this);
    if (!control->getOccupingPlayer() || control->getOccupingPlayer()->hasFirstPersonView())
        return;

    Mat4 camera = Mat4::getIdentity();
    objectManager->getCameraInfo(&camera, 0, 0);
    const Vec3& position = getAbsolutePosition();
    const Vec3 distance(camera.m[12] - position.x, camera.m[13] - position.y,
                           camera.m[14] - position.z);
    if (std::sqrt(distance.x * distance.x + distance.y * distance.y + distance.z * distance.z)
        > *g_footstepCullDistance)
        return;

    IObjectTemplate* const effectTemplate = static_cast<IObjectTemplate*>(
        static_cast<MaterialManager*>(materialManager)->getEffectTemplate(material, footMaterial, 0));
    if (!effectTemplate)
        return;
    IObject* const effect = effectTemplate->createObject();
    if (!effect)
        return;

     
    const float offset = m_pose == 0 ? *g_footstepOffsetStand : *g_footstepOffsetProne;
    Mat4 transform = getAbsoluteTransformation();
    transform.m[12] += 0.0f;
    transform.m[13] += *g_footstepOffsetY;
    transform.m[14] += 0.0f;
    const Vec3& speed = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(this))->getPositionalSpeed();
    const Vec3 displacement(speed.x * offset, speed.y * offset, speed.z * offset);
    transform.m[12] += displacement.x;
    transform.m[13] += displacement.y;
    transform.m[14] += displacement.z;

    if (object_detail::LayoutAccess::objectTemplate(effect)->getClassID() == CID_EffectBundleTemplate ||
        object_detail::LayoutAccess::objectTemplate(effect)->getClassID() == CID_GroundEffectBundleTemplate)
    {
        const Plane3 plane = {{transform.m[4], transform.m[5], transform.m[6]},
            -(transform.m[14] * transform.m[6] + transform.m[13] * transform.m[5]
              + transform.m[12] * transform.m[4])};
        static_cast<EffectBundle*>(effect)->setCollisionPlane(plane);
    }
    effect->setTransformation(transform);
    effect->init();
    effect->handleMessage(static_cast<TemplateMessage>(0), 0, false);
#endif
}

 
void Soldier::resetInstance()
/* RECON: different 33:24262 */ {
    m_float274 = -1.0f;
    m_float278 = -1.0f;
    m_dword26C = 0;                               
    m_dword270 = 4;                               

     
    if (m_refBlock1D8)
    {
        int* count = static_cast<int*>(m_refBlock1D8);
        if ((*count)-- == 1)
            operator delete(m_refBlock1D8);
    }
    m_refBlock1D8 = 0;

    if (m_occupyingPlayerWeak.m_ctrl) // [CHOSEN, not recovered] check the same control pointer
    {
        int* count = &m_occupyingPlayerWeak.m_ctrl->refCount; // [CHOSEN, not recovered] access the same control count
        if ((*count)-- == 1)
            operator delete(m_occupyingPlayerWeak.m_ctrl); // [CHOSEN, not recovered] delete the same control block
    }
    m_occupyingPlayerWeak.m_ctrl = 0; // [CHOSEN, not recovered] clear the same control pointer

    m_isOccupied = false;
    m_pose = 0;
    m_activeItemIndex = -1;                       
    m_poseInputLatch = 0;
    m_requestedPose = 0;
    m_kit = 0;
    m_kitBeingPickedUp = 0;
    m_facingDegrees = 0.0f;
    m_dword1EC = 0;
    m_smoothedStrafe = 0.0f;
    m_smoothedForward = 0.0f;
    m_isManDown = 0;                               
    m_lookUpDownAngle = 0.0f;
    m_lookLeftRightAngle = 0.0f;
    m_cameraPitch = 0.0f;
    m_cameraYaw = 0.0f;
    m_float214 = 0;

    m_cameraSpringDisplacement.x = 0.0f;           
    m_cameraSpringDisplacement.y = 0.0f;           
    m_cameraSpringDisplacement.z = 0.0f;           
    m_yawDeltaThisTick = 0.0f;                    
    m_pitchDeltaThisTick = 0.0f;                  
    m_dword29C = 0;                              
    m_ikObject = 0;                               
    m_ikTemplateComponent = 0;                    

    m_soldierSpeedIndex = 3;                      
    m_lastContactMaterial = -1;
    m_dword2D0 = -1;
    m_isSwimming = false;
    m_poseChangeProgress = 0.0f;
    m_poseChangeDuration = 0.0f;
    m_soldierSpeed = 0.0f;
    m_timeToEnableWeapon = 0.0f;
    m_dword2D4 = -1;
    m_weapon2 = 0;
    m_medicCalled = 0;
    m_weapon1 = 0;
    m_ladderId = 0;
    m_isSkyDiving = false;
    m_thirdSpeedOnce = false;                            
    m_helmetTime = 0.0f;

    m_explosionForce.x = 0.0f;
    m_explosionForce.y = 0.0f;
    m_explosionForce.z = 0.0f;
    m_ammoStatus = 15;                            
    m_explosionForceTime = 0.0f;

    m_byte27C = false;
    m_byte27D = false;
    m_float230 = 0.0f;
    m_headPosition.x = 0.0f;
    m_headPosition.y = 0.0f;
    m_headPosition.z = 0.0f;
    m_inverseKinematicDisabled = false;
    m_byte27F[0] = false;                         
    m_byte27F[1] = false;                         

    m_byte37C = false;
    m_characterMode = 1;                          
    m_byte38D = false;
    m_inputSuppressTimer = 0.0f;
    m_weaponStowed = false;
    m_deployAnimationActive = false;
    m_deployAnimationTimer = 0.0f;
    m_byte384 = false;
    m_byte385 = false;
    m_dword388 = 0;
    m_ziplineId = 0;
    m_grapplingHookId = 0;
    m_readyToClimbTime = 0.0f;
    m_byte399 = false;

     
    if (m_ragDoll)
    {
        delete m_ragDoll;                
        m_ragDoll = 0;
    }

    if (m_collisionSkeleton)
        skeletonClearAllIk(m_collisionSkeleton);  

     
    if (m_animationSystem1P)
        m_animationSystem1P->reset();
    if (m_animationSystem3P)
        m_animationSystem3P->reset();

     
    IPlayerControlObject* parentPco = 0;
    for (IObject* node = getParent(); node; node = node->getParent())
    {
        parentPco = static_cast<IPlayerControlObject*>(
            node->queryInterface(IID_IPlayerControlObject));
        if (parentPco)
            break;
    }
    if (parentPco)
    {
         
        IPlayerControlObject* again = 0;
        for (IObject* node = getParent(); node; node = node->getParent())
        {
            again = static_cast<IPlayerControlObject*>(
                node->queryInterface(IID_IPlayerControlObject));
            if (again)
                break;
        }
        if (again->getOccupingPlayer())
            abort();
    }
    if (getOccupingPlayer())
        abort();

    say(0, 0);                                    
    gameLogic->removePco(this);                   
}

 
 
void Soldier::updateHoldBreathUnderwaterTime(float) { }

 

 
void Soldier::handleVisualUpdate(float deltaTime, float)
/* RECON: different 33:14644 */ {
    if (m_ragDoll)                                                         
    {
         
        if (aiConnectionIsUp() || (gameLogic && !gameLogic->isServer()))   
            m_ragDoll->applyOnSkeleton();
    }

    applyAnimationsOnSkeleton(deltaTime, true);                            
}

 
void Soldier::removeFromLadder()                 { }

 
void SoldierTemplate::initAnimation()
{
    m_skeleton1P = 0;
    m_animationSystem1P = 0;
    m_animationSystem3P = 0;
    m_skeleton3P = 0;

    m_weapObjTemplate = objectTemplateManager->getTemplate(std::string("fallingWeapon"));
    if (m_weapObjTemplate)
        m_weapObjTemplate->updateFlags(0x40u, 0u);
}

 
 
Soldier::~Soldier() // [CHOSEN, not recovered] position chosen for register allocation
{
    dropKit();
    releaseAnimation();
    m_soldierSound->stopDrowningSound(); // [CHOSEN, not recovered] direct call through existing sound pointer

    reinterpret_cast<std::vector<Vec3>*>(&m_dword2D8)->~vector(); // [CHOSEN, not recovered] twelve byte elements assumed Vec3
    if (m_soldierSound) // [CHOSEN, not recovered] explicit guard retained for virtual deletion
        delete m_soldierSound; // [CHOSEN, not recovered] retained explicit sound ownership

    releaseWeakBlock(m_refBlock1D8); // [CHOSEN, not recovered] existing helper matches counted release
    releaseWeakBlock(m_usedVehicleWeak); // [CHOSEN, not recovered] existing helper matches counted release
}

void SoldierTemplate::releaseAnimation()
/* RECON: different 33:15351 */ {
    if (m_skeleton1P)
        delete m_skeleton1P;
    if (m_skeleton3P)
        delete m_skeleton3P;

    animationSystemManagerRelease(m_animationSystem1P);       
    animationSystemManagerRelease(m_animationSystem3P);
}

 
static int stub_167(int*) /* RECON: stub 33:29362 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_167(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_167(a); } return x+y+z; }  
void Soldier::releaseAnimation()
{
    if (m_ragDoll)
    {
        delete m_ragDoll;                                    
        m_ragDoll = 0;
    }

    for (int i = 0; i < 2; ++i)
    {
        if ((&m_animSkeleton)[i * 2])
        {
            delete static_cast<anim::Skeleton*>((&m_animSkeleton)[i * 2]);
            (&m_animSkeleton)[i * 2] = 0;
        }
        if ((&m_animationSystem1P)[i * 2])
        {
            delete (&m_animationSystem1P)[i * 2];
            (&m_animationSystem1P)[i * 2] = 0;
        }
    }
}

 
 
namespace {
class FrameMatrix // [CHOSEN, not recovered] helper class and its names invented
{
public:
    FrameMatrix() /* RECON: unverified */ {} // [CHOSEN, not recovered] zeroed rows are proven, form guessed

    void setIdentity() // [CHOSEN, not recovered] helper name guessed
    /* RECON: unverified */ {
        m_row[0].x = 1.0f; m_row[0].y = 0.0f; m_row[0].z = 0.0f; m_row[0].w = 0.0f;
        m_row[1].x = 0.0f; m_row[1].y = 1.0f; m_row[1].z = 0.0f; m_row[1].w = 0.0f;
        m_row[2].x = 0.0f; m_row[2].y = 0.0f; m_row[2].z = 1.0f; m_row[2].w = 0.0f;
        m_row[3].x = 0.0f; m_row[3].y = 0.0f; m_row[3].z = 0.0f; m_row[3].w = 1.0f;
    }

    void setPosition(float x, float y, float z) // [CHOSEN, not recovered] helper name and arguments guessed
    /* RECON: unverified */ {
        m_row[3].x = x;
        m_row[3].y = y;
        m_row[3].z = z;
    }

    void transformPoint(Vec3& point) const // [CHOSEN, not recovered] helper name guessed
    /* RECON: unverified */ {
        const float x = m_row[0].x * point.x + m_row[1].x * point.y + m_row[2].x * point.z + m_row[3].x;
        const float y = m_row[0].y * point.x + m_row[1].y * point.y + m_row[2].y * point.z + m_row[3].y;
        const float z = m_row[0].z * point.x + m_row[1].z * point.y + m_row[2].z * point.z + m_row[3].z;
        point.x = x;
        point.y = y;
        point.z = z;
    }

    const Mat4& matrix() const /* RECON: unverified */ { return reinterpret_cast<const Mat4&>(*this); } // [CHOSEN, not recovered] helper invented

protected:
    anim::MatrixRow m_row[4]; // [CHOSEN, not recovered] row type borrowed from Skeleton.h
};

class IdentityFrameMatrix : public FrameMatrix // [CHOSEN, not recovered] helper class and its name invented
{
public:
    IdentityFrameMatrix() /* RECON: unverified */ { m_row[0].x = m_row[1].y = m_row[2].z = m_row[3].w = 1.0f; } // [CHOSEN, not recovered] second constructor form guessed
};

inline Vec3 difference(const Vec3& a, Vec3& b) // [CHOSEN, not recovered] helper name and non-const operand guessed
/* RECON: unverified */ {
    float* const values = &b.x; // [CHOSEN, not recovered] pointer access chosen for load order
    return Vec3(a.x - values[0], a.y - values[1], a.z - values[2]); // [CHOSEN, not recovered] pointer access chosen for load order
}

inline Vec3 scaled(const Vec3& v, float scale) // [CHOSEN, not recovered] helper name guessed
/* RECON: unverified */ {
    return Vec3(v.x * scale, v.y * scale, v.z * scale);
}

inline void addTo(Vec3& v, const Vec3& delta) // [CHOSEN, not recovered] helper name guessed
/* RECON: unverified */ {
    float* const values = &v.x; // [CHOSEN, not recovered] pointer access chosen for store order
    values[0] += delta.x; // [CHOSEN, not recovered] pointer access chosen for store order
    values[1] += delta.y; // [CHOSEN, not recovered] pointer access chosen for store order
    values[2] += delta.z; // [CHOSEN, not recovered] pointer access chosen for store order
}
}

void Soldier::handleFrameUpdate(float deltaTime)
/* RECON: unverified 33:40013 */ {
    typedef object_detail::LayoutAccess L;

    if (m_ragDoll)
    {
        FrameMatrix transformation; // [CHOSEN, not recovered] invented helper type
        transformation.setIdentity(); // [CHOSEN, not recovered] invented helper call
        transformation.setPosition(m_ragDoll->m_position.x, m_ragDoll->m_position.y, m_ragDoll->m_position.z); // [CHOSEN, not recovered] invented helper call
        setAbsoluteTransformation(transformation.matrix()); // [CHOSEN, not recovered] invented helper call


        L::interpolationTransformation(this) = 0;
        if (m_ragDoll->m_awake)
            updateGeometry();

         
         
        anim::Skeleton* const skeleton =
            static_cast<anim::Skeleton*>(*reinterpret_cast<void**>(
                reinterpret_cast<unsigned char*>(&m_animSkeleton)
                + 2 * sizeof(void*) * m_characterMode));
        IdentityFrameMatrix frame; // [CHOSEN, not recovered] invented helper type
        const Mat4& head = skeleton->m_transforms[47];
        Vec3 position(head.m[12], head.m[13], head.m[14]);
        const Mat4& absolute = getAbsoluteTransformation();
        frame.setPosition(absolute.m[12], absolute.m[13], absolute.m[14]); // [CHOSEN, not recovered] invented helper call
        frame.transformPoint(position); // [CHOSEN, not recovered] invented helper call

        if (m_ragDoll->m_awake)
        {
            Vec3& current = reinterpret_cast<Vec3&>(m_float318); // [CHOSEN, not recovered] three floats viewed as vector
            const float factor = deltaTime * *g_manDownHeadInterpolateSpeed;
            addTo(current, scaled(difference(position, current), factor)); // [CHOSEN, not recovered] invented helper calls
        }

        Vec3& rotation = reinterpret_cast<Vec3&>(m_float324); // [CHOSEN, not recovered] three floats viewed as vector
        const Vec3& wanted = reinterpret_cast<const Vec3&>(m_float330); // [CHOSEN, not recovered] three floats viewed as vector
        const float rotationFactor = deltaTime * *g_manDownRotInterpolateSpeed;
        addTo(rotation, scaled(difference(wanted, rotation), rotationFactor)); // [CHOSEN, not recovered] invented helper calls

        if (m_ragDoll->m_settled && m_dword224 == 0)
            m_dword224 = WorldPref::getTickCount();
    }

    updateAnimationSystems(deltaTime);

    if (m_deployAnimationActive)
    {
        if (m_deployAnimationTimer > 0.0f)
        {
            m_deployAnimationTimer -= deltaTime;
        }
        else
        {
            getOccupingPlayer()->setGasMaskHudItem(getOccupingPlayer()->getIsGasMaskOn());
            getOccupingPlayer()->setVisualNightVision(getOccupingPlayer()->getNightVision());
            m_deployAnimationActive = false;
            m_byte384 = false;

            IPlayerControlObject* const pco = findPcoInParents(this);
            if (pco)
            {
                IObject* const weapon = pco->getActiveWeapon(0);
                if (weapon)
                {
                    const IObjectTemplate* const weaponTemplate = L::objectTemplate(weapon);
                    if (weaponTemplate
                        && weaponTemplate->getClassID() == CID_GenericFireArmTemplate)
                    {
                        static_cast<GenericFireArm*>(weapon)->m_pendingActiveWeapon =
                            getPreviousWeapon();
                    }
                }
            }
        }
    }

    if (m_fireDelayAfterJump > 0.0f)
        m_fireDelayAfterJump -= deltaTime;
    if (m_poseTimers[0] > 0.0f)
        m_poseTimers[0] -= deltaTime;
    if (m_poseTimers[1] > 0.0f)
        m_poseTimers[1] -= deltaTime;
    if (m_poseTimers[2] > 0.0f)
        m_poseTimers[2] -= deltaTime;
    if (m_poseTimers[3] > 0.0f)
        m_poseTimers[3] -= deltaTime;
    if (m_poseTimers[4] > 0.0f)
        m_poseTimers[4] -= deltaTime;
    if (m_float3B4 > 0.0f)
        m_float3B4 -= deltaTime;
}

 
 
void Soldier::handleUpdate(float deltaTime, unsigned int flags)
/* RECON: different 33:15523 */ {
     
    if ((flags & 4u) == 0)
    {
        for (int i = 0; i <= 1; ++i)
            m_fireButtonState[i].handleUpdate();
    }

     
    bool sprintBlocked = false;
    if (isWalking() || getParent() || m_pose == 2 || m_pose == 1
        || (getOccupingPlayer() && getOccupingPlayer()->getBlurValue() > 0.0f))      
        sprintBlocked = true;

    float sprintFactor;
    if (getOccupingPlayer())
    {
        if (getOccupingPlayer()->getDefaultVehicle() == getOccupingPlayer()->getVehicle())
        {
            sprintFactor = m_poseTimers[4];                                           
        }
        else
        {
            sprintFactor = 0.0f;
            if (m_poseTimers[4] <= 0.0f)
                sprintFactor = m_poseTimers[4];
            else
                m_poseTimers[4] = 0.0f;
        }
    }
    else
    {
        sprintFactor = m_poseTimers[4];
    }
    m_sprintState.handleUpdate(sprintBlocked, sprintFactor, deltaTime);

     
     
    unsigned char* const dieLatch = reinterpret_cast<unsigned char*>(&m_isManDown);
    if (*dieLatch && (flags & 4u) == 0)
    {
        *dieLatch = 0;
        triggerDieAnimation();
    }

     
    if (m_explosionForceTime > 0.0f && (flags & 4u) == 0)
    {
#if DEDICATED && !defined(_MSC_VER)
        const __typeof__((((m_explosionForceTime))-((deltaTime)))) remaining = (((m_explosionForceTime))-((deltaTime)));
        m_explosionForceTime=((float)(remaining));
        if ((((0))>=(remaining)))
#else
        m_explosionForceTime -= deltaTime;
        if (m_explosionForceTime <= 0.0f)
#endif
        {
            m_explosionForce.x = 0.0f;
            m_explosionForce.y = 0.0f;
            m_explosionForce.z = 0.0f;
            m_explosionForceTime = 0.0f;
        }
    }
    if (m_ragDoll)
    {
#if DEDICATED && !defined(_MSC_VER)
        
        const float square=(((((((m_explosionForce.x))*((m_explosionForce.x))))+((((m_explosionForce.y))*((m_explosionForce.y))))))+((((m_explosionForce.z))*((m_explosionForce.z)))));
        if (((square)>((0))))
#else
        if (m_explosionForce.x * m_explosionForce.x + m_explosionForce.y * m_explosionForce.y
            + m_explosionForce.z * m_explosionForce.z > 0.0f)
#endif
        {
            m_ragDoll->addForce(-2, m_explosionForce);       
            m_explosionForce.x = 0.0f;
            m_explosionForce.y = 0.0f;
            m_explosionForce.z = 0.0f;
        }
    }

    const bool parented = getParent() != 0;
    const bool isLocalPlayersSoldier =
        (playerManager->getLocalHumanPlayer() == getOccupingPlayer());

     
    if (!parented)
    {
         
         
        Mat4 levelled = getAbsoluteTransformation();
        Vec3* const rows = reinterpret_cast<Vec3*>(&levelled.m[0]);    
        Vec3& right   = *reinterpret_cast<Vec3*>(&levelled.m[0]);
        Vec3& up      = *reinterpret_cast<Vec3*>(&levelled.m[4]);
        Vec3& forward = *reinterpret_cast<Vec3*>(&levelled.m[8]);
        (void)rows;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        right.makeOrthonormalBasis(up, forward);
        setAbsoluteTransformation(levelled);

        const float verticalSpeed = soldierPhysicsNode(this)->getPositionalSpeed().y;
        setIsSkyDiving(verticalSpeed < *g_skydiveAtSpeedVar);

        if (m_pose == 2 && !soldierCanGoProne())
        {
            if (static_cast<unsigned int>(m_requestedPose) <= 1u)
            {
                 
                 
                if (gameLogic && m_poseTimers[0] <= 0.0f && m_poseTimers[3] <= 0.0f)
                {
#if DEDICATED && !defined(_MSC_VER)
                    const float damage=((float)((((((100))/((*g_soldierDrownDamageVar))))*((deltaTime)))));
#else
                     
                    const float damage = (deltaTime / *g_soldierDrownDamageVar) * 100.0f;
#endif
                    Vec3 at = getAbsolutePosition();
                    Vec3 zero;
                    zero.x = 0.0f; zero.y = 1.0f; zero.z = 0.0f;
                    gameLogic->giveDamage(this, damage, 0, 0, 0, -1, 0, 0, at, zero, 78,
                                          false, true, false);
                }
            }
            else
            {
                m_requestedPose = 0;
            }
        }
    }

     
    bool poseHeld = false;
    bool holdingDevice = false;
    {
        IPlayerControlObject* pco = 0;
        for (IObject* node = this; node; node = node->getParent())
        {
            pco = static_cast<IPlayerControlObject*>(
                node->queryInterface(IID_IPlayerControlObject));
            if (pco)
                break;
        }
        if (pco)
        {
            if (IObject* const active = pco->getActiveWeapon(0))                
            {
                if (const IObjectTemplate* const t = active->getTemplate())
                {
                    if (t->getClassID() == CID_GenericFireArmTemplate
                        && static_cast<const GenericFireArmTemplate*>(t)->m_isGasMask)
                        holdingDevice = true;
                }
            }
        }
    }

    if (isLocalPlayersSoldier && getOccupingPlayer()
        && (holdingDevice || !hasHandWeaponActive() || m_weaponStowed))
    {
        getOccupingPlayer()->getCamera();                                        
        if (getOccupingPlayer()->hasFirstPersonView())
        {
            poseHeld = true;
            updateFlags(0, 2);
        }
    }

    if (!getOccupingPlayer()
        || getOccupingPlayer() != playerManager->getLocalHumanPlayer())
    {
        if (getOccupingPlayer() && m_characterMode != 1)
            std::abort();                                                        
    }
    else
    {
         
        const bool firstPerson=getOccupingPlayer()->hasFirstPersonView();
        if (objectArmorComp(this)->getStatus()!=1) {
            setCharacterMode(firstPerson ? 0 : 1);
        } else if (!getOccupingPlayer()->getIsManDown()) {
            setCharacterMode(1);
        } else {
        if (m_characterMode)
        {
            if (ICameraObject* const camera = getOccupingPlayer()->getCamera())
                cameraObjectSetViewMode(camera, static_cast<CameraViewMode>(1), 0, false);
            setCharacterMode(0);
            m_requestedPose = 2;
            executePoseChange();
        }
        updateFlags(0, 2);
        poseHeld = true;
        m_pose = 2;
        m_requestedPose = 2;
        updateSoldierSpawnPoint(static_cast<SoldierPose>(2));
        }
    }

     
    if (m_kit)
    {
        if (m_characterMode == 1)
            m_kit->updateFlags(0, 1);
        else
            m_kit->updateFlags(1, 0);

        if ((flags & 4u) == 0)
        {
            if (m_currentAbility >= 0.0f)
            {
#if DEDICATED && !defined(_MSC_VER)
                const __typeof__((((m_kit->getAbilityUpdate()))+((m_currentAbility)))) ability = (((m_kit->getAbilityUpdate()))+((m_currentAbility)));
                m_currentAbility=((float)(((ability)>((1))) ? (1) : ability));
#else
                float ability = m_kit->getAbilityUpdate() + m_currentAbility;
                if (ability > 1.0f)
                    ability = 1.0f;
                m_currentAbility = ability;
#endif
            }
            if (m_helmetTime > 0.0f)
            {
#if DEDICATED && !defined(_MSC_VER)
                const __typeof__((((m_helmetTime))-((deltaTime)))) remaining = (((m_helmetTime))-((deltaTime)));
                m_helmetTime=((float)(remaining));
                if ((((0))>=(remaining)))
#else
                m_helmetTime -= deltaTime;
                if (m_helmetTime <= 0.0f)
#endif
                    dropHelmetFx();
            }
            if (m_timeToEnableWeapon > 0.0f)
            {
#if DEDICATED && !defined(_MSC_VER)
                const __typeof__((((m_timeToEnableWeapon))-((deltaTime)))) remaining = (((m_timeToEnableWeapon))-((deltaTime)));
                m_timeToEnableWeapon=((float)(remaining));
                if ((((0))>=(remaining)))
#else
                m_timeToEnableWeapon -= deltaTime;
                if (m_timeToEnableWeapon <= 0.0f)
#endif
                {
                    m_timeToEnableWeapon = 0.0f;
                    if (m_activeItemIndex != -1)
                    {
                        IObject* const item = getItem(m_activeItemIndex);
                        IItemObject* face = 0;
                        if (item)
                            face = static_cast<IItemObject*>(
                                item->queryInterface(IID_IItemObject));
                        face->enableItem();                     
                    }
                }
            }
        }

        if (gameLogic->isServer() && getOccupingPlayer()
            && getOccupingPlayer()->getIsManDown() && hasRagdollLanded())
        {
            gameLogic->handleDrop(m_kit, getOccupingPlayer(), this, true);
        }
    }

    if (!poseHeld)
        updateFlags(2, 0);

     
    if ((getFlags() & 1u) != 0)
        return;                                                      

    SimpleObject::handleUpdate(deltaTime, flags);

    if (m_isOccupied)
    {
        ICameraObject* const camera = getSoldierCamera();
        if (IObject* const cameraObject =
                static_cast<IObject*>(camera->queryInterface(IID_IObject)))    
            cameraObject->handleUpdate(deltaTime, flags);                      
    }

    if (m_ragDoll)
    {
        if ((flags & 4u) == 0)
        {
            float volume = 0.0f;
            if (const anim::RagDoll::ParticleCollision* const collision = m_ragDoll->getParticleCollision())
            {
                volume = collision->m_strength < 0.0f ? 0.0f
                       : (collision->m_strength > 1.0f ? 1.0f : collision->m_strength);
                m_soldierSound->dieHit(collision->m_material, volume);
            }
            m_soldierSound->update(deltaTime, 0);
        }
        return;
    }

    if (!parented)
    {
         
        Mat4 levelled = getAbsoluteTransformation();
        Vec3& right   = *reinterpret_cast<Vec3*>(&levelled.m[0]);
        Vec3& up      = *reinterpret_cast<Vec3*>(&levelled.m[4]);
        Vec3& forward = *reinterpret_cast<Vec3*>(&levelled.m[8]);
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        right.makeOrthonormalBasis(up, forward);
        setAbsoluteTransformation(levelled);
    }

    if ((flags & 4u) == 0)
    {
        int material = -1;
        m_soldierSound->update(deltaTime, &material);
#if !DEDICATED || !defined(_MSC_VER)
        if (!getLadderId() && !getGrapplingHookId())
             
            triggerFootStepEffect(5500, material);
#else
         
        if (!getLadderId())
            (void)getGrapplingHookId();
#endif
    }

    if (SoldierResponsePhysics* const response = soldierResponsePhysics(this))
        response->reset();

    if (!m_grapplingHookId && m_readyToClimbTime > 0.0f)
        m_readyToClimbTime -= deltaTime;

    if (gameLogic->isServer())
        m_ammoStatus = calcAmmoStatus();
}

 
 
 
bool Soldier::handleCollision(IObject* object, const Vec3& speed, const Vec3& normal,
                              const Vec3& relative, int ownMaterial, int otherMaterial,
                              CollisionFaceInfo* faceInfo1, CollisionFaceInfo* faceInfo2)
/* RECON: different 33:19459 */ {
    m_byte398 = false;
    if (m_ragDoll)
        return false;

    bool result = true;
    if (object)
    {
        Material* const material =
            static_cast<MaterialManager*>(materialManager)
                ->getMaterialPtr(static_cast<unsigned int>(otherMaterial));        
        if (material && material->getIsBarbwire())                                 
        {
            m_thirdSpeedOnce = true;
            object->handleMessage(static_cast<TemplateMessage>(0), 0, false);      
            if (game->queryInterface(IID_IGameServer))
            {
                Vec3 up;
                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                Vec3 at = getAbsolutePosition();                                   
                gameLogic->giveDamage(this, 0.5f, 0, 0, 0, -1, 0, 0, at, up, -1,
                                      false, true, false);                         
            }
            result = false;
        }

        IObject* const root = getRootParent(object);
        if (object->getTemplate()->getClassID() == CID_PlayerControlObjectTemplate
            || (object->getTemplate()->getClassID() == CID_SoldierTemplate && object != this)
            || root->getTemplate()->getClassID() == CID_PlayerControlObjectTemplate
            || (root->getTemplate()->getClassID() == CID_SoldierTemplate && object != this))
            m_byte398 = true;
    }

    m_lastContactMaterial = otherMaterial;
    Bundle::handleCollision(object, speed, normal, relative, ownMaterial, otherMaterial,
                            faceInfo1, faceInfo2);
    return result;
}

 
 
int Soldier::calcAmmoStatus()
/* RECON: different 33:27627 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    std::vector<IObject*>& primary=*static_cast<std::vector<IObject*>*>(getWeapons());
#else
    std::vector<IObject*>& primary = m_weapons[0];                   
#endif
    float maximum = 0.0f;
    float current = 0.0f;

    for (std::vector<IObject*>::iterator it = primary.begin(); ; ++it)
    {
        if (it == primary.end())
            break;
        IWeaponObject* const weaponObject = static_cast<IWeaponObject*>(
            (*it)->queryInterface(IID_IWeaponObject));
        if (!weaponObject)
            continue;
        if (!weaponObjectCanBeRefilled(weaponObject))                
            continue;
        if (weaponObjectGetMagSize(weaponObject) <= 0)               
            continue;

        const GenericFireArmTemplate* const weaponTemplate =
            static_cast<const GenericFireArmTemplate*>(
                static_cast<GenericFireArm*>(weaponObject)->getTemplate());
        if (weaponTemplate->m_isNightVision || weaponTemplate->m_isGasMask)    
            continue;

        const float mags    = static_cast<float>(weaponObjectGetCurrentNrOfMags(weaponObject));   
        const float maxMags = static_cast<float>(weaponObjectGetMaxNrOfMags(weaponObject));       
        if (!(mags > 0.5f) || !(maxMags > 0.5f))
            continue;

        current += mags;
        maximum += maxMags;
        if (!weaponObjectGetAmmoInMag(weaponObject, 0))              
            current -= 1.0f;
    }

#if DEDICATED && !defined(_MSC_VER)
    return soldier_arithmetic::ammoGauge(current,maximum);
#else
    if (maximum < 1.0f)
        return 0;

    float bar = current / maximum * 15.0f;
    if (bar < 0.0f)
        bar = 0.0f;
    else if (bar > 15.0f)
        bar = 15.0f;
    return static_cast<int>(std::floor(bar));
#endif
}

 
bool Soldier::hasRagdollLanded() const
/* RECON: different 33:59317 */ {
    if (!m_ragDoll)
        return true;
    if (!m_ragDoll->m_settled)                               
        return false;
    const SoldierTemplate* const objectTemplate =
        static_cast<const SoldierTemplate*>(getTemplate());
#if DEDICATED && !defined(_MSC_VER)
    
     
    const float landedTick = static_cast<float>(static_cast<unsigned int>(m_dword224))
                           + 30.0f * m_soldierTemplate->m_ragdollLandedDelay;
    return static_cast<float>(static_cast<unsigned int>(WorldPref::getTickCount())) > landedTick;
#else
    const float landedTick = 30.0f * objectTemplate->m_ragdollLandedDelay    
                           + static_cast<float>(m_dword224);
    return static_cast<float>(WorldPref::getTickCount()) > landedTick;
#endif
}

 
 
bool Soldier::enableItem(char index)
{
    if (m_ragDoll)                                                   
        return false;
    const int itemIndex = index;
    if (itemIndex == -1)
        return true;

    const int previousActive = m_activeItemIndex;
    if (itemIndex == m_activeItemIndex)
        return true;

    if (itemIndex > 0 && itemIndex < static_cast<int>(m_itemObjects.size()))
    {
        if (IObject* const item = m_itemObjects[itemIndex])
        {
            IItemObject* const itemFace =
                static_cast<IItemObject*>(item->queryInterface(IID_IItemObject));
            if (!itemFace->enableItem())
                return false;
            if (m_activeItemIndex != -1)
                disableItem(static_cast<char>(m_activeItemIndex));
            m_activeItemIndex = itemIndex;
        }
    }
    else
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/Soldier.cpp", 2615).getStream()
            << "enableItem(), wrong index:" << itemIndex;
    }

     
     
    if (m_activeItemIndex != -1 && previousActive != m_activeItemIndex)
    {
        IObject* const active = getItem(m_activeItemIndex);          
        if (!active)
            return true;
        if (!active->getParent())                                    
        {
            active->updateFlags(0, 1);                               
            addChild(active);
        }
    }
    return true;
}

 
 
void Soldier::disableItem(char index)
/* RECON: different 33:55775 */ {
    if (index < 0)
        return;                                                       

    if (index > 0 && index < static_cast<int>(m_itemObjects.size()))
    {
        if (IObject* const item = m_itemObjects[index])
        {
            if (item->getParent())                                    
                removeChild(m_itemObjects[index]);                    
            static_cast<IItemObject*>(item->queryInterface(IID_IItemObject))
                ->disableItem();                                      
        }
        return;
    }

    Debug(DEBUGTYPE_6, "Game/Objects/Game/Soldier.cpp", 2656)
        << "disableItem(), wrong index:" << static_cast<int>(index);
}



int Soldier::addItem(const std::string& templateName, int  )
{
    IObjectTemplate* const objectTemplate = objectTemplateManager->getTemplate(templateName);
    if (!objectTemplate)
        return -1;
    IObject* const item = objectTemplate->createObject();
    if (!item)
        return -1;
    item->init();
    item->updateFlags(0, 0x100u);
    world::updateFlagsRecursive(item, 0, 0x100u);
    if (item->getTemplate()->getClassID() == CID_KitTemplate)
    {
        pickupKit(0, item);
        return 0;
    }
    IItemObject* const itemObject = static_cast<IItemObject*>(item->queryInterface(IID_IItemObject));
    itemObject->handlePickup(getOccupingPlayer(), this);
    return itemObject->getItemIndex();
}



namespace
{
    class ScopedFlag
    {
    public:
        explicit ScopedFlag(bool& flag) : m_flag(flag) /* RECON: unverified */ { m_flag = true; }
        ~ScopedFlag() /* RECON: unverified */ { m_flag = false; }

    private:
        bool& m_flag;
    };

    inline bool isItemFlagClear(IObject* item)
    /* RECON: unverified */ {
        return (item->getFlags() & 1u) == 0;
    }

    inline bool isItemFlagSet(IObject* item)
    /* RECON: unverified */ {
        return item->getFlags() & 1u;
    }
}

anim::Skeleton* Soldier::getCollisionSkeleton(int pose)
{
    ScopedFlag guard(m_byte27F[1]);
    const int savedPose = m_pose;
    if (static_cast<unsigned int>(pose) < 4u)
        m_pose = pose;

    const int savedCharacterMode = m_characterMode;
    if (savedCharacterMode != 1)
    {
        m_characterMode = 1;
        updateAnimationSystems(0.033333335f);
    }

    anim::Skeleton* const skeleton = m_collisionSkeleton;
    if (gameLogic && gameLogic->isServer()
        && (m_dword26C != static_cast<int>(WorldPref::getTickCount())
            || m_dword270 != m_pose))
    {
        applyAnimationsOnSkeleton(0.033333335f, false);
    }

    m_characterMode = savedCharacterMode;
    m_pose = savedPose;

    IObject* const item = getItem(m_activeItemIndex);
    if (item)
    {
        const bool enabled = (item->getFlags() & 1u) == 0;
        if (enabled)
        {
            IAnimatedBundle* const animated = static_cast<IAnimatedBundle*>(
                item->queryInterface(IID_IAnimatedBundle));
            if (animated)
                animated->setActiveAnimationSystem(m_characterMode);
        }
    }

    return skeleton;
}

bool Soldier::addItem(IObject* item, int index)
/* RECON: different 33:65119 */ {
    if (!item)
        return false;

    IItemObject* const itemFace =
        static_cast<IItemObject*>(item->queryInterface(IID_IItemObject));
    if (!itemFace)
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/Soldier.cpp", 2453).getStream()
            << "TBM: addItem(), not an item: " << item->getTemplate()->getName();
        return false;
    }

    if (index == -1)
        index = itemFace->getItemIndex();

    if (index <= 0 || index >= static_cast<int>(m_itemObjects.size()))
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/Soldier.cpp", 2462).getStream()
            << "illegal item index, item->getItemIndex() = " << index;
        return false;
    }
    if (m_itemObjects[index])
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/Soldier.cpp", 2469).getStream()
            << "TBM: force remove item! check that the Kits are correct!!";
        return false;
    }

    m_itemObjects[index] = item;


    if (isPhysicsDisabled(this))
        disablePhysics(item, true);
    if (item->queryInterface(IID_IWeaponObject))
        addWeapon(item);
    item->updateFlags(0, 256);
    ::dice::hfe::world::updateFlagsRecursive(item, 0, 0x100u);
    return true;
}

IObject* Soldier::removeItem(int index)
{
    if (index <= 0 && index >= static_cast<int>(m_itemObjects.size()))
    {
        Debug(DEBUGTYPE_6, "Game/Objects/Game/Soldier.cpp", 2513).getStream()
            << "TBM: removeItem() wrong index:" << index;
        return 0;
    }

    IObject* const item = m_itemObjects[index];
    if (!item)
        return 0;

    if (item->getParent() == this)
        removeChild(item);
    else if (item->getParent())
        Debug(DEBUGTYPE_6, "Game/Objects/Game/Soldier.cpp", 2525).getStream()
            << "TBM: Item have wrong parent";

    m_itemObjects[index] = 0;
    static_cast<IItemObject*>(item->queryInterface(IID_IItemObject))
        ->disableItem();
    reenablePhysics(item, false);
    if (item->queryInterface(IID_IWeaponObject))
        removeWeapon(item);
    return item;
}

IObject* Soldier::removeItem(IObject* item)
{
    for (size_t i = 1; i < m_itemObjects.size(); ++i)
    {
        if (m_itemObjects[i] == item)
            return removeItem(static_cast<int>(i));
    }
    return 0;
}

 
 
 

 
 
 
 
 
Vec3 Soldier::getSkeletonRayTestPoint(SkeletonRayTestPoint point)
/* RECON: different 33:19544 */ {
    anim::Skeleton* const skeleton = getCollisionSkeleton(getPose());
    if (!skeleton)
    {
        const Vec3& position = getAbsolutePosition();
        return Vec3(position.x, position.y, position.z);
    }

    int boneIndex = 11;
    switch (point)
    {
    case SkeletonRayTestPointHead:  boneIndex = 47; break;
    case SkeletonRayTestPointTorso: boneIndex = 11; break;
    case SkeletonRayTestPointFeet:  boneIndex = 3;  break;
    }

    Vec3 position = *reinterpret_cast<const Vec3*>(&skeleton->m_transforms[boneIndex].m[12]);
    const Mat4& absolute = getAbsoluteTransformation();

    const float x = absolute.m[0] * position.x + absolute.m[4] * position.y + absolute.m[8]  * position.z + absolute.m[12];
    const float y = absolute.m[1] * position.x + absolute.m[5] * position.y + absolute.m[9]  * position.z + absolute.m[13];
    const float z = absolute.m[2] * position.x + absolute.m[6] * position.y + absolute.m[10] * position.z + absolute.m[14];
    position.x = x;
    position.y = y;
    position.z = z;
    return Vec3(position.x, position.y, position.z);
}

 
 
bool Soldier::pickupKit(IPlayer* player, IObject* kit)
/* RECON: different 33:21376 */ {
    if (m_kit)
    {
        dropKit();
        if (m_kit)
            std::abort();                                        
    }
    if (!kit)
        std::abort();                                            

    m_kitBeingPickedUp = kit;                                    
    IItemObject* const item =
        static_cast<IItemObject*>(kit->queryInterface(IID_IItemObject));
    item->handlePickup(player, this);                            
    if (m_activeItemIndex != -1)
        std::abort();                                            

    bool drawn = false;
    for (int i = 3; i < static_cast<int>(m_itemObjects.size()); ++i)
    {
        if (!m_itemObjects[i])
            continue;
        enableItem(static_cast<char>(i));                        
        IObject* const drawnItem = m_itemObjects[i];             
        if (drawnItem && drawnItem->queryInterface(IID_IWeaponObject))
            setActiveWeapon(m_itemObjects[i], 0);                
        drawn = true;
        break;
    }
    if (!drawn)
    {
         
        const int size = static_cast<int>(m_itemObjects.size());
        const int limit = size < 4 ? size : 3;
        for (int i = 0; i < limit; ++i)
        {
            if (m_itemObjects[i])
            {
                enableItem(static_cast<char>(i));
                break;                                           
            }
        }
    }

    m_kitBeingPickedUp = 0;
    m_kit = static_cast<Kit*>(kit);
    m_currentAbility = m_kit->getCurrentAbility();               

     
     
    if (void* const aiObject = object_detail::LayoutAccess::aiObject(this))    
        eventManager->postEvent(static_cast<EventCategory>(3), 5, aiObject, 0.0f);    

     
     
    if (void* const geometry = object_detail::LayoutAccess::geometry(m_kit))   
    {
        geometrySetBoneTransforms(geometry, m_collisionSkeleton->m_transforms,
                                  m_collisionSkeleton->m_boneCount);           
        geometrySlot7C(geometry, 0);                                           
    }
    m_kit->setGeomIndex(-1);                                     
    return true;
}

 
 
void Soldier::addWeapon(IObject* weapon)
{
    m_weaponVec.push_back(weapon);                                    

    IObject* const object = weapon; // [CHOSEN, not recovered] local copy of argument, name guessed
    void* weaponInterface = 0; // [CHOSEN, not recovered] separate untyped local, name guessed
    if (object) // [CHOSEN, not recovered] tests the local copy
        weaponInterface = object->queryInterface(IID_IWeaponObject); // [CHOSEN, not recovered] separate untyped local, name guessed
    IWeaponObject* const weaponObject = static_cast<IWeaponObject*>(weaponInterface); // [CHOSEN, not recovered] cast in its own statement
    if (!weaponObject)
        return;
    if (weaponObject->getFireInput() == io::PIFire) // [CHOSEN, not recovered] if else form chosen, same listing
    {
        m_weapons[0].push_back(weapon);
        if (m_kitBeingPickedUp)
        {
            if (getOccupingPlayer())
            {
                const int kit  = getOccupingPlayer()->getKit(); // [CHOSEN, not recovered] local name chosen
                const int team = getOccupingPlayer()->getTeam(); // [CHOSEN, not recovered] local name chosen
                const KitTemplate* const kitTemplate = // [CHOSEN, not recovered] cast at the declaration
                    static_cast<const KitTemplate*>(gameLogic->getKitTemplate(team, kit)); // [CHOSEN, not recovered] cast at the declaration
                IItemTemplate* const itemTemplate = static_cast<IItemTemplate*>( // [CHOSEN, not recovered] local name chosen
                    weapon->getTemplate()->queryInterface(IID_IItemTemplate));
                if (kitTemplate
                    && itemTemplate->getItemIndex() == kitTemplate->m_defaultWeaponIndex)
                    m_weapon2 = weapon;
            }
            else
                m_weapon2 = weapon;
        }
    }
    else if (weaponObject->getFireInput() == io::PIAltFire) // [CHOSEN, not recovered] if else form chosen, same listing
        m_weapons[1].push_back(weapon);
    else if (weaponObject->getFireInput() == io::PIFlareFire) // [CHOSEN, not recovered] if else form chosen, same listing
        m_weapons[2].push_back(weapon);
    else // [CHOSEN, not recovered] if else form chosen, same listing
        Debug(DEBUGTYPE_6, "Game/Objects/Game/Soldier.cpp", 3323)
            << "Unknown weapon fire button for weapon, button : "
            << weaponObject->getFireInput();





}

void Soldier::removeWeapon(IObject* weapon)
{
    for (unsigned int i = 0; i < m_weaponVec.size(); ++i)
    {
        if (m_weaponVec[i] == weapon)
        {
            m_weaponVec.erase(m_weaponVec.begin() + i);
            break;
        }
    }

    for (int slot = 0; slot <= 2; ++slot)
    {
        std::vector<IObject*>& weapons = m_weapons[slot];
        m_activeWeapons[slot] = 0;
        std::vector<IObject*>::iterator found =
            std::find(weapons.begin(), weapons.end(), weapon);
        if (found != weapons.end())
            weapons.erase(found);
    }
}

 
 
void Soldier::setActiveWeapon(IObject* weapon, int slot)
/* RECON: different 33:26142 */ {
    if (!weapon)
        return;
    if (m_ragDoll)
        return;

    IItemObject* const weaponFace =
        static_cast<IItemObject*>(weapon->queryInterface(IID_IItemObject));
    if (!weaponFace)
        return;
    const int itemIndex = weaponFace->getItemIndex();                

    if (itemIndex > 8 || !getActiveWeapon(0) || hasHandWeaponActive())
    {
        if (!m_byte315)
            setIsSkyDiving(false);
    }
    else if (!m_byte315)
    {
        return;
    }

    for (unsigned int i = 0; i < m_weapons[slot].size(); ++i)
    {
        if (m_weapons[slot][i] != weapon)
            continue;

         
         
        if (!static_cast<GenericFireArm*>(weapon)->isSelectable() && gameLogic->isServer())
            return;

        const GenericFireArmTemplate* const weaponTemplate =
            static_cast<const GenericFireArmTemplate*>(weapon->getTemplate());

        if (!enableItem(static_cast<char>(itemIndex)))               
            return;

        if (slot == 0 && !m_deployAnimationActive)
            m_weapon1 = m_activeWeapons[0];                          

        if (gameLogic->isServer() && getOccupingPlayer())
        {
            IPlayer* const player = getOccupingPlayer();
             
             
            python::PyRef args = python::buildArgs(player, m_activeWeapons[slot], weapon);
            python::pythonHost()->handleEvent(static_cast<ScriptEvent>(6), args.get());    
        }

        const bool deviceAllowed = !m_deployAnimationActive;         
        m_activeWeapons[slot] = weapon;

        if (deviceAllowed)
        {
            if (weaponTemplate->m_isGasMask && !getOccupingPlayer()->getIsGasMaskOn())    
            {
                m_deployAnimationActive = true;
                m_deployAnimationTimer = weaponTemplate->m_deployAnimationTime;
                const bool on = !getOccupingPlayer()->getIsGasMaskOn();    
                getOccupingPlayer()->setIsGasMaskOn(on, false);            
                getOccupingPlayer()->setNightVision(false, false);         
                m_byte384 = false;
            }
            if (weaponTemplate->m_isNightVision && !getOccupingPlayer()->getNightVision())   
            {
                m_deployAnimationActive = true;
                m_deployAnimationTimer = weaponTemplate->m_deployAnimationTime;
                const bool on = !getOccupingPlayer()->getNightVision();
                getOccupingPlayer()->setNightVision(on, false);
                getOccupingPlayer()->setIsGasMaskOn(false, false);
                m_byte384 = false;
            }
        }

        if (playerManager->getLocalHumanPlayer() == getOccupingPlayer())
        {
            int payload[2];
            payload[0] = itemIndex;
            payload[1] = slot;
            eventManager->postEvent(static_cast<EventCategory>(2), 31, this, 0.0f);
            eventManager->postEvent(static_cast<EventCategory>(2), 32, payload, 0.0f);
        }
        return;
    }
}

 
 
bool Soldier::dropKit()
/* RECON: different 33:10716 */ {
    typedef object_detail::LayoutAccess L;

    if (!m_kit)                                                               
        return false;
    bool result = true;

    IPlayer* const player = getOccupingPlayer();                              
    if (player)
    {
        IPlayer* const local = playerManager->getLocalHumanPlayer();          
        if (local == player && !local->getIsAIPlayer())                       
        {
            int playerId = player->getId();                                   
            eventManager->postEvent(ECHud, 69, &playerId, 0.0f);              
        }
    }

    if (gameLogic->isServer())                                                
    {
        IObject* const kitObject = m_kit;
        python::PyRef args = python::buildArgs(player, kitObject);            
        python::pythonHost()->handleEvent(static_cast<ScriptEvent>(5), args.get());
    }

    IItemObject* const kitItem =
        m_kit ? static_cast<IItemObject*>(m_kit->queryInterface(IID_IItemObject)) : 0;
    if (!kitItem)
        std::abort();                                                         

    resetWeaponAnimations();
    m_kit->setCurrentAbility(m_currentAbility);                               
    m_currentAbility = -1.0f;
    if (m_activeItemIndex != -1)                                              
        disableItem(static_cast<char>(m_activeItemIndex));                    

    for (unsigned int i = 0; i < m_itemObjects.size(); ++i)                   
    {
        IObject* const item = m_itemObjects[i];
        if (!item)
            continue;
        IItemObject* const itemFace =
            static_cast<IItemObject*>(item->queryInterface(IID_IItemObject));    
        itemFace->handleDrop(getOccupingPlayer(), this);                      
        itemFace->disableItem();                                              
        if (L::parent(item))                                                  
            std::abort();                                                     
        m_kit->addChild(item);                                                
    }

    Kit* const kit = m_kit;
    m_kit = 0;
    kitItem->handleDrop(getOccupingPlayer(), this);                           

    Mat4 transform = getAbsoluteTransformation();                             
    IObject* hitObject = 0;
    Vec3 hitPoint;  hitPoint.x  = hitPoint.y  = hitPoint.z  = 0.0f;
    Vec3 hitNormal; hitNormal.x = hitNormal.y = hitNormal.z = 0.0f;
    int hitPart;
    Vec3 from; from.x = transform.m[12]; from.y = transform.m[13]; from.z = transform.m[14];
    Vec3 to;   to.x = 0.0f; to.y = -1000.0f; to.z = 0.0f;
    ProjectileVsTargetPredicator predicator(0x100u, 8u, this, 0);
    if (objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart, from, to,
                                     &predicator, true, false, false, true, 0))    
    {
        kit->setAbsolutePosition(hitPoint);                                   
        if (L::objectTemplate(hitObject)->getClassID() == CID_LadderTemplate)
            result = false;
    }
    else
    {
#if DEDICATED && !defined(_MSC_VER)
        transform.m[13] = ((float)(reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                              ->getHeightInWorldCoords(transform.m[12], transform.m[14])));  
#else
        transform.m[13] = static_cast<float>(reinterpret_cast<IHeightmapCluster*>(heightmapCluster)
                              ->getHeightInWorldCoords(transform.m[12], transform.m[14]));    
#endif
        kit->setAbsoluteTransformation(transform);                            
    }

    m_activeItemIndex = -1;                                                   
    m_weapon2 = 0;                                                            
    m_weapon1 = 0;                                                            
    if (!m_weaponVec.empty())                                                 
        std::abort();                                                         
    for (int i = 0; i <= 2; ++i)
    {
        if (!m_weapons[i].empty())                                            
            std::abort();                                                     
        if (m_activeWeapons[i])                                               
            std::abort();                                                     
    }
    return result;
}

 
 
struct MatrixRow
{
    float x, y, z, w;

    MatrixRow() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) /* RECON: unverified */ {}

    MatrixRow& operator=(const MatrixRow& other)
    /* RECON: unverified */ {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
        return *this;
    }
};

struct MatrixRows
{
    MatrixRow row[4];

    MatrixRows& operator=(const MatrixRows& other)
    /* RECON: unverified */ {
        const MatrixRow r0 = other.row[0];
        row[0] = r0;
        const MatrixRow r1 = other.row[1];
        row[1] = r1;
        const MatrixRow r2 = other.row[2];
        row[2] = r2;
        const MatrixRow r3 = other.row[3];
        row[3] = r3;
        return *this;
    }
};

void SoldierTemplate::skeleton1P(const std::string& name)
/* RECON: different 33:32685 */ {
    bool loaded;
    anim::Skeleton* skeleton = new anim::Skeleton(name, &loaded, 0);    
    m_skeleton1P = skeleton;

    MatrixRows& inverse = reinterpret_cast<MatrixRows&>(m_bone0InverseTransform);
    inverse = reinterpret_cast<const MatrixRows&>(skeleton->m_bones[0].m_transform);
    MatrixRows transform;
    transform = inverse;
    m_bone0InverseTransform.setInverse(reinterpret_cast<const Mat4&>(transform));
}

 
void SoldierTemplate::skeleton3P(const std::string& name)
/* RECON: different 33:21779 */ {
    bool loaded = false;
    m_skeleton3P = new anim::Skeleton(name, &loaded, 0);                
}

 
 
void SoldierTemplate::animationSystem1P(const std::string& name)
/* RECON: different 33:58783 */ {
    m_animationSystem1P = animationSystemManagerGet(name);
}

void SoldierTemplate::animationSystem3P(const std::string& name)
/* RECON: different 33:61048 */ {
    m_animationSystem3P = animationSystemManagerGet(name);
}

 
 
void Soldier::initAnimation()
/* RECON: different 33:29362 */ {
    m_ragDoll = 0;
    m_hitByVehicleSpeedTicks = 0;
    m_helmetTime = 0.0f;

    m_explosionForce.x = 0.0f;
    m_explosionForce.y = 0.0f;
    m_explosionForce.z = 0.0f;
    m_explosionForceTime = 0.0f;

    m_byte27C = false;
    m_byte27D = false;
    m_float230 = 0.0f;

     
    m_headPosition.x = 0.0f;
    m_headPosition.y = 0.0f;
    m_headPosition.z = 0.0f;
    m_soldierLookIdleTime = g_soldierLookIdleTimeSource;

    m_inverseKinematicDisabled = false;
    m_byte27F[0] = false;                         
    m_byte27F[1] = false;                         

     
    anim::Skeleton* skeleton1P = new anim::Skeleton();
    m_animSkeleton = skeleton1P;
    *skeleton1P = *m_soldierTemplate->getSkeleton1P();

     
    anim::Skeleton* skeleton3P = new anim::Skeleton();
    m_collisionSkeleton = skeleton3P;
    *skeleton3P = *m_soldierTemplate->getSkeleton3P();

    m_animationSystem1P =
        animationSystemCreateInstance(m_soldierTemplate->getAnimationSystem1P());     
    m_animationSystem3P =
        animationSystemCreateInstance(m_soldierTemplate->getAnimationSystem3P());     

    m_characterMode = 1;
}

 
 
 
 
void Soldier::getPlayingAnimationInfo(float& length, float& time)
/* RECON: different 33:46082 */ {
    time = 0.0f;
    length = 0.0f;
    if (m_ragDoll)
        return;

     
     
    anim::IAnimationSystem* system = getAnimationSystem(m_characterMode);

    if (m_characterMode == 1)
    {
        const WeakPtr<IObject>::Ctrl* const weak = static_cast<const WeakPtr<IObject>::Ctrl*>(m_usedVehicleWeak);
        IObject* const used = weak ? weak->target : 0;
        if (used)
        {
            IObject* const usedAgain = weak ? weak->target : 0;
            IAnimatedBundle* animated = static_cast<IAnimatedBundle*>(
                usedAgain->queryInterface(IID_IAnimatedBundle));
            if (animated)
            {
                animated->setActiveAnimationSystem(m_characterMode);
                system = static_cast<anim::IAnimationSystem*>(
                    animated->getActiveAnimationSystem());
            }
        }
    }

    if (m_characterMode == 0)
    {
        IObject* const item = getItem(m_activeItemIndex);
        if (item && (item->getFlags() & 1u) == 0)
        {
            IAnimatedBundle* animated = static_cast<IAnimatedBundle*>(
                item->queryInterface(IID_IAnimatedBundle));
            if (animated)
            {
                animated->setActiveAnimationSystem(m_characterMode);
                system = static_cast<anim::IAnimationSystem*>(
                    animated->getActiveAnimationSystem());
                if (length < 0.0f)
                    system = getAnimationSystem(m_characterMode);
            }
        }
    }

    if (system)
        system->getPlayingAnimationLength(length, time, true);

    if (length < 0.0f)
    {
        if (getLadderId() || getGrapplingHookId() || getZiplineId())
        {
            length = 0.9f;
            time = ::fmodf(static_cast<float>(g_system->getExactTime()), length);
        }
        else
        {
            time = 0.0f;
            length = 0.0f;
        }
    }
}

 
void Soldier::setCharacterMode(int mode)
/* RECON: unverified */ {
    if (mode == m_characterMode)
        return;
    m_characterMode = mode;
    applyAnimationsOnSkeleton(0.0f, true);                    
}

 
IObject* SoldierTemplate::createObject() const
{
    return new Soldier(this);
}

 
void* SoldierTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_SoldierTemplate)
        return this;
    return BundleTemplate::queryImplementation(classId);
}

unsigned int SoldierTemplate::getClassID() const
{
    return CID_SoldierTemplate;
}

 
 
void Soldier::handleManDownActions(TemplateMessage message, IPlayer* player)
/* RECON: different 33:31948 */ {
    if (static_cast<int>(message) != 6)
        return;

    switch (player->getCurrentFiringButton())      
    {
    case io::PIFire:                               
#if !DEDICATED
         
         
         
         
        if (!isDedicated() && player == playerManager->getLocalHumanPlayer()
            && m_fireButtonState[0].translateMessage(message) == 7      
            && m_medicCalled < 3)
        {
            gameCallForSpecialist(player, static_cast<HudNodeTypes>(49));
            ++m_medicCalled;
        }
#endif
        break;

    case io::PIAltFire:                            
        m_fireButtonState[1].translateMessage(static_cast<TemplateMessage>(6));
        break;
    }
}

 
static int stub_196(int*) /* RECON: stub 33:47076 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_196(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_196(a); } return x+y+z; }  
void Soldier::say(ISound* sound, int sample)
{
    if (m_voiceSound)
    {
        m_voiceSound->stop();
        m_voiceSound->setParent(0);
        m_voiceSound->release();
        m_voiceSound = 0;
    }

    if (!sound)
        return;

    m_voiceSound = sound;
    sound->addRef();
    m_voiceSound->setParent(getSoldierSound());
    m_voiceSound->playSample(sample, 1);
}

 
void Soldier::startManDownEffect()
{
    if (getOccupingPlayer() != playerManager->getLocalHumanPlayer())          
        return;
    ICameraObject* const camera = getOccupingPlayer()->getCamera();            
    if (camera)
        camera->setViewMode(static_cast<CameraViewMode>(1), 0, false);         
    g_bfSound->startManDown();                                                 
    eventManager->postEvent(ECGameLogic, 13, g_bfSound->getTinnitusSetup(), 0.0f);    
}

 
 
void Soldier::stopManDownEffect()
{
    if (getOccupingPlayer() == playerManager->getLocalHumanPlayer())          
    {
        g_bfSound->stopManDown();                                              
        eventManager->postEvent(ECGameLogic, 13, g_bfSound->getTinnitusSetup(), 0.0f);
    }
    if (!isDedicated())
    {
        INametagManager* const nametags = SingletonServer::m_iNametagManager;  
        if (nametags)
            nametags->addTouchItem(getOccupingPlayer());                       
    }
}


 
void Soldier::setOccupyingPlayerWeak(void* block)
/* RECON: unverified */ {
    if (block)
        ++*static_cast<int*>(block);

    if (m_occupyingPlayerWeak.m_ctrl) // [CHOSEN, not recovered] check the same control pointer
    {
        int* count = &m_occupyingPlayerWeak.m_ctrl->refCount; // [CHOSEN, not recovered] access the same control count
        if ((*count)-- == 1)
            operator delete(m_occupyingPlayerWeak.m_ctrl); // [CHOSEN, not recovered] delete the same control block
    }
    m_occupyingPlayerWeak.m_ctrl = static_cast<WeakPtr<IPlayer>::Ctrl*>(block); // [CHOSEN, not recovered] store the same control pointer
}

 
 
bool Soldier::enter(IPlayer* player)
/* RECON: different 33:21429 */ {
    if (!player)
        return false;

     
     
     
     
     
    setOccupyingPlayerWeak(player->getWeakPtr().m_ctrl);
    m_isOccupied = true;
    m_weapon1 = 0;

     
    if (!player->setVehicle(this, getPcoId()))
    {
        setOccupyingPlayerWeak(0);           
        m_isOccupied = false;
        return false;
    }

     
    updateFlags(2u, 0u);
    m_team = getOccupingPlayer()->getTeam();
    if (m_kit)
        m_kit->setGeomIndex(-1);

     
    const Mat4& t = getAbsoluteTransformation();
    Vec3 forward;
    forward.x = t.m[8];        
    forward.y = 0.0f;
    forward.z = t.m[10];       

#if DEDICATED && !defined(_MSC_VER)
     
     
    
    forward=soldier_player_input_arithmetic::flattened(forward.x,forward.z,true);
    float dot=(((((((0))*((forward.y))))+((((0))*((forward.x))))))+((forward.z)));
    if ((((-1))>(dot))) dot=(-1);
    else if (((dot)>((1)))) dot=(1);
    float degrees=(((acosf(((float)(dot)))))*((57.295776f)));  
    if (!(((forward.x))>((0)))) degrees=-degrees;
    m_facingDegrees=((float)(degrees));
#else
    const float lenSq = forward.x * forward.x + forward.z * forward.z;
    if (fabsf(lenSq - 1.0f) >= 1.1920929e-7f)       
    {
        if (fabsf(lenSq) >= 1.1920929e-7f)
        {
            const float inv = 1.0f / sqrtf(lenSq);
            forward.x *= inv;
            forward.y *= inv;
            forward.z *= inv;
        }
        else
        {
            forward.x = 0.0f;
            forward.z = 0.0f;
        }
    }

    float dot = forward.z;                           
    if (dot < -1.0f) dot = -1.0f;
    else if (dot > 1.0f) dot = 1.0f;

    float degrees = acosf(dot) * 57.295776f;         
    if (forward.x <= 0.0f)
        degrees = -degrees;
    m_facingDegrees = degrees;
#endif

     
    if (aiConnectionIsUp() && getOccupingPlayer())
    {
        SoldierAiSeatPayload payload;
        payload.aiObject = object_detail::LayoutAccess::aiObject(this);    
        payload.otherAiObject = 0;
        payload.team = getOccupingPlayer()->getTeam();
        payload.id = getOccupingPlayer()->getId();
        payload.trailing = 0;                        
        eventManager->postEvent(static_cast<EventCategory>(3), 1, &payload, 0.0f);
    }

     
     
     
    for (int i=0;i!=2;++i)
        m_fireButtonState[i].reset();

     
     
    m_sprintState.setConstants(m_soldierTemplate->getSprintDissipationTime(),
                               m_soldierTemplate->getSprintRecoverTime(),
                               m_soldierTemplate->getSprintLimit());
    m_sprintState.reset();
    return true;
}


 
 
void Soldier::handleMessage(TemplateMessage message, IPlayer* player, bool remote)
/* RECON: different 33:37511 */ {
    const int m = static_cast<int>(message);

     
    if ((getFlags() & 1u) != 0 && m != 25 && m != 24)
        return;

    ArmorGLComp* armor = objectArmorComp(this);
     
    bool destroyed = false;
#if DEDICATED && !defined(_MSC_VER)
     
    if (armor->getStatus() == 1)
#else
    if (armor && armor->getStatus() == 1)
#endif
        destroyed = m_isOccupied;

    bool forwardToItem = false;

    switch (m)
    {
    case 6:                                        
    case 10:
        if (destroyed)
        {
            if (!remote)
                handleManDownActions(message, player);
        }
        else if (!getIsSprinting() || m != 6)      
        {
            forwardToItem = true;
        }
        break;

    case 24:                                       
    {
        if (!armor)
            abort();                               

        if (!remote && gameLogic->getGameStatus() == 1)
            m_soldierSound->die(armor->getLastDamageType() == 1);

        IPlayer* occupant = getOccupingPlayer();
        if (occupant && occupant->getVehicle() == occupant->getDefaultVehicle())
        {
            if (destroyed)
            {
                startManDownEffect();
                occupant->setIsManDown(true);
#if DEDICATED && !defined(_MSC_VER)
                const int delay=soldier_input_arithmetic::manDownDelay(serverSettings->getManDownTime());
                const unsigned tick=WorldPref::getTickCount();
                occupant->setSpawnAtTick(soldier_input_arithmetic::manDownDeadline(delay,tick));
#else
                 
                occupant->setSpawnAtTick(
                    static_cast<int>(serverSettings->getManDownTime() * 30.0f
                                     + WorldPref::getTickCount()));
#endif
                if (aiConnectionIsUp())
                {
                    SoldierAiPlayerPayload payload;
                    payload.aiObject = object_detail::LayoutAccess::aiObject(this);    
                    payload.playerId = getOccupingPlayer()->getId();
                    eventManager->postEvent(static_cast<EventCategory>(3), 6, &payload, 0.0f);
                }
            }

             
#if DEDICATED && !defined(_MSC_VER)
            armor=objectArmorComp(this);
            IPlayer* killer = armor ? armor->getLastHitPlayer() : 0;
#else
            IPlayer* killer = armor->getLastHitPlayer();
#endif

            if (killer && killer->getIsAlive() && occupant != killer)
                occupant->setTracePlayerId(armor->getLastHitPlayer()->getId());

             
             
            if (destroyed && !m_medicCalled
                && ((gameLogic->isServer() && occupant->getIsAIPlayer())
                    || occupant == playerManager->getLocalHumanPlayer()))
            {
                gameCallForSpecialist(occupant, static_cast<HudNodeTypes>(50));
                ++m_medicCalled;
#if !DEDICATED
                 
                 
                 
                 
                if (occupant == playerManager->getLocalHumanPlayer() && hudManager)
                    hudManager->onManDown();
#else
                playerManager->getLocalHumanPlayer();    
#endif
            }
        }
#if DEDICATED && !defined(_MSC_VER)
         
        reinterpret_cast<unsigned char*>(&m_isManDown)[0]=1;
#else
        m_isManDown = 1;
#endif
        break;
    }

    case 25:                                       
        stopManDownEffect();
        if (!remote)
            m_soldierSound->revive();
#if DEDICATED && !defined(_MSC_VER)
         
        reinterpret_cast<unsigned char*>(&m_isManDown)[0]=0;
#else
        m_isManDown = 0;
#endif
        reviveAnimations();
        m_medicCalled = 0;
        m_timeToEnableWeapon = g_soldierTimeToEnableWeapon;       
        if (gameLogic->isServer())
        {
             
             
            ServerGameLogic* sgl = static_cast<ServerGameLogic*>(gameLogic);
            if (!sgl->pickUpClosestKit(getOccupingPlayer(), this, 10.0f))
                sgl->getNewKit(getOccupingPlayer());

            if (getOccupingPlayer() && aiConnectionIsUp())
            {
                SoldierAiPlayerPayload payload;
                payload.aiObject = object_detail::LayoutAccess::aiObject(this);    
                payload.playerId = getOccupingPlayer()->getId();
                eventManager->postEvent(static_cast<EventCategory>(3), 7, &payload, 0.0f);
            }
        }
#if !DEDICATED
         
         
         
         
        if (!isDedicated() && playerManager->getLocalHumanPlayer() == getOccupingPlayer()
            && hudManager && hudManager->getVehicleInformation())
            hudManager->getVehicleInformation()->updateHudMode();
#endif
        break;

    case 28:
        forwardToItem = true;
        break;

    case 41:                                       
    case 42:                                       
        m_sprintState.handleTMSprint(m == 41);
        break;

    case 54:                                       
        if (!m_byte27F[1] && !remote)              
            m_soldierSound->trigger3PLanding();
        break;

    default:
        Bundle::handleMessage(message, player, remote);
        break;
    }

     
    if (m_ragDoll || !hasHandWeaponActive())
        forwardToItem = false;
    if (forwardToItem)
        sendMessageToItem(m_activeItemIndex, message, player, remote);
}


 
 
float Soldier::getYawRecoil()
{
    if (m_activeItemIndex == -1)
        return 0.0f;
    IObject* item = getItem(m_activeItemIndex);
    if (!item)
        return 0.0f;
    void* weapon = item->queryInterface(IID_IWeaponObject);      
    if (!weaponHasRecoil(weapon))                                
        return 0.0f;
    return weaponGetYawRecoil(weapon);                           
}

float Soldier::getPitchRecoil()
{
    if (m_activeItemIndex == -1)
        return 0.0f;
    IObject* item = getItem(m_activeItemIndex);
    if (!item)
        return 0.0f;
    void* weapon = item->queryInterface(IID_IWeaponObject);      
    if (!weaponHasRecoil(weapon))                                
        return 0.0f;
    return weaponGetPitchRecoil(weapon);                         
}

#if DEDICATED && !defined(_MSC_VER)
float Soldier::getRecoilExtended(bool pitch)
/* RECON: unverified */ {
     
    if (m_activeItemIndex==-1) return (0);
    IObject* item=getItem(m_activeItemIndex);
    if (!item) return (0);
    __typeof__(static_cast<IWeaponObject*>(item->queryInterface(IID_IWeaponObject))) weapon = static_cast<IWeaponObject*>(item->queryInterface(IID_IWeaponObject));
    if (!weaponHasRecoil(weapon)) return (0);
     
     
    if (typeid(*weapon)==typeid(GenericFireArm))
        return static_cast<GenericFireArm*>(weapon)->getRecoilExtended(pitch);
    return (pitch ? weapon->getPitchRecoil() : weapon->getYawRecoil());
}
#endif

 
 
float Soldier::getSoldierSpeed(int speedState) const
/* RECON: unverified */ {
    const int index = (speedState == 7) ? m_soldierSpeedIndex : speedState;
    float speed = g_soldierSpeeds[index];                        
    if (m_pose == 1 && const_cast<Soldier*>(this)->getOccupingPlayer())
        speed *= const_cast<Soldier*>(this)->getMouseSpeedMod();
    return speed;
}


 
 
bool Soldier::isWalking() const
/* RECON: different 33:40391 */ {
    bool result = false;
    Soldier* self = const_cast<Soldier*>(this);
    if (!self->getActiveWeapon(0))
        return result;

    IObject* weapon = self->getActiveWeapon(0);               
    void* iw = 0;
    if (weapon)
        iw = weapon->queryInterface(IID_IWeaponObject);
    if (weaponIsZoomed(iw))
        result = true;
    return result;
}

 
 
void Soldier::updateSpeedState()
/* RECON: different 33:11766 */ {
    int index;

    switch (m_pose)                                           
    {
    case 0:
        if (getIsSprinting())                                 
            index = 4;
        else
            index = isWalking() ? 2 : 3;
        break;

    case 1:
        index = 1;
        break;

    case 2:
        index = 0;
        break;

    case 3:
        index = getIsSprinting() ? 6 : 5;                     
        break;

    default:
        abort();                                              
    }

    m_soldierSpeedIndex = index;                              
}


 
 
void Soldier::updateSoldierSpawnPoint(SoldierPose pose)
{
    std::vector<IObject*> spawnPoints;
    findSpawnPoints(this, spawnPoints);

    for (int i = 0; i < static_cast<int>(spawnPoints.size()); ++i)
    {
        ISpawnPoint* point = static_cast<ISpawnPoint*>(
                                 spawnPoints[i]->queryInterface(IID_ISpawnPoint));
        point->setProneOnSpawn(pose == SoldierPose_Prone);        
    }
}

 
 
extern float fromStateToState[7][7];

void Soldier::updateWeaponIsActiveState()
/* RECON: different 33:59134 */ {
    if (m_activeItemIndex == -1)
    {
        int payload[2] = { -1, 0 };
        eventManager->postEvent(static_cast<EventCategory>(2), 31, this, 0.0f);
        eventManager->postEvent(static_cast<EventCategory>(2), 32, payload, 0.0f);
        return;                                                   
    }

     
    const bool stow = (m_byte38D
                       || m_isSkyDiving
                       || m_pose == SoldierPose_Swim
                       || m_ladderId
                       || m_isSwimming);

    if (m_weaponStowed)
    {
        if (!stow)                                                
        {
            m_animationSystem3P->clearTriggerMessage(0xFFFFu);
            IObject* item = getItem(m_activeItemIndex);
            IItemObject* io = item
                ? static_cast<IItemObject*>(item->queryInterface(IID_IItemObject))
                : 0;
            io->enableItem();                                     
        }
    }
    else if (stow)                                                
    {
        m_animationSystem3P->clearTriggerMessage(0xFFFFu);
        IObject* item = getItem(m_activeItemIndex);
        IItemObject* io = item
            ? static_cast<IItemObject*>(item->queryInterface(IID_IItemObject))
            : 0;
        io->disableItem();                                        
    }
    m_weaponStowed = stow;

     
    if (playerManager->getLocalHumanPlayer() == getOccupingPlayer())
    {
        int payload[2] = { m_activeItemIndex, 0 };
        eventManager->postEvent(static_cast<EventCategory>(2), 31, this, 0.0f);
        eventManager->postEvent(static_cast<EventCategory>(2), 32, payload, 0.0f);
    }
}


 
 
void Soldier::executePoseChange()
/* RECON: different 33:22584 */ {
     
    const float outgoingSpeed = getSoldierSpeed(7);
    const int   fromIndex     = m_soldierSpeedIndex;             

    m_poseChangeProgress = 0.0f;                                 
    m_soldierSpeed = outgoingSpeed;                              

    updateSoldierSpawnPoint(static_cast<SoldierPose>(m_requestedPose));

    handleMessage(static_cast<TemplateMessage>(66), getOccupingPlayer(), false);    
    m_pose = m_requestedPose;                                    
    handleMessage(static_cast<TemplateMessage>(67), getOccupingPlayer(), false);    

    updateWeaponIsActiveState();
    updateSpeedState();                                          

     
    m_poseChangeDuration = fromStateToState[fromIndex][m_soldierSpeedIndex];
}

 
 
float Soldier::getMouseSpeedMod()
/* RECON: different 33:45143 */ {
    if (!getOccupingPlayer())
        return 1.0f;

    if (!getOccupingPlayer()->getCamera())                        
        abort();                                                  

    const float playerFov = getOccupingPlayer()->getFov();        
    ICameraObject* camera = getOccupingPlayer()->getCamera();
    const float activeFov = camera->getActiveFOV();               

    float mod = 1.0f;
    if (activeFov > playerFov)                                    
        mod = playerFov / activeFov;

    IObject* item = getItem(m_activeItemIndex);
    if (item)
    {
        void* weapon = item->queryInterface(IID_IWeaponObject);
        if (weapon)
            mod *= weaponSpeedMod(weapon);
    }
    return mod;
}


 
bool Soldier::soldierCanGoProne()
/* RECON: different 33:45400 */ {
    const Vec3 here = getAbsolutePosition();
    const float radius = getSoldierRadius();

    IHeightmapCluster* cluster = reinterpret_cast<IHeightmapCluster*>(heightmapCluster);
    const float water = cluster->getWaterLevelInWorldCoords(here);           

#if DEDICATED && !defined(_MSC_VER)
    return soldier_arithmetic::canGoProne(radius,here.y,g_proneWaterClearance,
        (water),m_poseTimers[0],m_poseTimers[3]);
#else
    if (water <= radius + here.y - g_proneWaterClearance && m_poseTimers[0] <= 0.0f)
        return m_poseTimers[3] <= 0.0f;
    return false;
#endif
}

 
 
void Soldier::updateSoldierPose(bool prone, bool crouch)
/* RECON: different 33:53267 */ {
    if (m_isSwimming || m_isSkyDiving)
        return;                                               

    if (prone)
    {
        if (m_poseInputLatch & 2)
            return;                                           

        int pose = m_pose;
        const int fallback = (
#if DEDICATED && !defined(_MSC_VER)
            static_cast<unsigned int>(pose)<2u
#else
            pose < 2
#endif
            ) ? pose : 0;           
        int requested = fallback;

        if (pose != 2 ||
#if DEDICATED && !defined(_MSC_VER)
            !(((0))>=((m_poseTimers[2]))))
#else
            m_poseTimers[2] > 0.0f)
#endif
        {
            if (soldierCanGoProne())
                requested = 2;
#if DEDICATED && !defined(_MSC_VER)
             
            pose=m_pose;
#endif
        }

        m_requestedPose = requested;

        if (pose == 2 && requested == 0)                      
        {
            m_poseTimers[1] = g_poseUpTimerA;
            m_poseTimers[3] = g_poseUpTimerB;
            m_float3B4      = g_poseUpTimerC;
        }
        if (pose == 0 && m_requestedPose == 2)                
            m_poseTimers[2] = g_poseDownTimer;

        m_poseInputLatch |= 2;                                
        return;
    }

    m_poseInputLatch &= ~2;                                   

    if (crouch)
    {
        if (!(m_poseInputLatch & 1))                          
        {
            m_poseInputLatch = (m_poseInputLatch & ~3) | 1;
            m_requestedPose = 1;
        }
        if (m_pose == 2 && m_requestedPose == 1)              
        {
            m_poseTimers[1] = g_poseUpTimerA;
            m_poseTimers[3] = g_poseUpTimerB;
            m_float3B4      = g_poseUpTimerC;
        }
    }
    else
    {
        const bool wasCrouching = (m_pose == 1);
        m_poseInputLatch &= ~3;                               
        if (wasCrouching)
            m_requestedPose = 0;                              
    }
}

 
 
void Soldier::updateTransformation()
/* RECON: different 33:15148 */ {
    if (m_ragDoll)
        return;                                               

    Mat4 yaw;
    float* row = yaw.m;
    for (int i = 3; i != -1; --i)
    {
        row[0] = 0.0f;
        row[1] = 0.0f;
        row[2] = 0.0f;
        row[3] = 0.0f;
        row += 4;
    }
    yaw.m[0] = 1.0f;  yaw.m[1] = 0.0f;  yaw.m[2] = 0.0f;  yaw.m[3] = 0.0f;
    yaw.m[4] = 0.0f;  yaw.m[5] = 1.0f;  yaw.m[6] = 0.0f;  yaw.m[7] = 0.0f;
    yaw.m[8] = 0.0f;  yaw.m[9] = 0.0f;  yaw.m[10] = 1.0f; yaw.m[11] = 0.0f;
    yaw.m[12] = 0.0f; yaw.m[13] = 0.0f; yaw.m[14] = 0.0f; yaw.m[15] = 1.0f;
    setRotateYDeg(yaw, m_facingDegrees);

    const WeakPtr<IObject>::Ctrl* block =
        static_cast<const WeakPtr<IObject>::Ctrl*>(m_usedVehicleWeak);
    IObject* vehicle = block ? block->target : 0;
    if (vehicle)
    {
        IPlayerControlObjectTemplate* pcoTemplate =
            static_cast<IPlayerControlObjectTemplate*>(
                vehicle->getTemplate()->queryInterface(IID_IPlayerControlObjectTemplate));
        if (pcoTemplate)
        {
            const Mat4& seat = pcoTemplate->getSeatTransformation();
            Mat4 seated;
            float* row = seated.m;
            for (int i = 3; i != -1; --i)
            {
                row[0] = 0.0f;
                row[1] = 0.0f;
                row[2] = 0.0f;
                row[3] = 0.0f;
                row += 4;
            }
            seated.m[0] = seated.m[5] = seated.m[10] = seated.m[15] = 1.0f;
            seated.mult(yaw, seat);
            setRelativeTransformation(seated);
        }
         
    }
    else if (!getParent())
    {
        const Vec3& here = getAbsolutePosition();
        yaw.m[12] = here.x;
        yaw.m[13] = here.y;
        yaw.m[14] = here.z;
        setAbsoluteTransformation(yaw);
    }
     
}


 
 
 
void Soldier::updateSoldierSpeed(bool inAir, float forwardInput, const Vec3& forwardAxis,
                                 float strafeInput, const Vec3& strafeAxis, float dt)
/* RECON: different 33:44196 */ {
#if DEDICATED && !defined(_MSC_VER)
    
     
     
    if (getIsSprinting() || m_isSwimming) strafeInput=0;
    float speed=(getSoldierSpeed(7));
    if ((((m_poseChangeDuration))>((m_poseChangeProgress)))) {
        const float progress=(((m_poseChangeProgress))+((dt)));
        speed=soldier_arithmetic::poseSpeed(((float)(speed)),m_soldierSpeed,progress,m_poseChangeDuration,m_poseChangeProgress);
    }
    float jumpSpeed=0;
    if (inAir && m_float274<0 && m_float278>0) {
        speed=(((((m_float278))*((0.5f))))*((g_jumpSpeedFactor)));
        jumpSpeed=((float)(speed));
    }
    const float fRate=forwardInput==0 ? g_inputReleaseRate : g_inputPressRate;
    m_smoothedForward=((float)(soldier_arithmetic::smoothedInput(forwardInput,m_smoothedForward,fRate)));
    if (((fabsf((m_smoothedForward)))<((0.001f)))) m_smoothedForward=0;
    const float sRate=strafeInput==0 ? g_inputReleaseRate : g_inputPressRate;
    const float strafe=soldier_arithmetic::smoothedInput(strafeInput,m_smoothedStrafe,sRate);
    m_smoothedStrafe=((float)(strafe));
    if (((fabsf(strafe))<((0.001f)))) m_smoothedStrafe=0;
    Vec3 dir=soldier_arithmetic::direction(forwardAxis,m_smoothedForward,strafeAxis,m_smoothedStrafe);
    const float directionSq=(((((m_smoothedForward))*((m_smoothedForward))))+((((m_smoothedStrafe))*((m_smoothedStrafe)))));
    float mag=sqrtf(directionSq);
    if (((mag)!=(mag))) {
         
        speed=(((float)(speed)));
        mag=(::sqrtf(((float)(directionSq))));
    }
    if (((mag)>((1)))) {
        const float inverse=(((1))/(mag));
        dir.x=((float)((((dir.x))*(inverse)))); dir.y=((float)((((dir.y))*(inverse)))); dir.z=((float)((((dir.z))*(inverse))));
    }
    SoldierResponsePhysics* response=soldierResponsePhysics(this);
    if (!response) abort();
    if (inAir) {
        if (m_float274<0 && m_float278>0) {
            const float savedSpeed=((float)(speed));
            PointPhysicsNode* node=soldierPhysicsNode(this);
            const Vec3 before=node->getPositionalSpeed();
            const float beforeHoriz=((float)(drag_arithmetic::root((((((((before.z))*((before.z))))+((0))))+((((before.x))*((before.x))))))));
            Vec3 added(((float)((((((dir.x))*((savedSpeed))))*((g_speedToVelocity))))),
                ((float)((((((0))*((savedSpeed))))*((g_speedToVelocity))))),
                ((float)((((((dir.z))*((savedSpeed))))*((g_speedToVelocity))))));
            node->addPositionalSpeed(added);
            const Vec3 after=node->getPositionalSpeed();
            const float afterHoriz=drag_arithmetic::root((((((((after.z))*((after.z))))+((0))))+((((after.x))*((after.x))))));
            if (beforeHoriz>jumpSpeed && ((afterHoriz)>((beforeHoriz)))) {
                const float k=(((beforeHoriz))/(afterHoriz));
                const Vec3 capped(((float)((((after.x))*(k)))),before.y,((float)((((after.z))*(k)))));
                node->setPositionalSpeed(capped);
            }
        }
    } else {
        const Vec3 surface(((float)((((((dir.x))*(speed)))*((g_speedToVelocity))))),
            ((float)((((((dir.y))*(speed)))*((g_speedToVelocity))))),
            ((float)((((((dir.z))*(speed)))*((g_speedToVelocity))))));
        response->setSurfacePositionalSpeed(surface);
    }
#else
    if (getIsSprinting() || m_isSwimming)
        strafeInput = 0.0f;                                   

    float speed = getSoldierSpeed(7);

     
    if (m_poseChangeDuration > m_poseChangeProgress)
    {
        const float from = m_soldierSpeed;
        m_poseChangeProgress += dt;
        speed = (speed - from) * m_poseChangeProgress / m_poseChangeDuration + from;
    }

    float jumpSpeed = 0.0f;
    if (inAir && m_float274 < 0.0f && m_float278 > 0.0f)
    {
        jumpSpeed = m_float278 * 0.5f * g_jumpSpeedFactor;
        speed = jumpSpeed;
    }

     
    const float fRate = (forwardInput == 0.0f) ? g_inputReleaseRate : g_inputPressRate;
    m_smoothedForward += fRate * (forwardInput - m_smoothedForward);
    if (fabsf(m_smoothedForward) < 0.001f)
        m_smoothedForward = 0.0f;

    const float sRate = (strafeInput == 0.0f) ? g_inputReleaseRate : g_inputPressRate;
    m_smoothedStrafe += sRate * (strafeInput - m_smoothedStrafe);
    if (fabsf(m_smoothedStrafe) < 0.001f)
        m_smoothedStrafe = 0.0f;

     
    Vec3 dir;
    dir.x = forwardAxis.x * m_smoothedForward + strafeAxis.x * m_smoothedStrafe;
    dir.y = forwardAxis.y * m_smoothedForward + strafeAxis.y * m_smoothedStrafe;
    dir.z = forwardAxis.z * m_smoothedForward + strafeAxis.z * m_smoothedStrafe;

    const float mag = sqrtf(m_smoothedForward * m_smoothedForward
                          + m_smoothedStrafe  * m_smoothedStrafe);
    if (mag > 1.0f)
    {
        const float inv = 1.0f / mag;
        dir.x *= inv; dir.y *= inv; dir.z *= inv;
    }

    SoldierResponsePhysics* response = soldierResponsePhysics(this);       
    if (!response)
        abort();                                              

    if (inAir)
    {
        if (m_float274 < 0.0f && m_float278 > 0.0f)
        {
            PointPhysicsNode* node = soldierPhysicsNode(this);             

            const Vec3 before = node->getPositionalSpeed();
            const float beforeHoriz = sqrtf(before.x * before.x + before.z * before.z);

            Vec3 add;
            add.x = dir.x * speed * g_speedToVelocity;
            add.y = 0.0f;                                     
            add.z = dir.z * speed * g_speedToVelocity;
            node->addPositionalSpeed(add);

            const Vec3 after = node->getPositionalSpeed();
            const float afterHoriz = sqrtf(after.x * after.x + after.z * after.z);

             
            if (beforeHoriz > jumpSpeed && afterHoriz > beforeHoriz)
            {
                const float k = beforeHoriz / afterHoriz;
                Vec3 capped;
                capped.x = after.x * k;
                capped.y = before.y;                          
                capped.z = after.z * k;
                node->setPositionalSpeed(capped);
            }
        }
    }
    else
    {
         
        Vec3 surface;
        surface.x = dir.x * speed * g_speedToVelocity;
        surface.y = dir.y * speed * g_speedToVelocity;
        surface.z = dir.z * speed * g_speedToVelocity;
        response->setSurfacePositionalSpeed(surface);         
    }
#endif
}

 
 
void Soldier::updateCameraTransformation()
/* RECON: different 33:67965 */ {
    if (m_ragDoll)
        return;                                               

     
    if (m_lookLeftRightAngle < -g_lookAngleLimits[0])      m_lookLeftRightAngle = -g_lookAngleLimits[0];
    else if (m_lookLeftRightAngle > g_lookAngleLimits[0])  m_lookLeftRightAngle =  g_lookAngleLimits[0];

    if (m_lookUpDownAngle < -g_lookAngleLimits[1])         m_lookUpDownAngle = -g_lookAngleLimits[1];
    else if (m_lookUpDownAngle > g_lookAngleLimits[1])     m_lookUpDownAngle =  g_lookAngleLimits[1];

     
    float yaw   = m_cameraYaw + m_lookLeftRightAngle;                     
#if DEDICATED && !defined(_MSC_VER)
    __typeof__((((m_lookUpDownAngle))+((m_cameraPitch)))) livePitch = (((m_lookUpDownAngle))+((m_cameraPitch)));
    if ((((-g_lookAngleLimits[1]))>(livePitch))) livePitch=(-g_lookAngleLimits[1]);
    else if (((livePitch)>((g_lookAngleLimits[1])))) livePitch=(g_lookAngleLimits[1]);
    const float pitch=((float)(livePitch));
#else
    float pitch = m_lookUpDownAngle + m_cameraPitch;                      
    if (pitch < -g_lookAngleLimits[1])     pitch = -g_lookAngleLimits[1];
    else if (pitch > g_lookAngleLimits[1]) pitch =  g_lookAngleLimits[1];
#endif

     
    IObject* vehicle = getUsedVehicle();
    if (vehicle)
    {
        IPlayerControlObjectTemplate* pcoTemplate =
            static_cast<IPlayerControlObjectTemplate*>(
                vehicle->getTemplate()->queryInterface(IID_IPlayerControlObjectTemplate));
        if (pcoTemplate)
        {
            const float vehicleYawMin = pcoTemplate->getSeatLeftRotationLimit();    
            const float vehicleYawMax = pcoTemplate->getSeatRightRotationLimit();   

            const float lim = g_lookAngleLimits[0];
#if DEDICATED && !defined(_MSC_VER)
             
            if (yaw>lim) {
                const __typeof__((((yaw))-((lim)))) over = (((yaw))-((lim)));
                if (((((over)+((m_facingDegrees))))>((vehicleYawMax))))
                    yaw=((float)((((yaw))-(over))));
            } else if (yaw < -lim) {
                const __typeof__((((lim))+((yaw)))) over = (((lim))+((yaw)));
                if ((((vehicleYawMin))>(((over)+((m_facingDegrees))))))
                    yaw=((float)((((yaw))-(over))));
            }
#else
            bool withinVehicle = true;
            float over = 0.0f;

            if (yaw > lim)
            {
                over = yaw - lim;
                withinVehicle = (over + m_facingDegrees <= vehicleYawMax);
            }
            else if (yaw < -lim)
            {
                over = lim + yaw;
                withinVehicle = (vehicleYawMin <= over + m_facingDegrees);
            }
            if (!withinVehicle)
                yaw -= over;
#endif
        }
    }

    ICameraObject* camera = getSoldierCamera();
    if (!camera)
        abort();                                              
    IObject* cameraObject = static_cast<IObject*>(camera->queryInterface(IID_IObject));

     
    const int pose = getParent() ? 1 : m_pose;

    const Vec3 here = cameraObject->getRelativePosition();                

    Mat4 pitchM = Mat4::getIdentity();  setRotateXDeg(pitchM, pitch);
    Mat4 yawM   = Mat4::getIdentity();  setRotateYDeg(yawM,   yaw);
    Mat4 out    = Mat4::getIdentity();
    out.rotMult(pitchM, yawM);                                

    const float follow = (pose == 1) ? g_cameraFollowCrouch
                       : (pose == 2) ? g_cameraFollowProne
                                     : g_cameraFollowDefault;

     
     
    const Vec3& target = getPoseCameraPosition(pose);       

     
#if DEDICATED && !defined(_MSC_VER)
    out.m[12]=soldier_animation_arithmetic::blend((target.x),here.x,(follow));
    out.m[13]=soldier_animation_arithmetic::blend((target.y),here.y,(follow));
    out.m[14]=soldier_animation_arithmetic::blend((target.z),here.z,(follow));
#else
    out.m[12] = here.x + (target.x - here.x) * follow;
    out.m[13] = here.y + (target.y - here.y) * follow;
    out.m[14] = here.z + (target.z - here.z) * follow;
#endif

    cameraObject->setRelativeTransformation(out);             
}


 
 
void Soldier::handlePlayerInput(IPlayer* player, const io::PlayerInput& input,
                                float dt, unsigned int flags)
/* RECON: different 33:43186 */ {
     
    if (!(flags & 4u))
    {
#if DEDICATED && !defined(_MSC_VER)
        soldier_player_input_arithmetic::decay(m_float274,dt);
        soldier_player_input_arithmetic::decay(m_float278,dt);
#else
        if (m_float274 > 0.0f) { m_float274 -= dt; if (m_float274 <= 0.0f) m_float274 = -1.0f; }
        if (m_float278 > 0.0f) { m_float278 -= dt; if (m_float278 <= 0.0f) m_float278 = -1.0f; }
#endif
    }

     
    if (m_inputSuppressTimer > 0.0f)
    {
        m_inputSuppressTimer -= dt;
        return;
    }

     
    IObject* parent = getParent();
    const bool parented = (parent != 0);                         
    m_cameraYaw   = 0.0f;                                     
    m_cameraPitch = 0.0f;                                     

     
    if (parented && !hasHandWeaponActive())
        return;

     
    ICameraObject* camera = getSoldierCamera();
    if (!camera)
        abort();
    camera->queryInterface(IID_IObject);

     
    io::PlayerInput filtered = input;

     
    if (m_byte399 && mappedInput(filtered, io::PIUse) == 0.0f)
        m_byte399 = false;

     
    ArmorGLComp* armor = objectArmorComp(this);
    if (!armor)
        abort();

     
    if (armor->getStatus() == 1)
    {
#if DEDICATED && !defined(_MSC_VER)
         
         
        
        float x=(((mappedInput(filtered,io::PIMouseLookX)))*((g_lookFactorX)));
        float y=(((mappedInput(filtered,io::PIMouseLookY)))*((g_lookFactorY)));
        if ((((0.001f))>(fabsf((((float)(x))))))) x=(0);
        if ((((0.001f))>(fabsf(y)))) y=(0);
#else
         
        float x=mappedInput(filtered,io::PIMouseLookX)*g_lookFactorX;
        float y=mappedInput(filtered,io::PIMouseLookY)*g_lookFactorY;
        if (std::fabs(x)<0.001f) x=0;
        if (std::fabs(y)<0.001f) y=0;
#endif
        m_yawDeltaThisTick=0;
        m_pitchDeltaThisTick=0;
        m_facingDegrees=0;
        m_float214=0;
#if DEDICATED && !defined(_MSC_VER)
        m_lookLeftRightAngle=((float)(((x)+((m_lookLeftRightAngle)))));
        m_lookUpDownAngle=((float)(((y)+((m_lookUpDownAngle)))));
#else
        m_lookLeftRightAngle+=x;
        m_lookUpDownAngle+=y;
#endif
        updateCameraTransformation();
        return;
    }

     
    for (std::list<IObject*>::iterator it = m_playerInputs.begin();
         it != m_playerInputs.end(); ++it)
    {
        IObject* child = *it;
        if (!child)
            abort();                                          
        child->handlePlayerInput(player, input, dt, flags);
    }

     
    float jumpAxis   = deadzoneAction(mappedInput(filtered, io::PIAction));     
    float proneAxis  = deadzoneAction(mappedInput(filtered, io::PILie));        
#if DEDICATED && !defined(_MSC_VER)
    float forwardAxis=soldier_player_input_arithmetic::axis(mappedInput(filtered,io::PIThrottle));
    float strafeAxis=soldier_player_input_arithmetic::axis(mappedInput(filtered,io::PIYaw));
#else
    float forwardAxis = conditionAxis(mappedInput(filtered, io::PIThrottle));   
    float strafeAxis  = conditionAxis(mappedInput(filtered, io::PIYaw));        
#endif

     
     
    if (m_thirdSpeedOnce)
    {
        forwardAxis /= 3.0f;
        m_thirdSpeedOnce = false;
    }

     
     
     
    if (m_poseTimers[1] > 0.0f)
        jumpAxis = 0.0f;
    if (m_isSwimming)
        jumpAxis = 0.0f;

    bool wantsJump  = false;
    bool wantsProne = false;
    if (jumpAxis != 0.0f)
    {
        wantsJump = true;
        if (m_pose)                                           
            jumpAxis = 0.0f;
    }
    if (proneAxis != 0.0f)
        wantsProne = true;

     
    if (parented)
    {
        wantsJump = false;
        wantsProne = false;
        strafeAxis = 0.0f;
        forwardAxis = 0.0f;
        jumpAxis = 0.0f;
    }

     
     
     
    float lookX = mappedInput(filtered, io::PIMouseLookX) * g_lookFactorX;
    float lookY = mappedInput(filtered, io::PIMouseLookY) * g_lookFactorY;
    if (std::fabs(lookX) < 0.001f) lookX = 0.0f;
    if (std::fabs(lookY) < 0.001f) lookY = 0.0f;

     
     
    if (getOccupingPlayer())
    {
        const float mouseSpeedMod = getMouseSpeedMod();
#if DEDICATED && !defined(_MSC_VER)
        lookX=((float)((((lookX))*((mouseSpeedMod)))));
        lookY=((float)((((lookY))*((mouseSpeedMod)))));
#else
        lookX *= mouseSpeedMod;
        lookY *= mouseSpeedMod;
#endif
    }

#if DEDICATED && !defined(_MSC_VER)
     
     
    const float yawDelta=((float)(((getRecoilExtended(false))+((lookX)))));
    const __typeof__(((getRecoilExtended(true))+((lookY)))) pitchDeltaRegister = ((getRecoilExtended(true))+((lookY)));
    const float pitchDelta=((float)(pitchDeltaRegister));
#else
    const float yawDelta   = getYawRecoil()   + lookX;
    const float pitchRecoil = getPitchRecoil();
    const float pitchDelta = pitchRecoil + lookY;
#endif
     
     
    m_pitchDeltaThisTick = pitchDelta;                                 
    m_yawDeltaThisTick = yawDelta;                                     
#if DEDICATED && !defined(_MSC_VER)
    m_lookUpDownAngle=((float)(((pitchDeltaRegister)+((m_lookUpDownAngle)))));
#else
    m_lookUpDownAngle += pitchDelta;
#endif
#if !defined(_WIN32)
    {
         
         
        static const bool lookTrace = std::getenv("BF2_LOOK_TRACE") != 0;
        if (lookTrace && getOccupingPlayer() && (pitchDelta != 0.0f || yawDelta != 0.0f))
        {
            std::fprintf(stderr, "[LOOK] tick=%d flags=%u lookY=%.4f recoilP=%.4f lookX=%.4f recoilY=%.4f -> upDown=%.3f camPitch=%.3f\n",
                         (int) WorldPref::getTickCount(), flags, (double) lookY, (double) (pitchDelta - lookY),
                         (double) lookX, (double) (yawDelta - lookX), (double) m_lookUpDownAngle, (double) m_cameraPitch);
            std::fflush(stderr);
        }
    }
#endif

     
     
    float vehicleYawMin = -9999.0f;
    float vehicleYawMax =  9999.0f;
    IObject* vehicle = getUsedVehicle();
    if (vehicle)
    {
        IPlayerControlObjectTemplate* pcoTemplate =
            static_cast<IPlayerControlObjectTemplate*>(
                vehicle->getTemplate()->queryInterface(IID_IPlayerControlObjectTemplate));
        if (pcoTemplate)
        {
            vehicleYawMin = pcoTemplate->getSeatLeftRotationLimit();    
            vehicleYawMax = pcoTemplate->getSeatRightRotationLimit();  
        }
    }

    float appliedYaw = yawDelta;
    const float lookLimit = g_lookAngleLimits[0];

     
     
    if (std::fabs(forwardAxis) > 0.01f)
    {
        if (m_lookLeftRightAngle != 0.0f)
            m_float214 = m_lookLeftRightAngle;
    }
    else
    {
#if DEDICATED && !defined(_MSC_VER)
         
         
        const __typeof__((((yawDelta))+((m_lookLeftRightAngle)))) side = (((yawDelta))+((m_lookLeftRightAngle)));
        m_lookLeftRightAngle=((float)(side));
        if (((side)>=((lookLimit)))) {
            if (vehicle) m_lookLeftRightAngle=lookLimit;
            else m_float214=((float)(side));
        } else if (((-(lookLimit))>=(side))) {
            if (vehicle) m_lookLeftRightAngle=-lookLimit;
            else m_float214=((float)(side));
        } else appliedYaw=0;
#else
        m_lookLeftRightAngle += yawDelta;
        if (m_lookLeftRightAngle >= lookLimit)
        {
            if (vehicle)
                m_lookLeftRightAngle = lookLimit;
            else
                m_float214 = m_lookLeftRightAngle;
        }
        else if (m_lookLeftRightAngle <= -lookLimit)
        {
            if (vehicle)
                m_lookLeftRightAngle = -lookLimit;
            else
                m_float214 = m_lookLeftRightAngle;
        }
        else
        {
            appliedYaw = 0.0f;
        }
#endif
    }

     
     
    if (std::fabs(m_float214) > 0.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        
        const float pending=(m_float214);
        const float requested=((((pending)>((0))) ? (1) : (-1))*((g_maxTurnRatePerTick)));
        const float step=((requested)>((0)))
            ? (!((requested)>(pending)) ? requested : pending)
            : (((requested)>(pending)) ? requested : pending);
        m_float214=((float)(((pending)-(step))));
        m_lookLeftRightAngle=((float)((((m_lookLeftRightAngle))-(step))));
        appliedYaw=((float)(((step)+((appliedYaw)))));
#else
        const float sign = (m_float214 > 0.0f) ? 1.0f : -1.0f;
        const float requestedStep = sign * g_maxTurnRatePerTick;
         
         
        const float step = requestedStep > 0.0f
                               ? std::min(requestedStep, m_float214)
                               : std::max(requestedStep, m_float214);

        m_float214           -= step;
        m_lookLeftRightAngle -= step;
        appliedYaw           += step;
#endif
    }

     
#if DEDICATED && !defined(_MSC_VER)
    m_facingDegrees=soldier_player_input_arithmetic::facing(m_facingDegrees,appliedYaw,vehicleYawMin,vehicleYawMax);
#else
    m_facingDegrees += appliedYaw;                            
    while (m_facingDegrees >=  360.0f) m_facingDegrees -= 360.0f;
    while (m_facingDegrees <= -360.0f) m_facingDegrees += 360.0f;

    if (m_facingDegrees < vehicleYawMin)      m_facingDegrees = vehicleYawMin;
    else if (m_facingDegrees > vehicleYawMax) m_facingDegrees = vehicleYawMax;
#endif

    updateCameraTransformation();

     
    if (parented)
    {
         
         
        m_isSwimming = false;
        if (m_pose != m_requestedPose)
            executePoseChange();
    }
    else
    {
        PointPhysicsNode* node = soldierPhysicsNode(this);
        SoldierResponsePhysics* response = soldierResponsePhysics(this);
        if (!node)
            abort();                                          

         
         
        m_isSwimming=response->m_isFloating;  
        if (m_isSwimming && m_pose != SoldierPose_Swim)
        {
            m_requestedPose = SoldierPose_Swim;
            executePoseChange();
        }
        else if (!m_isSwimming &&
                 (m_pose == SoldierPose_Swim || m_requestedPose == SoldierPose_Swim))
        {
            m_requestedPose = SoldierPose_Stand;
            executePoseChange();
        }

         
         
        const Vec3& currentSpeed = node->getPositionalSpeed();

         
        const Mat4& move = getMovementMatrix();
#if DEDICATED && !defined(_MSC_VER)
        Vec3 forwardDir=soldier_player_input_arithmetic::flattened(move.m[8],move.m[10],false);
        Vec3 strafeDir=soldier_player_input_arithmetic::flattened(move.m[0],move.m[2],true);
#else
        Vec3 forwardDir = normalisedXZ(move.m[8], move.m[10]);
        Vec3 strafeDir  = normalisedXZ(move.m[0], move.m[2]);
#endif

        updateSpeedState();

        const bool hasGroundUnderFoot = response && response->m_byteFA;  
        if (hasGroundUnderFoot && jumpAxis != 0.0f)
        {
             
             
            m_fireDelayAfterJump = g_fireDelayAfterJump;
            m_poseTimers[0]      = g_proneDelayAfterJump;
            m_poseTimers[4]      = g_sprintRechargeDelayAfterJump;
            m_float278           = 2.0f;
            if (response->m_feetContactNormal.y < 0.80000001f)  
                m_float274 = 0.5f;

#if DEDICATED && !defined(_MSC_VER)
            __typeof__(soldier_player_input_arithmetic::jump(currentSpeed,forwardDir,strafeDir,g_jumpLengthFactor)) jump = soldier_player_input_arithmetic::jump(currentSpeed,forwardDir,strafeDir,g_jumpLengthFactor);
            const float speed=getSoldierSpeed(7);
            soldier_player_input_arithmetic::clipJump(jump,speed,g_jumpLengthFactor);
            Vec3 jumpVelocity=jump.velocity;
            jumpVelocity.y=((float)((((6))*((g_jumpFactor)))));
#else
            const float alongForward =
                (currentSpeed.x * forwardDir.x + currentSpeed.y * forwardDir.y
                 + currentSpeed.z * forwardDir.z) * g_jumpLengthFactor;
            const float alongStrafe =
                (currentSpeed.x * strafeDir.x + currentSpeed.y * strafeDir.y
                 + currentSpeed.z * strafeDir.z) * g_jumpLengthFactor;

            Vec3 jumpVelocity;
            jumpVelocity.x = forwardDir.x * alongForward + strafeDir.x * alongStrafe;
            jumpVelocity.y = forwardDir.y * alongForward + strafeDir.y * alongStrafe;
            jumpVelocity.z = forwardDir.z * alongForward + strafeDir.z * alongStrafe;

            const float jumpLength = sqrtf(jumpVelocity.x * jumpVelocity.x
                                         + jumpVelocity.y * jumpVelocity.y
                                         + jumpVelocity.z * jumpVelocity.z);
            const float maxJumpLength = getSoldierSpeed(7) * g_jumpLengthFactor;
            if (jumpLength > maxJumpLength)
            {
                const float scale = maxJumpLength / jumpLength;
                jumpVelocity.x *= scale;
                jumpVelocity.y *= scale;
                jumpVelocity.z *= scale;
            }

            jumpVelocity.y = 6.0f * g_jumpFactor;
#endif
            node->setLocalLinearSpeed(Vec3::getZero());
            node->setPositionalAcceleration(jumpVelocity);
            node->setPositionalSpeed(jumpVelocity);

#if DEDICATED && !defined(_MSC_VER)
            __typeof__((((m_sprintState.m_stamina))-((m_soldierTemplate->m_sprintLossAtJump)))) remaining = (((m_sprintState.m_stamina))-((m_soldierTemplate->m_sprintLossAtJump)));
            if (!((remaining)>((0)))) remaining=(0);
            const float stamina=((float)(remaining));
#else
            float stamina = m_sprintState.m_stamina - m_soldierTemplate->m_sprintLossAtJump;
            if (stamina <= 0.0f)
                stamina = 0.0f;
#endif
            m_sprintState.setStamina(stamina);
        }

         
         
        if ((response && response->m_byteFA) || m_isSwimming)
        {
            updateSoldierSpeed(false, forwardAxis, forwardDir,
                               strafeAxis, strafeDir, dt);
        }
        else if (m_isSkyDiving)
        {
            Vec3 skydiveDirection;
            skydiveDirection.x = move.m[8];
            skydiveDirection.y = move.m[9];
            skydiveDirection.z = move.m[10];
            if (skydiveDirection.y > 0.0f)
#if DEDICATED && !defined(_MSC_VER)
                skydiveDirection=soldier_player_input_arithmetic::flattened(skydiveDirection.x,skydiveDirection.z,true);
#else
                skydiveDirection = normalisedXZ(skydiveDirection.x, skydiveDirection.z);
#endif

            Vec3 acceleration;
            acceleration.x = skydiveDirection.x * g_skydiveSpeed;
            acceleration.y = skydiveDirection.y * g_skydiveSpeed;
            acceleration.z = skydiveDirection.z * g_skydiveSpeed;
            node->addAccelerationAtRelativePosition(Vec3::getZero(), acceleration);
        }
        else
        {
            updateSoldierSpeed(true, forwardAxis, forwardDir,
                               strafeAxis, strafeDir, dt);
        }

         
        Vec3 rotation;
        rotation.x = 0.0f;
        rotation.y = appliedYaw / dt;
        rotation.z = 0.0f;
         
#if DEDICATED && !defined(_MSC_VER)
        soldierPhysicsNode(this)->setRotationalSpeed(rotation);
#else
        node->setRotationalSpeed(rotation);
#endif
         
         

         
        bool proneReady = false;
        if (wantsJump && m_pose == SoldierPose_Prone
#if DEDICATED && !defined(_MSC_VER)
            && (((0))>=((m_poseTimers[2]))))
#else
            && m_poseTimers[2] <= 0.0f)
#endif
        {
            proneReady = true;
            m_poseTimers[1] = g_poseUpTimerA;
            m_float3B4      = g_poseUpTimerC;
        }
        const bool crouchHeld = (mappedInput(filtered, io::PICrouch) != 0.0f) || proneReady;
         
         
        updateSoldierPose(mappedInput(filtered,io::PILie)!=0.0f,crouchHeld);
    }

     
    updateTransformation();

     
    if (!(flags & 4u))
    {
        IObject* weapon = getActiveWeapon(0);
        if (weapon)
        {
            IWeaponObject* iw = static_cast<IWeaponObject*>(
                weapon->queryInterface(IID_IWeaponObject));
            if (iw)
            {
                 
                 
                iw->updateDeviation(filtered, wantsJump || wantsProne);
            }
        }
    }
}


 
 
 
void Soldier::onEnter(IObject* entering)
{
    typedef object_detail::LayoutAccess L; // [CHOSEN, not recovered] accessor spelling follows onExit

    if (!entering)
        return;

    if (getUsedVehicle())
    {
        while (false) Debug(DebugTypeError, __FILE__, __LINE__).getStream() << "Soldier already in a vehicle, cannot enter " << entering; // [CHOSEN, not recovered] removed diagnostic, text guessed
        abort();
    }
    if (entering == static_cast<IObject*>(this)) // [CHOSEN, not recovered] base pointer cast kept explicit
        abort();
    if (L::objectTemplate(entering)->getClassID() == CID_SoldierTemplate) // [CHOSEN, not recovered] template access follows onExit
        abort();

    setIsSkyDiving(false);

    reinterpret_cast<WeakPtr<IObject>&>(m_usedVehicleWeak) = // [CHOSEN, not recovered] weak pointer view of control field
        entering ? entering->getWeakPtr() : WeakPtr<IObject>(); // [CHOSEN, not recovered] conditional temporary matches null path

    IPlayerControlObject* const seat = findPcoInParents(entering); // [CHOSEN, not recovered] existing helper matches seat traversal

#if !DEDICATED // [CHOSEN, not recovered] client code absent from dedicated listing

    IPlayer* const local = playerManager->getLocalHumanPlayer(); // [CHOSEN, not recovered] client code absent from dedicated listing
    if (!isDedicated() && L::abilityGLComponent(entering) && local) // [CHOSEN, not recovered] client code absent from dedicated listing
    {
        const int team = getTeam(); // [CHOSEN, not recovered] client code absent from dedicated listing
        if (team == local->getTeam() && seat) // [CHOSEN, not recovered] client code absent from dedicated listing
        {
            const std::map<int, IPlayerControlObject*> pcos(*seat->getPcos()); // [CHOSEN, not recovered] client code absent from dedicated listing
            hudManager->getMap()->addVehicleRadar(entering); // [CHOSEN, not recovered] client code absent from dedicated listing
        }
    }
#endif // [CHOSEN, not recovered] client code absent from dedicated listing

    if (seat && !seat->getCameras()->empty()) // [CHOSEN, not recovered] camera count tested via empty
    {
        if (m_activeItemIndex != -1)
        {
            IObject* const item = getItem(m_activeItemIndex); // [CHOSEN, not recovered] item lookup local form retained
            IItemObject* active = 0; // [CHOSEN, not recovered] null initialization form retained
            if (item) // [CHOSEN, not recovered] conditional query form retained
                active = static_cast<IItemObject*>( // [CHOSEN, not recovered] conditional query form retained
                             item->queryInterface(IID_IItemObject)); // [CHOSEN, not recovered] conditional query form retained
            active->disableItem();
        }
        m_byte38D = true;
        if (m_kit)
            m_kit->updateFlags(1, 0);
    }
    else
    {
        m_byte38D = false;
    }

    if (m_collisionSkeleton)
        m_collisionSkeleton->removeAllPostAbsoluteBoneTransforms();

    m_lookLeftRightAngle = 0.0f;
    m_lookUpDownAngle    = 0.0f;
    m_facingDegrees      = 0.0f;
    m_pose = m_requestedPose = SoldierPose_Stand; // [CHOSEN, not recovered] grouped pose reset after angles
    updateSoldierSpawnPoint(SoldierPose_Stand); // [CHOSEN, not recovered] stand pose named by enum
    const Vec3 delta; // [CHOSEN, not recovered] local vector for three zeroes
    float* const angles = &m_yawDeltaThisTick; // [CHOSEN, not recovered] three adjacent words viewed as vector
    angles[0] = delta.x; // [CHOSEN, not recovered] pointer access chosen for store order
    angles[1] = delta.y; // [CHOSEN, not recovered] pointer access chosen for store order
    angles[2] = delta.z; // [CHOSEN, not recovered] pointer access chosen for store order
    updateCameraTransformation();

    if (m_kit)
    {
        IObject* root = getRootParent(entering);

        const std::string& rootName = L::objectTemplate(root)->getName(); // [CHOSEN, not recovered] template access follows onExit

        IPlayerControlObject* const rootPco = findPcoInParents(root); // [CHOSEN, not recovered] existing helper matches root traversal

        std::vector<std::pair<std::string, VehicleMod> >* const mods =
            m_kit->getKitVehicleMods();
        for (unsigned int i = 0; i < mods->size(); ++i) // [CHOSEN, not recovered] loop increment form follows onExit
        {
            if ((*mods)[i].first == rootName) // [CHOSEN, not recovered] string comparison form follows onExit
                rootPco->addVehicleMod((*mods)[i].second);
        }
#if !DEDICATED // [CHOSEN, not recovered] client code absent from dedicated listing

        if (getOccupingPlayer() && getOccupingPlayer() == playerManager->getLocalHumanPlayer()) // [CHOSEN, not recovered] client code absent from dedicated listing
        {
            IPlayerControlObjectTemplate* const entered = static_cast<PlayerControlObjectTemplate*>( // [CHOSEN, not recovered] client code absent from dedicated listing
                const_cast<IObjectTemplate*>(L::objectTemplate(entering))); // [CHOSEN, not recovered] client code absent from dedicated listing
            IPlayerControlObjectTemplate* const rootTemplate = static_cast<PlayerControlObjectTemplate*>( // [CHOSEN, not recovered] client code absent from dedicated listing
                const_cast<IObjectTemplate*>(L::objectTemplate(root))); // [CHOSEN, not recovered] client code absent from dedicated listing
            applyHapticProfile(static_cast<IHapticSettings*>(g_hapticSettings), // [CHOSEN, not recovered] client code absent from dedicated listing
                               hapticProfileForEntered(entered, rootTemplate)); // [CHOSEN, not recovered] client code absent from dedicated listing
        }
#endif // [CHOSEN, not recovered] client code absent from dedicated listing
    }

    m_isSwimming = false;
    updateWeaponIsActiveState();
    if (!hasHandWeaponActive())
        findInverseKinamaticObject();
}


 
 
IObject* findIkObject(IObject* object)
/* RECON: different 33:22929 */ {
    typedef object_detail::LayoutAccess L;

    for (; object; object = L::sibling(object))                         
    {
         
        if (L::objectTemplate(object)->getClassID() == CID_PlayerControlObjectTemplate)
            return 0;
        if (L::objectTemplate(object)->getClassID() == CID_ParachuteTemplate)
            return 0;

         
        if (const_cast<IObjectTemplate*>(L::objectTemplate(object))
                ->queryComponent(IID_IIkTemplateComponent))
            return object;

        if (IObject* const found = findIkObject(const_cast<IObject*>(object->getChild())))   
            return found;
    }
    return 0;
}

void Soldier::findInverseKinamaticObject()
/* RECON: different 33:33135 */ {
     
    const WeakPtr<IObject>::Ctrl* const weak = static_cast<const WeakPtr<IObject>::Ctrl*>(m_usedVehicleWeak);  
    IObject* const used = weak ? weak->target : 0;

    m_ikObject = findIkObject(const_cast<IObject*>(used->getChild()));                

    if (!m_ikObject)
    {
        const WeakPtr<IObject>::Ctrl* const weakAgain = static_cast<const WeakPtr<IObject>::Ctrl*>(m_usedVehicleWeak);
        IObject* const usedAgain = weakAgain ? weakAgain->target : 0;
         
        m_ikObject = findIkObject(object_detail::LayoutAccess::sibling(usedAgain));   
    }

    if (m_ikObject)
    {
        m_ikTemplateComponent = const_cast<IObjectTemplate*>(
            object_detail::LayoutAccess::objectTemplate(m_ikObject))
                ->queryComponent(IID_IIkTemplateComponent);
    }
}
}  
}  
}  
/* RECON: missing 33:13826 dice::hfe::world::IPlayerControlObject::getIsDucking */
/* RECON: missing 33:16663 dice::hfe::world::IPlayerControlObject::getNeverDrawAs1p */
/* RECON: missing 33:17046 dice::hfe::world::IPlayerControlObject::removeChildVehicle */
/* RECON: missing 33:17586 dice::hfe::world::IPlayerControlObject::addDriverDecalTransformation */
/* RECON: missing 33:17668 dice::hfe::world::IPlayerControlObject::setTimeSpawned */
/* RECON: missing 33:20230 dice::hfe::world::IPlayerControlObject::getVehicleCameraShake */
/* RECON: missing 33:22188 dice::hfe::world::IPlayerControlObject::getTimeToLiveUnused */
/* RECON: missing 33:22306 dice::hfe::world::IPlayerControlObject::setIsDucking */
/* RECON: missing 33:25212 dice::hfe::world::IPlayerControlObject::getTimeSpawned */
/* RECON: missing 33:25810 dice::hfe::world::IPlayerControlObject::getExitPosition */
/* RECON: missing 33:26751 dice::hfe::world::IPlayerControlObject::getDriverDecalObject */
/* RECON: missing 33:27518 dice::hfe::world::IPlayerControlObject::getCockpitSubGeom */
/* RECON: missing 33:32792 dice::hfe::world::IPlayerControlObject::getVehicleFov */
/* RECON: missing 33:35306 dice::hfe::world::IPlayerControlObject::getSpecialToggleWeaponInput */
/* RECON: missing 33:35339 dice::hfe::world::IPlayerControlObject::onFirstGhost */
/* RECON: missing 33:35642 dice::hfe::world::IPlayerControlObject::isAllowedToExit */
/* RECON: missing 33:39028 dice::hfe::world::Soldier::getSprintFactor */
/* RECON: missing 33:42095 dice::hfe::world::IPlayerControlObject::getDefaultTeam */
/* RECON: missing 33:43460 dice::hfe::python::buildArgs */
/* RECON: missing 33:43500 dice::hfe::world::IPlayerControlObject::getAutoUseAbility */
/* RECON: missing 33:44497 dice::hfe::world::IPlayerControlObject::setGiveUnmannedInput */
/* RECON: missing 33:46589 dice::hfe::world::IPlayerControlObject::setDriverDecalObject */
/* RECON: missing 33:49733 dice::hfe::world::IPlayerControlObject::checkSpecialToggle */
/* RECON: missing 33:50386 dice::hfe::world::IPlayerControlObject::getOccupingObject */
/* RECON: missing 33:50971 dice::hfe::world::IPlayerControlObject::checkSpecialToggleLastUpdate */
/* RECON: missing 33:51422 dice::hfe::world::IPlayerControlObject::isChildSoldierActive */
/* RECON: missing 33:57226 dice::hfe::world::IPlayerControlObject::getAltExitPosition */
/* RECON: missing 33:59397 dice::hfe::world::IPlayerControlObject::preHandlePlayerInput */
/* RECON: missing 33:60458 _ZThn316_NK4dice3hfe5world7Soldier15getSprintFactorEv */
/* RECON: missing 33:62992 dice::hfe::world::IPlayerControlObject::getCockpitLod */
/* RECON: missing 33:63465 dice::hfe::world::IPlayerControlObject::removeExternalCamera */
/* RECON: missing 33:65055 dice::hfe::world::IPlayerControlObject::addExternalCamera */
