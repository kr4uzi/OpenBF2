/* RECON: partial 33:2347 */ #line 1 "Game/Objects/Weapons/FireComponents/ExplosivesFireComp.cpp"
 
#include <iostream>
#include "ExplosivesFireComp.h"
#include "../../TickConversion.h"

#include <list>
#include <sstream>
#include <string>

#include "../../ExplosivesFireCompTemplate.h"
#include "../GenericFireArm.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../Projectiles/GenericProjectile.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/StringUtil.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {

 

 
 
 
ExplosivesFireComp::ExplosivesFireComp(ExplosivesFireCompTemplate* objectTemplate)
    : FireComp(objectTemplate)
    , m_refCount(1)
    , m_fireCompleteAtTick(0)
    , m_fireLaunchDelayStartedAtTick(0)
    , m_waitingForFireLaunchDelay(false)
    , m_weaponState(static_cast<WeaponState>(1))
    , m_pendingWeaponState(static_cast<WeaponState>(0))
    , m_plantedProjectiles()
    , m_toggleCompleteAtTick(0)
    , m_switchToDetonatorAfterFire(false)
    , m_lastBusyAtTick(0)
    , m_triggerChargesAtTick(0)
    , m_triggerChargesPending(false)
    , m_explosivesReloadAtTick(0)
    , m_reloading(false)
    , m_alternateObject(0)
    , m_destroyingPlantedCharges(false)
    , m_explosivesTemplate(objectTemplate)
{
}

ExplosivesFireComp::~ExplosivesFireComp()
/* RECON: different 33:25995 33:60967 33:64143 */ {
}

void ExplosivesFireComp::initComponent(WeaponInitEvent& event)
{
    FireComp::initComponent(event);

    if (!m_explosivesTemplate->getDetonatorObject().empty())
    {
        for (IObject* child = firearm()->getChild(); child; child = child->getSibling())
        {
            if (!compareIgnoreCase(child->getTemplate()->getName().c_str(),
                                   m_explosivesTemplate->getDetonatorObject().c_str()))
                m_alternateObject = child;  
        }
    }
    showDetonator(false);
}

void ExplosivesFireComp::enable()
/* RECON: different 33:20435 */ {
    if (m_fireCompleteAtTick
        && m_fireCompleteAtTick <= static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        fireCompleteUpdateStates();
    }
    reset();
    m_switchToDetonatorAfterFire = false;
    showDetonator(static_cast<int>(m_weaponState) == 2);
}

void ExplosivesFireComp::disable()
/* RECON: different 33:64084 */ {
    reset();
}

 
void ExplosivesFireComp::reset()
{
    setFireState(static_cast<FireState>(0));
    m_triggerChargesPending = false;
    m_pendingWeaponState = static_cast<WeaponState>(0);
    m_reloading = false;
    m_waitingForFireLaunchDelay = false;
    m_destroyingPlantedCharges = false;
}

IObject* ExplosivesFireComp::getAlternateObject() const
{
    return m_alternateObject;
}

bool ExplosivesFireComp::preUpdate()
{
    if (FireComp::preUpdate())
        return true;

    if (m_waitingForFireLaunchDelay)
    {
        unsigned int launchAt = m_fireLaunchDelayStartedAtTick;
        launchAt += m_explosivesTemplate->getFireLaunchDelayInTicks();
        if (launchAt < static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            m_fireLaunchDelayPending = false;
            m_waitingForFireLaunchDelay = false;
            setFireState(static_cast<FireState>(4));
            return true;
        }
    }
    return false;
}

void ExplosivesFireComp::updateComponent(float, unsigned int)
{
    BF_ASSERT(m_explosivesTemplate);

    if (static_cast<int>(getFireState()) > 3
        && m_fireCompleteAtTick <= static_cast<unsigned int>(WorldPref::getTickCount())
        && !m_triggerChargesPending)
    {
        fireComplete(m_fireCompleteAtTick);
    }

    if (static_cast<int>(m_pendingWeaponState) == 0)
    {
        if (m_triggerChargesPending
            && m_triggerChargesAtTick <= static_cast<int>(WorldPref::getTickCount()))
        {
            m_triggerChargesPending = false;
            destroyPlantedCharges(true);
            toggleWeaponState(static_cast<WeaponState>(1));
        }
    }
    else if (m_toggleCompleteAtTick <= static_cast<int>(WorldPref::getTickCount()))
    {
        if (!m_explosivesTemplate->getDetonatorObject().empty() && !m_alternateObject)
        {
            WeaponInitEvent initEvent;
            initEvent.firearmTemplate = 0;
            initComponent(initEvent);
        }

        if (m_weaponState != m_pendingWeaponState)
        {
            m_weaponState = m_pendingWeaponState;
            showDetonator(static_cast<int>(m_pendingWeaponState) == 2);
            reinterpret_cast<GenericFireArm*>(m_initObject)->updateFlags(2, 0);
        }
        m_pendingWeaponState = static_cast<WeaponState>(0);
    }

    if (static_cast<int>(m_weaponState) == 1 && m_reloading)
    {
        unsigned int showAt = m_explosivesReloadAtTick;
        showAt += m_explosivesTemplate->getShowWeaponAfterReloadDelayInTicks();
        if (showAt < static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            reinterpret_cast<GenericFireArm*>(m_initObject)->updateFlags(2, 0);
            m_reloading = false;
        }
    }
}

void ExplosivesFireComp::showDetonator(bool show)
/* RECON: different 33:31975 */ {
    if (m_alternateObject)
    {
        if (show)
        {
            firearm()->setAlternateDisplayObject(m_alternateObject,
                                                 static_cast<AlternateDisplayMode>(0));
            return;
        }
    }
    firearm()->setAlternateDisplayObject(static_cast<IObject*>(firearm()),
                                         static_cast<AlternateDisplayMode>(0));
}

void ExplosivesFireComp::pickup()
{
    IPlayer* const player = firearm()->getPlayerByForce();
    m_fireStartDelay = false;

    std::set<IObject*>::iterator it; // [CHOSEN, not recovered] local name and form chosen
    for (it = m_plantedProjectiles.begin(); it != m_plantedProjectiles.end(); ++it) // [CHOSEN, not recovered] local name and form chosen
    {
        IObject* const object = *it; // [CHOSEN, not recovered] local name and form chosen
        IProjectileObject* const projectile = object // [CHOSEN, not recovered] conditional form of the query
            ? static_cast<IProjectileObject*>(object->queryInterface(IID_IProjectileObject)) // [CHOSEN, not recovered] local name and form chosen
            : 0; // [CHOSEN, not recovered] local name and form chosen
        if (projectile)
        {
            std::list<WeakPtr<IPlayer> > assists; // [CHOSEN, not recovered] local name and form chosen
            IPlayer* const previousPlayer = projectile->getPlayer(); // [CHOSEN, not recovered] local name and form chosen
            WeakPtr<IPlayer> assistPlayer; // [CHOSEN, not recovered] local name and form chosen
            if (previousPlayer)
                assistPlayer = previousPlayer->getWeakPtr();
            assists.push_back(assistPlayer);
            projectile->setAssistPlayers(assists);
            projectile->setPlayer(player);
            projectile->setTeam(player ? player->getTeam() : 0);
        }
    }
}

bool ExplosivesFireComp::requestFire(bool first, bool second)
{
    bool result = FireComp::requestFire(first, second);
    if (m_lastBusyAtTick == static_cast<unsigned int>(WorldPref::getTickCount())
        && static_cast<int>(getFireState()) != 0
        && !second)
    {
        result = false;
    }

    if (result && second)
    {
        if (static_cast<int>(m_weaponState) == 1 && !m_plantedProjectiles.empty())
        {
            if (m_waitingForFireLaunchDelay)
            {
                m_waitingForFireLaunchDelay = false;
                result = false;
                setFireState(static_cast<FireState>(0));
            }
            toggleWeaponState(static_cast<WeaponState>(2));
        }
        else if (static_cast<int>(m_weaponState) == 2
                 && m_cachedMagazineCount + m_maxShots > 1)
        {
             
            toggleWeaponState(static_cast<WeaponState>(1));
        }
        result = false;
    }
    return result;
}

 
bool ExplosivesFireComp::launchesProjectiles(int index) const
{
    if (index == 1)
        return false;
    if (index == 0)
        return static_cast<int>(m_weaponState) != 2;
    return static_cast<int>(m_weaponState) == 1;
}

int ExplosivesFireComp::fire(bool, int)
{
    m_signalFire = false;
    m_signalComplete = false;
    m_firedProjectiles.clear();

    if (static_cast<int>(m_weaponState) == 2)
    {
        setFireState(static_cast<FireState>(4));
        triggerPlantedCharges();
        return false;
    }

    if (m_fireLaunchDelayPending && !m_fireStartDelay
        && m_explosivesTemplate->getFireStartDelay().value != 0.0f)
    {
        m_fireStartDelay = true;
        m_fireAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
        m_fireStartDelayTicks = getFireStartDelayInTicks();
        setFireState(static_cast<FireState>(1));
        return false;
    }

    if (m_fireStartDelay)
        return false;
    m_fireStartDelay = false;

    if (static_cast<int>(getFireState()) <= 2
        && !m_waitingForFireLaunchDelay
        && m_explosivesTemplate->getFireLaunchDelayInTicks() != 0)
    {
        m_fireLaunchDelayStartedAtTick =
            static_cast<unsigned int>(WorldPref::getTickCount());
        m_waitingForFireLaunchDelay = true;
        setFireState(static_cast<FireState>(3));

        for (IObject* child = firearm()->getChild(); child; child = child->getSibling())
        {
            child->handleMessage(static_cast<TemplateMessage>(0),
                                 firearm()->getPlayer(),
                                 false);
        }
        return true;
    }

    m_fireAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
    m_fireCompleteAtTick =
        m_fireAtTick + static_cast<unsigned int>(m_explosivesTemplate->getTimePerRound());
    setFireState(static_cast<FireState>(4));
    if (static_cast<int>(m_weaponState) != 2)
        reinterpret_cast<GenericFireArm*>(m_initObject)->updateFlags(0, 2);
    launchProjectile(-1);

    if (m_maxShots == 0 && m_cachedMagazineCount == 1)
        m_switchToDetonatorAfterFire = true;
    return m_explosivesTemplate->getFireLaunchDelayInTicks() == 0;
}

void ExplosivesFireComp::fireComplete(unsigned int tick)
{
    FireComp::fireComplete(tick);
    fireCompleteUpdateStates();
}

void ExplosivesFireComp::fireCompleteUpdateStates()
{
    m_waitingForFireLaunchDelay = false;
    m_fireCompleteAtTick = 0;
    if (m_switchToDetonatorAfterFire)
    {
        m_switchToDetonatorAfterFire = false;
        toggleWeaponState(static_cast<WeaponState>(2));
    }
}

bool ExplosivesFireComp::launchProjectile(int index)
{
    return FireComp::launchProjectile(index);
}

IObject* ExplosivesFireComp::createProjectile(const IObjectTemplate* objectTemplate,
                                               const Mat4& transform)
{
    IObject* projectile = 0;
    if (!ignoreNetworkedProjectileOnClient(objectTemplate))
        projectile = FireComp::createProjectile(objectTemplate, transform);

    if (projectile)
    {
        IProjectileObject* const projectileInterface = static_cast<IProjectileObject*>(
            projectile->queryInterface(IID_IProjectileObject));
        if (!projectileInterface || !projectileInterface->getLocalPredict())
        {
            m_plantedProjectiles.insert(projectile);
        }
    }
    return projectile;
}

void ExplosivesFireComp::setWeaponState(unsigned int state)
{
    const WeaponState next = static_cast<WeaponState>((state == 1) + 1);
    if (next != m_weaponState)
    {
        m_weaponState = next;
        m_toggleCompleteAtTick = 0;
        if (static_cast<int>(next) == 2)
            showDetonator(true);
        else
            showDetonator(false);
    }
}

unsigned int ExplosivesFireComp::getWeaponState() const
{
    return static_cast<int>(m_weaponState) == 2;
}

void ExplosivesFireComp::toggleWeaponState(WeaponState state)
{
    ExplosivesFireCompTemplate* const tmpl = m_explosivesTemplate;
    m_pendingWeaponState = state;
    m_toggleCompleteAtTick =
        WorldPref::getTickCount() + tmpl->getToggleWeaponTimeInTicks();
}

 
 
 
void ExplosivesFireComp::destroyPlantedCharges(bool trigger)
{
    if (gameLogic->isServer())
    {
        m_destroyingPlantedCharges = true;
        std::set<IObject*>::iterator it;
        for (it = m_plantedProjectiles.begin();
             it != m_plantedProjectiles.end(); ++it)
        {
            (*it)->handleMessage(
                static_cast<TemplateMessage>((trigger ? 0 : 1) + 31),
                0,
                false);
        }
        m_destroyingPlantedCharges = false;
    }
    m_plantedProjectiles.clear();
}

bool ExplosivesFireComp::ownsProjectile(IObject* projectile) const
{
    return m_plantedProjectiles.find(projectile) != m_plantedProjectiles.end();
}

bool ExplosivesFireComp::releaseProjectile(IObject* projectile)
{
    std::set<IObject*>::iterator it = m_plantedProjectiles.find(projectile);
    if (it == m_plantedProjectiles.end())
        return false;
    m_plantedProjectiles.erase(it);
    return true;
}

void ExplosivesFireComp::destroy()
{
    destroyPlantedCharges(false);
}

void ExplosivesFireComp::triggerPlantedCharges()
{
    ExplosivesFireCompTemplate* const tmpl = m_explosivesTemplate;
    m_triggerChargesAtTick =
        WorldPref::getTickCount() + tmpl->getTriggerChargesTimeInTicks();
    m_triggerChargesPending = true;
}

void ExplosivesFireComp::reload(ReloadState)
{
    m_reloading = true;
    m_explosivesReloadAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
}

void ExplosivesFireComp::postReload()
{
    FireComp::postReload();
}

void ExplosivesFireComp::addProjectileReference(IObject* projectile)
{
    m_plantedProjectiles.insert(projectile);
}

void ExplosivesFireComp::projectileWasReset(IObject* projectile)
/* RECON: different 33:26356 */ {
    if (!m_destroyingPlantedCharges)
        releaseProjectile(projectile);
}

bool ExplosivesFireComp::busy()
{
    if (static_cast<int>(m_pendingWeaponState) != 0 || m_triggerChargesPending)
        return true;

    if (static_cast<int>(getFireState()) <= 0
        || static_cast<int>(getFireState()) > 3)
    {
        if (static_cast<int>(getFireState()) > 3)
            m_lastBusyAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
        return false;
    }
    return true;
}

bool ExplosivesFireComp::requestReload(bool)
{
    return static_cast<int>(getFireState()) == 0;
}

ExplosivesFireCompTemplate::ExplosivesFireCompTemplate()
    : FireCompTemplate()
    , m_refCount(1)
    , m_toggleWeaponTime(0.0f)
    , m_toggleWeaponTimeTimes30(0)
    , m_triggerChargesTime(0.0f)
    , m_triggerChargesTimeTimes30(0)
    , m_showWeaponAfterReloadDelay(0.0f)
    , m_showWeaponAfterReloadDelayTimes30(0)
    , m_detonatorObject()
{
}

void ExplosivesFireCompTemplate::setToggleWeaponTime(float value)
{
     
    m_toggleWeaponTime = value;
    m_toggleWeaponTimeTimes30 = tick_conversion::stored(value);
}

void ExplosivesFireCompTemplate::setTriggerChargesTime(float value)
{
     
    m_triggerChargesTime = value;
    m_triggerChargesTimeTimes30 = tick_conversion::stored(value);
}

void ExplosivesFireCompTemplate::setShowWeaponAfterReloadDelay(float value)
{
     
    m_showWeaponAfterReloadDelay = value;
    m_showWeaponAfterReloadDelayTimes30 = tick_conversion::stored(value);
}

 
IObjectComponent* ExplosivesFireCompTemplate::createComponent()
{
    return new ExplosivesFireComp(this);
}

 

bool ExplosivesFireCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!FireCompTemplate::makeScript(stream))
        return false;

    if (m_toggleWeaponTime != 0.0f)
        script << "ObjectTemplate.fire.toggleWeaponTime "
               << m_toggleWeaponTime << std::endl;
    if (m_triggerChargesTime != 0.0f)
        script << "ObjectTemplate.fire.triggerChargesTime "
               << m_triggerChargesTime << std::endl;
    if (!m_detonatorObject.empty())
        script << "ObjectTemplate.fire.detonatorObject "
               << m_detonatorObject << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

 
void ExplosivesFireComp::addRef()
{
    ++m_refCount;
}

int ExplosivesFireComp::getRef()
{
    return m_refCount;
}

int ExplosivesFireComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* ExplosivesFireComp::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ExplosivesFireComp*>(this);
    if (iid == IID_IObjectComponent)
        return const_cast<ExplosivesFireComp*>(this);
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponFireComp*>(const_cast<ExplosivesFireComp*>(this));
    if (iid == IID_IWeaponFireComp)
        return static_cast<IWeaponFireComp*>(const_cast<ExplosivesFireComp*>(this));
    return 0;
}

void ExplosivesFireComp::switchFireRate()
{
}

void ExplosivesFireCompTemplate::addRef()
{
    ++m_refCount;
}

int ExplosivesFireCompTemplate::getRef()
{
    return m_refCount;
}

ExplosivesFireCompTemplate::~ExplosivesFireCompTemplate()
/* RECON: different 33:38751 33:44485 */ {
}

int ExplosivesFireCompTemplate::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* ExplosivesFireCompTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ExplosivesFireCompTemplate*>(this);
    if (iid == IID_IObjectTemplateComponent)
        return const_cast<ExplosivesFireCompTemplate*>(this);
    if (iid == IID_IWeaponCompTemplate)
        return const_cast<ExplosivesFireCompTemplate*>(this);
    if (iid == io::IID_IConsoleSaveable)
    {
        return static_cast<io::IConsoleSaveable*>(
            const_cast<ExplosivesFireCompTemplate*>(this));
    }
    return 0;
}

void* ExplosivesFireCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_ExplosivesFireCompTemplate)
        return this;
    return classId == CID_FireCompTemplate ? this : 0;
}

 
 
unsigned int ExplosivesFireCompTemplate::getClassID() const
{
    return CID_ExplosivesFireCompTemplate;
}

}  
}  
}  
/* RECON: missing 33:10954 _ZThn16_NK4dice3hfe5world8FireComp13getFireAtTickEv */
/* RECON: missing 33:11473 _ZThn16_N4dice3hfe5world8FireComp17setFireStartDelayEb */
/* RECON: missing 33:11964 _ZThn16_N4dice3hfe5world8FireComp11setMaxShotsEii */
/* RECON: missing 33:14372 dice::hfe::world::FireComp::setMaxShots */
/* RECON: missing 33:17485 dice::hfe::world::FireComp::setFireStartDelay */
/* RECON: missing 33:19230 _ZThn16_NK4dice3hfe5world8FireComp12getFireStateEv */
/* RECON: missing 33:19492 dice::hfe::world::IWeaponFireComp::postFire */
/* RECON: missing 33:23029 dice::hfe::world::FireComp::stop */
/* RECON: missing 33:24165 _ZThn16_N4dice3hfe5world8FireComp23getSignalCompleteAtTickEv */
/* RECON: missing 33:24465 dice::hfe::world::FireComp::stoppedTracking */
/* RECON: missing 33:29441 dice::hfe::world::IWeaponFireComp::~IWeaponFireComp */
/* RECON: missing 33:29557 _ZThn16_NK4dice3hfe5world8FireComp17getFireStartDelayEv */
/* RECON: missing 33:30047 dice::hfe::world::FireComp::getSignalFire */
/* RECON: missing 33:31364 _ZThn16_NK4dice3hfe5world8FireComp24getLastFiredProjectileIdEv */
/* RECON: missing 33:31637 _ZThn16_NK4dice3hfe5world8FireComp11getStartPosEv */
/* RECON: missing 33:33102 dice::hfe::world::FireComp::getFiredProjectiles */
/* RECON: missing 33:33850 _ZThn16_N4dice3hfe5world8FireComp15stoppedTrackingEv */
/* RECON: missing 33:35675 dice::hfe::world::FireComp::getFireAtTick */
/* RECON: missing 33:36185 _ZThn16_NK4dice3hfe5world8FireComp12isSelectableEv */
/* RECON: missing 33:37799 dice::hfe::world::FireComp::getInterfaceID */
/* RECON: missing 33:37820 _ZThn16_N4dice3hfe5world8FireComp13setFireAtTickEj */
/* RECON: missing 33:38625 dice::hfe::world::FireComp::setFireRate */
/* RECON: missing 33:39903 dice::hfe::world::FireComp::setAllowEffects */
/* RECON: missing 33:40051 dice::hfe::world::FireComp::getLastFiredProjectileId */
/* RECON: missing 33:43128 _ZThn16_N4dice3hfe5world8FireComp17getSignalCompleteEv */
/* RECON: missing 33:44321 _ZThn16_N4dice3hfe5world8FireComp15setAllowEffectsEb */
/* RECON: missing 33:46425 _ZThn16_N4dice3hfe5world8FireComp16postChangeTargetEPNS1_7IObjectE */
/* RECON: missing 33:46709 dice::hfe::world::FireComp::getFireRate */
/* RECON: missing 33:46745 _ZThn16_N4dice3hfe5world8FireComp11setFireRateENS1_8FireRateE */
/* RECON: missing 33:46903 dice::hfe::world::FireComp::getSignalComplete */
/* RECON: missing 33:46925 dice::hfe::world::IWeaponFireComp::postSwitchFireRate */
/* RECON: missing 33:47056 dice::hfe::world::IWeaponFireComp::fireComplete */
/* RECON: missing 33:47537 dice::hfe::world::FireComp::getDummyShotsFired */
/* RECON: missing 33:47981 dice::hfe::world::FireComp::getSignalCompleteAtTick */
/* RECON: missing 33:48974 _ZThn16_N4dice3hfe5world8FireComp13getSignalFireEv */
/* RECON: missing 33:49003 _ZThn16_N4dice3hfe5world8FireComp4exitEv */
/* RECON: missing 33:51928 _ZThn16_NK4dice3hfe5world8FireComp9getEndPosEv */
/* RECON: missing 33:53964 _ZThn16_NK4dice3hfe5world8FireComp18getDummyShotsFiredEv */
/* RECON: missing 33:54191 dice::hfe::world::FireCompTemplate::getInterfaceID */
/* RECON: missing 33:54708 dice::hfe::world::FireComp::isFireLaunchDelay */
/* RECON: missing 33:57344 _ZThn16_NK4dice3hfe5world8FireComp11getFireRateEv */
/* RECON: missing 33:57633 _ZThn16_NK4dice3hfe5world8FireComp17isFireLaunchDelayEv */
/* RECON: missing 33:57895 dice::hfe::world::FireComp::getStartPos */
/* RECON: missing 33:58162 dice::hfe::world::FireComp::isSelectable */
/* RECON: missing 33:60267 dice::hfe::world::FireCompTemplate::objectDestroyed */
/* RECON: missing 33:60519 dice::hfe::world::FireComp::postChangeTarget */
/* RECON: missing 33:60826 dice::hfe::world::FireComp::setFireAtTick */
/* RECON: missing 33:61517 dice::hfe::world::IWeaponFireComp::~IWeaponFireComp */
/* RECON: missing 33:61799 dice::hfe::world::IWeaponFireComp::isFireLaunchDelay */
/* RECON: missing 33:63689 dice::hfe::world::FireComp::exit */
/* RECON: missing 33:63810 _ZThn16_N4dice3hfe5world8FireComp4stopEv */
/* RECON: missing 33:64403 dice::hfe::world::FireCompTemplate::setTemplate */
/* RECON: missing 33:65291 _ZThn16_N4dice3hfe5world8FireComp19getFiredProjectilesEv */
/* RECON: missing 33:65994 dice::hfe::world::FireComp::getEndPos */
/* RECON: missing 33:66890 dice::hfe::world::FireComp::getFireState */
/* RECON: missing 33:67284 dice::hfe::world::FireCompTemplate::objectCreated */
/* RECON: missing 33:67753 dice::hfe::world::FireComp::getFireStartDelay */
