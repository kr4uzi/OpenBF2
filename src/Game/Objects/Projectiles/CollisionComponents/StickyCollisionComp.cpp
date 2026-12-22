/* RECON: partial 33:2522 */ #line 1 "Game/Objects/Projectiles/CollisionComponents/StickyCollisionComp.cpp"
 

#include "StickyCollisionComp.h"
#include "../../../../Platform/X87Compat.h"

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <sstream>
#include <string>

#include "../ProjectileCompTemplates.h"
#include "../GenericProjectile.h"
#include "../ProjectileFrame.h"
#include "../../IObject.h"
#include "../../IObjectTemplate.h"
#include "../../ObjectLayoutAccess.h"
#include "../../Game/StickyProjectileManager.h"
#include "../../../GameEvents/StickyProjectileEvent.h"
#include "../../../IGame.h"
#include "../../../IGameLogic.h"
#include "../../../Utility/Vars.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Math/LocalBoundingBox.h"
#include "../../../../Physics/ICollisionMesh.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../Physics/Material.h"
#include "../../../../Physics/MaterialManager.h"
#include "../../../../Scene/Object/ObjectUtil.h"

namespace dice {
namespace hfe {
namespace world {

 
 
extern IBase* materialManager;                        

namespace {

inline MaterialManager* materials()
/* RECON: unverified */ {
    return static_cast<MaterialManager*>(materialManager);
}

 
 
float* const stickDefaultDistance = Vars::getFloat("stick-default-distance", 0.05f);

inline IPhysicsNode* physicsNode(IObject* object)
/* RECON: unverified */ {
    return static_cast<IPhysicsNode*>(object_detail::LayoutAccess::physicsNode(object));
}

void normaliseInPlace(Vec3& v)
/* RECON: unverified */ {
    const float lengthSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (fabsf(lengthSq - 1.0f) < FLT_EPSILON)
        return;
    if (fabsf(lengthSq) < FLT_EPSILON)
    {
        v.x = 0.0f; v.y = 0.0f; v.z = 0.0f;
        return;
    }
    const float inverse = 1.0f / sqrtf(lengthSq);
    v.x *= inverse; v.y *= inverse; v.z *= inverse;
}

Vec3 cross(const Vec3& a, const Vec3& b)
/* RECON: unverified */ {
    Vec3 out;
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
    return out;
}

#if DEDICATED && !defined(_MSC_VER)
 
 
 
void stickyFrame(Mat4& frame, const Vec3& normal)
/* RECON: unverified */ {
    using namespace projectile_frame;
    Vec3 right(frame.m[0], frame.m[1], frame.m[2]);
    __typeof__(load(right)) a = load(right);
    normalise(right, ((((((a.y)*(a.y)))+(((a.x)*(a.x)))))+(((a.z)*(a.z)))), false);
    Vec3 up = normal;
    a = load(up);
    normalise(up, ((((((a.y)*(a.y)))+(((a.x)*(a.x)))))+(((a.z)*(a.z)))), false);
    const __typeof__(load(up)) u = load(up);
    const __typeof__(load(right)) r = load(right);
    Registers f;
    f.x = ((float(((float)(((r.y)*(u.z))))))-(((r.z)*(u.y))));
    f.y = ((((r.z)*(u.x)))-(((r.x)*(u.z))));
    f.z = ((((r.x)*(u.y)))-(((r.y)*(u.x))));
    Vec3 forward = stored(f);
    const float fx = float(forward.x);
    normalise(forward, ((((((fx)*(fx)))+(((f.y)*(f.y)))))+(((f.z)*(f.z)))), false);
    const __typeof__(load(forward)) ff = load(forward);
    const __typeof__(cross(u,ff)) rr = cross(u,ff);
    right = stored(rr);
    normalise(right, lengthZYX(rr), false);
    const __typeof__(cross(ff,load(right))) uu = cross(ff,load(right));
    up = stored(uu);
    normalise(up, lengthZYX(uu), true);
    frame.m[0]=right.x; frame.m[1]=right.y; frame.m[2]=right.z;
    frame.m[4]=up.x; frame.m[5]=up.y; frame.m[6]=up.z;
    frame.m[8]=forward.x; frame.m[9]=forward.y; frame.m[10]=forward.z;
}

void stickyTranslation(Mat4& transform, float along, const Vec3& normal)
/* RECON: unverified */ {
    
    const float lanes[] = {normal.x,normal.y,normal.z};
    for (int lane=0; lane!=3; ++lane)
        transform.m[12+lane] = ((float)((((((along))*((lanes[lane]))))+((transform.m[12+lane])))));
}
#endif

}  

 
 
StickyCollisionComp::StickyCollisionComp(StickyCollisionCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_dword1C(0)
    , m_pendingStick(false)
    , m_physicsDisabled(false)
/* RECON: different 33:29948 33:52898 */ {
    ProjectileComp::m_refCount = 1;
    m_object = 0;
    m_initObject = 0;
    m_stickTransform = Mat4::getIdentity();
}

 
 
StickyCollisionComp::~StickyCollisionComp()
/* RECON: different 33:51370 33:53266 33:56590 */ {
    if (m_initObject && stickyProjectileManager)
        stickyProjectileManager->removeStickyProjectile(
            static_cast<GenericProjectile*>(m_initObject));
}

void StickyCollisionComp::addRef() { ++m_refCount; }
int  StickyCollisionComp::getRef() { return m_refCount; }

int StickyCollisionComp::release()
/* RECON: different 33:45345 */ {
    const int remaining = m_refCount - 1;
    const bool last = (m_refCount == 1);
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

void* StickyCollisionComp::queryInterface(unsigned int iid) const
/* RECON: different 33:67254 */ {
    StickyCollisionComp* const self = const_cast<StickyCollisionComp*>(this);

    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IProjectileComp || iid == IID_IProjectileCollisionComp)
        return static_cast<IProjectileCollisionComp*>(self);
    return 0;
}

unsigned int StickyCollisionComp::getInterfaceID() const
{
    return IID_IProjectileCollisionComp;
}

 
bool StickyCollisionComp::hasUpdate() const { return true; }

float StickyCollisionComp::getHealEffect(Vec3&) const { return 0.0f; }

 
bool StickyCollisionComp::hasCollisionEffect() const
{
    return m_template->getHasCollisionEffect();
}

 
bool StickyCollisionComp::getIsBouncing() const
{
    return m_template->getIsBouncing();
}

 
 
int StickyCollisionComp::getDefaultCollisionType(int collisionType) const
/* RECON: unverified 33:39704 */ {
    if (!m_template->getIsBouncing())
        return 0;

    Material* const material =
        materials()->getMaterialPtr(static_cast<unsigned int>(collisionType));
    return material->getHasWaterPhysics() ? 0 : 1;
}

 
IObject* StickyCollisionComp::getHostObject() const
{
    return m_hostHandle.get();
}

const Mat4& StickyCollisionComp::getStickTransformation() const { return m_stickTransform; }

 
 
void StickyCollisionComp::activate()
/* RECON: different 33:62688 */ {
    if (stickyProjectileManager)
        stickyProjectileManager->addStickyProjectile(
            static_cast<GenericProjectile*>(m_initObject));
}

 
 
void StickyCollisionComp::updateComponent(float, unsigned int)
/* RECON: different 33:37687 */ {
    IObject* const projectile = m_initObject;

    if (!m_pendingStick)
        return;
    if (!gameLogic->isServer() &&
        !static_cast<GenericProjectile*>(projectile)->getLocalPredict())
        return;
    if (projectile->getObjectInDestroyList())
        return;

    m_pendingStick = false;

    IObject* const host = getHostObject();
    if (host)
        stick(host, m_stickTransform);
    else
        stickAbsolute(m_stickTransform);

    if (!static_cast<GenericProjectile*>(projectile)->getLocalPredict())
    {
        StickyProjectileEvent* const event = new StickyProjectileEvent(
            static_cast<GenericProjectile*>(projectile), host, m_stickTransform);
        game->sendGameEventToAllPlaying(event);
    }
}

 
 
 
 
 
 
void StickyCollisionComp::stick(IObject* host, const Mat4& transform)
/* RECON: different 33:36768 */ {
    if (!host)
        return;

    IObject* const projectile = m_initObject;

    IObject* const oldParent = projectile->getParent();
    if (oldParent)
        oldParent->removeChild(projectile);

    m_hostHandle = host->getWeakPtr();

    host->addChild(projectile);
    projectile->setRelativeTransformation(transform);

    IPhysicsNode* const node = physicsNode(projectile);
    if (node && !m_physicsDisabled)
    {
        node->setHasSeparatePhysicsUpdate(true);
        node->setEnabled(false);
        m_physicsDisabled = true;
    }
}

 
 
 
 
void StickyCollisionComp::stickAbsolute(const Mat4& transform)
/* RECON: different 33:45741 */ {
    IObject* const projectile = m_initObject;

    if (!static_cast<GenericProjectile*>(projectile)->getLocalPredict())
    {
        IObject* const parent = projectile->getParent();
        if (parent)
            parent->removeChild(projectile);
    }

    projectile->setAbsoluteTransformation(transform);
    projectile->updateFlags(0, 0x100);

    IPhysicsNode* const node = physicsNode(projectile);
    if (node && !m_physicsDisabled)
    {
        node->setHasSeparatePhysicsUpdate(true);
        node->setEnabled(false);
        m_physicsDisabled = true;
    }
}

 
 
 
void StickyCollisionComp::restoreProjectileState(bool keepParent)
{
    if (!m_object)
        return;

    IObject* const parent = m_object->getParent();
    if (parent && !keepParent)
        parent->removeChild(m_object);
}

void StickyCollisionComp::preResetProjectile(bool keepParent)
/* RECON: different 33:36568 */ {
    if (m_initObject && stickyProjectileManager)
        stickyProjectileManager->removeStickyProjectile(
            static_cast<GenericProjectile*>(m_initObject));
    restoreProjectileState(keepParent);
}

 
void StickyCollisionComp::resetProjectile(bool keepParent)
/* RECON: different 33:46463 */ {
    if (m_initObject && stickyProjectileManager)
        stickyProjectileManager->removeStickyProjectile(
            static_cast<GenericProjectile*>(m_initObject));
    restoreProjectileState(keepParent);

    IObject* const projectile = m_initObject;
    IPhysicsNode* const node = physicsNode(projectile);

    if (m_physicsDisabled)
    {
        projectile->updateFlags(0x100, 0);
        m_physicsDisabled = false;
        node->setHasSeparatePhysicsUpdate(false);
        node->setEnabled(true);
    }
}

 
bool StickyCollisionComp::handleCollision(IObject* target, const Vec3& velocity, const Vec3& normal,
                                          const Vec3& collisionOffset, int collisionType, int targetMaterial,
                                          int collisionTypeOverride,
                                          CollisionFaceInfo* face1, CollisionFaceInfo* face2)
/* RECON: different 33:36798 */ {
     
    if (!m_object ||
#if DEDICATED && !defined(_MSC_VER)
        object_detail::LayoutAccess::parent(m_object))
#else
        m_object->getParent())
#endif
        return false;

#if DEDICATED && !defined(_MSC_VER)
    IObject*& projectile = m_initObject;
#else
    IObject* const projectile = m_initObject;
#endif

     
    if (target)
    {
        IObject* const firingRoot =
            static_cast<GenericProjectile*>(projectile)->getLauncherVehicle();
        if (firingRoot && firingRoot == getRootParent(target) &&
#if DEDICATED && !defined(_MSC_VER)
             
             
            (((1))>((((WorldPref::getWorldTime()))-((static_cast<GenericProjectile*>(projectile)->getWorldLaunchTime()))))))
#else
            WorldPref::getWorldTime() -
                static_cast<GenericProjectile*>(projectile)->getWorldLaunchTime() < 1.0)
#endif
        {
            return false;
        }
    }

    int type = collisionType;
    if (collisionTypeOverride != -1)
        type = collisionTypeOverride;

     
     
     
    const bool handled = gameLogic->handleCollisionForProjectile(
        projectile, target, velocity, normal, collisionOffset, type, targetMaterial, face1, face2);
    if (!handled)
        return handled;

     
    if (target && target->queryInterface(IID_IPlayerControlObject))
    {
#if DEDICATED && !defined(_MSC_VER)
        if (object_detail::LayoutAccess::objectTemplate(target)->getClassID() != CID_PlayerControlObjectTemplate)
#else
        if (target->getTemplate()->getClassID() != CID_PlayerControlObjectTemplate)
#endif
            return handled;
    }

    if (m_pendingStick)
        return false;

     
     
    if (m_template->getMaxStickAngle() > normal.y)
    {
        m_pendingStick = false;
        return true;
    }

     
#if DEDICATED && !defined(_MSC_VER)
    Mat4 frame = getObject()->getAbsoluteTransformation();
#else
    Mat4 frame = m_object->getAbsoluteTransformation();
#endif

#if DEDICATED && !defined(_MSC_VER)
    stickyFrame(frame, normal);
#else
    Vec3 row0;
    row0.x = frame.m[0]; row0.y = frame.m[1]; row0.z = frame.m[2];
    normaliseInPlace(row0);

    Vec3 up = normal;
    normaliseInPlace(up);

    Vec3 row2 = cross(row0, up);
    normaliseInPlace(row2);

    row0 = cross(up, row2);
    normaliseInPlace(row0);

    up = cross(row2, row0);
    normaliseInPlace(up);

    frame.m[0] = row0.x; frame.m[1] = row0.y; frame.m[2] = row0.z;
    frame.m[4] = up.x;   frame.m[5] = up.y;   frame.m[6] = up.z;
    frame.m[8] = row2.x; frame.m[9] = row2.y; frame.m[10] = row2.z;
#endif

#if DEDICATED && !defined(_MSC_VER)
    getObject()->setAbsoluteTransformation(frame);
#else
    m_object->setAbsoluteTransformation(frame);
#endif

     
     
    float pushOut = *stickDefaultDistance;
#if DEDICATED && !defined(_MSC_VER)
    if (getObject()->hasCollisionLod(1))
#else
    if (m_object->hasCollisionLod(1))
#endif
    {
        ICollisionMesh* const mesh = static_cast<ICollisionMesh*>(
            object_detail::LayoutAccess::collisionMesh(
#if DEDICATED && !defined(_MSC_VER)
                getObject()));
#else
                m_object));
#endif
        pushOut = -mesh->getBoundingBox(1)->m_min.y;
    }

#if DEDICATED && !defined(_MSC_VER)
     
     
    const float xProduct = ((float)((((normal.x))*((collisionOffset.x)))));
    const float xy = ((float)((((((normal.y))*((collisionOffset.y))))+((xProduct)))));
    const float along = ((float)((((((((normal.z))*((collisionOffset.z))))+((xy))))+((pushOut)))));
#else
    const float along = normal.x * collisionOffset.x +
                        normal.y * collisionOffset.y +
                        normal.z * collisionOffset.z + pushOut;
#endif

    if (!gameLogic->isServer() &&
        !static_cast<GenericProjectile*>(projectile)->getLocalPredict())
    {
        return handled;
    }

     
    IObject* const host = findClosestParentHavingNetworkable(target);

    bool notControlPoint = true;
#if DEDICATED && !defined(_MSC_VER)
    if (host && object_detail::LayoutAccess::objectTemplate(host))
        notControlPoint = object_detail::LayoutAccess::objectTemplate(host)->getClassID() != CID_ControlPointTemplate;
#else
    if (host && host->getTemplate())
        notControlPoint = host->getTemplate()->getClassID() != CID_ControlPointTemplate;
#endif

    if (host && !static_cast<GenericProjectile*>(projectile)->getLocalPredict() && notControlPoint)
    {
         
        IObject* const bundle =
            findClosestChildOfType(host, target, CID_RotationalBundleTemplate);

#if DEDICATED && !defined(_MSC_VER)
         
         
        m_stickTransform = bundle->getInvAbsoluteTransformation();
        const Mat4& bundleInverse = m_stickTransform;
#else
        const Mat4 bundleInverse = bundle->getInvAbsoluteTransformation();
#endif

#if DEDICATED && !defined(_MSC_VER)
        Mat4 world = getObject()->getAbsoluteTransformation();
#else
        Mat4 world = m_object->getAbsoluteTransformation();
#endif
#if DEDICATED && !defined(_MSC_VER)
         
        stickyTranslation(world, along, normal);
#else
        world.m[12] += along * normal.x;
        world.m[13] += along * normal.y;
        world.m[14] += along * normal.z;
#endif

        Mat4 local = Mat4::getIdentity();
        local.mult(world, bundleInverse);
        m_stickTransform = local;

        m_hostHandle = bundle->getWeakPtr();
    }
    else
    {
        m_stickTransform = projectile->getAbsoluteTransformation();
#if DEDICATED && !defined(_MSC_VER)
         
        stickyTranslation(m_stickTransform, along, normal);
#else
        m_stickTransform.m[12] += along * normal.x;
        m_stickTransform.m[13] += along * normal.y;
        m_stickTransform.m[14] += along * normal.z;
#endif

        m_hostHandle = WeakPtr<IObject>();
    }

     
    Material* const material = materials()->getMaterialPtr(static_cast<unsigned int>(targetMaterial));
    if (!material || material->getHasWaterPhysics())
        return handled;                          

     
     
    if (!m_template->getStickToVehicles() && host)
    {
        if (getRootParent(host)->queryInterface(IID_IPlayerControlObject))
            return handled;
    }

     
     
    if ((m_template->getStickToTerrain() || target) &&
        (m_template->getStickToStaticObjects() || !target))
    {
        m_pendingStick = true;
        return false;                            
    }

    return handled;
}

 
 
StickyCollisionCompTemplate::StickyCollisionCompTemplate()
    : m_refCount(1)
    , m_hasCollisionEffect(false)
    , m_isBouncing(false)
    , m_maxStickAngle(-1.0f)
    , m_stickToTerrain(true)
    , m_stickToStaticObjects(true)
    , m_stickToVehicles(true)
{
}

void StickyCollisionCompTemplate::addRef() { ++m_refCount; }
int StickyCollisionCompTemplate::getRef() { return m_refCount; }

int StickyCollisionCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* StickyCollisionCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:24540 */ {
    StickyCollisionCompTemplate* const self =
        const_cast<StickyCollisionCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent ||
        iid == IID_IProjectileCompTemplate)
        return self;
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

unsigned int StickyCollisionCompTemplate::getClassID() const
{
    return CID_StickyCollisionCompTemplate;
}

unsigned int StickyCollisionCompTemplate::getInterfaceID()
{
    return IID_IProjectileCollisionCompTemplate;
}

IObjectComponent* StickyCollisionCompTemplate::createComponent()
{
    return new StickyCollisionComp(this);
}

void StickyCollisionCompTemplate::objectCreated(IObject*) {}
void StickyCollisionCompTemplate::objectDestroyed(IObject*) {}
void StickyCollisionCompTemplate::setTemplate(IObjectTemplate*) {}

void* StickyCollisionCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

bool StickyCollisionCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:22788 */ {
    std::ostringstream script;
    if (m_hasCollisionEffect)
        script << "ObjectTemplate.collision.hasCollisionEffect " << m_hasCollisionEffect << std::endl;
    if (m_isBouncing)
        script << "ObjectTemplate.collision.bouncing " << m_isBouncing << std::endl;

    float clamped = m_maxStickAngle;
    if (clamped < -1.0f)
        clamped = -1.0f;
    else if (clamped > 1.0f)
        clamped = 1.0f;
#if DEDICATED && !defined(_MSC_VER)
     
     
    const __typeof__((((acosf(clamped)))*((57.295776f)))) degrees = (((acosf(clamped)))*((57.295776f)));  
    const float difference = ((float)(((degrees)-((-1)))));
    const bool emitAngle = !(((FLT_EPSILON))>=(fabsf((difference))));
#else
    const float degrees = acosf(clamped) * 57.295776f;
#endif

     
     
#if DEDICATED && !defined(_MSC_VER)
    if (emitAngle)
#else
    if (fabsf(degrees - -1.0f) > FLT_EPSILON)
#endif
    {
        clamped = m_maxStickAngle;
        if (clamped < -1.0f)
            clamped = -1.0f;
        else if (clamped > 1.0f)
            clamped = 1.0f;
        script << "ObjectTemplate.collision.maxStickAngle "
#if DEDICATED && !defined(_MSC_VER)
                
                
               << ((double)((((acosf(clamped)))*((57.295776f))))) << std::endl;
#else
               << acosf(clamped) * 57.295776f << std::endl;
#endif
    }

    if (m_stickToStaticObjects)
        script << "ObjectTemplate.collision.stickToStaticObjects "
               << m_stickToStaticObjects << std::endl;
    if (m_stickToVehicles)
        script << "ObjectTemplate.collision.stickToVehicles " << m_stickToVehicles << std::endl;
    if (m_stickToTerrain)
        script << "ObjectTemplate.collision.stickToTerrain " << m_stickToTerrain << std::endl;

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

 
 
void StickyCollisionCompTemplate::setMaxStickAngle(float degrees)
/* RECON: different 33:36968 */ {
    float clamped;
    if (degrees < -180.0f)
        clamped = -180.0f;
    else if (degrees > 180.0f)
        clamped = 180.0f;
    else
        clamped = degrees;

    m_maxStickAngle = cosf(clamped * 0.017453292f);
}

 
 
int StickyCollisionCompTemplate::getDefaultCollisionType() const { return 0; }

#if defined(_M_IX86)




#endif

}  
}  
}  
