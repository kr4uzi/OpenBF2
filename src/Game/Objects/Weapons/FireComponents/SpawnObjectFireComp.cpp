/* RECON: partial 33:2387 */ #line 1 "Game/Objects/Weapons/FireComponents/SpawnObjectFireComp.cpp"
 

#include "SpawnObjectFireComp.h"
#include "../../Projectiles/ProjectileFrame.h"
#include "../../../../Platform/X87Compat.h"

#include <cfloat>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

#include "../../SpawnObjectFireCompTemplate.h"
#include "../GenericFireArm.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../ObjectLayoutAccess.h"
#include "../../../../Core/Ids.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Physics/CollisionManager.h"
#include "../../../../Physics/HeightmapCluster.h"
#include "../../../../Physics/ICollisionMesh.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../Scene/Object/ObjectManager.h"
#include "../../../../Scene/Object/ObjectPredicator.h"

namespace dice {
namespace hfe {
namespace world {

extern IBase* heightmapCluster;

namespace {

 
 
 
 
int s_spawnObjectSelectionOverrideStorage = 0;
int* const s_spawnObjectSelectionOverride = &s_spawnObjectSelectionOverrideStorage;

void normaliseLikeRetail(Vec3& value)
/* RECON: unverified */ {
    const float lengthSquared =
        value.x * value.x + value.y * value.y + value.z * value.z;

    if (std::fabs(lengthSquared - 1.0f) < FLT_EPSILON)
        return;

    if (std::fabs(lengthSquared) >= FLT_EPSILON)
    {
        const float inverseLength = 1.0f / std::sqrt(lengthSquared);
        value.x *= inverseLength;
        value.y *= inverseLength;
        value.z *= inverseLength;
        return;
    }

    value.x = 0.0f;
    value.y = 0.0f;
    value.z = 0.0f;
}

}  

 

 
 
SpawnObjectFireComp::SpawnObjectFireComp(SpawnObjectFireCompTemplate* objectTemplate)
    : SingleFireComp(objectTemplate)
    , m_refCount(1)
    , m_spawnObjectTemplate(objectTemplate)
    , m_collisionMesh(0)
    , m_tryCollisionMesh(true)
{
}

 
 
 
SpawnObjectFireComp::~SpawnObjectFireComp()
{
}

void SpawnObjectFireComp::addRef()
{
    ++m_refCount;
}

int SpawnObjectFireComp::getRef()
{
    return m_refCount;
}

int SpawnObjectFireComp::release()
/* RECON: different 33:28008 */ {
    const int remaining = m_refCount - 1;
    const bool last = m_refCount == 1;
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

 
void* SpawnObjectFireComp::queryInterface(unsigned int iid) const
/* RECON: different 33:33566 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return const_cast<SpawnObjectFireComp*>(this);
    if (iid == IID_IWeaponComp || iid == IID_IWeaponFireComp)
    {
        return static_cast<IWeaponFireComp*>(
            const_cast<SpawnObjectFireComp*>(this));
    }
    return 0;
}

unsigned int SpawnObjectFireComp::getInterfaceID() const
{
    return IID_IWeaponFireComp;
}

 
 
void SpawnObjectFireComp::updateComponent(float, unsigned int)
{
}

 
 
 
bool SpawnObjectFireComp::isSelectable() const
/* RECON: different 33:55846 */ {
    IPlayer* const player = firearm()->getPlayerByForce();
    if (!player)
        return false;

    IObject* const vehicle = player->getVehicle();
    if (!vehicle->queryInterface(IID_ISoldier))
        return false;

    const Vec3 vehiclePosition = player->getVehicle()->getAbsolutePosition();
    (void)vehiclePosition;

    SpawnObjectFireComp* const self = const_cast<SpawnObjectFireComp*>(this);
    if (*s_spawnObjectSelectionOverride <= 0 && !self->checkHeight())
        return false;

    IObject* const defaultVehicle = player->getDefaultVehicle();
    IPhysicsNode* const physicsNode = static_cast<IPhysicsNode*>(
        object_detail::LayoutAccess::physicsNode(defaultVehicle));

    const Mat4& unusedTransformation =
        getRootParent(static_cast<IObject*>(firearm()))->getAbsoluteTransformation();
    const Vec3 unusedForward(
        unusedTransformation.m[8],
        unusedTransformation.m[9],
        unusedTransformation.m[10]
    );
    (void)unusedForward;

    Vec3 direction = physicsNode->getPositionalSpeed();
#if DEDICATED && !defined(_MSC_VER)
     
     
    const __typeof__(projectile_frame::load(direction)) input = projectile_frame::load(direction);
    const __typeof__(projectile_frame::lengthZYX(input)) length = projectile_frame::lengthZYX(input);
    __typeof__(sqrtf(length)) speed = sqrtf(length);
    if (((speed)!=(speed))) speed = (std::sqrt(((float)(length))));
    projectile_frame::normalise(direction,length,true);
     
     
    const __typeof__(((speed)*((((((direction.z))*((0))))+((((direction.y))+((((direction.x))*((0)))))))))) verticalSpeed = ((speed)*((((((direction.z))*((0))))+((((direction.y))+((((direction.x))*((0)))))))));
     
    if (*s_spawnObjectSelectionOverride > 0 ||
        !((verticalSpeed)>((-10))))
        return self->canSpawn();
#elif DEDICATED
     
     
    const __typeof__(projectile_frame::load(direction)) input = projectile_frame::load(direction);
    const float squared=((float)(((((((input.z)*(input.z)))+(((input.y)*(input.y)))))+(((input.x)*(input.x))))));
    projectile_frame::normalisePe(direction);
    const __typeof__(((sqrtf((squared)))*((((((((direction.z))*((0))))+((((direction.x))*((0))))))+((direction.y)))))) verticalSpeed = ((sqrtf((squared)))*((((((((direction.z))*((0))))+((((direction.x))*((0))))))+((direction.y)))));
    if (*s_spawnObjectSelectionOverride>0 || !((verticalSpeed)>((-10))))
        return self->canSpawn();
#else
    const float speed = std::sqrt(
        (direction.z * direction.z + direction.y * direction.y)
        + direction.x * direction.x);
    normaliseLikeRetail(direction);

     
    const float verticalSpeed = speed * ((direction.z * 0.0f + direction.x * 0.0f) + direction.y);
    if (*s_spawnObjectSelectionOverride > 0 || !((verticalSpeed)>(-10.0f)))
        return self->canSpawn();
#endif
    return false;
}

 
 
bool SpawnObjectFireComp::checkHeight()
/* RECON: different 33:58639 */ {
    IPlayer* const player = firearm()->getPlayerByForce();
    IObject* const defaultVehicle = player->getDefaultVehicle();
    const Vec3 position = defaultVehicle->getAbsolutePosition();

    IHeightmapCluster* const cluster =
        static_cast<IHeightmapCluster*>(heightmapCluster);
#if DEDICATED && !defined(_MSC_VER)
     
    const float terrainHeight = ((float)(cluster->getHeightInWorldCoords(position.x, position.z)));
#else
    const float terrainHeight = cluster->getHeightInWorldCoords(position.x, position.z);
#endif
    const float waterHeight = cluster->getWaterLevelInWorldCoords(position.x, position.z);
     
     
     
    const float surfaceHeight = terrainHeight < waterHeight ? waterHeight : terrainHeight;
#if DEDICATED && !defined(_MSC_VER)
     
    if ((((((surfaceHeight))+((2))))>((position.y))))
#elif DEDICATED
     
     
    if (static_cast<double>(surfaceHeight) + 2.0 > static_cast<double>(position.y))
#else
    if (surfaceHeight + 2.0f > position.y)
#endif
        return false;

    ObjectIgnorePredicator predicator(0x100u, player->getDefaultVehicle());
    IObject* hitObject = 0;
    Vec3 hitPoint( 0.0f, 0.0f, 0.0f );
    Vec3 hitNormal( 0.0f, 0.0f, 0.0f );
    int hitPart;
    const Vec3 down( 0.0f, -2.0f, 0.0f );
    objectManager->intersectLine(
        hitObject, hitPoint, hitNormal, hitPart, position, down,
        &predicator, true, false, false, true, 0u);
    return hitObject == 0;
}

 
 
 
bool SpawnObjectFireComp::canSpawn()
/* RECON: different 33:51531 */ {
    if (!m_tryCollisionMesh)
        return true;

    if (!m_collisionMesh)
    {
        IObjectTemplate* const projectileTemplate = firearm()->getProjectileTemplate();
        if (!projectileTemplate)
            return false;

        const std::string collisionMeshName = projectileTemplate->getCollisionMesh();
        m_collisionMesh = collisionManager->getCollisionMeshPart(collisionMeshName, 0);
        if (!m_collisionMesh)
        {
            m_tryCollisionMesh = false;
            return true;
        }
    }

    const Mat4& transform = getProjectileOrigin();
    ObjectIgnorePredicator predicator(
        0x100u, getRootParent(static_cast<IObject*>(firearm())));
    std::vector<IObject*> objects;
    const Vec3 centre( transform.m[12], transform.m[13], transform.m[14] );
    objectManager->getObjectsFromGrid(centre, 15.0f, objects, &predicator);

    for (std::vector<IObject*>::iterator it = objects.begin(); it != objects.end(); ++it)
    {
        IObject* const object = *it;
        if (object->getTemplate()->getClassID() != CID_SoldierTemplate
            && checkIfObjectIntersects(m_collisionMesh, transform, object) == true)
        {
            return false;
        }
    }

    delete m_collisionMesh;
    m_collisionMesh = 0;
    return true;
}

 
 
const Mat4& SpawnObjectFireComp::getProjectileOrigin() const
/* RECON: different 33:16531 */ {
    SpawnObjectFireComp* const self = const_cast<SpawnObjectFireComp*>(this);
    IPlayer* const player = firearm()->getPlayerByForce();
    IObject* const soldier = player->getVehicle();
    self->m_projectileOrigin = soldier->getAbsoluteTransformation();

    const Vec3& offset = m_spawnObjectTemplate->getProjectileStartPosition();
#if DEDICATED && !defined(_MSC_VER)
     
     
    for (int row = 2; row >= 0; --row)
    {
        const float scale = ((&offset.x)[row]);
        const float x = (((self->m_projectileOrigin.m[row*4]))*(scale));
        const float y = ((float)((((self->m_projectileOrigin.m[row*4+1]))*(scale))));
        const float z = ((float)((((self->m_projectileOrigin.m[row*4+2]))*(scale))));
        self->m_projectileOrigin.m[12] = ((float)(((x)+((self->m_projectileOrigin.m[12])))));
        self->m_projectileOrigin.m[13] = ((float)((((y))+((self->m_projectileOrigin.m[13])))));
        self->m_projectileOrigin.m[14] = ((float)((((z))+((self->m_projectileOrigin.m[14])))));
    }
#else
    self->m_projectileOrigin.m[12] +=
        self->m_projectileOrigin.m[0] * offset.x
        + self->m_projectileOrigin.m[4] * offset.y
        + self->m_projectileOrigin.m[8] * offset.z;
    self->m_projectileOrigin.m[13] +=
        self->m_projectileOrigin.m[1] * offset.x
        + self->m_projectileOrigin.m[5] * offset.y
        + self->m_projectileOrigin.m[9] * offset.z;
    self->m_projectileOrigin.m[14] +=
        self->m_projectileOrigin.m[2] * offset.x
        + self->m_projectileOrigin.m[6] * offset.y
        + self->m_projectileOrigin.m[10] * offset.z;
#endif
    return self->m_projectileOrigin;
}

 
 
bool SpawnObjectFireComp::preEnable()
/* RECON: different 33:16806 */ {
    fire(false, -1);
    return false;
}

 

 
SpawnObjectFireCompTemplate::SpawnObjectFireCompTemplate()
    : SingleFireCompTemplate()
    , m_refCount(1)
{
}

 
SpawnObjectFireCompTemplate::~SpawnObjectFireCompTemplate()
/* RECON: different 33:15854 33:65180 */ {
}

void SpawnObjectFireCompTemplate::addRef()
{
    ++m_refCount;
}

int SpawnObjectFireCompTemplate::getRef()
{
    return m_refCount;
}

int SpawnObjectFireCompTemplate::release()
/* RECON: different 33:16688 */ {
    const int remaining = m_refCount - 1;
    const bool last = m_refCount == 1;
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

void* SpawnObjectFireCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:39306 */ {
    if (iid == IID_IBase
        || iid == IID_IObjectTemplateComponent
        || iid == IID_IWeaponCompTemplate)
    {
        return const_cast<SpawnObjectFireCompTemplate*>(this);
    }
    if (iid == io::IID_IConsoleSaveable)
    {
        return static_cast<io::IConsoleSaveable*>(
            const_cast<SpawnObjectFireCompTemplate*>(this));
    }
    return 0;
}

unsigned int SpawnObjectFireCompTemplate::getClassID() const
{
    return CID_SpawnObjectFireCompTemplate;
}

IObjectComponent* SpawnObjectFireCompTemplate::createComponent()
{
    return new SpawnObjectFireComp(this);
}

 
 
void* SpawnObjectFireCompTemplate::queryImplementation(unsigned int classId)
/* RECON: different 33:31877 */ {
    if (classId == CID_SpawnObjectFireCompTemplate || classId == CID_FireCompTemplate)
        return this;
    return 0;
}

 
 
bool SpawnObjectFireCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    if (!FireCompTemplate::makeScript(stream))
        return false;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

}  
}  
}  
