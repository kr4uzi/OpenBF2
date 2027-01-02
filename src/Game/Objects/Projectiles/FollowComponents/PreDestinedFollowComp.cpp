/* RECON: partial 33:2591 */ #line 1 "Game/Objects/Projectiles/FollowComponents/PreDestinedFollowComp.cpp"
 
#include <iostream>
#include "PreDestinedFollowComp.h"
#include "../../../../Platform/X87Compat.h"

#include <new>
#include <sstream>
#include <string>

#include "../GenericProjectileTemplate.h"
#include "../ProjectileCompTemplates.h"
#include "../../IObject.h"
#include "../../ObjectLayoutAccess.h"
#include "../../../IGameLogic.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Physics/BasicPhysicsSystem.h"
#include "../../../../Physics/IPhysicsNode.h"
#if !DEDICATED
#include "../../../Main/Game.h"
#include "../../../../Core/SmartItf.h"
#include "../../../../GeomMisc/DebugRenderer.h"
#endif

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

extern int g_debugMissiles;

namespace world {

 
 
 
PreDestinedFollowComp::PreDestinedFollowComp(PreDestinedFollowCompTemplate* objectTemplate)
    : m_refCount(1)
    , m_template(objectTemplate)
    , m_targetObject()
    , m_delayTick(0)
    , m_firstFollow(true)
    , m_launchSpeed()
    , m_launchWorldTime(0.0f)
    , m_debugPoints()
    , m_debugPointCounter(0)
/* RECON: different 33:48444 33:49170 */ {
    ProjectileComp::m_refCount = 1;
    m_object = 0;
    m_initObject = 0;
}

 
 
 
PreDestinedFollowComp::~PreDestinedFollowComp() /* RECON: different 33:10786 33:19807 33:36712 */ {}

void PreDestinedFollowComp::activate()
{
    m_targetObject = WeakPtr<IObject>();
    m_firstFollow = true;
}
void PreDestinedFollowComp::updateComponent(float seconds, unsigned int)
{
    if (m_targetObject.get()
        && m_delayTick <= static_cast<unsigned int>(WorldPref::getTickCount()))
        (void)followTarget(m_targetObject.get(), seconds);
}

void PreDestinedFollowComp::setTargetObject(IObject* target)
{
    if (target)
        m_targetObject = target->getWeakPtr();
    else
        m_targetObject = WeakPtr<IObject>();
}

void PreDestinedFollowComp::setDelayTick(unsigned int tick)
{
    m_delayTick = tick;
}

void PreDestinedFollowComp::addRef() { ++m_refCount; }

 
 
int PreDestinedFollowComp::getRef() { return m_refCount; }

 
 
int PreDestinedFollowComp::release()
{
    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
    if (remaining == 0 && this)
        delete this;
    return remaining;
}

 
 
void* PreDestinedFollowComp::queryInterface(unsigned int iid) const
/* RECON: different 33:43688 */ {
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(const_cast<PreDestinedFollowComp*>(this));
    if (iid == IID_IProjectileComp)
        return static_cast<IProjectileFollowComp*>(const_cast<PreDestinedFollowComp*>(this));
    return iid == IID_IProjectileFollowComp
        ? static_cast<IProjectileFollowComp*>(const_cast<PreDestinedFollowComp*>(this)) : 0;
}

unsigned int PreDestinedFollowComp::getInterfaceID() const
{
    return IID_IProjectileFollowComp;
}

bool PreDestinedFollowComp::hasUpdate() const
{
    return false;
}

 
 
 
 
static inline Vec3 difference(const Vec3& a, const Vec3& b) // [CHOSEN, not recovered] invented helper, name guessed
/* RECON: unverified */ { // [CHOSEN, not recovered] invented helper body
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); // [CHOSEN, not recovered] invented helper body
} // [CHOSEN, not recovered] invented helper body

bool PreDestinedFollowComp::followTarget(IObject* target, float)
/* RECON: different 33:65430 */ {
    if (!target)
        return false;

    float gravity =
        static_cast<IPhysicsSystem*>(basicPhysicsSystem)->getGravity()
        * static_cast<const GenericProjectileTemplate*>(m_initObject->getTemplate())
              ->m_gravityModifier;

    if (m_firstFollow)
    {
        m_firstFollow = false;
        m_launchWorldTime = static_cast<float>(WorldPref::getWorldTime());

        (void)static_cast<GenericProjectile*>(m_initObject)->getLauncherWeapon();

        IPhysicsNode* const node = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(m_initObject));
        BF_ASSERT(node); // [CHOSEN, not recovered] removed diagnostic, text guessed
        m_launchSpeed.set(&node->getPositionalSpeed().x); // [CHOSEN, not recovered] copy form chosen by trial

        if (g_debugMissiles)
            m_debugPoints.clear();
    }
    else
    {
        if (g_debugMissiles)
        {
        if (++m_debugPointCounter > 5)
        {
            m_debugPointCounter = 0;
             
             
            m_debugPoints.push_back(m_initObject->getAbsolutePosition());
        }
#if !DEDICATED
         
         
        if (!isDedicated())
        {
            geom::IDebugRenderer* renderer = static_cast<geom::IDebugRenderer*>(
                classManager->getSingleton("DebugRenderer"));
            for (std::list<Vec3>::const_iterator it = m_debugPoints.begin();
                 it != m_debugPoints.end(); ++it)
            {
                Mat4 transform = {};
                transform.m[0] = transform.m[5] = transform.m[10] = transform.m[15] = 1.0f;
                transform.m[12] = it->x;
                transform.m[13] = it->y;
                transform.m[14] = it->z;
                renderer->queueGeometry(geom::CID_DebugSphereMeshTemplate, transform, "");
            }
        }
#endif
        }
    }

    if (g_debugMissiles)
    {
        IPhysicsNode* const node = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(m_initObject));
#if DEDICATED && !defined(_MSC_VER)
        const Vec3 currentSpeed = node->getPositionalSpeed();
        const Vec3& currentPosition = m_initObject->getAbsolutePosition();
        const Vec3 travelled = difference(currentPosition, // [CHOSEN, not recovered] invented helper, name guessed
            static_cast<GenericProjectile*>(m_initObject)->getStartPos());

         
         
        const float elapsed = static_cast<float>(WorldPref::getWorldTime()) - m_launchWorldTime;
        const float* const launchSpeed = &m_launchSpeed.x; // [CHOSEN, not recovered] address is formed before predictedSpeed
        const Vec3 predictedSpeed(m_launchSpeed.x,
                                  gravity * elapsed + (&m_launchSpeed.x)[1], // [CHOSEN, not recovered] float pointer read orders the stores
                                  m_launchSpeed.z);
        float travelX = launchSpeed[0]; // [CHOSEN, not recovered] statement form and name guessed
        float travelY = launchSpeed[1]; // [CHOSEN, not recovered] statement form and name guessed
        float travelZ = launchSpeed[2]; // [CHOSEN, not recovered] statement form and name guessed
        travelX *= elapsed; // [CHOSEN, not recovered] statement form chosen by trial
        travelY *= elapsed; // [CHOSEN, not recovered] statement form chosen by trial
        travelZ *= elapsed; // [CHOSEN, not recovered] statement form chosen by trial
        gravity *= elapsed * elapsed; // [CHOSEN, not recovered] result shares gravity's stack slot
        Vec3 predictedTravel(travelX, travelY, travelZ); // [CHOSEN, not recovered] statement form chosen by trial
        predictedTravel.y += gravity * 0.5f; // [CHOSEN, not recovered] operand order chosen by trial
        (void)currentSpeed;
        (void)travelled;
        (void)predictedSpeed;
        (void)predictedTravel;
#else
         
         
        (void)node->getPositionalSpeed();
        (void)static_cast<GenericProjectile*>(m_initObject)->getStartPos();
        (void)m_initObject->getAbsolutePosition();
        (void)WorldPref::getWorldTime();
#endif
    }

    return true;
}

 
static int stub_13(int*) /* RECON: stub 33:65430 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; stub_13(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_13(a); } return x+y+z; }  
PreDestinedFollowCompTemplate::PreDestinedFollowCompTemplate()
    : m_refCount(1)
{
}

IObjectComponent* PreDestinedFollowCompTemplate::createComponent()
{
    return new PreDestinedFollowComp(this);
}
bool PreDestinedFollowCompTemplate::makeScript(io::IStream* stream)
{
    std::ostringstream script;
    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

void PreDestinedFollowCompTemplate::addRef() { ++m_refCount; }

int PreDestinedFollowCompTemplate::getRef() { return m_refCount; }

int PreDestinedFollowCompTemplate::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        ::operator delete(this);
    return remaining;
}

void* PreDestinedFollowCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:64662 */ {
    if (iid == IID_IBase
        || iid == IID_IObjectTemplateComponent
        || iid == IID_IProjectileCompTemplate)
    {
        return static_cast<IObjectTemplateComponent*>(const_cast<PreDestinedFollowCompTemplate*>(this));
    }
    return iid == io::IID_IConsoleSaveable
        ? static_cast<io::IConsoleSaveable*>(const_cast<PreDestinedFollowCompTemplate*>(this)) : 0;
}

unsigned int PreDestinedFollowCompTemplate::getInterfaceID()
{
    return IID_IProjectileFollowCompTemplate;
}

void PreDestinedFollowCompTemplate::objectCreated(IObject*) {}
void PreDestinedFollowCompTemplate::objectDestroyed(IObject*) {}
void PreDestinedFollowCompTemplate::setTemplate(IObjectTemplate*) {}

unsigned int PreDestinedFollowCompTemplate::getClassID() const
{
    return CID_PreDestinedFollowCompTemplate;
}

void* PreDestinedFollowCompTemplate::queryImplementation(unsigned int classId)
{
    return classId == getClassID() ? this : 0;
}

}  
}  
}  
