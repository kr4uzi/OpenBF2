/* RECON: partial 33:2514 */ #line 1 "Game/Objects/Projectiles/CollisionComponents/ResurrectCollisionComp.cpp"
 
 
 
#include <iostream>
#include "ResurrectCollisionComp.h"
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

const std::string defaultSquadNames[] = {
    "Unassigned",
    "Alpha",
    "Bravo",
    "Charlie",
    "Delta",
    "Echo",
    "Foxtrot",
    "Gamma",
    "Hotel",
    "India",
    "Juliet",
    "Kilo",
    "Lima",
    "Mike",
    "November",
    "Oscar",
    "Papa",
    "Quebec",
    "Romeo",
    "Sierra",
    "Tango",
    "Uniform",
    "Victor",
    "Whiskey",
    "Xray",
    "Yankee",
    "Zulu"
};

namespace world {

extern IBase* materialManager;

namespace {

inline MaterialManager* materials()
/* RECON: unverified */ {
    return static_cast<MaterialManager*>(materialManager);
}

}  

ResurrectCollisionComp::ResurrectCollisionComp(ResurrectCollisionCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_dword1C(0)
/* RECON: different 33:58122 33:63411 */ {
    ProjectileComp::m_refCount = 1;
    m_object = 0;
    m_initObject = 0;
}

 
ResurrectCollisionComp::~ResurrectCollisionComp() /* RECON: different 33:15894 33:27149 33:58507 */ {}

bool ResurrectCollisionComp::hasCollisionEffect() const
{
    return m_template->getHasCollisionEffect();
}
int ResurrectCollisionComp::getDefaultCollisionType(int collisionType) const
{
    if (!m_template->getIsBouncing())
        return 0;
    Material* const material =
        materials()->getMaterialPtr(static_cast<unsigned int>(collisionType));
    return material->getHasWaterPhysics() ? 0 : 1;
}

bool ResurrectCollisionComp::getIsBouncing() const
{
    return m_template->getIsBouncing();
}

void ResurrectCollisionComp::addRef() { ++m_refCount; }

int ResurrectCollisionComp::getRef() { return m_refCount; }

int ResurrectCollisionComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}
void* ResurrectCollisionComp::queryInterface(unsigned int iid) const
/* RECON: different 33:63447 */ {
    void* result = static_cast<IObjectComponent*>(const_cast<ResurrectCollisionComp*>(this));
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return result;
    if (iid == IID_IProjectileComp)
        return static_cast<IProjectileCollisionComp*>(const_cast<ResurrectCollisionComp*>(this));
    result = (iid == IID_IProjectileCollisionComp)
        ? static_cast<IProjectileCollisionComp*>(const_cast<ResurrectCollisionComp*>(this))
        : 0;
    return result;
}
unsigned int ResurrectCollisionComp::getInterfaceID() const
{
    return IID_IProjectileCollisionComp;
}
bool ResurrectCollisionComp::hasUpdate() const { return false; }
void ResurrectCollisionComp::updateComponent(float, unsigned int) {}
void ResurrectCollisionComp::activate() {}
void ResurrectCollisionComp::preResetProjectile(bool) {}
void ResurrectCollisionComp::resetProjectile(bool) {}
float ResurrectCollisionComp::getHealEffect(Vec3&) const { return 0.0f; }
void ResurrectCollisionComp::stick(IObject*, const Mat4&) {}

void ResurrectCollisionComp::stickAbsolute(const Mat4&) {}

IObject* ResurrectCollisionComp::getHostObject() const { return 0; }
static int stub_20(int*) /* RECON: stub 33:44903 */ { int a[40]; a[0] = 0; stub_20(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_20(a); } return x+y+z; }
const Mat4& ResurrectCollisionComp::getStickTransformation() const
{
    Debug(DEBUGTYPE_6,
          "Game/Objects/Projectiles/CollisionComponents/ResurrectCollisionComp.h", 71, "")
        << "Dummy mat";
    return Mat4::getIdentity();
}

bool ResurrectCollisionComp::getDieAfterColl() { return false; }

bool ResurrectCollisionComp::handleCollision(IObject* target, const Vec3& velocity,
                                             const Vec3& normal, const Vec3& collisionOffset,
                                             int collisionType, int b,
                                             int collisionTypeOverride,
                                             CollisionFaceInfo*, CollisionFaceInfo*)
/* RECON: different 33:16284 */ {
    if (target)
    {
        IObject* const launcher =
            static_cast<GenericProjectile*>(m_initObject)->getLauncherVehicle();
        if (launcher && launcher == getRootParent(target) &&
            1.0 > WorldPref::getWorldTime() -
                static_cast<GenericProjectile*>(m_initObject)->getWorldLaunchTime())
        {
            return false;
        }
    }

    if (collisionTypeOverride != -1)
        collisionType = collisionTypeOverride;

    return gameLogic->handleCollisionForResurrecter(
        static_cast<GenericProjectile*>(m_initObject), target,
        m_template->getResurrectDamage(), m_template->getRestoreHP(),
        velocity, normal, collisionOffset, collisionType, b);
}
static int stub_23(int*) /* RECON: stub 33:62596 */ { int a[40]; a[0] = 0; stub_23(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_23(a); } return x+y+z; }
ResurrectCollisionCompTemplate::ResurrectCollisionCompTemplate()
    : m_refCount(1)
    , m_hasCollisionEffect(false)
    , m_isBouncing(false)
    , m_resurrectDamage(0.0f)
    , m_restoreHP(0.1f)
{
}

IObjectComponent* ResurrectCollisionCompTemplate::createComponent()
{
    return new ResurrectCollisionComp(this);
}
bool ResurrectCollisionCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (m_hasCollisionEffect)
        script << "ObjectTemplate.collision.hasCollisionEffect " << m_hasCollisionEffect << std::endl;
    if (m_isBouncing)
        script << "ObjectTemplate.collision.bouncing " << m_isBouncing << std::endl;
    if (m_resurrectDamage != 0.0f)
        script << "ObjectTemplate.collision.resurrectDamage " << m_resurrectDamage << std::endl;
    if (m_restoreHP != 0.1f)
        script << "ObjectTemplate.collision.restoreHP " << m_restoreHP << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void ResurrectCollisionCompTemplate::addRef() { ++m_refCount; }

int ResurrectCollisionCompTemplate::getRef() { return m_refCount; }

int ResurrectCollisionCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* ResurrectCollisionCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:45097 */ {
    void* result = const_cast<ResurrectCollisionCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent ||
        iid == IID_IProjectileCompTemplate)
        return result;
    result = (iid == io::IID_IConsoleSaveable)
        ? static_cast<io::IConsoleSaveable*>(const_cast<ResurrectCollisionCompTemplate*>(this))
        : 0;
    return result;
}

unsigned int ResurrectCollisionCompTemplate::getInterfaceID()
{
    return IID_IProjectileCollisionCompTemplate;
}

void ResurrectCollisionCompTemplate::objectCreated(IObject*) {}
void ResurrectCollisionCompTemplate::objectDestroyed(IObject*) {}
void ResurrectCollisionCompTemplate::setTemplate(IObjectTemplate*) {}

unsigned int ResurrectCollisionCompTemplate::getClassID() const
{
    return CID_ResurrectCollisionCompTemplate;
}

void* ResurrectCollisionCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

int ResurrectCollisionCompTemplate::getResurrectCollisionType() const
{
    return 0;
}

#if defined(_M_IX86)




#endif

}  
}  
}  
