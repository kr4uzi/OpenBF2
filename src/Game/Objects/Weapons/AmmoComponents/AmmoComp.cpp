/* RECON: partial 33:2286 */ #line 1 "Game/Objects/Weapons/AmmoComponents/AmmoComp.cpp"
 
#include <iostream>
#include "AmmoComp.h"
#include "../../TickConversion.h"
#include "../../../../Platform/X87Compat.h"

#include <sstream>
#include <string>

#include "../GenericFireArm.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../IWeaponObject.h"
#include "../../Game/Soldier.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/StringUtil.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Scene/Object/ObjectUtil.h"
#include "../../../../Platform/X87Compat.h"

namespace dice {
namespace hfe {
namespace world {

namespace {

 
 
int weaponFireEventRounds(const WeaponFireEvent& event)
/* RECON: unverified */ {
    return event.fireCount;
}

 
 
 
const ReloadState kReloadIdle       = static_cast<ReloadState>(0);
const ReloadState kReloadCooldown   = static_cast<ReloadState>(1);
const ReloadState kReloadRequested  = static_cast<ReloadState>(2);
const ReloadState kReloadMagazine   = static_cast<ReloadState>(3);
const ReloadState kReloadFirstShell = static_cast<ReloadState>(4);
const ReloadState kReloadShell      = static_cast<ReloadState>(5);
const ReloadState kReloadLastShell  = static_cast<ReloadState>(6);

 
 
const unsigned int kRefillCarryTicks = 30;

}  

// Zero-initialised world vector. Its dynamic initialisation runs after the
// <iostream> Init object, which matches the original static-init order.
struct ZeroVector
{
    float x;
    float y;
    float z;
    ZeroVector() : x(0.0f), y(0.0f), z(0.0f) /* RECON: unverified */ {}
};

ZeroVector zeroVec;

AmmoComp::AmmoComp(AmmoCompTemplate* objectTemplate)
    : m_byte20(false)
    , m_acceptFireAtTick(0)
    , m_changeMagAtTick(0)
    , m_reloadDoneAtTick(0)
    , m_lastFireTick(0)
    , m_autoReloadStartTick(0)
    , m_lastRefillTick(0)
    , m_refillCarry(0.0f)
    , m_reloadStepsLeft(0)
    , m_reloadStepsTotal(0)
    , m_reloadState(kReloadIdle)
    , m_magSwapped(false)
    , m_outOfAmmoNotified(false)
    , m_signalReloadComplete(false)
    , m_signalReload(false)
    , m_autoReloadPending(false)
    , m_linkedWeapon(0)
    , m_template(objectTemplate)
{
    const int nrOfMags = m_template->getNrOfMags();
    if (nrOfMags == -1)
    {
        if (m_template->m_magSize != -1)
            m_magazines.push_back(m_template->m_magSize);
    }
    else
    {
        for (int i = 0; i < m_template->getNrOfMags(); ++i)
            m_magazines.push_back(m_template->m_magSize);
    }

     
    if (m_magazines.empty())
        m_magazines.push_back(-1);
}
AmmoComp::~AmmoComp() /* RECON: different 33:29059 33:36587 33:60062 */ {}
void AmmoComp::initComponent(WeaponInitEvent&)
{
    if (m_template->getMagLinkWeapon().empty())
        return;

    IObject* const soldier = firearm()->getParent();
    if (!soldier)
        return;

    for (IObject* child = soldier->getChild(); child; child = child->getSibling())
    {
        if (compareIgnoreCase(child->getTemplate()->getName().c_str(),
                              m_template->getMagLinkWeapon().c_str()) == 0)
        {
            m_linkedWeapon = static_cast<IWeaponObject*>(
                child->queryInterface(IID_IWeaponObject));
        }
    }
}
void AmmoComp::updateComponent(float, unsigned int)
/* RECON: different 33:43876 */ {
    if (m_reloadState > kReloadRequested)
    {
        if (!m_magSwapped &&
            m_changeMagAtTick <= static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            m_byte20 = false;
            reloadMag();
        }

        if (m_reloadDoneAtTick <= static_cast<unsigned int>(WorldPref::getTickCount()))
            reloadComplete();
    }

    if (m_reloadState == kReloadRequested &&
        !reinterpret_cast<GenericFireArm*>(m_initObject)->busyExcept(this, false))
    {
        m_signalReload = true;
    }

    if (m_template->getAutoReload() &&
        m_acceptFireAtTick < static_cast<unsigned int>(WorldPref::getTickCount()) &&
        m_reloadState <= kReloadCooldown &&
        !firearm()->busy(false) &&
        needsReload() &&
        canReload())
    {
        m_autoReloadStartTick = static_cast<unsigned int>(WorldPref::getTickCount());
        m_signalReload = true;
    }

    if (m_acceptFireAtTick < static_cast<unsigned int>(WorldPref::getTickCount()) &&
        m_reloadState == kReloadCooldown)
    {
        m_reloadState = kReloadIdle;
    }
}

 
 
 
 
 
 
bool AmmoComp::requestFire(bool, bool)
{
    if (needsReload())
        return false;
    return m_reloadState != kReloadRequested;
}

 
 
unsigned int AmmoComp::refillAbsolute(unsigned int amount, bool testOnly)
{
    if (needsRefill())
        return refillInternal(amount, testOnly);
    return amount;
}

unsigned int AmmoComp::refillInternal(unsigned int amount, bool testOnly)
{
    unsigned int left = amount;

    if (shouldRefillBullets())
    {
        const unsigned int room =
            static_cast<unsigned int>(m_template->getMagSize() - m_magazines[0]);
        if (amount >= room)
        {
            left = amount - room;
            if (!testOnly)
            {
                m_magazines[0] = m_template->getMagSize();
                m_outOfAmmoNotified = false;
            }
        }
        else
        {
            m_magazines[0] += static_cast<int>(amount);
            left = 0;
        }
    }
    else
    {
         
         
        int held = static_cast<int>(m_magazines.size());
        if (held && !m_magazines[0] && m_template->getMagSize() > 0)
            --held;

        int room = m_template->getNrOfMags() - held;
        while (room > 0 && left)
        {
            if (!testOnly)
                m_magazines.push_back(m_template->m_magSize);
            --room;
            --left;
        }
    }

    if (m_linkedWeapon && !testOnly)
    {
        m_linkedWeapon->setCurrentNrOfMags(static_cast<int>(m_magazines.size()));
        m_linkedWeapon->setAmmoInMag(0, m_magazines[0]);
    }

    return left;
}

 
 
 
 
 
 
 
bool AmmoComp::shouldRefillBullets()
/* RECON: different 33:17965 */ {
    bool result = false;
    const int nrOfMags = m_template->getNrOfMags();
    if (nrOfMags == 1 || nrOfMags == -1)
        result = true;
    return result;
}

bool AmmoComp::needsRefill()
/* RECON: different 33:27932 */ {
    const bool bullets = shouldRefillBullets();
    const int magSize = m_template->getMagSize();

    if (magSize == -1)
        return false;

    if (bullets)
        return m_magazines[0] < magSize;

    const int nrOfMags = m_template->getNrOfMags();
    if (nrOfMags == -1)
        return false;

    int held = static_cast<int>(m_magazines.size());
    if (held && !m_magazines[0])
        --held;
    return held < nrOfMags;
}

 
 
 
int AmmoComp::getMaxRefillAmount()
{
    if (shouldRefillBullets())
        return m_template->getMagSize();
    return m_template->getNrOfMags();
}

 
 
 
 
void AmmoComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:19441 */ {
    if (m_magazines[0] != -1)
    {
        const int rounds = weaponFireEventRounds(event);

        if (m_magazines[0] == 0 && rounds > 0)
        {
            Debug(DEBUGTYPE_6,
                  "Game/Objects/Weapons/AmmoComponents/AmmoComp.cpp", 314, "")
                << "Trying to subtract ammo when already 0! obj="
                << firearm()->getTemplate()->getName();
            return;
        }

        m_magazines[0] -= rounds;           
    }

    if (!m_template->getMagLinkWeapon().empty() && !m_linkedWeapon)
    {
        WeaponInitEvent lazyEvent;
        lazyEvent.firearmTemplate = 0;
        initComponent(lazyEvent);
    }

    if (m_linkedWeapon)
        m_linkedWeapon->setAmmoInMag(0, m_magazines[0]);

    if (m_template->getMinimumTimeToReloadTimes30())
        m_lastFireTick = static_cast<unsigned int>(WorldPref::getTickCount());

    if (!m_magazines[0])
        m_outOfAmmoNotified = true;

     
    m_autoReloadPending = m_template->getAutoReload() && m_magazines[0] == 0;
}

 
 
bool AmmoComp::needsReload() const { return getMag0Size() == 0; }

bool AmmoComp::canReload() const
/* RECON: different 33:50427 */ {
    if (m_template->getMagSize() == m_magazines[0])
        return false;
    if (m_magazines.size() > 1)
        return true;
    if (m_template->getNrOfMags() == -1)
        return true;
    return false;
}
bool AmmoComp::shouldReload() const
/* RECON: different 33:61364 */ {
    if (m_reloadState != kReloadIdle)
        return false;
    if (!needsReload())
        return false;
    if (!canReload())
        return false;
    if (m_template->getAutoReload())
        return false;
    return true;
}
bool AmmoComp::requestReload(bool automatic)
{
    if (automatic && m_template->getAutoReload())
        return false;

    if (getIsReloading())
        return false;

    if (m_template->getReloadAmount())
    {
        if (!m_reloadStepsLeft)
        {
            const int steps = m_template->getMagSize() - m_magazines[0];
            m_reloadStepsLeft = steps;
            m_reloadStepsTotal = steps;
        }
    }
    else
    {
        m_reloadStepsLeft = 1;
        m_reloadStepsTotal = 1;
    }

    return canReload();
}
void AmmoComp::reload()
{
    if (m_reloadState == kReloadRequested)
        doReload(static_cast<unsigned int>(WorldPref::getTickCount()));
    else
        m_reloadState = kReloadRequested;
}
void AmmoComp::doReload(unsigned int startTick)
{
    if (!m_template->getReloadAmount())
    {
        m_reloadState = kReloadMagazine;
        m_magSwapped = false;
        m_changeMagAtTick = startTick + static_cast<unsigned int>(
            static_cast<unsigned int>(m_template->getReloadTimeTimes30()) *
            m_template->getChangeMagAt());
        m_reloadDoneAtTick = startTick + m_template->getReloadTimeTimes30();
    }
    else if (m_reloadStepsLeft == m_reloadStepsTotal)
    {
        m_reloadState = kReloadFirstShell;
        m_magSwapped = false;
        m_changeMagAtTick =
            startTick + m_template->getExtraReloadTimeFirstTimes30() +
            static_cast<unsigned int>(
                static_cast<unsigned int>(m_template->getReloadTimeTimes30()) *
                m_template->getChangeMagAt());
        m_reloadDoneAtTick = startTick + m_template->getReloadTimeTimes30() +
                             m_template->getExtraReloadTimeFirstTimes30();
    }
    else if (!m_reloadStepsLeft)
    {
        m_reloadState = kReloadLastShell;
        m_magSwapped = true;
        m_reloadDoneAtTick = startTick + m_template->getExtraReloadTimeLastTimes30();
    }
    else
    {
        m_reloadState = kReloadShell;
        m_magSwapped = false;
        m_changeMagAtTick = startTick + static_cast<unsigned int>(
            static_cast<unsigned int>(m_template->getReloadTimeTimes30()) *
            m_template->getChangeMagAt());
        m_reloadDoneAtTick = startTick + m_template->getReloadTimeTimes30();
    }

    --m_reloadStepsLeft;
    if (m_reloadStepsLeft <= 0)
        m_reloadStepsLeft = 0;

    m_autoReloadPending = false;
}
float AmmoComp::getAcceptDelay(bool) const
{
    return m_template->getReloadTime() + m_template->getMinimumTimeUntilReload();
}
void AmmoComp::reloadMag()
/* RECON: different 33:27682 */ {
    if (m_template->getNrOfMags() != -1)
    {
        if (getAmmo()->size() <= 1)
        {
            m_magSwapped = true;
            return;
        }
        m_magazines.erase(m_magazines.end() - 1);
    }

    if (!m_template->getReloadAmount())
        m_magazines[0] = m_template->getMagSize();
    else
        ++m_magazines[0];

    m_magSwapped = true;

    if (m_linkedWeapon)
    {
        m_linkedWeapon->setCurrentNrOfMags(static_cast<int>(m_magazines.size()));
        m_linkedWeapon->setAmmoInMag(0, m_magazines[0]);
    }

     
     
    if (m_magazines[0] == m_template->getMagSize())
        m_outOfAmmoNotified = false;
}
void AmmoComp::queueReload() { ++m_reloadStepsLeft; }
void AmmoComp::reloadComplete()
{
    m_signalReloadComplete = true;

    if (m_reloadStepsLeft > 0 ||
        m_reloadState == kReloadFirstShell ||
        m_reloadState == kReloadShell)
    {
        m_signalReload = true;
    }

    m_reloadState = kReloadIdle;
}
bool AmmoComp::isSelectable() const
{
    if (m_template->getToggleWhenNoAmmo() && needsReload() && !canReload())
        return false;
    return true;
}

 
 
 
 
 
bool AmmoComp::getSignalReload()
/* RECON: different 33:40694 */ {
    const bool signalled = m_signalReload;
    m_signalReload = false;

    if (signalled && m_acceptFireAtTick)
    {
        if (static_cast<unsigned int>(WorldPref::getTickCount()) >= m_acceptFireAtTick)
            m_acceptFireAtTick = 0;
        else
        {
            m_signalReload = true;
            return false;
        }
    }

    return signalled;
}

 
 
 
void AmmoComp::fireComplete(unsigned int tick)
/* RECON: different 33:48117 */ {
    if (m_template->getToggleWhenNoAmmo() &&
        needsReload() &&
        !canReload() &&
        !firearm()->isSelectable() &&
        firearm()->getPlayer())
    {
        IObject* const holder = findClosestParentHavingNetworkable(firearm());
        if (holder && holder->getTemplate()->getClassID() == CID_SoldierTemplate)
        {
            Soldier* const soldier = static_cast<Soldier*>(holder);
            soldier->queryInterface(IID_IPlayerControlObject);    
             
             
            firearm()->m_pendingActiveWeapon = soldier->getPreviousWeapon();
        }
    }

    const unsigned int minimumTicks = m_template->getMinimumTimeToReloadTimes30();
    m_reloadState = kReloadCooldown;
    tick += minimumTicks;
    m_acceptFireAtTick = tick;

    if (m_outOfAmmoNotified && needsReload() && canReload())
        m_autoReloadStartTick = m_acceptFireAtTick;

    if (m_autoReloadPending && needsReload() && canReload())
    {
        if (m_acceptFireAtTick < static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            m_reloadState = kReloadRequested;
            doReload(m_acceptFireAtTick);
        }
        else
        {
            m_signalReload = true;
        }
    }
}

 
 
 
void IWeaponAmmoComp::postReload() {}

 
 
 
 
 
 
void IWeaponAmmoComp::outOfAmmo(bool) {}

 
 
 
void IWeaponAmmoComp::reload(ReloadState) {}

 
bool IWeaponAmmoComp::canBeRefilled() { return true; }

 
 
 
unsigned int AmmoComp::getInterfaceID() const { return IID_IWeaponAmmoComp; }

 
 
bool AmmoComp::preUpdate() { return false; }

 
 
 
void AmmoComp::fireStop(bool) {}

 
 
 
void AmmoComp::postSwitchFireRate(FireRate) {}

 
void AmmoComp::stoppedTracking() {}

 
 
void AmmoComp::postChangeTarget(IObject*) {}

 
 
void AmmoComp::projectileWasReset(IObject*) {}

 
 
 
void AmmoComp::stop() {}

 
 
void AmmoComp::exit() {}

void AmmoComp::destroy() {}

 
 
void AmmoComp::pickup() {}

 
 
void AmmoComp::reset() {}

 
 
 
 
 
bool AmmoComp::getSignalReloadComplete()
{
    const bool signalled = m_signalReloadComplete;
    m_signalReloadComplete = false;
    return signalled;
}

 
 
 
float AmmoComp::refillPercent(float percent, bool testOnly)
/* RECON: different 33:15289 */ {
    float carry = m_refillCarry;

    if (!needsRefill())
        return percent;

    if (m_lastRefillTick + kRefillCarryTicks <
        static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        carry = 0.0f;
    }

#if DEDICATED && !defined(_MSC_VER)
     
     
    const float fraction = ((float)((((percent))*((0.01f)))));
    const float amount = ((float)((((static_cast<unsigned int>(getMaxRefillAmount())))*((fraction)))));
    float total = ((float)((((((amount))-((0))))+((carry)))));
#else
    const float amount = static_cast<float>(getMaxRefillAmount()) * (percent * 0.01f);
    float total = amount + carry;
#endif

    int whole = 0;
    if (total > 1.0f)
    {
#if DEDICATED && !defined(_MSC_VER)
         
        whole = ((int)((total)));
#else
        whole = static_cast<int>(total);
#endif
        total -= static_cast<float>(whole);
        if (whole)
            percent = static_cast<float>(refillInternal(static_cast<unsigned int>(whole), testOnly));
    }

#if DEDICATED && !defined(_MSC_VER)
     
    if (total > m_refillCarry || (((static_cast<unsigned int>(whole)))>((percent))))
#else
    if (total > m_refillCarry || static_cast<float>(whole) > percent)
#endif
        percent = 0.0f;

    if (testOnly)
    {
        if (amount > 0.0f)
            return 0.0f;
        return percent;
    }

     
     
    if (whole)
    {
        IPlayer* const player = firearm()->getPlayer();
        if (player && gameLogic->isServer())
        {
            player->setGaveAmmoAtTick(
                static_cast<unsigned int>(WorldPref::getTickCount()), false);
        }
    }

    m_refillCarry = total;
    if (amount > 0.0f)
        m_lastRefillTick = static_cast<unsigned int>(WorldPref::getTickCount());

    return percent;
}

 
 
 
 
 
 
 
void AmmoComp::enable()
/* RECON: different 33:23157 */ {
    bool keepState = false;
    if (m_template->getReloadWithoutPlayer())
    {
        IObject* const holder = firearm()->getParent();
        if (holder && holder->getTemplate()->getClassID() != CID_SoldierTemplate)
            keepState = true;
    }

    if (keepState)
    {
        if (m_signalReload)
        {
            if (m_acceptFireAtTick < static_cast<unsigned int>(WorldPref::getTickCount()) &&
                m_reloadState == kReloadCooldown)
            {
                m_reloadState = kReloadRequested;
                doReload(m_acceptFireAtTick);
            }
        }
    }
    else
    {
        m_acceptFireAtTick = 0;
        m_autoReloadStartTick = 0;
        m_reloadState = kReloadIdle;
        m_changeMagAtTick = 0;
        m_reloadDoneAtTick = 0;
        m_signalReload = false;
    }

    firearm()->updateFlags(2, 0);

     
    if (m_reloadState == kReloadIdle &&
        m_template->getAutoReload() &&
        needsReload() &&
        canReload() &&
        m_template->getInstantReloadOnEnable())
    {
        reloadMag();
    }

    if (getBulletInChamber())
    {
        m_outOfAmmoNotified = false;
        firearm()->updateFlags(2, 0);
    }
}

void AmmoComp::disable()
{
    if (m_template->getReloadWithoutPlayer())
    {
        IObject* const holder = firearm()->getParent();
        if (holder && holder->getTemplate()->getClassID() != CID_SoldierTemplate)
            return;
    }

    m_reloadState = kReloadIdle;
    m_reloadStepsLeft = 0;
}

 
 
bool AmmoComp::busy()
{
    return m_reloadState > kReloadRequested || m_signalReload;
}

 
 
 
 
 
 
 
 
float AmmoComp::getReloadTimeLeftInPercent() const
{
    if (!getIsReloading())
        return 0.0f;

#if DEDICATED && !defined(_MSC_VER)
     
     
    const unsigned int remaining = m_reloadDoneAtTick -
        static_cast<unsigned int>(WorldPref::getTickCount());
    return static_cast<float>(remaining) /
           static_cast<float>(static_cast<unsigned int>(m_template->getReloadTimeTimes30()));
#elif DEDICATED
     
     
    const unsigned int remaining=m_reloadDoneAtTick-
        static_cast<unsigned int>(WorldPref::getTickCount());
    return ((float)((((remaining))/((static_cast<unsigned int>(m_template->getReloadTimeTimes30()))))));
#else
    return static_cast<float>(
               static_cast<int>(m_reloadDoneAtTick) - WorldPref::getTickCount()) /
           static_cast<float>(m_template->getReloadTimeTimes30());
#endif
}

float AmmoComp::getTotalReloadTimeLeftInPercent() const
/* RECON: different 33:31973 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    const unsigned int endTick = m_autoReloadStartTick
        + static_cast<unsigned int>(m_template->getReloadTimeTimes30());
    const unsigned int tick = static_cast<unsigned int>(WorldPref::getTickCount());
    const float left = ((float)((endTick - tick)));
    const float denominator = (((static_cast<unsigned int>(m_template->getReloadTimeTimes30())))+((static_cast<unsigned int>(m_template->getMinimumTimeToReloadTimes30()))));
    const float percent = ((float)((((left))/(denominator))));
    if (!m_template->getAutoReload())
        return getReloadTimeLeftInPercent();

    const unsigned int currentEndTick = m_autoReloadStartTick
        + static_cast<unsigned int>(m_template->getReloadTimeTimes30());
    const unsigned int currentTick = static_cast<unsigned int>(WorldPref::getTickCount());
    return currentEndTick >= currentTick ? percent : 0.0f;
#else
     
    const AmmoCompTemplate* const times = m_template;
    const unsigned int tick = static_cast<unsigned int>(WorldPref::getTickCount());
    const unsigned int left = static_cast<unsigned int>(m_template->getReloadTimeTimes30())
        - tick + m_autoReloadStartTick;
    const auto unsignedLoad = [](unsigned int value) -> float {
        const int signedValue = ((int)(value));
        const float loaded = (signedValue);
        return signedValue < 0 ? ((loaded)+((4294967296.0f))) : loaded;
    };
    const float numerator = unsignedLoad(left);
    const float minimum = unsignedLoad(
        static_cast<unsigned int>(times->getMinimumTimeToReloadTimes30()));
    const float reload = unsignedLoad(
        static_cast<unsigned int>(times->getReloadTimeTimes30()));
    const bool automatic = times->getAutoReload();
    const float denominator = ((minimum)+(reload));
    const volatile float percent = ((float)(((numerator)/(denominator))));
    if (!automatic)
        return getReloadTimeLeftInPercent();

    const unsigned int currentTick = static_cast<unsigned int>(WorldPref::getTickCount());
    const unsigned int endTick = static_cast<unsigned int>(m_template->getReloadTimeTimes30())
        + m_autoReloadStartTick;
    return endTick >= currentTick ? percent : 0.0f;
#endif
}

 
bool  AmmoComp::getBulletInChamber() const { return m_magazines[0] != 0; }
float AmmoComp::getReloadTime() const
{
    const float reload = m_template->getReloadTime();
    const float minimum = m_template->getMinimumTimeUntilReload();
    return minimum > reload ? minimum : reload;
}
int   AmmoComp::getMaxNrOfMags() const { return m_template->getNrOfMags(); }
int   AmmoComp::getMagSize() const { return m_template->getMagSize(); }
bool  AmmoComp::getAutoReload() const { return m_template->getAutoReload(); }
int AmmoComp::getMagVectorSize() const { return static_cast<int>(m_magazines.size()); }
int   AmmoComp::getMag0Size() const { return m_magazines[0]; }
AmmoCompTemplate::AmmoCompTemplate()
    : m_ammoType(0)
    , m_reloadTime(2.0f)
    , m_changeMagAt(0.7f)                  
    , m_autoReload(false)
    , m_instantReloadOnEnable(false)
    , m_nrOfMags(5)
    , m_magSize(30)
    , m_reloadAmount(0)
    , m_toggleWhenNoAmmo(false)
    , m_reloadWithoutPlayer(true)          
{
     
    m_reloadTimeTimes30 = tick_conversion::stored(m_reloadTime);
    setMinimumTimeToReload(0.0f);
    setExtraReloadTimeFirst(0.0f);
    setExtraReloadTimeLast(0.0f);
}

 
ReloadState AmmoComp::getReloadState() const { return m_reloadState; }

 
 
std::vector<int>* AmmoComp::getAmmo() { return &m_magazines; }


 
 
 
 
 
 
 
bool  AmmoComp::getIsReloading() const { return m_reloadState > kReloadCooldown; }
static int stub_59(int*) /* RECON: stub 33:51597 */ { int a[40]; a[0] = 0; stub_59(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_59(a); } return x+y+z; }
unsigned int AmmoCompTemplate::getInterfaceID() { return IID_IWeaponAmmoCompTemplate; }
IObjectComponent* AmmoCompTemplate::createComponent()
{
    Debug(DEBUGTYPE_6, "Game/Objects/Weapons/AmmoComponents/AmmoComp.h", 154, "") << "Virtual type";
    return 0;
}

void AmmoCompTemplate::objectCreated(IObject*) {}
void AmmoCompTemplate::objectDestroyed(IObject*) {}
void AmmoCompTemplate::setTemplate(IObjectTemplate*) {}

void* AmmoCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_AmmoCompTemplate)
        return this;
    return 0;
}

 
 
 
unsigned int AmmoCompTemplate::getClassID() const { return CID_AmmoCompTemplate; }

 
 

 
 
void AmmoCompTemplate::setChangeMagAt(float value)
/* RECON: different 33:48603 */ {
#if DEDICATED && !defined(_MSC_VER)
     
    if (value > 1.0f)
    {
        m_changeMagAt = 1.0f;
        return;
    }
    m_changeMagAt = value < 0.0f ? 0.0f : value;
#else
    float clamped = 1.0f;
    if (value <= 1.0f)
    {
        clamped = 0.0f;
        if (value >= 0.0f)
            clamped = value;
    }
    m_changeMagAt = clamped;
#endif
}
static int stub_67(int*) /* RECON: stub 33:48603 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_67(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_67(a); } return x+y+z; }
void AmmoCompTemplate::setReloadTime(float seconds)
{
     
    m_reloadTime = seconds;
    m_reloadTimeTimes30 = tick_conversion::stored(seconds);
}

void AmmoCompTemplate::setExtraReloadTimeFirst(float seconds)
{
     
    m_firstShotExtraTime = seconds;
    m_extraReloadTimeFirstTimes30 = tick_conversion::stored(seconds);
}

void AmmoCompTemplate::setExtraReloadTimeLast(float seconds)
{
     
    m_lastShotExtraTime = seconds;
    m_lastShotExtraTimeTimes30 = tick_conversion::stored(seconds);
}

void AmmoCompTemplate::setMinimumTimeToReload(float seconds)
{
     
    m_minimumTimeUntilReload = seconds;
    m_minimumTimeToReloadTimes30 = tick_conversion::stored(seconds);
}

 
 
 
 
bool AmmoCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;

    if (m_ammoType != 0)
        script << "ObjectTemplate.ammo.ammoType " << m_ammoType << std::endl;
    if (m_nrOfMags != 5)
        script << "ObjectTemplate.ammo.nrOfMags " << m_nrOfMags << std::endl;
    if (m_magSize != 30)
        script << "ObjectTemplate.ammo.magSize " << m_magSize << std::endl;
    if (m_reloadAmount != 0)
        script << "ObjectTemplate.ammo.reloadAmount " << m_reloadAmount << std::endl;
    if (m_changeMagAt != 0.7f)
        script << "ObjectTemplate.ammo.changeMagAt " << m_changeMagAt << std::endl;
    if (m_reloadTime != 2.0f)
        script << "ObjectTemplate.ammo.reloadTime " << m_reloadTime << std::endl;
    if (m_firstShotExtraTime != 0.0f)
        script << "ObjectTemplate.ammo.firstShotExtraTime " << m_firstShotExtraTime << std::endl;
    if (m_lastShotExtraTime != 0.0f)
        script << "ObjectTemplate.ammo.lastShotExtraTime " << m_lastShotExtraTime << std::endl;
    if (m_minimumTimeUntilReload != 0.0f)
    {
        script << "ObjectTemplate.ammo.minimumTimeUntilReload "
               << m_minimumTimeUntilReload << std::endl;
    }
    if (m_autoReload)
        script << "ObjectTemplate.ammo.autoReload " << m_autoReload << std::endl;
    if (m_instantReloadOnEnable)
    {
        script << "ObjectTemplate.ammo.instantReloadOnEnable "
               << m_instantReloadOnEnable << std::endl;
    }
    if (!m_magLinkWeapon.empty())
        script << "ObjectTemplate.ammo.magLinkWeapon " << m_magLinkWeapon << std::endl;
    if (m_toggleWhenNoAmmo)
        script << "ObjectTemplate.ammo.toggleWhenNoAmmo " << m_toggleWhenNoAmmo << std::endl;
    if (m_reloadWithoutPlayer)
    {
        script << "ObjectTemplate.ammo.reloadWithoutPlayer "
               << m_reloadWithoutPlayer << std::endl;
    }

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
/* RECON: missing 33:10627 dice::hfe::world::WeaponComp::init */
/* RECON: missing 33:14231 dice::hfe::world::WeaponComp::getObject */
/* RECON: missing 33:16917 dice::hfe::world::WeaponComp::handleUpdate */
/* RECON: missing 33:32164 dice::hfe::world::WeaponComp::~WeaponComp */
/* RECON: missing 33:44425 dice::hfe::world::WeaponComp::queryInterface */
/* RECON: missing 33:46006 dice::hfe::world::WeaponComp::hasUpdate */
/* RECON: missing 33:51278 dice::hfe::world::WeaponComp::setObject */
/* RECON: missing 33:51345 dice::hfe::world::WeaponComp::getRef */
/* RECON: missing 33:55764 dice::hfe::world::WeaponComp::~WeaponComp */
/* RECON: missing 33:59863 dice::hfe::world::WeaponComp::release */
/* RECON: missing 33:60631 dice::hfe::world::WeaponComp::addRef */
