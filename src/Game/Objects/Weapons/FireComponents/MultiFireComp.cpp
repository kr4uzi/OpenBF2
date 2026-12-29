/* RECON: partial 33:2372 */ #line 1 "Game/Objects/Weapons/FireComponents/MultiFireComp.cpp"
 
 
 
 
#include <iostream>
#include "MultiFireComp.h"
#include "../../Projectiles/ProjectileFrame.h"
#include "../../../../Platform/X87Compat.h"

#include <cstddef>
#include <cfloat>
#include <cmath>
#include <sstream>
#include <string>

#include "../GenericFireArm.h"
#include "../../ICameraObject.h"
#include "../../IObject.h"
#include "../../IObjectComponent.h"
#include "../../IObjectTemplate.h"
#include "../../IPlayer.h"
#include "../../ObjectLayoutAccess.h"
#include "../../../IGame.h"
#include "../../../../Core/Debug.h"
#include "../../../../Core/Ids.h"
#include "../../../../Core/StringUtil.h"
#include "../../../../Core/System.h"
#include "../../../../IO/Stream/IStream.h"
#include "../../../../Physics/IPhysicsNode.h"
#include "../../../../AI/AIInterface/BFKnowledge/BFCollisionHandler.h"
#include "../../../../AI/AIDLL/AI/Main/CommonSingletonServer.h"    

namespace dice {
namespace hfe {
namespace world {

namespace {

#if DEDICATED && !defined(_MSC_VER)
void normalizeAxis(float& x, float& y, float& z, bool spillDifference = false)
/* RECON: unverified */ {
     
     
     
    Vec3 value(x,y,z);
    const __typeof__(projectile_frame::load(value)) registers = projectile_frame::load(value);
    projectile_frame::normalise(value,projectile_frame::lengthZYX(registers),spillDifference);
    x = value.x; y = value.y; z = value.z;
}
#elif DEDICATED
void normalizeAxis(float& x, float& y, float& z)
/* RECON: unverified */ {
     
     
    Vec3 value(x,y,z);
    projectile_frame::normalisePe(value);
    x=value.x; y=value.y; z=value.z;
}
#else
void normalizeAxis(float& x, float& y, float& z)
/* RECON: unverified */ {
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
}
#endif

inline Vec3 transformOffset(const Mat4& m, const Vec3& v)
/* RECON: unverified */ {
    Vec3 result(m.m[0] * v.x + m.m[4] * v.y + m.m[8] * v.z + m.m[12],
                m.m[1] * v.x + m.m[5] * v.y + m.m[9] * v.z + m.m[13],
                m.m[2] * v.x + m.m[6] * v.y + m.m[10] * v.z + m.m[14]);
    return result;
}

}  

 
 
MultiFireComp::MultiFireComp(MultiFireCompTemplate* objectTemplate)
    : FireComp(objectTemplate)
    , m_refCount(1)
    , m_fireCompleteAtTick(0)
    , m_pendingBarrel(-1)
    , m_barrelWaiting(0, false)
    , m_currentBarrel(0)
    , m_multiTemplate(objectTemplate)
/* RECON: different 33:52432 33:57272 */ {
}

MultiFireComp::~MultiFireComp() /* RECON: different 33:24880 33:63101 33:68141 */ {}
static int stub_5(int*) /* RECON: stub 33:24880 */ { int a[40]; a[0] = 0; a[1] = 0; stub_5(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_5(a); } return x+y+z; }
void MultiFireComp::initComponent(WeaponInitEvent& event)
{
    FireComp::initComponent(event);
    createAllBarrels();
    m_barrelFireAtTicks.resize(m_barrels.size(), 0u);
    m_barrelWaiting.resize(m_barrels.size(), false);
}
void MultiFireComp::createAllBarrels()
/* RECON: different 33:30212 */ {
    std::list<std::string>::iterator it(0);
    for (IObject* child = firearm()->getChild(); child; child = child->getSibling())
    {
        for (it = m_multiTemplate->getBarrelNames().begin();
             it != m_multiTemplate->getBarrelNames().end(); ++it)
        {
            if (!compareIgnoreCase(child->getTemplate()->getName().c_str(), it->c_str()))
                m_barrels.push_back(child);
        }
    }
}

bool MultiFireComp::preUpdate()
/* RECON: different 33:60190 */ {
    if (FireComp::preUpdate())
        return true;

    for (std::size_t i = 0; i < m_barrels.size(); ++i)
    {
        if (m_barrelWaiting[i])
        {
            const unsigned int launchTick =
                m_barrelFireAtTicks[i] + m_multiTemplate->getFireLaunchDelayInTicks();
            if (launchTick < static_cast<unsigned int>(WorldPref::getTickCount()))
            {
                m_requestingFire = false;
                m_barrelWaiting[i] = false;
                m_pendingBarrel = static_cast<int>(i);
                setFireState(static_cast<FireState>(4));
                return true;
            }
        }
    }
    return false;
}

void MultiFireComp::updateComponent(float, unsigned int)
{
    if (static_cast<int>(getFireState()) == 4
        && m_fireCompleteAtTick <= static_cast<unsigned int>(WorldPref::getTickCount()))
    {
        fireComplete(m_fireCompleteAtTick);
    }
}

bool MultiFireComp::requestFire(bool released, bool)
/* RECON: different 33:34125 */ {
    if (static_cast<int>(getFireRate()) == 2)
    {
        m_requestingFire = !released;
    }
    else
    {
        if (released)
            return false;
        m_requestingFire = true;
    }
    return true;
}

 
void MultiFireComp::outOfAmmo(bool alternate)
{
    FireComp::outOfAmmo(alternate);
}

int MultiFireComp::fire(bool, int)
/* RECON: different 33:31147 */ {
    m_signalFire = false;
    m_signalComplete = false;

    int result = 0;
    m_fireAtTick = static_cast<unsigned int>(WorldPref::getTickCount());
    m_fireCompleteAtTick =
        m_fireAtTick + static_cast<unsigned int>(m_multiTemplate->getTimePerRound());
    setFireState(static_cast<FireState>(2));
    m_firedProjectiles.clear();

    const int barrelCount = static_cast<int>(m_barrels.size());
    if (m_pendingBarrel != -1)
    {
        launchProjectile(m_pendingBarrel);  
        m_pendingBarrel = -1;
    }
    else if (barrelCount == 0)
    {
        const bool launched = launchProjectile(-1);
        if (m_multiTemplate->getFireLaunchDelayInTicks() == 0 || !launched)
            result = 1;
    }
    else if (barrelCount == 1)
    {
        const bool launched = launchProjectile(0);
        if (m_multiTemplate->getFireLaunchDelayInTicks() == 0 || !launched)
            result = 1;
    }
    else if (m_multiTemplate->getUseSequentialBarrels())
    {
        if (m_currentBarrel >= barrelCount)
            m_currentBarrel = 0;
        const bool launched = launchProjectile(m_currentBarrel);
        ++m_currentBarrel;
        if (m_multiTemplate->getFireLaunchDelayInTicks() == 0 || !launched)
            result = 1;
    }
    else if (m_maxShots == -1 || m_maxShots >= barrelCount)
    {
        for (int i = 0; i < barrelCount; ++i)
        {
            const bool launched = launchProjectile(i);
            if (m_multiTemplate->getFireLaunchDelayInTicks() == 0 || !launched)
                result = barrelCount;
        }
    }
    else if (m_maxShots > 0)
    {
        for (int i = 0; i < m_maxShots; ++i)
        {
            const bool launched = launchProjectile(i);
            if (m_multiTemplate->getFireLaunchDelayInTicks() == 0 || !launched)
                result = barrelCount;
        }
    }

    setFireState(static_cast<FireState>(4));
    if (result == 0 && m_multiTemplate->getFireLaunchDelay() != 0.0f)
        return m_multiTemplate->getUseSequentialBarrels() ? 1 : barrelCount;
    return result;
}
static int stub_12(int*) /* RECON: stub 33:31147 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_12(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_12(a); } return x+y+z; }
void MultiFireComp::enable()
{
    if (m_fireCompleteAtTick != 0)
    {
        const unsigned int currentTick = static_cast<unsigned int>(WorldPref::getTickCount());
        const unsigned int completionTick = m_fireCompleteAtTick;
        if (completionTick <= currentTick)
        {
            fireCompleteUpdateStates();
            setFireState(static_cast<FireState>(0));
            m_signalComplete = true;
            m_signalCompleteAtTick = completionTick;
        }
    }

    FireComp::enable();
    m_barrelFireAtTicks.resize(m_barrels.size(), 0u);
    m_barrelWaiting.resize(m_barrels.size(), false);
}

void MultiFireComp::fireCompleteUpdateStates()
{
    m_barrelFireAtTicks.resize(m_barrels.size(), 0u);
    m_barrelWaiting.resize(m_barrels.size(), false);
    m_fireCompleteAtTick = 0;
}

void MultiFireComp::fireComplete(unsigned int tick)
{
    FireComp::fireComplete(tick);
    fireCompleteUpdateStates();
}

 
 
 
void MultiFireComp::dummyLaunchProjectile(int index)
/* RECON: different 33:11283 */ {
    const int barrelCount = static_cast<int>(m_barrels.size());
    if (m_multiTemplate->getUseDummyProjectiles() && barrelCount != 0 && index < barrelCount)
    {
        IObject* const barrel = index == -1 ? m_barrels[0] : m_barrels[index];
        barrel->updateFlags(0, 2);
    }
}

void MultiFireComp::addRef() { ++m_refCount; }

int MultiFireComp::getRef() { return m_refCount; }

int MultiFireComp::release()
/* RECON: different 33:25944 */ {
    const int remaining = m_refCount - 1;
    const bool last = m_refCount == 1;
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

void* MultiFireComp::queryInterface(unsigned int iid) const
/* RECON: different 33:48102 */ {
    MultiFireComp* const self = const_cast<MultiFireComp*>(this);
    if (iid == IID_IBase || iid == IID_IObjectComponent)
        return static_cast<IObjectComponent*>(self);
    if (iid == IID_IWeaponComp || iid == IID_IWeaponFireComp)
        return static_cast<IWeaponFireComp*>(self);
    return 0;
}

 
 
 
bool MultiFireComp::launchProjectile(int index)
/* RECON: different 33:26592 */ {
    if (index == -1)
    {
        Debug(DEBUGTYPE_6,
              "Game/Objects/Weapons/FireComponents/MultiFireComp.cpp", 290, "")
            << "No barrels configured for this multifirearm";
        return false;
    }

    if (m_pendingBarrel == -1
        && !m_barrelWaiting[static_cast<std::size_t>(index)]
        && m_multiTemplate->getFireLaunchDelayInTicks() != 0)
    {
        m_barrelFireAtTicks[static_cast<std::size_t>(index)] = m_fireAtTick;
        m_barrelWaiting[static_cast<std::size_t>(index)] = true;

        bool allWaiting = true;
        for (std::size_t i = 0; i < m_barrels.size(); ++i)
        {
            if (!m_barrelWaiting[i])
            {
                allWaiting = false;
                break;
            }
        }
        if (allWaiting)
            setFireState(static_cast<FireState>(3));

        if (!m_barrels.empty())
        {
            m_barrels[static_cast<std::size_t>(index)]->handleMessage(
                static_cast<TemplateMessage>(0), firearm()->getPlayer(), false);
        }
        return false;
    }

    if (m_barrelWaiting[static_cast<std::size_t>(index)])
        return false;

    if (!firearm()->getTemplate()->getNetworkableInfo().empty()
        && game->queryInterface(IID_IGameClient))
    {
        dummyLaunchProjectile(index);
        return true;
    }

    if (m_multiTemplate->getFireLaunchDelayInTicks() == 0 && !m_barrels.empty())
    {
        m_barrels[static_cast<std::size_t>(index)]->handleMessage(
            static_cast<TemplateMessage>(0), firearm()->getPlayer(), false);
    }

    if (firearm()->getProjectileTemplate())
    {
        dummyLaunchProjectile(index);

        const Mat4& origin = getProjectileOrigin();
        IObject* const root = getRootParent(firearm());
        IPhysicsNode* const rootNode = static_cast<IPhysicsNode*>(
            object_detail::LayoutAccess::physicsNode(root));

        Vec3 inherited(0.0f, 0.0f, 0.0f);
        if (rootNode)
            inherited = rootNode->getPositionalSpeed();

        const float muzzleVelocity = firearm()->getVelocity();
#if DEDICATED && !defined(_MSC_VER)
         
        Vec3 velocity;
        for (int i = 0; i < 3; ++i)
            (&velocity.x)[i] = ((float)((((((origin.m[8+i]))*((muzzleVelocity))))+(((&inherited.x)[i])))));
#else
        Vec3 velocity(
            origin.m[8] * muzzleVelocity + inherited.x,
            origin.m[9] * muzzleVelocity + inherited.y,
            origin.m[10] * muzzleVelocity + inherited.z
        );
#endif

         
        if (!ignoreNetworkedProjectileOnClient(firearm()->getProjectileTemplate()))
        {
            IObject* const object = setupProjectile(origin, velocity);
            if (object)
            {
                IProjectileObject* const projectile = static_cast<IProjectileObject*>(
                    object->queryInterface(IID_IProjectileObject));
                if (ai::CommonSingletonServer::m_iBFCollisionHandler)
                    static_cast<ai::IBFCollisionHandler*>(ai::CommonSingletonServer::m_iBFCollisionHandler)
                        ->handleProjectileFire(projectile, object);
            }
        }
    }
    return true;
}

void MultiFireComp::postReload()
{
    if (m_multiTemplate->getUseDummyProjectiles())
    {
        for (std::size_t i = 0; i < m_barrels.size(); ++i)
            m_barrels[i]->updateFlags(2, 0);
    }
}

 
 
bool MultiFireComp::busy()
{
    return static_cast<int>(getFireState()) != 0;
}

void MultiFireComp::getProjectileOriginForBarrel(int index, Mat4& out) const
/* RECON: different 33:59270 */ {
    if (m_multiTemplate->getFireInCameraDof() && firearm()->getPlayer())
    {
        IPlayer* const player = firearm()->getPlayer();
        ICameraObject* const camera = player->getCamera();
        IObject* cameraObject = 0;
        if (camera)
            cameraObject = static_cast<IObject*>(camera->queryInterface(IID_IObject));
        out = cameraObject->getAbsoluteTransformation();
    }
    else
    {
        IObject* const source = index == -1
            ? static_cast<IObject*>(firearm())
            : m_barrels[static_cast<std::size_t>(index)];
        out = source->getAbsoluteTransformation();
    }

    const Vec3 zero(0.0f, 0.0f, 0.0f);
    const Vec3& offset = m_multiTemplate->getProjectileStartPosition();
    if (!(std::fabs(offset.x - zero.x) <= FLT_EPSILON
          && std::fabs(offset.y - zero.y) <= FLT_EPSILON
          && std::fabs(offset.z - zero.z) <= FLT_EPSILON))
    {
#if DEDICATED && !defined(_MSC_VER)
        Vec3& translation = *reinterpret_cast<Vec3*>(&out.m[12]);
        translation = transformOffset(out, m_multiTemplate->getProjectileStartPosition());
#elif DEDICATED
         
         
        const auto lane=[&](int i) {
            return ((float)((((((((((offset.z))*((out.m[8+i]))))+((((offset.y))*((out.m[4+i]))))))+((((offset.x))*((out.m[i]))))))+((out.m[12+i])))));
        };
        const float z=lane(2), y=lane(1), x=lane(0);
        out.m[12]=x; out.m[13]=y; out.m[14]=z;
#else
         
        const float z = out.m[10] * offset.z + out.m[6] * offset.y
            + out.m[2] * offset.x + out.m[14];
        const float y = out.m[9] * offset.z + out.m[5] * offset.y
            + out.m[1] * offset.x + out.m[13];
        const float x = out.m[8] * offset.z + out.m[4] * offset.y
            + out.m[0] * offset.x + out.m[12];
        out.m[12] = x;
        out.m[13] = y;
        out.m[14] = z;
#endif
    }
}

const Mat4& MultiFireComp::getProjectileOrigin() const
/* RECON: different 33:33050 */ {
    int index = -1;
    const int barrelCount = static_cast<int>(m_barrels.size());
    if (m_pendingBarrel != -1)
    {
        index = m_pendingBarrel;
    }
    else if (barrelCount != 0)
    {
        if (barrelCount == 1)
            index = 0;
        else if (m_multiTemplate->getUseSequentialBarrels())
            index = m_currentBarrel < barrelCount ? m_currentBarrel : 0;
    }

    getProjectileOriginForBarrel(index, m_projectileOrigin);
    normalizeAxis(m_projectileOrigin.m[8], m_projectileOrigin.m[9], m_projectileOrigin.m[10]);
    normalizeAxis(m_projectileOrigin.m[4], m_projectileOrigin.m[5], m_projectileOrigin.m[6]);
#if DEDICATED && !defined(_MSC_VER)
    normalizeAxis(m_projectileOrigin.m[0], m_projectileOrigin.m[1], m_projectileOrigin.m[2], true);
#else
    normalizeAxis(m_projectileOrigin.m[0], m_projectileOrigin.m[1], m_projectileOrigin.m[2]);
#endif
    return m_projectileOrigin;
}

const Mat4& MultiFireComp::getMediumProjectileOrigin()
/* RECON: different 33:56632 */ {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    const int barrelCount = static_cast<int>(m_barrels.size());
    for (int i = 0; i < barrelCount; ++i)
    {
        getProjectileOriginForBarrel(i, m_mediumProjectileOrigin);
        x += m_mediumProjectileOrigin.m[12];
        y += m_mediumProjectileOrigin.m[13];
        z += m_mediumProjectileOrigin.m[14];
    }

     
#if DEDICATED && !defined(_MSC_VER)
     
     
    const __typeof__((((1))/((static_cast<float>(barrelCount))))) inverseCount = (((1))/((static_cast<float>(barrelCount))));
    m_mediumProjectileOrigin.m[12] = ((float)((((x))*(inverseCount))));
    m_mediumProjectileOrigin.m[13] = ((float)((((y))*(inverseCount))));
    m_mediumProjectileOrigin.m[14] = ((float)((((z))*(inverseCount))));
#elif DEDICATED
     
     
    const __typeof__((((1))/((barrelCount)))) inverseCount = (((1))/((barrelCount)));
    m_mediumProjectileOrigin.m[12]=((float)((((x))*(inverseCount))));
    m_mediumProjectileOrigin.m[13]=((float)((((y))*(inverseCount))));
    m_mediumProjectileOrigin.m[14]=((float)((((z))*(inverseCount))));
#else
    const float inverseCount = 1.0f / static_cast<float>(barrelCount);
    m_mediumProjectileOrigin.m[12] = x * inverseCount;
    m_mediumProjectileOrigin.m[13] = y * inverseCount;
    m_mediumProjectileOrigin.m[14] = z * inverseCount;
#endif

    normalizeAxis(m_mediumProjectileOrigin.m[8], m_mediumProjectileOrigin.m[9],
                  m_mediumProjectileOrigin.m[10]);
    normalizeAxis(m_mediumProjectileOrigin.m[4], m_mediumProjectileOrigin.m[5],
                  m_mediumProjectileOrigin.m[6]);
#if DEDICATED && !defined(_MSC_VER)
    normalizeAxis(m_mediumProjectileOrigin.m[0], m_mediumProjectileOrigin.m[1],
                  m_mediumProjectileOrigin.m[2], true);
#else
    normalizeAxis(m_mediumProjectileOrigin.m[0], m_mediumProjectileOrigin.m[1],
                  m_mediumProjectileOrigin.m[2]);
#endif
    return m_mediumProjectileOrigin;
}

const Mat4& MultiFireComp::getProjectileOriginFromCamera() const
/* RECON: different 33:47275 */ {
    IPlayer* const player = firearm()->getPlayerByForce();
    ICameraObject* const camera = player->getCamera();
    IObject* cameraObject = 0;
    if (camera)
        cameraObject = static_cast<IObject*>(camera->queryInterface(IID_IObject));
    return cameraObject->getAbsoluteTransformation();
}
static int stub_27(int*) /* RECON: stub 33:47275 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_27(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_27(a); } return x+y+z; }
MultiFireCompTemplate::MultiFireCompTemplate()
    : FireCompTemplate()
    , m_refCount(1)
    , m_useDummyProjectiles(false)
    , m_barrelNames()
    , m_useSequentialBarrels(true)
{
}

 

IObjectComponent* MultiFireCompTemplate::createComponent()
{
    return new MultiFireComp(this);
}

 
void MultiFireCompTemplate::addBarrelName(const std::string& name)
{
    std::list<std::string>::iterator it(0);
    for (it = m_barrelNames.begin(); it != m_barrelNames.end(); ++it)
    {
        if (!compareIgnoreCase(name.c_str(), it->c_str()))
            return;
    }
    m_barrelNames.push_back(name);
}

void MultiFireCompTemplate::removeBarrelName(const std::string& name)
{
    std::list<std::string>::iterator it(0);
    for (it = m_barrelNames.begin(); it != m_barrelNames.end(); ++it)
    {
        if (!compareIgnoreCase(name.c_str(), it->c_str()))
        {
            m_barrelNames.erase(it);
            return;
        }
    }
}
bool MultiFireCompTemplate::isBarrel(const std::string& name)
{
    std::list<std::string>::iterator it(0);
    for (it = m_barrelNames.begin(); it != m_barrelNames.end(); ++it)
    {
        if (!compareIgnoreCase(name.c_str(), it->c_str()))
            return true;
    }
    return false;
}

bool MultiFireCompTemplate::makeScript(io::IStream* stream)
/* RECON: different 33:48257 */ {
    std::ostringstream script;
    if (!FireCompTemplate::makeScript(stream))
        return false;

    if (getFireLaunchDelay() != 0.0f)
        script << "ObjectTemplate.fire.fireLaunchDelay " << getFireLaunchDelay() << std::endl;
    if (m_useDummyProjectiles)
        script << "ObjectTemplate.fire.useDummyProjectiles 1" << std::endl;
    std::list<std::string>::const_iterator it;
    for (it = m_barrelNames.begin(); it != m_barrelNames.end(); ++it)
    {
        script << "ObjectTemplate.fire.addBarrelName " << *it << std::endl;
    }

    const std::string text = script.str();
    return stream->write(text.c_str(), static_cast<unsigned int>(text.length())) == text.length();
}

bool MultiFireComp::launchesProjectiles(int) const { return true; }

void MultiFireCompTemplate::addRef() { ++m_refCount; }

int MultiFireCompTemplate::getRef() { return m_refCount; }

MultiFireCompTemplate::~MultiFireCompTemplate() /* RECON: different 33:23087 33:57591 */ {}

int MultiFireCompTemplate::release()
/* RECON: different 33:17076 */ {
    const int remaining = m_refCount - 1;
    const bool last = m_refCount == 1;
    m_refCount = remaining;
    if (last && this)
        delete this;
    return remaining;
}

void* MultiFireCompTemplate::queryInterface(unsigned int iid) const
/* RECON: different 33:48174 */ {
    MultiFireCompTemplate* const self = const_cast<MultiFireCompTemplate*>(this);
    if (iid == IID_IBase || iid == IID_IObjectTemplateComponent || iid == IID_IWeaponCompTemplate)
        return static_cast<IWeaponCompTemplate*>(self);
    if (iid == io::IID_IConsoleSaveable)
        return static_cast<io::IConsoleSaveable*>(self);
    return 0;
}

void* MultiFireCompTemplate::queryImplementation(unsigned int classId)
{
    if (classId == CID_MultiFireCompTemplate)
        return this;
    if (classId == CID_FireCompTemplate)
        return this;
    return 0;
}

 
 
unsigned int MultiFireCompTemplate::getClassID() const
{
    return CID_MultiFireCompTemplate;
}

}  
}  
}  
