/* RECON: partial 33:2506 */ #line 1 "Game/Objects/Projectiles/CollisionComponents/ReplenishCollisionComp.cpp"
 
 
 
#include <iostream>
#include "ReplenishCollisionComp.h"
#include "../../../../Platform/X87Compat.h"

#include <sstream>
#include <string>

#include "../ProjectileCompTemplates.h"
#include "../../IObject.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Math/Mat4.h"
#include "../../../../Physics/Material.h"
#include "../../../../Physics/MaterialManager.h"

namespace dice {
namespace hfe {
namespace world {

extern IBase* materialManager;

namespace {

inline MaterialManager* materials()
/* RECON: unverified */ {
    return static_cast<MaterialManager*>(materialManager);
}

}  

ReplenishCollisionComp::ReplenishCollisionComp(ReplenishCollisionCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
/* RECON: different 33:36574 33:45970 */ {
    ProjectileComp::m_refCount = 1;
    m_object = 0;
    m_initObject = 0;
}

 
ReplenishCollisionComp::~ReplenishCollisionComp() /* RECON: different 33:10605 33:37589 33:58035 */ {}

float ReplenishCollisionComp::getHealEffect(Vec3&) const
{
    return m_template->getReplenishingStrength();
}
bool ReplenishCollisionComp::hasCollisionEffect() const
{
    return m_template->getHasCollisionEffect();
}

int ReplenishCollisionComp::getDefaultCollisionType(int collisionType) const
{
    if (!m_template->getIsBouncing())
        return 0;
    Material* const material =
        materials()->getMaterialPtr(static_cast<unsigned int>(collisionType));
    return material->getHasWaterPhysics() ? 0 : 1;
}

bool ReplenishCollisionComp::getIsBouncing() const
{
    return m_template->getIsBouncing();
}

void ReplenishCollisionComp::addRef() { ++m_refCount; }

int ReplenishCollisionComp::getRef() { return m_refCount; }
int ReplenishCollisionComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0)
    {
        if (this)
            delete this;
    }
    return remaining;
}
void* ReplenishCollisionComp::queryInterface(unsigned int iid) const
/* RECON: different 33:19477 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<ReplenishCollisionComp*>(this));
    if (iid == IID_IProjectileComp)
        return static_cast<IProjectileCollisionComp*>(const_cast<ReplenishCollisionComp*>(this));
    return iid == IID_IProjectileCollisionComp
        ? static_cast<IProjectileCollisionComp*>(const_cast<ReplenishCollisionComp*>(this))
        : 0;
}
unsigned int ReplenishCollisionComp::getInterfaceID() const
{
    return IID_IProjectileCollisionComp;
}
bool ReplenishCollisionComp::hasUpdate() const { return false; }
void ReplenishCollisionComp::updateComponent(float, unsigned int) {}
void ReplenishCollisionComp::activate() {}
void ReplenishCollisionComp::preResetProjectile(bool) {}

void ReplenishCollisionComp::resetProjectile(bool) {}

void ReplenishCollisionComp::stick(IObject*, const Mat4&) {}

void ReplenishCollisionComp::stickAbsolute(const Mat4&) {}

IObject* ReplenishCollisionComp::getHostObject() const { return 0; }
static int stub_20(int*) /* RECON: stub 33:26045 */ { int a[40]; a[0] = 0; stub_20(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_20(a); } return x+y+z; }
const Mat4& ReplenishCollisionComp::getStickTransformation() const
{
    Debug(DEBUGTYPE_6,
          "Game/Objects/Projectiles/CollisionComponents/ReplenishCollisionComp.h", 71)
        << "Dummy mat";
    return Mat4::getIdentity();
}

bool ReplenishCollisionComp::handleCollision(IObject* target, const Vec3& velocity,
                                             const Vec3& normal, const Vec3& collisionOffset,
                                             int collisionType, int b,
                                             int collisionTypeOverride,
                                             CollisionFaceInfo*, CollisionFaceInfo*)
/* RECON: different 33:17056 */ {
    GenericProjectile* const projectile = static_cast<GenericProjectile*>(m_initObject);

    if (target)
    {
        IObject* const launcher = projectile->getLauncherVehicle();
        if (launcher && launcher == getRootParent(target))
        {
#if DEDICATED && !defined(_MSC_VER)
             
             
            const float rejectUntil = ((float)((((static_cast<unsigned int>(projectile->m_dword1BC)))+((30)))));
            if ((((rejectUntil))>((static_cast<unsigned int>(WorldPref::getTickCount())))))
#else
            const float rejectUntil =
                static_cast<float>(static_cast<unsigned int>(projectile->m_dword1BC)) + 30.0f;
            const float now =
                static_cast<float>(static_cast<unsigned int>(WorldPref::getTickCount()));
            if (now < rejectUntil)
#endif
                return false;
        }
    }

    int type = collisionType;
    if (collisionTypeOverride != -1)
        type = collisionTypeOverride;

    return gameLogic->handleCollisionForReplenisher(
        static_cast<int>(m_template->getReplenishingType()) == 0,
        projectile, target, velocity, normal, collisionOffset, type, b);
}
static int stub_22(int*) /* RECON: stub 33:38955 */ { int a[40]; a[0] = 0; stub_22(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_22(a); } return x+y+z; }
ReplenishCollisionCompTemplate::ReplenishCollisionCompTemplate()
    : m_refCount(1)
    , m_hasCollisionEffect(false)
    , m_isBouncing(false)
    , m_replenishingStrength(0.0f)
    , m_replenishingType(static_cast<ReplenishingType>(0))
{
}

IObjectComponent* ReplenishCollisionCompTemplate::createComponent()
{
    return new ReplenishCollisionComp(this);
}
bool ReplenishCollisionCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (m_hasCollisionEffect)
        script << "ObjectTemplate.collision.hasCollisionEffect " << m_hasCollisionEffect << std::endl;
    if (m_isBouncing)
        script << "ObjectTemplate.collision.bouncing " << m_isBouncing << std::endl;

     
    script << "ObjectTemplate.collision.replenishingType " << static_cast<int>(m_replenishingType) << std::endl;
    if (m_replenishingStrength != 0.0f)
        script << "ObjectTemplate.collision.replenishingStrength "
               << m_replenishingStrength << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void ReplenishCollisionCompTemplate::addRef() { ++m_refCount; }

int ReplenishCollisionCompTemplate::getRef() { return m_refCount; }

int ReplenishCollisionCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* ReplenishCollisionCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:63602 */ {
    ReplenishCollisionCompTemplate* const self =
        const_cast<ReplenishCollisionCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent ||
        iid == IID_IProjectileCompTemplate)
        return self;
    if (iid == io::IID_IConsoleSaveable)
        return self ? static_cast<io::IConsoleSaveable*>(self) : 0;
    return 0;
}

unsigned int ReplenishCollisionCompTemplate::getInterfaceID()
{
    return IID_IProjectileCollisionCompTemplate;
}

void ReplenishCollisionCompTemplate::objectCreated(IObject*) {}
void ReplenishCollisionCompTemplate::objectDestroyed(IObject*) {}
void ReplenishCollisionCompTemplate::setTemplate(IObjectTemplate*) {}

unsigned int ReplenishCollisionCompTemplate::getClassID() const
{
    return CID_ReplenishCollisionCompTemplate;
}

void* ReplenishCollisionCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

int ReplenishCollisionCompTemplate::getReplenishCollisionType() const
{
    return 0;
}

#if defined(_M_IX86)




#endif

}  
}  
}  
