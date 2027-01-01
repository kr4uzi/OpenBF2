/* RECON: partial 33:4395 */ #line 1 "AI/AIInterface/BFKnowledge/WeaponObject.cpp"
#include <iostream>
#include "WeaponObject.h"
#include "AdapterEventArithmetic.h"

#include "BFGame.h"                                           
#include "BFTimer.h"                                          
#include "IAIObject.h"

#include "../SingletonServer.h"                               
#include "../../AIDLL/AI/AIKnowledge/BFInformationCourier.h"  
#include "../../AIDLL/AI/AIKnowledge/InformationFactory.h"    
#include "../../AIDLL/AI/AIUtils/checkPointer.h"
#include "../../AIDLL/AI/Main/AISettingsInterfaces.h"         
#include "../../AIDLL/AI/Main/CommonSingletonServer.h"

#include "../../../Core/Debug.h"
#include "../../../Core/Ids.h"
#include "../../../Game/IGameLogic.h"                          
#include "../../../Game/Objects/Base/SimpleObjectTemplate.h"
#include "../../../Game/Objects/CompTemplateBases.h"           
#include "../../../Game/Objects/IItemObject.h"
#include "../../../Game/Objects/IObject.h"
#include "../../../Game/Objects/IObjectTemplate.h"
#include "../../../Game/Objects/IObjectTemplateComponent.h"
#include "../../../Game/Objects/IWeaponObject.h"
#include "../../../Game/Objects/ObjectLayoutAccess.h"
#include "../../../Game/Objects/Weapons/AmmoComponents/ReplenishingAmmoComp.h"
#include "../../../Game/Objects/Weapons/FireComponents/FireComp.h"
#include "../../../Game/Objects/Weapons/FireComponents/MultiFireComp.h"
#include "../../../Game/Objects/Weapons/GenericFireArm.h"
#include "../../../Game/Objects/Weapons/ZoomComponents/DefaultZoomComp.h"
#include "../../../Game/Objects/Weapons/ZoomComponents/ZoomComp.h"

namespace dice {
namespace hfe {
namespace world {

Vec3 debugMeshMaterialColors[] =
{
    Vec3(0.66f, 0.66f, 0.185f),
    Vec3(0.185f, 0.66f, 0.185f),
    Vec3(0.185f, 0.185f, 0.66f),
    Vec3(0.185f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.185f),
    Vec3(0.66f, 0.66f, 0.66f),
    Vec3(0.66f, 0.185f, 0.66f),
    Vec3(0.185f, 0.185f, 0.185f),
    Vec3(1.0f, 1.0f, 1.0f),
    Vec3(0.0f, 0.0f, 0.0f)
};

}
namespace ai {

namespace {

inline IAIGame* game() /* RECON: unverified */ { return static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame); }
inline const IBFTimer* timer() /* RECON: unverified */ { return static_cast<const IBFTimer*>(CommonSingletonServer::m_iBFTimer); }
inline IInformationFactory* factory()
/* RECON: unverified */ {
    return static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory);
}

inline IAIInformationCourier* courier()
/* RECON: unverified */ {
    return static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
}

const unsigned int kNoInformation = 0xFFFFFFFFu;

}  

 
 
 
WeaponObject::WeaponObject(WeaponTemplate* weaponTemplate)
    : m_refCount(1), m_template(weaponTemplate)
{
    m_information[0] = kNoInformation;
    m_information[1] = kNoInformation;
    m_information[2] = kNoInformation;
}

 
void WeaponObject::init(world::IObject* object)
/* RECON: different 33:44759 */ {
    m_weaponObject = checkPointer(static_cast<world::IWeaponObject*>(
        object->queryInterface(world::IID_IWeaponObject)));
    if (m_template->m_initialized || game()->getIsPrecaching())                      
        return;

    const world::SimpleObjectTemplate* projectileSimpleTemplate = 0;
    if (world::IObjectTemplate* const projectileTemplate = m_weaponObject->getProjectileTemplate())
        projectileSimpleTemplate = static_cast<const world::SimpleObjectTemplate*>(
            projectileTemplate->queryImplementation(world::CID_SimpleObjectTemplate));    
    world::IWeaponCompTemplate* const ammoTemplate =
        static_cast<world::IWeaponCompTemplate*>(  // [CHOSEN, not recovered] cast to IWeaponCompTemplate, for branch layout
            const_cast<world::IObjectTemplate*>(object->getTemplate())
                ->queryComponent(world::IID_IWeaponAmmoCompTemplate));
    world::IObjectTemplate* const projectileTemplate = m_weaponObject->getProjectileTemplate();

    int weaponType = WTDefault;
    float replenishRadius = 0.0f;
    if (ammoTemplate && ammoTemplate->getClassID() == world::CID_ReplenishingAmmoCompTemplate)
    {
        const world::ReplenishingAmmoCompTemplate* const replenishing =
            static_cast<const world::ReplenishingAmmoCompTemplate*>(ammoTemplate);
        weaponType = (replenishing->getReplenishingType() != world::RTHeal) + 1;
        replenishRadius = replenishing->getAbilityRadius();
    }
    if (projectileTemplate)
    {
        world::IObjectTemplateComponent* collision =  // [CHOSEN, not recovered] shared local, form not proven
            projectileTemplate->getComponentFromClassID(world::CID_ResurrectCollisionCompTemplate);
        if (collision)
        {
            weaponType = WTResurrect;
        }
        else
        {
            collision = projectileTemplate->getComponentFromClassID(world::CID_StickyCollisionCompTemplate);
            if (collision)
                weaponType = WTC4;
        }
    }

    float drag;
    float gravityModifier = 1.0f;
    if (projectileSimpleTemplate)
    {
        const float mass = projectileSimpleTemplate->m_mass;
        drag = projectileSimpleTemplate->m_drag;
        gravityModifier = projectileSimpleTemplate->m_gravityModifier;
        switch (projectileSimpleTemplate->m_physicsType)
        {
        case 0:
            break;
        case 3:
        case 4:
            if (drag != 0.0f)
                drag = 0.3f;  // [CHOSEN, not recovered] constant value is unconfirmed
            break;
        case 1:
        case 2:
            drag = drag * 0.031415928f / mass;  // [CHOSEN, not recovered] constant value is unconfirmed
            break;
        default:
            Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/WeaponObject.cpp", 189, "").getStream()
                << "Unknown physics on projectile " << projectileSimpleTemplate->getName();    
            break;
        }
    }
    else
    {
        drag = 0.0f;
    }

    const int maxAmmoInMag = m_weaponObject->getAmmoInMag(0);                            
    const int maxAmmo = m_weaponObject->getTotalAmmo();                                  
    const float exitVelocity = m_weaponObject->getVelocity();                            
    int projectileMaterial = -1;
    if (projectileSimpleTemplate)
        projectileMaterial = projectileSimpleTemplate->getMaterial();                    
    const io::PlayerInputMap fireInput = m_weaponObject->getFireInput();                 
    world::IItemObject* const item = static_cast<world::IItemObject*>(
        static_cast<IBase*>(object->queryInterface(world::IID_IItemObject)));  // [CHOSEN, not recovered] cast through IBase, for branch layout
    int itemIndex = -1;
    if (item)
        itemIndex = item->getItemIndex();
    const WeaponGuidingSystem guidingSystem = targetSystemToWeaponGuidingSystem(
        static_cast<world::TargetSystem>(m_weaponObject->getTargetSystemType()));        

    IBase* const zoom =  // [CHOSEN, not recovered] base pointer local, for branch layout
        object->queryComponent(world::IID_IWeaponZoomComp, world::IID_IWeaponZoomComp);
    io::PlayerInputMap zoomInput = io::PINone;
    if (zoom && static_cast<world::IWeaponZoomComp*>(zoom)->canZoom())  // [CHOSEN, not recovered] cast only at the use
    {
        world::IObjectTemplateComponent* const zoomTemplate =
            const_cast<world::IObjectTemplate*>(object->getTemplate())
                ->queryComponent(world::IID_IWeaponZoomCompTemplate);
        if (zoomTemplate->getClassID() == world::CID_DefaultZoomCompTemplate &&
            static_cast<world::DefaultZoomCompTemplate*>(zoomTemplate)->getZoomLod())
            zoomInput = static_cast<world::IWeaponZoomComp*>(zoom)->getInput();  // [CHOSEN, not recovered] cast only at the use
    }
    IBase* const fire =  // [CHOSEN, not recovered] base pointer local, for branch layout
        object->queryComponent(world::IID_IWeaponFireComp, world::IID_IWeaponFireComp);
    io::PlayerInputMap altFireInput = io::PINone;
    if (fire)
        altFireInput = static_cast<world::IWeaponFireComp*>(fire)->getAltFireInput();  // [CHOSEN, not recovered] cast only at the use

    m_template->init(drag, gravityModifier, exitVelocity, projectileMaterial, maxAmmoInMag, maxAmmo,
                     fireInput, zoomInput, altFireInput, itemIndex,
                     static_cast<WeaponType>(weaponType), replenishRadius, guidingSystem);
}

 
WeaponGuidingSystem WeaponObject::targetSystemToWeaponGuidingSystem(world::TargetSystem system) const
/* RECON: different 33:35712 */ {
    switch (system)
    {
    case world::TSHeatSeeking: return WGSHeatSeeking;
    case world::TSLaserGuided: return WGSLaserGuided;
    case world::TSWireGuided:  return WGSWireGuided;
    case world::TSTVGuided:    return WGSTVGuided;
    default:                   return WGSNone;
    }
}

void WeaponObject::setObject(world::IObject* object)
{
    m_object = object;
}

world::IObject* WeaponObject::getObject() const
{
    return m_object;
}

 
unsigned int WeaponObject::createInformation(int side, int ownSide)
{
    return createInformation(timer()->getGameTime(), side, ownSide);
}

 
unsigned int WeaponObject::createInformation(double  , int side, int ownSide)
/* RECON: different 33:44978 */ {
    unsigned int handle = m_information[side];
    if (checkIfInfoExists(handle) != true)
    {
        handle = static_cast<unsigned int>(
            factory()->requestWeaponInfo(handle, this, side == ownSide));
        m_information[side] = handle;
    }
    return handle;
}

 
 
 
const Mat4& WeaponObject::getProjectileOrigin()
{
    world::IObjectTemplate* const objectTemplate =
        const_cast<world::IObjectTemplate*>(m_object->getTemplate());
    if (!objectTemplate->queryImplementation(world::CID_GenericFireArmTemplate))
        return m_weaponObject->getProjectileOrigin();                                   
    world::IObjectTemplateComponent* const fireTemplate =
        objectTemplate->queryComponent(world::IID_IWeaponFireCompTemplate);
    if (!fireTemplate->queryImplementation(world::CID_MultiFireCompTemplate))            
        return m_weaponObject->getProjectileOrigin();
    world::IWeaponFireComp* const fire = static_cast<world::IWeaponFireComp*>(
        m_object->queryComponent(world::IID_IWeaponFireComp, world::IID_IWeaponFireComp));
    return static_cast<world::MultiFireComp*>(fire)->getMediumProjectileOrigin();
}

float WeaponObject::getReloadTime() const            { return m_weaponObject->getReloadTime(); }

bool WeaponObject::hasAutoReload() const             { return m_weaponObject->getAutoReload(); }

 
int WeaponObject::getWeaponType() const              { return m_template->m_weaponType; }

 
int WeaponObject::getWeaponGuidingSystem() const     { return m_template->m_weaponGuidingSystem; }

 
void WeaponObject::setTimeOfFiring(double time)      { m_timeOfFiring = time; }

 
 
double WeaponObject::getTimeOfFiring() const         { return m_timeOfFiring; }

 
bool WeaponObject::setFakeFire(bool  )
/* RECON: different 33:58503 */ {
    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/WeaponObject.cpp", 402, "")
        << "Make weapon use fake fire.";
    return false;
}

static int stub_19(int*) /* RECON: stub 33:58503 */ { int a[40]; a[0] = 0; stub_19(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_19(a); } return x+y+z; }  
bool WeaponObject::getFakeFire() const
{
    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/WeaponObject.cpp", 410, "")
        << "Make weapon use fake fire.";
    return false;
}

 
 
int WeaponObject::getFireRate() const                { return m_template->m_fireRate; }

 
bool WeaponObject::update()
{
    return true;
}

 
 
 
 
int WeaponObject::getAmmo() const                    { return m_weaponObject->getTotalAmmo(); }

 
int WeaponObject::getCurrentMagSize() const
{
    return m_weaponObject->getCurrentNrOfMags();
}
int WeaponObject::getCurrentAmmo() const
{
    int ammo = 0;
    const int mags = m_weaponObject->getCurrentNrOfMags();                              
    for (int mag = 0; mag < mags; ++mag)
        ammo += m_weaponObject->getAmmoInMag(static_cast<unsigned int>(mag));
    return ammo;
}
int WeaponObject::getAmmoInMag(int mag) const
{
    return m_weaponObject->getAmmoInMag(static_cast<unsigned int>(mag));
}
int WeaponObject::getNumberOfMags() const
{
    if (m_weaponObject->getTotalAmmo() >= 0)
        return m_weaponObject->getMaxNrOfMags();                                        
    return -1;
}
const Mat4& WeaponObject::getAbsoluteTransformation() const
/* RECON: different 33:34894 */ {
    world::IObject* const object =
        static_cast<world::IObject*>(m_weaponObject->queryInterface(world::IID_IObject));
    if (!object)
    {
        Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/WeaponObject.cpp", 478, "") << "Cant get object";
        return Mat4::getIdentity();
    }
    return object->getAbsoluteTransformation();
}
const Vec3& WeaponObject::getPosition() const
{
    return *reinterpret_cast<const Vec3*>(&getAbsoluteTransformation().m[12]);
}
bool WeaponObject::isReadyToFire() const             { return m_weaponObject->isReadyToUse(); }
float WeaponObject::getHeat() const                  { return m_weaponObject->getHeat(); }
bool WeaponObject::usesHeat() const                  { return m_weaponObject->getUsesHeat(); }
bool WeaponObject::hasHeat() const                   { return m_weaponObject->getHasHeat(); }
bool WeaponObject::getBurst() const
{
    return static_cast<int>(m_weaponObject->getFireRate()) == 2;
}
bool WeaponObject::getIndirect() const               { return m_template->m_indirect; }
int WeaponObject::getProjectileMaterial() const      { return m_template->m_projectileMaterial; }
int WeaponObject::getMaxAmmoInMag() const            { return m_template->m_maxAmmoInMag; }
float WeaponObject::getDrag() const                  { return m_template->m_drag; }
float WeaponObject::getGravityModifier() const       { return m_template->m_gravityModifier; }
float WeaponObject::getExitVelocity() const          { return m_template->m_exitVelocity; }
float WeaponObject::getMinRange() const              { return m_template->m_minRange; }
float WeaponObject::getMaxRange() const              { return m_template->m_maxRange; }
SoldierPose WeaponObject::getFiringPose() const      { return m_template->m_firingPose; }
float WeaponObject::getAllowedDeviation() const      { return m_template->m_allowedDeviation; }
float WeaponObject::getOptimalRangePercentage() const{ return m_template->m_optimalRangePercentage; }
bool WeaponObject::getFiresThroughTransparent() const{ return m_template->m_firesThroughTransparent; }
float WeaponObject::getExplosionRadius() const       { return m_template->m_explosionRadius; }
const int* WeaponObject::getStrengths() const        { return m_template->m_strengths; }
int WeaponObject::getStrength(int index) const       { return m_template->m_strengths[index]; }
int WeaponObject::getWeaponActivate() const          { return m_template->m_weaponActivate; }
int WeaponObject::getWeaponFire() const              { return m_template->m_weaponFire; }
int WeaponObject::getWeaponZoom() const              { return m_template->m_weaponZoom; }
int WeaponObject::getWeaponAltFire() const           { return m_template->m_altFire; }
bool WeaponObject::isZoomed() const                  { return m_weaponObject->getZoom() != 0; }
int WeaponObject::getWeaponState() const             { return m_weaponObject->getWeaponState(); }
int WeaponObject::getMaxAmmo() const                 { return m_template->m_maxAmmo; }
bool WeaponObject::useAimerOnly() const              { return m_template->m_useAimerOnly; }
bool WeaponObject::getIsThrown() const               { return m_template->getIsThrown(); }
float WeaponObject::getSoundSphereRadius() const     { return m_template->m_soundSphereRadius; }
float WeaponObject::calculateDeviation(float skill, double since)
/* RECON: different 33:19487 */ {
    const float unskilled = 1.0f - skill;
    const float elapsed = static_cast<float>(timer()->getGameTime() - since);
    float remaining = m_template->m_deviationCorrectionTime * unskilled - elapsed;
    if (remaining <= 0.0f)
        remaining = 0.0f;
    return (unskilled * 0.25f + remaining * m_template->m_deviationCorrectionRate) *
           m_template->m_deviation;
}
static int stub_60(int*) /* RECON: stub 33:19487 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_60(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_60(a); } return x+y+z; } void WeaponObject::deleteInformation(int side)
{
    if (m_information[side] != kNoInformation)
    {
        if (courier()->getWeaponInfo(m_information[side]))
            courier()->freeWeaponInfo(m_information[side]);
        m_information[side] = kNoInformation;
    }
}
void WeaponObject::deleteAllInformation()
{
    const int sides = static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings)->getNSides() + 1;
    for (int side = 0; side < sides; ++side)
        deleteInformation(side);
}
bool WeaponObject::refillAmmo(float fraction)
{
    const int mags = m_weaponObject->getMaxNrOfMags();
    const int magSize = m_weaponObject->getMagSize();
    const unsigned int amount = static_cast<unsigned int>(static_cast<float>(mags * magSize) * fraction);
    if (amount == 0)
        return false;
    m_weaponObject->reloadAmmo(amount, false);
    return true;
}

 
unsigned int WeaponObject::getInformation(int side, int ownSide)
{
    const unsigned int handle = m_information[side];
    if (handle == kNoInformation)
        return createInformation(side, ownSide);
    return handle;
}

 
 
bool WeaponObject::checkIfInfoExists(unsigned int handle)
{
    return factory()->checkIfWeaponInfoExists(handle);                                  
}

 
float WeaponObject::getReplenishRadius() const
{
    const int type = getWeaponType();
    if (type == WTHeal || type == WTAmmo)
        return m_template->m_replenishRadius;
    return 0.0f;
}

 
void WeaponObject::setBotSkill(float skill, double since, float scale)
/* RECON: different 33:60321 */ {
    const double start = since;
    const double now = timer()->getGameTime();
    const float elapsed = static_cast<float>(now - start);
    float rate = elapsed * m_template->m_deviationCorrectionRate;
    if (rate > 1.0f)
        rate = 1.0f;
    float factor = 1.0f - rate;
    float strength = 1.0f - skill;
    factor = factor * 0.5f;
    strength = strength * m_template->m_deviation;
    factor = factor + 0.5f;
    strength = strength * scale;
    const float deviation = factor * strength;
    m_weaponObject->setAIDeviation(deviation);
}

 
 
 
 
world::IObject* WeaponObject::getProjectile() const  { return m_weaponObject->getProjectile(); }

 
 
bool WeaponObject::setTarget(unsigned int targetId)
{
    if (m_weaponObject->queryInterface(world::IID_IObject))
    {
        world::IObject* const target = gameLogic->getTargetObject(targetId);
        if (target)
        {
            static_cast<world::GenericFireArm*>(m_weaponObject)->setTargetObject(target);
            return true;
        }
    }
    return false;
}

bool WeaponObject::hasTargetLocked() const           { return m_weaponObject->hasTargetLock(); }

 
 
 
IAIObject* WeaponObject::getLockedTarget() const
{
    world::IObject* const target = m_weaponObject->getTargetObject();                   
    if (!target)
        return 0;
    return static_cast<IAIObject*>(
        world::object_detail::LayoutAccess::aiObject(world::getRootParent(target)));
}

 
const std::string& WeaponObject::getName() const
{
    return static_cast<world::IObject*>(m_weaponObject->queryInterface(world::IID_IObject))
        ->getTemplate()->getName();
}

 
void WeaponObject::addRef()
{
    ++m_refCount;
}

 
 
 
 
int WeaponObject::getRef()
{
    return m_refCount;
}

 
WeaponObject::~WeaponObject()
/* RECON: unverified */ {
}

 
int WeaponObject::release()
{
    int refCount = m_refCount; --refCount; m_refCount = refCount;
    if (refCount == 0)
        delete this;
    return refCount;
}

 
void* WeaponObject::queryInterface(unsigned int iid) const
/* RECON: different 33:53893 */ {
    if (iid == IID_IBase || iid == IID_IWeapon)
        return const_cast<WeaponObject*>(this);
    return iid == world::IID_IObjectComponent ? const_cast<WeaponObject*>(this) : 0;
}

}  
}  
}  
