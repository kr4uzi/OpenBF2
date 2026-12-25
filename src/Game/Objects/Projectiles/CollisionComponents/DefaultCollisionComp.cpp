/* RECON: partial 33:2497 */ #line 1 "Game/Objects/Projectiles/CollisionComponents/DefaultCollisionComp.cpp"
 

#include "DefaultCollisionComp.h"
#include "../ProjectileFrame.h"

#include <cstddef>
#include <cfloat>                                     
#include <sstream>                                    
#include <string>

#include "../ProjectileCompTemplates.h"
#include "../../../../IO/Stream/IStream.h"            
#include "../GenericProjectile.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../Game/Soldier.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../Math/Mat4.h"
#include "../../../../Physics/Material.h"
#include "../../../../Physics/MaterialManager.h"

namespace dice {
namespace hfe {
namespace world {

 
 
 
 
 
 
 
extern IBase* materialManager;                        

inline MaterialManager* materials()
/* RECON: unverified */ {
    return static_cast<MaterialManager*>(materialManager);
}

 
DefaultCollisionComp::DefaultCollisionComp(DefaultCollisionCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_dword1C(0)
    , m_collisionHandled(false)
/* RECON: different 33:38667 33:46119 */ {
    m_refCount = 1;
    m_object = 0;
    m_initObject = 0;
    ProjectileComp::m_refCount = 1;
}

 
DefaultCollisionComp::~DefaultCollisionComp() /* RECON: different 33:22780 33:27386 33:57773 */ {}

bool DefaultCollisionComp::hasCollisionEffect() const
{
    return m_template->getHasCollisionEffect();
}
int DefaultCollisionComp::getDefaultCollisionType(int collisionType) const
/* RECON: unverified 33:50015 */ {
    if (!m_template->getIsBouncing())
        return 0;

    Material* const material =
        materials()->getMaterialPtr(static_cast<unsigned int>(collisionType));
    return material->getHasWaterPhysics() ? 0 : 1;
}

 
bool DefaultCollisionComp::getIsBouncing() const
{
    return m_template->getIsBouncing();
}

 
void DefaultCollisionComp::addRef() { ++m_refCount; }

int  DefaultCollisionComp::getRef() { return m_refCount; }

 
 
 
int DefaultCollisionComp::release()
/* RECON: different 33:54217 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}
void* DefaultCollisionComp::queryInterface(unsigned int iid) const
/* RECON: different 33:28604 */ {
    DefaultCollisionComp* const self = const_cast<DefaultCollisionComp*>(this);

    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IProjectileComp || iid == IID_IProjectileCollisionComp)
        return static_cast<IProjectileCollisionComp*>(self);
    return 0;
}
unsigned int DefaultCollisionComp::getInterfaceID() const
{
    return IID_IProjectileCollisionComp;
}
bool DefaultCollisionComp::hasUpdate() const { return false; }
void DefaultCollisionComp::updateComponent(float, unsigned int) {}
void DefaultCollisionComp::activate() {}
void DefaultCollisionComp::preResetProjectile(bool) {}
void DefaultCollisionComp::resetProjectile(bool) {}
float DefaultCollisionComp::getHealEffect(Vec3&) const { return 0.0f; }

 
 
 

 
void DefaultCollisionComp::stick(IObject*, const Mat4&) {}

void DefaultCollisionComp::stickAbsolute(const Mat4&) {}

 
 
IObject* DefaultCollisionComp::getHostObject() const { return 0; }

 
 
 
 
bool DefaultCollisionComp::handleCollision(IObject* target, const Vec3& velocity,
                                           const Vec3& normal, const Vec3& collisionOffset,
                                           int collisionType, int b, int collisionTypeOverride,
                                           CollisionFaceInfo* face1, CollisionFaceInfo* face2)
/* RECON: different 33:25520 */ {
    IObject* const projectile = m_initObject;

    if (target)
    {
        const IObjectTemplate* const targetTemplate = target->getTemplate();
        if (targetTemplate &&
            (targetTemplate->getClassID() == CID_DestroyableWindowTemplate ||
             targetTemplate->getClassID() == CID_DestroyableWindowsBundleTemplate))
        {
            return target->handleCollision(projectile, velocity, normal, collisionOffset,
                                           collisionType, b, face1, face2);
        }

        if (target->getTemplate() &&
            target->getTemplate()->getClassID() == CID_UAVVehicleTemplate)
        {
             
            target->handleCollision(projectile, velocity, normal, collisionOffset,
                                    collisionType, b, face1, face2);
        }

        IObject* const firingRoot =
            static_cast<GenericProjectile*>(projectile)->getLauncherVehicle();    
        if (firingRoot &&
            firingRoot == getRootParent(target) &&
            WorldPref::getWorldTime() -
                static_cast<GenericProjectile*>(projectile)->getWorldLaunchTime() < 1.0)
        {
            return false;
        }
    }

    int type = collisionType;
    if (collisionTypeOverride != -1)
        type = collisionTypeOverride;

    Vec3 unitNormal = normal;
#if DEDICATED && !defined(_MSC_VER)
     
     
    const float lenSq = unitNormal.x * unitNormal.x
                      + unitNormal.y * unitNormal.y
                      + unitNormal.z * unitNormal.z;
    projectile_frame::normalise(unitNormal, lenSq, true);
#else
     
     
    projectile_frame::normalisePe(unitNormal);
#endif

    if (!m_collisionHandled &&
        static_cast<GenericProjectile*>(projectile)->getProjectileDamage() > 0 &&
        target &&
        target->getTemplate()->getClassID() == CID_SoldierTemplate)
    {
        static_cast<Soldier*>(target)->playDamageAnimations();
    }

    m_collisionHandled = true;

     
     
     
     
    return gameLogic->handleCollisionForProjectile(projectile, target, velocity, unitNormal,
                                                   collisionOffset, type, b, face1, face2);
}


 
 
 
 
 
 
static int stub_21(int*) /* RECON: stub 33:67278 */ { int a[40]; stub_21(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_21(a); } return x+y+z; }  
DefaultCollisionCompTemplate::DefaultCollisionCompTemplate()
    : m_refCount(1)
    , m_hasCollisionEffect(false)
    , m_isBouncing(false)
{
}

 
 

IObjectComponent* DefaultCollisionCompTemplate::createComponent()
{
    return new DefaultCollisionComp(this);
}
bool DefaultCollisionCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (m_hasCollisionEffect)
        script << "ObjectTemplate.collision.hasCollisionEffect " << m_hasCollisionEffect << std::endl;
    if (m_isBouncing)
        script << "ObjectTemplate.collision.bouncing " << m_isBouncing << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

 
 
static int stub_24(int*) /* RECON: stub 33:46809 */ { int a[40]; a[0] = 0; stub_24(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_24(a); } return x+y+z; }  
const Mat4& DefaultCollisionComp::getStickTransformation() const
{
    Debug(DEBUGTYPE_6,
          "Game/Objects/Projectiles/CollisionComponents/DefaultCollisionComp.h", 70, "")
        << "Dummy mat";
    return Mat4::getIdentity();
}

 
 
void DefaultCollisionCompTemplate::addRef() { ++m_refCount; }

int  DefaultCollisionCompTemplate::getRef() { return m_refCount; }

int DefaultCollisionCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

 
 
void* DefaultCollisionCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:31395 */ {
    DefaultCollisionCompTemplate* const self =
        const_cast<DefaultCollisionCompTemplate*>(this);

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

unsigned int DefaultCollisionCompTemplate::getInterfaceID()
{
    return IID_IProjectileCollisionCompTemplate;
}
void DefaultCollisionCompTemplate::objectCreated(IObject*) {}                
void DefaultCollisionCompTemplate::objectDestroyed(IObject*) {}             

 
 
 
void DefaultCollisionCompTemplate::setTemplate(IObjectTemplate*) {}         

 
 
 
 
unsigned int DefaultCollisionCompTemplate::getClassID() const
{
    return CID_DefaultCollisionCompTemplate;
}

 
 
void* DefaultCollisionCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

int DefaultCollisionCompTemplate::getDefaultCollisionType() const
{
    return 0;
}

}  
}  
}  
/* RECON: missing 33:14131 dice::hfe::world::ProjectileComp::release */
/* RECON: missing 33:21456 dice::hfe::world::ProjectileComp::getRef */
/* RECON: missing 33:21914 dice::hfe::world::ProjectileComp::addRef */
/* RECON: missing 33:30829 dice::hfe::world::ProjectileComp::init */
/* RECON: missing 33:33352 dice::hfe::world::ProjectileComp::~ProjectileComp */
/* RECON: missing 33:35716 dice::hfe::world::IProjectileCollisionComp::~IProjectileCollisionComp */
/* RECON: missing 33:41443 dice::hfe::world::IProjectileCollisionComp::~IProjectileCollisionComp */
/* RECON: missing 33:53708 dice::hfe::world::ProjectileComp::~ProjectileComp */
/* RECON: missing 33:56724 dice::hfe::world::ProjectileComp::queryInterface */
/* RECON: missing 33:58354 dice::hfe::world::ProjectileComp::handleUpdate */
/* RECON: missing 33:59686 dice::hfe::world::ProjectileComp::getObject */
/* RECON: missing 33:63358 dice::hfe::world::ProjectileComp::hasUpdate */
/* RECON: missing 33:66601 dice::hfe::world::ProjectileComp::setObject */
