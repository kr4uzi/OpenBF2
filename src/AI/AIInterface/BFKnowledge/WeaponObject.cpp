/* RECON: partial 33:4395 */ #line 1 "AI/AIInterface/BFKnowledge/WeaponObject.cpp"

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
namespace ai {

namespace {

IAIGame* game() /* RECON: unverified */ { return static_cast<IAIGame*>(CommonSingletonServer::m_iaiGame); }
const IBFTimer* timer() /* RECON: unverified */ { return static_cast<const IBFTimer*>(CommonSingletonServer::m_iBFTimer); }
IInformationFactory* factory()
/* RECON: unverified */ {
    return static_cast<IInformationFactory*>(BFSingletonServer::m_iInformationFactory);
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

 
WeaponObject::~WeaponObject()
/* RECON: different 33:22612 33:60781 */ {
}

 
void WeaponObject::addRef()
{
    ++m_refCount;
}

int WeaponObject::getRef()
{
    return m_refCount;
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
    if (iid == world::IID_IObjectComponent)
        return const_cast<WeaponObject*>(this);
    return 0;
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
    world::IObjectTemplateComponent* const ammoTemplate =
        const_cast<world::IObjectTemplate*>(object->getTemplate())
            ->queryComponent(world::IID_IWeaponAmmoCompTemplate);                     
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
        if (projectileTemplate->getComponentFromClassID(world::CID_ResurrectCollisionCompTemplate))
            weaponType = WTResurrect;                                                    
        else if (projectileTemplate->getComponentFromClassID(world::CID_StickyCollisionCompTemplate))
            weaponType = WTC4;
    }

    float gravityModifier = 1.0f;
    float drag;
    if (projectileSimpleTemplate)
    {
        gravityModifier = projectileSimpleTemplate->m_gravityModifier;
        const float mass = projectileSimpleTemplate->m_mass;
        drag = projectileSimpleTemplate->m_drag;
        switch (projectileSimpleTemplate->m_physicsType)
        {
        case 0:
            break;
        case 1:
        case 2:
            drag = static_cast<float>(static_cast<double>(drag) / mass
                                      * static_cast<double>(0.031415928f));
            break;
        case 3:
        case 4:
            if (drag != 0.0f)
                drag = 0.3f;
            break;
        default:
            Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/WeaponObject.cpp", 189, "")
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
    int itemIndex = -1;
    if (world::IItemObject* const item =
            static_cast<world::IItemObject*>(object->queryInterface(world::IID_IItemObject)))
        itemIndex = item->getItemIndex();                                                
    const WeaponGuidingSystem guidingSystem = targetSystemToWeaponGuidingSystem(
        static_cast<world::TargetSystem>(m_weaponObject->getTargetSystemType()));        

    world::IWeaponZoomComp* const zoom = static_cast<world::IWeaponZoomComp*>(
        object->queryComponent(world::IID_IWeaponZoomComp, world::IID_IWeaponZoomComp));
    io::PlayerInputMap zoomInput = io::PINone;
    if (zoom && zoom->canZoom())
    {
        world::IObjectTemplateComponent* const zoomTemplate =
            const_cast<world::IObjectTemplate*>(object->getTemplate())
                ->queryComponent(world::IID_IWeaponZoomCompTemplate);
        if (zoomTemplate->getClassID() == world::CID_DefaultZoomCompTemplate &&
            static_cast<world::DefaultZoomCompTemplate*>(zoomTemplate)->getZoomLod())
            zoomInput = zoom->getInput();
    }
    world::IWeaponFireComp* const fire = static_cast<world::IWeaponFireComp*>(
        object->queryComponent(world::IID_IWeaponFireComp, world::IID_IWeaponFireComp));
    io::PlayerInputMap altFireInput = io::PINone;
    if (fire)
        altFireInput = fire->getAltFireInput();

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

 
bool WeaponObject::update()
{
    return true;
}

 
unsigned int WeaponObject::getInformation(int side, int ownSide)
{
    const unsigned int handle = m_information[side];
    if (handle == kNoInformation)
        return createInformation(side, ownSide);
    return handle;
}

 
unsigned int WeaponObject::createInformation(int side, int ownSide)
/* RECON: different 33:26942 */ {
    return createInformation(timer()->getGameTime(), side, ownSide);
}

 
 
unsigned int WeaponObject::createInformation(double  , int side, int ownSide)
/* RECON: different 33:44978 */ {
    const unsigned int handle = m_information[side];
    if (checkIfInfoExists(handle))
        return handle;
    const unsigned int created = static_cast<unsigned int>(
        factory()->requestWeaponInfo(handle, this, side == ownSide));
    m_information[side] = created;
    return created;
}

 
void WeaponObject::deleteInformation(int side)
/* RECON: different 33:55943 */ {
    if (m_information[side] != kNoInformation)
    {
        IAIInformationCourier* const courier =
            static_cast<IAIInformationCourier*>(CommonSingletonServer::m_iaiInformationCourier);
        if (courier->getWeaponInfo(m_information[side]))
            courier->freeWeaponInfo(m_information[side]);
        m_information[side] = kNoInformation;
    }
}

 
void WeaponObject::deleteAllInformation()
/* RECON: unverified 33:66876 */ {
    const int sides = static_cast<IAISettings*>(CommonSingletonServer::m_iaiSettings)->getNSides() + 1;
    for (int side = 0; side < sides; ++side)
        deleteInformation(side);
}

 
 
const Mat4& WeaponObject::getAbsoluteTransformation() const
/* RECON: different 33:34894 */ {
    world::IObject* const object =
        static_cast<world::IObject*>(m_weaponObject->queryInterface(world::IID_IObject));
    if (object)
        return object->getAbsoluteTransformation();
    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/WeaponObject.cpp", 478, "") << "Cant get object";
    return Mat4::getIdentity();
}

 
const Vec3& WeaponObject::getPosition() const
{
    return *reinterpret_cast<const Vec3*>(&getAbsoluteTransformation().m[12]);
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

 
int WeaponObject::getWeaponActivate() const          { return m_template->m_weaponActivate; }
int WeaponObject::getWeaponFire() const              { return m_template->m_weaponFire; }
int WeaponObject::getWeaponZoom() const              { return m_template->m_weaponZoom; }
int WeaponObject::getWeaponAltFire() const           { return m_template->m_altFire; }
bool WeaponObject::isZoomed() const                  { return m_weaponObject->getZoom() != 0; }
int WeaponObject::getWeaponState() const             { return m_weaponObject->getWeaponState(); }
float WeaponObject::getDrag() const                  { return m_template->m_drag; }
float WeaponObject::getGravityModifier() const       { return m_template->m_gravityModifier; }
float WeaponObject::getExitVelocity() const          { return m_template->m_exitVelocity; }
float WeaponObject::getMinRange() const              { return m_template->m_minRange; }
float WeaponObject::getMaxRange() const              { return m_template->m_maxRange; }
float WeaponObject::getOptimalRangePercentage() const{ return m_template->m_optimalRangePercentage; }
SoldierPose WeaponObject::getFiringPose() const      { return m_template->m_firingPose; }
float WeaponObject::getAllowedDeviation() const      { return m_template->m_allowedDeviation; }
bool WeaponObject::getFiresThroughTransparent() const{ return m_template->m_firesThroughTransparent; }
const int* WeaponObject::getStrengths() const        { return m_template->m_strengths; }
int WeaponObject::getStrength(int index) const       { return m_template->m_strengths[index]; }
float WeaponObject::getExplosionRadius() const       { return m_template->m_explosionRadius; }
bool WeaponObject::getIsThrown() const               { return m_template->getIsThrown(); }
bool WeaponObject::useAimerOnly() const              { return m_template->m_useAimerOnly; }
int WeaponObject::getFireRate() const                { return m_template->m_fireRate; }
int WeaponObject::getAmmo() const                    { return m_weaponObject->getTotalAmmo(); }
int WeaponObject::getAmmoInMag(int mag) const
{
    return m_weaponObject->getAmmoInMag(static_cast<unsigned int>(mag));
}
int WeaponObject::getMaxAmmo() const                 { return m_template->m_maxAmmo; }
int WeaponObject::getMaxAmmoInMag() const            { return m_template->m_maxAmmoInMag; }
bool WeaponObject::hasAutoReload() const             { return m_weaponObject->getAutoReload(); }
float WeaponObject::getReloadTime() const            { return m_weaponObject->getReloadTime(); }
int WeaponObject::getWeaponType() const              { return m_template->m_weaponType; }
int WeaponObject::getWeaponGuidingSystem() const     { return m_template->m_weaponGuidingSystem; }
void WeaponObject::setTimeOfFiring(double time)      { m_timeOfFiring = time; }
double WeaponObject::getTimeOfFiring() const         { return m_timeOfFiring; }
bool WeaponObject::getIndirect() const               { return m_template->m_indirect; }
float WeaponObject::getHeat() const                  { return m_weaponObject->getHeat(); }
bool WeaponObject::hasHeat() const                   { return m_weaponObject->getHasHeat(); }
bool WeaponObject::usesHeat() const                  { return m_weaponObject->getUsesHeat(); }
bool WeaponObject::isReadyToFire() const             { return m_weaponObject->isReadyToUse(); }
float WeaponObject::getSoundSphereRadius() const     { return m_template->m_soundSphereRadius; }
int WeaponObject::getProjectileMaterial() const      { return m_template->m_projectileMaterial; }
world::IObject* WeaponObject::getProjectile() const  { return m_weaponObject->getProjectile(); }
bool WeaponObject::hasTargetLocked() const           { return m_weaponObject->hasTargetLock(); }

 
int WeaponObject::getCurrentAmmo() const
{
    int ammo = 0;
    const int mags = m_weaponObject->getCurrentNrOfMags();                              
    for (int mag = 0; mag < mags; ++mag)
        ammo += m_weaponObject->getAmmoInMag(static_cast<unsigned int>(mag));
    return ammo;
}

 
 
int WeaponObject::getCurrentMagSize() const
{
    return m_weaponObject->getCurrentNrOfMags();
}

 
int WeaponObject::getNumberOfMags() const
{
    if (m_weaponObject->getTotalAmmo() >= 0)
        return m_weaponObject->getMaxNrOfMags();                                        
    return -1;
}

 
bool WeaponObject::getBurst() const
{
    return static_cast<int>(m_weaponObject->getFireRate()) == 2;
}

 
 
 
 
bool WeaponObject::refillAmmo(float fraction)
/* RECON: different 33:42318 */ {
    const int magSize = m_weaponObject->getMagSize();                                   
    const int mags = m_weaponObject->getMaxNrOfMags();                                  
    const int amount = static_cast<int>(static_cast<double>(magSize * mags) * fraction);
    if (amount == 0)
        return false;
    m_weaponObject->reloadAmmo(static_cast<unsigned int>(amount), false);               
    return true;
}

 
 
bool WeaponObject::setFakeFire(bool  )
/* RECON: different 33:58503 */ {
    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/WeaponObject.cpp", 402, "")
        << "Make weapon use fake fire.";
    return false;
}

bool WeaponObject::getFakeFire() const
/* RECON: different 33:39096 */ {
    Debug(DebugTypeError, "AI/AIInterface/BFKnowledge/WeaponObject.cpp", 410, "")
        << "Make weapon use fake fire.";
    return false;
}

 
 
 
float WeaponObject::calculateDeviation(float skill, double since)
/* RECON: different 33:19487 */ {
    const float unskilled = static_cast<float>(1.0 - static_cast<double>(skill));
    const float elapsed = static_cast<float>(timer()->getGameTime() - since);
    double remaining = static_cast<double>(m_template->m_deviationCorrectionTime) * unskilled - elapsed;
    if (remaining <= 0.0)
        remaining = 0.0;
    return static_cast<float>((static_cast<double>(unskilled) * 0.25 +
                               remaining * m_template->m_deviationCorrectionRate) *
                              m_template->m_deviation);
}

 
bool WeaponObject::checkIfInfoExists(unsigned int handle)
/* RECON: different 33:40193 */ {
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
#if DEDICATED && !defined(_MSC_VER)
    const double now=timer()->getGameTime();
    const float deviation=adapter_event_arithmetic::botDeviation(now,since,
        m_template->m_deviationCorrectionRate,skill,m_template->m_deviation,scale);
#else
    double t = (timer()->getGameTime() - since) * static_cast<double>(m_template->m_deviationCorrectionRate);
    if (t > 1.0)
        t = 1.0;
    const float deviation = static_cast<float>(
        ((((1.0 - t) + 1.0) * 0.5) * (1.0 - static_cast<double>(skill))) *
        static_cast<double>(m_template->m_deviation) * static_cast<double>(scale));
#endif
    m_weaponObject->setAIDeviation(deviation);                                          
}

 
bool WeaponObject::setTarget(unsigned int targetId)
/* RECON: different 33:51185 */ {
    if (!m_weaponObject->queryInterface(world::IID_IObject))
        return false;
    world::IObject* const target = gameLogic->getTargetObject(targetId);                
    if (!target)
        return false;
    static_cast<world::GenericFireArm*>(m_weaponObject)->setTargetObject(target);
    return true;
}

 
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

}  
}  
}  
/* RECON: missing 33:46806 dice::hfe::ai::IWeapon::~IWeapon */
/* RECON: missing 33:48502 dice::hfe::ai::IWeapon::~IWeapon */
