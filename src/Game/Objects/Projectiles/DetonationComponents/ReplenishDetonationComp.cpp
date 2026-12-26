/* RECON: partial 33:2545 */ #line 1 "Game/Objects/Projectiles/DetonationComponents/ReplenishDetonationComp.cpp"
 
#include <iostream>
#include "ReplenishDetonationComp.h"

#include <sstream>
#include <string>

#include "../ProjectileCompTemplates.h"
#include "../GenericProjectile.h"
#include "../../GameLogicComp/IArmorGLComp.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {

 
 
ReplenishDetonationComp::ReplenishDetonationComp(
    ReplenishDetonationCompTemplate* objectTemplate)
    : DefaultDetonationComp(objectTemplate)
    , m_refCount(1)
    , m_replenishTarget()
    , m_replenishTick(0u)
    , m_template(objectTemplate)
{
}

 
ReplenishDetonationComp::~ReplenishDetonationComp() {}

void ReplenishDetonationComp::activate()
{
    DefaultDetonationComp::activate();
    m_replenishTarget = WeakPtr<IObject>();
    m_replenishTick = 0u;
}
void ReplenishDetonationComp::updateComponent(float seconds, unsigned int flags)
{
    DefaultDetonationComp::updateComponent(seconds, flags);
}

bool ReplenishDetonationComp::checkIfObjectCanTrigger(IObject* candidate)
{
    if (!DefaultDetonationComp::checkIfObjectCanTrigger(candidate))
        return false;
    if (!doReplenish(candidate, true))
        return false;

     
    m_replenishTarget = candidate->getWeakPtr();
    m_replenishTick = static_cast<unsigned int>(WorldPref::getTickCount());
    return true;
}

void ReplenishDetonationComp::detonate(IObject* source, int collisionType, Vec3 position,
                                       unsigned int tick, Vec3 normal,
                                       CollisionFaceInfo* face)
/* RECON: different 33:20274 */ {
    DefaultDetonationComp::detonate(source, collisionType, position, tick, normal, face);

    if (m_replenishTick != 0u
        && m_replenishTick + 5u
            > static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        IObject* const target = m_replenishTarget.get();
        if (target)
            doReplenish(target, false);
    }
}

bool ReplenishDetonationComp::doReplenish(IObject* candidate, bool testOnly)
/* RECON: different 33:63431 */ {
    float replenishedAmount = 0.0f;

    IArmorGLComp* armor = 0;
    for (IObject* object = candidate; object; object = object->getParent())
    {
        armor = static_cast<IArmorGLComp*>(object->getArmorComponent());
        if (armor)
            break;
    }

    if (!armor
        || !(m_template->getReplenishingStrength() > 0.0f)
        || !gameLogic->isServer())
    {
        return false;
    }

    IGameLogic* const logic = gameLogic;
    const int targetMaterial = armor->getDefaultMaterial();

    if (m_template->getReplenishingType() != static_cast<ReplenishingType>(0))
    {
        const int sourceMaterial = m_initObject->getMaterial();
        IPlayer* const player = static_cast<GenericProjectile*>(m_initObject)->getPlayer();
        IObject* const target = armor->getObject();
        const float strength = m_template->getReplenishingStrength();
        return logic->replenishAmmo(target, strength, player,
                                    sourceMaterial, targetMaterial,
                                    &replenishedAmount, testOnly);
    }

    const int sourceMaterial = m_initObject->getMaterial();
    IPlayer* const player = static_cast<GenericProjectile*>(m_initObject)->getPlayer();
    IObject* const target = armor->getObject();
    const float strength = m_template->getReplenishingStrength();
    return logic->heal(target, strength, player,
                       sourceMaterial, targetMaterial,
                       &replenishedAmount, testOnly, false);
}

 
static int stub_7(int*) /* RECON: stub 33:63431 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_7(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_7(a); } return x+y+z; }  
ReplenishDetonationCompTemplate::ReplenishDetonationCompTemplate()
    : DefaultDetonationCompTemplate()
    , m_refCount(1)
    , m_replenishingStrength(0.0f)
    , m_replenishingType(static_cast<ReplenishingType>(0))
{
}

 
 
IObjectComponent* ReplenishDetonationCompTemplate::createComponent()
{
    return new ReplenishDetonationComp(this);
}

 
 
bool ReplenishDetonationCompTemplate::makeScript(io::IStream* stream)
{
    if (!DefaultDetonationCompTemplate::makeScript(stream))
        return false;

    std::ostringstream script;
    script << "ObjectTemplate.detonation.replenishingType "
           << m_replenishingType << std::endl;
    if (m_replenishingStrength != 0.0f)
    {
        script << "ObjectTemplate.detonation.replenishingStrength "
               << m_replenishingStrength << std::endl;
    }

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

 
 
void ReplenishDetonationComp::addRef() { ++m_refCount; }

 
 
 
int ReplenishDetonationComp::getRef() { return m_refCount; }

 
 
int ReplenishDetonationComp::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* ReplenishDetonationComp::queryInterface(unsigned int iid) const
/* RECON: different 33:32626 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<ReplenishDetonationComp*>(this));
    if (iid == IID_IProjectileComp)
        return static_cast<IProjectileDetonationComp*>(const_cast<ReplenishDetonationComp*>(this));
    return iid == IID_IProjectileDetonationComp
        ? static_cast<IProjectileDetonationComp*>(const_cast<ReplenishDetonationComp*>(this)) : 0;
}
unsigned int ReplenishDetonationComp::getInterfaceID() const
{
    extern const unsigned int IID_IProjectileDetonationComp;
    return IID_IProjectileDetonationComp;
}

void ReplenishDetonationCompTemplate::addRef()
{
    ++m_refCount;
}

int ReplenishDetonationCompTemplate::getRef() { return m_refCount; }

int ReplenishDetonationCompTemplate::release()
/* RECON: different 33:18891 */ {
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* ReplenishDetonationCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:20344 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent)
        return const_cast<ReplenishDetonationCompTemplate*>(this);
    if (iid == IID_IProjectileCompTemplate)
        return const_cast<ReplenishDetonationCompTemplate*>(this);
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(const_cast<ReplenishDetonationCompTemplate*>(this)) : 0;
}

 
 
void* ReplenishDetonationCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_ReplenishDetonationCompTemplate)
        return this;
    return classId == CID_DefaultDetonationCompTemplate ? this : 0;
}

 
 
unsigned int ReplenishDetonationCompTemplate::getClassID() const
{
    extern const unsigned int CID_ReplenishDetonationCompTemplate;
    return CID_ReplenishDetonationCompTemplate;
}

}  
}  
}  
