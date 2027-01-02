/* RECON: partial 33:2355 */ #line 1 "Game/Objects/Weapons/FireComponents/FireComp.cpp"
 
#include <iostream>
#include "../../FireCompTemplate.h"
#include "../../../../Platform/X87Compat.h"
#include "../../TickConversion.h"
#include "FireComp.h"
#include "../../Projectiles/ProjectileFrame.h"
#include "SingleFireComp.h"

#include "../GenericFireArm.h"
#include "../../GenericFireArmTemplate.h"
#include "../../GrapplingHookRopeTemplate.h"
#include "../../ICameraObject.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../ObjectLayoutAccess.h"
#include "../../Projectiles/GenericProjectile.h"
#include "../../Projectiles/GenericProjectileTemplate.h"
#include "../../TemplateLeaves.h"

#include "../../../IGame.h"
#include "../../../IGameLogic.h"
#include "../../../Utility/Vars.h"

#include "../../../../Core/EventManager.h"
#include "../../../../Core/RandomSample.h"
#include "../../../../Core/System.h"
#include "../../../../Physics/HeightmapCluster.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../Scene/Object/ObjectManager.h"
#include "../../../../Scene/Object/PlayerManager.h"
#include "../../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

#include <cfloat>
#include <cmath>
#include <cstdio>                 
#include <cstdlib>                
#include <cstring>
#include <map>
#include <sstream>

#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Stream/IStream.h"

namespace dice {
namespace hfe {
namespace world {

 
 
namespace {
bool fireRateTraceArmed()
/* RECON: unverified */ {
    static int armed = -1;
    if (armed < 0)
        armed = std::getenv("BF2_TRACE_FIRERATE") ? 1 : 0;
    return armed != 0;
}

inline bool isEqual(const Vec3& left, const Vec3& right)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    const float* const a = &left.x;
    const float* const b = &right.x;
    return std::fabs(a[0] - b[0]) <= FLT_EPSILON
        && std::fabs(a[1] - b[1]) <= FLT_EPSILON
        && std::fabs(a[2] - b[2]) <= FLT_EPSILON;
}

inline bool isNotEqual(const Vec3& left, const Vec3& right)  // [CHOSEN, not recovered] invented helper function, name guessed
/* RECON: unverified */ {
    return !isEqual(left, right);
}
}


 

#if !DEDICATED
 
void FireCompTemplate::setProjectileStartPosition(Vec3 position)
/* RECON: unverified */ {
    std::memcpy(&m_projectileStartPosition, &position, sizeof(position));
}
#endif


 
 
 
 
 
unsigned int FireCompTemplate::getInterfaceID()
{
    return IID_IWeaponFireCompTemplate;
}

 
 
 
 
void FireCompTemplate::objectCreated(IObject*)       {}

 
 
void FireCompTemplate::objectDestroyed(IObject*)     {}

 
 
void FireCompTemplate::setTemplate(IObjectTemplate*) {}

FireCompTemplate::FireCompTemplate()
    : m_fireStartDelay()
    , m_fireLaunchDelay(m_fireStartDelay.value = 0.0f)
    , m_fireLaunchDelayTimes30(0)
    , m_fireRates()
    , m_roundsPerMinute(600)
    , m_fireInCameraDof(false)
    , m_fireInCameraDofLocked(false)
    , m_batchSize(1)
    , m_burstSize(3)
    , m_fireInput(io::PIFire)
    , m_altFireInput(io::PINone)
    , m_ignoreFireButton(io::PINone)
    , m_projectileStartPosition(0.0f, 0.0f, 0.0f)
    , m_projectileStartRotation(0.0f, 0.0f, 0.0f)
    , m_maxProjectilesInWorld(0)
/* RECON: different 33:64100 33:65601 */ {

     
     
    setRoundsPerMinute(600);
    m_timePerRound = 1800 / m_roundsPerMinute;
}

void FireCompTemplate::setRoundsPerMinute(int roundsPerMinute)
/* RECON: different 33:18472 */ {
    m_roundsPerMinute = roundsPerMinute;
    m_timePerRound = 1800 / roundsPerMinute;
}

 
 
void FireCompTemplate::setFireLaunchDelay(float delay)
{
     
    m_fireLaunchDelay = delay;
    m_fireLaunchDelayTimes30 = tick_conversion::stored(delay);
}

 
static int stub_10(int*) /* RECON: stub 33:50926 */ { int a[40]; a[0] = 0; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; } FireCompTemplate::~FireCompTemplate()
/* RECON: unverified */ {
}
IObjectComponent* FireCompTemplate::createComponent()
{
    Debug(DEBUGTYPE_6, "Game/Objects/Weapons/FireComponents/FireComp.h", 210, "")
        << "Virtual type";
    return 0;
}

 
 
 
void* FireCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_FireCompTemplate)
        return this;
    return 0;
}

 
 
 
 
unsigned int FireCompTemplate::getClassID() const
{
    return CID_FireCompTemplate;
}

 

namespace {

 
 
int* const localPrediction = Vars::getInt("local-prediction", 0);
int* const localPredictionConfirmTime = Vars::getInt("local-prediction-confirmtime", 30);

IPlayerControlObject* findPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IPlayerControlObject* const pco = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (pco)
            return pco;
    }
    return 0;
}

inline void queryProjectileObject(IObject* object, IProjectileObject*& projectileFace) // [CHOSEN, not recovered] invented helper, name and signature guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] body of invented helper
    projectileFace = static_cast<IProjectileObject*>(object->queryInterface(IID_IProjectileObject)); // [CHOSEN, not recovered] body of invented helper
} // [CHOSEN, not recovered] body of invented helper

void normalizeAxis(float& x, float& y, float& z)
/* RECON: unverified */ {
#if DEDICATED
     
    Vec3 value(x,y,z);
    projectile_frame::normalisePe(value);
    x=value.x; y=value.y; z=value.z;
#else
    const float lengthSquared = x * x + y * y + z * z;
    if (std::fabs(lengthSquared - 1.0f) < FLT_EPSILON)
        return;

    if (std::fabs(lengthSquared) >= FLT_EPSILON)
    {
        const float inverseLength = 1.0f / std::sqrt(lengthSquared);
        x *= inverseLength;
        y *= inverseLength;
        z *= inverseLength;
    }
    else
    {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    }
#endif
}

float unitRandom(Random& random)
/* RECON: unverified */ {
     
     
    const unsigned int raw = ((random.getRaw() >> 7) | 1u) + 1u;
    return static_cast<float>(static_cast<int>(raw)) * 0.000000059604645f;
}

}  

 
 
extern IBase* heightmapCluster;

 
 
inline IWeaponFireComp::~IWeaponFireComp() {}
IWeaponDeviationComp::~IWeaponDeviationComp() /* RECON: unverified */ {}
void IWeaponFireComp::postFire(WeaponFireEvent&) {}
void IWeaponFireComp::fireComplete(unsigned int) {}

 
 
 
void IWeaponFireComp::postSwitchFireRate(FireRate) {}
unsigned int FireComp::getInterfaceID() const { return IID_IWeaponFireComp; }
bool FireComp::isSelectable() const { return true; }
void FireComp::stoppedTracking() {}
void FireComp::postChangeTarget(IObject*) {}

 
void FireComp::stop() {}

 
 
 
void FireComp::exit() {}

void FireComp::setAllowEffects(bool allow) { m_allowEffects = allow; }
std::vector<IObject*>* FireComp::getFiredProjectiles() { return &m_firedProjectiles; }
Vec3 FireComp::getStartPos() const { return Vec3(0.0f, 0.0f, 0.0f); }
Vec3 FireComp::getEndPos() const { return Vec3(0.0f, 0.0f, 0.0f); }
bool FireComp::getSignalFire()
{
    const bool result = m_signalFire;
    m_signalFire = false;
    return result;
}
bool FireComp::getSignalComplete()
{
    const bool result = m_signalComplete;
    m_signalComplete = false;
    return result;
}
unsigned int FireComp::getSignalCompleteAtTick() { return m_signalCompleteAtTick; }
FireRate FireComp::getFireRate() const { return m_fireRate; }
void FireComp::setFireRate(FireRate rate) { m_fireRate = rate; }
void FireComp::setMaxShots(int maximum, int magazineCount)
{
    m_maxShots = maximum;
    m_cachedMagazineCount = magazineCount;
}
bool FireComp::getFireStartDelay() const { return m_fireStartDelay; }
void FireComp::setFireStartDelay(bool delay) { m_fireStartDelay = delay; }
unsigned int FireComp::getFireAtTick() const { return m_fireAtTick; }
void FireComp::setFireAtTick(unsigned int tick) { m_fireAtTick = tick; }
int FireComp::getLastFiredProjectileId() const { return -1; }
int FireComp::getDummyShotsFired() const { return m_dummyShotsFired; }
bool FireComp::isFireLaunchDelay() const { return false; }
FireState FireComp::getFireState() const { return m_fireState; }
static int stub_46(int*) /* RECON: stub */ { int a[40]; stub_46(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_46(a); } return x+y+z; } FireComp::FireComp(FireCompTemplate* objectTemplate)
    : m_projectiles()
    , m_lastMagazineIndex(-1)
    , m_fireAtTick(0)
    , m_reloadAtTick(0)
    , m_sequenceNumber(0)
    , m_maxShots(0)
    , m_fireCompletionState(0)
    , m_lastFiredProjectileId(-1)
    , m_fireStartDelay(false)
    , m_fireStartDelayTicks(0)
    , m_postReloadState(0)
    , m_fireLaunchDelayPending(false)
    , m_signalFire(false)
    , m_signalComplete(false)
    , m_signalCompleteAtTick(0)
    , m_firedProjectiles()
    , m_random()
    , m_template(objectTemplate)
    , m_dummyShotsFired(0)
    , m_fireButtonLastHeldAtTick(0)
    , m_altFireButtonLastHeldAtTick(0)
    , m_allowEffects(true)
    , m_currentProjectile(0)
    , m_fireState(static_cast<FireState>(0))
{
     
     
    const std::vector<FireRate>& rates = objectTemplate->getFireRates();
    if (rates.size() == 0)
        m_fireRate = static_cast<FireRate>(2);
    else
        m_fireRate = rates[0];

     
    m_weaponState = 0;
}
void FireComp::updateComponent(float, unsigned int) {}

unsigned int FireComp::getSequenceNr() { return m_sequenceNumber; }
void FireComp::setCurrentProjectile(IObject*)
{
     
    m_currentProjectile = 0;
}
void FireComp::enable()
{
    m_currentProjectile = 0;
    m_fireStartDelay = false;
}
io::PlayerInputMap FireComp::getFireInput() const { return m_template->getFireInput(); }

io::PlayerInputMap FireComp::getAltFireInput() const { return m_template->getAltFireInput(); }

void FireComp::setFireState(FireState state) { m_fireState = state; }

int FireComp::getRoundsPerMinute() const { return m_template->getRoundsPerMinute(); }
int FireComp::getBurstSize() const { return m_template->getBurstSize(); }
FireComp::~FireComp() /* RECON: different 33:20090 33:39970 */ {}

 
void FireComp::setWeaponState(unsigned int) {}

unsigned int FireComp::getWeaponState() const { return 0; }
static int stub_59(int*) /* RECON: stub 33:17848 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_59(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_59(a); } return x+y+z; } bool FireComp::requestReload(bool)
{
    return m_fireState == static_cast<FireState>(0);
}
void FireComp::projectileWasReset(IObject*) {}
void FireComp::disable() {}

 
 
bool FireComp::busy() { return false; }
void FireComp::pickup() {}
void FireComp::reset() {}
IObject* FireComp::getAlternateObject() const { return 0; }
int FireComp::fire(bool, int) { return 0; }
bool FireComp::ownsProjectile(IObject*) const { return false; }
bool FireComp::releaseProjectile(IObject*) { return false; }
bool FireComp::launchesProjectiles(int) const { return true; }
void FireComp::addProjectileReference(IObject*) {}

IWeaponSoundComp::~IWeaponSoundComp() /* RECON: unverified */ {}

IWeaponTargetComp::~IWeaponTargetComp() /* RECON: unverified */ {}

void IWeaponTargetComp::stoppedTracking() {}

void IWeaponTargetComp::postChangeTarget(IObject*) {}

extern int* g_localPredictionConfirmationTime;

void FireComp::initComponent(WeaponInitEvent&)
/* RECON: different 33:61256 */ {
    if (!m_template->getFireInCameraDof() || !m_template->getFireInCameraDofLocked())
        return;

    IPlayerControlObject* const pco = findPlayerControlObject(firearm());
    if (!pco)
        return;

    IObject* const pcoObject = static_cast<IObject*>(pco->queryInterface(IID_IObject));
    for (IObject* child = pcoObject->getChild(); child; child = child->getSibling())
    {
        if (child->queryInterface(IID_ICameraObject))
        {
            Mat4 inverse;
            inverse.setInverse(firearm()->getAbsoluteTransformation());
            m_lockedCameraTransform.mult(child->getAbsoluteTransformation(), inverse);
        }
    }
}

bool FireComp::requestFire(bool released, bool)
/* RECON: different 33:14375 */ {
    IPlayer* const player = firearm()->getPlayer();
    if (m_template->getIgnoreFireButton() != io::PINone
        && m_template->getIgnoreFireButton() == player->getCurrentFiringButton())
        return false;

    if (m_fireRate == static_cast<FireRate>(2))
    {
        m_fireLaunchDelayPending = !released;
    }
    else
    {
        if (released)
            return false;
        m_fireLaunchDelayPending = true;
    }
    return true;
}

 
 
 
 
 
void FireComp::fireComplete(unsigned int)
/* RECON: different 33:23245 */ {
     
    firearm()->getPlayer();
    setFireState(static_cast<FireState>(0));

    if (m_fireRate == static_cast<FireRate>(1))
    {
        if (m_sequenceNumber >= static_cast<unsigned int>(m_template->getBurstSize() - 1))
        {
            m_sequenceNumber = 0;
        }
        else
        {
            ++m_sequenceNumber;
            m_fireLaunchDelayPending = false;
            m_signalFire = true;
        }
    }
    else if (m_fireRate == static_cast<FireRate>(2)
             && m_fireButtonLastHeldAtTick
                    == static_cast<unsigned int>(WorldPref::getTickCount())
             && m_template->getIgnoreFireButton() != m_template->getFireInput())
    {
        m_fireLaunchDelayPending = false;
        m_signalFire = true;
    }

     
     
     
     
     
    if (fireRateTraceArmed() && static_cast<int>(m_fireRate) != 0)
    {
        std::fprintf(stderr,
                     "[FRTRACE] fireComplete rate=%d tick=%d heldAtTick=%u equal=%d"
                     " ignore=%d fireIn=%d signalFire=%d\n",
                     static_cast<int>(m_fireRate), WorldPref::getTickCount(),
                     m_fireButtonLastHeldAtTick,
                     m_fireButtonLastHeldAtTick
                         == static_cast<unsigned int>(WorldPref::getTickCount()) ? 1 : 0,
                     static_cast<int>(m_template->getIgnoreFireButton()),
                     static_cast<int>(m_template->getFireInput()),
                     m_signalFire ? 1 : 0);
        std::fflush(stderr);
    }

    m_fireStartDelay = false;
    m_signalComplete = true;
    m_signalCompleteAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
}

bool FireComp::launchProjectile(int index) // [CHOSEN, not recovered] position in file chosen by register state
{
    (void)index;

    Vec3 position; // [CHOSEN, not recovered] unused zeroed vector in listing, name guessed
    Vec3 velocity;

    IPlayer* const player = firearm()->getPlayerByForce();
    const Mat4& origin = getProjectileOrigin();
    const Vec3& forward = *reinterpret_cast<const Vec3*>(&origin.m[8]); // [CHOSEN, not recovered] row access form and name guessed
    velocity.set(&forward.scaledBy(firearm()->getVelocity()).x); // [CHOSEN, not recovered] float copy of temporary, form guessed

    IObject* const root = getRootParent(firearm());
    IPhysicsNode* const rootNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(root));
    if (rootNode)
    {
        const Vec3& inherited = rootNode->getAbsolutePositionalSpeed();
        velocity.x += inherited.x;
        velocity.y += inherited.y;
        velocity.z += inherited.z;
    }

    bool launched = false;
    m_dummyShotsFired = 0;
    for (int shot = 0; shot < m_template->getBatchSize(); ++shot)
    {
        IObjectTemplate* const objectTemplate = firearm()->getProjectileTemplate();
        if (ignoreNetworkedProjectileOnClient(objectTemplate))
        {
            m_firedProjectiles.push_back(0);
        }
        else
        {
            IObject* const object = setupProjectile(origin, velocity);
            if (!object)
                continue;

            IProjectileObject* projectileFace; // [CHOSEN, not recovered] filled by invented helper
            queryProjectileObject(object, projectileFace); // [CHOSEN, not recovered] call of invented helper
            if (projectileFace && projectileFace->getLocalPredict())
            {
                m_currentProjectile = static_cast<unsigned int>(WorldPref::getTickCount());
            }

            if (object->queryInterface(IID_IPlayerControlObject) && gameLogic->isServer())
            {
                void* const aiObject = object_detail::LayoutAccess::aiObject(object);
                if (aiObject)
                    eventManager->postEvent(ECAI, 19, aiObject, 0.0f);
                game->enterVehicle(player, object, false);
            }
        }
        launched = true;
    }

    if (m_allowEffects)
    {
        for (IObject* child = firearm()->getChild(); child; child = child->getSibling())
            child->handleMessage(static_cast<TemplateMessage>(0), player, false);
    }

    if (!launched) // [CHOSEN, not recovered] return form chosen, same listing
        return false; // [CHOSEN, not recovered] return form chosen, same listing

    if (m_template->getBatchSize() > 0) // [CHOSEN, not recovered] return form chosen, same listing
        m_dummyShotsFired = m_template->getBatchSize() - 1;
    return true; // [CHOSEN, not recovered] return form chosen, same listing
}

void FireComp::setFirebuttonLastHeldAtTick(io::PlayerInputMap input, unsigned int tick)
{
    if (input == m_template->getFireInput())
        m_fireButtonLastHeldAtTick = tick;
    else if (input == m_template->getAltFireInput())
        m_altFireButtonLastHeldAtTick = tick;
}

bool FireComp::isWaitingForMissileConfirm() const
{
    const unsigned int deadline = m_currentProjectile
        + static_cast<unsigned int>(*g_localPredictionConfirmationTime);
    return deadline > static_cast<unsigned int>(WorldPref::getTickCount());
}

void FireComp::destroy()
/* RECON: different 33:57505 */ {
    for (std::list<WeakPtr<IObject> >::iterator it = m_projectiles.begin();
         it != m_projectiles.end(); ++it)
    {
        IObject* const projectile = it->get();
        if (projectile)
        {
            objectManager->postMessage(
                projectile,
                static_cast<TemplateMessage>(32),
                firearm()->m_template->m_keepProjectiles);
        }
    }
}

bool FireCompTemplate::makeScript(io::IStream* stream)  // [CHOSEN, not recovered] position in file chosen by register state
{
    std::ostringstream script;

    if (m_roundsPerMinute != 600)
        script << "ObjectTemplate.fire.roundsPerMinute " << m_roundsPerMinute << std::endl;

    RandomDistribution& startDelay = m_fireStartDelay;
    if (startDelay.distribution != CRD_NONE || startDelay.value != 0.0f)
        script << "ObjectTemplate.fire.fireStartDelay " << startDelay << std::endl;

    if (m_fireLaunchDelay != 0.0f)
        script << "ObjectTemplate.fire.fireLaunchDelay " << m_fireLaunchDelay << std::endl;

    if (m_fireInput != io::PIFire)
        script << "ObjectTemplate.fire.fireInput " << m_fireInput << std::endl;

    if (m_altFireInput != io::PINone)
        script << "ObjectTemplate.fire.altFireInput " << m_altFireInput << std::endl;

    for (unsigned int i = 0; i < m_fireRates.size(); ++i)
        script << "ObjectTemplate.fire.addFireRate " << m_fireRates[i] << std::endl;

    if (m_burstSize != 3)
        script << "ObjectTemplate.fire.burstSize " << m_burstSize << std::endl;

    if (isNotEqual(m_projectileStartPosition, Vec3(0.0f, 0.0f, 0.0f)))
    {
        std::ostream& out = script << "ObjectTemplate.fire.projectileStartPosition ";
        out << m_projectileStartPosition.x << '/';
        out << m_projectileStartPosition.y << '/';
        out << m_projectileStartPosition.z << std::endl;
    }

    if (isNotEqual(m_projectileStartRotation, Vec3(0.0f, 0.0f, 0.0f)))
    {
        std::ostream& out = script << "ObjectTemplate.fire.projectileStartRotation ";
        out << m_projectileStartRotation.x << '/';
        out << m_projectileStartRotation.y << '/';
        out << m_projectileStartRotation.z << std::endl;
    }

    if (m_fireInCameraDof)
    {
        script << "ObjectTemplate.fire.fireInCameraDof " << m_fireInCameraDof << std::endl;
        if (m_fireInCameraDofLocked)
        {
            script << "ObjectTemplate.fire.fireInCameraDofLocked "
                   << m_fireInCameraDofLocked << std::endl;
        }
    }

    if (m_batchSize != 1)
        script << "ObjectTemplate.fire.batchSize " << m_batchSize << std::endl;

    if (m_ignoreFireButton != io::PINone)
        script << "ObjectTemplate.fire.ignoreFireButton " << m_ignoreFireButton << std::endl;

    if (m_maxProjectilesInWorld != 0)
    {
        script << "ObjectTemplate.fire.maxProjectilesInWorld "
               << m_maxProjectilesInWorld << std::endl;
    }

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

bool FireComp::preUpdate()
/* RECON: different 33:35946 */ {
    if (!m_fireStartDelay)
        return false;

    if (m_fireAtTick + m_fireStartDelayTicks
        >= static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        return false;
    }

    m_fireLaunchDelayPending = false;
    m_fireStartDelay = false;
    setFireState(static_cast<FireState>(2));
    return true;
}

bool FireComp::getUseLocalPrediction(dice::hfe::world::IObjectTemplate const* objectTemplate)
{
    extern int* g_localPrediction;

    IPlayer* const player = firearm()->getPlayerByForce();
    IProjectileObjectTemplate* const projectileTemplate =
        static_cast<IProjectileObjectTemplate*>(
            objectTemplate->queryInterface(IID_IProjectileObjectTemplate));

    return !gameLogic->isServer()
        && player == playerManager->getLocalHumanPlayer()
        && projectileTemplate
        && !objectTemplate->getNetworkableInfo().empty()
        && (projectileTemplate->getLocalPredictOnClient()
            || *g_localPrediction == 1);
}

bool FireComp::ignoreNetworkedProjectileOnClient(dice::hfe::world::IObjectTemplate const* objectTemplate)
/* RECON: different 33:52093 */ {
    if (!objectTemplate)
        return false;
    if (getUseLocalPrediction(objectTemplate))
        return false;
    if (objectTemplate->getNetworkableInfo().empty())
        return false;
    if (gameLogic->isServer())
        return false;
    return true;
}

IObject* FireComp::createProjectile(const IObjectTemplate* objectTemplate, const Mat4& transform)
/* RECON: different 33:51211 */ {
    if (!objectTemplate)
        return 0;

    const bool useLocalPrediction = getUseLocalPrediction(objectTemplate);
    IObject* object = 0;

    if (!objectTemplate->getNetworkableInfo().empty())
    {
        if (useLocalPrediction)
        {
            object = objectTemplate->createObject();
            object->setAbsoluteTransformation(transform);

            IProjectileObject* const projectileFace = static_cast<IProjectileObject*>(
                object->queryInterface(IID_IProjectileObject));
             
             
            projectileFace->setLocalPredict(true);
            object->init();

            IPhysicsNode* const node = static_cast<IPhysicsNode*>(
                object_detail::LayoutAccess::physicsNode(object));
            if (node)
                node->setIsAwake();

            firearm()->setLocalPredictedProjectile(object);
        }
        else
        {
            float zDegrees;
            float xDegrees;
            float yDegrees;
            getRotationZXY(transform, zDegrees, xDegrees, yDegrees);

            const Vec3 position(transform.m[12], transform.m[13], transform.m[14]);
            const Vec3 rotation(-yDegrees, -xDegrees, -zDegrees);
            object = gameLogic->spawnObject(objectTemplate, position, rotation, 1);
        }
    }
    else if (useLocalPrediction)
    {
        object = objectTemplate->createObject();
        object->setAbsoluteTransformation(transform);

        IProjectileObject* const projectileFace = static_cast<IProjectileObject*>(
            object->queryInterface(IID_IProjectileObject));
        projectileFace->setLocalPredict(true);
        object->init();

        IPhysicsNode* const node = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(object));
        if (node)
            node->setIsAwake();

        firearm()->setLocalPredictedProjectile(object);
    }
    else
    {
        object = objectManager->createObject(objectTemplate, 0, 0);
        object->setAbsoluteTransformation(transform);
    }

    if (object && firearm()->getVelocity() > 150.0f)
        object->updateFlags(2, 1026);

    return object;
}

void FireComp::setProjectileParameters(IProjectileObject* projectileFace,
                                       IPlayerControlObject* pco)
/* RECON: different 33:56309 */ {
    IPlayer* const player = firearm()->getPlayer();

    projectileFace->setPlayer(player);
    if (player)
        projectileFace->setTeam(player->getTeam());

    projectileFace->setLauncherWeapon(firearm());
    if (!pco)
    {
        projectileFace->setLauncherVehicle(0);
    }
    else
    {
        projectileFace->setLauncherVehicle(
            static_cast<IObject*>(pco->queryInterface(IID_IObject)));
    }
}

 
bool FireComp::isFireRateValid(FireRate rate)
/* RECON: different 33:57170 */ {
    if (rate == m_fireRate)
        return true;

    const unsigned int count = m_template->getFireRates().size();
    for (unsigned int i = 0; i < count; ++i)
    {
        if (m_template->getFireRates()[i] == rate)
            return true;
    }
    return false;
}

 
 
void FireComp::switchFireRate()
/* RECON: different 33:51600 */ {
    const std::vector<FireRate>& rates = m_template->getFireRates();

    if (fireRateTraceArmed())
    {
        std::fprintf(stderr, "[FRTRACE] switchFireRate tick=%d cur=%d rates=%u [",
                     WorldPref::getTickCount(), static_cast<int>(m_fireRate),
                     static_cast<unsigned int>(rates.size()));
        for (unsigned int t = 0; t < rates.size(); ++t)
            std::fprintf(stderr, "%s%d", t ? "," : "", static_cast<int>(rates[t]));
        std::fprintf(stderr, "]");
    }

    if (rates.size() <= 1)
    {
        if (fireRateTraceArmed())
        {
            std::fprintf(stderr, " -> EARLY RETURN (size<=1)\n");
            std::fflush(stderr);
        }
        return;
    }

     
     
    for (unsigned int i = 0; i < rates.size(); ++i)
    {
        if (rates[i] == m_fireRate)
        {
            ++i;
            if (i >= rates.size())
                i = 0;
            m_fireRate = rates[i];
        }
    }

    if (fireRateTraceArmed())
    {
        std::fprintf(stderr, " -> %d\n", static_cast<int>(m_fireRate));
        std::fflush(stderr);
    }
}

 
void FireComp::outOfAmmo(bool)
{
    m_sequenceNumber = static_cast<unsigned int>(m_template->getBurstSize() - 1);
}


void FireComp::reload(ReloadState state)
{
    if (state != static_cast<ReloadState>(2))
        m_reloadAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
}

 
 
void FireComp::postReload()
{
    m_sequenceNumber = 0;
}

 
 
void FireComp::fireStop(bool)
{
    m_fireStartDelay = false;
    if (m_fireState == static_cast<FireState>(1))
        m_fireState = static_cast<FireState>(0);
}

 
 
 
const Mat4& FireComp::getProjectileOrigin() const
/* RECON: different 33:23120 */ {
    IPlayer* const player = firearm()->getPlayerByForce();
    IObject* vehicle = 0;

    if (player)
    {
        vehicle = player->getVehicle();
        if (vehicle)
        {
            IPlayerControlObject* const vehiclePco = findPlayerControlObject(vehicle);
            if (vehiclePco->isChildSoldierActive())
                vehicle = vehiclePco->getOccupingObject();
        }
    }

    if (firearm()->m_byte208)
    {
        m_projectileOrigin = firearm()->getAbsoluteTransformation();
    }
    else if (!vehicle || vehicle->getTemplate()->getClassID() != CID_SoldierTemplate)
    {
        if (!m_template->getFireInCameraDof())
        {
            m_projectileOrigin = firearm()->getAbsoluteTransformation();
        }
        else if (m_template->getFireInCameraDofLocked())
        {
            m_projectileOrigin.mult(
                m_lockedCameraTransform, firearm()->getAbsoluteTransformation());
        }
        else
        {
            ICameraObject* const camera = player->getCamera();
            if (!camera || camera->getViewMode() != static_cast<CameraViewMode>(2))
            {
                 
                ICameraObject* const currentCamera = player->getCamera();
                IObject* cameraObject = 0;
                if (currentCamera)
                {
                    cameraObject = static_cast<IObject*>(
                        currentCamera->queryInterface(IID_IObject));
                }
                m_projectileOrigin = cameraObject->getAbsoluteTransformation();
            }
            else
            {
                m_projectileOrigin = camera->getTransformation(0.0f);
            }
        }
    }
    else
    {
        IPlayerControlObject* const pco = findPlayerControlObject(firearm());
        if (!pco)
        {
            ICameraObject* const camera = player->getCamera();
            IObject* cameraObject = 0;
            if (camera)
                cameraObject = static_cast<IObject*>(camera->queryInterface(IID_IObject));
            m_projectileOrigin = cameraObject->getAbsoluteTransformation();
        }
        else
        {
            ICameraObject* const camera = pco->getActiveCamera();
            if (camera)
            {
                IObject* const cameraObject = static_cast<IObject*>(
                    camera->queryInterface(IID_IObject));
                if (cameraObject)
                    m_projectileOrigin = cameraObject->getAbsoluteTransformation();
            }
        }
    }

#if DEDICATED && !defined(_MSC_VER)
     
     
    for (int axis = 2; axis >= 0; --axis)
    {
        Vec3 value(m_projectileOrigin.m[axis*4],m_projectileOrigin.m[axis*4+1],
                   m_projectileOrigin.m[axis*4+2]);
        projectile_frame::normalise(value,
            projectile_frame::lengthZYX(projectile_frame::load(value)),axis == 0);
        m_projectileOrigin.m[axis*4] = value.x;
        m_projectileOrigin.m[axis*4+1] = value.y;
        m_projectileOrigin.m[axis*4+2] = value.z;
    }
     
     
    const Vec3& offset = m_template->getProjectileStartPosition();
    const float offsets[3] = {offset.x,offset.y,offset.z};
    for (int axis = 2; axis >= 0; --axis)
        for (int lane = 0; lane < 3; ++lane)
            m_projectileOrigin.m[12+lane] = ((float)((((((m_projectileOrigin.m[axis*4+lane]))*((offsets[axis]))))+((m_projectileOrigin.m[12+lane])))));
#elif DEDICATED
    normalizeAxis(m_projectileOrigin.m[8],m_projectileOrigin.m[9],m_projectileOrigin.m[10]);
    normalizeAxis(m_projectileOrigin.m[4],m_projectileOrigin.m[5],m_projectileOrigin.m[6]);
    normalizeAxis(m_projectileOrigin.m[0],m_projectileOrigin.m[1],m_projectileOrigin.m[2]);
     
     
    const Vec3& offset=m_template->getProjectileStartPosition();
    const float offsets[3]={offset.x,offset.y,offset.z};
    for (int axis=2;axis>=0;--axis) {
        const __typeof__((offsets[axis])) scale = (offsets[axis]);
        const __typeof__(((scale)*((m_projectileOrigin.m[axis*4])))) x = ((scale)*((m_projectileOrigin.m[axis*4])));
        const float y=((float)(((scale)*((m_projectileOrigin.m[axis*4+1])))));
        const float z=((float)(((scale)*((m_projectileOrigin.m[axis*4+2])))));
        m_projectileOrigin.m[12]=((float)(((x)+((m_projectileOrigin.m[12])))));
        m_projectileOrigin.m[13]=((float)((((y))+((m_projectileOrigin.m[13])))));
        m_projectileOrigin.m[14]=((float)((((z))+((m_projectileOrigin.m[14])))));
    }
#else
    normalizeAxis(m_projectileOrigin.m[8], m_projectileOrigin.m[9],
                  m_projectileOrigin.m[10]);
    normalizeAxis(m_projectileOrigin.m[4], m_projectileOrigin.m[5],
                  m_projectileOrigin.m[6]);
    normalizeAxis(m_projectileOrigin.m[0], m_projectileOrigin.m[1],
                  m_projectileOrigin.m[2]);

    const Vec3& offset = m_template->getProjectileStartPosition();
    m_projectileOrigin.m[12] += m_projectileOrigin.m[8] * offset.z;
    m_projectileOrigin.m[13] += m_projectileOrigin.m[9] * offset.z;
    m_projectileOrigin.m[14] += m_projectileOrigin.m[10] * offset.z;

    m_projectileOrigin.m[12] += m_projectileOrigin.m[4] * offset.y;
    m_projectileOrigin.m[13] += m_projectileOrigin.m[5] * offset.y;
    m_projectileOrigin.m[14] += m_projectileOrigin.m[6] * offset.y;

    m_projectileOrigin.m[12] += m_projectileOrigin.m[0] * offset.x;
    m_projectileOrigin.m[13] += m_projectileOrigin.m[1] * offset.x;
    m_projectileOrigin.m[14] += m_projectileOrigin.m[2] * offset.x;
#endif

    return m_projectileOrigin;
}

 
 
int FireComp::getFireStartDelayInTicks()
/* RECON: different 33:48562 */ {
    int seed = firearm()->m_dword1C4;
    if (!seed)
        seed = WorldPref::getTickCount();
    m_random.m_seed = (static_cast<unsigned int>(seed) + 3323u) & 0x7FFFFFFFu;

    const RandomDistribution& distribution = m_template->getFireStartDelay();
#if !DEDICATED || defined(_MSC_VER)
     
     
    const double sign = distribution.relative && unitRandom(m_random) <= 0.5f ? -1.0 : 1.0;
#endif
    RandomSample sample = 0.0f;

    switch (distribution.distribution)
    {
    case CRD_NONE:
        sample = distribution.value;
        break;
    case CRD_UNIFORM:
#if DEDICATED
         
        sample = (((((((distribution.variation))-((distribution.value))))*((unitRandom(m_random)))))+((distribution.value)));
#else
        sample = distribution.value
            + (distribution.variation - distribution.value) * unitRandom(m_random);
#endif
        break;
    case CRD_EXPONENTIAL:
#if DEDICATED && defined(_MSC_VER)
         
        sample = -std::log(static_cast<double>(unitRandom(m_random))) * distribution.value;
#elif DEDICATED
         
        sample = (((((float)(log(static_cast<double>(unitRandom(m_random)))))))*((-distribution.value)));
#else
         
        sample = static_cast<float>(-static_cast<double>(distribution.value)
            * std::log(static_cast<double>(unitRandom(m_random))));
#endif
        break;
    case CRD_NORMAL:
        sample = normalSample(m_random, distribution.value, distribution.variation);
        break;
    default:
        sample = 0.0f;
        break;
    }

#if !DEDICATED || defined(_MSC_VER)
    sample *= sign;
#else
    if (distribution.relative)
    {
        const float rounded = ((float)(sample));  
        sample = unitRandom(m_random) <= 0.5f ? -rounded : rounded;
    }
#endif

#if DEDICATED
     
    const __typeof__((0.0f)) zero = (0.0f);
     
    const __typeof__(!((zero)>(sample)) ? sample : zero) nonNegative = !((zero)>(sample)) ? sample : zero;
    return static_cast<int>(((long long)(((nonNegative)*((30.0f))))));
#else
    float nonNegative = 0.0f;
    if (nonNegative <= sample)
        nonNegative = sample;
    return static_cast<int>(nonNegative * 30.0f);
#endif
}

 
 

 
 
 
 
IObject* FireComp::setupProjectile(const Mat4& transform, Vec3& velocity)
/* RECON: different 33:41348 */ {
    IPlayer* const player = firearm()->getPlayer();

    IObjectTemplate* const secondaryTemplate =
        firearm()->getSecondaryProjectileTemplate();
    if (secondaryTemplate)
    {
        static_cast<ZiplineTemplate*>(secondaryTemplate)->createZiplineObject(
            player, const_cast<Mat4&>(transform), firearm());
    }

    IObjectTemplate* const primaryTemplate = firearm()->getProjectileTemplate();
    if (primaryTemplate
        && primaryTemplate->getClassID() == CID_GrapplingHookRopeTemplate)
    {
         
         
        const unsigned int completionBits =
            static_cast<SingleFireComp*>(this)->m_fireCompleteAtTick;
        float completionValue;
        std::memcpy(&completionValue, &completionBits, sizeof(completionValue));

        GrapplingHookRope* const rope =
            static_cast<GrapplingHookRopeTemplate*>(primaryTemplate)
                ->createGrapplingHookObject(
                    player, const_cast<Mat4&>(transform), completionValue);
         
         
        return reinterpret_cast<IObject*>(rope);
    }

     
    IObject* const object = createProjectile(firearm()->getProjectileTemplate(), transform);
    if (!object)
        return object;

    IProjectileObject* const projectileFace = static_cast<IProjectileObject*>(
        object->queryInterface(IID_IProjectileObject));
    if (projectileFace)
    {
         
         
        GenericProjectile* const projectile =
            static_cast<GenericProjectile*>(projectileFace);

        m_firedProjectiles.push_back(object);
        IObject* const rootParent = getRootParent(firearm());

         
         
        const Vec3 position = object->getAbsolutePosition();
        const float aboveWater = position.y
            - static_cast<IHeightmapCluster*>(heightmapCluster)
                ->getWaterLevelInWorldCoords(position.x, position.z);
        if (aboveWater < 0.0f)
        {
             
             
            const Mat4 underwaterTransform = object->getAbsoluteTransformation();
            (void)underwaterTransform;

#if DEDICATED && !defined(_MSC_VER)
            
             
             
             
            __typeof__(projectile_frame::load(velocity)) lanes = projectile_frame::load(velocity);
            __typeof__(((((((lanes.x)*(lanes.x)))+(((lanes.y)*(lanes.y)))))+(((lanes.z)*(lanes.z))))) length = ((((((lanes.x)*(lanes.x)))+(((lanes.y)*(lanes.y)))))+(((lanes.z)*(lanes.z))));
            __typeof__(sqrtf(length)) root = sqrtf(length);
            if (((root)!=(root))) root=(::sqrtf(((float)(length))));
            const float speed=((float)(root));
            const float underwaterSpeed=((float)((((projectile->getWaterVelocityDecreaseMod()))*((speed)))));
             
             
             
             
            lanes=projectile_frame::load(velocity);
            length=((((((lanes.x)*(lanes.x)))+(((lanes.y)*(lanes.y)))))+(((lanes.z)*(lanes.z))));
            if (!(((FLT_EPSILON))>(fabsf(((length)-((1)))))))
            {
                if ((((FLT_EPSILON))>(fabsf(length))))
                {
                    lanes.x = 0.0f;
                    lanes.y = 0.0f;
                    lanes.z = 0.0f;
                }
                else
                {
                    root=sqrtf(length);
                    if (((root)!=(root))) root=(::sqrtf(((float)(length))));
                    const __typeof__((((1))/(root))) inverse = (((1))/(root));
                    lanes.x = lanes.x * inverse;
                    lanes.y = lanes.y * inverse;
                    lanes.z = lanes.z * inverse;
                }
            }
            projectile_frame::Registers scaled;
            scaled.x = lanes.x * underwaterSpeed;
            scaled.y = lanes.y * underwaterSpeed;
            scaled.z = lanes.z * underwaterSpeed;
            velocity = projectile_frame::stored(scaled);
#else
             
             
             
            const __typeof__(projectile_frame::load(velocity)) lanes = projectile_frame::load(velocity);
            const float length=projectile_frame::store(projectile_frame::add(
                projectile_frame::add(projectile_frame::mul(lanes.x,lanes.x),
                    projectile_frame::mul(lanes.y,lanes.y)),projectile_frame::mul(lanes.z,lanes.z)));
            const float modifier=projectile->getWaterVelocityDecreaseMod();
            const float underwaterSpeed=projectile_frame::store(projectile_frame::mul(
                projectile_frame::Real(modifier),projectile_frame::squareRoot(projectile_frame::Real(length))));
            projectile_frame::normalisePe(velocity);
            velocity.x *= underwaterSpeed;
            velocity.y *= underwaterSpeed;
            velocity.z *= underwaterSpeed;
#endif
            projectile->setUnderWater(-aboveWater);
        }

         
         
        IPlayerControlObject* const teamPco = findPlayerControlObject(firearm());
        projectile->setTeam(teamPco->getTeam());
        projectile->activate();
        setProjectileParameters(
            projectileFace, findPlayerControlObject(firearm()));

        IPhysicsNode* const projectileNode = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(object));
        if (projectileNode)
        {
            projectileNode->setIsAwake();
            projectileNode->setPositionalSpeed(velocity);
        }
        projectile->initOnLaunch();

        IPlayerControlObject* const rootPco = findPlayerControlObject(rootParent);
        if (rootPco)
        {
            std::map<int, IPlayerControlObject*>* const pcos = rootPco->getPcos();
            std::list<WeakPtr<IPlayer> > assistPlayers;

            bool firstSeat = true;
            for (std::map<int, IPlayerControlObject*>::iterator it = pcos->begin();
                 it != pcos->end(); ++it)
            {
                IPlayer* const occupant = it->second->getOccupingPlayer();
                if (firstSeat && !occupant)
                    assistPlayers.push_back(WeakPtr<IPlayer>());

                if (occupant && occupant != player)
                    assistPlayers.push_back(occupant->getWeakPtr());

                firstSeat = false;
            }
            projectile->setAssistPlayers(assistPlayers);
        }

        m_lastFiredProjectileId = static_cast<int>(object->getObjectId());

        if (projectile->hasTracer())
        {
            --m_postReloadState;
            if (m_postReloadState <= 0)
            {
                m_postReloadState = projectile->getTracerInterval();

                Mat4 tracerTransform = transform;
                IObject* const tracerObject =
                    createProjectile(firearm()->getProjectileTemplate(), tracerTransform);
                IProjectileObject* const tracerFace = static_cast<IProjectileObject*>(
                    tracerObject->queryInterface(IID_IProjectileObject));

                 
                 
                tracerObject->setAbsoluteTransformation(tracerTransform);
                GenericProjectile* const tracer =
                    static_cast<GenericProjectile*>(tracerFace);
                tracer->turnIntoTracer(false);
                tracer->activate();
                setProjectileParameters(
                    tracerFace, findPlayerControlObject(firearm()));
                projectile->setAssociatedTracer(tracerFace);

                IPhysicsNode* const tracerNode = static_cast<IPhysicsNode*>(
                    object_detail::LayoutAccess::physicsNode(tracerObject));
                if (tracerNode)
                {
                    tracerNode->setIsAwake();
                    tracerNode->setPositionalSpeed(velocity);
                }

                 
                if (projectileNode)
                {
                    if (projectile->getTracerInterval() <= 1)
                    {
                        projectileNode->setPositionalSpeed(velocity);
                    }
                    else
                    {
                        const Vec3 slowedVelocity(
                            velocity.x * 0.75f,
                            velocity.y * 0.75f,
                            velocity.z * 0.75f
                        );
                        projectileNode->setPositionalSpeed(slowedVelocity);
                    }
                }
                tracer->initOnLaunch();
            }
        }
    }

     
     
    if (!getUseLocalPrediction(firearm()->getProjectileTemplate())
        && m_template->getMaxProjectilesInWorld() > 0)
    {
        for (std::list<WeakPtr<IObject> >::iterator it = m_projectiles.begin();
             it != m_projectiles.end();)
        {
            if (!it->get())
                it = m_projectiles.erase(it);
            else
                ++it;
        }

        while (static_cast<int>(m_projectiles.size())
               >= m_template->getMaxProjectilesInWorld())
        {
            game->destroyObject(m_projectiles.front().get());
            m_projectiles.pop_front();
        }
    }

    IProjectileObjectTemplate* projectileTemplate = 0;
    IObjectTemplate* const lifetimeTemplate = firearm()->getProjectileTemplate();
    if (lifetimeTemplate)
    {
        projectileTemplate = static_cast<IProjectileObjectTemplate*>(
            lifetimeTemplate->queryInterface(IID_IProjectileObjectTemplate));
    }

    float timeToLive = 0.0f;
    if (projectileTemplate)
    {
         
        if (projectileTemplate->getTimeToLive().distribution == CRD_NONE)
        {
            timeToLive = projectileTemplate->getTimeToLive().value + 1.0f;
        }
        else if (projectileTemplate->getTimeToLive().distribution == CRD_UNIFORM)
        {
            timeToLive = projectileTemplate->getTimeToLive().variation + 1.0f;
        }
        else
        {
            Debug(DEBUGTYPE_6,
                  "Game/Objects/Weapons/FireComponents/FireComp.cpp", 457, "")
                << "Indefinitive timeToliveParam";
        }
    }
    else
    {
        timeToLive = 9999.0f;
    }

    if (m_template->getMaxProjectilesInWorld() > 0 || timeToLive > 10.0f)
        m_projectiles.push_back(object->getWeakPtr());

    return object;
}

}  
}  
}  
