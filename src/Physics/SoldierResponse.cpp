/* RECON: partial 33:3605 */ #line 1 "Physics/SoldierResponse.cpp"
 
 
 
 

#include "SoldierResponse.h"

#include <float.h>
#include <math.h>
#include <cstdio>       
#include <cstdarg>      
#include <cstdlib>
#include <vector>

#include "../Animation/BoneAnimation/Skeleton.h"        
#include "../Core/Debug.h"                             
#include "../Core/SmartItf.h"                          
#include "../Core/Ids.h"
#include "../Game/IGameLogic.h"                        
#include "../Game/Objects/IObject.h"
#include "../Game/Objects/IPlayer.h"                   
#include "../Game/Objects/Game/Soldier.h"              
#include "../Game/Objects/Projectiles/GenericProjectile.h"  
#include "../Game/Objects/GameLogicComp/IArmorGLComp.h" 
#include "../Game/Objects/ObjectLayoutAccess.h"
#include "../Game/Utility/Vars.h"
#include "../IO/Network/INetworkable.h"                
#include "../Math/Mat4.h"
#include "../Scene/Object/ObjectManager.h"             
#include "../Scene/Object/ObjectPredicator.h"          
#include "BasicPhysicsSystem.h"                        
#include "CollisionStats.h"
#include "HeightmapCluster.h"
#include "ICollisionMesh.h"
#include "IPhysicsNode.h"
#include "LatencyCompensation.h"
#include "MaterialManager.h"
#include "SoldierPhysicsNode.h"
#include "SoldierArithmetic.h"
#include "DragArithmetic.h"
#include "SoldierContactArithmetic.h"
#include "SoldierResolutionArithmetic.h"
#include "SoldierRayArithmetic.h"

namespace dice {
namespace hfe {
namespace world {

typedef object_detail::LayoutAccess L;

extern IBase* heightmapCluster;                        
extern IBase* materialManager;                         
extern IBase* basicPhysicsSystem;                      

 
 
 
void setAdjustVector(Vec3* accumulator, const Vec3* value);
void addAdjustVector(Vec3* accumulator, const Vec3* value, int count);

 
 
IPlayer* projectileOwner(void* projectile);

 
 
namespace {
float* const g_phy_feetOnGroundNormal = Vars::getFloat("phy-soldier-feet-contact-normal", 0.5f);
}
static float* const g_extendRay           = Vars::getFloat("coll-soldier-extend-ray", 0.89999998f);      
static float* const g_feetLevel           = Vars::getFloat("phy-soldier-feet-level", -0.039999999f);     
}
}
}

namespace {
using namespace dice::hfe;
using namespace dice::hfe::world;
int* const g_soldierTakeFallDamage = Vars::getInt("phy-soldier-take-fall-damage", 1);
}

namespace dice {
namespace hfe {
namespace world {
namespace {
float* const g_soldierOverrunImpactModifier = Vars::getFloat("coll-soldier-overrun-impact-mod", 2.5f);
}
static float* g_crushDepth          = Vars::getFloat("coll-soldier-crush-depth", 0.050000001f);  // [CHOSEN, not recovered] non-const pointer form chosen for solveImpulse
}
}
}

namespace {
using namespace dice::hfe;
using namespace dice::hfe::world;
float* g_soldierCollisionTestRadiusModifier =  // [CHOSEN, not recovered] non-const pointer form chosen for solveImpulse
    Vars::getFloat("coll-soldier-collision-test-radius-mod", 0.99899995f);
}

namespace {
float* const g_soldierCollisionAdjustModifier = Vars::getFloat("coll-soldier-collision-adjust-mod", 2.0f);
int* g_soldierCollisionTestCount = Vars::getInt("coll-soldier-collision-test-count", 8);  // [CHOSEN, not recovered] non-const pointer form chosen for solveImpulse
int* g_soldierCollisionTestCountBackOff =  // [CHOSEN, not recovered] non-const pointer form chosen for solveImpulse
    Vars::getInt("coll-soldier-collision-test-count-start-backAt", 3);
float* g_impulseMod = Vars::getFloat("phy-imp-mod", 1.0f);  // [CHOSEN, not recovered] non-const pointer form chosen for solveImpulse
}

namespace dice {
namespace hfe {
namespace world {
static int*   const g_drawSoldier        = Vars::getInt("coll-draw-soldier", 0);                        
}
}
}

namespace {
using namespace dice::hfe;
using namespace dice::hfe::world;
float* const g_soldierCrouchHeight = Vars::getFloat("coll-soldier-crouch-height", 1.39999998f);
float* const g_soldierProneHeight  = Vars::getFloat("coll-soldier-prone-height", 0.80000001f);
float* g_soldierPivotHeight = Vars::getFloat("coll-soldier-pivot-height", 1.0f);  // [CHOSEN, not recovered] retained mutable pointer, key and default
}

namespace dice {
namespace hfe {
namespace world {

static float* const& g_crouchHeight = g_soldierCrouchHeight;
static float* const& g_proneHeight  = g_soldierProneHeight;
}
}
}

namespace {
float* const g_startFloat = Vars::getFloat("phy-soldier-start-float", 0.99000001f);
float* const g_stopFloat  = Vars::getFloat("phy-soldier-stop-float", 0.89999998f);
}

namespace dice {
namespace hfe {
namespace world {
static float* g_crushMinPosSpeedSq  = Vars::getFloat("phy-soldier-crush-minposspeedsqr", 12.0f);  // [CHOSEN, not recovered] non-const pointer form chosen for solveImpulse
static float* const g_crushMinVehicleSpeedSq =
    Vars::getFloat("phy-soldier-crush-minvehicleposspeedsqr", 2.0f);                                    

 
 
 
static int g_solveImpulseDepth = 0;

 
 
 
static const float k30HzTick = 0.033333335f;

static inline void zero(Vec3& v) /* RECON: unverified */ { v.x = v.y = v.z = 0.0f; }

 
 
#if defined(_MSC_VER)
#  define BF2_SOLDIER_VCALL __thiscall
#else
#  define BF2_SOLDIER_VCALL
#endif

template <class Fn>
static inline Fn soldierVSlot(void* object, unsigned int byteOffset)
/* RECON: unverified */ {
    return ((Fn)((*reinterpret_cast<void***>(object))[byteOffset / 4]));
}

typedef void (BF2_SOLDIER_VCALL* DebugDrawObjectFn)(void*, unsigned int,
                                                     const Mat4&, const std::string&);
#undef BF2_SOLDIER_VCALL

static bool projectileDamagesMandownSoldiers(void* projectile)
/* RECON: unverified */ {
     
     
     
     
    return static_cast<GenericProjectile*>(static_cast<IProjectileObject*>(projectile))
        ->getDamageMandownSoldiers();
}

static void drawSoldierProbe(const Mat4& transform)
/* RECON: unverified */ {
     
     
    IBase* const renderer = ::dice::hfe::classManager->getSingleton(std::string("DebugRenderer"));
    if (renderer)
        soldierVSlot<DebugDrawObjectFn>(renderer, 0x14)(
            renderer, geom::CID_DebugSphereMeshTemplate, transform, std::string());
}

static Vec3 transformPoint(const Mat4& transform, const Vec3& point)
/* RECON: unverified */ {
    Vec3 result;
    result.x = transform.m[4] * point.y + transform.m[0] * point.x
             + transform.m[8] * point.z + transform.m[12];
    result.y = transform.m[9] * point.z + transform.m[5] * point.y
             + transform.m[1] * point.x + transform.m[13];
    result.z = point.z * transform.m[10] + point.y * transform.m[6]
             + point.x * transform.m[2] + transform.m[14];
    return result;
}

static Vec3 normalizedLikeEngine(const Vec3& value)
/* RECON: unverified */ {
    Vec3 result = value;
    const float lengthSq = value.z * value.z + value.y * value.y + value.x * value.x;
    if (fabsf(lengthSq - 1.0f) >= FLT_EPSILON)
    {
        if (fabsf(lengthSq) >= FLT_EPSILON)
        {
            const float invLength = 1.0f / sqrtf(lengthSq);
            result.x *= invLength;
            result.y *= invLength;
            result.z *= invLength;
        }
        else
        {
            zero(result);
        }
    }
    return result;
}

static inline Vec3 soldierVecSub(const Vec3& a, const Vec3& b)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline Vec3 soldierVecCopy(const Vec3& v)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    return Vec3(v.x, v.y, v.z);
}

static inline void soldierVecAssign(Vec3& target, const Vec3& source)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    target.x = source.x;
    target.y = source.y;
    target.z = source.z;
}

static inline void soldierVecNormalize(Vec3& v)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    const float lengthSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (FLT_EPSILON > fabsf(lengthSq - 1.0f))
        return;
    if (FLT_EPSILON > fabsf(lengthSq))
    {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        return;
    }
    const float inverse = 1.0f / sqrtf(lengthSq);
    v.x = v.x * inverse;
    v.y = v.y * inverse;
    v.z = v.z * inverse;
}

namespace {




bool checkRayEntersSphere(Vec3* outPosition, Vec3* outNormal,
                          const Vec3& start, const Vec3& end,
                          const Vec3& center, float radius)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    return soldier_ray_arithmetic::entersSphere(outPosition,outNormal,start,end,center,radius);
#else
    Vec3 fromCenter;
    fromCenter.x = start.x - center.x;
    fromCenter.y = start.y - center.y;
    fromCenter.z = start.z - center.z;
    const float c = fromCenter.x * fromCenter.x + fromCenter.y * fromCenter.y
                  + fromCenter.z * fromCenter.z - radius * radius;
    if (!(0.0f < c))
        return false;

    Vec3 direction;
    direction.x = end.x - start.x;
    direction.y = end.y - start.y;
    direction.z = end.z - start.z;
    const float b = 2.0f * (fromCenter.x * direction.x + fromCenter.y * direction.y
                            + fromCenter.z * direction.z);
    const float a = direction.x * direction.x + direction.y * direction.y
                  + direction.z * direction.z;
    const float discriminant = b * b - 4.0f * c * a;
    if (!(0.0f < discriminant))
        return false;

    const float root = sqrtf(discriminant);
    const float numerator = b >= 0.0f ? root - b : -root - b;
    const float fraction = numerator / (2.0f * a);
    if (fraction < 0.0f || !(fraction < 1.0f))
        return false;

    if (outPosition)
    {
        outPosition->x = start.x + direction.x * fraction;
        outPosition->y = start.y + direction.y * fraction;
        outPosition->z = start.z + direction.z * fraction;
    }
    if (outNormal)
    {
        Vec3 reverse;
        reverse.x = -direction.x;
        reverse.y = -direction.y;
        reverse.z = -direction.z;
        *outNormal = normalizedLikeEngine(reverse);
    }
    return true;
#endif
}

}  

 
SoldierResponsePhysics::SoldierResponsePhysics()
    : m_refCount(1),
      m_positionalAdjusts1(0.0f, 0.0f, 0.0f),
      m_positionalAdjusts2(0.0f, 0.0f, 0.0f),
      m_surfacePositionalSpeed(0.0f, 0.0f, 0.0f),
      m_positionalAdjusts3(0.0f, 0.0f, 0.0f),
      m_feetContactNormal(0.0f, 0.0f, 0.0f),
      m_contactCount(0),
      m_averageFriction(1.0f),
      m_averageElasticity(0.0f),
      m_averageResistance(0.0f),
      m_frictionFlags(0),
      m_permanentGrip(1),
      m_dwordE4(0),
      m_collisionChecked2(0),
      m_intersectingTerrainPoint(0.0f, 0.0f, 0.0f),
      m_isIntersectingTerrain(false),
      m_byteF9(false),
      m_byteFA(false),
      m_isFloating(false)
/* RECON: different 33:27744 33:62190 */ {
}

SoldierResponsePhysics::~SoldierResponsePhysics() /* RECON: different 33:50822 33:56578 */ {}

void SoldierResponsePhysics::addRef()  { ++m_refCount; }
int  SoldierResponsePhysics::getRef()  { return m_refCount; }
int  SoldierResponsePhysics::release()
{
    int r = m_refCount; --r; m_refCount = r;
    if (r == 0) delete this;
    return r;
}

void* SoldierResponsePhysics::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)             return const_cast<SoldierResponsePhysics*>(this);
    if (iid == IID_IResponsePhysics)  return const_cast<SoldierResponsePhysics*>(this);
    return 0;
}

 
void SoldierResponsePhysics::reset()
/* RECON: different 33:45089 */ {
    Vec3& adj1 = m_positionalAdjusts1;
    adj1.x = 0.0f;
    adj1.y = 0.0f;
    adj1.z = 0.0f;
    Vec3& adj2 = m_positionalAdjusts2;
    adj2.y = 0.0f;
    adj2.z = 0.0f;
    const bool was = m_byteFA;
    m_contactCount = 0;
    m_byteFA = false;
    m_byteF9 = was;
    const float* feetNormal = g_phy_feetOnGroundNormal;
    adj2.x = 0.0f;
    const float feetY = *feetNormal;
    Vec3& normal = m_feetContactNormal;
    normal.z = 0.0f;
    normal.x = 0.0f;
    normal.y = feetY;
    Vec3& adj3 = m_positionalAdjusts3;
    adj3.x = 0.0f;
    adj3.y = 0.0f;
    adj3.z = 0.0f;
}

unsigned int SoldierResponsePhysics::getClassID() const { return CID_SoldierResponsePhysics; }

 
 
 
 
void SoldierResponsePhysics::checkObjectVsObject(IObject* soldier, IObject* other,
                                                  float dt, bool  )
/* RECON: different 33:64039 */ {
    IResponsePhysics* const response = static_cast<IResponsePhysics*>(L::responsePhysics(other));
    if (!response)
        return;

    const unsigned int cid = response->getClassID();
    if (!m_enabled)
    {
        if (cid != CID_PointResponsePhysics && cid != CID_RotationalPointResponsePhysics)
            return;
        if (!other)
            return;
        void* const projectile = other->queryInterface(IID_IProjectileObject);
        if (!projectile || !projectileDamagesMandownSoldiers(projectile))
            return;
        checkSoldierVsPoint(soldier, other, dt);
        return;
    }

    if (cid == CID_SoldierResponsePhysics)
    {
        checkSoldierVsSoldier(soldier, other, dt, 1.0f);
        return;
    }
    if (cid == CID_PointResponsePhysics || cid == CID_RotationalPointResponsePhysics)
    {
        checkSoldierVsPoint(soldier, other, dt);
        return;
    }
    if (cid == CID_ResponsePhysics || cid == CID_StaticResponsePhysics)
    {
        checkSoldierVsMesh(soldier, other, dt, 1.0f, true);
        return;
    }

    Debug(DEBUGTYPE_6, "Physics/SoldierResponse.cpp", 525)
        << "Unknown response physics class";
}

 
 
 

void SoldierResponsePhysics::checkVsTerrain(float dt)
{
    internal_checkVsTerrain(dt, 1.0f);
}

void SoldierResponsePhysics::impulseOn(const Vec3&, const Vec3& b, const Vec3& c, float f, int i, int j)
{
    if (!m_enabled)
        return;
    internalImpulseOn(b, c, f, i, j, false);
}

void SoldierResponsePhysics::setCollisionChecked(unsigned int v)     { m_collisionChecked2 = v; }
unsigned int SoldierResponsePhysics::getCollisionChecked() const     { return m_collisionChecked2; }

bool SoldierResponsePhysics::getIsIntersectingTerrain(Vec3& out) const
{
    const float px = m_intersectingTerrainPoint.x;
    const float py = m_intersectingTerrainPoint.y;
    const float pz = m_intersectingTerrainPoint.z;
    out.x = px;
    out.y = py;
    out.z = pz;
    return m_isIntersectingTerrain;
}

unsigned char SoldierResponsePhysics::getPermanentGrip() const       { return m_permanentGrip; }
void SoldierResponsePhysics::setPermanentGrip(unsigned char v)       { m_permanentGrip = v; }
void SoldierResponsePhysics::setSurfacePositionalSpeed(const Vec3& v)
/* RECON: different 33:41965 */ {
    const Vec3 speed(v);
    m_surfacePositionalSpeed = speed;
}
const Vec3& SoldierResponsePhysics::getSurfacePositionalSpeed() const{ return m_surfacePositionalSpeed; }
const Vec3& SoldierResponsePhysics::getPositionalAdjusts() const     { return m_positionalAdjusts1; }

 
 
 
 

 
 
 
 
 
bool SoldierResponsePhysics::testIfValidTransformation(const Mat4& transformation,
                                                        bool includeNoCollisionObjects)
/* RECON: different 33:42247 */ {
    std::vector<IObject*> objects(objectManager->getObjectTempVector());
    ObjectIgnoreInterfacePredicator predicator(
        0x1000100u + (includeNoCollisionObjects ? 8u : 0u), IID_IProjectileObject);

    Soldier* const soldier = static_cast<Soldier*>(m_object);
    const float radius = soldier->getSoldierRadius();
    const Vec3& center = *reinterpret_cast<const Vec3*>(&transformation.m[12]);
    objectManager->getObjectsFromGrid(
        center, m_object->getPhysicBoundingRadius(), objects, &predicator);
    const Vec3& zeroVelocity = Vec3::getZero();

    std::vector<Vec3> normals;
    std::vector<Vec3> positions;
    std::vector<float> distancesA;
    std::vector<float> distancesB;

    for (std::vector<IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        IResponsePhysics* response =
            static_cast<IResponsePhysics*>(L::responsePhysics(*it));
        while (response)
        {
            IObject* const responseObject = response->getObject();
            if (responseObject->hasCollisionLod(2))
            {
                ICollisionMesh* const mesh =
                    static_cast<ICollisionMesh*>(L::collisionMesh(responseObject));
                const unsigned int cid = response->getClassID();
                if (response != this
                    && cid != CID_PointResponsePhysics
                    && cid != CID_RotationalPointResponsePhysics)
                {
                    const Mat4& objectToWorld = responseObject->getAbsoluteTransformation();
                    const Mat4& worldToObject = responseObject->getInvAbsoluteTransformation();

                    int sampleCount = 0;
                    float sampleStep = 0.0f;
                    getSoldierHeight(&sampleCount, &sampleStep);             
                    soldier->getPose();                                     
                    const float baseOffset = radius - *g_soldierPivotHeight;  // [CHOSEN, not recovered] retained offset local with renamed pivot

                    for (int i = 0; i < sampleCount; ++i)
                    {
                        Vec3 sample;
                        sample.x = transformation.m[12];
#if DEDICATED && !defined(_MSC_VER)
                        sample.y=soldier_contact_arithmetic::sampleHeight(transformation.m[13],i,sampleStep,baseOffset);
#else
                        sample.y = transformation.m[13] + i * sampleStep + baseOffset;
#endif
                        sample.z = transformation.m[14];
                        if (mesh->getDistanceToSphere(
                                2, false, objectToWorld, worldToObject,
                                sample, zeroVelocity, radius,
                                normals, positions, distancesA, distancesB, 0))
                            return false;
                    }
                }
            }
            response = response->getNextToCheck();
        }
    }
    return true;
}

 
bool SoldierResponsePhysics::poseChangeTest(IObject* soldierObject, IObject* otherObject, float dt)  // [CHOSEN, not recovered] parameter names and placement chosen by trial
/* RECON: different 33:58054 */ {
    if (!m_enabled)  // [CHOSEN, not recovered] retained early exit for disabled response
        return true;

    Soldier* const soldier = static_cast<Soldier*>(soldierObject);  // [CHOSEN, not recovered] retained cast and named soldier pointer
    SoldierPose pose = soldier->getPose();  // [CHOSEN, not recovered] retained enum local for current pose
    if (pose == SoldierPose_Swim)  // [CHOSEN, not recovered] retained early exit for swimming
        return false;

    const float radius = static_cast<Soldier*>(m_object)->getSoldierRadius();  // [CHOSEN, not recovered] inline cast for first object read
    const float standingHeight = static_cast<Soldier*>(m_object)->getStandingHeight();  // [CHOSEN, not recovered] repeated cast for second object read
    const float pivotHeight = *g_soldierPivotHeight;  // [CHOSEN, not recovered] named pivot local for both cases
    const SoldierPose requestedPose = soldier->getRequestedPose();  // [CHOSEN, not recovered] retained enum local for request

    switch (requestedPose)  // [CHOSEN, not recovered] switch inferred from three way dispatch
    {
    case SoldierPose_Stand:  // [CHOSEN, not recovered] standing case first for vector lifetimes
    {
        Vec3 bottom = soldierObject->getAbsolutePosition();  // [CHOSEN, not recovered] position copied with Vec3 constructor
#if DEDICATED && !defined(_MSC_VER)  // [CHOSEN, not recovered] existing platform split retained
        Vec3 top = bottom;  // [CHOSEN, not recovered] copy position before adjusting either height
        top.y = standingHeight + (top.y - pivotHeight) - radius;  // [CHOSEN, not recovered] add standing height before adjusting bottom
        bottom.y -= pivotHeight;  // [CHOSEN, not recovered] adjust bottom separately after top
#else  // [CHOSEN, not recovered] retained alternate build outside listing
        bottom.y -= pivotHeight;  // [CHOSEN, not recovered] retained alternate build outside listing
        Vec3 top = bottom;  // [CHOSEN, not recovered] retained alternate build outside listing
        top.y += standingHeight - radius;  // [CHOSEN, not recovered] retained alternate build outside listing
#endif  // [CHOSEN, not recovered] existing platform split retained
        if (expandSoldierCollision(bottom, top, radius, otherObject, dt))  // [CHOSEN, not recovered] positive test before changing pose
            pose = SoldierPose_Stand;  // [CHOSEN, not recovered] assign enum before shared comparison
        break;  // [CHOSEN, not recovered] share final comparison across cases
    }
    case SoldierPose_Crouch:  // [CHOSEN, not recovered] crouching case second for vector lifetimes
        if (pose == SoldierPose_Stand)  // [CHOSEN, not recovered] handle standing to crouching directly
            pose = SoldierPose_Crouch;  // [CHOSEN, not recovered] separate assignment for standing soldier
        else  // [CHOSEN, not recovered] isolate crouching expansion in else
        {
            Vec3 bottom = soldierObject->getAbsolutePosition();  // [CHOSEN, not recovered] position copied with Vec3 constructor
#if DEDICATED && !defined(_MSC_VER)  // [CHOSEN, not recovered] existing platform split retained
            Vec3 top = bottom;  // [CHOSEN, not recovered] copy position before adjusting either height
            top.y = top.y - pivotHeight + *g_soldierCrouchHeight - radius;  // [CHOSEN, not recovered] compute crouching top before adjusting bottom
            bottom.y -= pivotHeight;  // [CHOSEN, not recovered] adjust bottom separately after top
#else  // [CHOSEN, not recovered] retained alternate build outside listing
            bottom.y -= pivotHeight;  // [CHOSEN, not recovered] retained alternate build outside listing
            Vec3 top = bottom;  // [CHOSEN, not recovered] retained alternate build outside listing
            top.y += *g_crouchHeight - radius;  // [CHOSEN, not recovered] retained alternate build and crouch alias
#endif  // [CHOSEN, not recovered] existing platform split retained
            if (expandSoldierCollision(bottom, top, radius, otherObject, dt))  // [CHOSEN, not recovered] positive test before changing pose
                pose = SoldierPose_Crouch;  // [CHOSEN, not recovered] assign enum before shared comparison
        }
        break;  // [CHOSEN, not recovered] share final comparison across cases
    case SoldierPose_Prone:  // [CHOSEN, not recovered] prone before default in source
        pose = SoldierPose_Prone;  // [CHOSEN, not recovered] assign enum before shared comparison
        break;  // [CHOSEN, not recovered] share final comparison across cases
    default:  // [CHOSEN, not recovered] default case for unsupported request
        Debug(DEBUGTYPE_6, "Physics/SoldierResponse.cpp", 1585).getStream()  // [CHOSEN, not recovered] explicit stream accessor and retained type
            << "Requested pose does not exist";  // [CHOSEN, not recovered] stream insertion for recovered message
    }

    return pose == requestedPose;  // [CHOSEN, not recovered] single return for shared comparison
}

bool SoldierResponsePhysics::expandSoldierCollision(const Vec3& a, const Vec3& b, float f,
                                                    IObject* other, float g)
{
    if (!m_enabled)
        return true;
    IResponsePhysics* response = static_cast<IResponsePhysics*>(L::responsePhysics(other));
    if (!response || response == this)
        return true;
    const unsigned int cid = response->getClassID();
    if (cid == CID_SoldierResponsePhysics)
        return soldierPoseChangeCheckVsSoldier(a, b, f, other, g);
    if (cid == CID_ResponsePhysics || cid == CID_StaticResponsePhysics)
        return soldierPoseChangeCheckVsMesh(a, b, f, other, g);
    return true;
}

 
bool SoldierResponsePhysics::soldierPoseChangeCheckVsSoldier(const Vec3&, const Vec3&, float, IObject*, float)
{
    return true;
}

 
 
 
bool SoldierResponsePhysics::soldierPoseChangeCheckVsMesh(const Vec3& start, const Vec3& end,
                                                           float radius, IObject* other,
                                                           float  )
{
    if (!m_enabled)
        return true;

    getObject();                                                         
    const Mat4& objectToWorld = other->getAbsoluteTransformation();
    const Mat4& worldToObject = other->getInvAbsoluteTransformation();
    getObject()->getAbsoluteTransformation();                            

    {
        Mat4 debugTransformations[5];
    }

    std::vector<Vec3> normals;
    std::vector<Vec3> positions;
    std::vector<float> distancesA;
    std::vector<float> distancesB;

    if (!other->hasCollisionLod(2))
        return true;

    ICollisionMesh* const mesh =
        static_cast<ICollisionMesh*>(L::collisionMesh(other));
    Vec3 velocity(end.x - start.x, end.y - start.y, end.z - start.z);
    if (mesh->getDistanceToSphere(
            2, false, objectToWorld, worldToObject, start, velocity,
            radius * 0.94999999f,
            normals, positions, distancesA, distancesB, 0))
        return false;
    return true;
}

 
 
void SoldierResponsePhysics::hitByMovingObject(const Vec3& speed)
/* RECON: different 33:21824 */ {
    Vec3 scaled(speed.x * *g_soldierOverrunImpactModifier,
                speed.y * *g_soldierOverrunImpactModifier,
                speed.z * *g_soldierOverrunImpactModifier);
    static_cast<Soldier*>(m_object)->setHitByVehicleSpeed(scaled);
}

 
 
float SoldierResponsePhysics::getSoldierHeight(int* countOut, float* stepOut)
/* RECON: different 33:53553 */ {
    Soldier* const soldier = static_cast<Soldier*>(m_object);
    float height = soldier->getStandingHeight();                           
    const SoldierPose pose = soldier->getPose();                           
    const float radius = soldier->getSoldierRadius();                      

    switch (pose)
    {
    case SoldierPose_Crouch:
    case SoldierPose_Swim:
        height = *g_soldierCrouchHeight;
        if (countOut)
            *countOut = 3;
        break;
    case SoldierPose_Prone:
        height = *g_soldierProneHeight;
        if (countOut)
            *countOut = 1;
        if (stepOut && countOut)
            *stepOut = 0.0f;
        return height;
    case SoldierPose_Stand:
        if (countOut)
            *countOut = 5;
        break;
    default:
        Debug(DEBUGTYPE_6, "Physics/SoldierResponse.cpp", 597) << "Pose does not exist";
        return height;
    }

    if (stepOut && countOut)
#if DEDICATED && !defined(_MSC_VER)
        *stepOut=soldier_arithmetic::heightStep(height,(radius),*countOut);
#else
        *stepOut = (height - (radius + radius)) / (*countOut - 1);
#endif
    return height;
}

 
 
 
 
void SoldierResponsePhysics::checkSoldierVsSoldier(IObject* firstObject, IObject* secondObject,
                                                    float  , float scale)  // [CHOSEN, not recovered] parameter name and unused argument retained
/* RECON: different 33:42552 */ {
    IPhysicsNode* const firstNode =  // [CHOSEN, not recovered] retained local for node pointer
        static_cast<IPhysicsNode*>(L::physicsNode(firstObject));  // [CHOSEN, not recovered] existing accessor for offset 0x44
    IPhysicsNode* const secondNode =  // [CHOSEN, not recovered] retained local for node pointer
        static_cast<IPhysicsNode*>(L::physicsNode(secondObject));  // [CHOSEN, not recovered] existing accessor for offset 0x44
    if (!firstNode->getEnabled() || !secondNode->getEnabled())  // [CHOSEN, not recovered] combined early exit form retained
        return;
    if (L::parent(firstObject) || L::parent(secondObject))  // [CHOSEN, not recovered] existing parent accessor and combined test
        return;

    ++collisionStatsData->unknown18;  // [CHOSEN, not recovered] retained counter name for offset 0x18

    SoldierResponsePhysics* const firstResponse =  // [CHOSEN, not recovered] retained local for response pointer
        static_cast<SoldierResponsePhysics*>(L::responsePhysics(firstObject));  // [CHOSEN, not recovered] existing accessor for offset 0x48
    SoldierResponsePhysics* const secondResponse =  // [CHOSEN, not recovered] retained local for response pointer
        static_cast<SoldierResponsePhysics*>(L::responsePhysics(secondObject));  // [CHOSEN, not recovered] existing accessor for offset 0x48
#if DEDICATED && !defined(_MSC_VER)  // [CHOSEN, not recovered] existing platform split retained
    const Mat4& firstMatrix = firstObject->getAbsoluteTransformation();  // [CHOSEN, not recovered] named matrix reference for translation
    Vec3 first(firstMatrix.m[12], firstMatrix.m[13], firstMatrix.m[14]);  // [CHOSEN, not recovered] direct constructor for translated position
    const Mat4& secondMatrix = secondObject->getAbsoluteTransformation();  // [CHOSEN, not recovered] named matrix reference for translation
    Vec3 second(secondMatrix.m[12], secondMatrix.m[13], secondMatrix.m[14]);  // [CHOSEN, not recovered] direct constructor for translated position

    const float firstBottom = -*g_soldierPivotHeight;  // [CHOSEN, not recovered] retained offset local with renamed pivot
    const float firstHeight = firstResponse->getSoldierHeight(0, 0);  // [CHOSEN, not recovered] separate height before subtracting pivot
    const float firstTop = firstHeight - *g_soldierPivotHeight;  // [CHOSEN, not recovered] retained offset local with renamed pivot
    const float secondBottom = -*g_soldierPivotHeight;  // [CHOSEN, not recovered] retained offset local with renamed pivot
    const float secondHeight = secondResponse->getSoldierHeight(0, 0);  // [CHOSEN, not recovered] separate height before subtracting pivot
    const float secondTop = secondHeight - *g_soldierPivotHeight;  // [CHOSEN, not recovered] retained offset local with renamed pivot
    if (firstBottom + first.y > secondTop + second.y  // [CHOSEN, not recovered] combined rejection using offset first
        || first.y + firstTop < second.y + secondBottom)  // [CHOSEN, not recovered] position first in second comparison
        return;

    first.y = 0.0f; // [CHOSEN, not recovered] statement form chosen, function not exact
    second.y = 0.0f; // [CHOSEN, not recovered] statement form chosen, function not exact
    Vec3 separation(second.x - first.x, second.y - first.y, second.z - first.z);  // [CHOSEN, not recovered] constructor for horizontal difference
    const float distanceSq = separation.x * separation.x + separation.y * separation.y  // [CHOSEN, not recovered] include zero vertical term
                           + separation.z * separation.z;  // [CHOSEN, not recovered] squared length expressed via components
    const float diameter = static_cast<Soldier*>(firstObject)->getSoldierRadius()  // [CHOSEN, not recovered] retained cast for slot 0x2bc
                         * scale * 2.0f;  // [CHOSEN, not recovered] doubling expressed as multiplication
    if (distanceSq > diameter * diameter)
        return;

    const float distance = sqrtf(distanceSq);
    if (distance < 0.01f)  // [CHOSEN, not recovered] retained threshold from existing branches
    {
        soldierVecAssign(separation, Vec3(0.0f, 0.0f, 1.0f));  // [CHOSEN, not recovered] existing helper for component assignment
    }
    else
    {
        const float inverse = 1.0f / distance;  // [CHOSEN, not recovered] named reciprocal for in-place scaling
        separation.x *= inverse;  // [CHOSEN, not recovered] component form of in-place normalization
        separation.y *= inverse;  // [CHOSEN, not recovered] component form of in-place normalization
        separation.z *= inverse;  // [CHOSEN, not recovered] component form of in-place normalization
    }

    const float depth = diameter - distance;
    const Vec3 overlap = vec3Scaled(separation, depth);  // [CHOSEN, not recovered] existing scale function for observed products
    firstResponse->internalImpulseOn(Vec3::getZero(), separation, depth, 47, 47, false);
    secondResponse->internalImpulseOn(Vec3::getZero(), Vec3(-separation.x, -separation.y, -separation.z), depth, 47, 47, false);  // [CHOSEN, not recovered] constructor for opposite normal temporary
#else  // [CHOSEN, not recovered] retained alternate build outside listing
    const Mat4& firstTransformation = firstObject->getAbsoluteTransformation();  // [CHOSEN, not recovered] retained alternate build outside listing
    const Mat4& secondTransformation = secondObject->getAbsoluteTransformation();  // [CHOSEN, not recovered] retained alternate build outside listing
    const float pivotHeight = *g_soldierPivotHeight;  // [CHOSEN, not recovered] retained offset local with renamed pivot

    const float firstMin = firstTransformation.m[13] - pivotHeight;  // [CHOSEN, not recovered] retained alternate build outside listing
    const float firstMax = firstTransformation.m[13]  // [CHOSEN, not recovered] retained alternate build outside listing
                         + firstResponse->getSoldierHeight(0, 0) - pivotHeight;  // [CHOSEN, not recovered] retained alternate build outside listing
    const float secondMin = secondTransformation.m[13] - pivotHeight;  // [CHOSEN, not recovered] retained alternate build outside listing
    const float secondMax = secondTransformation.m[13]  // [CHOSEN, not recovered] retained alternate build outside listing
                          + secondResponse->getSoldierHeight(0, 0) - pivotHeight;  // [CHOSEN, not recovered] retained alternate build outside listing
    if (firstMin > secondMax || secondMin > firstMax)  // [CHOSEN, not recovered] retained alternate build outside listing
        return;  // [CHOSEN, not recovered] retained alternate build outside listing

    Vec3 separation;  // [CHOSEN, not recovered] retained alternate build outside listing
    separation.x = secondTransformation.m[12] - firstTransformation.m[12];  // [CHOSEN, not recovered] retained alternate build outside listing
    separation.y = 0.0f;  // [CHOSEN, not recovered] retained alternate build outside listing
    separation.z = secondTransformation.m[14] - firstTransformation.m[14];  // [CHOSEN, not recovered] retained alternate build outside listing
    const float diameter = static_cast<Soldier*>(firstObject)->getSoldierRadius()  // [CHOSEN, not recovered] retained alternate build outside listing
                         * scale * 2.0f;  // [CHOSEN, not recovered] retained alternate build outside listing
    const float distanceSq = separation.x * separation.x + separation.z * separation.z;  // [CHOSEN, not recovered] retained alternate build outside listing
    if (distanceSq > diameter * diameter)  // [CHOSEN, not recovered] retained alternate build outside listing
        return;  // [CHOSEN, not recovered] retained alternate build outside listing

    const float distance = sqrtf(distanceSq);  // [CHOSEN, not recovered] retained alternate build outside listing
    Vec3 normal;  // [CHOSEN, not recovered] retained alternate build outside listing
    if (distance >= 0.0099999998f)  // [CHOSEN, not recovered] retained alternate build outside listing
    {
        normal.x = separation.x / distance;  // [CHOSEN, not recovered] retained alternate build outside listing
        normal.y = 0.0f;  // [CHOSEN, not recovered] retained alternate build outside listing
        normal.z = separation.z / distance;  // [CHOSEN, not recovered] retained alternate build outside listing
    }
    else  // [CHOSEN, not recovered] retained alternate build outside listing
    {
        normal.x = 0.0f;  // [CHOSEN, not recovered] retained alternate build outside listing
        normal.y = 0.0f;  // [CHOSEN, not recovered] retained alternate build outside listing
        normal.z = 1.0f;  // [CHOSEN, not recovered] retained alternate build outside listing
    }

    const float depth = diameter - distance;  // [CHOSEN, not recovered] retained alternate build outside listing
    firstResponse->internalImpulseOn(Vec3::getZero(), normal, depth, 47, 47, false);  // [CHOSEN, not recovered] retained alternate build outside listing
    normal.x = -normal.x;  // [CHOSEN, not recovered] retained alternate build outside listing
    normal.y = -normal.y;  // [CHOSEN, not recovered] retained alternate build outside listing
    normal.z = -normal.z;  // [CHOSEN, not recovered] retained alternate build outside listing
    secondResponse->internalImpulseOn(Vec3::getZero(), normal, depth, 47, 47, false);  // [CHOSEN, not recovered] retained alternate build outside listing
#endif  // [CHOSEN, not recovered] retained alternate build outside listing

     
}

 
 
 
float SoldierResponsePhysics::checkSoldierVsMesh(IObject* soldierObject, IObject* otherObject,
                                                  float  , float scale,
                                                  bool useReturnedNormals)
/* RECON: different 33:59374 */ {
#if DEDICATED && !defined(_MSC_VER)
    
    namespace arithmetic = soldier_contact_arithmetic;
#endif
    BF_ASSERT(soldierObject != 0);  // [CHOSEN, not recovered] assertion condition guessed
    if (!m_enabled)
        return 0.0f;
    if (L::parent(soldierObject))
        return 0.0f;

    SoldierResponsePhysics* const soldierResponse =
        static_cast<SoldierResponsePhysics*>(L::responsePhysics(soldierObject));
    IResponsePhysics* const otherResponse =
        static_cast<IResponsePhysics*>(L::responsePhysics(otherObject));

    if (!soldierObject->hasCollisionLod(1))
        return 0.0f;
    ICollisionMesh* const soldierMesh =
        static_cast<ICollisionMesh*>(L::collisionMesh(soldierObject));
    if (!otherObject->hasCollisionLod(2))
        return 0.0f;
    ICollisionMesh* const otherMesh =
        static_cast<ICollisionMesh*>(L::collisionMesh(otherObject));

    ++collisionStatsData->unknown14;

    SoldierPhysicsNode* const soldierNode =
        static_cast<SoldierPhysicsNode*>(L::physicsNode(soldierObject));
    IPhysicsNode* const otherRootNode =
        static_cast<IPhysicsNode*>(L::physicsNode(getRootParent(otherObject)));
    IPhysicsNode* const otherNode =
        static_cast<IPhysicsNode*>(L::physicsNode(otherObject));

    const Mat4& otherToWorld = otherObject->getAbsoluteTransformation();
    const Mat4& worldToOther = otherObject->getInvAbsoluteTransformation();
    soldierObject->getAbsoluteTransformation();                               

    const Mat4& soldierPrevious = soldierNode->getPrevTransformation();
#if DEDICATED && !defined(_MSC_VER)
     
    const Vec3& previousPosition=*reinterpret_cast<const Vec3*>(&soldierPrevious.m[12]);
#else
    Vec3 previousPosition;
    previousPosition.x = soldierPrevious.m[12];
    previousPosition.y = soldierPrevious.m[13];
    previousPosition.z = soldierPrevious.m[14];
#endif

    Vec3 surfaceMotion;
    if (otherResponse->getClassID() == CID_ResponsePhysics)
    {
        Mat4 inversePreviousOther = Mat4::getIdentity();
        inversePreviousOther.setInverse(otherNode->getPrevTransformation());
#if DEDICATED && !defined(_MSC_VER)
        const Vec3 previousInOther=arithmetic::stored(arithmetic::transformed(inversePreviousOther.m,previousPosition));
        const __typeof__(arithmetic::transformed(otherNode->getAbsoluteTransformation().m,previousInOther)) mappedPrevious = arithmetic::transformed(otherNode->getAbsoluteTransformation().m,previousInOther);
        surfaceMotion=Vec3(((float)(((mappedPrevious.x)-((previousPosition.x))))),
            ((float)(((mappedPrevious.y)-((previousPosition.y))))),((float)(((mappedPrevious.z)-((previousPosition.z))))));
#else
        const Vec3 previousInOther = transformPoint(inversePreviousOther, previousPosition);
        const Vec3 mappedPrevious =
            transformPoint(otherNode->getAbsoluteTransformation(), previousInOther);
        surfaceMotion.x = mappedPrevious.x - previousPosition.x;
        surfaceMotion.y = mappedPrevious.y - previousPosition.y;
        surfaceMotion.z = mappedPrevious.z - previousPosition.z;
#endif
    }

    Vec3 relativeTravel;
    soldierVecAssign(relativeTravel, soldierVecSub(
        soldierVecSub(soldierObject->getAbsolutePosition(), previousPosition), surfaceMotion));

    const Vec3 currentPosition = soldierVecCopy(soldierObject->getAbsolutePosition());
    const Vec3 sampleBase = soldierVecSub(currentPosition, relativeTravel);

    std::vector<Vec3> normals;
    std::vector<Vec3> positions;
    std::vector<float> primaryDistances;
    std::vector<float> secondaryDistances;
    std::vector<int> materials;

    int sampleCount = 0;
    float sampleStep = 0.0f;
    getSoldierHeight(&sampleCount, &sampleStep);                               
    static_cast<Soldier*>(soldierObject)->getPose();                           
    const float radius = static_cast<Soldier*>(m_object)->getSoldierRadius();
    const float baseVerticalOffset = radius - *g_soldierPivotHeight;  // [CHOSEN, not recovered] retained offset local with renamed pivot

#if DEDICATED && !defined(_MSC_VER)
    Vec3 travelDirection = soldierVecCopy(relativeTravel);
    soldierVecNormalize(travelDirection);
    const float extensionScale=(((((((radius))*((0.5f))))*((scale))))*((*g_extendRay)));
    const arithmetic::Vector extension={(((travelDirection.x))*(extensionScale)),
        (((travelDirection.y))*(extensionScale)),((extensionScale)*((travelDirection.z)))};
    const Vec3 halfExtension=arithmetic::stored(extension);
    const Vec3 extendedTravel(((float)((((relativeTravel.x))+(extension.x)))),
        ((float)((((relativeTravel.y))+(extension.y)))),((float)((((relativeTravel.z))+(extension.z)))));
#else
    const Vec3 travelDirection = normalizedLikeEngine(relativeTravel);
    const float extensionScale = radius * 0.5f * scale * *g_extendRay;
    Vec3 halfExtension;
    halfExtension.x = travelDirection.x * extensionScale;
    halfExtension.y = travelDirection.y * extensionScale;
    halfExtension.z = travelDirection.z * extensionScale;
#endif

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex)
    {
        Vec3 sample;
        sample.x = sampleBase.x;
#if DEDICATED && !defined(_MSC_VER)
        sample.y=arithmetic::sampleHeight(sampleBase.y,sampleIndex,sampleStep,baseVerticalOffset);
#else
        sample.y = sampleBase.y + static_cast<float>(sampleIndex) * sampleStep
                 + baseVerticalOffset;
#endif
        sample.z = sampleBase.z;

        if (*g_drawSoldier == 1)
        {
            Mat4 debugSphere = Mat4::getZero();
            debugSphere.m[0] = radius;
            debugSphere.m[5] = radius;
            debugSphere.m[10] = radius;
            debugSphere.m[15] = 1.0f;
            debugSphere.m[12] = sample.x;
            debugSphere.m[13] = sample.y;
            debugSphere.m[14] = sample.z;
            drawSoldierProbe(debugSphere);
        }

        Vec3 sweepStart;
#if DEDICATED && !defined(_MSC_VER)
        Vec3 sweep;
        arithmetic::sweep(sample,halfExtension,extendedTravel,sweepStart,sweep);
#else
        sweepStart.x = sample.x - halfExtension.x;
        sweepStart.y = sample.y - halfExtension.y;
        sweepStart.z = sample.z - halfExtension.z;
        Vec3 sweep;
        sweep.x = relativeTravel.x + halfExtension.x;
        sweep.y = relativeTravel.y + halfExtension.y;
        sweep.z = relativeTravel.z + halfExtension.z;
#endif

        otherMesh->getDistanceToSphere(2, false, otherToWorld, worldToOther,
                                       sweepStart, sweep, radius * scale,
                                       normals, positions, primaryDistances,
                                       secondaryDistances, &materials);         
    }

    float deepest = 0.0f;
    for (unsigned int contactIndex = 0;
         contactIndex < static_cast<unsigned int>(primaryDistances.size());
         ++contactIndex)
    {
        const float primaryDepth = primaryDistances[contactIndex];
#if DEDICATED && !defined(_MSC_VER)
         
        if ((((primaryDepth))>=((0))))
            continue;
        deepest=(((primaryDepth))>((deepest))) ? deepest : primaryDepth;
#else
        if (!(primaryDepth < 0.0f))
            continue;
        if (primaryDepth < deepest)
            deepest = primaryDepth;
#endif

        const Vec3& contactPosition = positions[contactIndex];
        Vec3 normal;
        float depth;
        if (useReturnedNormals)
        {
            normal = normals[contactIndex];
            depth = primaryDepth;
        }
        else
        {
            normal.x = -travelDirection.x;
            normal.y = -travelDirection.y;
            normal.z = -travelDirection.z;
            depth = secondaryDistances[contactIndex];
        }
        if (scale < 1.0f)
#if DEDICATED && !defined(_MSC_VER)
            depth=((float)((((((*g_soldierCollisionAdjustModifier))/((scale))))*((depth)))));
#else
            depth = *g_soldierCollisionAdjustModifier / scale * depth;
#endif

        Vec3 otherTangent;
        zero(otherTangent);
        Vec3 relativeSpeed;
        zero(relativeSpeed);
        int ownMaterial = 0;
        const int otherMaterial = materials[0];                               
        bool feetContact = false;

        if (scale >= 1.0f)
        {
            ownMaterial = soldierMesh->getMaterialForVertex(1, 0) & 0xFFFF;
            otherTangent = otherRootNode->getTangentSpeed(contactPosition);
            const Vec3& soldierTangent = soldierNode->getTangentSpeed(contactPosition);
#if DEDICATED && !defined(_MSC_VER)
            const __typeof__(arithmetic::difference(soldierTangent,otherTangent)) liveRelative = arithmetic::difference(soldierTangent,otherTangent);
            relativeSpeed=arithmetic::stored(liveRelative);
            const float relativeSpeedSq=arithmetic::squaredXYZ(liveRelative);
#else
            relativeSpeed.x = soldierTangent.x - otherTangent.x;
            relativeSpeed.y = soldierTangent.y - otherTangent.y;
            relativeSpeed.z = soldierTangent.z - otherTangent.z;
            const float relativeSpeedSq = relativeSpeed.z * relativeSpeed.z
                                        + relativeSpeed.y * relativeSpeed.y
                                        + relativeSpeed.x * relativeSpeed.x;
#endif

            Vec3 relativeToSoldier;
            relativeToSoldier.x = contactPosition.x - currentPosition.x;
            relativeToSoldier.y = contactPosition.y - currentPosition.y;
            relativeToSoldier.z = contactPosition.z - currentPosition.z;

#if DEDICATED && !defined(_MSC_VER)
            if ((((relativeSpeedSq)>((0))) || otherMaterial == 666) && *g_soldierTakeFallDamage)
#else
            if ((relativeSpeedSq > 0.0f || otherMaterial == 666) && *g_soldierTakeFallDamage)
#endif
            {
                if (!soldierObject->handleCollision(otherObject, relativeSpeed, normal,
                                                    relativeToSoldier, ownMaterial,
                                                    otherMaterial, 0, 0))
                    return deepest;

#if DEDICATED && !defined(_MSC_VER)
                 
                if (((arithmetic::squaredXYZ(arithmetic::load(relativeSpeed)))>((1))))
#else
                if (relativeSpeedSq > 1.0f)
#endif
                    hitByMovingObject(otherTangent);

                const Vec3& otherPosition = otherObject->getAbsolutePosition();
                Vec3 relativeToOther;
                relativeToOther.x = contactPosition.x - otherPosition.x;
                relativeToOther.y = contactPosition.y - otherPosition.y;
                relativeToOther.z = contactPosition.z - otherPosition.z;
                Vec3 oppositeSpeed;
                oppositeSpeed.x = -relativeSpeed.x;
                oppositeSpeed.y = -relativeSpeed.y;
                oppositeSpeed.z = -relativeSpeed.z;
                if (otherObject->handleCollision(soldierObject, oppositeSpeed, normal,
                                                 relativeToOther, otherMaterial,
                                                 ownMaterial, 0, 0) != true)
                    return deepest;
            }

#if DEDICATED && !defined(_MSC_VER)
            if ((((((((baseVerticalOffset))+((sampleBase.y))))+((*g_feetLevel))))>((contactPosition.y))))
#else
            if (sampleBase.y + baseVerticalOffset + *g_feetLevel > contactPosition.y)
#endif
            {
                feetContact = true;
                soldierNode->setCollidingMeshTangentSpeed(otherTangent);
            }
        }

        if (otherObject->getTemplate()->getClassID() == CID_GenericProjectileTemplate)
        {
            const Vec3& otherPosition = otherObject->getAbsolutePosition();
            Vec3 relativeToOther;
            relativeToOther.x = contactPosition.x - otherPosition.x;
            relativeToOther.y = contactPosition.y - otherPosition.y;
            relativeToOther.z = contactPosition.z - otherPosition.z;
            Vec3 oppositeSpeed;
            oppositeSpeed.x = -relativeSpeed.x;
            oppositeSpeed.y = -relativeSpeed.y;
            oppositeSpeed.z = -relativeSpeed.z;
            otherResponse->impulseOn(relativeToOther, oppositeSpeed, normal, -depth,
                                     ownMaterial, otherMaterial);
        }
        else
        {
            soldierResponse->internalImpulseOn(relativeSpeed, normal, depth,
                                               ownMaterial, otherMaterial, feetContact);
            if (feetContact && normal.y > m_feetContactNormal.y)
            {
                m_feetContactNormal = normal;
                m_byteFA = true;
            }
        }
    }

    return deepest;
}

 
 
void SoldierResponsePhysics::checkSoldierVsPoint(IObject* soldierObject,
                                                  IObject* projectileObject, float dt)
/* RECON: different 33:39701 */ {
    IPhysicsNode* const soldierNode =
        static_cast<IPhysicsNode*>(L::physicsNode(soldierObject));
    IPhysicsNode* const projectileNode =
        static_cast<IPhysicsNode*>(L::physicsNode(projectileObject));

    IPlayer* owner = 0;
    if (projectileObject)
    {
        void* const projectile = projectileObject->queryInterface(IID_IProjectileObject);
        if (projectile)
            owner = projectileOwner(projectile);
        if (owner
            && getRootParent(owner->getVehicle()) == getRootParent(soldierObject))
            return;
    }

    IArmorGLComp* const armor =
        static_cast<IArmorGLComp*>(L::armorComponent(soldierObject));
    if (!armor)
        std::abort();

    const Vec3& integrationVelocity = projectileNode->getLinearIntegrationVelocity();
    Vec3 sweep;
    sweep.x = dt * integrationVelocity.x;
    sweep.y = dt * integrationVelocity.y;
    sweep.z = dt * integrationVelocity.z;

    const Vec3& projectilePosition = projectileNode->getAbsolutePosition();
    Vec3 end = projectilePosition;
    Vec3 start;
    start.x = end.x - sweep.x;
    start.y = end.y - sweep.y;
    start.z = end.z - sweep.z;
    const Vec3& soldierPosition = soldierObject->getAbsolutePosition();

    Vec3 hitPosition;
    zero(hitPosition);
    Vec3 hitNormal;
    zero(hitNormal);
    if (checkRayEntersSphere(&hitPosition, &hitNormal,
                             start, end, soldierPosition, 2.0f))
        static_cast<Soldier*>(soldierObject)->bulletFlyBy(
            projectileObject, hitPosition, hitNormal);

    float fraction = 0.0f;
    int hitPart = 0;
    int hitBone = -1;
    float latency = 0.0f;
    if (LatencyCompensation::m_isEnabled && owner)
        latency = LatencyCompensation::getLatency(owner);

    int stateIndex = 0;
    const Mat4& collisionTransformation =
        soldierNode->getLatencyCompensatedTransformation(latency, &stateIndex);
    anim::Skeleton* const skeleton = static_cast<anim::Skeleton*>(
        static_cast<Soldier*>(soldierObject)->getCollisionSkeleton(stateIndex));
    if (!skeleton)
        return;

    ++collisionStatsData->unknown10;
    if (!skeleton->checkRayVsSkeleton(
            &hitPosition, &hitNormal, &hitPart, &hitBone, &fraction,
            start, end, collisionTransformation))
        return;

    armor->setLastHitBoneIndex(hitBone, true);
    Vec3 hitDirection;
    hitDirection.x = end.x - start.x;
    hitDirection.y = end.y - start.y;
    hitDirection.z = end.z - start.z;
    armor->setLastHitDirection(hitDirection, true);

    Vec3 relativeSpeed;
#if defined(_MSC_VER)
     
    const Vec3& soldierSpeed = soldierNode->getPositionalSpeed();
    const Vec3& projectileSpeed = projectileNode->getPositionalSpeed();
#else
    const Vec3& projectileSpeed = projectileNode->getPositionalSpeed();
    const Vec3& soldierSpeed = soldierNode->getPositionalSpeed();
#endif
    relativeSpeed.x = projectileSpeed.x - soldierSpeed.x;
    relativeSpeed.y = projectileSpeed.y - soldierSpeed.y;
    relativeSpeed.z = projectileSpeed.z - soldierSpeed.z;

    PointResponsePhysics* const projectileResponse =
        static_cast<PointResponsePhysics*>(L::responsePhysics(projectileObject));
    projectileResponse->doResponse(
        projectileObject, soldierObject, hitPosition, 0.0f, hitNormal,
        hitPart, 0, relativeSpeed, soldierNode);
}

 
 
 
 
static inline void soldierVecStore(Vec3& target, float x, float y, float z)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    float* const out = &target.x;
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

static inline void soldierVecSet(Vec3& target, const Vec3& source)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    const float* const in = &source.x;
    soldierVecStore(target, in[0], in[1], in[2]);
}

float SoldierResponsePhysics::internal_checkVsTerrain(float  , float scale)  // [CHOSEN, not recovered] place in file chosen for register state
/* RECON: unverified 33:26544 */ {
    if (!m_enabled)
        return 0.0f;
    if ((getCollisionGroups() & 1) != 0)
        return 0.0f;
    ++collisionStatsData->unknown1C;
    if (!m_object->hasCollisionLod(1))
        return 0.0f;

    ICollisionMesh* const mesh = static_cast<ICollisionMesh*>(L::collisionMesh(m_object));
    IPhysicsNode* const node   = static_cast<IPhysicsNode*>(L::physicsNode(m_object));

    {
        Mat4 debugTransformations[5];  // [CHOSEN, not recovered] unused buffer, listing proves 320 bytes
    }

    bool intersecting = false;
    Vec3 unusedVector;  // [CHOSEN, not recovered] zeroed but unused, name guessed
    Vec3 world;
    Vec3 normal;
    Vec3 point;

    const float* const position = &m_object->getAbsolutePosition().x;
    float aboveWater;
    float lowestY = 3.4028235e38f;  // [CHOSEN, not recovered] constant value not confirmed
    float deepest = 0.0f;
    const float* const m = m_object->getAbsoluteTransformation().m;

    Vec3 adjustMean;
    int contactCount = 0;
    int vertexCount = 5;

    for (int i = 0; i < vertexCount; ++i)
    {
        Vec3 rotated;
        {
            const float* const v =
                static_cast<const float*>(mesh->getVertexVector(1)) + i * 3;
            const Vec3 scaled(scale * v[0], scale * v[1], scale * v[2]);
            rotated.set(m[0] * scaled.x + m[4] * scaled.y + m[8] * scaled.z,
                        m[1] * scaled.x + m[5] * scaled.y + m[9] * scaled.z,
                        m[2] * scaled.x + m[6] * scaled.y + m[10] * scaled.z);
        }
        world.set(rotated.x + position[0], rotated.y + position[1], rotated.z + position[2]);

        Vec3 relative;
        Vec3 speed;
        unsigned char surfaceMaterial;
        const TerrainContactHeight surface =
            static_cast<IHeightmapCluster*>(heightmapCluster)
                ->getHeightAndNormalInWorldCoords(world.x, world.z, normal, surfaceMaterial);
        float depth = world.y - surface;
        if (depth <= 0.0f)
        {
            deepest = depth > deepest ? deepest : depth;
            if (scale < 1.0f)
                depth = *g_soldierCollisionAdjustModifier / scale * depth;

            point.set(world.x, surface, world.z);
            intersecting = true;

            {
                Vec3 difference;
                const Vec3 right(position[0], position[1], position[2]);
                const Vec3 left(point.x, point.y, point.z);
                difference.set(left.x - right.x, left.y - right.y, left.z - right.z);
                soldierVecSet(relative, difference);
            }
            soldierVecSet(speed, node->getTangentSpeed(point));

            const int meshMaterial =
                static_cast<unsigned short>(mesh->getMaterialForVertex(1, i));
            if (speed.x * speed.x + speed.y * speed.y + speed.z * speed.z > 0.1f  // [CHOSEN, not recovered] constant value not confirmed
                && *g_soldierTakeFallDamage)
                m_object->handleCollision(0, speed, normal, relative, meshMaterial,
                                          surfaceMaterial, 0, 0);

            const float impulseDepth = depth * normal.y;
            internalImpulseOn(speed, normal, impulseDepth, meshMaterial, surfaceMaterial, i == 0);

            if (i == 0)
            {
                Vec3& feetContactNormal = m_feetContactNormal;
                if (normal.y > m_feetContactNormal.y)
                {
                    soldierVecSet(feetContactNormal, normal);
                    m_byteFA = true;
                }
            }

            addAdjustVector(&adjustMean, &point, contactCount);
            ++contactCount;
        }
        if (lowestY > world.y)
            lowestY = world.y;
    }

    if (scale < 1.0f)
        return deepest;

    const float water = static_cast<IHeightmapCluster*>(heightmapCluster)
        ->getWaterLevelInWorldCoords(position[0], position[2]);
    aboveWater = lowestY - water;
    if (aboveWater < 0.0f)
    {
        if (node->getUnderWater() <= 0.0f)
        {
            m_object->handleCollision(0, node->getPositionalSpeed(), Vec3(0.0f, 1.0f, 0.0f),
                                      Vec3(0.0f, water - position[1], 0.0f),
                                      static_cast<unsigned short>(mesh->getMaterialForVertex(1, 0)),
                                      1, 0, 0);
        }
        node->setUnderWater(-aboveWater);

        if (aboveWater < -0.30000001f)  // [CHOSEN, not recovered] constant value not confirmed
        {
            float factor;
            if (aboveWater > -1.0f)
            {
                const float squared = aboveWater * aboveWater;
                const float limited = squared < 1.0f ? squared : 1.0f;
                factor = -limited;
            }
            else
            {
                factor = aboveWater;
            }
            const float gravity =
                static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity() * factor;
            const float lift = node->getGravityModifier() * gravity;
            const Vec3 acceleration(0.0f, lift, 0.0f);
            node->addAccelerationAtRelativePosition(Vec3::getZero(), acceleration);
        }

        static_cast<IHeightmapCluster*>(heightmapCluster)
            ->getHeightInWorldCoords(position[0], position[2]);

        if (-aboveWater >= *g_startFloat)
            m_isFloating = true;
        else if (-aboveWater < *g_stopFloat)
            m_isFloating = false;

        if (m_isFloating == true)
        {
            soldierVecStore(m_feetContactNormal, 0.0f, 1.0f, 0.0f);
            m_averageFriction = 1.0f;
            soldierVecSet(m_positionalAdjusts3, node->getTangentSpeed(point));
        }
    }
    else
    {
        node->setUnderWater(0.0f);
        m_isFloating = false;
    }

    m_isIntersectingTerrain = intersecting;
    soldierVecSet(m_intersectingTerrainPoint, adjustMean);
    return deepest;
}

static void applyAccumulatedImpulse(IPhysicsNode* node, const Vec3& at, const Vec3& speedAdjust,
                                    float elasticity)
/* RECON: unverified */ {
#if DEDICATED && !defined(_MSC_VER)
    if (!((drag_arithmetic::squared(soldier_contact_arithmetic::load(speedAdjust)))>((0))))
        return;
    const Vec3 impulse=soldier_resolution_arithmetic::accumulatedImpulse(speedAdjust,elasticity,*g_impulseMod);
#else
    if (!(speedAdjust.y * speedAdjust.y + speedAdjust.x * speedAdjust.x
          + speedAdjust.z * speedAdjust.z > 0.0f))
        return;

    const float bounce = elasticity + 1.0f;
    Vec3 scaled;
    scaled.x = speedAdjust.x * bounce;
    scaled.y = speedAdjust.y * bounce;
    scaled.z = speedAdjust.z * bounce;
    Vec3 impulse;
    impulse.x = scaled.x * *g_impulseMod;
    impulse.y = scaled.y * *g_impulseMod;
    impulse.z = scaled.z * *g_impulseMod;
#endif
    node->addRelativeImpulse(at, impulse);                                 
}

 
 
 
 
static inline Vec3 soldierVecNegate(const Vec3& v)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    return Vec3(-v.x, -v.y, -v.z);
}

static inline void soldierVecMultiply(Vec3& v, float scale)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    v.x *= scale;
    v.y *= scale;
    v.z *= scale;
}

static inline void soldierVecProject(Vec3& v, const Vec3& normal)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    const float* const n = &normal.x;  // [CHOSEN, not recovered] float pointer read chosen for load order
    float x = n[0];  // [CHOSEN, not recovered] local reused for product by trial
    const float lengthSq = x * x + n[1] * n[1] + n[2] * n[2];
    if (fabsf(lengthSq) <= FLT_EPSILON)
    {
        v.set(0.0f, 0.0f, 0.0f);
    }
    else
    {
        Vec3 scaled(normal);  // [CHOSEN, not recovered] copy then scale chosen by trial
        x *= v.x;  // [CHOSEN, not recovered] local reused for product by trial
        const float dot = x + v.y * n[1] + v.z * n[2];
        soldierVecMultiply(scaled, dot / lengthSq);  // [CHOSEN, not recovered] call to invented helper
        soldierVecAssign(v, scaled);  // [CHOSEN, not recovered] call to invented helper
    }
}

static inline Vec3 soldierVecMinus(const Vec3& left, const Vec3& right)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    const float* const a = &left.x;  // [CHOSEN, not recovered] float pointer read chosen for load order
    const float* const b = &right.x;  // [CHOSEN, not recovered] float pointer read chosen for load order
    return Vec3(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
}

static inline int soldierVecLimit(Vec3& v, float maxLength)  // [CHOSEN, not recovered] invented helper and name
/* RECON: unverified */ {
    const float lengthSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (lengthSq > maxLength * maxLength && lengthSq > 0.0000010000001f)  // [CHOSEN, not recovered] threshold constant not proven by listing
    {
        const float length = sqrtf(lengthSq);
        soldierVecMultiply(v, fabsf(maxLength) / length);  // [CHOSEN, not recovered] call to invented helper
        return 1;
    }
    return 0;
}

void SoldierResponsePhysics::addFriction(IPhysicsNode* node)  // [CHOSEN, not recovered] place in file chosen for register state
{
    if (!m_enabled)
        return;

    if (!((m_byteFA && getPermanentGrip()) || m_isFloating))
    {
        m_frictionFlags = 1;
        return;
    }

    Vec3 tangential;
    Vec3 demand;
    Vec3 work;
    Vec3 speed;
    const Vec3& normal = m_feetContactNormal;  // [CHOSEN, not recovered] named reference chosen for early address

    const float n = (&m_feetContactNormal.x)[1];  // [CHOSEN, not recovered] float pointer read chosen for load order
    const float n5 = n * (n * n * (n * n));
    const float staticCap = m_averageFriction * 7.1999998f * 9.8199997f * n5 / 30.0f;  // [CHOSEN, not recovered] friction constants not proven by listing
    const float kineticCap = m_averageFriction * 4.8000002f * 9.8199997f * n5 / 30.0f;  // [CHOSEN, not recovered] friction constants not proven by listing

    soldierVecAssign(speed, soldierVecMinus(m_positionalAdjusts3, m_surfacePositionalSpeed));  // [CHOSEN, not recovered] calls to invented helpers
    speed.y += static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity() / 30.0f;

    soldierVecAssign(work, speed);  // [CHOSEN, not recovered] call to invented helper
    soldierVecProject(speed, normal);  // [CHOSEN, not recovered] call to invented helper
    soldierVecAssign(tangential, soldierVecMinus(work, speed));  // [CHOSEN, not recovered] calls to invented helpers

    if (m_averageResistance > 0.0f)
        node->addAccelerationAtRelativePosition(
            Vec3::getZero(), soldierVecNegate(tangential).scaledBy(m_averageResistance));  // [CHOSEN, not recovered] call to invented helper

    if (m_frictionFlags & 0x40)
    {
        soldierVecAssign(demand, soldierVecNegate(tangential));  // [CHOSEN, not recovered] calls to invented helpers
        const bool clipped = soldierVecLimit(demand, staticCap) != 0;  // [CHOSEN, not recovered] named result, call to invented helper
        if (clipped == true)  // [CHOSEN, not recovered] comparison form chosen for branch layout
        {
            m_frictionFlags &= ~0x40;
            soldierVecAssign(work, demand);  // [CHOSEN, not recovered] call to invented helper
            soldierVecLimit(work, kineticCap);  // [CHOSEN, not recovered] call to invented helper
            soldierVecAssign(demand, work);  // [CHOSEN, not recovered] call to invented helper
        }
    }
    else
    {
        soldierVecAssign(demand, soldierVecNegate(tangential));  // [CHOSEN, not recovered] calls to invented helpers
        if (!soldierVecLimit(demand, kineticCap))  // [CHOSEN, not recovered] call to invented helper
            m_frictionFlags |= 0x40;
    }

    soldierVecMultiply(demand, 30.0f);  // [CHOSEN, not recovered] call to invented helper

    soldierVecSet(work, node->getAbsolutePosition());  // [CHOSEN, not recovered] call to invented helper
    node->addFrictionAtAbsolutePosition(work, demand);

    soldierVecStore(m_surfacePositionalSpeed, 0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] call to invented helper
    m_contactCount = 0;
    soldierVecStore(m_positionalAdjusts3, 0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] call to invented helper
}

void SoldierResponsePhysics::internalImpulseOn(const Vec3& speed, const Vec3& normal, float depth,  // [CHOSEN, not recovered] place in file chosen for register state
                                               int ownMaterial, int otherMaterial, bool  )
{
    if (!m_enabled)
        return;

    MaterialManager* const materials = static_cast<MaterialManager*>(materialManager); // [CHOSEN, not recovered] form chosen, listing does not prove

#if DEDICATED && !defined(_MSC_VER)
    Vec3 unusedVector;  // [CHOSEN, not recovered] zeroed but unused, name guessed
    Vec3 speedAdjust;  // [CHOSEN, not recovered] default construction before assignment chosen
    Vec3 positionalAdjust;  // [CHOSEN, not recovered] local name and separate declaration chosen
    const float* const s = &speed.x;  // [CHOSEN, not recovered] float pointer read chosen for load order
    soldierVecAssign(speedAdjust, Vec3(-s[0], -s[1], -s[2]));  // [CHOSEN, not recovered] call to invented helper
    const float* const n = &normal.x;  // [CHOSEN, not recovered] float pointer read chosen for load order
    const float x = n[0];  // [CHOSEN, not recovered] named component chosen for register copies
    const float y = n[1];  // [CHOSEN, not recovered] named component chosen for register copies
    const float z = n[2];  // [CHOSEN, not recovered] named component chosen for register copies
    const float lengthSq = x * x + y * y + z * z;  // [CHOSEN, not recovered] local name and sum form
    if (fabsf(lengthSq) <= FLT_EPSILON)  // [CHOSEN, not recovered] epsilon name and value not confirmed
    {
        speedAdjust.set(0.0f, 0.0f, 0.0f);  // [CHOSEN, not recovered] existing member chosen for zero
    }
    else
    {
        const float k = (speedAdjust.x * x + speedAdjust.y * y + speedAdjust.z * z) / lengthSq;  // [CHOSEN, not recovered] local name and sum form
        soldierVecAssign(speedAdjust, Vec3(x * k, y * k, z * k));  // [CHOSEN, not recovered] call to invented helper, scaling form
    }
    soldierVecAssign(positionalAdjust, normal.scaledBy(-depth));  // [CHOSEN, not recovered] call to invented helper, scaling form
#else
    const float negX = -speed.x;
    const float negY = -speed.y;
    const float negZ = -speed.z;

    Vec3 speedAdjust;
    const float nn = normal.y * normal.y + normal.x * normal.x + normal.z * normal.z;
    if (fabsf(nn) > FLT_EPSILON)
    {
        const float k = (negY * normal.y + negX * normal.x + negZ * normal.z) / nn;
        speedAdjust.x = normal.x * k;
        speedAdjust.y = normal.y * k;
        speedAdjust.z = k * normal.z;
    }
    else
    {
        speedAdjust.x = speedAdjust.y = speedAdjust.z = 0.0f;
    }

    Vec3 positionalAdjust;
    positionalAdjust.x = normal.x * -depth;
    positionalAdjust.y = normal.y * -depth;
    positionalAdjust.z = normal.z * -depth;
#endif

    Vec3& positionalAdjusts = m_positionalAdjusts1;  // [CHOSEN, not recovered] named reference chosen for address register
    setAdjustVector(&positionalAdjusts, &positionalAdjust);  // [CHOSEN, not recovered] named reference chosen for address register
    setAdjustVector(&m_positionalAdjusts2, &speedAdjust);
    addAdjustVector(&m_positionalAdjusts3, &speed, m_contactCount);
#if DEDICATED && !defined(_MSC_VER)
    const unsigned int nextCount=static_cast<unsigned int>(m_contactCount)+1u; // [CHOSEN, not recovered] form chosen, listing does not prove
    std::memcpy(&m_contactCount,&nextCount,sizeof(nextCount)); // [CHOSEN, not recovered] form chosen, listing does not prove
#else
    ++m_contactCount;
#endif

#if DEDICATED && !defined(_MSC_VER)

    const unsigned char grip=getPermanentGrip(); // [CHOSEN, not recovered] form chosen, listing does not prove
    m_frictionFlags=static_cast<unsigned char>(grip|(m_frictionFlags&0x40)); // [CHOSEN, not recovered] form chosen, listing does not prove
#else
    m_frictionFlags = static_cast<unsigned char>(getPermanentGrip() | (m_frictionFlags & 0x40));
#endif

    if (ownMaterial)
    {
        if (otherMaterial == 7001)
        {
            m_averageFriction = 0.0f;
        }
        else
        {
#if DEDICATED && !defined(_MSC_VER)
            m_averageFriction =
                (static_cast<MaterialManager*>(materialManager)->getFrictionForMaterial(ownMaterial)  // [CHOSEN, not recovered] single expression for mean
                 + static_cast<MaterialManager*>(materialManager)->getFrictionForMaterial(otherMaterial)) * 0.5f;  // [CHOSEN, not recovered] single expression for mean
#else
            const float f0 =
                materials->getFrictionForMaterial(static_cast<unsigned int>(ownMaterial));
            m_averageFriction =
                (materials->getFrictionForMaterial(static_cast<unsigned int>(otherMaterial)) + f0) * 0.5f;
#endif
        }
#if DEDICATED && !defined(_MSC_VER)
        m_averageElasticity =
            (static_cast<MaterialManager*>(materialManager)->getElasticityForMaterial(ownMaterial)  // [CHOSEN, not recovered] single expression for mean
             + static_cast<MaterialManager*>(materialManager)->getElasticityForMaterial(otherMaterial)) * 0.5f;  // [CHOSEN, not recovered] single expression for mean
        m_averageResistance =
            (static_cast<MaterialManager*>(materialManager)->getResistanceForMaterial(ownMaterial)  // [CHOSEN, not recovered] single expression for mean
             + static_cast<MaterialManager*>(materialManager)->getResistanceForMaterial(otherMaterial)) * 0.5f;  // [CHOSEN, not recovered] single expression for mean
#else
        const float e0 =
            materials->getElasticityForMaterial(static_cast<unsigned int>(ownMaterial));
        m_averageElasticity =
            (materials->getElasticityForMaterial(static_cast<unsigned int>(otherMaterial)) + e0) * 0.5f;
        const float r0 =
            materials->getResistanceForMaterial(static_cast<unsigned int>(ownMaterial));
        m_averageResistance =
            (materials->getResistanceForMaterial(static_cast<unsigned int>(otherMaterial)) + r0) * 0.5f;
#endif
    }
}

void SoldierResponsePhysics::solveImpulse(IPhysicsNode* node)
/* RECON: different 33:40603 */ {
    if (!m_enabled)
        return;

    static int impulse_recursiveCallCount = 0;
    ++impulse_recursiveCallCount;

    const Mat4& prevTransformation = node->getPrevTransformation();        

    Vec3& positionalAdjusts = m_positionalAdjusts1;
    Vec3& speedAdjusts = m_positionalAdjusts2;
    Vec3 newPosition(m_positionalAdjusts1.x, m_positionalAdjusts1.y, m_positionalAdjusts1.z);
    Vec3 speedAdjust(m_positionalAdjusts2.x, m_positionalAdjusts2.y, m_positionalAdjusts2.z);
    const float elasticity = m_averageElasticity;

    const Vec3& position = node->getAbsolutePosition();                    
    newPosition.x += position.x;
    newPosition.y += position.y;
    newPosition.z += position.z;
    node->setAbsolutePosition(newPosition);                                
    speedAdjusts.set(0.0f, 0.0f, 0.0f);
    positionalAdjusts.set(0.0f, 0.0f, 0.0f);

    IObject* const object = getObject();                                   
    io::INetworkable* const networkable = object->getNetworkable();        
     
     
    const bool remoteGhost =
        networkable && networkable->m_ghostActive && !networkable->m_isInNetwork;

    if (remoteGhost || *g_soldierCollisionTestCount <= 0 || impulse_recursiveCallCount != 1)
    {
        if (*g_soldierCollisionTestCount == 0)
        {
            if (speedAdjust.x * speedAdjust.x + speedAdjust.y * speedAdjust.y
                + speedAdjust.z * speedAdjust.z > 0.0f)
            {
                const float bounce = elasticity + 1.0f;
                Vec3 scaled(speedAdjust.x * bounce,
                            speedAdjust.y * bounce,
                            speedAdjust.z * bounce);
                Vec3 impulse(scaled.x * *g_impulseMod,
                             scaled.y * *g_impulseMod,
                             scaled.z * *g_impulseMod);
                node->addRelativeImpulse(newPosition, impulse);
            }
        }
        --impulse_recursiveCallCount;
        return;
    }

     
    int restoreContactCount = m_contactCount;
    Vec3 restoreAverageSpeed(m_positionalAdjusts3.x,
                            m_positionalAdjusts3.y,
                            m_positionalAdjusts3.z);

    std::vector<IObject*>& objects = objectManager->getObjectTempVector();      
    ObjectIgnoreInterfacePredicator predicator(0x1000100u, IID_IProjectileObject);
    objects.resize(0);

    static_cast<Soldier*>(m_object)->getSoldierRadius();                   
    const float radius = m_object->getPhysicBoundingRadius();              
    objectManager->getObjectsFromGrid(node->getAbsolutePosition(), radius,
                                      objects, &predicator);               

    float deepest = 0.0f;
    const unsigned int groups = getCollisionGroups();                      
    int round = 0;
    bool hitByMoving = false;
    IObject* crusher = 0;
    Vec3 crusherSpeed;
    crusherSpeed.set(0.0f, 0.0f, 0.0f);

    while (round < *g_soldierCollisionTestCount)
    {
        m_contactCount = 0;
        m_positionalAdjusts3.set(0.0f, 0.0f, 0.0f);
        const bool earlyRound = round < *g_soldierCollisionTestCountBackOff;

        for (std::vector<IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
        {
            IObject* const other = *it;
            if (other->getTemplate()->getClassID() == CID_ZiplineTemplate)       
                continue;
            if (other->getTemplate()->getClassID() == CID_ZiplineRopeTemplate)
                continue;
            IResponsePhysics* response =
                static_cast<IResponsePhysics*>(L::responsePhysics(other));       
            if (!response)
                continue;
            IPhysicsNode* const otherNode =
                static_cast<IPhysicsNode*>(L::physicsNode(other));               
            do
            {
                IObject* const responseObject = response->getObject();           
                if (responseObject->hasCollisionLod(2))                          
                {
                    const unsigned int cid = response->getClassID();             
                    if (response != this
                        && cid != CID_PointResponsePhysics
                        && cid != CID_RotationalPointResponsePhysics
                        && (response->getCollisionGroups() & 0x10) == 0)         
                    {
                         
                        if (otherNode->getMass() > 100.0f                        
                            && !otherNode->getIsSleeping())                      
                        {
                            crusherSpeed = otherNode->getPositionalSpeed();      
                            const Vec3& myPosition = getObject()->getAbsolutePosition();    
                            const Vec3& tangent = otherNode->getTangentSpeed(myPosition);   
                            const Vec3& mySpeed = node->getPositionalSpeed();    
                            Vec3 closing;
                            closing.x = tangent.x - mySpeed.x;
                            closing.y = tangent.y - mySpeed.y;
                            closing.z = tangent.z - mySpeed.z;
                            hitByMoving = true;
                            if (closing.z * closing.z
                                + (closing.x * closing.x + closing.y * closing.y)
                                    > *g_crushMinPosSpeedSq)
                                crusher = otherNode->getObject();                
                        }

                        if (cid == CID_SoldierResponsePhysics)
                        {
                             
                            checkSoldierVsSoldier(getObject(), responseObject,
                                                  k30HzTick, *g_soldierCollisionTestRadiusModifier);
                        }
                        else if ((response->getCollisionGroups() & groups) == 0)
                        {
                            const float d = checkSoldierVsMesh(object, responseObject, k30HzTick,
                                                               *g_soldierCollisionTestRadiusModifier, earlyRound);
                            if (deepest > d)
                                deepest = d;
                        }
                    }
                }
                response = response->getNextToCheck();                           
            } while (response);
        }

        const float terrain = internal_checkVsTerrain(k30HzTick, *g_soldierCollisionTestRadiusModifier);
        if (!earlyRound && deepest > terrain)
            deepest = terrain;

        if (!m_contactCount)
            break;
        solveImpulse(node);                                                
        ++round;
    }

    bool damaged = false;
    if (round >= *g_soldierCollisionTestCount)
    {
         
        node->reset(false);                                                
        m_byteFA = true;
        m_feetContactNormal.x = 0.0f;
        m_feetContactNormal.y = 1.0f;
        m_feetContactNormal.z = 0.0f;
        restoreContactCount = 1;
        restoreAverageSpeed.set(0.0f, 0.0f, 0.0f);
        node->setAbsolutePosition(
            *reinterpret_cast<const Vec3*>(&prevTransformation.m[12]));    

        if (hitByMoving && crusher && -*g_crushDepth >= deepest)
        {
            hitByMovingObject(crusherSpeed);
            if (gameLogic)
            {
                Vec3 up;
                up.x = 0.0f;
                up.y = 1.0f;
                up.z = 0.0f;
                Vec3 at = m_object->getAbsolutePosition();
                gameLogic->giveDamage(m_object, 1000.0f, 0, 0, crusher, -1, 0, 0, at, up, 78,
                                      false, true, true);                  
            }
            damaged = true;
        }
    }
    else
    {
        if (speedAdjust.x * speedAdjust.x + speedAdjust.y * speedAdjust.y
            + speedAdjust.z * speedAdjust.z > 0.0f)
        {
            const float bounce = elasticity + 1.0f;
            Vec3 scaled(speedAdjust.x * bounce,
                        speedAdjust.y * bounce,
                        speedAdjust.z * bounce);
            Vec3 impulse(scaled.x * *g_impulseMod,
                         scaled.y * *g_impulseMod,
                         scaled.z * *g_impulseMod);
            node->addRelativeImpulse(newPosition, impulse);
        }
    }

    if (!damaged)
        checkIfCrushedByVehicle();

    m_contactCount = restoreContactCount;
    m_positionalAdjusts3 = restoreAverageSpeed;
    --impulse_recursiveCallCount;
}

 
 
 
void SoldierResponsePhysics::checkIfCrushedByVehicle()
/* RECON: different 33:50679 */ {
    std::vector<IObject*> objects(objectManager->getObjectTempVector());    
    ObjectIgnoreInterfacePredicator predicator(0x1000108u, IID_IProjectileObject);

    const Mat4& transformation = getObject()->getAbsoluteTransformation();   
    Soldier* const soldier = static_cast<Soldier*>(m_object);
    const float soldierRadius = soldier->getSoldierRadius();                
    const float radius = m_object->getPhysicBoundingRadius();               
    objectManager->getObjectsFromGrid(*reinterpret_cast<const Vec3*>(&transformation.m[12]),
                                      radius, objects, &predicator);        

    const Vec3& probeVelocity = Vec3::getZero();
    IPhysicsNode* const node = static_cast<IPhysicsNode*>(L::physicsNode(m_object));

#if DEDICATED && !defined(_MSC_VER)
     
    std::vector<Vec3> outNormals;
    std::vector<Vec3> outPositions;
    std::vector<float> outDistancesA;
    std::vector<float> outDistancesB;
#endif

    for (std::vector<IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        IObject* const other = *it;
        IResponsePhysics* response =
            static_cast<IResponsePhysics*>(L::responsePhysics(other));       
        if (!response)
            continue;
        do
        {
            IObject* const responseObject = response->getObject();           
            const unsigned int cid = response->getClassID();                 
            if (responseObject->hasCollisionLod(2)                           
                && response != this
                && cid != CID_PointResponsePhysics
                && cid != CID_RotationalPointResponsePhysics
                && (response->getCollisionGroups() & 0x10) == 0)             
            {
                IPhysicsNode* const otherNode =
                    static_cast<IPhysicsNode*>(L::physicsNode(other));
#if DEDICATED && !defined(_MSC_VER)
                 
                const bool tooLight=(((100))>((otherNode->getMass())));
#else
                const bool tooLight=!(otherNode->getMass() >= 100.0f);
#endif
                if (tooLight || otherNode->getIsSleeping()) {
                    response=response->getNextToCheck();
                    continue;
                }
                const Mat4& objectToWorld = responseObject->getAbsoluteTransformation();      
                const Mat4& worldToObject = responseObject->getInvAbsoluteTransformation();   
                float step = 0.0f;
                int count = 0;
                getSoldierHeight(&count, &step);                             
                soldier->getPose();                                          
                const float base = soldierRadius - *g_soldierPivotHeight;  // [CHOSEN, not recovered] retained offset local with renamed pivot

                for (int i = 0; i < count; ++i)
                {
                    Vec3 probe;
                    probe.x = transformation.m[12];
#if DEDICATED && !defined(_MSC_VER)
                    probe.y=soldier_contact_arithmetic::sampleHeight(transformation.m[13],i,step,base);
#else
                    probe.y = transformation.m[13] + static_cast<float>(i) * step + base;
#endif
                    probe.z = transformation.m[14];

#if !DEDICATED || defined(_MSC_VER)
                    std::vector<Vec3> outNormals;
                    std::vector<Vec3> outPositions;
                    std::vector<float> outDistancesA;
                    std::vector<float> outDistancesB;
#endif
                     
                     
                    ICollisionMesh* const mesh =
                        static_cast<ICollisionMesh*>(L::collisionMesh(responseObject));  
                    if (!mesh->getDistanceToSphere(2, false, objectToWorld, worldToObject, probe,
                                                   probeVelocity, soldierRadius * 0.5f,
                                                   outNormals, outPositions,
                                                   outDistancesA, outDistancesB, 0))    
                        continue;

                    const Vec3& tangent = otherNode->getTangentSpeed(probe);           
                    const Vec3& mySpeed = node->getPositionalSpeed();                  
                    Vec3 closing;
                    closing.x = tangent.x - mySpeed.x;
                    closing.y = tangent.y - mySpeed.y;
                    closing.z = tangent.z - mySpeed.z;

                    const Vec3& vehicleSpeed = otherNode->getPositionalSpeed();        
#if DEDICATED && !defined(_MSC_VER)
                    if (!((soldier_contact_arithmetic::squaredXYZ(
                            soldier_contact_arithmetic::load(vehicleSpeed)))>((*g_crushMinVehicleSpeedSq))))
                        continue;
                    if (!((soldier_contact_arithmetic::squaredXYZ(
                            soldier_contact_arithmetic::load(closing)))>((*g_crushMinPosSpeedSq))))
                        continue;
#else
                    if (!(vehicleSpeed.x * vehicleSpeed.x + vehicleSpeed.y * vehicleSpeed.y
                              + vehicleSpeed.z * vehicleSpeed.z > *g_crushMinVehicleSpeedSq))
                        continue;
                    if (!(closing.x * closing.x + closing.y * closing.y
                              + closing.z * closing.z > *g_crushMinPosSpeedSq))
                        continue;
#endif

                    IObject* const crusher = otherNode->getObject();                   
                    if (gameLogic)
                    {
                        Vec3 up;
                        up.x = 0.0f;
                        up.y = 1.0f;
                        up.z = 0.0f;
                        Vec3 at = m_object->getAbsolutePosition();                     
                        gameLogic->giveDamage(m_object, 1000.0f, 0, 0, crusher, -1, 0, 0, at, up,
                                              78, false, true, true);                  
                    }
                    return;
                }
            }
            response = response->getNextToCheck();                           
        } while (response);
    }
}

 
 
 
}
}
}
