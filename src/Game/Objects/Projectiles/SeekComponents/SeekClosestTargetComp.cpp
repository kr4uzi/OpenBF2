/* RECON: partial 33:2570 */ #line 1 "Game/Objects/Projectiles/SeekComponents/SeekClosestTargetComp.cpp"
 

#include "SeekClosestTargetComp.h"
#include "../../TickConversion.h"

#include <new>
#include <sstream>
#include <string>

#include "../ProjectileCompTemplates.h"
#include "../../Game/TargetObject.h"
#include "../../IObject.h"
#include "../../../IGame.h"
#include "../../../IGameLogic.h"
#include "../../../SingletonServer.h"
#include "../../../Utility/Vars.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {

float* const g_ignoreFriendlyTimer = Vars::getFloat("ignoreFriendlyTimer", 1.0f);

 
 
 
float defaultReLockDelay = 3.0f;

 
SeekClosestTargetComp::SeekClosestTargetComp(SeekClosestTargetCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_targetObject()
    , m_lockedVehicle()
    , m_reLockPending(false)
    , m_forcedTarget(false)
    , m_pendingVehicle()
    , m_reLockStartTick(0)
    , m_template(objectTemplate)
    , m_ignoreFriendlyElapsed(0.0f)
/* RECON: different 33:15035 33:45077 */ {
    m_targetObject = WeakPtr<IObject>();
    m_lockedVehicle = WeakPtr<IObject>();
    m_pendingVehicle = WeakPtr<IObject>();
}

 
 
SeekClosestTargetComp::~SeekClosestTargetComp()
/* RECON: different 33:25069 33:46421 33:63226 */ {
    lockVehicle(0);
}

void SeekClosestTargetComp::addRef() { ++m_refCount; }
int SeekClosestTargetComp::getRef() { return m_refCount; }

int SeekClosestTargetComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* SeekClosestTargetComp::queryInterface(unsigned int iid) const
/* RECON: different 33:20761 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<SeekClosestTargetComp*>(this));
    if (iid == IID_IProjectileComp)
        return static_cast<IProjectileSeekComp*>(const_cast<SeekClosestTargetComp*>(this));
    return iid == IID_IProjectileSeekComp
        ? static_cast<IProjectileSeekComp*>(const_cast<SeekClosestTargetComp*>(this))
        : 0;
}

unsigned int SeekClosestTargetComp::getInterfaceID() const
{
    return IID_IProjectileSeekComp;
}

bool SeekClosestTargetComp::hasUpdate() const
{
    return true;
}

 
 
 
void SeekClosestTargetComp::updateComponent(float seconds, unsigned int)
{
    const unsigned int launchTick = static_cast<unsigned int>(
        static_cast<GenericProjectile*>(m_initObject)->m_dword1BC);
    const unsigned int trackingDelay = static_cast<unsigned int>(
        m_template->getTrackingDelayTick());
    if (launchTick + trackingDelay <= static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        checkTarget();
        seekForBestTarget();
        if (*g_ignoreFriendlyTimer > m_ignoreFriendlyElapsed)
            m_ignoreFriendlyElapsed += seconds;
    }
}

 
 
void SeekClosestTargetComp::activate()
{
    m_targetObject = WeakPtr<IObject>();
    m_reLockPending = false;
    m_pendingVehicle = WeakPtr<IObject>();
    m_forcedTarget = false;
    m_ignoreFriendlyElapsed = 0.0f;
}

void SeekClosestTargetComp::setTargetObject(IObject* target, bool forced)
{
    if (target)
        m_targetObject = target->getWeakPtr();
    else
        m_targetObject = WeakPtr<IObject>();

     
    lockVehicle(getRootParent(target));

     
     
    if (forced)
        m_forcedTarget = true;
}

IObject* SeekClosestTargetComp::getTargetObject() const
{
    return m_targetObject.get();
}

int SeekClosestTargetComp::getTrackingDelayTick() const
{
    return m_template->getTrackingDelayTick();
}

float SeekClosestTargetComp::getMaxTargetDistance() const
{
    return m_template->getMaxTargetDistance();
}

float SeekClosestTargetComp::getMaxTargetAngle() const
{
    return m_template->getMaxTargetAngle();
}

TargetType SeekClosestTargetComp::getTargetType() const
{
    return m_template->getTargetType();
}

int SeekClosestTargetComp::getTargetObjectNetworkId() const
{
    if (!m_targetObject.get())
        return -1;
    return static_cast<TargetObject*>(m_targetObject.get())->getTargetObjectId();
}

 
 
 
void SeekClosestTargetComp::lockVehicle(IObject* vehicle)
/* RECON: different 33:20685 */ {
    if (!vehicle && !m_lockedVehicle.get())
        return;
    if (vehicle == m_lockedVehicle.get())
        return;

    MissileLockMessage message;
    unsigned char* const bytes = reinterpret_cast<unsigned char*>(&message);
    bytes[1] = 1;
    message.field08 = m_initObject->getObjectId();
    bytes[12] = static_cast<unsigned char>(getTargetType());
    bytes[2] = 1;

    if (m_lockedVehicle.get() && m_lockedVehicle.get() != vehicle)
    {
        bytes[0] = 1;
        message.field04 = -1;
        game->sendMissileMessageToOccupyingPlayers(m_lockedVehicle.get(), message);

        if (SingletonServer::m_iNametagManager)
        {
            SingletonServer::m_iNametagManager->removeItem(
                2, getRootParent(getObject()));
        }
        m_lockedVehicle = WeakPtr<IObject>();
    }

    if (vehicle)
    {
        bytes[0] = 1;
        message.field04 = getTargetObjectNetworkId();
        game->sendMissileMessageToOccupyingPlayers(vehicle, message);
        m_lockedVehicle = vehicle->getWeakPtr();

        if (SingletonServer::m_iNametagManager)
            SingletonServer::m_iNametagManager->addTouchItem(getRootParent(getObject()));
    }
}

void SeekClosestTargetComp::seekForBestTarget()
{
    bool ordinaryTargetType = true; // [CHOSEN, not recovered] local flag name retained
    if (static_cast<int>(m_template->getTargetType()) == 3) // [CHOSEN, not recovered] integer cast for type comparison
        ordinaryTargetType = false; // [CHOSEN, not recovered] local flag name retained

    IObject* const candidate = gameLogic->findBestTargetObject( // [CHOSEN, not recovered] local name and const qualification
        m_initObject->getAbsolutePosition(), // [CHOSEN, not recovered] pass position directly by reference
        *reinterpret_cast<const Vec3*>(&m_initObject->getAbsoluteTransformation().m[8]), // [CHOSEN, not recovered] cast for matrix offset 0x20
        *reinterpret_cast<const TargetType*>(reinterpret_cast<const char*>(m_template) + 0x14), // [CHOSEN, not recovered] byte access to target type
        *reinterpret_cast<const float*>(reinterpret_cast<const char*>(m_template) + 0x10), // [CHOSEN, not recovered] byte access to maximum distance
        *reinterpret_cast<const float*>(reinterpret_cast<const char*>(m_template) + 0x0c), // [CHOSEN, not recovered] byte access to maximum angle
        static_cast<GenericProjectile*>(m_initObject)->getLauncherVehicle(), // [CHOSEN, not recovered] cast at vehicle call
        static_cast<GenericProjectile*>(m_initObject)->getLauncherWeapon(), // [CHOSEN, not recovered] cast at weapon call
        *reinterpret_cast<const float*>(reinterpret_cast<const char*>(m_template) + 0x28), // [CHOSEN, not recovered] byte access to direction bonus
        m_initObject, // [CHOSEN, not recovered] direct member as argument
        ordinaryTargetType, // [CHOSEN, not recovered] reuse named flag for both arguments
        ordinaryTargetType, // [CHOSEN, not recovered] reuse named flag for both arguments
        *g_ignoreFriendlyTimer > m_ignoreFriendlyElapsed); // [CHOSEN, not recovered] compare timer directly in call

    IObject* const candidateVehicle = candidate ? getRootParent(candidate) : 0; // [CHOSEN, not recovered] local name and conditional form

    if (m_template->getReLockDelayTick() && candidateVehicle && m_forcedTarget && !m_targetObject.get()) // [CHOSEN, not recovered] group conditions for delayed relocking
    {
        if (!m_reLockPending && m_pendingVehicle.get() != candidateVehicle) // [CHOSEN, not recovered] paired tests and local name
        {
            m_reLockPending = true; // [CHOSEN, not recovered] direct assignment of pending flag
            m_pendingVehicle = candidateVehicle->getWeakPtr(); // [CHOSEN, not recovered] use named parent for weak assignment
            m_reLockStartTick = static_cast<unsigned int>(WorldPref::getTickCount()); // [CHOSEN, not recovered] explicit unsigned conversion retained
        }

        if (m_reLockPending // [CHOSEN, not recovered] group pending and tick tests
            && m_reLockStartTick + *reinterpret_cast<const int*>(reinterpret_cast<const char*>(m_template) + 0x24) // [CHOSEN, not recovered] direct delay field after start tick
               < static_cast<unsigned int>(WorldPref::getTickCount())) // [CHOSEN, not recovered] explicit unsigned comparison form
        {
            m_targetObject = candidate->getWeakPtr(); // [CHOSEN, not recovered] use named candidate for weak assignment
            m_reLockPending = false; // [CHOSEN, not recovered] direct assignment of pending flag
            m_forcedTarget = false; // [CHOSEN, not recovered] direct assignment of forced flag
        }
    }
    else // [CHOSEN, not recovered] shared fallback for four tests
        setTargetObject(candidate, false); // [CHOSEN, not recovered] local candidate in fallback call
}

 
void SeekClosestTargetComp::checkTarget()
{
    TargetObject* const target = static_cast<TargetObject*>(m_targetObject.get());
    if (target && !target->getTargetActive())
        m_targetObject = WeakPtr<IObject>();
}

 
 
SeekClosestTargetCompTemplate::SeekClosestTargetCompTemplate()
    : m_refCount(1)
    , m_maxAngleLock(0.78539818525314331055f)  
     
    , m_maxTargetDistance(9999.0f)
    , m_targetType(static_cast<TargetType>(2))  
    , m_directionBonus(0.0f)
{
    setTrackingDelay(0.2f);
    setReLockDelay(0.0f);
}

void SeekClosestTargetCompTemplate::addRef() { ++m_refCount; }
int SeekClosestTargetCompTemplate::getRef() { return m_refCount; }

int SeekClosestTargetCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* SeekClosestTargetCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:14318 */ {
    SeekClosestTargetCompTemplate* const self =
        const_cast<SeekClosestTargetCompTemplate*>(this);
    if (iid == IID_IBase
        || iid == IID_IObjectTemplateComponent
        || iid == IID_IProjectileCompTemplate)
    {
        return static_cast<IObjectTemplateComponent*>(self);
    }
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int SeekClosestTargetCompTemplate::getClassID() const
{
    return CID_SeekClosestTargetCompTemplate;
}

unsigned int SeekClosestTargetCompTemplate::getInterfaceID()
{
    return IID_IProjectileSeekCompTemplate;
}

IObjectComponent* SeekClosestTargetCompTemplate::createComponent()
{
    return new SeekClosestTargetComp(this);
}

void SeekClosestTargetCompTemplate::objectCreated(IObject*) {}
void SeekClosestTargetCompTemplate::objectDestroyed(IObject*) {}
void SeekClosestTargetCompTemplate::setTemplate(IObjectTemplate*) {}

void* SeekClosestTargetCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

void SeekClosestTargetCompTemplate::setTrackingDelay(float seconds)
{
     
    m_trackingDelay = seconds;
    m_trackingDelayTick = tick_conversion::unspilled(seconds);
}

void SeekClosestTargetCompTemplate::setReLockDelay(float seconds)
{
     
    m_reLockDelay = seconds;
    m_reLockDelayTick = tick_conversion::unspilled(seconds);
}

float SeekClosestTargetCompTemplate::getMaxAngleLock() const
{
    return m_maxAngleLock * 57.2957763671875f;
}

void SeekClosestTargetCompTemplate::setMaxAngleLock(float degrees)
{
    m_maxAngleLock = degrees * 0.01745329238474369049f;
}

bool SeekClosestTargetCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    script << "ObjectTemplate.seek.targetType " << m_targetType << std::endl;
    script << "ObjectTemplate.seek.trackingDelay " << m_trackingDelay << std::endl;
    script << "ObjectTemplate.seek.maxAngleLock " << getMaxAngleLock() << std::endl;
    script << "ObjectTemplate.seek.maxDistLock " << m_maxTargetDistance << std::endl;
    if (m_directionBonus != 0.0f)
        script << "ObjectTemplate.seek.directionBonus " << m_directionBonus << std::endl;
    if (m_reLockDelay != defaultReLockDelay)
        script << "ObjectTemplate.seek.reLockTime " << m_reLockDelay << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
