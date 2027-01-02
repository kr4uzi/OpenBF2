/* RECON: partial 33:797 */ #line 1 "Game/GameLogic/GameLogicCollision.cpp"
 

#include "GameLogicCollision.h"
#include "CollisionProjectionArithmetic.h"
#include "CollisionDirectionArithmetic.h"
#include "CollisionImpactArithmetic.h"
#include "ProjectileCollisionArithmetic.h"
#include "CollisionTypeArithmetic.h"
#include "CollisionFrameArithmetic.h"
#include "../../Platform/X87Compat.h"
#include "ServerGameLogic.h"                        

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <float.h>
#include <string>

#include "../../Core/Ids.h"
#include "../../Core/IBase.h"
#include "../Utility/Vars.h"
#include "../IGameLogic.h"                                 
#include "../Objects/IObject.h"
#include "../Objects/IObjectTemplate.h"
#include "../Objects/IPlayer.h"
#include "../Objects/ObjectLayoutAccess.h"                 
#include "../Objects/Base/SimpleObjectTemplate.h"          
#include "../Objects/GameLogicComp/IArmorGLComp.h"         
#include "../../Physics/IPhysicsNode.h"                    
#include "../../Physics/MaterialManager.h"                 
#include "../../Physics/Material.h"                        
#include "../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"
#include "../GameLogic/Player.h"                           
#include "../../Core/StringUtil.h"
#include "../../Core/Debug.h" // [CHOSEN, not recovered] needed by the removed diagnostic
#include <list>                                            
#include "../../Core/WeakPtr.h"
#include "../Objects/ISoldier.h"                           
#include "../Objects/Projectiles/GenericProjectile.h"      
#include "../../Core/System.h"                             
#include "../../AI/AIInterface/BFKnowledge/BFCollisionHandler.h"    
#include "../../AI/AIDLL/AI/Main/CommonSingletonServer.h"      
#if !DEDICATED
 
#include "../Main/Game.h"                                  
#include "../../Scene/Object/ObjectManager.h"              
#include "../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"    
#include "../../Math/Plane3.h"                             
#include "../Objects/Fx/EffectBundle.h"                    
#include "../Objects/Fx/DecalTemplate.h"                   
#include "../../Geom/DecalSystem/DecalObjectAccess.h"      
#include "../../Sound/NullSound.h"                         
#endif

namespace dice {
namespace hfe {

namespace world { extern IBase* materialManager; }        

namespace world {

 
 
 
Mat4 GameLogicCollision::m_effectTransformation = Mat4::getIdentity();

namespace {
GameLogicCollision::CollisionLog g_collisionLog =
{
    false,         
    true, true,    
    1.0f,          
    true,          
    true, true, true, true,    
    true,          
    true, true,    
    false,         
    0, 0           
};
Vec3 g_vec3C0( 0.0f, 0.0f, 0.0f );                                     

float* const g_soldierTerrainSpeedLimit  = Vars::getFloat("soldier-terrain-speed-limit", 9.1f);
float* const g_damageAngleModChoke       = Vars::getFloat("damage-angle-mod-choke", 0.0f);
float* const g_collisionImpactSpeedLimit = Vars::getFloat("collision-impact-speed-limit", 4.0f);
float* const g_soldierImpactSpeedLimit   = Vars::getFloat("soldier-impact-speed-limit", 10.0f);
float* const g_soldierImpactSpeedLimit2  = Vars::getFloat("soldier-impact-speed-limit-2", 3.0f);
int*   const g_collisionDebugDefaultTerrain = Vars::getInt("collision-debug-default-terrain", 0);
int*   const g_collisionUseModOnSoldier  = Vars::getInt("collision-use-mod-on-soldier", 1);
int*   const g_collisionUseCubicSpeedMod = Vars::getInt("collision-use-cubic-speedmod", 0);

 
 
IArmorGLComp* findArmor(IObject* start)
/* RECON: unverified */ {
    for (IObject* o = start; o; o = o->getParent())
        if (IObjectComponent* c = object_detail::LayoutAccess::armorComponent(o))
            return static_cast<IArmorGLComp*>(c);
    return 0;
}
IPlayerControlObject* findPco(const IObject* start)
/* RECON: unverified */ {
    for (const IObject* o = start; o; o = o->getParent())
        if (void* p = o->queryInterface(IID_IPlayerControlObject))
            return static_cast<IPlayerControlObject*>(p);
    return 0;
}
IPhysicsNode* nodeOf(const IObject* o)
/* RECON: unverified */ {
    return static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(const_cast<IObject*>(o)));
}

 
 
void normaliseIfNeeded(Vec3& v)
/* RECON: unverified */ {
    const float lenSq = v.y * v.y + v.x * v.x + v.z * v.z;
    if (fabsf(lenSq - 1.0f) >= FLT_EPSILON)
    {
        if (fabsf(lenSq) >= FLT_EPSILON)
        {
            const float inv = 1.0f / sqrtf(lenSq);
            v.x *= inv; v.y *= inv; v.z *= inv;
        }
        else
        {
            v.x = 0.0f; v.y = 0.0f; v.z = 0.0f;
        }
    }
}
inline MaterialManager* materials() /* RECON: unverified */ { return static_cast<MaterialManager*>(materialManager); }


#if !DEDICATED
 
 
inline Plane3 collisionPlaneFrom(const Vec3& normal, const Vec3& point)
/* RECON: unverified */ {
    Plane3 plane;
    plane.normal = normal;
    plane.d = -(point.z * normal.z + point.y * normal.y + normal.x * point.x);
    return plane;
}

 
 
 
inline float decalSizeModifier(const IProjectileObject*)
/* RECON: unverified */ {
    return 1.0f;
}
#endif
}




const Mat4& GameLogicCollision::getCollisionEffectTransformation(
    const Vec3& position, const Vec3& up, const Vec3& normal)
/* RECON: different 33:36572 */ {
    m_effectTransformation = Mat4::getIdentity();
#if DEDICATED && !defined(_MSC_VER)
     
    collision_frame_arithmetic::build(m_effectTransformation,up,normal);
     
    const float px=position.x,py=position.y,pz=position.z;
    m_effectTransformation.m[12]=px;
    m_effectTransformation.m[13]=py;
    m_effectTransformation.m[14]=pz;
#else
    const float dot = up.x * normal.x + up.y * normal.y + up.z * normal.z;
    if (!(std::fabs(dot) > 0.99989998f))
    {
        const auto normalize = [](Vec3& v) {
            const float lengthSq = v.x * v.x + v.y * v.y + v.z * v.z;
            if (std::fabs(lengthSq - 1.0f) < FLT_EPSILON) return;
            if (std::fabs(lengthSq) < FLT_EPSILON) v.x = v.y = v.z = 0.0f;
            else
            {
                const float inverse = 1.0f / std::sqrt(lengthSq);
                v.x *= inverse; v.y *= inverse; v.z *= inverse;
            }
        };
        Vec3 y = up;
        normalize(y);
        Vec3 x(normal.y * up.z - normal.z * up.y,
                  normal.z * up.x - normal.x * up.z,
                  normal.x * up.y - normal.y * up.x);
        normalize(x);
        const Vec3 z(x.y * up.z - x.z * up.y,
                        x.z * up.x - x.x * up.z,
                        x.x * up.y - x.y * up.x);
        m_effectTransformation.m[0] = x.x; m_effectTransformation.m[1] = x.y; m_effectTransformation.m[2] = x.z;
        m_effectTransformation.m[4] = y.x; m_effectTransformation.m[5] = y.y; m_effectTransformation.m[6] = y.z;
        m_effectTransformation.m[8] = z.x; m_effectTransformation.m[9] = z.y; m_effectTransformation.m[10] = z.z;
    }
    m_effectTransformation.m[12] = position.x;
    m_effectTransformation.m[13] = position.y;
    m_effectTransformation.m[14] = position.z;
#endif
    return m_effectTransformation;
}

float getMassMod(IObject* other, IObject* self)
/* RECON: different 33:19765 */ {
    float mod = 1.0f;
    IPhysicsNode* nodeOther = nodeOf(other);
    IPhysicsNode* nodeSelf  = nodeOf(self);
    if (nodeOther && nodeSelf && nodeOther->getIsMobile() && nodeSelf->getIsMobile()
        && other->getTemplate()->queryInterface(IID_ISimpleObjectTemplate)
        && self->getTemplate()->queryInterface(IID_ISimpleObjectTemplate))
    {
        IObjectTemplate* rootOther = const_cast<IObjectTemplate*>(getRootParent(other)->getTemplate());
        IObjectTemplate* rootSelf  = const_cast<IObjectTemplate*>(getRootParent(self)->getTemplate());
        SimpleObjectTemplate* simpleOther =
            static_cast<SimpleObjectTemplate*>(rootOther->queryImplementation(CID_SimpleObjectTemplate));    
        SimpleObjectTemplate* simpleSelf =
            static_cast<SimpleObjectTemplate*>(rootSelf->queryImplementation(CID_SimpleObjectTemplate));
#if DEDICATED && !defined(_MSC_VER)
        const float massOther=((float)((simpleOther->m_mass)));  
#else
        const float massOther = simpleOther->m_mass;                                    
#endif
        const float massSelf  = self->getTemplate()->getClassID() == CID_SoldierTemplate
                              ? 200.0f : simpleSelf->m_mass;
#if DEDICATED && !defined(_MSC_VER)
        return collision_impact_arithmetic::massModifier(massOther,massSelf);
#else
        if (massSelf > 0.0f)
        {
            float ratio = massOther / massSelf;
            if (ratio > 3.0f)
                ratio = 3.0f;
            if (ratio <= 0.3f)
                return 0.3f;
            return ratio;
        }
#endif
    }
    return mod;
}

 
 
 
#if DEDICATED
void GameLogicCollision::doImpact(int, int, MaterialCollisionType, const Vec3&, const Vec3&,
                                  const Vec3&, IObject*, IObject*, IProjectileObject*,
                                  CollisionFaceInfo*, Vec3, bool)
{
    char stackSpace[0x188];
    if (reinterpret_cast<unsigned int>(stackSpace) == 0)
        return;
}
#else
 
void GameLogicCollision::doImpact(int materialA, int materialB, MaterialCollisionType collisionType,
                                  const Vec3& position, const Vec3& normal, const Vec3& direction,
                                  IObject* objectA, IObject* objectB, IProjectileObject* projectile,
                                  CollisionFaceInfo* face, Vec3 effectRotation, bool ignoreUnderWater)
/* RECON: unverified */ {
    (void)objectA;                          

    if (isDedicated())
        return;

     
     
    bool playEffect = true;
    if (!ignoreUnderWater && projectile)
    {
         
         
         
        playEffect = static_cast<GenericProjectile*>(projectile)->getUnderWater() <= 0.1f;
    }

     
    float cameraFar;
    objectManager->getCameraInfo(&m_effectTransformation, &cameraFar, 0);              
    const float dx = position.x - m_effectTransformation.m[12];
    const float dy = position.y - m_effectTransformation.m[13];
    const float dz = position.z - m_effectTransformation.m[14];
     
     
    if (cameraFar * cameraFar < dz * dz + dy * dy + dx * dx)
        return;

     
    MaterialManager* const manager = materials();
    ISound* const sound = static_cast<ISound*>(manager->getSound(
        static_cast<unsigned int>(materialA), static_cast<unsigned int>(materialB),
        static_cast<int>(collisionType), true));                                
    if (sound && playEffect)
    {
        sound->setSoundFlags(1);                                                
        Vec3 at;
        at.x = normal.x * 0.050000001f + position.x;
        at.y = normal.y * 0.050000001f + position.y;
        at.z = normal.z * 0.050000001f + position.z;    
        sound->playAt(at, 1);                           
    }

     
     
    IObjectTemplate* const effectTemplate = static_cast<IObjectTemplate*>(manager->getEffectTemplate(
        static_cast<unsigned int>(materialA), static_cast<unsigned int>(materialB),
        static_cast<int>(collisionType)));                                      
    IObjectTemplate* decalTemplate = static_cast<IObjectTemplate*>(manager->getDecalTemplate(
        static_cast<unsigned int>(materialA), static_cast<unsigned int>(materialB),
        static_cast<int>(collisionType)));                                      
    if (decalTemplate || effectTemplate)
        getCollisionEffectTransformation(position, normal, direction);          

     
     
     
    if (sqrtf(effectRotation.z * effectRotation.z + effectRotation.y * effectRotation.y
              + effectRotation.x * effectRotation.x) > 0.0f)
    {
        Mat4 rotation = Mat4::getIdentity();                                    
         
         
        setRotationZXY(rotation, -effectRotation.z, -effectRotation.y, -effectRotation.x);
        const Mat4 current = m_effectTransformation;                            
        m_effectTransformation.mult(current, rotation);                         
    }

     
    if (playEffect)
        playCollisionEffect(effectTemplate, m_effectTransformation);            

     
    if (!decalTemplate)
    {
         
         
         
         
        static bool mhrDebugForceTemplate = false;
        if (!mhrDebugForceTemplate)
            return;
         
        decalTemplate = objectTemplateManager->getTemplate(std::string("decal_mexp_default"));    
        if (!decalTemplate)
            return;
    }
    if (!playEffect)
        return;

    float decalScale = 1.0f;                                                    
    if (projectile)
        decalScale = decalSizeModifier(projectile);                             

    void* decalObject;
    void* collisionMesh;
    CollisionFaceInfo* decalFace;
    if (objectB)
    {
        if (!face)
            return;
        if (!objectB->getDecalObject())                                         
            return;
        decalObject   = objectB->getDecalObject();                              
        collisionMesh = object_detail::LayoutAccess::collisionMesh(objectB);    
        decalFace     = face;
    }
    else
    {
        if (!gameLogic->getGroundDecalObject())                                 
            return;
         
         
         
        decalObject   = gameLogic->getGroundDecalObject();
        collisionMesh = 0;
        decalFace     = 0;
    }
     
     
    geom::decal_object::add(decalObject, &m_effectTransformation,
                            static_cast<DecalTemplate*>(decalTemplate)->m_decal, decalScale,
                            collisionMesh, decalFace);                          
}
#endif

 
 
 
#if DEDICATED
IObject* GameLogicCollision::playCollisionEffect(Vec3, const IObjectTemplate*, Vec3, Vec3)
{
    return 0;                                                                   
}

IObject* GameLogicCollision::playCollisionEffect(const IObjectTemplate*, const Mat4&)
{
    char stackSpace[0x10];
    if (reinterpret_cast<unsigned int>(stackSpace) == 0)
        return 0;
    return 0;
}
#else
 
IObject* GameLogicCollision::playCollisionEffect(Vec3 position, const IObjectTemplate* effectTemplate,
                                                 Vec3 up, Vec3 normal)
/* RECON: unverified */ {
    if (isDedicated())
        return 0;
    return playCollisionEffect(effectTemplate,
                               getCollisionEffectTransformation(position, up, normal));
}

IObject* GameLogicCollision::playCollisionEffect(const IObjectTemplate* effectTemplate,
                                                 const Mat4& transform)
/* RECON: unverified */ {
    if (isDedicated())
        return 0;
    if (!effectTemplate)
        return 0;
    IObject* const effect = effectTemplate->createObject();                    
    if (!effect)
        return 0;

     
     
     
    if (effect->getTemplate()->getClassID() == CID_EffectBundleTemplate
        || effect->getTemplate()->getClassID() == CID_GroundEffectBundleTemplate)
    {
        const Vec3 up( transform.m[4],  transform.m[5],  transform.m[6] );    
        const Vec3 point( transform.m[12], transform.m[13], transform.m[14] );   
        const Plane3 plane = collisionPlaneFrom(up, point);
        static_cast<EffectBundle*>(effect)->setCollisionPlane(plane);
    }

    if (effect->getParent())                                                    
        effect->setRelativeTransformation(transform);                           
    else
        effect->setAbsoluteTransformation(transform);                           
    effect->init();                                                             
    effect->handleMessage(static_cast<TemplateMessage>(0), 0, false);           
    return effect;
}
#endif

bool GameLogicCollision::calculateCollisionType(const Vec3& speed, const Vec3& normal, int materialA,
                                                int materialB, float& out)
/* RECON: different 33:12952 */ {
    Material* a = materials()->getMaterialPtr(materialA);                    
    Material* b = materials()->getMaterialPtr(materialB);
    if (!a)
        a = materials()->getMaterialPtr(0);
    if (!b)
        b = materials()->getMaterialPtr(0);
    const float hardnessA = a->getProjectileCollisionHardness();               
    const float hardness  = b->getProjectileCollisionHardness() * hardnessA;
    if (
#if DEDICATED && !defined(_MSC_VER)
        !(((hardness))>((0)))
#else
        hardness <= 0.0f
#endif
    )
    {
        out = 0.1f;
        return false;
    }
#if DEDICATED && !defined(_MSC_VER)
    const __typeof__(collision_type_arithmetic::arguments(speed, normal, hardness)) arguments = collision_type_arithmetic::arguments(speed, normal, hardness);
    const float d = arguments.incidence;
    out = arguments.output;
     
    const float cosine = cosf(arguments.angle);
    return !((cosine)!=(cosine)) && !(((d))!=((d))) && cosine >= (d);
#else
    const float d = -(normal.y * speed.y + normal.x * speed.x + normal.z * speed.z);
    const float v = sqrtf(1.0f - d * d) * hardness;
    out = v;
    return cosf((1.0f - v) * 1.5707964f) >= d;
#endif
}

void GameLogicCollision::getAttackPlayer(const IObject* other, const IObject* self, const Vec3& speed,
                                         IPlayer*& player, int& team)
/* RECON: different 33:50096 */ {
    IPlayerControlObject* pco = findPco(other);
    if (!pco)
        return;
    player = pco->getOccupingPlayer();                                         
    if (!player)
        return;
    team = getPlayer(player)->getTeam();                                       
    IPlayerControlObject* selfPco = findPco(self);
    if (!selfPco || selfPco->getTeam() != team)                                
        return;
    IPhysicsNode* nodeOther = nodeOf(other);
    if (!nodeOther)
        return;
    IPhysicsNode* nodeSelf = nodeOf(self);
    if (!nodeSelf)
        return;
    const Vec3 vSelf  = nodeSelf->getPositionalSpeed();                        
    const Vec3 vOther = nodeOther->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
    if(collision_projection_arithmetic::selfProjectionFaster(vSelf,vOther,speed))
#else
    const float sx = speed.x, sy = speed.y, sz = speed.z;
    const float lenSq = sy * sy + sx * sx + sz * sz;

     
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    if (fabsf(lenSq) > FLT_EPSILON)
    {
        const float k = (vSelf.x * sx + vSelf.y * sy + vSelf.z * sz) / lenSq;
        px = sx * k; py = sy * k; pz = k * sz;
    }
     
    float qx = 0.0f, qy = 0.0f, qz = 0.0f;
    const float lenSq2 = sy * sy + sx * sx + sz * sz;
    if (fabsf(lenSq2) > FLT_EPSILON)
    {
        const float k = (vOther.x * sx + vOther.y * sy + vOther.z * sz) / lenSq2;
        qx = sx * k; qy = sy * k; qz = speed.z * k;
    }
    if (sqrtf(px * px + py * py + pz * pz) > sqrtf(qx * qx + qy * qy + qz * qz))
#endif
    {
        player = 0;
        team = -1;
    }
}



void GameLogicCollision::serverHandleCollisionLandOrWater(IObject* other, IObject* self,
                                                          const Vec3& speed, const Vec3& normal,
                                                          const Vec3& relative, int surfaceMaterial,
                                                          int ownMaterial)
/* RECON: different 33:60494 */ {
    IArmorGLComp* armor = findArmor(self);
    if (!armor)
        return;

#if DEDICATED && !defined(_MSC_VER)
    const Vec3 dir=collision_direction_arithmetic::normal(speed,false);
    const Vec3 n=collision_direction_arithmetic::normal(normal,false);
    const float cosA=collision_impact_arithmetic::incidence(dir,n);
    const float v=collision_impact_arithmetic::speed(speed);
#else
    Vec3 dir = speed;
    normaliseIfNeeded(dir);
    Vec3 n = normal;
    normaliseIfNeeded(n);
    const float cosA = fabsf(dir.y * n.y + dir.x * n.x + dir.z * n.z);
    const float v = sqrtf(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z);
#endif
    IObject* root = getRootParent(self);

    const bool soldier = self->getTemplate()->getClassID() == CID_SoldierTemplate;
    if (soldier && *g_soldierTerrainSpeedLimit > v)
        return;

    int mat = surfaceMaterial;
    if (*g_collisionDebugDefaultTerrain > 0 && surfaceMaterial == 0)
        mat = 3;
    if (Material* m = materials()->getMaterialPtr(mat))                        
        m->getHasWaterPhysics();                                               

    Vec3 hitDir( 0.0f, 0.0f, 0.0f );
    Vec3 contact;
    {
        const Vec3& pos = self->getAbsolutePosition();                         
#if DEDICATED && !defined(_MSC_VER)
        contact=collision_direction_arithmetic::contact(relative,pos);
#else
        contact.x = relative.x + pos.x;
        contact.y = relative.y + pos.y;
        contact.z = relative.z + pos.z;
#endif
    }
     
    doImpact(mat, ownMaterial, static_cast<MaterialCollisionType>(0), contact, normal, dir, other,
             self, 0, 0, hitDir, false);

#if DEDICATED && !defined(_MSC_VER)
     
     
    const float angle=collision_impact_arithmetic::angle(armor->getAngleMod(),cosA);
    const bool damageSoldier=self->getTemplate()->getClassID()==CID_SoldierTemplate;
    const float speedTerm=damageSoldier?collision_impact_arithmetic::speedTerm(v,*g_soldierTerrainSpeedLimit,true)
                                      :collision_impact_arithmetic::speedTerm(v,0,false);
#else
    float angle = armor->getAngleMod();                                        
    if (angle <= cosA)
        angle = cosA;
    const float speedTerm = self->getTemplate()->getClassID() == CID_SoldierTemplate
                          ? (v - *g_soldierTerrainSpeedLimit) * v
                          : v * v;
#endif
    const float damageMod = materials()->getDamageMod(mat, ownMaterial);       
#if DEDICATED && !defined(_MSC_VER)
    const float damage=collision_impact_arithmetic::damage(damageMod,angle,speedTerm);
#else
    const float damage = damageMod * (angle * speedTerm);
#endif
    g_collisionLog.report(GLCT_LandOrWater, self, other, ownMaterial, mat, damage, 0.0f, angle,
                          speedTerm, damageMod, 0.0f);
    hitDir = dir;
    {
        const Vec3& pos = self->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        contact=collision_direction_arithmetic::contact(relative,pos,true);
#else
        contact.x = relative.x + pos.x;
        contact.y = relative.y + pos.y;
        contact.z = relative.z + pos.z;
#endif
    }
    gameLogic->giveDamage(root, damage, 0, 0, 0, -1, 0, 0, contact, hitDir, mat, false, true, false);    
}

 
 
void GameLogicCollision::serverHandleCollisionObjectVsObject(IObject* other, IObject* self,
                                                             const Vec3& speed, const Vec3& normal,
                                                             const Vec3& relative, int otherMaterial,
                                                             int ownMaterial)
/* RECON: different 33:28021 */ {
    if (other->getTemplate()->getClassID() == CID_SoldierTemplate)
        return;
    if (self->getTemplate()->getClassID() == CID_SoldierTemplate)
    {
        serverHandleCollisionObjectVsSoldier(other, self, speed, normal, relative, otherMaterial,
                                             ownMaterial);
        return;
    }

    Vec3 dir = speed;
#if DEDICATED && !defined(_MSC_VER)
    dir=collision_direction_arithmetic::normal(speed,false);  
    Vec3 n=collision_direction_arithmetic::normal(normal,false);  
    const float cosA=collision_impact_arithmetic::incidence(dir,n);
    float excess=collision_impact_arithmetic::excessSpeed(speed,*g_collisionImpactSpeedLimit);
#else
    normaliseIfNeeded(dir);
    Vec3 n = normal;
    normaliseIfNeeded(n);
    const float cosA = fabsf(dir.y * n.y + dir.x * n.x + dir.z * n.z);
    float excess = sqrtf(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z)
                 - *g_collisionImpactSpeedLimit;
    if (excess <= 0.0f)
        excess = 0.0f;
#endif

    IObject* rootSelf = getRootParent(self);
    if (getRootParent(other) == rootSelf)
        return;

#if DEDICATED && !defined(_MSC_VER)
    (void)findArmor(other);  
#endif
    IArmorGLComp* armor = findArmor(self);
    if (armor)
    {
        IPlayer* player = 0;
        int team = -1;
        getAttackPlayer(other, self, speed, player, team);
        const float notProjectile =
            (other->queryInterface(IID_IProjectileObject) || self->queryInterface(IID_IProjectileObject)
             || other->queryInterface(IID_IParticle)) ? 0.0f : 1.0f;
#if DEDICATED && !defined(_MSC_VER)
        const float cos2=((float)((((cosA))*((cosA)))));  
#else
        const float cos2 = cosA * cosA;
#endif
        const float speedMod = armor->getSpeedMod();                           
#if DEDICATED && !defined(_MSC_VER)
        const float speedTerm=collision_impact_arithmetic::objectSpeedTerm(excess,speedMod,*g_collisionUseCubicSpeedMod!=0);
#else
        const float speedTerm = speedMod * (*g_collisionUseCubicSpeedMod ? excess * excess * excess
                                                                      : excess * excess);
#endif
        const float massMod = getMassMod(other, self);
        const float damageMod = materials()->getDamageMod(otherMaterial, ownMaterial);    
#if DEDICATED && !defined(_MSC_VER)
        const float damage=collision_impact_arithmetic::objectDamage(damageMod,notProjectile,cos2,speedTerm,massMod);
#else
        const float damage = damageMod * (notProjectile * cos2 * speedTerm * massMod);
#endif
        g_collisionLog.report(GLCT_ObjectVsObject, self, other, ownMaterial, otherMaterial, damage,
                              notProjectile, cos2, speedTerm, damageMod, massMod);

        Vec3 hitDir( 0.0f, 0.0f, 0.0f );
        Vec3 contact;
        {
            const Vec3& pos = self->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
            contact=collision_direction_arithmetic::contact(relative,pos);
#else
            contact.x = relative.x + pos.x;
            contact.y = relative.y + pos.y;
            contact.z = relative.z + pos.z;
#endif
        }
         
        doImpact(otherMaterial, ownMaterial, static_cast<MaterialCollisionType>(0), contact, normal,
                 dir, other, self, 0, 0, hitDir, false);

        hitDir = dir;
        {
            const Vec3& pos = self->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
            contact=collision_direction_arithmetic::contact(relative,pos,true);  
#else
            contact.x = relative.x + pos.x;
            contact.y = relative.y + pos.y;
            contact.z = relative.z + pos.z;
#endif
        }
        IObject* target = armor->getObject();                                  
        gameLogic->giveDamage(target, damage, player, 0, other, team, 0, 0, contact, hitDir,
                              ownMaterial, true, true, false);                 
    }
    else
    {
        Vec3 hitDir( 0.0f, 0.0f, 0.0f );
        Vec3 contact;
        const Vec3& pos = self->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        contact=collision_direction_arithmetic::contact(relative,pos);
#else
        contact.x = relative.x + pos.x;
        contact.y = relative.y + pos.y;
        contact.z = relative.z + pos.z;
#endif
         
        doImpact(otherMaterial, ownMaterial, static_cast<MaterialCollisionType>(0), contact, normal,
                 dir, other, self, 0, 0, hitDir, false);
    }
}

 
 
 
void GameLogicCollision::serverHandleCollisionObjectVsSoldier(IObject* other, IObject* self,
                                                              const Vec3& speed, const Vec3& normal,
                                                              const Vec3& relative, int otherMaterial,
                                                              int ownMaterial)
/* RECON: different 33:38779 */ {
    Vec3 dir = speed;
#if DEDICATED && !defined(_MSC_VER)
    dir=collision_direction_arithmetic::normal(speed,false,true);  
    Vec3 n=collision_direction_arithmetic::normal(normal,true,true);  
    const float v=collision_impact_arithmetic::speed(speed);  
#else
    normaliseIfNeeded(dir);
    Vec3 n = normal;
    normaliseIfNeeded(n);
    const float v = sqrtf(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z);
#endif

    Material* material = materials()->getMaterialPtr(otherMaterial);           
    const bool deadly = otherMaterial == 666 || (material && material->getIsBarbwire());    

    IPhysicsNode* nodeOther = nodeOf(other);
    IPhysicsNode* nodeSelf  = nodeOf(self);
    float limit;
    if (nodeOther && nodeSelf && nodeOther->getIsMobile())                     
    {
        const Vec3& vo = nodeOther->getPositionalSpeed();                      
#if DEDICATED && !defined(_MSC_VER)
        const float otherSq=((float)(collision_impact_arithmetic::squaredSpeed(vo)));  
#else
        const float otherSq = vo.x * vo.x + vo.y * vo.y + vo.z * vo.z;
#endif
        const Vec3& vs = nodeSelf->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
        limit=collision_impact_arithmetic::overtakes(otherSq,vs)?*g_soldierImpactSpeedLimit2:*g_soldierImpactSpeedLimit;
#else
        limit = otherSq > vs.x * vs.x + vs.y * vs.y + vs.z * vs.z ? *g_soldierImpactSpeedLimit2
                                                                   : *g_soldierImpactSpeedLimit;
#endif
    }
    else
        limit = *g_soldierImpactSpeedLimit;

#if DEDICATED && !defined(_MSC_VER)
    limit=((float)((limit)));  
    if ((((limit))>((v))) && !deadly)
#else
    if (!(limit <= v || deadly))
#endif
        return;

    IPlayer* player = 0;
    int team = -1;
    getAttackPlayer(other, self, speed, player, team);
    IArmorGLComp* armor = findArmor(self);

    float speedTerm = 1.0f;
    if (otherMaterial != 666)
#if DEDICATED && !defined(_MSC_VER)
        speedTerm=collision_impact_arithmetic::speedTerm(v,limit,true);  
#else
        speedTerm = (v - limit) * v;
#endif
    const float massMod = getMassMod(other, self);
    float matMod;
    if (*g_collisionUseModOnSoldier || otherMaterial == 666)
        matMod = materials()->getDamageMod(otherMaterial, ownMaterial);        
    else
        matMod = 1.0f;
#if DEDICATED && !defined(_MSC_VER)
    const float damage=collision_impact_arithmetic::soldierDamage(speedTerm,massMod,matMod);
#else
    const float damage = speedTerm * massMod * matMod;
#endif
    g_collisionLog.report(GLCT_ObjectVsSoldier, self, other, ownMaterial, otherMaterial, damage, 1.0f,
                          1.0f, speedTerm, matMod, massMod);

    Vec3 hitDir( 0.0f, 0.0f, 0.0f );
    Vec3 contact;
    {
        const Vec3& pos = self->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
        contact=collision_direction_arithmetic::contact(relative,pos);
#else
        contact.x = relative.x + pos.x;
        contact.y = relative.y + pos.y;
        contact.z = relative.z + pos.z;
#endif
    }
     
    doImpact(otherMaterial, ownMaterial, static_cast<MaterialCollisionType>(0), contact, normal, dir,
             other, self, 0, 0, hitDir, false);

    if (other->queryInterface(IID_IProjectileObject))
        return;
    if (self->queryInterface(IID_IProjectileObject))
        return;
    Vec3 zero( 0.0f, 0.0f, 0.0f );
    IObject* target = armor->getObject();                                      
                                                                               
    gameLogic->giveDamage(target, damage, player, 0, other, team, 0, 0, zero, dir, ownMaterial,
                          true, true, false);                                  
}

 
 
 
void GameLogicCollision::CollisionLog::report(GLCollisionType type, IObject* self, IObject* other, // [CHOSEN, not recovered] moved here for register state, parameter names guessed
                                              int ownMaterial, int otherMaterial, float total, // [CHOSEN, not recovered] parameter names guessed
                                              float constant, float angle, float speed, float material, // [CHOSEN, not recovered] parameter names guessed
                                              float mass) // [CHOSEN, not recovered] parameter name guessed
{
    if (!enabled)
        return;
    if (!enableType1 && type == 1) return;
    if (!enableType2 && type == 2) return;
    if (!enableType3 && type == 3) return;
    if (!enableType4 && type == 4) return;
    if (suppressRepeats && lastOwnMaterial == otherMaterial && lastOtherMaterial == ownMaterial) // [CHOSEN, not recovered] offsets proven, header's member names look swapped
        return;
    lastOwnMaterial = otherMaterial; // [CHOSEN, not recovered] offset proven, member name looks swapped
    lastOtherMaterial = ownMaterial; // [CHOSEN, not recovered] offset proven, member name looks swapped
    if (minDamage > total)
    {
        if (!(total == -1.0f || (showZeroDamage && total == 0.0f)))
            return;
    }

    const std::string otherName = other && showObjectNames ? other->getTemplate()->getName() : ""; // [CHOSEN, not recovered] local name and const guessed
    const std::string selfName = self && showObjectNames ? self->getTemplate()->getName() : ""; // [CHOSEN, not recovered] local name and const guessed
    const std::string rootName = // [CHOSEN, not recovered] local name and const guessed
        self && showObjectNames ? getRootParent(self)->getTemplate()->getName() : "";

    const std::string otherMaterialName = // [CHOSEN, not recovered] local name and const guessed
        showMaterialNames && materials()->getMaterialById(otherMaterial)
            ? materials()->getMaterialById(otherMaterial)->getName()
            : formatString("%d", otherMaterial);
    const std::string ownMaterialName = // [CHOSEN, not recovered] local name and const guessed
        showMaterialNames && materials()->getMaterialById(ownMaterial)
            ? materials()->getMaterialById(ownMaterial)->getName()
            : formatString("%d", ownMaterial);

    const std::string attacked = formatString("%s[m:%s] attacked %s[m:%s]", otherName.c_str(), // [CHOSEN, not recovered] local name and const guessed
                                              otherMaterialName.c_str(), selfName.c_str(),
                                              ownMaterialName.c_str());
    const std::string damage = // [CHOSEN, not recovered] local name and const guessed
        detailed ? formatString("%s takes damage(total/constant/angle/speed/mat/mass): "
                                "%.2f/%.2f/%.2f/%.2f/%.2f/%.2f",
                                rootName.c_str(), total, constant, angle, speed, material, mass)
                 : formatString("%s takes damage: %f", selfName.c_str(), total);
    BF_ASSERT(!attacked.empty() && !damage.empty()); // [CHOSEN, not recovered] removed diagnostic, text guessed
}

void GameLogicCollision::doProjectileImpact(int materialA, int materialB,
                                            MaterialCollisionType collisionType,
                                            const Vec3& contact, const Vec3& normal,
                                            const Vec3& direction,
                                            IProjectileObject* proj, IObject* projectile,
                                            IObject* hitObject, IArmorGLComp* armor, bool damaged,
                                            CollisionFaceInfo* face)
/* RECON: different 33:55907 */ {
    (void)armor;
    (void)damaged;
    Vec3 unused( 0.0f, 0.0f, 0.0f );
    doImpact(materialA, materialB, collisionType, contact, normal, direction,
             projectile, hitObject, proj, face, unused, false);
}

 
 
 
 
bool GameLogicCollision::serverHandleCollisionForProjectile(IObject* projectile, IObject* hitObject,
                                                            const Vec3& velocity, const Vec3& normal,
                                                            const Vec3& collisionOffset,
                                                            int materialA, int materialB,
                                                            CollisionFaceInfo* faceA,
                                                            CollisionFaceInfo* faceB)
/* RECON: different 33:29594 */ {
#if DEDICATED && !defined(_MSC_VER)
#include "ProjectileCollision.inl"
#else
    (void)faceA;                      
    bool damaged = false;

    Vec3 unitVelocity = velocity;
    normaliseIfNeeded(unitVelocity);

     
    const float impactCos = -(normal.x * unitVelocity.x
                            + normal.y * unitVelocity.y
                            + normal.z * unitVelocity.z);

    const float speed = sqrtf(velocity.x * velocity.x
                            + velocity.y * velocity.y
                            + velocity.z * velocity.z);

     
    bool playImpact = (velocity.x * normal.x + velocity.y * normal.y + velocity.z * normal.z) < -0.5f
                   || speed > 10.0f;

    IObject* const root = getRootParent(projectile);
    IProjectileObject* proj = 0;
    if (root)
        proj = static_cast<IProjectileObject*>(root->queryInterface(IID_IProjectileObject));
     
     
    GenericProjectile* const gp = static_cast<GenericProjectile*>(proj);

     
    Vec3 contact;
    {
        const Vec3& rootPos = root->getAbsolutePosition();
        contact.x = collisionOffset.x + rootPos.x;
        contact.y = collisionOffset.y + rootPos.y;
        contact.z = collisionOffset.z + rootPos.z;
    }

    const unsigned int tick = WorldPref::getTickCount();
    if (static_cast<int>(tick - gp->getPlayedImpactEffectAtTick()) <= 10)      
        playImpact = false;

     
     
     
    float ricochetFraction = 0.0f;
    int collisionType = 1;
    if ((hitObject && hitObject != projectile) || gp->getMinDetonationSpeed() <= speed)    
    {
        collisionType = gp->getDefaultCollisionType(materialB);                           
        if (!collisionType)
        {
             
             
             
            collisionType = calculateCollisionType(normal, unitVelocity, materialA, materialB,
                                                   ricochetFraction) ? 1 : 0;
        }
    }

    if (hitObject)
    {
        IArmorGLComp* const armor = findArmor(hitObject);
        if (armor)
        {
            if (root == getRootParent(hitObject))
                return false;                         

            const float baseDamage = gp->getDamage(contact);                              

            float angle = armor->getAngleMod();                                           
            if (angle <= impactCos)
                angle = impactCos;
            float t = angle + 0.44999999f;
            if (t > 1.0f)
                t = 1.0f;
            const float angleTerm = 1.0f - (1.0f - t * t) * (*g_damageAngleModChoke);

            const float damage =
                materials()->getDamageMod(materialA, materialB) * (angleTerm * baseDamage);   

            if (damage > 0.0099999998f)
            {
                 
                const bool canTK          = gp->canTK();                                  
                const Vec3 startPos       = gp->getStartPos();                            
                IObject* launcherVehicle  = gp->getLauncherVehicle();                     
                IObject* launcherWeapon   = gp->getLauncherWeapon();                      
                const int team            = gp->getTeam();                                
                std::list<WeakPtr<IPlayer> >* assists = gp->getAssistPlayers();           
                IPlayer* const owner      = gp->getPlayer();                              

                damaged = gameLogic->giveDamage(armor->getObject(), damage, owner, assists,
                                                projectile, team, launcherWeapon, launcherVehicle,
                                                startPos, unitVelocity, materialB,
                                                true, canTK, false);                      
            }
        }

        if (playImpact)
        {
            gp->setPlayedImpactEffectAtTick(tick);                                        
            doProjectileImpact(materialA, materialB,
                               static_cast<MaterialCollisionType>(collisionType),
                               contact, normal, unitVelocity,
                               proj, projectile, hitObject, armor, damaged, faceB);
        }

         
        if (ai::IBFCollisionHandler* const collision = static_cast<ai::IBFCollisionHandler*>(
                ai::CommonSingletonServer::m_iBFCollisionHandler))
            collision->handleCollision(projectile, hitObject, contact);
    }
    else
    {
        if (playImpact)
        {
            gp->setPlayedImpactEffectAtTick(tick);
             
             
            doProjectileImpact(materialA, materialB,
                               static_cast<MaterialCollisionType>(collisionType),
                               contact, normal, unitVelocity,
                               proj, projectile, 0, 0, false, faceB);
        }

         
         
        if (ai::IBFCollisionHandler* const collision = static_cast<ai::IBFCollisionHandler*>(
                ai::CommonSingletonServer::m_iBFCollisionHandler))
        {
            IPlayer* const owner = gp->getPlayer();                                      
            collision->handleProjectileMiss(owner ? owner->getId() : -1, projectile,
                                            projectile->getObjectId(), contact);
        }
    }

     
     
     
    if (collisionType)
    {
        if (collisionType == 1)
            gp->ricochet(collisionOffset, velocity, normal, 1.0f - ricochetFraction);     
    }
    else
    {
        gp->penetrate(hitObject, collisionOffset, materialA, materialB,
                      1.0f - ricochetFraction);                                           
    }

     
     
     
     
    IPlayer* const owner = getPlayer(gp->getPlayer());

    IArmorGLComp* const hitArmor = hitObject ? findArmor(hitObject) : 0;
    if (hitArmor && owner && damaged)
    {
        IPlayerControlObject* const pco = findPco(getRootParent(hitArmor->getObject()));   
        if (pco)
        {
             
             
            if (pco->getTeam() == owner->getTeam() || !pco->getTeam())                     
                damaged = false;

            IObject* const hitRoot = getRootParent(hitObject);
            if (hitRoot)
            {
                ISoldier* const soldier =
                    static_cast<ISoldier*>(hitRoot->queryInterface(IID_ISoldier));
                if (soldier)
                {
                    IPlayer* const victim = soldier->getOccupingPlayer();                  
                    if (victim)
                    {
                        if (!victim->getIsAlive())                                         
                            return false;
                        if (victim->getIsManDown()                                         
                            && victim->getManDownAtTick() != WorldPref::getTickCount())     
                        {
                            return false;
                        }
                    }
                }
            }
        }
    }

    return damaged;
#endif
}

 
 
 
bool GameLogicCollision::serverHandleCollisionForReplenisher(bool isHeal, IObject* projectile,
                                                              IObject* hitObject,
                                                              const Vec3& velocity,
                                                              const Vec3& normal,
                                                              const Vec3& collisionOffset,
                                                              int materialA, int materialB)
/* RECON: different 33:47022 */ {
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 unitVelocity=collision_direction_arithmetic::normal(velocity);
#else
    Vec3 unitVelocity = velocity;
    normaliseIfNeeded(unitVelocity);
#endif

    IObject* const projectileRoot = getRootParent(projectile);
    IProjectileObject* proj = 0;
    if (projectileRoot)
        proj = static_cast<IProjectileObject*>(projectileRoot->queryInterface(IID_IProjectileObject));
    GenericProjectile* const gp = static_cast<GenericProjectile*>(proj);

    Vec3 contact;
    const Vec3& projectilePosition = projectileRoot->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
    contact=collision_direction_arithmetic::contact(collisionOffset,projectilePosition);
#else
    contact.x = projectilePosition.x + collisionOffset.x;
    contact.y = projectilePosition.y + collisionOffset.y;
    contact.z = projectilePosition.z + collisionOffset.z;
#endif

    bool handled = false;
    IArmorGLComp* const armor = hitObject ? findArmor(hitObject) : 0;
    if (armor)
    {
        if (projectileRoot == getRootParent(hitObject))
            return false;

        const float amount = gp->getHealEffect(contact);
        if (amount > 0.0099999998f)
        {
#if DEDICATED && !defined(_MSC_VER)
             
             
            IGameLogic* const logic=gameLogic;
            IPlayer* const player=gp->getPlayer();
            IObject* const target=armor->getObject();
            if(isHeal)handled=logic->heal(target,amount,player,materialA,materialB,0,false,false);
            else handled=logic->replenishAmmo(target,amount,player,materialA,materialB,0,false);
#else
            if (isHeal)
                handled = gameLogic->heal(armor->getObject(), amount, gp->getPlayer(),
                                          materialA, materialB, 0, false, false);
            else
                handled = gameLogic->replenishAmmo(armor->getObject(), amount, gp->getPlayer(),
                                                   materialA, materialB, 0, false);
#endif
        }
    }

    const Vec3 zero( 0.0f, 0.0f, 0.0f );
    doImpact(materialA, materialB, static_cast<MaterialCollisionType>(handled ? 0 : 1),
             contact, normal, unitVelocity, projectile, hitObject, 0, 0, zero, false);

    if (handled)
    {
        gp->penetrate(hitObject, collisionOffset, materialA, materialB, 1.0f);
        return true;
    }
    return gp->ricochet(collisionOffset, velocity, normal, 0.0f);
}

 
 
 
 
 
bool GameLogicCollision::serverHandleCollisionForResurrecter(IObject* projectile,
                                                              IObject* hitObject,
                                                              float resurrectDamage,
                                                              float restoreHP,
                                                              const Vec3& velocity,
                                                              const Vec3& normal,
                                                              const Vec3& collisionOffset,
                                                              int materialA, int materialB)
/* RECON: different 33:61939 */ {
#if DEDICATED && !defined(_MSC_VER)
    const Vec3 unitVelocity=collision_direction_arithmetic::normal(velocity);
#else
    Vec3 unitVelocity = velocity;
    normaliseIfNeeded(unitVelocity);
#endif

    IObject* const projectileRoot = getRootParent(projectile);
    IProjectileObject* proj = 0;
    if (projectileRoot)
        proj = static_cast<IProjectileObject*>(projectileRoot->queryInterface(IID_IProjectileObject));
    GenericProjectile* const gp = static_cast<GenericProjectile*>(proj);

    Vec3 contact;
    const Vec3& projectilePosition = projectileRoot->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
    contact=collision_direction_arithmetic::contact(collisionOffset,projectilePosition);
#else
    contact.x = projectilePosition.x + collisionOffset.x;
    contact.y = projectilePosition.y + collisionOffset.y;
    contact.z = projectilePosition.z + collisionOffset.z;
#endif

    bool handled = false;
    IArmorGLComp* const armor = hitObject ? findArmor(hitObject) : 0;
    if (armor)
    {
        if (projectileRoot == getRootParent(hitObject))
            return false;

        const float amount = gp->getDamage(contact);
        if (amount > 0.0099999998f)
        {
#if DEDICATED && !defined(_MSC_VER)
             
            ServerGameLogic* const logic=static_cast<ServerGameLogic*>(gameLogic);
            IPlayer* const player=gp->getPlayer();
            IObject* const target=armor->getObject();
            handled=logic->resurrect(proj,target,amount,resurrectDamage,restoreHP,player,materialA,materialB);
#else
            handled = static_cast<ServerGameLogic*>(gameLogic)->resurrect(
                proj, armor->getObject(), amount, resurrectDamage, restoreHP, gp->getPlayer(),
                materialA, materialB);
#endif
        }
    }

    const Vec3 zero( 0.0f, 0.0f, 0.0f );
    doImpact(materialA, materialB, static_cast<MaterialCollisionType>(handled ? 0 : 1),
             contact, normal, unitVelocity, projectile, hitObject, 0, 0, zero, false);

    if (handled)
        gp->penetrate(hitObject, collisionOffset, materialA, materialB, 1.0f);
    else
        gp->ricochet(collisionOffset, velocity, normal, 0.0f);
    return handled;
}




}
}  
}  
