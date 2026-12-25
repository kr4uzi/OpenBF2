/* RECON: partial 33:2531 */ #line 1 "Game/Objects/Projectiles/DetonationComponents/DefaultDetonationComp.cpp"
#if defined(_MSC_VER) && !defined(_M_IX86)
#include "../../../../Platform/NumericPolicyCheck.h"
#endif

 

#include "DefaultDetonationComp.h"
#include "../../../../Core/ConsoleVectorCopy.h"

#include <vector>

#include "../ProjectileCompTemplates.h"
#include "../ProjectileFrame.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../../../Core/Ids.h"
#include "../../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include <cmath>
#include <cfloat>                                        
#include <sstream>                                       
#include <string>
#include "../../../../IO/Stream/IStream.h"              
#include "../GenericProjectile.h"
#include "../ProjectileFrame.h"
#include "../../ObjectLayoutAccess.h"                    
#include "../../../Utility/Vars.h"                       
#include "../../../IGameLogic.h"
#include "../../../../Core/System.h"
#include "../../../../Math/Mat4.h"
#include "../../../../Platform/X87Compat.h"
#include "../../../../Platform/FloatPrecision.h"
#include "../../../../Physics/HeightmapCluster.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../Physics/Material.h"
#include "../../../../Physics/MaterialManager.h"
#include "../../../../Physics/ICollisionMesh.h"
#include "../../../../Math/LocalBoundingBox.h"
#include "../../../../Scene/Object/ObjectManager.h"
#include "../../../../Scene/Object/ObjectPredicator.h"
#include "../../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../../IPlayerControlObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../Game/Soldier.h"
#include "../../../GameServer/ServerInfo.h"
#include "../../../../Core/EventManager.h"
#include "../../../../AI/AIInterface/AIInstance.h"
#include "../../../Main/Game.h"
#include "../../Fx/FxTrace.h"                     

namespace dice {
namespace hfe {
namespace world {

 
 
float* const g_detonationPollInterval = Vars::getFloat("weapon-detonationTriggerFreq", 0.25f);             
float* const g_detonationPushBase     = Vars::getFloat("detonation-collface-offset", 0.07f);               
float* const g_detonationPushRange    = Vars::getFloat("detonation-collface-offset-speedmod", 0.05f);      
float* const g_detonationSpeedCap     = Vars::getFloat("detonation-collface-offset-speedmod-max", 500.0f); 
int*   const g_detonationDebug        = Vars::getInt("weapon-detonationDebug", 0);                         

 
 
extern IBase* materialManager;                        
extern IBase* heightmapCluster;                       

 
 
IPlayer* projectileOwner(void* projectile);

namespace {

inline MaterialManager* materials()
/* RECON: unverified */ {
    return static_cast<MaterialManager*>(materialManager);
}

 
 
 
 
 
inline IHeightmapCluster* heightmap()
/* RECON: unverified */ {
    return static_cast<IHeightmapCluster*>(heightmapCluster);
}

 
 
 
inline IPhysicsNode* projectilePhysicsNode(IObject* projectile)
/* RECON: unverified */ {
    return static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(projectile));
}

inline ICollisionMesh* collisionMesh(IObject* object)
/* RECON: unverified */ {
    return static_cast<ICollisionMesh*>(object_detail::LayoutAccess::collisionMesh(object));
}

inline Vec3 transformPoint(const Mat4& transform, const Vec3& point)
/* RECON: unverified */ {
    Vec3 result;
#if DEDICATED && !defined(_MSC_VER)
     
     
    float rows[3];
    for (int i=0;i<3;++i)
    {
        const __typeof__((((((transform.m[i+4]))*((point.y))))+((((transform.m[i]))*((point.x)))))) xy = (((((transform.m[i+4]))*((point.y))))+((((transform.m[i]))*((point.x)))));
        const __typeof__((((transform.m[i+8]))*((point.z)))) z = (((transform.m[i+8]))*((point.z)));
        rows[i] = ((float)(((i == 0 ? ((xy)+(z))
            : ((z)+(xy)))+((transform.m[i+12])))));
    }
    result=Vec3(rows[0],rows[1],rows[2]);
#else
    result.x = transform.m[0] * point.x + transform.m[4] * point.y
             + transform.m[8] * point.z + transform.m[12];
    result.y = transform.m[1] * point.x + transform.m[5] * point.y
             + transform.m[9] * point.z + transform.m[13];
    result.z = transform.m[2] * point.x + transform.m[6] * point.y
             + transform.m[10] * point.z + transform.m[14];
#endif
    return result;
}

#if DEDICATED && !defined(_MSC_VER)
float detonationSquared(const projectile_frame::Registers& value)
/* RECON: unverified */ {
    return ((((((value.x)*(value.x)))+(((value.y)*(value.y)))))+(((value.z)*(value.z))));
}
float detonationRoot(float squared)
/* RECON: unverified */ {
    __typeof__(sqrtf(squared)) root = sqrtf(squared);
    if (((root)!=(root))) root = (std::sqrt(((float)(squared))));
    return root;
}
 
 
Vec3 detonationOffset(const Vec3& position, const Vec3& normal, float alongNormal,
                      float speedCap, float range, float base)
/* RECON: unverified */ {
    __typeof__(((fabsf((alongNormal)))/((speedCap)))) ratio = ((fabsf((alongNormal)))/((speedCap)));
    if (((ratio)>((1)))) ratio = (1);
    const __typeof__(((((ratio)*((range))))+((base)))) offset = ((((ratio)*((range))))+((base)));
    const __typeof__(projectile_frame::load(position)) p = projectile_frame::load(position);
    const __typeof__(projectile_frame::load(normal)) n = projectile_frame::load(normal);
    projectile_frame::Registers result;
    result.x = ((((n.x)*(offset)))+(p.x));
    result.y = ((((n.y)*(offset)))+(p.y));
    result.z = ((((n.z)*(offset)))+(p.z));
    return projectile_frame::stored(result);
}
#endif

inline float vectorLength(const Vec3& value)
/* RECON: unverified */ {
    return sqrtf(value.x * value.x + value.y * value.y + value.z * value.z);
}

 
 
inline void normaliseIfNeeded(Vec3& value)
/* RECON: unverified */ {
    const float lengthSquared = value.x * value.x + value.y * value.y + value.z * value.z;
    if (fabsf(lengthSquared - 1.0f) >= FLT_EPSILON)
    {
        if (fabsf(lengthSquared) >= FLT_EPSILON)
        {
            const float inverseLength = 1.0f / sqrtf(lengthSquared);
            value.x *= inverseLength;
            value.y *= inverseLength;
            value.z *= inverseLength;
        }
        else
        {
            value.x = 0.0f;
            value.y = 0.0f;
            value.z = 0.0f;
        }
    }
}

}  

 
 
DefaultDetonationComp::DefaultDetonationComp(DefaultDetonationCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_detonate(false)
    , m_pollTimer(0.0f)
    , m_float28(0.0f)
    , m_byte2C(false)
    , m_timeUntilCanDetonate(0.0f)
/* RECON: different 33:60646 33:61015 */ {
    ProjectileComp::m_refCount = 1;
    m_object = 0;
    m_initObject = 0;

     
     
    if (!m_template->getEndEffect())
        m_template->setEndEffect(objectTemplateManager->getTemplate(m_template->getEndEffectName()));
    if (!m_template->getWaterEndEffect())
        m_template->setWaterEndEffect(
            objectTemplateManager->getTemplate(m_template->getWaterEndEffectName()));

    m_pollTimer = *g_detonationPollInterval;        
    m_float28 = m_template->getTriggerTime();
    m_timeUntilCanDetonate = m_template->getTimeUntilCanDetonate();
}

 
DefaultDetonationComp::~DefaultDetonationComp() /* RECON: different 33:24849 33:59030 33:63128 */ {}

void DefaultDetonationComp::addRef() { ++m_refCount; }
int  DefaultDetonationComp::getRef() { return m_refCount; }

int DefaultDetonationComp::release()
/* RECON: different 33:48370 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

void* DefaultDetonationComp::queryInterface(unsigned int iid) const
/* RECON: different 33:32857 */ {
    DefaultDetonationComp* const self = const_cast<DefaultDetonationComp*>(this);

    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IProjectileComp || iid == IID_IProjectileDetonationComp)
        return static_cast<IProjectileDetonationComp*>(self);
    return 0;
}

unsigned int DefaultDetonationComp::getInterfaceID() const
{
    return IID_IProjectileDetonationComp;
}

bool DefaultDetonationComp::getDetonate() const { return m_detonate; }
void DefaultDetonationComp::setDetonate(bool value) { m_detonate = value; }

 
 
 
 
bool  DefaultDetonationComp::getPlayMaterialEffectAtSurface() const { return m_template->getPlayMaterialEffectAtSurface(); }
bool  DefaultDetonationComp::hasExplosion() const                   { return m_template->getExplosionMaterial() != -1; }
int   DefaultDetonationComp::getExplosionMaterial() const           { return m_template->getExplosionMaterial(); }
float DefaultDetonationComp::getExplosionRadius() const             { return m_template->getExplosionRadius(); }
float DefaultDetonationComp::getExplosionInnerConeRadius() const    { return m_template->getExplosionInnerConeRadius(); }
float DefaultDetonationComp::getFlashbangRadiusWithNightVision() const { return m_template->getFlashbangRadiusWithNightVision(); }

float DefaultDetonationComp::getFlashbangBillboardMinAlpha() const     { return m_template->getFlashbangBillboardMinAlpha(); }
float DefaultDetonationComp::getFlashbangBillboardMaxAlpha() const     { return m_template->getFlashbangBillboardMaxAlpha(); }
float DefaultDetonationComp::getFlashbangBillboardMaxRampTime() const  { return m_template->getFlashbangBillboardMaxRampTime(); }
float DefaultDetonationComp::getFlashbangBillboardMinHoldTime() const  { return m_template->getFlashbangBillboardMinHoldTime(); }
float DefaultDetonationComp::getFlashbangBillboardMaxHoldTime() const  { return m_template->getFlashbangBillboardMaxHoldTime(); }
float DefaultDetonationComp::getFlashbangBillboardMinHealTime() const  { return m_template->getFlashbangBillboardMinHealTime(); }
float DefaultDetonationComp::getFlashbangBillboardMaxHealTime() const  { return m_template->getFlashbangBillboardMaxHealTime(); }

float DefaultDetonationComp::getFlashbangAdditiveGlowMinAlpha() const    { return m_template->getFlashbangAdditiveGlowMinAlpha(); }
float DefaultDetonationComp::getFlashbangAdditiveGlowMaxAlpha() const    { return m_template->getFlashbangAdditiveGlowMaxAlpha(); }
float DefaultDetonationComp::getFlashbangAdditiveGlowMaxRampTime() const { return m_template->getFlashbangAdditiveGlowMaxRampTime(); }
float DefaultDetonationComp::getFlashbangAdditiveGlowMinHoldTime() const { return m_template->getFlashbangAdditiveGlowMinHoldTime(); }
float DefaultDetonationComp::getFlashbangAdditiveGlowMaxHoldTime() const { return m_template->getFlashbangAdditiveGlowMaxHoldTime(); }
float DefaultDetonationComp::getFlashbangAdditiveGlowMinHealTime() const { return m_template->getFlashbangAdditiveGlowMinHealTime(); }
float DefaultDetonationComp::getFlashbangAdditiveGlowMaxHealTime() const { return m_template->getFlashbangAdditiveGlowMaxHealTime(); }

float DefaultDetonationComp::getFlashbangMotionBlurMinAlpha() const    { return m_template->getFlashbangMotionBlurMinAlpha(); }
float DefaultDetonationComp::getFlashbangMotionBlurMaxAlpha() const    { return m_template->getFlashbangMotionBlurMaxAlpha(); }
float DefaultDetonationComp::getFlashbangMotionBlurMaxRampTime() const { return m_template->getFlashbangMotionBlurMaxRampTime(); }
float DefaultDetonationComp::getFlashbangMotionBlurMinHoldTime() const { return m_template->getFlashbangMotionBlurMinHoldTime(); }
float DefaultDetonationComp::getFlashbangMotionBlurMaxHoldTime() const { return m_template->getFlashbangMotionBlurMaxHoldTime(); }
float DefaultDetonationComp::getFlashbangMotionBlurMinHealTime() const { return m_template->getFlashbangMotionBlurMinHealTime(); }
float DefaultDetonationComp::getFlashbangMotionBlurMaxHealTime() const { return m_template->getFlashbangMotionBlurMaxHealTime(); }

float DefaultDetonationComp::getExplosionSoldierLineOfSight() const      { return m_template->getExplosionSoldierLineOfSight(); }
float DefaultDetonationComp::getExplosionSoldierLineOfSightTimer() const { return m_template->getExplosionSoldierLineOfSightTimer(); }
float DefaultDetonationComp::getExplosionSoldierLineOfSightHealRate() const { return m_template->getExplosionSoldierLineOfSightHealRate(); }
float DefaultDetonationComp::getExplosionLineOfSightMinimumDamage() const  { return m_template->getExplosionLineOfSightMinimumDamage(); }
float DefaultDetonationComp::getExplosionConeAngle() const              { return m_template->getExplosionConeAngle(); }
float DefaultDetonationComp::getExplosionYMod() const                   { return m_template->getExplosionYMod(); }
float DefaultDetonationComp::getExplosionForce() const                  { return m_template->getExplosionForce(); }
float DefaultDetonationComp::getExplosionDamage() const                 { return m_template->getExplosionDamage(); }
float DefaultDetonationComp::getDetectionRadius() const                 /* RECON: different 33:12414 */ { return m_template->getDetectionRadius(); }
bool  DefaultDetonationComp::getShowMineIndicationIcon() const          /* RECON: different 33:46051 */ { return m_template->getShowMineIndicationIcon(); }
int   DefaultDetonationComp::getRadiusTriggerType() const               { return m_template->getRadiusTriggerType(); }
IObjectTemplate* DefaultDetonationComp::getEndEffect() const            { return m_template->getEndEffect(); }

 
float DefaultDetonationComp::getTimeUntilCanDetonate() const { return m_timeUntilCanDetonate; }

 
 
#if DEDICATED
void DefaultDetonationComp::playDetonationEffect(IObjectTemplate*, Vec3, Vec3, IPlayer*, int) /* RECON: different 33:35664 */ {}
#else
void DefaultDetonationComp::playDetonationEffect(IObjectTemplate* effect, Vec3 position,
                                                Vec3 direction, IPlayer*, int)
/* RECON: unverified */ {
    if (isDedicated())
        return;
    const Vec3 rotation(m_template->getEffectRotation(0), m_template->getEffectRotation(1),
                           m_template->getEffectRotation(2));
    if (vectorLength(rotation) > 0.0f)
    {
        Mat4 rotationMatrix = Mat4::getIdentity();
        setRotationZXY(rotationMatrix, -rotation.z, -rotation.y, -rotation.x);
        direction = transformPoint(rotationMatrix, direction);
    }
    if (effect)
    {
        IObject* object = effect->createObject();
         
        BF2_FX_TRACE("playDetonationEffect: %s createObject -> %s", effect->getName().c_str(),
                     object ? "object" : "NULL");
        if (object)
        {
            Mat4 frame = m_initObject->getAbsoluteTransformation();
            frame.m[12] = position.x; frame.m[13] = position.y; frame.m[14] = position.z;
            frame.m[4] = direction.x; frame.m[5] = direction.y; frame.m[6] = direction.z;
            Vec3 right(direction.y*frame.m[10] - direction.z*frame.m[9],
                          direction.z*frame.m[8] - direction.x*frame.m[10],
                          direction.x*frame.m[9] - direction.y*frame.m[8]);
            normaliseIfNeeded(right);
            frame.m[0] = right.x; frame.m[1] = right.y; frame.m[2] = right.z;
            Vec3 forward(right.y*direction.z - right.z*direction.y,
                            right.z*direction.x - right.x*direction.z,
                            right.x*direction.y - right.y*direction.x);
            normaliseIfNeeded(forward);
            frame.m[8] = forward.x; frame.m[9] = forward.y; frame.m[10] = forward.z;
            object->setAbsoluteTransformation(frame);
            object->init();
            object->handleMessage(static_cast<TemplateMessage>(0), 0, false);
             
            const IObjectTemplate* createdTemplate = object_detail::LayoutAccess::objectTemplate(object);
            if (createdTemplate->getClassID() != CID_EffectBundleTemplate)
                createdTemplate->getClassID();
        }
    }
}
#endif

 
 
 
 
bool DefaultDetonationComp::hasUpdate() const
/* RECON: different 33:66279 */ {
    if (m_template->getDetonateDistanceToTarget() > 0.0f)
        return true;
    if (m_template->getTriggerRadius() > 0.0f)
        return true;
    return m_template->getTimeUntilCanDetonate() > 0.0f;
}

 
void DefaultDetonationComp::activate()
{
    m_detonate = false;
}

 
 
void DefaultDetonationComp::setTargetObject(IObject* target)
/* RECON: different 33:21312 */ {
    m_targetHandle = target ? target->getWeakPtr() : WeakPtr<IObject>();
}

 
 
 
 
void DefaultDetonationComp::detonate(IObject* source, int collisionType, Vec3 position,
                                     unsigned int tick, Vec3 normal, CollisionFaceInfo* face)
/* RECON: different 33:35321 */ {
    IObject*& projectile = m_initObject;

    Material* const material =
        materials()->getMaterialPtr(static_cast<unsigned int>(collisionType));

     
    float alongNormal = 0.0f;
    IPhysicsNode* const node = projectilePhysicsNode(m_object);
    if (node)
    {
        const Vec3& speed = node->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
         
        alongNormal = ((float)(-(((((((speed.y))*((normal.y))))+((((speed.x))*((normal.x))))))+((((speed.z))*((normal.z)))))));
#else
        alongNormal = -(speed.x * normal.x + speed.y * normal.y + speed.z * normal.z);
#endif
    }

    if (static_cast<GenericProjectile*>(projectile)->getUnderWater() >
            m_template->getMaxDepthForExplosion())
    {
         
        BF2_FX_TRACE("detonation refused (depth): %s underWater=%.2f maxDepth=%.2f",
                     projectile->getTemplate()->getName().c_str(),
                     static_cast<GenericProjectile*>(projectile)->getUnderWater(),
                     m_template->getMaxDepthForExplosion());
        return;
    }

     
     
#if DEDICATED && !defined(_MSC_VER)
    position = detonationOffset(position,normal,alongNormal,*g_detonationSpeedCap,
                                 *g_detonationPushRange,*g_detonationPushBase);
#else
    float t = fabsf(alongNormal) / *g_detonationSpeedCap;
    if (t > 1.0f)
        t = 1.0f;
    const float pushOut = t * *g_detonationPushRange + *g_detonationPushBase;
    position.x += normal.x * pushOut;
    position.y += normal.y * pushOut;
    position.z += normal.z * pushOut;
#endif

    m_detonate = true;

    const int explosionMaterial = getExplosionMaterial();
    IPlayer* effectPlayer = 0;
    int effectTeam = -1;

    if (hasExplosion())
    {
         
         
         
        effectPlayer = static_cast<GenericProjectile*>(projectile)->getPlayer();
        effectTeam = static_cast<GenericProjectile*>(projectile)->getTeam();
        const bool canTeamKill = static_cast<GenericProjectile*>(projectile)->canTK();
        const float yModifier = getExplosionYMod();
        const float force = getExplosionForce();
        IObject* const launcherVehicle = static_cast<GenericProjectile*>(projectile)->getLauncherVehicle();
        IObject* const launcherWeapon = static_cast<GenericProjectile*>(projectile)->getLauncherWeapon();
        const int team = static_cast<GenericProjectile*>(projectile)->getTeam();
        IPlayer* const owner = static_cast<GenericProjectile*>(projectile)->getPlayer();
        const float damage = getExplosionDamage();
        const float radius = getExplosionRadius();
        gameLogic->handleExplosion(position,radius,explosionMaterial,damage,owner,0,team,
            launcherWeapon,launcherVehicle,force,projectile,source,yModifier,canTeamKill,false);
    }

     
     
    BF2_FX_TRACE("detonation: %s hasExplosion=%d material=%d collisionType=%d useMM=%d "
                 "tickFresh=%d materialPtr=%d node=%d",
                 projectile->getTemplate()->getName().c_str(), hasExplosion() ? 1 : 0,
                 explosionMaterial, collisionType, m_template->getUseMMOnEndEffect() ? 1 : 0,
                 tick + 10 >= static_cast<unsigned int>(WorldPref::getTickCount()) ? 1 : 0,
                 material ? 1 : 0, node ? 1 : 0);

     
    if (m_template->getUseMMOnEndEffect() &&
        tick + 10 >= static_cast<unsigned int>(WorldPref::getTickCount()) &&
        (material->getHasWaterPhysics() || !(node->getUnderWater() > 0.5f)))
    {
        Vec3 impactPosition = position;
        Vec3 impactNormal = normal;

         
        const Mat4& transform = projectile->getAbsoluteTransformation();
        Vec3 impactDirection;
        impactDirection.x = -transform.m[8];
        impactDirection.y = -transform.m[9];
        impactDirection.z = -transform.m[10];

         
        if (node->getUnderWater() > 0.0f && m_template->getPlayMaterialEffectAtSurface())
        {
            impactPosition.y = heightmap()->getWaterLevelInWorldCoords(position);
            impactNormal.x = 0.0f;  impactNormal.y = 1.0f;  impactNormal.z = 0.0f;
            impactDirection.x = 0.0f; impactDirection.y = -1.0f; impactDirection.z = 0.0f;
        }

         
        projectile->getAbsoluteTransformation();

         
         
        Vec3 effectRotation;
        effectRotation.x = m_template->getEffectRotation(0);
        effectRotation.y = m_template->getEffectRotation(1);
        effectRotation.z = m_template->getEffectRotation(2);

        IProjectileObject* const asProjectile = projectile
            ? static_cast<IProjectileObject*>(static_cast<GenericProjectile*>(projectile))
            : 0;

        gameLogic->doImpact(explosionMaterial, collisionType,
                            static_cast<MaterialCollisionType>(0),
                            impactPosition, impactNormal, impactDirection,
                            projectile, source, asProjectile,
                            face, effectRotation, true);
    }

    const Vec3 here = projectile->getAbsolutePosition();
    const float waterLevel = heightmap()->getWaterLevelInWorldCoords(here);
    IObjectTemplate* endEffect = m_template->getEndEffect();
     
     
#if DEDICATED && !defined(_MSC_VER)
     
    const bool belowWater = !(((((here.y))-((waterLevel))))>=((0)));
#else
    const bool belowWater = !((here.y - waterLevel)>=(0.0f));
#endif
    if (belowWater && m_template->getWaterEndEffect())
        endEffect = m_template->getWaterEndEffect();

    Vec3 effectDirection;
     
    if (m_template->getUseCollisionNormal())
    {
        effectDirection = normal;
    }
    else
    {
        const Mat4& transform = projectile->getAbsoluteTransformation();
        effectDirection.x = transform.m[8];
        effectDirection.y = transform.m[9];
        effectDirection.z = transform.m[10];
    }

     
    BF2_FX_TRACE("end effect: %s -> %s (%s) at (%.1f %.1f %.1f) dir=(%.2f %.2f %.2f)",
                 projectile->getTemplate()->getName().c_str(),
                 endEffect ? endEffect->getName().c_str() : "(null)",
                 m_template->getEndEffectName().c_str(), position.x, position.y, position.z,
                 effectDirection.x, effectDirection.y, effectDirection.z);
    playDetonationEffect(endEffect, position, effectDirection,effectPlayer,effectTeam);
}

 
 
 
void DefaultDetonationComp::updateComponent(float seconds, unsigned int)
/* RECON: different 33:35008 */ {
    GenericProjectile* const projectile = static_cast<GenericProjectile*>(m_initObject);

    if (*g_detonationDebug)
    {
        gameLogic->handleExplosion(
            projectile->getAbsolutePosition(),
            getExplosionRadius(),
            -1,
            getExplosionDamage(),
            projectile->getPlayer(),
            0,
            projectile->getTeam(),
            projectile->getLauncherWeapon(),
            projectile->getLauncherVehicle(),
            getExplosionForce(),
            m_initObject,
            0,
            getExplosionYMod(),
            projectile->canTK(),
            false);
    }

    if (m_float28 > 0.0f)
        m_float28 -= seconds;
    if (m_timeUntilCanDetonate > 0.0f)
        m_timeUntilCanDetonate -= seconds;

#if DEDICATED
     
     
    const __typeof__((((m_pollTimer))-((seconds)))) pollTimer = (((m_pollTimer))-((seconds)));
    m_pollTimer = ((float)(pollTimer));
#if !defined(_MSC_VER)
    if (!((pollTimer)<((0.0f))))
#else
    if (!((pollTimer)<((0.0f))))
#endif
#else
     
    const double pollTimer = bf2fp24::subRegister(m_pollTimer, seconds);
    m_pollTimer = static_cast<float>(pollTimer);
    if (!(((pollTimer))<((0.0f))))
#endif
        return;

    m_pollTimer = *g_detonationPollInterval;

    if (m_template->getDetonateDistanceToTarget() > 0.0f)
    {
        IObject* const target = m_targetHandle.get();
        if (target && m_timeUntilCanDetonate <= 0.0f)
        {
             
             
            const Vec3 projectilePosition = m_initObject->getAbsolutePosition();
            const Vec3& targetPosition = target->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
             
             
            const __typeof__((((projectilePosition.x))-((targetPosition.x)))) x = (((projectilePosition.x))-((targetPosition.x)));
            const __typeof__((((projectilePosition.y))-((targetPosition.y)))) y = (((projectilePosition.y))-((targetPosition.y)));
            const __typeof__((((projectilePosition.z))-((targetPosition.z)))) z = (((projectilePosition.z))-((targetPosition.z)));
            const __typeof__(((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))))) length = ((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
            __typeof__(sqrtf(length)) root = sqrtf(length);
            if (((root)!=(root))) root = (std::sqrt(((float)(length))));
            if ((((m_template->getDetonateDistanceToTarget()))>(root)))
#else
            Vec3 distance;
            distance.x = targetPosition.x - projectilePosition.x;
            distance.y = targetPosition.y - projectilePosition.y;
            distance.z = targetPosition.z - projectilePosition.z;
            if (vectorLength(distance) < m_template->getDetonateDistanceToTarget())
#endif
            {
                Vec3 normal( 0.0f, 0.0f, 0.0f );
                 
                 
                const Vec3 at = m_initObject->getAbsolutePosition();
                const int material = m_initObject->getMaterial();
                detonate(0, material, at, 0, normal, 0);
                return;
            }
        }
    }

    const float triggerRadius = m_template->getTriggerRadius();
    if (triggerRadius != 0.0f)
    {
        std::vector<IObject*> candidates;
        ObjectInterfacePredicator predicator(0x1000108u, IID_IPlayerControlObject);
        objectManager->getObjectsFromGrid(
            m_initObject->getAbsolutePosition(), triggerRadius, candidates, &predicator);

        for (std::vector<IObject*>::iterator it = candidates.begin(); it != candidates.end(); ++it)
        {
            IObject* candidate = *it;
            if (candidate->getTemplate()->getClassID() == CID_LadderContainerTemplate)
            {
                IPlayerControlObject* const ladder = static_cast<IPlayerControlObject*>(
                    candidate->queryInterface(IID_IPlayerControlObject));
                candidate = ladder->getOccupingObject();
            }

            if (!checkIfObjectCanTrigger(candidate))
                continue;

            if (m_float28 <= 0.0f)
                objectManager->postMessage(m_initObject, static_cast<TemplateMessage>(31), 0.0f);

            if (ai::g_aiInstance)
            {
                unsigned int objectId = m_initObject->getObjectId();
                eventManager->postEvent(ECAI, 21, &objectId, 0.0f);
            }
            break;
        }

        m_byte2C = true;
    }
}

 
 
 
 
bool DefaultDetonationComp::checkIfObjectCanTrigger(IObject* candidate)
/* RECON: different 33:48452 */ {
    if (!candidate)
        return false;

    const bool hasPlayerControlTemplate =
        object_detail::LayoutAccess::objectTemplate(candidate)->queryInterface(IID_IPlayerControlObjectTemplate) != 0;
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(candidate));
    if (!node)
        return false;

    const int triggerType = m_template->getRadiusTriggerType();
    if (triggerType == 0)
        return false;

    if (triggerType == 2 && hasPlayerControlTemplate
        && object_detail::LayoutAccess::objectTemplate(candidate)->getClassID() == CID_ParachuteTemplate)
    {
        return false;
    }
    if (m_template->getRadiusTriggerType() == 1
        && object_detail::LayoutAccess::objectTemplate(candidate)->getClassID() != CID_SoldierTemplate)
    {
        return false;
    }
    if (m_template->getRadiusTriggerType() == 2
        && (object_detail::LayoutAccess::objectTemplate(candidate)->getClassID() == CID_SoldierTemplate
            || (m_template->getRadiusTriggerType() == 2
                && object_detail::LayoutAccess::objectTemplate(candidate)->getClassID() == CID_LadderContainerTemplate)))
    {
        return false;
    }

    if (getTimeUntilCanDetonate() > 0.0f)
        return false;

    IPlayerControlObject* const playerControl = static_cast<IPlayerControlObject*>(
        candidate->queryInterface(IID_IPlayerControlObject));
    if (playerControl && playerControl->getOccupingPlayer())
    {
        IPlayer* const player = playerControl->getOccupingPlayer();
        bool testFriendlyOwner = player->getIsAIPlayer();
        if (!testFriendlyOwner && serverInfo && !serverInfo->m_block.friendlyFireWithMines
            && m_template->getAllowFriendlyFireDetonation())
        {
            testFriendlyOwner = true;
        }

        if (testFriendlyOwner)
        {
             
            void* const projectileFace = m_object->queryInterface(IID_IProjectileObject);
            if (projectileFace)
            {
                IPlayer* const owner = projectileOwner(projectileFace);
                if (owner && owner->getTeam() == playerControl->getOccupingPlayer()->getTeam())
                    return false;
            }
        }
    }

    const float triggerAngle = m_template->getTriggerAngle();
    if (triggerAngle > 0.0f)
    {
        const Vec3 candidatePosition = candidate->getAbsolutePosition();
        (void)m_initObject->getAbsolutePosition();              
        const Vec3 local = transformPoint(
            m_initObject->getInvAbsoluteTransformation(), candidatePosition);

        if (!candidate->hasCollisionLod(1) || local.z < 0.0f)
            return false;

        ICollisionMesh* const mesh = collisionMesh(candidate);
#if DEDICATED && !defined(_MSC_VER)
         
         
        const float firstRadians = ((float)((((m_template->getTriggerAngle()))*((0.017453292f)))));
        const float firstLimit = ((float)((((tanf(firstRadians)))*(fabsf((local.z))))));
#else
         
         
        const float firstLimit = tanf(m_template->getTriggerAngle() * 0.017453292f) * fabsf(local.z);
#endif
        const LocalBoundingBox* const firstBox = mesh->getBoundingBox(1);
        const Vec3& firstSize = const_cast<LocalBoundingBox*>(firstBox)->getSize();
#if DEDICATED && !defined(_MSC_VER)
        if (((((fabsf((local.x)))-((((firstSize.x))*((0.5f))))))>((firstLimit))))
#else
        if (fabsf(local.x) - firstSize.x * 0.5f > firstLimit)
#endif
        {
            return false;
        }

#if DEDICATED && !defined(_MSC_VER)
         
         
        const float secondRadians = ((float)((((0.017453292f))*((m_template->getTriggerAngle())))));
        const float secondLimit = ((float)(fabsf((((tanf(secondRadians)))*((local.z))))));  
#else
        const float secondLimit = fabsf(tanf(m_template->getTriggerAngle() * 0.017453292f) * local.z);
#endif
        const LocalBoundingBox* const secondBox = mesh->getBoundingBox(1);
        const Vec3& secondSize = const_cast<LocalBoundingBox*>(secondBox)->getSize();
#if DEDICATED && !defined(_MSC_VER)
        if (((((fabsf((local.y)))-((((0.5f))*((secondSize.y))))))>((secondLimit))))
#else
        if (fabsf(local.y) - secondSize.y * 0.5f > secondLimit)
#endif
        {
            return false;
        }
    }

    if (object_detail::LayoutAccess::objectTemplate(candidate)->getClassID() != CID_SoldierTemplate)
    {
#if DEDICATED && !defined(_MSC_VER)
         
         
        const Vec3& projectilePositionRef = m_initObject->getAbsolutePosition();
        const Vec3 candidatePosition = candidate->getAbsolutePosition();
        const Vec3 projectilePosition = projectilePositionRef;
#else
         
        const Vec3& candidatePositionRef = candidate->getAbsolutePosition();
        const Vec3 projectilePosition = m_initObject->getAbsolutePosition();
        const Vec3 candidatePosition = candidatePositionRef;
#endif
#if DEDICATED && !defined(_MSC_VER)
        const projectile_frame::Registers delta = {
            (((candidatePosition.x))-((projectilePosition.x))),
            (((candidatePosition.y))-((projectilePosition.y))),
            (((candidatePosition.z))-((projectilePosition.z)))};
        Vec3 direction = projectile_frame::stored(delta);
         
         
        const __typeof__(detonationRoot(detonationSquared(delta))) distance = detonationRoot(detonationSquared(delta));
        projectile_frame::normalise(direction,detonationSquared(projectile_frame::load(direction)),true);
        __typeof__((m_template->getTriggerRadius())) reach = (m_template->getTriggerRadius());
        if (((reach)>(distance))) reach = distance;
        const __typeof__(projectile_frame::load(direction)) d = projectile_frame::load(direction);
        const projectile_frame::Registers scaled = {((d.x)*(reach)),
            ((d.y)*(reach)),((d.z)*(reach))};
        direction = projectile_frame::stored(scaled);
#else
        Vec3 direction;
        direction.x = candidatePosition.x - projectilePosition.x;
        direction.y = candidatePosition.y - projectilePosition.y;
        direction.z = candidatePosition.z - projectilePosition.z;
        const float distance = vectorLength(direction);
        normaliseIfNeeded(direction);

        float reach = m_template->getTriggerRadius();
        if (reach > distance)
            reach = distance;
        direction.x *= reach;
        direction.y *= reach;
        direction.z *= reach;
#endif
         
         
        const Vec3& endpointOrigin = m_initObject->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        const Vec3 endpoint(((float)((((direction.x))+((endpointOrigin.x))))),
            ((float)((((direction.y))+((endpointOrigin.y))))),
            ((float)((((direction.z))+((endpointOrigin.z))))));
#else
        const Vec3 endpoint(endpointOrigin.x + direction.x,endpointOrigin.y + direction.y,
                               endpointOrigin.z + direction.z);
#endif
        const Vec3 local = transformPoint(candidate->getInvAbsoluteTransformation(), endpoint);

        LocalBoundingBox* const box = candidate->getMineBoundingBox();
         
         
#if DEDICATED && !defined(_MSC_VER)
        const bool outside = !(((local.x)>=(box->m_min.x)) &&
            ((local.y)>=(box->m_min.y)) && ((local.z)>=(box->m_min.z)) &&
            ((box->m_max.x)>=(local.x)) && ((box->m_max.y)>=(local.y)) &&
            ((box->m_max.z)>=(local.z)));
#else
         
        const bool outside = !(local.x >= box->m_min.x && local.y >= box->m_min.y
            && local.z >= box->m_min.z && box->m_max.x >= local.x
            && box->m_max.y >= local.y && box->m_max.z >= local.z);
#endif
         
         
        if (!m_template->getRadiusDetonateWithAirVehicles() && node->getIsInAir())
            return false;
        if (outside)
            return false;
    }

    const Vec3 candidatePosition = candidate->getAbsolutePosition();
    const Vec3 projectilePosition = m_initObject->getAbsolutePosition();
    IObject* hit = checkIfRayHitAnyObject(
        projectilePosition, candidatePosition, m_initObject, false);
    if (hit && hit != candidate)
    {
        if (object_detail::LayoutAccess::objectTemplate(candidate)->getClassID() != CID_SoldierTemplate)
            return false;

        const Vec3 rayPoint = static_cast<Soldier*>(candidate)->getSkeletonRayTestPoint(
            Soldier::SkeletonRayTestPointFeet);
         
        const Vec3 secondOrigin = m_initObject->getAbsolutePosition();
        hit = checkIfRayHitAnyObject(secondOrigin, rayPoint, 0, false);
        if (hit != candidate)
            return false;
    }

#if DEDICATED && !defined(_MSC_VER)
     
     
    const __typeof__(detonationRoot(detonationSquared(projectile_frame::load(node->getAbsolutePositionalSpeed())))) speed = detonationRoot(detonationSquared(projectile_frame::load(node->getAbsolutePositionalSpeed())));
    return !(((m_template->getTriggerVictimMinSpeed()))>(speed));
#else
     
     
    const float speed = vectorLength(node->getAbsolutePositionalSpeed());
    return !(speed < m_template->getTriggerVictimMinSpeed());
#endif
}

 

 
 
#if !DEDICATED
 
 
void DefaultDetonationCompTemplate::setEffectRotation(const Vec3& value)
/* RECON: unverified */ {
    const __typeof__(copyConsoleVector(value)) copied = copyConsoleVector(value);
    m_effectRotation[1] = copied.y;
    std::memcpy(&m_effectRotation[0], &copied.x, sizeof(float));
    m_effectRotation[2] = copied.z;
}
 
Vec3 DefaultDetonationCompTemplate::getEffectRotation() const
/* RECON: unverified */ {
    Vec3 value;
    std::memcpy(&value, m_effectRotation, sizeof(value));
    return loadConsoleVector(value);
}
#endif

DefaultDetonationCompTemplate::DefaultDetonationCompTemplate()
    : m_refCount(1)
    , m_endEffect(0)
    , m_waterEndEffect(0)
    , m_playMaterialEffectAtSurface(false)
    , m_explosionMaterial(-1)                     
                                                  
    , m_explosionForce(150.0f)
    , m_explosionYMod(1.0f)
    , m_explosionRadius(10.0f)
    , m_explosionInnerConeRadius(0.0f)
    , m_flashbangRadiusWithNightVision(0.0f)
    , m_explosionSoldierLineOfSight(0.0f)
    , m_explosionSoldierLineOfSightTimer(0.0f)
    , m_explosionSoldierLineOfSightHealRate(0.0005f)
    , m_explosionLineOfSightMinimumDamage(0.3f)
    , m_explosionConeAngle(0.0f)
    , m_explosionDamage(500.0f)
    , m_maxDepthForExplosion(2.0f)
    , m_triggerRadius(0.0f)
    , m_detonateDistanceToTarget(0.0f)
    , m_minDetonationSpeed(0.0f)
    , m_detectionRadius(1.5f)
    , m_radiusDetonateWithAirVehicles(false)
    , m_showMineIndicationIcon(false)
    , m_useMMOnEndEffect(false)
    , m_triggerVictimMinSpeed(0.0f)
    , m_radiusTriggerType(0)
    , m_detonateOnWaterCollision(true)            
    , m_useCollisionNormal(true)
    , m_triggerAngle(0.0f)
    , m_triggerTime(0.0f)
    , m_allowFriendlyFireDetonation(false)
    , m_timeUntilCanDetonate(0.0f)
/* RECON: different 33:31822 33:55404 */ {
    m_effectRotation[0] = 0.0f;
    m_effectRotation[1] = 0.0f;
    m_effectRotation[2] = 0.0f;

     
     
    static const float kFlashbangDefaults[21] = {
        0.5f, 1.0f, 0.12f, 2.0f,  6.0f, 2.0f,  6.0f,      
        0.5f, 1.0f, 0.02f, 1.0f,  5.0f, 1.0f,  5.0f,      
        0.96f, 1.0f, 0.02f, 2.0f, 10.0f, 2.0f, 10.0f      
    };
    for (int i = 0; i < 21; ++i)
        m_flashbang[i] = kFlashbangDefaults[i];
}

void DefaultDetonationCompTemplate::addRef() { ++m_refCount; }
int  DefaultDetonationCompTemplate::getRef() { return m_refCount; }

 
 
int DefaultDetonationCompTemplate::release()
/* RECON: different 33:62850 */ {
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

 
 
void* DefaultDetonationCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:39571 */ {
    DefaultDetonationCompTemplate* const self =
        const_cast<DefaultDetonationCompTemplate*>(this);

    if (iid == IID_IBase
        || iid == IID_IObjectTemplateComponent
        || iid == IID_IProjectileCompTemplate)
    {
        return self;
    }
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int DefaultDetonationCompTemplate::getClassID() const
{
    return CID_DefaultDetonationCompTemplate;
}

unsigned int DefaultDetonationCompTemplate::getInterfaceID()
{
    return IID_IProjectileDetonationCompTemplate;
}

 
IObjectComponent* DefaultDetonationCompTemplate::createComponent()
{
    return new DefaultDetonationComp(this);
}

void DefaultDetonationCompTemplate::objectCreated(IObject*) {}              
void DefaultDetonationCompTemplate::objectDestroyed(IObject*) {}            
void DefaultDetonationCompTemplate::setTemplate(IObjectTemplate*) {}        

 
 
void* DefaultDetonationCompTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:30494 */ {
    return classId == getClassID() ? this : 0;
}

 
void  DefaultDetonationCompTemplate::setDetectionRadius(float value)
{
    m_detectionRadius = value;
}
float DefaultDetonationCompTemplate::getDetectionRadius() const
{
    return m_detectionRadius;
}
void  DefaultDetonationCompTemplate::setShowMineIndicationIcon(bool value)
{
    m_showMineIndicationIcon = value;
}
bool  DefaultDetonationCompTemplate::getShowMineIndicationIcon() const
/* RECON: different 33:45851 */ {
    return m_showMineIndicationIcon;
}

 
 
namespace {
 
 
inline float clampAuthoredAngle(float degrees)
/* RECON: unverified */ {
    float lower = 0.0f;
    float value = degrees;
    if (degrees >= 180.0f)
    {
        value = 0.0f;                             
        lower = 0.0f;
    }
    if (lower > value)
        value = lower;
    return value;
}
}  

void DefaultDetonationCompTemplate::setExplosionConeAngle(float degrees)
/* RECON: different 33:60344 */ {
    m_explosionConeAngle = clampAuthoredAngle(degrees);                     
}

void DefaultDetonationCompTemplate::setTriggerAngle(float degrees)
/* RECON: different 33:45532 */ {
    m_triggerAngle = clampAuthoredAngle(degrees);                           
}

 
 
 
bool DefaultDetonationCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:51837 */ {
    std::ostringstream script;

    if (m_explosionMaterial != -1)
        script << "ObjectTemplate.detonation.explosionMaterial " << m_explosionMaterial << std::endl;
    if (m_explosionRadius != 10.0f)
        script << "ObjectTemplate.detonation.explosionRadius " << m_explosionRadius << std::endl;
    if (m_explosionInnerConeRadius != 0.0f)
        script << "ObjectTemplate.detonation.explosionInnerConeRadius " << m_explosionInnerConeRadius << std::endl;
    if (m_explosionSoldierLineOfSight != 0.0f)
        script << "ObjectTemplate.detonation.explosionSoldierLineOfSight " << m_explosionSoldierLineOfSight << std::endl;
    if (m_explosionSoldierLineOfSightTimer != 0.0f)
        script << "ObjectTemplate.detonation.explosionSoldierLineOfSightTimer " << m_explosionSoldierLineOfSightTimer << std::endl;
    if (m_explosionSoldierLineOfSightHealRate != 0.0005f)
        script << "ObjectTemplate.detonation.explosionSoldierLineOfSightHealRate " << m_explosionSoldierLineOfSightHealRate << std::endl;
    if (m_explosionLineOfSightMinimumDamage != 0.3f)
        script << "ObjectTemplate.detonation.explosionLineOfSightMinimumDamage " << m_explosionLineOfSightMinimumDamage << std::endl;
    if (m_explosionConeAngle != 0.0f)
        script << "ObjectTemplate.detonation.explosionConeAngle " << m_explosionConeAngle << std::endl;
    if (m_explosionYMod != 1.0f)
        script << "ObjectTemplate.detonation.explosionYMod " << m_explosionYMod << std::endl;
    if (m_explosionForce != 150.0f)
        script << "ObjectTemplate.detonation.explosionForce " << m_explosionForce << std::endl;
    if (m_explosionDamage != 500.0f)
        script << "ObjectTemplate.detonation.explosionDamage " << m_explosionDamage << std::endl;
    if (m_detonateDistanceToTarget != 0.0f)
        script << "ObjectTemplate.detonation.detonateDistanceToTarget " << m_detonateDistanceToTarget << std::endl;
    if (m_minDetonationSpeed != 0.0f)
        script << "ObjectTemplate.detonation.minDetonationSpeed " << m_minDetonationSpeed << std::endl;
    if (!m_detonateOnWaterCollision)              
        script << "ObjectTemplate.detonation.detonateOnWaterCollision " << m_detonateOnWaterCollision << std::endl;
    if (!m_endEffectName.empty())
        script << "ObjectTemplate.detonation.endEffectTemplate " << m_endEffectName << std::endl;
    if (!m_waterEndEffectName.empty())
        script << "ObjectTemplate.detonation.waterEndEffectTemplate " << m_waterEndEffectName << std::endl;
    if (m_useMMOnEndEffect)
        script << "ObjectTemplate.detonation.useMMOnEndEffect " << m_useMMOnEndEffect << std::endl;

     
    if (m_triggerRadius != 0.0f)
    {
        script << "ObjectTemplate.detonation.triggerRadius " << m_triggerRadius << std::endl;
        if (m_radiusTriggerType)
             
            script << "ObjectTemplate.detonation.triggerType " << static_cast<RadiusTriggerType>(m_radiusTriggerType) << std::endl;
        if (m_triggerVictimMinSpeed != 0.0f)
            script << "ObjectTemplate.detonation.triggerVictimMinSpeed " << m_triggerVictimMinSpeed << std::endl;
        if (m_radiusDetonateWithAirVehicles)
            script << "ObjectTemplate.detonation.radiusDetonateWithAirVehicles " << m_radiusDetonateWithAirVehicles << std::endl;
    }

     
    if (fabsf(m_detectionRadius - 2.0f) > FLT_EPSILON)
        script << "ObjectTemplate.detonation.detectionRadius " << m_detectionRadius << std::endl;

    if (m_showMineIndicationIcon)
        script << "ObjectTemplate.detonation.showMineIndicationIcon 1" << std::endl;

#if DEDICATED && !defined(_MSC_VER)
     
     
    const __typeof__((m_effectRotation[0])) x = (m_effectRotation[0]);
    const __typeof__((m_effectRotation[1])) y = (m_effectRotation[1]);
    const __typeof__((m_effectRotation[2])) z = (m_effectRotation[2]);
    const __typeof__(((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))))) length = ((((z)*(z)))+(((((y)*(y)))+(((x)*(x))))));
    __typeof__(sqrtf(length)) root = sqrtf(length);
    if (((root)!=(root))) root = (std::sqrt(((float)(length))));
    if (((root)>((0))))
#else
    if (sqrtf(m_effectRotation[0] * m_effectRotation[0]
            + m_effectRotation[1] * m_effectRotation[1]
            + m_effectRotation[2] * m_effectRotation[2]) > 0.0f)
#endif
    {
        script << "ObjectTemplate.detonation.effectRotation "
               << m_effectRotation[0] << '/' << m_effectRotation[1] << '/' << m_effectRotation[2]
               << std::endl;
    }

    if (!m_useCollisionNormal)
        script << "ObjectTemplate.detonation.useCollisionNormal 0" << std::endl;
    if (m_triggerAngle != 0.0f)
        script << "ObjectTemplate.detonation.triggerAngle " << m_triggerAngle << std::endl;

     
    if (m_maxDepthForExplosion != 1.5f)
        script << "ObjectTemplate.detonation.maxDepthForExplosion " << m_maxDepthForExplosion << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
/* RECON: missing 33:16996 dice::hfe::world::IProjectileDetonationComp::~IProjectileDetonationComp */
/* RECON: missing 33:22141 dice::hfe::world::IProjectileDetonationComp::~IProjectileDetonationComp */
