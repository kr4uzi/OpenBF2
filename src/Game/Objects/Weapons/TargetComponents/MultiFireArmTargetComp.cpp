/* RECON: partial 33:2415 */ #line 1 "Game/Objects/Weapons/TargetComponents/MultiFireArmTargetComp.cpp"
 
 
 
#include <iostream>
#include "MultiFireArmTargetComp.h"
#include "../../TickConversion.h"

#include <sstream>

#include "../GenericFireArm.h"
#include "../../Game/TargetObject.h"
#include "../../ICameraObject.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../Projectiles/GenericProjectile.h"
#include "../../../IGame.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Scene/Object/PlayerManager.h"
#include "../../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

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

namespace {

IPlayerControlObject* findPco(IObject* object)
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

GenericProjectile* projectileFromObject(IObject* object)
/* RECON: unverified */ {
    if (!object || !object->queryInterface(IID_IProjectileObject))
        return 0;
    return static_cast<GenericProjectile*>(object);
}

}  

MultiFireArmTargetComp::MultiFireArmTargetComp(MultiFireArmTargetCompTemplate* objectTemplate)
    : TargetComp(objectTemplate)
    , m_leafRefCount(1)
    , m_acquiredFeedbackPending(false)
    , m_losingLock(false)
    , m_transitionTick(0)
    , m_targetChangeTick(0)
    , m_multiTemplate(objectTemplate)
{
}

 
MultiFireArmTargetComp::~MultiFireArmTargetComp()
{
}

void MultiFireArmTargetComp::addRef() { ++m_leafRefCount; }
int MultiFireArmTargetComp::getRef() { return m_leafRefCount; }

int MultiFireArmTargetComp::release()
{
    int remaining = m_leafRefCount; --remaining; m_leafRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* MultiFireArmTargetComp::queryInterface(unsigned int iid) const
/* RECON: different 33:31442 */ {
    MultiFireArmTargetComp* const self = const_cast<MultiFireArmTargetComp*>(this);
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return self;
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponComp*>(static_cast<IWeaponTargetComp*>(self));
    if (iid == IID_IWeaponTargetComp)
        return static_cast<IWeaponTargetComp*>(self);
    return 0;
}

unsigned int MultiFireArmTargetComp::getInterfaceID() const
{
    return IID_IWeaponTargetComp;
}

bool MultiFireArmTargetComp::busy()
{
    return false;
}

void MultiFireArmTargetComp::updateComponent(float, unsigned int)
/* RECON: different 33:11059 */ {
    IPlayer* const player = firearm()->getPlayer();

    if (m_multiTemplate->getTargetSystem() == TSLaserGuided)
    {
        TargetObject* const target = static_cast<TargetObject*>(getTargetObject());
        if (target)
        {
            if (target->getTargetActive())
            {
                if (m_acquiredFeedbackPending
                    && m_targetChangeTick + 35 < WorldPref::getTickCount())
                {
                    if (player == playerManager->getLocalHumanPlayer()
                        && !player->getIsAIPlayer())
                    {
                        game->localRadioMessage(TCPlayer, "target_aquired");
                    }
                    m_acquiredFeedbackPending = false;
                }
            }
            else if (player == playerManager->getLocalHumanPlayer()
                     && !player->getIsAIPlayer())
            {
                game->localRadioMessage(TCPlayer, "target_lost");
            }
        }
    }

    const TargetSystem system = m_multiTemplate->getTargetSystem();
    if (system == TSHeatSeeking || system == TSLaserGuided)
    {
        Vec3 direction( 0.0f, 0.0f, 0.0f );
        if (m_multiTemplate->getUseCameraDirectionToTarget()
            && player && player->getCamera())
        {
            ICameraObject* const camera = player->getCamera();
            IObject* const cameraObject = static_cast<IObject*>(
                camera->queryInterface(IID_IObject));
            const Mat4& transform = cameraObject->getAbsoluteTransformation();
            direction.x = transform.m[8];
            direction.y = transform.m[9];
            direction.z = transform.m[10];
        }
        else
        {
            const Mat4& transform = firearm()->getAbsoluteTransformation();
            direction.x = transform.m[8];
            direction.y = transform.m[9];
            direction.z = transform.m[10];
        }

        IObject* candidate = 0;
        IPlayerControlObject* const pco = findPco(firearm());
        bool isActiveWeapon = false;
        for (int index = 0; index <= 2; ++index)
        {
            if (pco->getActiveWeapon(index) == firearm())
            {
                isActiveWeapon = true;
                break;
            }
        }

        if (isActiveWeapon && m_allowTargetSeek)
        {
            candidate = gameLogic->findBestTargetObject(
                firearm()->getAbsolutePosition(), direction,
                static_cast<TargetType>(TargetComp::getTargetType()),
                getMaxTargetDistance(),
                m_multiTemplate->getLockAngle() * 0.017453292f,
                getRootParent(firearm()), firearm(), 0.0f, firearm(), true, true, true);
        }

        IObject* const current = getTargetObject();
        if (candidate == current)
        {
            if (m_losingLock)
                m_losingLock = false;
        }
        else if (!hasTargetLock())
        {
            setTargetObject(candidate, false, getRootParent(candidate));
        }
        else
        {
            if (!m_losingLock)
            {
                m_losingLock = true;
                m_transitionTick = static_cast<unsigned int>(WorldPref::getTickCount());
            }

            if (m_transitionTick
                    + static_cast<unsigned int>(m_multiTemplate->getLoseLockDelayTicks())
                < static_cast<unsigned int>(WorldPref::getTickCount()))
            {
                setTargetObject(candidate, false, 0);
                m_losingLock = false;
            }
        }
    }

    IObject* const current = getTargetObject();
    if (current && !hasTargetLock()
        && m_targetChangeTick + m_multiTemplate->getLockDelayTicks()
            < WorldPref::getTickCount())
    {
        setTargetObject(current, true, getRootParent(current));
        m_acquiredFeedbackPending = true;
    }
}

void MultiFireArmTargetComp::setTargetObject(IObject* target, bool locked, IObject* vehicle)
/* RECON: different 33:64044 */ {
    const bool changed = target != getTargetObject();
    TargetComp::setTargetObject(target, locked, vehicle);

    if ((!target || target->getTemplate()->getClassID() == CID_TargetObjectTemplate) && changed)
    {
        if (target)
            m_targetChangeTick = WorldPref::getTickCount();
        m_acquiredFeedbackPending = false;
        m_signalChangeTarget = true;
    }
}

bool MultiFireArmTargetComp::requestFire(bool released, bool alternate)
/* RECON: different 33:39925 */ {
    if (!m_multiTemplate->getOnLockChangeToWeaponName().empty() && !m_onLockWeapon)
    {
        WeaponInitEvent event;
        event.firearmTemplate = 0;
        initComponent(event);
    }
    return TargetComp::requestFire(released, alternate);
}

void MultiFireArmTargetComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:51981 */ {
    TargetComp::postFire(event);
    if (!event.projectile)
        return;

    GenericProjectile* const projectile = projectileFromObject(event.projectile);
    IPlayer* const player = firearm()->getPlayer();
    IObject* const target = getTargetObject();
    if (target && player && player == playerManager->getLocalHumanPlayer())
    {
        game->radioMessage(TCPlayer, "missile_away",
                           playerManager->getLocalHumanPlayer(),
                           static_cast<TargetObject*>(target)->getTargetPlayerId(),
                           true, false);
    }
    if (target)
        m_targetChangeTick = -70;

    projectile->setTargetObject(hasTargetLock() ? getTargetObject() : 0);
}

void MultiFireArmTargetComp::disable()
{
    setTargetObject(0, false, 0);
}

MultiFireArmTargetCompTemplate::MultiFireArmTargetCompTemplate()
    : TargetCompTemplate()
    , m_leafRefCount(1)
    , m_lockAngle(45.0f)
{
    setLockDelay(0.0f);
    setLoseLockDelay(0.2f);
}

void MultiFireArmTargetCompTemplate::addRef() { ++m_leafRefCount; }
int MultiFireArmTargetCompTemplate::getRef() { return m_leafRefCount; }

int MultiFireArmTargetCompTemplate::release()
/* RECON: different 33:58618 */ {
    int remaining = m_leafRefCount; --remaining; m_leafRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* MultiFireArmTargetCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:35966 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent)
        return static_cast<IObjectTemplateComponent*>(
            const_cast<MultiFireArmTargetCompTemplate*>(this));
    if (iid == IID_IWeaponCompTemplate)
        return static_cast<IObjectTemplateComponent*>(
            const_cast<MultiFireArmTargetCompTemplate*>(this));
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(
            const_cast<MultiFireArmTargetCompTemplate*>(this));
    return 0;
}

unsigned int MultiFireArmTargetCompTemplate::getClassID() const
{
    return CID_MultiFireArmTargetCompTemplate;
}

IObjectComponent* MultiFireArmTargetCompTemplate::createComponent()
{
    return new MultiFireArmTargetComp(this);
}

void* MultiFireArmTargetCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_MultiFireArmTargetCompTemplate)
        return this;
    return classId == CID_TargetCompTemplate ? this : 0;
}

 
void MultiFireArmTargetCompTemplate::setLockDelay(float seconds)
{
     
    m_lockDelay = seconds;
    m_lockDelayTicks = tick_conversion::stored(seconds);
}

void MultiFireArmTargetCompTemplate::setLoseLockDelay(float seconds)
{
     
    m_loseLockDelay = seconds;
    m_loseLockDelayTicks = tick_conversion::stored(seconds);
}

bool MultiFireArmTargetCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:30431 */ {
    if (!TargetCompTemplate::makeScript(stream))
        return false;

    std::ostringstream script;
    if (m_lockDelay != 0.0f)
        script << "ObjectTemplate.target.lockDelay " << m_lockDelay << std::endl;
    if (m_loseLockDelay != 0.2f)
        script << "ObjectTemplate.target.loseLockDelay " << m_loseLockDelay << std::endl;
    if (m_lockAngle != 0.0f)
        script << "ObjectTemplate.target.lockAngle " << m_lockAngle << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
/* RECON: missing 33:15438 _ZThn16_NK4dice3hfe5world10TargetComp14getTargetInputEv */
/* RECON: missing 33:17691 _ZThn16_N4dice3hfe5world10TargetComp20setCurrentProjectileEPNS1_7IObjectE */
/* RECON: missing 33:18067 dice::hfe::world::TargetComp::destroy */
/* RECON: missing 33:19733 dice::hfe::world::TargetCompTemplate::getInterfaceID */
/* RECON: missing 33:20228 dice::hfe::world::TargetComp::fireStop */
/* RECON: missing 33:23874 dice::hfe::world::TargetComp::projectileWasReset */
/* RECON: missing 33:23983 _ZThn16_NK4dice3hfe5world10TargetComp13getProjectileEv */
/* RECON: missing 33:25058 dice::hfe::world::TargetCompTemplate::objectCreated */
/* RECON: missing 33:34567 _ZThn16_N4dice3hfe5world10TargetComp18setTargetDirectionENS0_4Vec3ES3_ */
/* RECON: missing 33:35805 dice::hfe::world::TargetComp::getTargetInput */
/* RECON: missing 33:42139 dice::hfe::world::TargetComp::setCurrentProjectile */
/* RECON: missing 33:44147 dice::hfe::world::TargetComp::setTargetDirection */
/* RECON: missing 33:45346 dice::hfe::world::TargetCompTemplate::objectDestroyed */
/* RECON: missing 33:48027 _ZThn16_N4dice3hfe5world10TargetComp7destroyEv */
/* RECON: missing 33:50639 dice::hfe::world::TargetComp::getProjectile */
/* RECON: missing 33:51143 _ZThn16_N4dice3hfe5world10TargetComp8fireStopEb */
/* RECON: missing 33:57041 _ZThn16_N4dice3hfe5world10TargetComp18projectileWasResetEPNS1_7IObjectE */
/* RECON: missing 33:59927 dice::hfe::world::TargetCompTemplate::setTemplate */
/* RECON: missing 33:65835 dice::hfe::world::TargetComp::getLaunched */
