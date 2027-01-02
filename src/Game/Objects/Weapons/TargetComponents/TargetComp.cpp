/* RECON: partial 33:2431 */ #line 1 "Game/Objects/Weapons/TargetComponents/TargetComp.cpp"
 
 
 
#include <iostream> // [CHOSEN, not recovered] retained include for stream operators
#include "TargetComp.h"
#include "../../../../Platform/X87Compat.h"
#include "../../GeometryPartAccess.h"    

#include <algorithm>
#include <cmath>
#include <cstdio> // [CHOSEN, not recovered] removed diagnostic, text guessed
#include <cstdlib> // [CHOSEN, not recovered] retained include for atoi
#include <sstream> // [CHOSEN, not recovered] retained include for string streams

#include "../GenericFireArm.h"
#include "../../Game/TargetObject.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../ObjectLayoutAccess.h"
#include "../../Projectiles/ProjectileCompTemplates.h"
#include "../../../IGame.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/StringUtil.h" // [CHOSEN, not recovered] retained include for equalsIgnoreCase
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {

const std::string defaultSquadNames[] =
{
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

namespace {

IPlayerControlObject* findPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IPlayerControlObject* const result = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (result)
            return result;
    }
    return 0;
}

 
 
 
void geometrySetConnectionEffect(void* geometry, int enabled)
/* RECON: unverified */ {
#if defined(_MSC_VER)
    typedef void (__thiscall *Method)(void*, int);
    const unsigned int slot = 0xD4 / 4;
    void** const vtable = *reinterpret_cast<void***>(geometry);
    reinterpret_cast<Method>(vtable[slot])(geometry, enabled);
#else
     
    geometry_part::setFirstPerson(geometry, static_cast<unsigned int>(enabled));
#endif
}

}  

bool TargetComp::preUpdate() { return false; }

 
 
TargetComp::TargetComp(TargetCompTemplate* objectTemplate)
    : m_targetRefCount(1)
    , m_targetPoint(0.0f, 0.0f, 0.0f)
    , m_onLockWeapon(0)
    , m_onLockWeaponLastTick(0)
    , m_targetObject()
    , m_targetLock(false)
    , m_lockVehicle()
    , m_reloadLatch(false)
    , m_signalChangeTarget(false)
    , m_dword3C(0)
    , m_connectionEffect(0)
    , m_zoomed(false)
    , m_allowTargetSeek(false)
    , m_targetTemplate(objectTemplate)
{
}

TargetComp::~TargetComp()
/* RECON: different 33:15981 33:53564 33:59218 */ {
}
void TargetComp::initComponent(WeaponInitEvent&)
/* RECON: different 33:25987 */ {
    if (!m_targetTemplate->getOnLockChangeToWeaponName().empty())
    {
        IObject* const parent = firearm()->getParent();
        if (parent)
        {
            for (IObject* child = parent->getChild(); child; child = child->getSibling())
            {
                if (compareIgnoreCase(child->getTemplate()->getName(),
                                      m_targetTemplate->getOnLockChangeToWeaponName()) == 0)
                {
                    m_onLockWeapon = static_cast<IWeaponObject*>(
                        child->queryInterface(IID_IWeaponObject));
                }
            }
        }
    }

    if (!m_targetTemplate->getConnectionEffect().empty())
    {
        for (IObject* child = firearm()->getChild(); child; child = child->getSibling())
        {
            if (compareIgnoreCase(child->getTemplate()->getName(),
                                  m_targetTemplate->getConnectionEffect()) == 0)
            {
                m_connectionEffect = static_cast<IObject*>(child->queryInterface(IID_IObject));
                void* const geometry = object_detail::LayoutAccess::geometry(m_connectionEffect);
                if (geometry)
                    geometrySetConnectionEffect(geometry, 1);
                m_connectionEffect->updateFlags(0, 2);
            }
        }
    }
}

void TargetComp::addRef() { ++m_targetRefCount; }

int TargetComp::getRef() { return m_targetRefCount; }

int TargetComp::release()
{
    int remaining = m_targetRefCount; --remaining; m_targetRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* TargetComp::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<TargetComp*>(this);
    if (iid == IID_IObjectComponent)
        return const_cast<TargetComp*>(this);
    if (iid == IID_IWeaponComp)
        return const_cast<IWeaponTargetComp*>(static_cast<const IWeaponTargetComp*>(this));
    if (iid == IID_IWeaponTargetComp)
        return const_cast<IWeaponTargetComp*>(static_cast<const IWeaponTargetComp*>(this));
    return 0;
}

unsigned int TargetComp::getInterfaceID() const { return IID_IWeaponTargetComp; }

void TargetComp::updateComponent(float, unsigned int)
/* RECON: different 33:40130 */ {
    IObject* const target = m_targetObject.get();
    if (target)
    {
        const Vec3& targetPosition = target->getAbsolutePosition();
        const Vec3& weaponPosition = firearm()->getAbsolutePosition();
        const Vec3 delta(targetPosition.x - weaponPosition.x,
                         targetPosition.y - weaponPosition.y,
                         targetPosition.z - weaponPosition.z);
        const float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);

        if (m_targetLock
            && (!static_cast<TargetObject*>(target)->getTargetActive()
                || distance > m_targetTemplate->getMaxDistance()))
        {
            setTargetObject(getTargetObject(), false, 0);
        }
    }

    if (m_connectionEffect)
    {
        if (hasMissileConnection())
            m_connectionEffect->updateFlags(2, 0);
        else
            m_connectionEffect->updateFlags(0, 2);
    }
}

bool TargetComp::isSelectable() const { return true; }
void TargetComp::fireComplete(unsigned int) {}

void TargetComp::postSwitchFireRate(FireRate) {}

bool TargetComp::requestReload(bool) { return true; }
void TargetComp::postReload() {}
void TargetComp::outOfAmmo(bool) {}
void TargetComp::stoppedTracking() {}
void TargetComp::postChangeTarget(IObject*) {}
void TargetComp::stop() {}
void TargetComp::exit() {}
void TargetComp::pickup() {}
void TargetComp::reset() {}
IObject* TargetComp::getTargetObject() const
{
    return m_targetObject.get();
}

float TargetComp::getDynamicVelocity() const { return -1.0f; }

void TargetComp::setAllowTargetSeek(bool allow)
{
    m_allowTargetSeek = allow;
}

bool TargetComp::getSignalChangeTarget()
{
    const bool result = m_signalChangeTarget;
    m_signalChangeTarget = false;
    return result;
}
void TargetComp::fireStop(bool) {}
void TargetComp::projectileWasReset(IObject*) {}
void TargetComp::destroy() {}
void TargetComp::setCurrentProjectile(IObject*) {}
void TargetComp::setTargetDirection(Vec3, Vec3) {}

io::PlayerInputMap TargetComp::getTargetInput() const
{
    return io::PINone;
}

IObject* TargetComp::getProjectile() const { return 0; }

bool TargetComp::getLaunched() { return false; }

unsigned int TargetCompTemplate::getInterfaceID() { return IID_IWeaponTargetCompTemplate; }

void TargetCompTemplate::objectCreated(IObject*) {}

void TargetCompTemplate::objectDestroyed(IObject*) {}

void TargetCompTemplate::setTemplate(IObjectTemplate*) {}

void TargetComp::setZoom(int camera)
{
    m_zoomed = camera > 0;
}

void TargetComp::reload(ReloadState) { m_reloadLatch = true; }

void TargetComp::postFire(WeaponFireEvent&) {}

void TargetComp::setTargetObject(IObject* target, bool locked, IObject* vehicle)
/* RECON: different 33:47107 */ {
    const bool lockChanged = m_targetLock != locked && (target || locked != 1);
    const bool targetChanged = target != m_targetObject.get() || vehicle != m_lockVehicle.get();

    if (!m_targetTemplate->getOnLockChangeToWeaponName().empty() && !m_onLockWeapon)
    {
        WeaponInitEvent event;
        event.firearmTemplate = 0;
        initComponent(event);
    }

    if (targetChanged)
    {
        if (target)
            m_targetObject = target->getWeakPtr();
        else
            m_targetObject = WeakPtr<IObject>();
    }

    if (m_targetTemplate->getTargetSystem() == TSWireGuided && !gameLogic->isServer())
        return;

    if (lockChanged)
        m_targetLock = locked;
    if (m_targetTemplate->getSendVehicleLockWarning() && (lockChanged || targetChanged))
        lockVehicle(vehicle);
}

 
 
void TargetComp::lockVehicle(IObject* vehicle)
/* RECON: different 33:56295 */ {
    if (!vehicle && !m_lockVehicle.get())
        return;

    MissileLockMessage message;
    unsigned char* const bytes = reinterpret_cast<unsigned char*>(&message);
    bytes[1] = 1;
    bytes[2] = m_targetLock;
    message.field08 = firearm()->getObjectId();
    bytes[12] = static_cast<unsigned char>(getTargetType());

    IObject* const oldVehicle = m_lockVehicle.get();
    if (oldVehicle && oldVehicle != vehicle)
    {
        bytes[0] = static_cast<unsigned char>(getLaunched());
        message.field04 = -1;
        if (gameLogic->isServer())
            game->sendMissileMessageToOccupyingPlayers(oldVehicle, message);
        m_lockVehicle = WeakPtr<IObject>();
    }

    if (vehicle)
    {
        bytes[0] = static_cast<unsigned char>(getLaunched());
        message.field04 = getTargetObjectNetworkId();
        if (gameLogic->isServer())
            game->sendMissileMessageToOccupyingPlayers(vehicle, message);
        m_lockVehicle = vehicle->getWeakPtr();
    }
}

void TargetComp::setWeaponState(unsigned int state)
{
    if (m_targetTemplate->getTargetSystem() == TSWireGuided)
        m_targetLock = state == 1;
}

 
unsigned int TargetComp::getWeaponState() const
{
    if (m_targetTemplate->getTargetSystem() == TSWireGuided && m_targetLock)
        return 1;
    return 0;
}

bool TargetComp::requestFire(bool released, bool)
/* RECON: different 33:66807 */ {
    if (released || !m_onLockWeapon)
        return true;
    if (m_onLockWeaponLastTick == static_cast<unsigned int>(WorldPref::getTickCount()))
        return true;
    if (m_targetLock != m_targetTemplate->getOnLockChangeToWeapon())
        return true;

    IPlayer* const player = firearm()->getPlayer();
    if (!player)
        return true;
    IObject* const vehicle = player->getVehicle();
    if (!vehicle || vehicle->getTemplate()->getClassID() != CID_PlayerControlObjectTemplate)
        return true;

    IPlayerControlObject* const pco = findPlayerControlObject(vehicle);
    GenericFireArm* const alternate = static_cast<GenericFireArm*>(
        static_cast<IObject*>(m_onLockWeapon->queryInterface(IID_IObject)));
    alternate->enableWeapon();
    alternate->handleUpdate(0.0f, 0);
    alternate->disableWeapon();
    if (!alternate->busy(false))
    {
        m_onLockWeaponLastTick = static_cast<unsigned int>(WorldPref::getTickCount());
        IObject* const alternateObject = static_cast<IObject*>(
            m_onLockWeapon->queryInterface(IID_IObject));
        pco->toggleOnWeaponLock(alternateObject);
        alternate->handleMessage(static_cast<TemplateMessage>(7), player, false);
    }
    return false;
}
void TargetComp::disable()
{
    setTargetObject(0, false, 0);
}

void TargetComp::enable()
/* RECON: different 33:52212 */ {
    IPlayer* const player = firearm()->getPlayer();
    if (player && getTargetObject())
        static_cast<TargetObject*>(getTargetObject())->setTargetPlayerId(player->getId());
    m_lockVehicle = WeakPtr<IObject>();
    m_zoomed = false;
}

bool TargetComp::hasTargetLock() const
{
    return getTargetObject() != 0 && m_targetLock;
}

int TargetComp::getTargetObjectNetworkId() const
{
    if (m_targetObject.get())
        return static_cast<TargetObject*>(m_targetObject.get())->getTargetObjectId();
    return 0;
}

int TargetComp::getTargetType() const
/* RECON: different 33:67822 */ {
    IObjectTemplate* const projectileTemplate = firearm()->getProjectileTemplate();
    if (projectileTemplate)
    {
        SeekClosestTargetCompTemplate* const seek =
            static_cast<SeekClosestTargetCompTemplate*>(
                projectileTemplate->getComponentFromClassID(CID_SeekClosestTargetCompTemplate));
        if (seek)
            return static_cast<int>(seek->getTargetType());
    }
    return 0;
}

float TargetComp::getMaxTargetDistance() const
/* RECON: different 33:37480 */ {
    IObjectTemplate* const projectileTemplate = firearm()->getProjectileTemplate();
    if (!projectileTemplate)
        return m_targetTemplate->getMaxDistance();
    SeekClosestTargetCompTemplate* const seek =
        static_cast<SeekClosestTargetCompTemplate*>(
            projectileTemplate->getComponentFromClassID(CID_SeekClosestTargetCompTemplate));
    if (!seek)
        return m_targetTemplate->getMaxDistance();
    const float seekDistance = seek->getMaxTargetDistance();
    const float authored = m_targetTemplate->getMaxDistance();
    return authored > seekDistance ? seekDistance : authored;
}

int TargetComp::getTargetSystem() const
{
    return static_cast<int>(m_targetTemplate->getTargetSystem());
}
bool TargetComp::hasMissileConnection() const
{
    return m_targetLock
        && (m_zoomed || !m_targetTemplate->getConnectionEffectOnlyWhenZoomed());
}

TargetCompTemplate::TargetCompTemplate()
    : m_refCount(1)
    , m_targetInput(io::PINone)
    , m_unresolvedString()
    , m_onLockChangeToWeaponName()
    , m_onLockChangeToWeapon(false)
    , m_sendVehicleLockWarning(true)
    , m_connectionEffect()
    , m_connectionEffectOnlyWhenZoomed(false)
    , m_maxDistance(100.0f)
    , m_setTargetAtMaxDistance(false)
    , m_useCameraDirectionToTarget(false)
    , m_targetSystem(TSNone)
{
     
}

void TargetCompTemplate::setOnLockChangeToWeapon(bool enabled, std::string weaponName)
{
    m_onLockChangeToWeaponName = weaponName;
    m_onLockChangeToWeapon = enabled;
}

bool TargetCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (m_targetInput != io::PINone)
        script << "ObjectTemplate.target.targetInput " << m_targetInput << std::endl;
    if (!m_onLockChangeToWeaponName.empty())
        script << "ObjectTemplate.target.onLockChangeToWeapon "
               << m_onLockChangeToWeapon << " " << m_onLockChangeToWeaponName << std::endl;
    if (m_maxDistance != 100.0f)
        script << "ObjectTemplate.target.maxDistance " << m_maxDistance << std::endl;
    if (m_setTargetAtMaxDistance)
        script << "ObjectTemplate.target.setTargetAtMaxDistance "
               << m_setTargetAtMaxDistance << std::endl;
    if (m_targetSystem != TSNone)
        script << "ObjectTemplate.target.targetSystem " << m_targetSystem << std::endl;
    if (!m_connectionEffect.empty())
        script << "ObjectTemplate.target.connectionEffect " << m_connectionEffect << std::endl;
    if (m_connectionEffectOnlyWhenZoomed)
        script << "ObjectTemplate.target.connectionEffectOnlyWhenZoomed "
               << m_connectionEffectOnlyWhenZoomed << std::endl;
    if (m_useCameraDirectionToTarget)
        script << "ObjectTemplate.target.useCameraDirectionToTarget "
               << m_useCameraDirectionToTarget << std::endl;
    if (!m_sendVehicleLockWarning)
        script << "ObjectTemplate.target.sendVehicleLockWarning "
               << m_sendVehicleLockWarning << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}
bool TargetComp::busy() { return false; }
void TargetCompTemplate::addRef() { ++m_refCount; }
int TargetCompTemplate::getRef() { return m_refCount; }
int TargetCompTemplate::release()
/* RECON: different 33:22272 */ {
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* TargetCompTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<TargetCompTemplate*>(this);
    if (iid == IID_IObjectTemplateComponent)
        return const_cast<TargetCompTemplate*>(this);
    if (iid == IID_IWeaponCompTemplate)
        return const_cast<TargetCompTemplate*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return const_cast<io::IConsoleSaveable*>(static_cast<const io::IConsoleSaveable*>(this));
    return 0;
}

unsigned int TargetCompTemplate::getClassID() const { return CID_TargetCompTemplate; }

void* TargetCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == CID_TargetCompTemplate ? this : 0;
}

 
std::ostream& operator<<(std::ostream& stream, TargetSystem value)
/* RECON: different 33:30360 */ {
    const char* name;
    switch (value)
    {
    case TSNone:        name = "TSNone";        break;
    case TSHeatSeeking: name = "TSHeatSeeking"; break;
    case TSLaserGuided: name = "TSLaserGuided"; break;
    case TSWireGuided:  name = "TSWireGuided";  break;
    case TSTVGuided:    name = "TSTVGuided";    break;
    case TSParabellic:  name = "TSParabellic";  break;
    default: return stream;
    }
    stream << name;
    return stream;
}

std::istream& operator>>(std::istream& stream, TargetSystem& value) // [CHOSEN, not recovered] parameter names retained from reconstruction
{
    std::string token; // [CHOSEN, not recovered] local name retained from reconstruction
    stream >> token;
    std::ostringstream normalized; // [CHOSEN, not recovered] local name retained from reconstruction
    if (token.length() == 1)
    {
        normalized << static_cast<TargetSystem>(std::atoi(token.c_str()));
        token = normalized.str();
    }

    if (equalsIgnoreCase(token, "TSNone")) value = TSNone;
    else if (equalsIgnoreCase(token, "TSWireGuided")) value = TSWireGuided;
    else if (equalsIgnoreCase(token, "TSTVGuided")) value = TSTVGuided;
    else if (equalsIgnoreCase(token, "TSHeatSeeking")) value = TSHeatSeeking;
    else if (equalsIgnoreCase(token, "TSLaserGuided")) value = TSLaserGuided;
    else if (equalsIgnoreCase(token, "TSParabellic")) value = TSParabellic;
    else if (false) // [CHOSEN, not recovered] removed diagnostic, text guessed
    { // [CHOSEN, not recovered] removed diagnostic, text guessed
        std::ostringstream error; // [CHOSEN, not recovered] removed diagnostic, text guessed
        error << "Unknown TargetSystem: " << token; // [CHOSEN, not recovered] removed diagnostic, text guessed
        char message[64]; // [CHOSEN, not recovered] removed diagnostic, text guessed
        snprintf(message, sizeof(message), "%s(%d): %s", // [CHOSEN, not recovered] removed diagnostic, text guessed
                 __FILE__, __LINE__, error.str().c_str()); // [CHOSEN, not recovered] removed diagnostic, text guessed
    } // [CHOSEN, not recovered] removed diagnostic, text guessed
    return stream;
}

}  
}  
}  
/* RECON: missing 33:12813 dice::hfe::world::IWeaponTargetComp::~IWeaponTargetComp */
/* RECON: missing 33:21492 dice::hfe::world::IWeaponTargetComp::~IWeaponTargetComp */
/* RECON: missing 33:47494 dice::hfe::world::IWeaponTargetComp::postChangeTarget */
/* RECON: missing 33:66149 dice::hfe::world::IWeaponTargetComp::stoppedTracking */
