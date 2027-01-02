/* RECON: partial 33:1584 */ #line 1 "Game/Objects/Game/SoldierAnimation.cpp"
 
 

#include "Soldier.h"
#include "SoldierTemplate.h"
#include "../../../Physics/SoldierArithmetic.h"
#include "../../../Physics/SoldierAnimationArithmetic.h"

#include <cmath>             
#include <cfloat>            
#include <cstdio>            
#include "../../../Physics/SoldierPoseArithmetic.h"
#include "../../../Physics/SoldierContactArithmetic.h"
#include <cstdlib>           
#include <vector>            

#include "../../../Core/Ids.h"
#include "../../../Core/System.h"                               
#include "../../../Core/IBase.h"
#include "../../../Core/ClassManager.h"
#include "../../../Math/Mat4.h"
#include "../../../Math/Vec3.h"
#include "../../../Animation/BoneAnimation/AnimationSystem.h"   
#include "../../../Animation/BoneAnimation/CameraSpring.h"
#include "../../../Animation/BoneAnimation/Skeleton.h"
#include "../../../Physics/PointPhysicsNode.h"
#include "../../../Physics/SoldierPhysicsNode.h"
#include "../../../Physics/SoldierResponse.h"
#include "../../../Physics/HeightmapCluster.h"                  
#include "../../../Physics/PhysicsUtil.h"                       
#include "../../../Physics/IResponsePhysics.h"                  
#include "../../../Animation/BoneAnimation/RagDoll.h"           
#include "../../../Animation/BoneAnimation/RagDollTemplate.h"   
#include "../IItemObject.h"                                     
#include "../GameLogicComp/IArmorGLComp.h"                      
#include "../../IGameLogic.h"                                   
#include "../../../Scene/Object/ObjectManager.h"                
#include "../../../Scene/Object/ObjectPredicator.h"             
#include "../../../Sound/SoldierSound.h"                        
#include "../../Utility/Vars.h"                                 
#include "../IAnimatedBundle.h"
#include "../ICameraObject.h"
#include "../IWeaponObject.h"
#include "../IPlayer.h"
#include "../IObjectTemplate.h"
#include "../ObjectLayoutAccess.h"
#include "../GeometryPartAccess.h"
#include "../CompTemplateInterfaces.h"                          
#include "../GameLogicComp/ArmorGLComp.h"
#include "../RotationalBundleTemplate.h"
#include "RotationalBundle.h"                                   
#include "Kit.h"                                                
#include "../../../Platform/MsvcRand.h"   

namespace dice {
namespace hfe {
extern ClassManager* classManager;
namespace world {

 
void getRagDollBoneIndex(int bone, int& primary, int& secondary)
{
    primary = 6;
    secondary = -1;
    if (bone == -1)
        return;
    switch (bone)
    {
    case 47: primary = 47; break;
    case 1: primary = 1; break;
    case 2: case 3: primary = 2; break;
    case 6: primary = 6; break;
    case 7: case 8: primary = 7; break;
    case 11: case 12: primary = 15; secondary = 31; break;
    case 15: primary = 15; break;
    case 17: primary = 16; break;
    case 31: primary = 31; break;
    case 33: primary = 32; break;
    }
}

extern IBase* heightmapCluster;                   

namespace {

typedef object_detail::LayoutAccess L;      

 
 
 
 
void geometryHandleMessage(void* geometry, TemplateMessage message, void* payload)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    typedef void (__thiscall *Method)(void*, TemplateMessage, void*);
    const unsigned int slot = 0x60 / 4;
    void** const vtable = *reinterpret_cast<void***>(geometry);
    reinterpret_cast<Method>(vtable[slot])(geometry, message, payload);
#else
     
     
    geometry_part::setExcludedPart(geometry, static_cast<int>(message),
                                   (reinterpret_cast<uintptr_t>(payload) & 0xFFu) != 0);
#endif
}

 
 
 
#if defined(_MSC_VER)
#define BF2_SOLDIER_GEOM_CALL __thiscall
const unsigned int kGeometrySetFovSlot            = 0x10;
const unsigned int kGeometrySetGeomIndexSlot      = 0x6C;
const unsigned int kGeometrySetBoneTransformsSlot = 0x54;
const unsigned int kGeometryGatherUsedBonesSlot   = 0x58;
#endif
#if defined(_MSC_VER)

template<class F> F geometrySlot(void* geometry, unsigned int offset)
/* RECON: unverified */ {
    return reinterpret_cast<F>((*static_cast<void***>(geometry))[offset / 4]);
}

void geometrySetFov(void* geometry, float fov)
/* RECON: unverified */ {
    typedef void (BF2_SOLDIER_GEOM_CALL* F)(void*, float);
    geometrySlot<F>(geometry, kGeometrySetFovSlot)(geometry, fov);
}

void geometrySetGeomIndex(void* geometry, int geom)
/* RECON: unverified */ {
    typedef void (BF2_SOLDIER_GEOM_CALL* F)(void*, int);
    geometrySlot<F>(geometry, kGeometrySetGeomIndexSlot)(geometry, geom);
}

void geometrySetBoneTransforms(void* geometry, const Mat4* transforms, unsigned int boneCount)
/* RECON: unverified */ {
    typedef void (BF2_SOLDIER_GEOM_CALL* F)(void*, const Mat4*, unsigned int);
    geometrySlot<F>(geometry, kGeometrySetBoneTransformsSlot)(geometry, transforms, boneCount);
}

 
 
void geometryGatherUsedBones(void* geometry, std::vector<int>* out)
/* RECON: unverified */ {
    typedef void (BF2_SOLDIER_GEOM_CALL* F)(void*, std::vector<int>*);
    geometrySlot<F>(geometry, kGeometryGatherUsedBonesSlot)(geometry, out);
}
#undef BF2_SOLDIER_GEOM_CALL
#else
 
void geometrySetFov(void* geometry, float fov) /* RECON: unverified */ { geometry_part::setFov(geometry, fov); }
void geometrySetGeomIndex(void* geometry, int geom) /* RECON: unverified */ { geometry_part::setSubgeom(geometry, geom); }
void geometrySetBoneTransforms(void* geometry, const Mat4* transforms, unsigned int boneCount)
/* RECON: unverified */ { geometry_part::setBoneTransforms(geometry, transforms, static_cast<int>(boneCount)); }
void geometryGatherUsedBones(void* geometry, std::vector<int>* out) /* RECON: unverified */ { geometry_part::gatherUsedBones(geometry, out); }
#endif

 
float* const rd_expForceMod                 = Vars::getFloat("rd_expForceMod", 1.0f);                   
float* const rd_dieInVehicleForce           = Vars::getFloat("rd_dieInVehicleForce", 100.0f);
float* const rd_hitForce                    = Vars::getFloat("rd_hitForce", 9000.0f);
float* const rd_hitUp                       = Vars::getFloat("rd_hitUp", 0.0f);
float* const soldier_lookIdleAngle          = Vars::getFloat("soldier_lookIdleAngle", 15.0f);
float* const soldier_lookIdleTime           = Vars::getFloat("soldier_lookIdleTime", 2.5f);
float* const soldier_lookSmooth             = Vars::getFloat("soldier_lookSmooth", 10.0f);
float* const anim_soldier_spring_clamp       = Vars::getFloat("anim-soldier-spring-clamp", 0.001f);
float* const anim_soldier_spring_zoom_factor = Vars::getFloat("anim-soldier-spring-zoom-factor", 6.0f);
float* const soldierAnim1pSpeedCrouch       = Vars::getFloat("anim-soldier-1p-speed-crouch", 1.7f);
float* const soldierAnim1pSpeedProne        = Vars::getFloat("anim-soldier-1p-speed-prone", 3.0f);
int*   const anim_playCameraAnimations     = Vars::getInt("anim_playCameraAnimations", 1);
int*   const anim_playSoldierAnimations     = Vars::getInt("anim_playSoldierAnimations", 1);
int*   const anim_playSoldierPostAnimations = Vars::getInt("anim_playSoldierPostAnimations", 1);
int*   const anim_playWeaponAnimations      = Vars::getInt("anim_playWeaponAnimations", 1);
int*   const anim_playVehicleAnimations     = Vars::getInt("anim_playVehicleAnimations", 1);
float* const anim_startLandAtHeight         = Vars::getFloat("anim_startLandAtHeight", 1.0f);
float* const anim_startLandAtSpeed          = Vars::getFloat("anim_startLandAtSpeed", -0.5f);
float* const anim_startJumpAtSpeed          = Vars::getFloat("anim_startJumpAtSpeed", 2.5f);
float* const fov1p                          = Vars::getFloat("soldier-fov1p", 0.82f);
float* const soldier_lookUp                 = Vars::getFloat("soldier-lookUp", -70.0f);
float* const soldier_lookDown               = Vars::getFloat("soldier-lookDown", 70.0f);
float* const soldier_proneLookUp            = Vars::getFloat("soldier-proneLookUp", -30.0f);
float* const soldier_proneLookDown          = Vars::getFloat("soldier-proneLookDown", 5.0f);

 
 
 
 
 
class JumpTestPredicator : public ObjectFlagPredicator
{
public:
    JumpTestPredicator() : ObjectFlagPredicator(0x100u) /* RECON: unverified */ {}
    virtual bool predicate(IObject* object)
    /* RECON: unverified */ {
        return object->getTemplate()->getClassID() != CID_SoldierTemplate
#if DEDICATED && !defined(_MSC_VER)
             
            && !(((0.5f))>((object->getPhysicBoundingRadius())))
#else
            && object->getPhysicBoundingRadius() >= 0.5f                      
#endif
            && ObjectFlagPredicator::predicate(object);
    }
};

 
float& component(Vec3& v, int i)
/* RECON: unverified */ {
    return i == 0 ? v.x : (i == 1 ? v.y : v.z);
}
float component(const Vec3& v, int i)
/* RECON: unverified */ {
    return i == 0 ? v.x : (i == 1 ? v.y : v.z);
}

 
ArmorGLComp* armorOf(IObject* soldier)
/* RECON: unverified */ {
    return static_cast<ArmorGLComp*>(L::armorComponent(soldier));
}

 
anim::Skeleton* characterSkeleton(Soldier* soldier, int mode, void* skeleton1P, anim::Skeleton* skeleton3P)
/* RECON: unverified */ {
    (void)soldier;
    return mode == 0 ? static_cast<anim::Skeleton*>(skeleton1P) : skeleton3P;
}

 
 
void setBoneOverride(anim::Skeleton* skeleton, int boneIndex, const Mat4& m)
/* RECON: unverified */ {
    anim::Skeleton::Bone& bone = skeleton->m_bones[boneIndex];                
    if (!bone.m_override)
    {
        bone.m_override = new Mat4;
        *bone.m_override = Mat4::getIdentity();
    }
    *bone.m_override = m;
}

}  

 
void accumulateRotationalBundleRotations(IObject* object, Vec3& out);

 
void getRotationalBundleRotation(IObject* object, Vec3& out)
{
    IObject* current = object;
    if (!current)
        return;
    while (current->getTemplate()->getClassID() != CID_PlayerControlObjectTemplate)
    {
        current = L::parent(current);                                         
        if (!current)
            return;
    }
    if (current)
    {
        accumulateRotationalBundleRotations(current, out);
        accumulateRotationalBundleRotations(current->getChild(), out);       
    }
}

 
 
void accumulateRotationalBundleRotations(IObject* object, Vec3& out)
/* RECON: different 33:54094 */ {
    if (!object)
        return;

    if (object->getTemplate()->getClassID() == CID_RotationalBundleTemplate)
    {
        const RotationalBundleTemplate* const templ =
            static_cast<const RotationalBundleTemplate*>(object->getTemplate());
        if (static_cast<int>(templ->getInputToPitch()) != 64
            || static_cast<int>(templ->getInputToYaw()) != 64
            || static_cast<int>(templ->getInputToRoll()) != 64)
        {
            const Vec3 maxSpeed    = templ->m_maxSpeed;                       
            const Vec3 maxRotation = templ->m_maxRotation;                    
            const Vec3 minRotation = templ->m_minRotation;                    
            const Vec3& current = static_cast<RotationalBundle*>(object)->getCurrentRotation();    
            static const int outIndex[3] = { 1, 0, 2 };
            for (int i = 0; i < 3; ++i)
            {
#if DEDICATED && !defined(_MSC_VER)
                if (soldier_animation_arithmetic::driven(component(maxSpeed,i)))
                {
                    component(out,outIndex[i])=soldier_animation_arithmetic::accumulatedRotation(
                        component(current,i),component(minRotation,i),component(maxRotation,i),component(out,outIndex[i]));
                }
#else
                if (fabsf(component(maxSpeed, i)) > 0.001f)
                {
                    float value;
                    if (fabsf(component(minRotation, i)) > 0.001f
                        || fabsf(component(maxRotation, i)) > 0.001f)
                    {
                        const float low = component(minRotation, i);
                        const float mid = (component(maxRotation, i) - low) * 0.5f + low;
                        const float offset = component(current, i) - mid;
                        float span;
                        if (0.0f <= offset)
                            span = component(maxRotation, i) - mid;
                        else
                            span = mid - low;
                        value = offset / fabsf(span);
                    }
                    else
                    {
                        value = component(current, i) / 180.0f;
                    }
                    component(out, outIndex[i]) = value + component(out, outIndex[i]);
                }
#endif
            }
        }
    }

    if (object->getTemplate()->getClassID() != CID_PlayerControlObjectTemplate)
    {
        accumulateRotationalBundleRotations(object->getChild(), out);        
        accumulateRotationalBundleRotations(L::sibling(object), out);        
    }
}

 
 
float Soldier::soldierInAirAction(const Vec3& speed)
/* RECON: different 33:30351 */ {
    if (m_byte27C)
        return speed.y;

    bool jumping;
    if (*anim_startLandAtSpeed > speed.y)
    {
        int material = 0;
        if (*anim_startLandAtHeight > 0.0f)
        {
            const Vec3& position = getAbsolutePosition();
            Vec3 from;
            from.x = position.x;
            from.y = position.y + -1.0f;
            from.z = position.z;

            Vec3 ray;
#if DEDICATED && !defined(_MSC_VER)
            ray=soldier_pose_arithmetic::landingRay(speed,*anim_startLandAtHeight);
#else
            const float height = *anim_startLandAtHeight;
            ray.x = speed.x * height;
            ray.y = speed.y * height;
            ray.z = height * speed.z;
            const float lengthSq = ray.y * ray.y + ray.x * ray.x + ray.z * ray.z;
            const float heightSq = height * height;
            if (!(lengthSq <= heightSq && !(heightSq > lengthSq)))        
            {
                float n;
                if (lengthSq <= heightSq)
                {
                    ray.y = -1.0f;                                             
                    n = ray.x * ray.x + 1.0f + ray.z * ray.z;
                }
                else
                    n = lengthSq;
                if (fabsf(n - 1.0f) >= FLT_EPSILON)
                {
                    if (fabsf(n) >= FLT_EPSILON)
                    {
                        const float inv = 1.0f / sqrtf(n);
                        ray.x = ray.x * inv;
                        ray.y = ray.y * inv;
                        ray.z = inv * ray.z;
                    }
                    else
                    {
                        ray.x = 0.0f; ray.y = 0.0f; ray.z = 0.0f;
                    }
                }
                ray.x = ray.x * height;
                ray.y = ray.y * height;
                ray.z = height * ray.z;
            }
#endif

            IObject* hitObject = 0;
            Vec3 hitPoint;
            hitPoint.x = 0.0f; hitPoint.y = -10000.0f; hitPoint.z = 0.0f;
            Vec3 hitNormal;
            hitNormal.x = 0.0f; hitNormal.y = 0.0f; hitNormal.z = 0.0f;
            JumpTestPredicator predicator;
            bool hit = objectManager->intersectLine(hitObject, hitPoint, hitNormal, material,
                                                    from, ray, &predicator,
                                                    true, false, false, true, 0);
            if (!hit)
            {
                Vec3 groundPoint;
                groundPoint.x = 0.0f; groundPoint.y = -10000.0f; groundPoint.z = 0.0f;
                IHeightmapCluster* const cluster=static_cast<IHeightmapCluster*>(
                    classManager->getSingleton(std::string("HeightmapCluster")));
                Vec3 to;
                to.x = ray.x + from.x;
                to.y = ray.y + from.y;
                to.z = ray.z + from.z;
                float fraction = 0.0f;
                unsigned char groundMaterial = 0;
                hit = cluster->intersectRayInWorldCoords(from, to, groundPoint, fraction, hitNormal,
                                                         groundMaterial, true);
                material = groundMaterial;                                    
            }
            if (hit)
            {
                m_byte27C = true;                                             
                m_lastContactMaterial = material;                             
                if (!m_byte27F[1])                                            
                    m_soldierSound->trigger1PLanding();
            }
        }
        jumping = m_byte27D;
    }
    else
    {
        jumping = m_byte27D;
        if (!jumping && speed.y >= *anim_startJumpAtSpeed)
        {
            m_byte27D = true;                                                 
            m_byte27C = false;
            if (!m_byte27F[1])                                                
                m_soldierSound->jump();
            jumping = true;
        }
    }

    const bool landed = m_byte27C;
    if (!jumping)
    {
        if (landed)
            return 0.0f;
        if (speed.y > 0.0f)
            return 0.0f;
        return speed.y;
    }
    if (landed)
        return 0.0f;
    return 1.0f;
}

 
 
void Soldier::updateAnimationSystems(float dt)
/* RECON: different 33:48071 */ {
    if (m_ragDoll)
        return;

    Vec3 rotation;
    rotation.x = 0.0f; rotation.y = 0.0f; rotation.z = 0.0f;
    Vec3 movement;
    movement.x = 0.0f; movement.y = 0.0f; movement.z = 0.0f;
    SoldierPhysicsNode* const node = static_cast<SoldierPhysicsNode*>(L::physicsNode(this));    
    float movementDt = dt;
    bool syncItemMovement = true;

    Vec3 speed = node->getAbsolutePositionalSpeed();
    Vec3 tangent;
    tangent.x = 0.0f; tangent.y = 0.0f; tangent.z = 0.0f;
    node->getCollidingMeshTangentSpeed(tangent);

#if DEDICATED && !defined(_MSC_VER)
    speed=soldier_pose_arithmetic::tangentAdjusted(speed,tangent);
    const float sx = speed.x, sz = speed.z;
    float horizontalSpeed=((float)(drag_arithmetic::root(((((sz)*(sz)))+((((0))+(((sx)*(sx)))))))));
#else
    const bool tangentIsZero = fabsf(tangent.x - 0.0f) <= FLT_EPSILON
                            && fabsf(tangent.y - 0.0f) <= FLT_EPSILON
                            && fabsf(tangent.z - 0.0f) <= FLT_EPSILON;
    if (!tangentIsZero)
    {
        speed.x = speed.x - tangent.x;
        speed.y = speed.y - tangent.y;
        speed.z = speed.z - tangent.z;
        if (speed.y * speed.y + speed.x * speed.x + speed.z * speed.z < 0.49f)
        {
            speed.x = 0.0f; speed.y = 0.0f; speed.z = 0.0f;
        }
    }

    float horizontalSpeed = sqrtf(speed.z * speed.z + 0.0f + speed.x * speed.x);
#endif
    if (horizontalSpeed > 0.001f)
    {
        const Mat4& frame = getMovementMatrix();
#if DEDICATED && !defined(_MSC_VER)
        movement.z=((float)((((((frame.m[8]))*((speed.x))))+((((frame.m[10]))*((speed.z)))))));
#else
        movement.z = frame.m[8] * speed.x + frame.m[10] * speed.z;
#endif
        if (getIsSprinting())
        {
            movement.x = 0.0f;
        }
        else
        {
            const Mat4& frame2 = getMovementMatrix();
#if DEDICATED && !defined(_MSC_VER)
            movement.x=((float)((((((frame2.m[0]))*((speed.x))))+((((frame2.m[2]))*((speed.z)))))));
#else
            movement.x = frame2.m[0] * speed.x + frame2.m[2] * speed.z;
#endif
        }
#if DEDICATED && !defined(_MSC_VER)
        movement=soldier_contact_arithmetic::travelDirection(movement);
#else
        const float n = movement.x * movement.x + movement.y * movement.y + movement.z * movement.z;
        if (fabsf(n - 1.0f) >= FLT_EPSILON)
        {
            if (fabsf(n) >= FLT_EPSILON)
            {
                const float inv = 1.0f / sqrtf(n);
                movement.x = movement.x * inv;
                movement.y = movement.y * inv;
                movement.z = inv * movement.z;
            }
            else
            {
                movement.x = 0.0f; movement.y = 0.0f; movement.z = 0.0f;
            }
        }
#endif
    }
    else
    {
        movement.z = 0.0f;
        movement.x = 0.0f;
    }

    const float verticalSpeed = speed.y;
    movement.y = speed.y;

    if (IObject* const parent = L::parent(this))                               
    {
        getRotationalBundleRotation(parent, rotation);
#if DEDICATED && !defined(_MSC_VER)
        rotation.y=((float)((((((m_facingDegrees))/((360))))+((rotation.y)))));
#else
        rotation.y = m_facingDegrees / 360.0f + rotation.y;                   
#endif
        if (rotation.x < -1.0f) rotation.x = -1.0f; else if (rotation.x > 1.0f) rotation.x = 1.0f;
        if (rotation.y < -1.0f) rotation.y = -1.0f; else if (rotation.y > 1.0f) rotation.y = 1.0f;
        if (rotation.z < -1.0f) rotation.z = -1.0f; else if (rotation.z > 1.0f) rotation.z = 1.0f;
        horizontalSpeed = 0.0f;
    }
    else
    {
         
        if (static_cast<SoldierResponsePhysics*>(static_cast<IResponsePhysics*>(
                L::responsePhysics(this)))->m_byteFA)
        {
            m_byte27D = false;
            m_byte27C = false;
            movement.y = 0.0f;
        }
        else if (m_isSkyDiving)
        {
            m_byte27D = false;
            m_byte27C = false;
            movement.y = verticalSpeed;
        }
        else
        {
            movement.y = soldierInAirAction(speed);
        }

        if (m_byte27D && getCanFireWeapon())
        {
             
            syncItemMovement = false;
            movementDt = 0.0f;
#if DEDICATED && !defined(_MSC_VER)
            if (!((fabsf((movement.z)))>((0.5f))))
#else
            if (fabsf(movement.z) <= 0.5f)
#endif
            {
#if DEDICATED && !defined(_MSC_VER)
                movement.x=movement.x>0 ? 1 : (movement.x<0 ? -1 : 0);
                movement.z=0;
#else
                float side;
                if (movement.x <= 0.0f)
                {
                    side = -1.0f;
                    if (0.0f == movement.x)
                        side = 0.0f;
                }
                else
                    side = 1.0f;
                movement.x = side;
                movement.z = 0.0f;
#endif
            }
            else
            {
                float forward;
                if (movement.z <= 0.0f)
                {
                    forward = 0.0f;
                    if (0.0f > movement.z)
                        forward = -1.0f;
                }
                else
                    forward = 1.0f;
                movement.z = forward;
                movement.x = 0.0f;
            }
        }
        else
        {
            const Vec3& rotationalSpeed = node->getRotationalSpeed();
            rotation.z = 0.01f * rotationalSpeed.z;
            rotation.x = rotationalSpeed.x * 0.01f;
            rotation.y = rotationalSpeed.y * 0.01f;
        }
    }

    if (m_characterMode == 0)                                                
    {
        const int pose = m_pose;                                              
        if (pose == 1 || pose == 2)
        {
            const float scaled = horizontalSpeed * (pose == 1 ? *soldierAnim1pSpeedCrouch
                                                              : *soldierAnim1pSpeedProne);
            const float limit = getSoldierSpeed(3);
            float clamped = scaled;
            if (scaled < 0.0f)
                clamped = 0.0f;
            else if (clamped > limit)
                clamped = limit;
            horizontalSpeed = clamped;
        }
        if (!getCanFireWeapon())
        {
            horizontalSpeed = getSoldierSpeed(4);
            movement.x = 0.0f;
            movement.y = 0.0f;
            movement.z = 1.0f;
        }
    }

     
    (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
        ->setTriggerMovement(movementDt, movement, horizontalSpeed, rotation);
    (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
        ->setTriggerPose(static_cast<unsigned int>(m_pose));

    IObject* const item = getItem(m_activeItemIndex);                         
    if (item && !(L::flags(item) & 1u))                                       
    {
        IAnimatedBundle* const bundle =
            static_cast<IAnimatedBundle*>(item->queryInterface(IID_IAnimatedBundle));
        if (bundle)
        {
            bundle->setActiveAnimationSystem(m_characterMode);                
            anim::IAnimationSystem* const itemSystem =
                static_cast<anim::IAnimationSystem*>(bundle->getActiveAnimationSystem());    
            if (itemSystem)
            {
                (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
                    ->copyStateToSystem(itemSystem, true);
                if (syncItemMovement)
                    itemSystem->syncMovementAnimations(
                        m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P);
                else
                    itemSystem->setTriggerMovement(movementDt, Vec3::getZero(), 0.0f, Vec3::getZero());
                itemSystem->update(item, dt);                                 
            }
        }
    }

    if (m_characterMode == 1 || m_grapplingHookId)                            
    {
        IObject* vehicle = 0;
        if (m_usedVehicleWeak)                                                
            vehicle = static_cast<WeakPtr<IObject>::Ctrl*>(m_usedVehicleWeak)->target;
        if (!vehicle && m_refBlock1D8)                                        
            vehicle = static_cast<WeakPtr<IObject>::Ctrl*>(m_refBlock1D8)->target;
        if (vehicle)
        {
            IAnimatedBundle* const bundle =
                static_cast<IAnimatedBundle*>(vehicle->queryInterface(IID_IAnimatedBundle));
            if (bundle)
            {
                bundle->setActiveAnimationSystem(m_characterMode);
                anim::IAnimationSystem* const vehicleSystem =
                    static_cast<anim::IAnimationSystem*>(bundle->getActiveAnimationSystem());
                if (vehicleSystem)
                {
                    (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
                        ->copyStateToSystem(vehicleSystem, false);
                    vehicleSystem->update(vehicle, dt);
                }
            }
        }

        if (m_ikObject && m_ikTemplateComponent)                              
        {
            IWeaponObject* const weapon =
                static_cast<IWeaponObject*>(m_ikObject->queryInterface(IID_IWeaponObject));
            if (weapon)
            {
                if (weapon->getZoom())                                        
                    (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
                        ->setTriggerMessage(4);
                else
                    (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
                        ->clearTriggerMessage(4);
                if (weapon->isFiring())
                    (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
                        ->setTriggerMessage(1);
                else
                    (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
                        ->clearTriggerMessage(1);
            }
            resetHeadMovements();
        }
    }

    (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)->update(this, dt);
}

 
 
void Soldier::applyAnimationsOnSkeleton(float dt, bool updateGeometry)
/* RECON: different 33:35350 */ {
    int mode = m_characterMode;                                               
    if (mode == 1)
    {
        m_dword26C = WorldPref::getTickCount();                               
        mode = m_characterMode;
        m_dword270 = m_pose;                                                  
    }
    anim::Skeleton* const skeleton = characterSkeleton(this, mode, m_animSkeleton, m_collisionSkeleton);
    void* const geometry = L::geometry(this);                                 
     
    if (updateGeometry && geometry)
    {
        geometrySetGeomIndex(geometry, mode);                                 
        geometrySetFov(geometry, m_characterMode ? -1.0f : *fov1p);            
        geometrySetBoneTransforms(geometry,                                   
                                  skeleton->m_transforms,                     
                                  static_cast<unsigned int>(skeleton->m_boneCount));    
    }

    if (m_ragDoll)                                                            
        return;

    if (*anim_playSoldierAnimations)
        (m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P)
            ->applyOnSkeleton(skeleton, false);                               

    IObject* const item = getItem(m_activeItemIndex);
    if (*anim_playWeaponAnimations && item && !(L::flags(item) & 1u))
    {
        IAnimatedBundle* const bundle =
            static_cast<IAnimatedBundle*>(item->queryInterface(IID_IAnimatedBundle));
        if (bundle)
        {
            bundle->setActiveAnimationSystem(m_characterMode);
            anim::IAnimationSystem* const itemSystem =
                static_cast<anim::IAnimationSystem*>(bundle->getActiveAnimationSystem());
            if (itemSystem)
                itemSystem->applyOnSkeleton(skeleton, false);
        }
    }

    IObject* vehicle = 0;
    if (m_usedVehicleWeak)
        vehicle = static_cast<WeakPtr<IObject>::Ctrl*>(m_usedVehicleWeak)->target;
    if (!vehicle && m_refBlock1D8)
        vehicle = static_cast<WeakPtr<IObject>::Ctrl*>(m_refBlock1D8)->target;

    bool thirdPerson;
    if (*anim_playVehicleAnimations && vehicle)
    {
        if (m_characterMode != 1)
        {
            thirdPerson = false;
        }
        else
        {
            IAnimatedBundle* const bundle =
                static_cast<IAnimatedBundle*>(vehicle->queryInterface(IID_IAnimatedBundle));
            if (bundle)
            {
                bundle->setActiveAnimationSystem(m_characterMode);
                anim::IAnimationSystem* const vehicleSystem =
                    static_cast<anim::IAnimationSystem*>(bundle->getActiveAnimationSystem());
                if (vehicleSystem)
                    vehicleSystem->applyOnSkeleton(skeleton, false);
            }
            thirdPerson = (m_characterMode == 1);
        }
    }
    else
    {
        thirdPerson = (m_characterMode == 1);
    }

    if (thirdPerson)
    {
        if (*anim_playSoldierPostAnimations)
            m_animationSystem3P->applyOnSkeleton(skeleton, true);             
        if (m_characterMode == 1)
            updateThirdPersonAnimations(dt, updateGeometry);
        else
            updateFirstPersonAnimations(dt);
    }
    else
    {
        updateFirstPersonAnimations(dt);
    }

     
    if (geometry)
    {
        const Mat4* const soldierTransform = &getAbsoluteTransformation();     
        if (updateGeometry && item && !(L::flags(item) & 1u))
        {
             
             
             
            const int boneBase[2]  = { 54, 64 };
            const int boneLimit[2] = { 16,  8 };

             
             
            const int base = boneBase[m_characterMode];
            const Mat4* const bone = (base < 0) ? &Mat4::getIdentity()
                                                : &skeleton->m_transforms[base];
            item->setRelativeTransformation(*bone);                            
            item->getAbsoluteTransformation();                                 
                                                                               
            hackSetFov(item, m_characterMode ? -1.0f : *fov1p, true);

            if (getActiveWeapon(0))                                            
            {
                 
                 
                IObject* const weaponObject = getActiveWeapon(0);
                IWeaponObject* const weapon = weaponObject
                    ? static_cast<IWeaponObject*>(
                          weaponObject->queryInterface(IID_IWeaponObject))
                    : 0;
                 
                void* const weaponGeometry = weapon->getActiveWeaponGeometry();    
                if (weaponGeometry)
                {
                     
                     
                    geometrySetGeomIndex(weaponGeometry, m_characterMode);
                    if (weapon->getTotalAmmo() <= 0
                        && geometry_part::getLod(weaponGeometry) != 1
                        && geometry_part::getLodCount(weaponGeometry) > 2)
                    {
                        if (geometry_part::getTemplate(weaponGeometry))
                        {
                            void* const objectTemplate = geometry_part::getTemplate(weaponGeometry);
                            if (geometry_part::templateNameEquals(objectTemplate, "insgr_rpg"))
                                geometry_part::setLod(weaponGeometry, 2);
                        }
                    }
                    const unsigned int parts = static_cast<unsigned int>(
                        geometry_part::count(weaponGeometry));
                    const unsigned int cap = static_cast<unsigned int>(boneLimit[m_characterMode]);
                    const unsigned int limit = parts < cap ? parts : cap;
                    for (unsigned int part = 1; part < limit; ++part)
                    {
                        const int sourceIndex = boneBase[m_characterMode] + static_cast<int>(part);
                        const Mat4* const source = sourceIndex < 0 ? &Mat4::getIdentity()
                            : &skeleton->m_transforms[sourceIndex];
                        Mat4 worldTransform = Mat4::getIdentity();
                        worldTransform.fullMult(*source, *soldierTransform);
                        skeleton->m_transforms[boneBase[m_characterMode] + part] = worldTransform;
                         
                         
                        geometry_part::setTransform(weaponGeometry, source, static_cast<int>(part));
                    }
                }
            }
        }
    }
}

 
 
void Soldier::updateThirdPersonAnimations(float dt, bool updateGeometry)
/* RECON: different 33:16498 */ {
    anim::Skeleton* const skeleton = characterSkeleton(this, m_characterMode, m_animSkeleton, m_collisionSkeleton);
    ICameraObject* const camera = getSoldierCamera();
    IObject* const cameraObject = static_cast<IObject*>(camera->queryInterface(IID_IObject));
    const Mat4& cam = cameraObject->getAbsoluteTransformation();              
    const Mat4& mine = getAbsoluteTransformation();

#if DEDICATED && !defined(_MSC_VER)
    float pitchDeg=soldier_pose_arithmetic::lookAngle(&mine.m[4],&cam.m[8],false);
    const float yawDeg=soldier_pose_arithmetic::lookAngle(&mine.m[0],&cam.m[8],true);
#else
    float pitchSin = mine.m[5] * cam.m[9] + mine.m[4] * cam.m[8] + mine.m[6] * cam.m[10];
    if (pitchSin < -1.0f) pitchSin = -1.0f; else if (pitchSin > 1.0f) pitchSin = 1.0f;
    float pitchDeg = asinf(pitchSin) * -57.295776f;

    float yawSin = mine.m[1] * cam.m[9] + mine.m[0] * cam.m[8] + mine.m[2] * cam.m[10];
    if (yawSin < -1.0f) yawSin = -1.0f; else if (yawSin > 1.0f) yawSin = 1.0f;
    const float yawDeg = -asinf(yawSin) * -57.295776f;
#endif

    int pose = m_pose;                                                        
    if (pose == 3)
        pitchDeg = 0.0f;

    float headYaw = 0.0f;
    ArmorGLComp* const armor = armorOf(this);                                 
    if (armor)
    {
        if (armor->getStatus() != 1)                                          
        {
#if DEDICATED && !defined(_MSC_VER)
            if (soldier_pose_arithmetic::settle(m_headPosition.x,dt))
                m_headPosition.y=((float)((((yawDeg))+((m_headPosition.z)))));
#else
            float settle = m_headPosition.x - dt;                             
            if (0.0f > settle)
                settle = 0.0f;
            else if (settle > m_headPosition.x)
                settle = m_headPosition.x;
            m_headPosition.x = settle;
            if (settle == 0.0f)
                m_headPosition.y = yawDeg + m_headPosition.z;                 
#endif

            if (getActiveWeapon(0))
            {
                IWeaponObject* weapon = 0;
                IObject* const active = getActiveWeapon(0);
                if (active)
                    weapon = static_cast<IWeaponObject*>(active->queryInterface(IID_IWeaponObject));
                if (weapon->getZoom() || weapon->isFiring() || weapon->isReloading())    
                    resetHeadMovements();
            }

#if DEDICATED && !defined(_MSC_VER)
            headYaw=soldier_pose_arithmetic::head(m_float230,m_headPosition.y,dt,*soldier_lookSmooth);
#else
            float target = m_headPosition.y;
            const float rate = fabsf(m_float230 - target) * *soldier_lookSmooth;    
            if (m_float230 <= target)
            {
                const float goal = target;
                target = m_float230;
                if (goal > target)
                {
                    const float step = target + rate * dt;
                    float next;
                    if (step < -80.0f)
                        next = -80.0f;
                    else
                    {
                        next = step;
                        if (step > goal)
                            next = goal;
                    }
                    target = next;
                    m_float230 = next;
                }
            }
            else
            {
                const float step = m_float230 - rate * dt;
                if (target <= step)
                {
                    float next = step;
                    if (step > 80.0f)
                        next = 80.0f;
                    target = next;
                }
                m_float230 = target;
            }
            if (fabsf(target) < 0.001f)
            {
                target = 0.0f;
                m_float230 = 0.0f;
            }
            headYaw = target;
#endif

            if (m_soldierLookIdleTime > 0.0f)                                 
            {
                pose = m_pose;
                m_soldierLookIdleTime = m_soldierLookIdleTime - dt;
            }
            else
            {
                const float roll = static_cast<float>(bf2crt::rand() % 16) * 0.0625f;
                m_soldierLookIdleTime = roll * *soldier_lookIdleTime;
                if (roll >= 0.5f)
                {
                    m_headPosition.z = *soldier_lookIdleAngle;
                    if ((bf2crt::rand() & 1) != 0)
                        m_headPosition.z = -m_headPosition.z;
                }
                else
                {
                    m_headPosition.z = 0.0f;
                }
                pose = m_pose;
            }
        }
        else
        {
            pose = m_pose;
        }
    }

    float lookUp, lookDown;
    if (pose == 2)
    {
        lookUp = *soldier_proneLookUp;
        lookDown = *soldier_proneLookDown;
    }
    else
    {
        lookUp = *soldier_lookUp;
        lookDown = *soldier_lookDown;
    }
    float pitch = pitchDeg;
    if (lookUp > pitch)
        pitch = lookUp;
    else if (pitch > lookDown)
        pitch = lookDown;

    const float pitchQuarter = pitch * 0.25f;
    const float yawThird = yawDeg * 0.33333334f;

    Mat4 rotateX = Mat4::getIdentity();
    Mat4 rotateY = Mat4::getIdentity();
    Mat4 combined = Mat4::getIdentity();

    setRotateXDeg(rotateX, pitchQuarter);
    setRotateYDeg(rotateY, yawThird);
    combined.rotMult(rotateX, rotateY);
    setBoneOverride(skeleton, 11, combined);

    setRotateXDeg(rotateX, pitchQuarter);
    setRotateYDeg(rotateY, yawThird);
    combined.rotMult(rotateX, rotateY);
    setBoneOverride(skeleton, 12, combined);

    setRotateXDeg(rotateX, pitchQuarter);
    setRotateYDeg(rotateY, yawThird);
    combined.rotMult(rotateX, rotateY);
    setBoneOverride(skeleton, 13, combined);

    setRotateXDeg(rotateX, pitchQuarter);
    setRotateYDeg(rotateY, headYaw);
    combined.rotMult(rotateX, rotateY);
    setBoneOverride(skeleton, 47, combined);

    setRotateXDeg(combined, -pitchQuarter);
    setBoneOverride(skeleton, 74, combined);

    if (!m_inverseKinematicDisabled && m_ikObject && m_ikTemplateComponent)    
    {
        const IIkTemplateComponent* const ik =
            static_cast<const IIkTemplateComponent*>(m_ikTemplateComponent);
        const Mat4& inverse = getInvAbsoluteTransformation();                 
        const Mat4& objectTransform = m_ikObject->getAbsoluteTransformation();
        Mat4 local = Mat4::getIdentity();
        local.mult(objectTransform, inverse);

        Mat4 handle = Mat4::getIdentity();
        handle.rotMult(ik->getRotationLeftMat(), local);                      
        const Vec3& positionLeft = ik->getPositionLeft();                     
#if DEDICATED && !defined(_MSC_VER)
        const Vec3 left=soldier_arithmetic::skeletonPoint(local.m,positionLeft);
        handle.m[12]=left.x; handle.m[13]=left.y; handle.m[14]=left.z;
#else
        handle.m[12] = local.m[4] * positionLeft.y + local.m[0] * positionLeft.x + local.m[8] * positionLeft.z + local.m[12];
        handle.m[13] = local.m[9] * positionLeft.z + local.m[5] * positionLeft.y + local.m[1] * positionLeft.x + local.m[13];
        handle.m[14] = positionLeft.z * local.m[10] + positionLeft.y * local.m[6] + positionLeft.x * local.m[2] + local.m[14];
#endif
        const Vec3& poleLeft = ik->getPoleVectorLeft();                       
        Vec3 target;
#if DEDICATED && !defined(_MSC_VER)
        target=soldier_pose_arithmetic::direction(local.m,poleLeft);
#else
        target.x = local.m[8] * poleLeft.z + local.m[4] * poleLeft.y + local.m[0] * poleLeft.x;
        target.y = local.m[9] * poleLeft.z + local.m[5] * poleLeft.y + local.m[1] * poleLeft.x;
        target.z = poleLeft.z * local.m[10] + poleLeft.y * local.m[6] + poleLeft.x * local.m[2];
#endif
        m_collisionSkeleton->applyIk(18, 19, target, handle);

        handle = Mat4::getIdentity();
        handle.rotMult(ik->getRotationRightMat(), local);                     
        const Vec3& positionRight = ik->getPositionRight();                   
#if DEDICATED && !defined(_MSC_VER)
        const Vec3 right=soldier_arithmetic::skeletonPoint(local.m,positionRight);
        handle.m[12]=right.x; handle.m[13]=right.y; handle.m[14]=right.z;
#else
        handle.m[12] = local.m[4] * positionRight.y + local.m[0] * positionRight.x + local.m[8] * positionRight.z + local.m[12];
        handle.m[13] = local.m[9] * positionRight.z + local.m[5] * positionRight.y + local.m[1] * positionRight.x + local.m[13];
        handle.m[14] = positionRight.z * local.m[10] + positionRight.y * local.m[6] + positionRight.x * local.m[2] + local.m[14];
#endif
        const Vec3& poleRight = ik->getPoleVectorRight();                     
        Vec3 targetRight;
#if DEDICATED && !defined(_MSC_VER)
        targetRight=soldier_pose_arithmetic::direction(local.m,poleRight);
#else
        targetRight.x = local.m[8] * poleRight.z + local.m[4] * poleRight.y + local.m[0] * poleRight.x;
        targetRight.y = local.m[9] * poleRight.z + local.m[5] * poleRight.y + local.m[1] * poleRight.x;
        targetRight.z = poleRight.z * local.m[10] + poleRight.y * local.m[6] + poleRight.x * local.m[2];
#endif
        m_collisionSkeleton->applyIk(34, 34, targetRight, handle);
    }

    Mat4 root = Mat4::getIdentity();
    root.m[12] = 0.0f;
    root.m[13] = -1.0f;
    root.m[14] = 0.0f;
    if (updateGeometry)
    {
        if (void* const geometry = L::geometry(this))
        {
             
            std::vector<int> usedBones;
            usedBones.reserve(static_cast<std::size_t>(skeleton->m_boneCount));    

            geometryGatherUsedBones(geometry, &usedBones);                         

             
             
            if (m_kit)                                                             
            {
                if (void* const kitGeometry = L::geometry(m_kit))                  
                    geometryGatherUsedBones(kitGeometry, &usedBones);
            }

             
            if (IObject* const weaponObject = getActiveWeapon(0))                  
            {
                IWeaponObject* const weapon = static_cast<IWeaponObject*>(
                    weaponObject->queryInterface(IID_IWeaponObject));
                if (weapon)
                {
                     
                     
                    if (void* const weaponGeometry = weapon->getActiveWeaponGeometry())  
                    {
                         
                        const unsigned int parts = static_cast<unsigned int>(
                            geometry_part::count(weaponGeometry));
                        const unsigned int limit = parts < 8u ? parts : 8u;
                        for (unsigned int part = 0; part < limit; ++part)
                            usedBones.push_back(static_cast<int>(64u + part));
                    }
                }
            }

            skeleton->transformUsedBones(&root, usedBones);
        }
        else
        {
            skeleton->transform(&root, -1);
        }
    }
    else
    {
        skeleton->transform(&root, -1);
    }
}

 
 
static inline void copyCameraMatrix(anim::MatrixRow* rows, const Mat4& source) // [CHOSEN, not recovered] share the three grouped matrix copies
/* RECON: unverified */ { // [CHOSEN, not recovered] start local matrix copy helper
    rows[0].set(source.m[0], source.m[1], source.m[2], source.m[3]); // [CHOSEN, not recovered] use existing four-value row setter
    rows[1].set(source.m[4], source.m[5], source.m[6], source.m[7]); // [CHOSEN, not recovered] use existing four-value row setter
    rows[2].set(source.m[8], source.m[9], source.m[10], source.m[11]); // [CHOSEN, not recovered] use existing four-value row setter
    rows[3].set(source.m[12], source.m[13], source.m[14], source.m[15]); // [CHOSEN, not recovered] use existing four-value row setter
} // [CHOSEN, not recovered] end local matrix copy helper

bool Soldier::applyCameraAnimation(const Mat4& input, Mat4& output) // [CHOSEN, not recovered] retained local parameter names
/* RECON: different 33:28074 */ {
    if (!*anim_playCameraAnimations || (m_characterMode == 1 && !m_ragDoll)) // [CHOSEN, not recovered] combine animation and mode guards
        return false;

    anim::Skeleton* const skeleton = *reinterpret_cast<anim::Skeleton**>( // [CHOSEN, not recovered] retain indexed skeleton pointer access
        reinterpret_cast<unsigned char*>(&m_animSkeleton) // [CHOSEN, not recovered] express skeleton base in bytes
        + 2 * sizeof(void*) * m_characterMode); // [CHOSEN, not recovered] express observed stride in pointers
    if (!m_ragDoll) // [CHOSEN, not recovered] put skeletal path first
    {
        const Mat4& bone = skeleton->m_bones[0].m_transform; // [CHOSEN, not recovered] retain reference to first bone
        Mat4 root; // [CHOSEN, not recovered] name first matrix local
        anim::MatrixRow* rootRows = new (root.m) anim::MatrixRow[4]; // [CHOSEN, not recovered] reuse skeleton row initialization
        copyCameraMatrix(rootRows, bone); // [CHOSEN, not recovered] copy bone in four rows

        Mat4 animatedRoot; // [CHOSEN, not recovered] name product matrix local
        anim::MatrixRow* rows = new (animatedRoot.m) anim::MatrixRow[4]; // [CHOSEN, not recovered] reuse skeleton row initialization
        rows[0].x = rows[1].y = rows[2].z = rows[3].w = 1.0f; // [CHOSEN, not recovered] chain diagonal writes like IkHandle
        animatedRoot.mult(root, m_soldierTemplate->m_bone0InverseTransform);
        output.mult(animatedRoot, input);

        copyCameraMatrix(reinterpret_cast<anim::MatrixRow*>(m_mat33C.m), input); // [CHOSEN, not recovered] save input in four rows
    }
    else
    {
        Mat4 rotation; // [CHOSEN, not recovered] name rotation matrix local
        anim::MatrixRow* rows = new (rotation.m) anim::MatrixRow[4]; // [CHOSEN, not recovered] reuse skeleton row initialization
        rows[0].x = rows[1].y = rows[2].z = rows[3].w = 1.0f; // [CHOSEN, not recovered] chain diagonal writes like IkHandle
        const float y = -m_float324; // [CHOSEN, not recovered] name negated Y angle
        const float x = -m_float328[0]; // [CHOSEN, not recovered] name negated X angle
        const float z = -m_float328[1]; // [CHOSEN, not recovered] name negated Z angle
        setRotationZXY(rotation, z, x, y); // [CHOSEN, not recovered] pass the named angles

        Mat4 previous; // [CHOSEN, not recovered] name output snapshot local
        anim::MatrixRow* previousRows = new (previous.m) anim::MatrixRow[4]; // [CHOSEN, not recovered] reuse skeleton row initialization
        copyCameraMatrix(previousRows, output); // [CHOSEN, not recovered] copy output in four rows
        output.rotMult(previous, rotation);
        reinterpret_cast<Vec3*>(&output.m[12])->set(m_float318, m_float31C[0], m_float31C[1]); // [CHOSEN, not recovered] use Vec3 setter for translation
    }
    return true;
}

 
 
 
void applySpringFunction(float stiffness, float& displacement, float dt)
/* RECON: different 33:22460 */ {
#if DEDICATED && !defined(_MSC_VER)
    displacement=soldier_arithmetic::spring(stiffness,displacement,dt,*anim_soldier_spring_clamp);
#else
    float step = displacement * displacement * stiffness * dt;
    if (step < *anim_soldier_spring_clamp)
        step = *anim_soldier_spring_clamp;
    if (displacement > 0.0f)
    {
        displacement -= step;
        if (displacement <= 0.0001f)
            displacement = 0.0f;
    }
    else if (displacement < 0.0f)
    {
        displacement += step;
        if (displacement >= -0.0001f)
            displacement = 0.0f;
    }
#endif
}

 
 
 
 
 
void Soldier::updateFirstPersonAnimations(float dt)
/* RECON: different 33:26965 */ {
    if (m_ragDoll)
        return;

    IObject* const weaponObject = getActiveWeapon(0);
    IWeaponObject* const weapon = weaponObject
        ? static_cast<IWeaponObject*>(weaponObject->queryInterface(IID_IWeaponObject)) : 0;
    ICameraObject* const camera = getSoldierCamera();
    IObject* const cameraObject = static_cast<IObject*>(camera->queryInterface(IID_IObject));
    const Mat4& cameraTransformation = cameraObject->getRelativeTransformation();
    IObject* const item = getItem(m_activeItemIndex);

    anim::CameraSpring spring;
    anim::IAnimationSystem* system = m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P;
    if (system->getTemplate()->getCameraSpring())
    {
         
        system = m_characterMode == 0 ? m_animationSystem1P : m_animationSystem3P;
        spring = *system->getTemplate()->getCameraSpring();
    }
    if (item && !(L::flags(item) & 1u))
    {
        IAnimatedBundle* const bundle =
            static_cast<IAnimatedBundle*>(item->queryInterface(IID_IAnimatedBundle));
        anim::IAnimationSystem* const itemSystem =
            static_cast<anim::IAnimationSystem*>(bundle->getActiveAnimationSystem());
        if (itemSystem && itemSystem->getTemplate()->getCameraSpring())
            spring.merge(itemSystem->getTemplate()->getCameraSpring());
    }

    const Mat4& movement = getMovementMatrix();
    Vec3& displacement = m_cameraSpringDisplacement;
    applySpringFunction(spring.stiffness.x, displacement.x, dt);
    applySpringFunction(spring.stiffness.y, displacement.y, dt);
    applySpringFunction(spring.stiffness.z, displacement.z, dt);
#if DEDICATED && !defined(_MSC_VER)
    displacement.x=((float)((((displacement.x))-((((((dt))*((m_yawDeltaThisTick))))*((spring.look.x)))))));
    displacement.y=((float)((((((((dt))*((m_pitchDeltaThisTick))))*((spring.look.y))))+((displacement.y)))));
#else
    displacement.x -= spring.look.x * m_yawDeltaThisTick * dt;
    displacement.y += spring.look.y * m_pitchDeltaThisTick * dt;
#endif

    SoldierPhysicsNode* const node = static_cast<SoldierPhysicsNode*>(L::physicsNode(this));
    Vec3 speed = node->getAbsolutePositionalSpeed();
    Vec3 tangent( 0.0f, 0.0f, 0.0f );
    node->getCollidingMeshTangentSpeed(tangent);
#if DEDICATED && !defined(_MSC_VER)
    speed=soldier_pose_arithmetic::tangentAdjusted(speed,tangent);
    soldier_pose_arithmetic::moveSpring(displacement,speed,movement.m,spring.move,dt);
#else
    if (!(std::fabs(tangent.x) <= FLT_EPSILON
          && std::fabs(tangent.y) <= FLT_EPSILON
          && std::fabs(tangent.z) <= FLT_EPSILON))
    {
        speed.x -= tangent.x;
        speed.y -= tangent.y;
        speed.z -= tangent.z;
        if (speed.x * speed.x + speed.y * speed.y + speed.z * speed.z < 0.48999998f)
            speed = Vec3::getZero();
    }
    const float side = (speed.z * movement.m[2] + speed.y * movement.m[1]
                        + speed.x * movement.m[0]) * spring.move.x * dt;
    displacement.x += side;
    displacement.y += std::fabs(side) * -0.30000001f
        - (speed.z * movement.m[10] + speed.y * movement.m[9]
           + speed.x * movement.m[8]) * spring.move.z * dt;
    displacement.y += (speed.z * movement.m[6] + speed.y * movement.m[5]
                       + speed.x * movement.m[4]) * spring.move.y * dt;
#endif

#if DEDICATED && !defined(_MSC_VER)
     
     
    const __typeof__(((getRecoilExtended(true))*((dt)))) recoil = ((getRecoilExtended(true))*((dt)));
    const __typeof__((((((spring.fire.x))*(recoil)))+((displacement.x)))) springX = (((((spring.fire.x))*(recoil)))+((displacement.x)));
    displacement.x=((float)(springX));
    displacement.y=((float)((((((spring.fire.y))*(recoil)))+((displacement.y)))));
    displacement.z=((float)((((((spring.fire.z))*(recoil)))+((displacement.z)))));
#else
    const float recoil = getPitchRecoil() * dt;
    displacement.x += spring.fire.x * recoil;
    displacement.y += spring.fire.y * recoil;
    displacement.z += spring.fire.z * recoil;
#endif
#if DEDICATED && !defined(_MSC_VER)
     
    displacement.x=((float)(soldier_pose_arithmetic::unit(springX)));
    displacement.y=((float)(soldier_pose_arithmetic::unit((displacement.y))));
    displacement.z=((float)(soldier_pose_arithmetic::unit((displacement.z))));
#else
    for (int axis = 0; axis != 3; ++axis)
    {
        float& value = component(displacement, axis);
        if (value >= 1.0f) value = 1.0f;
        if (value < -1.0f) value = -1.0f;
    }
#endif

    Mat4 root = Mat4::getIdentity();
    root.mult(m_soldierTemplate->m_bone0InverseTransform, cameraTransformation);
    Vec3 amplitude = spring.amplitude;
    IPlayer* const player = getOccupingPlayer();
    if (player && weapon)
    {
        const float fov = player->getFov();
        const float cameraFov = player->getCamera()->getActiveFOV();
        const float zoomFov = weapon->getZoomFactor(1);
        if (fov < cameraFov && zoomFov > 0.0f)
        {
            player->getEndFov();                        
#if DEDICATED && !defined(_MSC_VER)
            amplitude=soldier_pose_arithmetic::zoomAmplitude(amplitude,spring.zoomDamping,*anim_soldier_spring_zoom_factor,
                fov,cameraFov,zoomFov);
#else
            const float zoom = 1.0f - (fov - zoomFov) / (cameraFov - zoomFov);
            Vec3 damping = spring.zoomDamping;
            damping.x *= *anim_soldier_spring_zoom_factor;
            damping.y *= *anim_soldier_spring_zoom_factor;
            damping.z *= *anim_soldier_spring_zoom_factor;
            damping.x = damping.x <= 0.0f ? 0.0f : 1.0f / damping.x;
            damping.y = damping.y <= 0.0f ? 0.0f : 1.0f / damping.y;
            damping.z = damping.z <= 0.0f ? 0.0f : 1.0f / damping.z;
            const float unzoomed = 1.0f - zoom;
            amplitude.x = damping.x * amplitude.x * zoom + unzoomed * amplitude.x;
            amplitude.y = damping.y * amplitude.y * zoom + unzoomed * amplitude.y;
            amplitude.z = damping.z * amplitude.z * zoom + unzoomed * amplitude.z;
#endif
        }
    }
    if (std::fabs(amplitude.x) < 0.001f) amplitude.x = 0.0f;
    if (std::fabs(amplitude.y) < 0.001f) amplitude.y = 0.0f;
    if (std::fabs(amplitude.z) < 0.001f) amplitude.z = 0.0f;
#if DEDICATED && !defined(_MSC_VER)
    soldier_pose_arithmetic::offsetSpring(root.m,cameraTransformation.m,amplitude,displacement);
#else
    const Vec3 offset( amplitude.x * displacement.x, amplitude.y * displacement.y,
                          amplitude.z * displacement.z );
    root.m[12] += offset.z * cameraTransformation.m[8] + offset.y * cameraTransformation.m[4]
                + offset.x * cameraTransformation.m[0];
    root.m[13] += offset.x * cameraTransformation.m[1] + offset.z * cameraTransformation.m[9]
                + offset.y * cameraTransformation.m[5];
    root.m[14] += offset.x * cameraTransformation.m[2] + offset.z * cameraTransformation.m[10]
                + offset.y * cameraTransformation.m[6];
#endif
    characterSkeleton(this, m_characterMode, m_animSkeleton, m_collisionSkeleton)->transform(&root, -1);
}

 
 
 
 
 
unsigned char g_soldierByte8AADA00 = 0;

namespace {

 
 
inline void normalizeHitDirection(Vec3& v)
/* RECON: unverified */ {
    const float n = v.y * v.y + v.x * v.x + v.z * v.z;
    if (fabsf(n - 1.0f) < FLT_EPSILON)
        return;
    if (fabsf(n) >= FLT_EPSILON)
    {
        const float inv = 1.0f / sqrtf(n);
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
    else
    {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
    }
}

}  

 

 
 
 
void Soldier::wakeUpRagdoll()
{
    if (m_ragDoll)
        m_ragDoll->wakeUp();
}

void Soldier::applyExplosionForce(const Vec3& force)
/* RECON: different 33:66785 */ {
    if (m_ragDoll && !m_ragDoll->m_awake)
        return;
    const float k = *rd_expForceMod;
    m_explosionForce.x = force.x * k;
    m_explosionForce.y = force.y * k;
    m_explosionForce.z = k * force.z;
    m_explosionForceTime = 0.5f;                                              
}

 
 
void Soldier::enableRagDoll()
/* RECON: different 33:60927 */ {
    if (m_ragDoll)
        return;

    g_soldierByte8AADA00 = 0;
    updateFlags(0x100u, 0u);

    SoldierPhysicsNode* const node = static_cast<SoldierPhysicsNode*>(L::physicsNode(this));    
    Vec3 velocity = node->getAbsolutePositionalSpeed();
    {
        const Vec3& local = node->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
        if (soldier_pose_arithmetic::preferLocal(local,velocity))
#else
        if (sqrtf(local.x * local.x + local.y * local.y + local.z * local.z)
            > sqrtf(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z) * 1.5f)
#endif
            velocity = local;
    }
     
    if (static_cast<unsigned int>(WorldPref::getTickCount()) < m_hitByVehicleSpeedTicks)
    {
        velocity = m_hitByVehicleSpeed;
        m_hitByVehicleSpeedTicks = 0;
    }

    node->setEnabled(false);
    static_cast<IResponsePhysics*>(L::responsePhysics(this))->setEnabled(false);             
    resetPhysics(this, false);

    anim::Skeleton* const skeleton = m_collisionSkeleton;
    applyAnimationsOnSkeleton(0.0f, true);
    Mat4 skeletonOffset = Mat4::getIdentity();
    skeletonOffset.m[13] = -1.0f;
    skeleton->transform(&skeletonOffset, -1);

    m_ragDoll = anim::g_ragDollTemplate->makeInstance(getAbsoluteTransformation(), velocity,
                                                      *m_collisionSkeleton);

    IPlayer* const player = getOccupingPlayer();
    if (!gameLogic->isServer() && player)
        m_ragDoll->setIsClient(true);

#if DEDICATED && !defined(_MSC_VER)
    if (((soldier_contact_arithmetic::squaredXYZ(soldier_contact_arithmetic::load(m_explosionForce)))>((0))))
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

     
    m_float330 = 0.0f;
    m_float334[0] = -90.0f;
    m_float334[1] = 90.0f;
    {
        float rz = 0.0f, rx = 0.0f, ry = 0.0f;
        getRotationZXY(m_mat33C, rz, rx, ry);
        Mat4 yaw = Mat4::getIdentity();
#if DEDICATED && !defined(_MSC_VER)
        setRotationZXY(yaw, -0.0f, -0.0f, ry);
#else
        setRotationZXY(yaw, 0.0f, 0.0f, ry);
#endif
        const float x = m_float330;
        const float y = m_float334[0];
        const float z = m_float334[1];
        const float nx = yaw.m[4] * y + yaw.m[0] * x + yaw.m[8] * z;
        const float ny = yaw.m[5] * y + yaw.m[1] * x + yaw.m[9] * z;
        const float nz = y * yaw.m[6] + x * yaw.m[2] + z * yaw.m[10];
        m_float330 = nx;
        m_float334[0] = ny;
        m_float334[1] = nz;
    }
    m_float318 = m_mat33C.m[12];
    m_float31C[0] = m_mat33C.m[13];
    m_float31C[1] = m_mat33C.m[14];
    {
        float rz = 0.0f, rx = 0.0f, ry = 0.0f;
        getRotationZXY(m_mat33C, rz, rx, ry);
        m_float324 = -ry;
        m_float328[0] = -rx;
        m_float328[1] = -rz;
    }

    if (m_activeItemIndex != -1)
    {
        IObject* const item = getItem(m_activeItemIndex);
        IItemObject* itemObject = 0;
        if (item)
            itemObject = static_cast<IItemObject*>(item->queryInterface(IID_IItemObject));
        itemObject->disableItem();                                            
    }
    m_timeToEnableWeapon = 0.0f;

    Mat4 transform = Mat4::getIdentity();
    const Vec3& centre = m_ragDoll->update(-1.0f);
    transform.m[12] = centre.x;
    transform.m[13] = centre.y;
    transform.m[14] = centre.z;
    setAbsoluteTransformation(transform);

    m_dword224 = 0;
    if (m_ragDoll->m_settled)
        m_dword224 = static_cast<int>(WorldPref::getTickCount());
    L::interpolationTransformation(this) = 0;                                 
}

 
void Soldier::triggerDieAnimation()
/* RECON: different 33:51630 */ {
    setCharacterMode(1);
    if (m_ragDoll)
        return;

    m_float2C8 = -1.0e9f;
    resetHeadMovements();
    {
         
        anim::IAnimationSystem* const system = m_characterMode ? m_animationSystem3P : m_animationSystem1P;
        system->playTrigger(std::string("face_dead"), true);
    }
    if (L::parent(this))                                                      
        return;

    const Mat4& abs = getAbsoluteTransformation();
    Vec3 forward;
    forward.x = abs.m[8];
    forward.y = abs.m[9];
    forward.z = abs.m[10];

    enableRagDoll();
    anim::RagDoll* const ragDoll = m_ragDoll;
    if (!ragDoll)
        return;

    if (m_byte27F[0])
    {
        const float k = *rd_dieInVehicleForce;
        Vec3 force;
        force.y = forward.y * k;
        force.z = forward.z * k;
        force.x = k * forward.x;
        ragDoll->addForce(-1, force);
        return;
    }

#if DEDICATED && !defined(_MSC_VER)
    if (((soldier_contact_arithmetic::squaredXYZ(soldier_contact_arithmetic::load(m_explosionForce)))>((0))))
#else
    if (m_explosionForce.x * m_explosionForce.x + m_explosionForce.y * m_explosionForce.y
        + m_explosionForce.z * m_explosionForce.z > 0.0f)
#endif
        return;

    IArmorGLComp* const armor = static_cast<IArmorGLComp*>(getArmorComponent());      
    armor->getLastHitDirection();
    Vec3 direction = armor->getLastHitDirection();

    int bone = 47;
    const Vec3* force = &forward;
    Vec3 scaled;
#if DEDICATED && !defined(_MSC_VER)
    if (*rd_hitForce==0.0f || !(((((((direction.z))*((direction.z))))+((((((direction.y))*((direction.y))))+((((direction.x))*((direction.x))))))))>((0))))
#else
    if (*rd_hitForce == 0.0f
        || direction.z * direction.z + direction.y * direction.y + direction.x * direction.x <= 0.0f)
#endif
    {
         
    }
    else
    {
        int hitBone = -1;
        const int lastHit = armor->getLastHitBoneIndex();
        if (lastHit != 255)
            hitBone = lastHit;
        if (direction.y < 0.0f)
            direction.y = 0.0f;
#if DEDICATED && !defined(_MSC_VER)
        scaled=soldier_pose_arithmetic::hitForce(direction,*rd_hitUp,*rd_hitForce);
#else
        normalizeHitDirection(direction);
        direction.y *= *rd_hitUp;
        normalizeHitDirection(direction);
        const float h = *rd_hitForce;
        scaled.x = direction.x * h;
        scaled.y = direction.y * h;
        scaled.z = direction.z * h;
#endif
        switch (hitBone)
        {
        case 1:                 bone = 1;  break;
        case 2:  case 3:        bone = 2;  break;
        case 6:                 bone = 6;  break;
        case 7:  case 8:        bone = 7;  break;
        case 11: case 12: case 47: bone = 47; break;
        case 15:                bone = 15; break;
        case 17:                bone = 16; break;
        case 31:                bone = 31; break;
        case 33:                bone = 32; break;
        default:                           break;
        }
        force = &scaled;
    }
    m_ragDoll->addForce(bone, *force);
}

 
 
 
void Soldier::reviveAnimations()
/* RECON: different 33:67204 */ {
    if (m_ragDoll)
    {
        const bool forwardYIsNegative = m_ragDoll->getForward().y < 0.0f;
        anim::Skeleton* const collisionSkeleton = m_collisionSkeleton;

        const Mat4 oldTransformation = getAbsoluteTransformation();
        Mat4 revivedTransformation = oldTransformation;

        Vec3 up = m_ragDoll->getUp();
        if (!forwardYIsNegative)
        {
            up.x = -up.x;
            up.y = -up.y;
            up.z = -up.z;
        }

        Vec3& right = *reinterpret_cast<Vec3*>(&revivedTransformation.m[0]);
        Vec3& forward = *reinterpret_cast<Vec3*>(&revivedTransformation.m[4]);
        Vec3& frameUp = *reinterpret_cast<Vec3*>(&revivedTransformation.m[8]);
        frameUp = up;
        forward.x = 0.0f;
        forward.y = 1.0f;
        forward.z = 0.0f;
        right.makeOrthonormalBasis(forward, frameUp);           

#if DEDICATED && !defined(_MSC_VER)
         
        revivedTransformation.m[12] -= 0.0f;
        revivedTransformation.m[14] -= 0.0f;
#endif
        revivedTransformation.m[13] -= -1.0f;                  
        setAbsoluteTransformation(revivedTransformation);

        Mat4 inverseTransformation;
        inverseTransformation.setInverse(revivedTransformation);
        Mat4 relativeTransformation;
        relativeTransformation.mult(oldTransformation, inverseTransformation);
        relativeTransformation.m[12] = 0.0f;
        relativeTransformation.m[13] = 0.0f;
        relativeTransformation.m[14] = 0.0f;
        collisionSkeleton->calculateRelativeTransforms(relativeTransformation);

        Mat4 skeletonOffset = Mat4::getIdentity();
        skeletonOffset.m[13] = -1.0f;
        collisionSkeleton->transform(&skeletonOffset, -1);

        delete m_ragDoll;
        m_ragDoll = 0;
    }

    m_helmetTime = 0.0f;
    m_pose = SoldierPose_Prone;
    m_requestedPose = SoldierPose_Prone;
    updateSoldierSpawnPoint(SoldierPose_Prone);
    m_byte37C = true;

    if (m_kit)
    {
        void* const geometry = L::geometry(m_kit);
        if (geometry)
            geometryHandleMessage(geometry, static_cast<TemplateMessage>(47), 0);
    }

    m_animationSystem1P->reset();
    m_animationSystem3P->reset();
    static_cast<SoldierPhysicsNode*>(L::physicsNode(this))->setEnabled(true);
    static_cast<IResponsePhysics*>(L::responsePhysics(this))->setEnabled(true);
    resetPhysics(this, false);

    if (m_dword2D0 != -1)
    {
        IObject* const object = objectManager->getObjectFromGrid(
            static_cast<unsigned int>(m_dword2D0));
        if (object)
            object->destroy(true);
        m_dword2D0 = -1;
    }

    if (m_dword2D4 != -1)
    {
        IObject* const object = objectManager->getObjectFromGrid(
            static_cast<unsigned int>(m_dword2D4));
        if (object)
            object->destroy(true);
        m_dword2D4 = -1;
    }
}

 
Vec3 Soldier::getLowestVisiblePosition() const
{
    Vec3 result;
    result.x = 0.0f;
    result.y = 0.0f;
    result.z = 0.0f;
    if (!m_ragDoll)
    {
        const Vec3& position = getAbsolutePosition();
        float lowestY = position.y;
        result.x = position.x;
        result.z = position.z;
        result.y = lowestY + -1.0f;
    }
    else
    {
        result = m_ragDoll->getLowestVisiblePosition();
    }
    return result;
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub 33:1622 */ { int a[40]; a[0] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
/* RECON: missing 33:36969 _ZThn324_N4dice3hfe5world7Soldier12dropWeaponFxEbRNS0_4Vec3Ei */
/* RECON: missing 33:45440 dice::hfe::world::_GLOBAL__N_Game_Objects_Game_SoldierAnimation.cppJW4FSa::JumpTestPredicator::predicate */
