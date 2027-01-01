/* RECON: partial 33:2397 */ #line 1 "Game/Objects/Weapons/FireComponents/ThrownFireComp.cpp"
 
#include <iostream>
#include "ThrownFireComp.h"
#include "../../TickConversion.h"
#include "../../Projectiles/ProjectileFrame.h"
#include "../../../../Platform/X87Compat.h"

#include <cfloat>
#include <cmath>
#include <sstream>
#include <string>
#include <cstring>

#include "../../ThrownFireCompTemplate.h"
#include "../GenericFireArm.h"
#include "../../ICameraObject.h"
#include "../../IObject.h"
#include "../../IPlayer.h"
#include "../../ObjectLayoutAccess.h"
#include "../../Projectiles/GrenadeTrace.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace world {

#if !DEDICATED
 
void ThrownFireCompTemplate::setProjectileStartRotation(Vec3 value)
/* RECON: unverified */ {
    std::memcpy(&m_projectileStartRotation, &value, sizeof(value));
}
#endif

 

 
 
ThrownFireComp::ThrownFireComp(ThrownFireCompTemplate* objectTemplate)
    : FireComp(objectTemplate)
    , m_refCount(1)
    , m_fireStrength(1.0f)
    , m_pullbackStartedAtTick(0)
    , m_launchDelayStartedAtTick(0)
     
     
    , m_requestingFire(false)
    , m_reloading(false)
    , m_fireCompleteAtTick(0)
    , m_pendingFireStop(false)
    , m_thrownTemplate(objectTemplate)
{
}

 
ThrownFireComp::~ThrownFireComp()
/* RECON: different 33:14806 33:34447 33:45091 */ {
}

bool ThrownFireComp::preUpdate()
/* RECON: different 33:31864 */ {
    if (m_requestingFire)
        return false;

    if (static_cast<int>(getFireState()) == 2)
    {
        const unsigned int pullbackComplete =
            static_cast<unsigned int>(m_thrownTemplate->getPullbackTimeInTicks())
            + m_pullbackStartedAtTick;
        if (pullbackComplete <= static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            if (setThrowState(static_cast<FireState>(3), false))
            {
                m_launchDelayStartedAtTick =
                    static_cast<unsigned int>(WorldPref::getTickCount());
                return true;
            }
        }
    }

     
    if (isRequestingFire())
        return false;
    if (static_cast<int>(getFireState()) != 3)
        return false;

    const unsigned int launchComplete =
        static_cast<unsigned int>(m_thrownTemplate->getFireLaunchDelayInTicks())
        + m_launchDelayStartedAtTick;
    if (launchComplete <= static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        if (setThrowState(static_cast<FireState>(4), false))
            return true;
    }
    return false;
}

void ThrownFireComp::updateComponent(float, unsigned int)
/* RECON: different 33:47801 */ {
    if (m_pendingFireStop)
    {
        if (firearm()->getPlayer())
        {
            if (!firearm()->getPlayer()->getSprintState()
                && !firearm()->getPlayer()->getSprintStateLastTick())
            {
                if (m_altFireButtonLastHeldAtTick
                    < static_cast<unsigned int>(WorldPref::getTickCount()))
                {
                    fireStop(true);
                }
                m_pendingFireStop = false;
            }
        }
    }

    if (m_requestingFire)
    {
        fireUpdateStrength();
        return;
    }

    if (static_cast<int>(getFireState()) > 3
        && m_fireCompleteAtTick <= static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        fireComplete(m_fireCompleteAtTick);
    }

    if (m_reloading)
    {
        const unsigned int showAt =
            m_thrownTemplate->getShowWeaponAfterReloadDelayInTicks()
            + m_reloadStartedAtTick;
        if (showAt < static_cast<unsigned int>(WorldPref::getTickCount()))
        {
            firearm()->updateFlags(2, 0);
            m_reloading = false;
        }
    }
}
static int stub_5(int*) /* RECON: stub 33:47801 */ { int a[40]; a[0] = 0; a[1] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; }
void ThrownFireComp::reload(ReloadState)
{
    m_reloading = true;
    m_reloadStartedAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
}

 
bool ThrownFireComp::requestFire(bool first, bool second)
{
    if (first || !setThrowState(static_cast<FireState>(2), true))
        return false;
    m_requestingFire = second;
    return true;
}

float ThrownFireComp::getAcceptDelay(bool) const
/* RECON: different 33:23767 */ {
    float delay = m_thrownTemplate->getFireLaunchDelay();
    const float soft = m_thrownTemplate->getFireLaunchDelaySoft();
    if (delay < soft)
        delay = soft;
    return delay + m_thrownTemplate->getShowWeaponAfterReloadDelay();
}

 
 
bool ThrownFireComp::launchesProjectiles(int) const
{
    return static_cast<int>(getFireState()) == 0;
}

 
void ThrownFireComp::outOfAmmo(bool)
{
}

int ThrownFireComp::fire(bool, int)
{
    int result = 0;
    m_firedProjectiles.clear();

    if (setThrowState(static_cast<FireState>(2), false))
    {
        if (m_thrownTemplate->getPullbackTimeInTicks() > 0)
        {
            m_pullbackStartedAtTick =
                static_cast<unsigned int>(WorldPref::getTickCount());
            return 1;
        }
        result = 1;
    }

     
     
    if (setThrowState(static_cast<FireState>(0), true))
    {
        launchProjectile();
        m_fireAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
        m_fireCompleteAtTick =
            m_fireAtTick + static_cast<unsigned int>(m_thrownTemplate->getTimePerRound());
    }
    return result;
}

void ThrownFireComp::fireUpdateStrength()
/* RECON: different 33:23059 */ {
    const unsigned int elapsed =
        static_cast<unsigned int>(WorldPref::getTickCount()) - m_pullbackStartedAtTick;
    float strength = static_cast<float>(static_cast<int>(elapsed))
        * m_thrownTemplate->getInverseStrengthPerTick();
    if (strength > 1.0f)
        strength = 1.0f;
    m_fireStrength = strength;

    GenericFireArm* const weapon = firearm();
    float heat = strength;
    if (heat > 0.99000001f)
        heat = 0.99000001f;
    weapon->setHeat(heat);
    weapon->m_showHudIcon = true;
}

bool ThrownFireComp::setThrowState(FireState state, bool simulate)
{
    bool valid = false;
    if (static_cast<int>(state) == static_cast<int>(getFireState()) + 1
        || (static_cast<int>(getFireState()) == 4 && static_cast<int>(state) == 0)
        || (static_cast<int>(getFireState()) == 0 && static_cast<int>(state) == 2))
    {
        valid = true;
        if (!simulate)
            setFireState(state);
    }
    return valid;
}

void ThrownFireComp::exit()
/* RECON: different 33:10478 */ {
    if (firearm()->getPlayer() && static_cast<int>(getFireState()) > 2)
        reset();
}

 
void ThrownFireComp::enable()
/* RECON: different 33:24668 */ {
    if (m_fireCompleteAtTick
        && m_fireCompleteAtTick <= static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        FireComp::fireComplete(m_fireCompleteAtTick);
    }
    reset();
}

void ThrownFireComp::disable()
/* RECON: different 33:10464 */ {
    reset();
}

void ThrownFireComp::fireStop(bool value)
{
    IPlayer* const player = firearm()->getPlayer();
    if (player && player->getSprintState())
    {
        m_pendingFireStop = true;
    }
    else
    {
        FireComp::fireStop(value);
        if (m_requestingFire && value)
            m_requestingFire = false;
    }
}

void ThrownFireComp::fireComplete(unsigned int tick)
/* RECON: different 33:32811 */ {
    FireComp::fireComplete(tick);
    reset();
}

void ThrownFireComp::reset()
/* RECON: different 33:43765 */ {
    GenericFireArm* const weapon = firearm();
    m_fireStrength = 1.0f;
    weapon->setHeat(0.0f);
    weapon->m_showHudIcon = false;
    m_fireCompleteAtTick = 0;
    m_pendingFireStop = false;
}

void ThrownFireComp::addRef()
{
    ++m_refCount;
}

int ThrownFireComp::getRef()
{
    return m_refCount;
}

int ThrownFireComp::release()
/* RECON: different 33:54975 */ {
    m_refCount = m_refCount - 1;
    const int remaining = m_refCount;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* ThrownFireComp::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ThrownFireComp*>(this);
    if (iid == IID_IObjectComponent)
        return const_cast<ThrownFireComp*>(this);
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponComp*>(const_cast<ThrownFireComp*>(this));
    if (iid == IID_IWeaponFireComp)
        return static_cast<IWeaponFireComp*>(const_cast<ThrownFireComp*>(this));
    return 0;
}

unsigned int ThrownFireComp::getInterfaceID() const
{
    return IID_IWeaponFireComp;
}

static inline bool nearlyEqual(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name and place are guessed
/* RECON: unverified */ {
    const float* const left = &a.x; // [CHOSEN, not recovered] pointer reads keep the store order
    const float* const right = &b.x; // [CHOSEN, not recovered] pointer reads keep the store order
    return std::fabs(left[0] - right[0]) <= FLT_EPSILON
        && std::fabs(left[1] - right[1]) <= FLT_EPSILON
        && std::fabs(left[2] - right[2]) <= FLT_EPSILON;
}

static inline bool differs(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] helper name and place are guessed
/* RECON: unverified */ {
    return !nearlyEqual(a, b); // [CHOSEN, not recovered] split into two helpers is guessed
}

bool ThrownFireCompTemplate::makeScript(io::IStream* stream) // [CHOSEN, not recovered] moved here only for register state
{
    std::ostringstream script;
    if (!FireCompTemplate::makeScript(stream))
        return false;

    if (m_fireLaunchDelaySoft != 0.0f)
        script << "ObjectTemplate.fire.fireLaunchDelaySoft "
               << m_fireLaunchDelaySoft << std::endl;
    if (m_showWeaponAfterReloadDelay != 0.0f)
        script << "ObjectTemplate.fire.showWeaponAfterReloadDelay "
               << m_showWeaponAfterReloadDelay << std::endl;
    if (m_timeToReachMaxStrengthSlow != 1.0f)
        script << "ObjectTemplate.fire.timeToReachMaxStrengthSlow "
               << m_timeToReachMaxStrengthSlow << std::endl;
    if (m_pullbackTime != 0.2f)
        script << "ObjectTemplate.fire.pullBackTime " << m_pullbackTime << std::endl;

    if (differs(m_projectileStartRotation, Vec3(0.0f, 0.0f, 0.0f))) // [CHOSEN, not recovered] calls a helper with guessed name
    {
        std::ostream& line = script << "ObjectTemplate.fire.projectileStartRotation "; // [CHOSEN, not recovered] name of the kept stream is guessed
        line << m_projectileStartRotation.x << '/';
        line << m_projectileStartRotation.y << '/';
        line << m_projectileStartRotation.z << std::endl;
    }

    if (m_randomRotationSpeed != 0.0f)
        script << "ObjectTemplate.fire.randomRotationSpeed "
               << m_randomRotationSpeed << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

 
 
bool ThrownFireComp::launchProjectile()
/* RECON: different 33:36702 */ {
    const bool result = FireComp::launchProjectile(-1);

    IObject* const projectile =
        m_firedProjectiles.empty() ? 0 : m_firedProjectiles.back();
    if (projectile)
    {
        IPhysicsNode* const projectileNode = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(projectile));

        const Mat4& projectileTransform = projectile->getAbsoluteTransformation();
        const float weaponVelocity = firearm()->getVelocity();
        Vec3 velocity(
            projectileTransform.m[8] * weaponVelocity,
            projectileTransform.m[9] * weaponVelocity,
            projectileTransform.m[10] * weaponVelocity
        );

        Vec3 inheritedVelocity(0.0f, 0.0f, 0.0f);
        IPhysicsNode* const rootNode = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(getRootParent(firearm())));
        if (rootNode)
            inheritedVelocity = rootNode->getPositionalSpeed();
        inheritedVelocity.y = 0.0f;

#if DEDICATED && !defined(_MSC_VER)
         
         
        Vec3 launchVelocity(
            ((float)((((((velocity.x))*((m_fireStrength))))+((inheritedVelocity.x))))),
            ((float)((((((velocity.y))*((m_fireStrength))))+((inheritedVelocity.y))))),
            ((float)((((((velocity.z))*((m_fireStrength))))+((inheritedVelocity.z)))))
        );
#else
        Vec3 launchVelocity(
            velocity.x * m_fireStrength + inheritedVelocity.x,
            velocity.y * m_fireStrength + inheritedVelocity.y,
            velocity.z * m_fireStrength + inheritedVelocity.z
        );
#endif
         
        projectileNode->setPositionalSpeed(launchVelocity);

        if (grenade_trace::armed() && grenade_trace::begin(projectile))
        {
            grenade_trace::log(projectile, "launch",
                "origin=%.9g/%.9g/%.9g origin_forward=%.9g/%.9g/%.9g "
                "position=%.9g/%.9g/%.9g forward=%.9g/%.9g/%.9g "
                "weapon_speed=%.9g strength=%.9g inherited=%.9g/%.9g/%.9g "
                "velocity=%.9g/%.9g/%.9g",
                m_thrownProjectileOrigin.m[12], m_thrownProjectileOrigin.m[13],
                m_thrownProjectileOrigin.m[14], m_thrownProjectileOrigin.m[8],
                m_thrownProjectileOrigin.m[9], m_thrownProjectileOrigin.m[10],
                projectileTransform.m[12], projectileTransform.m[13], projectileTransform.m[14],
                projectileTransform.m[8], projectileTransform.m[9], projectileTransform.m[10],
                weaponVelocity, m_fireStrength,
                inheritedVelocity.x, inheritedVelocity.y, inheritedVelocity.z,
                launchVelocity.x, launchVelocity.y, launchVelocity.z);
        }

        const Vec3& startRotation = m_thrownTemplate->getProjectileStartRotation();
#if DEDICATED && !defined(_MSC_VER)
         
         
        const __typeof__(projectile_frame::load(startRotation)) rotation = projectile_frame::load(startRotation);
        const __typeof__(((((((rotation.x)*(rotation.x)))+(((rotation.y)*(rotation.y)))))+(((rotation.z)*(rotation.z))))) rotationLength = ((((((rotation.x)*(rotation.x)))+(((rotation.y)*(rotation.y)))))+(((rotation.z)*(rotation.z))));
        if (((rotationLength)!=(rotationLength)) || rotationLength!=(0))
#else
        if (startRotation.x * startRotation.x
                + startRotation.y * startRotation.y
                + startRotation.z * startRotation.z
            != 0.0f)
#endif
        {
            const Mat4 original = projectile->getAbsoluteTransformation();
            Mat4 rotation = Mat4::getIdentity();
            setRotationZXY(rotation,
                           -startRotation.z,
                           -startRotation.y,
                           -startRotation.x);

            Mat4 composed = Mat4::getIdentity();
            composed.mult(rotation, original);
            const Vec3& position = projectile->getAbsolutePosition();
            composed.m[12] = position.x;
            composed.m[13] = position.y;
            composed.m[14] = position.z;
            projectile->setAbsoluteTransformation(composed);
        }

        const float randomRotationSpeed = m_thrownTemplate->getRandomRotationSpeed();
        if (randomRotationSpeed > 0.0f)
        {
            Random random;
             
             
             
            random.m_seed = projectile->getObjectId() & 0x7fffffffu;

            const unsigned int firstRaw = random.getRaw();
#if DEDICATED && !defined(_MSC_VER)
             
             
             
            const __typeof__((((static_cast<float>(
                static_cast<int>(((firstRaw>>7)|1u)+1u))))*((0.000000059604645f)))) firstSample = (((static_cast<float>(
                static_cast<int>(((firstRaw>>7)|1u)+1u))))*((0.000000059604645f)));
            const float first=static_cast<float>(::ceil(((double)(((((firstSample)*((((randomRotationSpeed))-((0))))))+((0)))))));
#else
            const float firstSample =
                static_cast<float>(((firstRaw >> 7) | 1u) + 1u) * 0.000000059604645f;
            const float first = std::ceil(randomRotationSpeed * firstSample);
#endif

            const unsigned int secondRaw = random.getRaw();
#if DEDICATED && !defined(_MSC_VER)
             
            const __typeof__((((static_cast<float>(
                static_cast<int>(((secondRaw>>7)|1u)+1u))))*((0.000000059604645f)))) secondSample = (((static_cast<float>(
                static_cast<int>(((secondRaw>>7)|1u)+1u))))*((0.000000059604645f)));
            const float second=static_cast<float>(::ceil(((double)(((((secondSample)*((((m_thrownTemplate->getRandomRotationSpeed()))-((0))))))+((0)))))));
             
             
            Vec3 rotationalSpeed(((float)((((0))*((m_fireStrength))))),
                ((float)(((-(first))*((m_fireStrength))))),
                ((float)((((second))*((m_fireStrength))))));
#else
            const float secondSample =
                static_cast<float>(((secondRaw >> 7) | 1u) + 1u) * 0.000000059604645f;
            const float second = std::ceil(randomRotationSpeed * secondSample);

            Vec3 rotationalSpeed(
                0.0f,
                -first * m_fireStrength,
                second * m_fireStrength
            );
#endif
            projectileNode->setRotationalSpeed(rotationalSpeed);
        }
    }

    firearm()->updateFlags(0, 2);
    return result;
}

struct TransformRow
{
    float x, y, z, w;

    TransformRow& operator=(const TransformRow& other)
    /* RECON: unverified */ {
        const float newX = other.x;
        const float newY = other.y;
        const float newZ = other.z;
        const float newW = other.w;
        x = newX;
        y = newY;
        z = newZ;
        w = newW;
        return *this;
    }
};

static inline void copyTransform(Mat4& destination, const Mat4& source)
/* RECON: unverified */ {
    TransformRow* const to = reinterpret_cast<TransformRow*>(destination.m);
    const TransformRow* const from = reinterpret_cast<const TransformRow*>(source.m);
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

static inline Vec3& matrixRow(Mat4& matrix, int row)
/* RECON: unverified */ {
    return *reinterpret_cast<Vec3*>(&matrix.m[row * 4]);
}

static inline Vec3 scaledAxis(const Vec3& axis, const float& scale)
/* RECON: unverified */ {
    return Vec3(axis.x * scale, axis.y * scale, axis.z * scale);
}

static inline void addOffset(Vec3& position, const Vec3& offset)
/* RECON: unverified */ {
    position.x += offset.x;
    position.y += offset.y;
    position.z += offset.z;
}

static inline IObject* cameraObject(IPlayerControlObject* playerControlObject)
/* RECON: unverified */ {
    ICameraObject* const camera = playerControlObject->getActiveCamera();
    if (camera)
        return static_cast<IObject*>(camera->queryInterface(IID_IObject));
    return 0;
}

static inline IPlayerControlObject* findPlayerControlObject(IObject* object)
/* RECON: unverified */ {
    for (; object; object = object->getParent())
    {
        IPlayerControlObject* const playerControlObject = static_cast<IPlayerControlObject*>(
            object->queryInterface(IID_IPlayerControlObject));
        if (playerControlObject)
            return playerControlObject;
    }
    return 0;
}

const Mat4& ThrownFireComp::getProjectileOrigin() const
/* RECON: different 33:10950 */ {
    IPlayerControlObject* const playerControlObject = findPlayerControlObject(firearm());

    copyTransform(m_thrownProjectileOrigin,
                  playerControlObject
                      ? cameraObject(playerControlObject)->getAbsoluteTransformation()
                      : firearm()->getAbsoluteTransformation());

    Vec3& translation = matrixRow(m_thrownProjectileOrigin, 3);
    addOffset(translation,
              scaledAxis(matrixRow(m_thrownProjectileOrigin, 2),
                         m_thrownTemplate->getProjectileStartPosition().z));
    addOffset(translation,
              scaledAxis(matrixRow(m_thrownProjectileOrigin, 1),
                         m_thrownTemplate->getProjectileStartPosition().y));
    addOffset(translation,
              scaledAxis(matrixRow(m_thrownProjectileOrigin, 0),
                         m_thrownTemplate->getProjectileStartPosition().x));
    return m_thrownProjectileOrigin;
}

 
 
bool ThrownFireComp::busy()
{
    return static_cast<int>(getFireState()) != 0;
}

 

ThrownFireCompTemplate::ThrownFireCompTemplate()
    : FireCompTemplate()
    , m_refCount(1)
    , m_timeToReachMaxStrengthSlow(1.0f)
    , m_inverseStrengthPerTick(1.0f / 30.0f)
    , m_pullbackTime(0.2f)
    , m_pullbackTimeTimes30(6)
    , m_randomRotationSpeed(0.0f)
    , m_projectileStartRotation()
/* RECON: different 33:33729 33:56888 */ {
     
    setFireLaunchDelaySoft(0.0f);
    setShowWeaponAfterReloadDelay(0.0f);
}

 
void ThrownFireCompTemplate::setFireLaunchDelaySoft(float value)
{
     
    m_fireLaunchDelaySoft = value;
    m_fireLaunchDelaySoftTimes30 = tick_conversion::stored(value);
}

void ThrownFireCompTemplate::setShowWeaponAfterReloadDelay(float value)
{
     
    m_showWeaponAfterReloadDelay = value;
    m_showWeaponAfterReloadDelayTimes30 = tick_conversion::stored(value);
}

IObjectComponent* ThrownFireCompTemplate::createComponent()
{
    return new ThrownFireComp(this);
}

void ThrownFireCompTemplate::setPullbackTime(float value)
{
     
    m_pullbackTime = value;
    m_pullbackTimeTimes30 = tick_conversion::stored(value);
}

void ThrownFireCompTemplate::addRef()
{
    ++m_refCount;
}

int ThrownFireCompTemplate::getRef()
{
    return m_refCount;
}

ThrownFireCompTemplate::~ThrownFireCompTemplate()
/* RECON: different 33:19446 33:44530 */ {
}

int ThrownFireCompTemplate::release()
/* RECON: different 33:12796 */ {
    m_refCount = m_refCount - 1;
    const int remaining = m_refCount;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

 
void* ThrownFireCompTemplate::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ThrownFireCompTemplate*>(this);
    if (iid == IID_IObjectTemplateComponent)
        return const_cast<ThrownFireCompTemplate*>(this);
    if (iid == IID_IWeaponCompTemplate)
        return const_cast<ThrownFireCompTemplate*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(
            const_cast<ThrownFireCompTemplate*>(this));
    return 0;
}

 
void* ThrownFireCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_ThrownFireCompTemplate)
        return this;
    return classId == CID_FireCompTemplate ? this : 0;
}

unsigned int ThrownFireCompTemplate::getClassID() const
{
    return CID_ThrownFireCompTemplate;
}

void ThrownFireCompTemplate::setTimeToReachMaxStrengthSlow(float value)
{
    m_timeToReachMaxStrengthSlow = value;
     
     
#if DEDICATED && !defined(_MSC_VER)
     
    m_inverseStrengthPerTick = ((float)((((1))/((((value))*((30)))))));
#else
    m_inverseStrengthPerTick = 1.0f / (value * 30.0f);
#endif
}

 
 
}  
}  
}  
