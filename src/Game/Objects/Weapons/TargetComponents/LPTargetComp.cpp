/* RECON: partial 33:2409 */ #line 1 "Game/Objects/Weapons/TargetComponents/LPTargetComp.cpp"
 
 
 
 

#include "LPTargetComp.h"
#include "../../TickConversion.h"
#include "../../Projectiles/ProjectileFrame.h"

#include <cfloat>
#include <cmath>
#include <sstream>

#include "../GenericFireArm.h"
#include "../../Game/TargetObject.h"
#include "../../TargetObjectTemplate.h"
#include "../../ICameraObject.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../Projectiles/GenericProjectile.h"
#include "../../Projectiles/TVMissileTrace.h"
#include "../../../GameEvents/TargetDirectionEvent.h"
#include "../../../IGame.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Physics/HeightmapCluster.h"
#include "../../../../Scene/Object/ObjectManager.h"
#include "../../../../Scene/Object/ObjectPredicator.h"
#include "../../../../Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h"
#include "../../../../Scene/Object/ObjectTypes/Game/IPlayerControlObject.h"

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;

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

float length(const Vec3& value)
/* RECON: unverified */ {
    return static_cast<float>(std::sqrt(
        value.x * value.x + value.y * value.y + value.z * value.z));
}

Vec3 subtract(const Vec3& lhs, const Vec3& rhs)
/* RECON: unverified */ {
    Vec3 value( lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z );
    return value;
}

Vec3 addScaled(const Vec3& start, const Vec3& direction, float scale)
/* RECON: unverified */ {
    Vec3 value(
        start.x + direction.x * scale,
        start.y + direction.y * scale,
        start.z + direction.z * scale
    );
    return value;
}

Vec3 endpoint(const Vec3& start, const Vec3& direction)
/* RECON: unverified */ {
    Vec3 value(
        (float)(direction.x * 100 + start.x),
        (float)(direction.y * 100 + start.y),
        (float)(direction.z * 100 + start.z)
    );
    return value;
}

void normalise(Vec3& value)
/* RECON: unverified */ {
    const float lengthSq = value.x * value.x + value.y * value.y + value.z * value.z;
    if (std::fabs(lengthSq - 1.0f) < FLT_EPSILON)
        return;
    if (std::fabs(lengthSq) < FLT_EPSILON)
    {
        value.x = value.y = value.z = 0.0f;
        return;
    }
    const float inverseLength = 1.0f / static_cast<float>(std::sqrt(lengthSq));
    value.x *= inverseLength;
    value.y *= inverseLength;
    value.z *= inverseLength;
}

void normalise(Vec3& value, float lengthSq)
/* RECON: unverified */ {
    if (std::fabs(lengthSq - 1.0f) < FLT_EPSILON)
        return;
    if (std::fabs(lengthSq) < FLT_EPSILON)
    {
        value.x = value.y = value.z = 0.0f;
        return;
    }
    const float inverseLength = 1.0f / static_cast<float>(std::sqrt(lengthSq));
    value.x *= inverseLength;
    value.y *= inverseLength;
    value.z *= inverseLength;
}

bool terrainIntersection(const Vec3& start, const Vec3& end, Vec3& hitPoint)
/* RECON: unverified */ {
    float fraction = 0.0f;
    Vec3 normal( 0.0f, 0.0f, 0.0f );
    unsigned char material = 0;
    return static_cast<IHeightmapCluster*>(heightmapCluster)->intersectRayInWorldCoords(
        start, end, hitPoint, fraction, normal, material, true);
}

}  

LPTargetComp::LPTargetComp(LPTargetCompTemplate* objectTemplate)
    : TargetComp(objectTemplate)
    , m_leafRefCount(1)
    , m_lastUpdateTick(0)
    , m_currentProjectile()
    , m_ownedTarget(0)
    , m_lpTemplate(objectTemplate)
{
}

 
LPTargetComp::~LPTargetComp()
{
}

void LPTargetComp::addRef() { ++m_leafRefCount; }
int LPTargetComp::getRef() { return m_leafRefCount; }

int LPTargetComp::release()
{
    int remaining = m_leafRefCount; --remaining; m_leafRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* LPTargetComp::queryInterface(unsigned int iid) const
/* RECON: different 33:52852 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return const_cast<LPTargetComp*>(this);
    if (iid == IID_IWeaponComp)
        return static_cast<IWeaponTargetComp*>(const_cast<LPTargetComp*>(this));
    return iid == IID_IWeaponTargetComp
        ? static_cast<IWeaponTargetComp*>(const_cast<LPTargetComp*>(this)) : 0;
}

unsigned int LPTargetComp::getInterfaceID() const { return IID_IWeaponTargetComp; }
bool LPTargetComp::busy() { return false; }

void LPTargetComp::projectileWasReset(IObject* projectile)
/* RECON: different 33:44197 */ {
    if (m_currentProjectile.get() == projectile)
        setTargetObject(getTargetObject(), false, 0);

    if (m_currentProjectile.get())
    {
        m_currentProjectile = WeakPtr<IObject>();
        m_reloadLatch = true;

        if (m_onLockWeapon)
        {
            IPlayer* const player = firearm()->getPlayer();
            IObject* const vehicle = player ? player->getVehicle() : 0;
            if (vehicle && vehicle->getTemplate()->getClassID() == CID_PlayerControlObjectTemplate)
            {
                IPlayerControlObject* const pco = findPco(vehicle);
                IObject* const alternate = static_cast<IObject*>(
                    m_onLockWeapon->queryInterface(IID_IObject));
                pco->toggleOnWeaponLock(alternate);
            }
        }
    }
}

void LPTargetComp::initComponent(WeaponInitEvent& event) // [CHOSEN, not recovered] retained event name, placement after projectileWasReset
/* RECON: different 33:47296 */ {
    if (gameLogic->isServer()) // [CHOSEN, not recovered] retained positive server guard
    {
        IObjectTemplate* const targetTemplate = m_lpTemplate->getTargetObjectTemplate(); // [CHOSEN, not recovered] retained local name and qualification
        if (!targetTemplate) // [CHOSEN, not recovered] handle missing template before creation
        {
            Debug(DebugTypeError, "Game/Objects/Weapons/TargetComponents/LPTargetComp.cpp", 94) // [CHOSEN, not recovered] enum spelling and default function argument
                << "TBM: unable to create TargetObject"; // [CHOSEN, not recovered] stream through Debug insertion operator
        }
        else
        {
            TargetObject* target; // [CHOSEN, not recovered] named local for shared result
            if (static_cast<const TargetObjectTemplate*>(targetTemplate)->targetType == 3) // [CHOSEN, not recovered] retained cast at type comparison
            {
                target = static_cast<TargetObject*>(targetTemplate->createObject()); // [CHOSEN, not recovered] cast result to concrete target
                if (target) // [CHOSEN, not recovered] test local before initialization
                    target->init(); // [CHOSEN, not recovered] call through concrete target pointer
            }
            else
            {
                target = static_cast<TargetObject*>(game->createObjectOnAllClients( // [CHOSEN, not recovered] cast result to concrete target
                    targetTemplate, Vec3(), Vec3(), true, 0, 0)); // [CHOSEN, not recovered] default constructors for two zero vectors
                if (target && m_lpTemplate->getTargetSystem() == TSLaserGuided) // [CHOSEN, not recovered] combined tests with existing enum name
                    target->setTargetActive(false, true); // [CHOSEN, not recovered] use local for activation call
            }

            if (!target) // [CHOSEN, not recovered] shared failure test before assignment
            {
                Debug(DebugTypeError, "Game/Objects/Weapons/TargetComponents/LPTargetComp.cpp", 86) // [CHOSEN, not recovered] enum spelling and default function argument
                    << "TBM: unable to create TargetObject"; // [CHOSEN, not recovered] stream through Debug insertion operator
            }
            m_ownedTarget = target; // [CHOSEN, not recovered] assign from shared local
        }
    }
    TargetComp::initComponent(event);
}

void LPTargetComp::destroy()
{
    if (!m_ownedTarget)
        return;
    game->destroyObject(m_ownedTarget);
    setTargetObject(0, false, 0);
}

void LPTargetComp::enableTargetObject()
/* RECON: different 33:13204 */ {
    TargetObject* const target = static_cast<TargetObject*>(getTargetObject());
    if (target)
    {
        target->setTargetActive(true, true);
        target->setTargetPlayerId(firearm()->getPlayer()->getId());
    }
}

void LPTargetComp::disableTargetObject()
{
    TargetObject* const target = static_cast<TargetObject*>(m_targetObject.get());
    if (target && target->getTargetActive())
        target->setTargetActive(false, true);
}

void LPTargetComp::fireStop(bool)
/* RECON: different 33:13341 */ {
    const int targetSystem = m_lpTemplate->getTargetSystem();
    if (targetSystem != TSWireGuided && targetSystem != TSTVGuided && m_targetObject.get())
    {
        objectManager->postMessage(
            m_targetObject.get(), static_cast<TemplateMessage>(30),
            static_cast<const TargetObjectTemplate*>(m_targetObject.get()->getTemplate())->timeToLive);
    }
}

void LPTargetComp::enable()
{
    if (m_ownedTarget)
        m_targetObject = m_ownedTarget->getWeakPtr();
    else
        m_targetObject = WeakPtr<IObject>();
    TargetComp::enable();
}

void LPTargetComp::disable()
/* RECON: different 33:27333 */ {
    GenericProjectile* const projectile = projectileFromObject(m_currentProjectile.get());
    if (projectile && projectile->isInProjectileCamera())
        projectile->disableProjectileCamera();
    m_currentProjectile = WeakPtr<IObject>();
    TargetComp::disable();
}

void LPTargetComp::reload(ReloadState state)
/* RECON: different 33:41301 */ {
    setTargetObject(getTargetObject(), false, 0);
    if (m_lpTemplate->getDisableGuidanceOnReload())
        m_currentProjectile = WeakPtr<IObject>();
    TargetComp::reload(state);
}

void LPTargetComp::updateComponent(float dt, unsigned int tick)
/* RECON: different 33:20243 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
#endif
    if (getTargetSystem() == TSWireGuided
        && static_cast<unsigned int>(m_lpTemplate->getUpdateIntervalTicks())
             + static_cast<unsigned int>(WorldPref::getTickCount()) > m_lastUpdateTick)
    {
        Vec3 start( 0.0f, 0.0f, 0.0f );
        Vec3 end( 0.0f, 0.0f, 0.0f );
        IPlayer* const player = firearm()->getPlayer();
        if (player)
        {
            ICameraObject* const camera = player->getCamera();
            IObject* const cameraObject = camera
                ? static_cast<IObject*>(camera->queryInterface(IID_IObject)) : 0;
            const Mat4& transform = cameraObject->getAbsoluteTransformation();
            const Vec3 direction( transform.m[8], transform.m[9], transform.m[10] );
            start = cameraObject->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
             
             
            end = endpoint(cameraObject->getAbsolutePosition(), direction);
#else
             
             
            const Vec3 scaled(direction.x * 100.0f, direction.y * 100.0f, direction.z * 100.0f);
            const Vec3& at = cameraObject->getAbsolutePosition();
            end=Vec3(at.x + scaled.x, at.y + scaled.y, at.z + scaled.z);
#endif
        }
        else
        {
            const Mat4& transform = firearm()->getAbsoluteTransformation();
            const Vec3 direction( transform.m[8], transform.m[9], transform.m[10] );
            start = firearm()->getAbsolutePosition();
#if DEDICATED && !defined(_MSC_VER)
             
            end = endpoint(firearm()->getAbsolutePosition(), direction);
#else
             
            const Vec3 scaled(direction.x * 100.0f, direction.y * 100.0f, direction.z * 100.0f);
            const Vec3& at = firearm()->getAbsolutePosition();
            end=Vec3(at.x + scaled.x, at.y + scaled.y, at.z + scaled.z);
#endif
        }
        updateTargetObject(start, end);
    }
    TargetComp::updateComponent(dt, tick);
}

void LPTargetComp::postFire(WeaponFireEvent& event)
/* RECON: different 33:46117 */ {
    TargetComp::postFire(event);
    setCurrentProjectile(event.projectile);
    GenericProjectile* const projectile = projectileFromObject(event.projectile);
    if (projectile)
        projectile->setTargetObject(getTargetObject());
    updateTargetObject(event.start, event.end);
}

void LPTargetComp::setCurrentProjectile(IObject* projectile)
{
    if (projectile)
        m_currentProjectile = projectile->getWeakPtr();
    else
        m_currentProjectile = WeakPtr<IObject>();
}

IObject* LPTargetComp::getProjectile() const
/* RECON: different 33:25354 */ {
    return m_currentProjectile.get();
}

bool LPTargetComp::requestFire(bool released, bool alternate)
/* RECON: different 33:53567 */ {
    if (alternate)
    {
        if (game->queryInterface(IID_IGameServer))
            setTargetObject(getTargetObject(), false, 0);
        return true;
    }

    return (!m_lpTemplate->getDisableFireWhenActiveMissile() || !m_currentProjectile.get())
        && TargetComp::requestFire(released, alternate);
}

void LPTargetComp::setTargetObject(IObject* target, bool locked, IObject* vehicle)
/* RECON: different 33:23209 */ {
    (void)getTargetObject();
    TargetComp::setTargetObject(target, locked, vehicle);
    if (locked)
        enableTargetObject();
    else
        disableTargetObject();
}

bool LPTargetCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!TargetCompTemplate::makeScript(stream))
        return false;

    if (m_updateInterval != 0.0f)
        script << "ObjectTemplate.target.updateInterval " << m_updateInterval << std::endl;
    if (!m_targetObjectTemplateName.empty())
        script << "ObjectTemplate.target.targetObjectTemplate "
               << m_targetObjectTemplateName << std::endl;
    if (!m_disableFireWhenActiveMissile)
        script << "ObjectTemplate.target.disableFireWhenActiveMissile "
               << m_disableFireWhenActiveMissile << std::endl;
    if (!m_disableGuidanceOnReload)
        script << "ObjectTemplate.target.disableGuidanceOnReload "
               << m_disableGuidanceOnReload << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void LPTargetComp::setTargetDirection(Vec3 start, Vec3 end)
/* RECON: different 33:60010 */ {
    if (tv_missile_trace::armed() && getTargetSystem() == TSTVGuided && gameLogic->isServer())
        tv_missile_trace::log(m_currentProjectile.get(), "steer_dispatch",
            "start=%.9g,%.9g,%.9g end=%.9g,%.9g,%.9g",
            start.x, start.y, start.z, end.x, end.y, end.z);
    if (getTargetSystem() == TSTVGuided && !gameLogic->isServer())
    {
        IObjectTemplate* const projectileTemplate = firearm()->getProjectileTemplate();
        if (!projectileTemplate->getName().empty())
            game->sendGameEvent(static_cast<unsigned int>(-1),
                                new TargetDirectionEvent(firearm(), start, end));
    }
    updateTargetObject(start, end);
}

bool LPTargetComp::getLaunched()
{
    return m_currentProjectile.get() != 0;
}

io::PlayerInputMap LPTargetComp::getTargetInput() const
{
    return io::PINone;
}

void LPTargetComp::updateTargetObject(Vec3 start, Vec3 end)
/* RECON: different 33:16629 */ {
#if DEDICATED && !defined(_MSC_VER)
     
     
    m_lastUpdateTick = static_cast<unsigned int>(WorldPref::getTickCount());
    const float dx = start.x - end.x;
    if (std::fabs(dx) <= FLT_EPSILON &&
        std::fabs(start.y - end.y) <= FLT_EPSILON &&
        std::fabs(start.z - end.z) <= FLT_EPSILON)
        return;

    bool lockCandidate = false;
    Vec3 hitPoint(0,0,0), hitNormal(0,0,0);
    float fraction = 0;
    unsigned char material = 0;
    IObject* hitObject = 0;
    int hitPart = 0;

    if (m_lpTemplate->getTargetSystem() != TSWireGuided) {
        lockCandidate = true;
    } else if (m_currentProjectile.get()) {
        const Vec3 position = m_currentProjectile.get()->getAbsolutePosition();
        IObject* const root = getRootParent(firearm());
        const Vec3 delta(position.x - start.x, position.y - start.y, position.z - start.z);
        const float distance = static_cast<float>(std::sqrt(
            delta.y * delta.y + delta.x * delta.x + delta.z * delta.z));
        if (distance > m_lpTemplate->getMaxDistance()) { setTargetObject(getTargetObject(),false,0); return; }
        bool obstructed = static_cast<IHeightmapCluster*>(heightmapCluster)->intersectRayInWorldCoords(
            start,position,hitPoint,fraction,hitNormal,material,true);
        if (!obstructed) {
            const float rootRadius = root->getPhysicBoundingRadius();
            const float radiusSum = m_currentProjectile.get()->getPhysicBoundingRadius() + rootRadius;
            if (distance > radiusSum) {
                const float rootScale = root->getPhysicBoundingRadius() / distance;
                const Vec3 lineStart(delta.x * rootScale + start.x,
                                     delta.y * rootScale + start.y,
                                     delta.z * rootScale + start.z);
                const float projectileScale =
                    m_currentProjectile.get()->getPhysicBoundingRadius() / distance;
                const Vec3 lineDirection(position.x - delta.x * projectileScale - lineStart.x,
                                         position.y - delta.y * projectileScale - lineStart.y,
                                         position.z - delta.z * projectileScale - lineStart.z);
                ProjectileVsTargetPredicator predicator(0x100,0,getRootParent(firearm()),m_currentProjectile.get());
                obstructed = objectManager->intersectLine(hitObject,hitPoint,hitNormal,hitPart,
                    lineStart,lineDirection,&predicator,true,false,false,true,0);
                if (hitObject == m_currentProjectile.get()) obstructed = false;
            }
        }
        if (obstructed) { setTargetObject(getTargetObject(),false,0); return; }
        lockCandidate = true;
    }
    if (!m_targetObject.get()) { setTargetObject(0,false,0); return; }

     
     
    Vec3 direction(end.x - start.x, end.y - start.y, end.z - start.z);
    normalise(direction, direction.z * direction.z + direction.y * direction.y
                         + direction.x * direction.x);
    const float maximum = m_lpTemplate->getMaxDistance();
    const Vec3 maximumEnd(direction.x * maximum + start.x,
                          direction.y * maximum + start.y,
                          direction.z * maximum + start.z);
    const bool hitTerrain = static_cast<IHeightmapCluster*>(heightmapCluster)->intersectRayInWorldCoords(
        start,maximumEnd,hitPoint,fraction,hitNormal,material,true);
    const Vec3 rayEnd = hitTerrain ? hitPoint : maximumEnd;
    const Vec3 rayDirection(rayEnd.x - start.x, rayEnd.y - start.y, rayEnd.z - start.z);
    ProjectileVsTargetPredicator predicator(0x100,0,getRootParent(firearm()),m_currentProjectile.get());
    bool hit = objectManager->intersectLine(hitObject,hitPoint,hitNormal,hitPart,
        start,rayDirection,&predicator,true,false,false,true,0);
    if (hit) {
        IPlayerControlObject* const hitPco = findPco(getRootParent(hitObject));
        IPlayerControlObject* const weaponPco = findPco(firearm());
        if (weaponPco && hitPco) {
            const int weaponTeam = weaponPco->getTeam();
            if (weaponTeam == hitPco->getTeam()) hit = false;
        }
    }
    Vec3 chosen(0,0,0);
    if (hit) {
        chosen = hitPoint;
        IObject* const root = getRootParent(hitObject);
        setTargetObject(getTargetObject(),lockCandidate,root);
    } else if (hitTerrain) {
        chosen = hitPoint;
        setTargetObject(getTargetObject(),lockCandidate,0);
    } else if (!m_lpTemplate->getSetTargetAtMaxDistance()) {
        setTargetObject(getTargetObject(),false,0);
    } else {
        float targetDistance = 1000.0f;
        if (m_currentProjectile.get()) {
            IProjectileObject* const projectile = static_cast<IProjectileObject*>(
                m_currentProjectile.get()->queryInterface(IID_IProjectileObject));
            if (projectile) targetDistance = projectile->getMaxTargetDistance();
        }
         
         
        direction = Vec3(end.x - start.x, end.y - start.y, end.z - start.z);
        normalise(direction, direction.y * direction.y + direction.x * direction.x
                             + direction.z * direction.z);
        const float scale = targetDistance - getRootParent(firearm())->getPhysicBoundingRadius();
        chosen = Vec3(direction.x * scale + start.x,
                      direction.y * scale + start.y,
                      direction.z * scale + start.z);
        setTargetObject(getTargetObject(),lockCandidate,0);
    }
    if (m_targetObject.get()) m_targetObject.get()->setAbsolutePosition(chosen);
#else
     
     
     
    m_lastUpdateTick = static_cast<unsigned int>(WorldPref::getTickCount());
    if (std::fabs(start.x - end.x) <= FLT_EPSILON
        && std::fabs(start.y - end.y) <= FLT_EPSILON
        && std::fabs(start.z - end.z) <= FLT_EPSILON)
    {
        return;
    }

    GenericProjectile* projectile = projectileFromObject(m_currentProjectile.get());
    bool lockCandidate = false;
    IObject* const weaponRoot = getRootParent(firearm());

    if (getTargetSystem() != TSWireGuided)
    {
        lockCandidate = true;
    }
    else if (projectile)
    {
        const Vec3 projectilePosition = projectile->getAbsolutePosition();
        const Vec3 rootDelta = subtract(projectilePosition, start);
        Vec3 terrainHit( 0.0f, 0.0f, 0.0f );
        if (length(rootDelta) > getMaxTargetDistance()
            || terrainIntersection(start, projectilePosition, terrainHit))
        {
            setTargetObject(getTargetObject(), false, 0);
            return;
        }

        const float rootRadius = weaponRoot->getPhysicBoundingRadius();
        const float projectileRadius = projectile->getPhysicBoundingRadius();
        const float rootToProjectile = length(rootDelta);
        if (rootToProjectile > rootRadius + projectileRadius)
        {
            Vec3 along = rootDelta;
            normalise(along);
            const Vec3 lineStart = addScaled(start, along, rootRadius);
            const Vec3 lineEnd = addScaled(projectilePosition, along, -projectileRadius);
            const Vec3 lineDirection = subtract(lineEnd, lineStart);
            IObject* hitObject = 0;
            Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
            Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
            int hitPart = 0;
            ProjectileVsTargetPredicator predicator(0x100, 0, weaponRoot, projectile);
            objectManager->intersectLine(hitObject, hitPoint, hitNormal, hitPart,
                                         lineStart, lineDirection, &predicator,
                                         true, false, false, true, 0);
            if (hitObject == projectile)
                hitObject = 0;
            if (hitObject)
            {
                setTargetObject(getTargetObject(), false, 0);
                return;
            }
        }
        lockCandidate = true;
    }

    IObject* const target = getTargetObject();
    if (!target)
    {
        setTargetObject(0, false, 0);
        return;
    }

    Vec3 direction = subtract(end, start);
    normalise(direction);
    const Vec3 maximumEnd = addScaled(start, direction, getMaxTargetDistance());

    Vec3 terrainHit( 0.0f, 0.0f, 0.0f );
    const bool hitTerrain = terrainIntersection(start, maximumEnd, terrainHit);
    const Vec3 rayEnd = hitTerrain ? terrainHit : maximumEnd;
    const Vec3 rayDirection = subtract(rayEnd, start);

    IObject* hitObject = 0;
    Vec3 objectHit( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
    int hitPart = 0;
    ProjectileVsTargetPredicator predicator(0x100, 0, weaponRoot, projectile);
    objectManager->intersectLine(hitObject, objectHit, hitNormal, hitPart,
                                 start, rayDirection, &predicator,
                                 true, false, false, true, 0);

    if (hitObject)
    {
        IObject* const hitRoot = getRootParent(hitObject);
        IPlayerControlObject* const hitPco = findPco(hitRoot);
        IPlayerControlObject* const weaponPco = findPco(firearm());
        if (hitPco && weaponPco && hitPco->getTeam() == weaponPco->getTeam())
            hitObject = 0;
    }

    Vec3 chosen( 0.0f, 0.0f, 0.0f );
    if (hitObject)
    {
        chosen = objectHit;
        setTargetObject(target, lockCandidate, getRootParent(hitObject));
    }
    else if (hitTerrain)
    {
        chosen = terrainHit;
        setTargetObject(target, lockCandidate, 0);
    }
    else if (!m_targetTemplate->getSetTargetAtMaxDistance())
    {
         
        setTargetObject(target, false, 0);
    }
    else
    {
        float targetDistance = 1000.0f;
        if (projectile)
            targetDistance = projectile->getMaxTargetDistance();
        chosen = addScaled(start, direction,
                           targetDistance - weaponRoot->getPhysicBoundingRadius());
        setTargetObject(target, lockCandidate, 0);
    }

    if (getTargetObject())
        getTargetObject()->setAbsolutePosition(chosen);
#endif
}

LPTargetCompTemplate::LPTargetCompTemplate()
    : TargetCompTemplate()
    , m_leafRefCount(1)
    , m_targetObjectTemplateName()
    , m_targetObjectTemplate(0)
    , m_disableFireWhenActiveMissile(false)
    , m_disableGuidanceOnReload(false)
{
    setUpdateInterval(0.0f);
}

void LPTargetCompTemplate::addRef() { ++m_leafRefCount; }
int LPTargetCompTemplate::getRef() { return m_leafRefCount; }

int LPTargetCompTemplate::release()
/* RECON: different 33:42436 */ {
    int remaining = m_leafRefCount; --remaining; m_leafRefCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

void* LPTargetCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:29268 */ {
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IWeaponCompTemplate)
        return const_cast<LPTargetCompTemplate*>(this);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(const_cast<LPTargetCompTemplate*>(this));
    return 0;
}

unsigned int LPTargetCompTemplate::getClassID() const { return CID_LPTargetCompTemplate; }
unsigned int LPTargetCompTemplate::getInterfaceID() { return IID_IWeaponTargetCompTemplate; }
IObjectComponent* LPTargetCompTemplate::createComponent() { return new LPTargetComp(this); }
void LPTargetCompTemplate::objectCreated(IObject*) {}
void LPTargetCompTemplate::objectDestroyed(IObject*) {}
void LPTargetCompTemplate::setTemplate(IObjectTemplate*) {}

void* LPTargetCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_LPTargetCompTemplate)
        return this;
    return classId == CID_TargetCompTemplate ? this : 0;
}

void LPTargetCompTemplate::preCache() const
{
    IObjectTemplate* const objectTemplate = getTargetObjectTemplate();
    if (objectTemplate)
    {
        IObject* const object = objectTemplate->createObject();
        if (object)
        {
            object->init();
            object->forceDestroy();
        }
    }
}

IObjectTemplate* LPTargetCompTemplate::getTargetObjectTemplate() const
{
    if (!m_targetObjectTemplate)
        m_targetObjectTemplate = objectTemplateManager->getTemplate(m_targetObjectTemplateName);
    return m_targetObjectTemplate;
}

void LPTargetCompTemplate::setUpdateInterval(float seconds)
{
     
    m_updateInterval = seconds;
    m_updateIntervalTicks = tick_conversion::stored(seconds);
}

}  
}  
}  
/* RECON: missing 33:10698 dice::hfe::world::TargetComp::postReload */
/* RECON: missing 33:10941 dice::hfe::world::TargetComp::isSelectable */
/* RECON: missing 33:14823 dice::hfe::world::TargetComp::getSignalChangeTarget */
/* RECON: missing 33:14993 dice::hfe::world::TargetComp::setAllowTargetSeek */
/* RECON: missing 33:19464 dice::hfe::world::TargetComp::getDynamicVelocity */
/* RECON: missing 33:21294 dice::hfe::world::TargetComp::postChangeTarget */
/* RECON: missing 33:21655 dice::hfe::world::TargetComp::stop */
/* RECON: missing 33:22777 dice::hfe::world::TargetComp::postSwitchFireRate */
/* RECON: missing 33:23625 _ZThn16_N4dice3hfe5world10TargetComp9preUpdateEv */
/* RECON: missing 33:28894 _ZThn16_N4dice3hfe5world10TargetComp4stopEv */
/* RECON: missing 33:29174 _ZThn16_N4dice3hfe5world10TargetComp12fireCompleteEj */
/* RECON: missing 33:29503 dice::hfe::world::TargetComp::outOfAmmo */
/* RECON: missing 33:30881 _ZThn16_N4dice3hfe5world10TargetComp16postChangeTargetEPNS1_7IObjectE */
/* RECON: missing 33:31872 _ZThn16_NK4dice3hfe5world10TargetComp12isSelectableEv */
/* RECON: missing 33:32878 _ZThn16_N4dice3hfe5world10TargetComp18postSwitchFireRateENS1_8FireRateE */
/* RECON: missing 33:34069 _ZThn16_N4dice3hfe5world10TargetComp5resetEv */
/* RECON: missing 33:38718 dice::hfe::world::TargetComp::requestReload */
/* RECON: missing 33:41465 _ZThn16_N4dice3hfe5world10TargetComp21getSignalChangeTargetEv */
/* RECON: missing 33:42170 _ZThn16_N4dice3hfe5world10TargetComp13requestReloadEb */
/* RECON: missing 33:42225 dice::hfe::world::TargetComp::exit */
/* RECON: missing 33:43690 dice::hfe::world::TargetComp::reset */
/* RECON: missing 33:44816 _ZThn16_N4dice3hfe5world10TargetComp18setAllowTargetSeekEb */
/* RECON: missing 33:51499 _ZThn16_NK4dice3hfe5world10TargetComp18getDynamicVelocityEv */
/* RECON: missing 33:52266 dice::hfe::world::TargetComp::pickup */
/* RECON: missing 33:52563 _ZThn16_N4dice3hfe5world10TargetComp4exitEv */
/* RECON: missing 33:54923 dice::hfe::world::TargetComp::getTargetObject */
/* RECON: missing 33:56140 _ZThn16_N4dice3hfe5world10TargetComp10postReloadEv */
/* RECON: missing 33:57162 _ZThn16_N4dice3hfe5world10TargetComp6pickupEv */
/* RECON: missing 33:59743 _ZThn16_N4dice3hfe5world10TargetComp15stoppedTrackingEv */
/* RECON: missing 33:62516 _ZThn16_NK4dice3hfe5world10TargetComp15getTargetObjectEv */
/* RECON: missing 33:63188 _ZThn16_N4dice3hfe5world10TargetComp9outOfAmmoEb */
/* RECON: missing 33:64057 dice::hfe::world::TargetComp::stoppedTracking */
/* RECON: missing 33:68009 dice::hfe::world::TargetComp::fireComplete */
/* RECON: missing 33:68356 dice::hfe::world::TargetComp::preUpdate */
